#!/usr/bin/env python3
"""Пакетное разделение XSVF-файлов из data/fpga/ на потоки команд и данных.

Для каждого data/fpga/<name>.xsvf создаёт пару файлов в подпапке,
повторяющей раскладку pack_std.py:

    results/fpga/<name>.xsvf/<name>.xsvf_cmd
    results/fpga/<name>.xsvf/<name>.xsvf_data

Само разделение выполняет split_xsvf_general.split_xsvf (утилита
pushk2pre5xsvf, режим -split). Прежние результаты других скриптов в
results/fpga/ не удаляются: перезаписываются только собственные два
файла каждого входного XSVF.

Коды возврата: 0 - все файлы разделены, 1 - был хотя бы один FAIL,
2 - ошибка конфигурации (нет каталога/файлов или утилиты).
"""

import argparse
import shlex
import sys
from pathlib import Path

from general.general_markdown import fmt_bytes
from split_xsvf_general import (
    EXIT_CONFIG,
    EXIT_FAILURES,
    EXIT_OK,
    PROJECT_ROOT,
    TOOL_NAME,
    build_split_command,
    resolve_utility,
    split_xsvf,
)

DEFAULT_DATA_DIR = PROJECT_ROOT / "data" / "fpga"
DEFAULT_RESULTS_DIR = PROJECT_ROOT / "results" / "fpga"


def resolve_path(value, base=PROJECT_ROOT):
    """Разрешить путь: абсолютный как есть, относительный - от корня проекта."""
    path = Path(value)
    return path if path.is_absolute() else base / path


def target_paths(src_path, results_dir):
    """Вернуть (каталог результата, файл команд, файл данных) для одного XSVF."""
    file_dir = results_dir / src_path.name
    cmd_path = file_dir / f"{src_path.stem}.xsvf_cmd"
    data_path = file_dir / f"{src_path.stem}.xsvf_data"
    return file_dir, cmd_path, data_path


def select_files(data_dir, only_patterns):
    """Выбрать *.xsvf из data_dir, отфильтрованные по подстрокам пути."""
    files = sorted(
        path for path in data_dir.glob("*.xsvf") if path.is_file()
    )
    if only_patterns:
        files = [
            path for path in files
            if any(pattern.lower() in str(path).lower()
                   for pattern in only_patterns)
        ]
    return files


def parse_args(argv=None):
    """Разобрать параметры командной строки."""
    parser = argparse.ArgumentParser(
        description="Разделение всех XSVF из data/fpga/ на потоки "
                    "команд и данных (утилита pushk2pre5xsvf)."
    )
    parser.add_argument(
        "--data-dir",
        default=str(DEFAULT_DATA_DIR),
        metavar="DIR",
        help="каталог входных .xsvf (по умолчанию data/fpga/)",
    )
    parser.add_argument(
        "--results-dir",
        default=str(DEFAULT_RESULTS_DIR),
        metavar="DIR",
        help="каталог результатов (по умолчанию results/fpga/)",
    )
    parser.add_argument(
        "--utility",
        default="",
        metavar="FILE",
        help="путь к pushk2pre5xsvf (по умолчанию: ~/bin/pushk2, "
             "extapps/_build, PATH)",
    )
    parser.add_argument(
        "--only",
        action="append",
        default=[],
        metavar="SUBSTR",
        help="разделять только файлы, путь которых содержит подстроку "
             "(можно повторять)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="показать план команд, ничего не запуская",
    )
    parser.add_argument(
        "--fail-fast",
        action="store_true",
        help="остановиться после первого файла с ошибкой",
    )
    return parser.parse_args(argv)


def print_dry_run(files, results_dir, utility_path):
    """Напечатать планируемые каталоги и команды."""
    display = utility_path if utility_path is not None else Path(TOOL_NAME)
    for idx, src_path in enumerate(files, start=1):
        file_dir, cmd_path, data_path = target_paths(src_path, results_dir)
        print(f"[{idx}/{len(files)}] {src_path} -> {file_dir}")
        cmd = build_split_command(display, src_path, cmd_path, data_path)
        print(f"    $ {shlex.join(cmd)}")


def main(argv=None):
    """Точка входа: разделить выбранные XSVF и подвести итог."""
    args = parse_args(argv)
    data_dir = resolve_path(args.data_dir)
    results_dir = resolve_path(args.results_dir)

    if not data_dir.is_dir():
        print(f"error: каталог входных файлов не найден: {data_dir}",
              file=sys.stderr)
        return EXIT_CONFIG

    files = select_files(data_dir, args.only)
    if not files:
        print(f"error: нет .xsvf файлов в {data_dir} под фильтр --only",
              file=sys.stderr)
        return EXIT_CONFIG

    if args.dry_run:
        print_dry_run(files, results_dir, resolve_utility(args.utility))
        return EXIT_OK

    ok_count = 0
    fail_count = 0
    for idx, src_path in enumerate(files, start=1):
        _, cmd_path, data_path = target_paths(src_path, results_dir)
        try:
            rc = split_xsvf(
                src_path,
                cmd_path,
                data_path,
                utility=args.utility or None,
            )
        except FileNotFoundError as exc:
            print(f"error: {exc}", file=sys.stderr)
            return EXIT_CONFIG

        if rc == EXIT_OK:
            ok_count += 1
            cmd_size = cmd_path.stat().st_size
            data_size = data_path.stat().st_size
            print(f"[{idx}/{len(files)}] {src_path.name} OK "
                  f"cmd={fmt_bytes(cmd_size, none='-')} B data={fmt_bytes(data_size, none='-')} B")
        else:
            fail_count += 1
            print(f"[{idx}/{len(files)}] {src_path.name} FAIL (rc={rc})")
            if args.fail_fast:
                break

    print(f"Итого: OK {ok_count}, FAIL {fail_count} из {len(files)}")
    return EXIT_FAILURES if fail_count else EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
