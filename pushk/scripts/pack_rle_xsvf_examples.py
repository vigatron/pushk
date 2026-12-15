#!/usr/bin/env python3
"""Пакетная RLE-упаковка потоков .xsvf_data из results/ в пары ctl + dat.

Рекурсивно находит файлы *.xsvf_data под каталогом результатов
(по умолчанию results/, включая результаты split_xsvf_examples.py в
results/fpga/<имя>.xsvf/) и для каждого входного файла <stem>.xsvf_data
создаёт рядом с ним пару:

    <stem>.rle_ctl
    <stem>.rle_dat

Саму упаковку выполняет general_rle.pack_rle_dual (утилита
pushk2pre7rle, режимы -pack -moded -force, пороги --minrle/--maxrle).
Выходные файлы не подпадают под поиск *.xsvf_data, поэтому повторный
запуск не обрабатывает собственные результаты.

Коды возврата: 0 - все файлы упакованы, 1 - был хотя бы один FAIL,
2 - ошибка конфигурации (нет каталога/файлов, утилиты или пороги
вне диапазона).
"""

import argparse
import shlex
import sys
from pathlib import Path

from general.general_markdown import fmt_bytes
from general.general_rle import (
    DEFAULT_MAXRLE,
    DEFAULT_MINRLE,
    EXIT_CONFIG,
    EXIT_FAILURES,
    EXIT_OK,
    PROJECT_ROOT,
    TOOL_NAME,
    build_pack_dual_command,
    pack_rle_dual,
    resolve_utility,
    validate_rle_options,
)

DEFAULT_RESULTS_DIR = PROJECT_ROOT / "results"
INPUT_SUFFIX = ".xsvf_data"
CTL_SUFFIX = ".rle_ctl"
DAT_SUFFIX = ".rle_dat"


def resolve_path(value, base=PROJECT_ROOT):
    """Разрешить путь: абсолютный как есть, относительный - от корня проекта."""
    path = Path(value)
    return path if path.is_absolute() else base / path


def target_paths(src_path):
    """Вернуть (файл ctl, файл dat) рядом со входным <stem>.xsvf_data."""
    stem = src_path.name.removesuffix(INPUT_SUFFIX)
    return src_path.parent / f"{stem}{CTL_SUFFIX}", src_path.parent / f"{stem}{DAT_SUFFIX}"


def select_files(results_dir, only_patterns):
    """Рекурсивно выбрать *.xsvf_data, отфильтрованные по подстрокам пути."""
    files = sorted(
        path for path in results_dir.rglob(f"*{INPUT_SUFFIX}") if path.is_file()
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
        description="RLE-упаковка всех .xsvf_data из results/ в пары "
                    "ctl + dat (утилита pushk2pre7rle, -moded)."
    )
    parser.add_argument(
        "--results-dir",
        default=str(DEFAULT_RESULTS_DIR),
        metavar="DIR",
        help="каталог результатов с входными .xsvf_data (по умолчанию results/)",
    )
    parser.add_argument(
        "--utility",
        default="",
        metavar="FILE",
        help="путь к pushk2pre7rle (по умолчанию: ~/bin/pushk2, "
             "extapps/_build, PATH)",
    )
    parser.add_argument(
        "--minrle",
        type=int,
        default=DEFAULT_MINRLE,
        metavar="N",
        help=f"минимальная RLE-серия (по умолчанию {DEFAULT_MINRLE})",
    )
    parser.add_argument(
        "--maxrle",
        type=int,
        default=DEFAULT_MAXRLE,
        metavar="N",
        help=f"максимальная длина серии (по умолчанию {DEFAULT_MAXRLE})",
    )
    parser.add_argument(
        "--only",
        action="append",
        default=[],
        metavar="SUBSTR",
        help="упаковывать только файлы, путь которых содержит подстроку "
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


def print_dry_run(files, utility_path, minrle, maxrle):
    """Напечатать планируемые пары выходов и команды."""
    display = utility_path if utility_path is not None else Path(TOOL_NAME)
    for idx, src_path in enumerate(files, start=1):
        ctl_path, dat_path = target_paths(src_path)
        print(f"[{idx}/{len(files)}] {src_path} -> {src_path.parent}")
        cmd = build_pack_dual_command(display, src_path, ctl_path, dat_path,
                                      minrle, maxrle)
        print(f"    $ {shlex.join(cmd)}")


def main(argv=None):
    """Точка входа: упаковать выбранные .xsvf_data и подвести итог."""
    args = parse_args(argv)

    try:
        validate_rle_options(args.minrle, args.maxrle)
    except ValueError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return EXIT_CONFIG

    results_dir = resolve_path(args.results_dir)
    if not results_dir.is_dir():
        print(f"error: каталог результатов не найден: {results_dir}",
              file=sys.stderr)
        return EXIT_CONFIG

    files = select_files(results_dir, args.only)
    if not files:
        print(f"error: нет .xsvf_data файлов в {results_dir} под фильтр --only",
              file=sys.stderr)
        return EXIT_CONFIG

    if args.dry_run:
        print_dry_run(files, resolve_utility(args.utility),
                      args.minrle, args.maxrle)
        return EXIT_OK

    ok_count = 0
    fail_count = 0
    for idx, src_path in enumerate(files, start=1):
        ctl_path, dat_path = target_paths(src_path)
        try:
            rc = pack_rle_dual(
                src_path,
                ctl_path,
                dat_path,
                utility=args.utility or None,
                minrle=args.minrle,
                maxrle=args.maxrle,
            )
        except FileNotFoundError as exc:
            print(f"error: {exc}", file=sys.stderr)
            return EXIT_CONFIG
        except ValueError as exc:
            print(f"error: {exc}", file=sys.stderr)
            return EXIT_CONFIG

        if rc == EXIT_OK:
            ok_count += 1
            ctl_size = ctl_path.stat().st_size
            dat_size = dat_path.stat().st_size
            print(f"[{idx}/{len(files)}] {src_path.name} OK "
                  f"ctl={fmt_bytes(ctl_size, none='-')} B dat={fmt_bytes(dat_size, none='-')} B")
        else:
            fail_count += 1
            print(f"[{idx}/{len(files)}] {src_path.name} FAIL (rc={rc})")
            if args.fail_fast:
                break

    print(f"Итого: OK {ok_count}, FAIL {fail_count} из {len(files)}")
    return EXIT_FAILURES if fail_count else EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
