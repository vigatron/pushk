#!/usr/bin/env python3
"""Сводные отчёты сравнения стандартных архиваторов и PUSHK для xsvf.

Читает JSON-статистику `results/stat_std_xsvf.json` и
`results/stat_pushk_xsvf.json` и формирует три Markdown-отчёта:

* `results/stat_xsvf_1.md` — номер, файл, исходный размер;
* `results/stat_xsvf_2.md` — номер и размеры результатов стандартных
  архиваторов (без `File`, `Original` и `pushk`);
* `results/stat_xsvf_3.md` — номер, оценка `pushk`, размеры потоков
  `xsvf_cmd` / `rle_ctl` / `rle_dat` и текущий размер `decomposed`
  (оценка `pushk` = половина `decomposed` в формате `~<X> KBytes`).

Размеры потоков читаются напрямую из
`results/fpga/<файл>.xsvf/<stem>.xsvf_cmd`, `...<stem>.rle_ctl`,
`...<stem>.rle_dat`; отсутствующий файл показывается как `—`.
"""

import argparse
import sys
from pathlib import Path

from general.general_markdown import (
    ALIGN_LEFT,
    ALIGN_RIGHT,
    EMPTY_CELL,
    code_span,
    fmt_bytes,
    format_table,
    write_markdown_file,
)
from general.general_stat import (
    collect_files,
    load_stats,
    resolve_path,
)
from general.general_stdarch import EXIT_CONFIG, EXIT_OK

SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent
RESULTS_DIR = PROJECT_ROOT / "results"
FPGA_RESULTS_DIR = RESULTS_DIR / "fpga"

STD_JSON = RESULTS_DIR / "stat_std_xsvf.json"
PUSHK_JSON = RESULTS_DIR / "stat_pushk_xsvf.json"

REPORT_1_NAME = "stat_xsvf_1.md"
REPORT_2_NAME = "stat_xsvf_2.md"
REPORT_3_NAME = "stat_xsvf_3.md"

PUSHK_NAME = "pushk"
XSVF_STREAMS = (
    ("xsvf_cmd", ".xsvf_cmd"),
    ("rle_ctl", ".rle_ctl"),
    ("rle_dat", ".rle_dat"),
)


def side_stream_size(results_dir: Path, file_name: str, suffix: str):
    """Вернуть размер побочного потока XSVF или None, если файла нет."""
    stem = Path(file_name).stem
    path = results_dir / file_name / f"{stem}{suffix}"
    try:
        return path.stat().st_size
    except OSError:
        return None


def collect_extras(std_data: dict, pushk_data: dict, results_dir: Path) -> list[dict]:
    """Собрать данные по файлам: номер, имя, размеры, потоки и pushk."""
    std_tools, _ = collect_files(std_data, pushk_data)
    standard_tools = [tool for tool in std_tools if tool != PUSHK_NAME]

    orig_sizes = {}
    std_values = {}
    for data in (std_data, pushk_data):
        for row in data.get("results", []):
            name = Path(str(row.get("file", ""))).name
            tool = str(row.get("tool", ""))
            if not name or not tool:
                continue
            out_bytes = row.get("out_bytes")
            std_values[(name, tool)] = (
                out_bytes if row.get("status") == "OK" else None
            )
        for item in data.get("files") or []:
            name = Path(str(item.get("path", ""))).name
            if name and item.get("bytes") is not None:
                orig_sizes[name] = item.get("bytes")

    files = std_data.get("files") or []
    order = [Path(item["path"]).name for item in files if item.get("path")]
    if not order:
        for data in (std_data, pushk_data):
            for row in data.get("results", []):
                name = Path(str(row.get("file", ""))).name
                if name and name not in order:
                    order.append(name)

    entries = []
    for index, name in enumerate(order, start=1):
        entries.append({
            "number": index,
            "name": name,
            "original": orig_sizes.get(name),
            "std": {tool: std_values.get((name, tool)) for tool in standard_tools},
            "pushk": std_values.get((name, PUSHK_NAME)),
            "streams": {
                label: side_stream_size(results_dir, name, suffix)
                for label, suffix in XSVF_STREAMS
            },
        })
    return entries, standard_tools


def build_table_1(entries: list[dict]) -> list[str]:
    """Таблица «№ / File / Original»."""
    headers = ["№", "File", "Original"]
    aligns = [ALIGN_RIGHT, ALIGN_LEFT, ALIGN_RIGHT]
    rows = [
        [
            str(entry["number"]),
            code_span(entry["name"]),
            fmt_bytes(entry["original"]),
        ]
        for entry in entries
    ]
    return format_table(headers, rows, aligns=aligns)


def build_table_2(entries: list[dict], tools: list[str]) -> list[str]:
    """Таблица стандартных архиваторов без File/Original."""
    headers = ["№", *tools]
    aligns = [ALIGN_RIGHT] * len(headers)
    rows = []
    for entry in entries:
        values = [str(entry["number"])]
        for tool in tools:
            value = entry["std"].get(tool)
            values.append(fmt_bytes(value) if value is not None else EMPTY_CELL)
        rows.append(values)
    return format_table(headers, rows, aligns=aligns)


def format_estimated_pushk(pushk_rle) -> str:
    """Оценка размера сжатого pushk: половина decomposed в KBytes."""
    if pushk_rle is None:
        return EMPTY_CELL
    return f"~{round(pushk_rle / 2 / 1024):.0f} KBytes"


def build_table_3(entries: list[dict]) -> list[str]:
    """Таблица потоков XSVF и размеров PUSHK."""
    headers = [
        "№",
        "pushk",
        *(label for label, _ in XSVF_STREAMS),
        "decomposed",
    ]
    aligns = [ALIGN_RIGHT] * len(headers)
    rows = []
    for entry in entries:
        values = [str(entry["number"]), format_estimated_pushk(entry["pushk"])]
        for label, _ in XSVF_STREAMS:
            value = entry["streams"].get(label)
            values.append(fmt_bytes(value) if value is not None else EMPTY_CELL)
        values.append(fmt_bytes(entry["pushk"]))
        rows.append(values)
    return format_table(headers, rows, aligns=aligns)


def parse_args(argv=None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Сформировать три Markdown-отчёта по статистике xsvf для "
            "стандартных архиваторов и PUSHK."
        )
    )
    parser.add_argument(
        "--std-json",
        default=str(STD_JSON),
        metavar="FILE",
        help="JSON статистики стандартных архиваторов",
    )
    parser.add_argument(
        "--pushk-json",
        default=str(PUSHK_JSON),
        metavar="FILE",
        help="JSON статистики PUSHK",
    )
    parser.add_argument(
        "--results-dir",
        default=str(FPGA_RESULTS_DIR),
        metavar="DIR",
        help="каталог результатов XSVF с потоками xsvf_cmd/rle_ctl/rle_dat",
    )
    parser.add_argument(
        "--report-dir",
        default=str(RESULTS_DIR),
        metavar="DIR",
        help="каталог Markdown-отчётов (по умолчанию results/)",
    )
    return parser.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    std_path = resolve_path(args.std_json)
    pushk_path = resolve_path(args.pushk_json)
    results_dir = resolve_path(args.results_dir)
    report_dir = resolve_path(args.report_dir)

    missing = [
        (path, script)
        for path, script in (
            (std_path, "pack_std_xsvf.py"),
            (pushk_path, "pack_pushk_xsvf.py"),
        )
        if not path.is_file()
    ]
    if missing:
        for path, script in missing:
            print(f"error: нет {path}; сначала запустите scripts/{script}",
                  file=sys.stderr)
        return EXIT_CONFIG

    try:
        std_data = load_stats(std_path)
        pushk_data = load_stats(pushk_path)
    except ValueError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return EXIT_CONFIG

    entries, tools = collect_extras(std_data, pushk_data, results_dir)
    reports = (
        (REPORT_1_NAME, build_table_1(entries)),
        (REPORT_2_NAME, build_table_2(entries, tools)),
        (REPORT_3_NAME, build_table_3(entries)),
    )
    for name, lines in reports:
        report_path = report_dir / name
        write_markdown_file(report_path, lines)
        print(f"report: {report_path}")
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
