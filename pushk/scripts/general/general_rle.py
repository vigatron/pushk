#!/usr/bin/env python3
"""Общий хелпер RLE-упаковки файла в два потока ctl + dat (d-mode).

Вызывает внешнюю утилиту pushk2pre7rle (PreFilter 7) в режиме
-pack -moded: один входной файл превращается в два файла - командный
поток управления (-outfile_ctl) и поток данных (-outfile_dat).
Обратное восстановление - режим -unpack -moded (в этот скрипт не
входит). Утилита не создаёт выходные каталоги, поэтому скрипт создаёт
их сам; перезапись всегда выполняется через -force.

Модуль можно импортировать (функция pack_rle_dual) и запускать как CLI:

    python3 scripts/general/general_rle.py \
        -infile <input> -outfile_ctl <ctl> -outfile_dat <dat>

Коды возврата: 0 - успех, 1 - утилита завершилась с ошибкой или не
создала оба потока, 2 - ошибка конфигурации (нет утилиты/входа или
пороги RLE вне диапазона).
"""

import argparse
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

# Прямой запуск (python3 scripts/general/general_rle.py): каталог scripts
# добавляется в sys.path, чтобы пакет `general` был доступен, если модуль
# начнёт импортировать другие части пакета.
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

# Каталог со скриптом (scripts/general/) и корень проекта.
SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent.parent

TOOL_NAME = "pushk2pre7rle"

# Диапазоны порогов RLE утилиты и значения по умолчанию.
MINRLE_MIN = 4
MINRLE_MAX = 64
MAXRLE_MIN = 4
MAXRLE_MAX = 127
DEFAULT_MINRLE = 4
DEFAULT_MAXRLE = 127

# Коды возврата.
EXIT_OK = 0
EXIT_FAILURES = 1
EXIT_CONFIG = 2


def resolve_utility(explicit=None):
    """Найти бинарь pushk2pre7rle.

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


def validate_rle_options(minrle, maxrle):
    """Проверить пороги RLE: 4..64 для minrle, 4..127 для maxrle, min <= max.

    Бросает ValueError при нарушении (вызывающий маппит это в EXIT_CONFIG).
    """
    if not MINRLE_MIN <= minrle <= MINRLE_MAX:
        raise ValueError(
            f"-minrle должен быть в диапазоне {MINRLE_MIN}..{MINRLE_MAX}, "
            f"получено {minrle}"
        )
    if not MAXRLE_MIN <= maxrle <= MAXRLE_MAX:
        raise ValueError(
            f"-maxrle должен быть в диапазоне {MAXRLE_MIN}..{MAXRLE_MAX}, "
            f"получено {maxrle}"
        )
    if minrle > maxrle:
        raise ValueError(f"-minrle ({minrle}) не должен превышать -maxrle ({maxrle})")


def build_pack_dual_command(utility, src_path, ctl_path, dat_path,
                            minrle=DEFAULT_MINRLE, maxrle=DEFAULT_MAXRLE):
    """Собрать argv утилиты для режима -pack -moded (с -force для перезаписи)."""
    return [
        str(utility),
        "-pack",
        "-moded",
        "-infile", str(src_path),
        "-outfile_ctl", str(ctl_path),
        "-outfile_dat", str(dat_path),
        "-minrle", str(minrle),
        "-maxrle", str(maxrle),
        "-force",
    ]


def pack_rle_dual(src_path, ctl_path, dat_path, utility=None,
                  minrle=DEFAULT_MINRLE, maxrle=DEFAULT_MAXRLE):
    """Упаковать файл в два потока ctl + dat утилитой pushk2pre7rle.

    Проверяет пороги RLE и существование входа, создаёт родительские
    каталоги выходов (утилита их не создаёт), запускает утилиту без
    shell с -force и печатает её вывод. Возвращает EXIT_OK, только
    если утилита завершилась с кодом 0 и оба потока созданы, иначе
    EXIT_FAILURES. Отсутствие входа/утилиты - FileNotFoundError,
    неверные пороги - ValueError (вызывающий маппит в EXIT_CONFIG).
    """
    validate_rle_options(minrle, maxrle)

    src = Path(src_path)
    ctl_out = Path(ctl_path)
    dat_out = Path(dat_path)

    if not src.is_file():
        raise FileNotFoundError(f"входной файл не найден: {src}")

    resolved = resolve_utility(utility)
    if resolved is None or not resolved.is_file():
        raise FileNotFoundError(
            f"утилита {TOOL_NAME} не найдена (проверены: --utility, "
            "~/bin/pushk2, extapps/_build, PATH)"
        )

    for out_path in (ctl_out, dat_out):
        out_path.parent.mkdir(parents=True, exist_ok=True)

    proc = subprocess.run(
        build_pack_dual_command(resolved, src, ctl_out, dat_out, minrle, maxrle),
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    if proc.stdout:
        print(proc.stdout, end="" if proc.stdout.endswith("\n") else "\n")

    if proc.returncode != 0:
        return EXIT_FAILURES

    if not ctl_out.is_file() or not dat_out.is_file():
        print(
            f"error: утилита не создала оба потока: {ctl_out}, {dat_out}",
            file=sys.stderr,
        )
        return EXIT_FAILURES

    return EXIT_OK


def parse_args(argv=None):
    """Разобрать параметры командной строки."""
    parser = argparse.ArgumentParser(
        description="RLE-упаковка файла в два потока ctl + dat "
                    "утилитой pushk2pre7rle (режим -moded)."
    )
    parser.add_argument(
        "-infile", "--infile",
        required=True,
        metavar="FILE",
        help="входной файл для упаковки",
    )
    parser.add_argument(
        "-outfile_ctl", "--outfile_ctl",
        required=True,
        metavar="FILE",
        help="выходной командный поток (.rle_ctl)",
    )
    parser.add_argument(
        "-outfile_dat", "--outfile_dat",
        required=True,
        metavar="FILE",
        help="выходной поток данных (.rle_dat)",
    )
    parser.add_argument(
        "--minrle",
        type=int,
        default=DEFAULT_MINRLE,
        metavar="N",
        help=f"минимальная RLE-серия, {MINRLE_MIN}..{MINRLE_MAX} "
             f"(по умолчанию {DEFAULT_MINRLE})",
    )
    parser.add_argument(
        "--maxrle",
        type=int,
        default=DEFAULT_MAXRLE,
        metavar="N",
        help=f"максимальная длина серии, {MAXRLE_MIN}..{MAXRLE_MAX} "
             f"(по умолчанию {DEFAULT_MAXRLE})",
    )
    parser.add_argument(
        "--utility",
        default="",
        metavar="FILE",
        help="путь к pushk2pre7rle (по умолчанию: ~/bin/pushk2, "
             "extapps/_build, PATH)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="показать команду, ничего не запуская",
    )
    return parser.parse_args(argv)


def main(argv=None):
    """Точка входа CLI: упаковать один файл в ctl + dat."""
    args = parse_args(argv)

    try:
        validate_rle_options(args.minrle, args.maxrle)
    except ValueError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return EXIT_CONFIG

    if args.dry_run:
        resolved = resolve_utility(args.utility)
        display = resolved if resolved is not None else Path(TOOL_NAME)
        cmd = build_pack_dual_command(display, args.infile,
                                      args.outfile_ctl, args.outfile_dat,
                                      args.minrle, args.maxrle)
        print(f"$ {shlex.join(cmd)}")
        return EXIT_OK

    try:
        rc = pack_rle_dual(
            args.infile,
            args.outfile_ctl,
            args.outfile_dat,
            utility=args.utility or None,
            minrle=args.minrle,
            maxrle=args.maxrle,
        )
    except FileNotFoundError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return EXIT_CONFIG

    if rc == EXIT_OK:
        ctl_size = Path(args.outfile_ctl).stat().st_size
        dat_size = Path(args.outfile_dat).stat().st_size
        print(f"ctl: {args.outfile_ctl} ({ctl_size} B)")
        print(f"dat: {args.outfile_dat} ({dat_size} B)")

    return rc


if __name__ == "__main__":
    sys.exit(main())
