#!/usr/bin/env python3
"""Отчёт о версиях и параметрах сжатия стандартных архиваторов.

Единственный источник параметров — реестр `TOOL_SPECS` в
`scripts/general/general_stdarch.py`. Версии определяются пробами `PROBES`.
Отчёт — компактная англоязычная таблица «Archiver / Version / Parameters»
без служебных команд `a` и `-c`.
"""

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

from general.general_cli import select_tools, split_names
from general.general_markdown import (
    ALIGN_LEFT,
    EMPTY_CELL,
    code_span,
    format_table,
    heading,
    print_table,
    write_markdown_file,
)
from general.general_stdarch import EXIT_CONFIG, EXIT_OK, TOOL_SPECS

# Путь отчёта по умолчанию.
DEFAULT_REPORT = Path("results") / "versions_std.md"

# Таймаут одной пробы версии, секунды.
DEFAULT_PROBE_TIMEOUT = 30

# Команда пробы версии и шаблон для её вывода: (argv, regex).
PROBES = {
    "arj": ((), r"ARJ32? v\s*([\d.]+)"),
    "7z": (("i",), r"7-Zip\s+([\d.]+)"),
    "bzip2": (("--version",), r"Version\s+([\d.]+)"),
    "gzip": (("--version",), r"gzip\s+([\d.]+)"),
    "zip": (("-v",), r"This is Zip\s+([\d.]+)"),
    "rar": ((), r"RAR\s+([\d.]+)"),
    "xz": (("--version",), r"\(XZ Utils\)\s+([\d.]+)"),
    "lzma": (("--version",), r"\(XZ Utils\)\s+([\d.]+)"),
    "brotli": (("--version",), r"brotli\s+([\d.]+)"),
    "zstd": (("--version",), r"\bv([\d.]+)"),
}


def probe_version(spec, timeout=DEFAULT_PROBE_TIMEOUT):
    """Определить версию упаковщика; вернуть строку или `None`."""
    args, pattern = PROBES.get(spec.name, (("--version",), None))
    argv = [spec.name, *args]
    if shutil.which(spec.name) is None:
        return None

    try:
        proc = subprocess.run(
            argv,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=timeout,
        )
    except (OSError, subprocess.TimeoutExpired):
        return None

    text = (proc.stdout or b"").decode("utf-8", errors="replace")
    if pattern is not None:
        match = re.search(pattern, text, re.IGNORECASE | re.MULTILINE)
        if match:
            return match.group(1)
    return None


def collect_versions(specs, timeout=DEFAULT_PROBE_TIMEOUT):
    """Опросить версии выбранных упаковщиков."""
    return {spec.name: probe_version(spec, timeout) for spec in specs}


def render_markdown(specs, versions):
    """Построить Markdown-документ отчёта как список строк."""
    table_rows = []
    for spec in specs:
        version = versions.get(spec.name)
        table_rows.append([
            code_span(spec.name),
            code_span(version) if version else EMPTY_CELL,
            code_span(spec.flags),
        ])
    lines = [heading(1, "Archiving Tools"), ""]
    lines.extend(format_table(
        ["Archiver", "Version", "Parameters"],
        table_rows,
        aligns=[ALIGN_LEFT, ALIGN_LEFT, ALIGN_LEFT],
    ))
    lines.append("")
    return lines


def build_parser():
    """Разобрать параметры командной строки."""
    parser = argparse.ArgumentParser(
        description="Отчёт о версиях и параметрах сжатия стандартных "
                    "архиваторов (таблица Archiver / Version / Parameters).",
    )
    parser.add_argument(
        "--only-tools",
        default="",
        metavar="LIST",
        help="архиваторы через запятую (по умолчанию все)",
    )
    parser.add_argument(
        "--skip-tools",
        default="",
        metavar="LIST",
        help="исключить архиваторы через запятую",
    )
    parser.add_argument(
        "--report-md",
        default=str(DEFAULT_REPORT),
        metavar="FILE",
        help=f"путь markdown-отчёта (по умолчанию {DEFAULT_REPORT})",
    )
    parser.add_argument(
        "--no-console",
        action="store_true",
        help="не дублировать таблицу в stdout",
    )
    return parser


def print_console(specs, versions, report_path):
    """Напечатать таблицу версий и параметров в консоль."""
    print_table(
        ["Archiver", "Version", "Parameters"],
        [[spec.name, versions.get(spec.name) or "-", spec.flags] for spec in specs],
        right_align_from=None,
    )
    print(f"report: {report_path}")


def main(argv=None):
    """Точка входа CLI: опросить версии и записать Markdown-отчёт."""
    args = build_parser().parse_args(argv)

    try:
        tools = select_tools(split_names(args.only_tools), split_names(args.skip_tools))
    except ValueError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return EXIT_CONFIG

    versions = collect_versions(tools)
    report_path = Path(args.report_md)
    write_markdown_file(report_path, render_markdown(tools, versions))

    if not args.no_console:
        print_console(tools, versions, report_path)

    return EXIT_OK


__all__ = [
    "DEFAULT_REPORT",
    "DEFAULT_PROBE_TIMEOUT",
    "PROBES",
    "probe_version",
    "collect_versions",
    "render_markdown",
    "build_parser",
    "print_console",
    "main",
]


if __name__ == "__main__":
    sys.exit(main())
