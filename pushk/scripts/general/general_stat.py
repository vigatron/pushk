#!/usr/bin/env python3
"""Сводные Markdown-отчёты сравнения PUSHK и стандартных архиваторов.

Общая логика отчёта `results/stat_<категория>.md`: читает JSON-статистику
стандартных архиваторов (`stat_std_<категория>.json`) и PUSHK
(`stat_pushk_<категория>.json`) и формирует компактную таблицу «File /
Original / PUSHK / архиваторы» — одна строка на исходный файл. Категорийные
скрипты `stat_cells.py`, `stat_bf16.py` — тонкие обёртки с готовым `StatSpec`.

Таблица строится только через `general_markdown.py`; в заголовке `pushk`
идёт первым, затем архиваторы в порядке реестра `TOOL_SPECS`.
"""

import argparse
import json
import sys
from dataclasses import dataclass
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
from general.general_stdarch import EXIT_CONFIG, EXIT_OK, TOOL_SPECS

SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent.parent
RESULTS_DIR = PROJECT_ROOT / "results"

PUSHK_NAME = "pushk"
TOOL_ORDER = [PUSHK_NAME, *(spec.name for spec in TOOL_SPECS)]


@dataclass(frozen=True)
class StatSpec:
    """Описание сводного отчёта категории и его входных JSON."""

    key: str
    std_json: Path
    pushk_json: Path
    report_md: Path
    std_script: str
    pushk_script: str


def resolve_path(value: str | Path) -> Path:
    """Разрешить путь относительно корня проекта."""
    path = Path(value)
    return path if path.is_absolute() else PROJECT_ROOT / path


def load_stats(path: Path) -> dict:
    """Прочитать JSON-статистику категории."""
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"не удалось прочитать {path}: {exc}") from exc
    if not isinstance(data.get("results"), list):
        raise ValueError(f"в {path} отсутствует список results")
    return data


def _file_name(file_path: str) -> str:
    """Имя файла без каталога."""
    return Path(file_path).name


def _file_order(std_data: dict, pushk_data: dict) -> list[str]:
    """Список исходных файлов в порядке JSON стандартных архиваторов."""
    files = std_data.get("files") or []
    order = [_file_name(item["path"]) for item in files if item.get("path")]
    if not order:
        for data in (std_data, pushk_data):
            for row in data.get("results", []):
                name = _file_name(str(row.get("file", "")))
                if name and name not in order:
                    order.append(name)
    return order


def collect_files(std_data: dict, pushk_data: dict) -> tuple[list[str], dict]:
    """Собрать размеры: (список инструментов, данные по файлам)."""
    found_tools = set()
    results = {}
    for data in (std_data, pushk_data):
        for row in data.get("results", []):
            name = _file_name(str(row.get("file", "")))
            tool = str(row.get("tool", ""))
            if not name or not tool:
                continue
            found_tools.add(tool)
            out_bytes = row.get("out_bytes")
            results[(name, tool)] = out_bytes if row.get("status") == "OK" else None

    tools = [tool for tool in TOOL_ORDER if tool in found_tools]
    tools.extend(sorted(found_tools.difference(TOOL_ORDER)))

    files = {}
    for data in (std_data, pushk_data):
        for row in data.get("results", []):
            name = _file_name(str(row.get("file", "")))
            if name and (name not in files or not files[name]):
                files[name] = row.get("in_bytes")
        for item in data.get("files") or []:
            name = _file_name(str(item.get("path", "")))
            if name and item.get("bytes") is not None:
                files[name] = item.get("bytes")

    order = _file_order(std_data, pushk_data)
    rows = []
    for name in order:
        values = [code_span(name), fmt_bytes(files.get(name))]
        for tool in tools:
            value = results.get((name, tool))
            values.append(fmt_bytes(value) if value is not None else EMPTY_CELL)
        rows.append(values)
    return tools, rows


def build_markdown(std_data: dict, pushk_data: dict) -> list[str]:
    """Сформировать строки Markdown-отчёта: заголовок + строки файлов."""
    tools, rows = collect_files(std_data, pushk_data)
    headers = ["File", "Original", *tools]
    aligns = [ALIGN_LEFT, ALIGN_RIGHT] + [ALIGN_RIGHT] * len(tools)
    return format_table(headers, rows, aligns=aligns)


def parse_args(spec: StatSpec, argv=None) -> argparse.Namespace:
    """Разобрать параметры командной строки отчёта категории."""
    parser = argparse.ArgumentParser(
        description=(
            f"Сформировать Markdown-отчёт по статистике {spec.key} для "
            "стандартных архиваторов и PUSHK."
        )
    )
    parser.add_argument(
        "--std-json",
        default=str(spec.std_json),
        metavar="FILE",
        help="JSON статистики стандартных архиваторов",
    )
    parser.add_argument(
        "--pushk-json",
        default=str(spec.pushk_json),
        metavar="FILE",
        help="JSON статистики PUSHK",
    )
    parser.add_argument(
        "--report-md",
        default=str(spec.report_md),
        metavar="FILE",
        help=f"путь Markdown-отчёта (по умолчанию results/{spec.report_md.name})",
    )
    return parser.parse_args(argv)


def run_stat_cli(spec: StatSpec, argv=None) -> int:
    """Точка входа скрипта отчёта: прочитать JSON, записать Markdown."""
    args = parse_args(spec, argv)
    std_path = resolve_path(args.std_json)
    pushk_path = resolve_path(args.pushk_json)
    report_path = resolve_path(args.report_md)

    missing = [
        (path, script)
        for path, script in (
            (std_path, spec.std_script),
            (pushk_path, spec.pushk_script),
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

    lines = build_markdown(std_data, pushk_data)
    write_markdown_file(report_path, lines)
    print(f"report: {report_path}")
    return EXIT_OK


__all__ = [
    "StatSpec",
    "PUSHK_NAME",
    "TOOL_ORDER",
    "resolve_path",
    "load_stats",
    "collect_files",
    "build_markdown",
    "parse_args",
    "run_stat_cli",
]
