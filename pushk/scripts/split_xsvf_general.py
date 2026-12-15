#!/usr/bin/env python3
"""Общий хелпер разделения XSVF на потоки команд и данных.

Вызывает внешнюю утилиту pushk2pre5xsvf (PreFilter 5) в режиме -split:
один входной .xsvf превращается в два файла - командный поток
(.xsvf_cmd: опкоды и управляющие аргументы) и поток данных
(.xsvf_data: payload-байты TDI/TDO/масок). Утилита выполняет только
разделение, без сжатия; инвариант len(cmd) + len(data) == len(input).

Модуль можно импортировать (функция split_xsvf) и запускать как CLI:

    python3 scripts/split_xsvf_general.py \
        -infile data/fpga/<name>.xsvf \
        -outfile_xsvf_cmd <cmd> -outfile_xsvf_data <data>

Коды возврата: 0 - успех, 1 - утилита завершилась с ошибкой или не
создала оба потока, 2 - ошибка конфигурации (нет утилиты или входа).
"""

import argparse
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

# Каталог со скриптом (scripts/) и корень проекта.
SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent

TOOL_NAME = "pushk2pre5xsvf"

# Коды возврата.
EXIT_OK = 0
EXIT_FAILURES = 1
EXIT_CONFIG = 2


def resolve_utility(explicit=None):
    """Найти бинарь pushk2pre5xsvf.

    Порядок: явный путь (explicit), ~/bin/pushk2/, extapps/_build/,
    затем PATH. Явный путь возвращается как задан (от корня проекта,
    если относительный и существует там, иначе от текущего каталога),
    чтобы вызывающий мог сообщить об ошибке по этому пути. Остальные
    кандидаты проверяются на существование; None - не найдена нигде.
    """
    if explicit:
        path = Path(explicit).expanduser()
        if path.is_absolute():
            return path
        cwd_path = Path.cwd() / path
        if cwd_path.is_file():
            return cwd_path
        project_path = PROJECT_ROOT / path
        return project_path if project_path.is_file() else cwd_path

    candidates = (
        Path.home() / "bin" / "pushk2" / TOOL_NAME,
        PROJECT_ROOT / "extapps" / "_build" / TOOL_NAME / TOOL_NAME,
    )
    for candidate in candidates:
        if candidate.is_file():
            return candidate

    found = shutil.which(TOOL_NAME)
    return Path(found) if found else None


def build_split_command(utility, src_path, cmd_path, data_path):
    """Собрать argv утилиты для режима -split (имена ключей - как у утилиты)."""
    return [
        str(utility),
        "-split",
        "-infile", str(src_path),
        "-outfile_xsvf_cmd", str(cmd_path),
        "-outfile_xsvf_data", str(data_path),
    ]


def split_xsvf(src_path, cmd_path, data_path, utility=None):
    """Разделить XSVF на командный поток и поток данных.

    Создаёт родительские каталоги выходных файлов, запускает утилиту
    без shell и печатает её вывод. Возвращает EXIT_OK, только если
    утилита завершилась с кодом 0 и оба потока созданы, иначе
    EXIT_FAILURES. Отсутствие входа или утилиты - FileNotFoundError
    (вызывающий маппит это в EXIT_CONFIG).
    """
    src = Path(src_path)
    cmd_out = Path(cmd_path)
    data_out = Path(data_path)

    if not src.is_file():
        raise FileNotFoundError(f"входной XSVF не найден: {src}")

    resolved = resolve_utility(utility)
    if resolved is None or not resolved.is_file():
        raise FileNotFoundError(
            f"утилита {TOOL_NAME} не найдена (проверены: --utility, "
            "~/bin/pushk2, extapps/_build, PATH)"
        )

    for out_path in (cmd_out, data_out):
        out_path.parent.mkdir(parents=True, exist_ok=True)

    proc = subprocess.run(
        build_split_command(resolved, src, cmd_out, data_out),
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    if proc.stdout:
        print(proc.stdout, end="" if proc.stdout.endswith("\n") else "\n")

    if proc.returncode != 0:
        return EXIT_FAILURES

    if not cmd_out.is_file() or not data_out.is_file():
        print(
            f"error: утилита не создала оба потока: {cmd_out}, {data_out}",
            file=sys.stderr,
        )
        return EXIT_FAILURES

    return EXIT_OK


def parse_args(argv=None):
    """Разобрать параметры командной строки."""
    parser = argparse.ArgumentParser(
        description="Разделение XSVF на поток команд и поток данных "
                    "утилитой pushk2pre5xsvf."
    )
    parser.add_argument(
        "-infile", "--infile",
        required=True,
        metavar="FILE",
        help="входной XSVF файл",
    )
    parser.add_argument(
        "-outfile_xsvf_cmd", "--outfile_xsvf_cmd",
        required=True,
        metavar="FILE",
        help="выходной командный поток (.xsvf_cmd)",
    )
    parser.add_argument(
        "-outfile_xsvf_data", "--outfile_xsvf_data",
        required=True,
        metavar="FILE",
        help="выходной поток данных (.xsvf_data)",
    )
    parser.add_argument(
        "--utility",
        default="",
        metavar="FILE",
        help="путь к pushk2pre5xsvf (по умолчанию: ~/bin/pushk2, "
             "extapps/_build, PATH)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="показать команду, ничего не запуская",
    )
    return parser.parse_args(argv)


def main(argv=None):
    """Точка входа CLI: разделить один XSVF на два потока."""
    args = parse_args(argv)

    if args.dry_run:
        resolved = resolve_utility(args.utility)
        display = resolved if resolved is not None else Path(TOOL_NAME)
        cmd = build_split_command(display, args.infile,
                                  args.outfile_xsvf_cmd, args.outfile_xsvf_data)
        print(f"$ {shlex.join(cmd)}")
        return EXIT_OK

    try:
        rc = split_xsvf(
            args.infile,
            args.outfile_xsvf_cmd,
            args.outfile_xsvf_data,
            utility=args.utility or None,
        )
    except FileNotFoundError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return EXIT_CONFIG

    if rc == EXIT_OK:
        cmd_size = Path(args.outfile_xsvf_cmd).stat().st_size
        data_size = Path(args.outfile_xsvf_data).stat().st_size
        print(f"cmd:  {args.outfile_xsvf_cmd} ({cmd_size} B)")
        print(f"data: {args.outfile_xsvf_data} ({data_size} B)")

    return rc


if __name__ == "__main__":
    sys.exit(main())
