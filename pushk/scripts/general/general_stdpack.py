#!/usr/bin/env python3
"""Общая логика упаковки одной категории данных стандартными архиваторами.

Категорийные скрипты `pack_std_<категория>.py` являются тонкими обёртками:
они выбирают файлы своего типа/каталога из `orig_data_props.json`, запускают
упаковщики с максимальными настройками и сохраняют статистику в
`results/stat_std_<категория>.json`.
"""

import argparse
import json
import shutil
import sys
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path
from typing import Iterable

from general.general_batch import BatchProcessor, BatchRunner
from general.general_cli import (
    SourceEntryFilter,
    add_batch_args,
    add_common_pack_args,
    select_tools,
)
from general.general_markdown import fmt_bytes, print_table
from general.general_paths import ResultLayout, resolve_path
from general.general_props import load_entries
from general.general_report import ReportGenerator, ReportMeta, ratio_matrix, summarize
from general.general_stdarch import (
    EXIT_CONFIG,
    EXIT_FAILURES,
    EXIT_OK,
    STATUS_OK,
    ToolSpec,
    build_command,
)

SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent.parent
PROPS_FILE = SCRIPT_DIR.parent / "orig_data_props.json"


@dataclass(frozen=True)
class CategorySpec:
    """Описание категории файлов и её скрипта."""

    key: str
    type_name: str
    data_prefix: tuple[str, str]
    script_name: str
    json_name: str


CATEGORIES = {
    "zxscr": CategorySpec(
        key="zxscr",
        type_name="ZXSCR",
        data_prefix=("data", "zx"),
        script_name="pack_std_zxscr.py",
        json_name="stat_std_zxscr.json",
    ),
    "cells": CategorySpec(
        key="cells",
        type_name="CELLS",
        data_prefix=("data", "cells"),
        script_name="pack_std_cells.py",
        json_name="stat_std_cells.json",
    ),
    "xsvf": CategorySpec(
        key="xsvf",
        type_name="XSVF",
        data_prefix=("data", "fpga"),
        script_name="pack_std_xsvf.py",
        json_name="stat_std_xsvf.json",
    ),
    "bf16": CategorySpec(
        key="bf16",
        type_name="BF16",
        data_prefix=("data", "vectors"),
        script_name="pack_std_bf16.py",
        json_name="stat_std_bf16.json",
    ),
}

CATEGORY_ORDER = ("zxscr", "cells", "xsvf", "bf16")


def matches_category(entry: dict, spec: CategorySpec) -> bool:
    """Проверить, относится ли запись props к категории."""
    if str(entry.get("type", "")).upper() != spec.type_name:
        return False
    path = Path(entry["path"])
    return path.parts[: len(spec.data_prefix)] == spec.data_prefix


def parse_category_args(spec: CategorySpec, argv=None) -> argparse.Namespace:
    """Разобрать параметры командной строки категорийного скрипта."""
    parser = argparse.ArgumentParser(
        description=(
            f"Упаковка файлов категории {spec.key} ({spec.type_name}) "
            "классическими архиваторами с максимальными настройками."
        )
    )
    parser.add_argument(
        "--props",
        default=str(PROPS_FILE),
        metavar="FILE",
        help=f"свойства исходных файлов (по умолчанию scripts/{PROPS_FILE.name})",
    )
    parser.add_argument(
        "--only",
        action="append",
        default=[],
        metavar="SUBSTR",
        help="упаковывать только файлы, путь которых содержит подстроку (можно повторять)",
    )
    parser.add_argument(
        "--report-json",
        default="",
        metavar="FILE",
        help=(
            "путь JSON-отчёта "
            f"(по умолчанию <results>/{spec.json_name})"
        ),
    )
    add_common_pack_args(parser)
    add_batch_args(parser)
    return parser.parse_args(argv)


def print_dry_run(
    entries: list[dict],
    tools: list[ToolSpec],
    results_root: Path,
    project_root: Path,
) -> None:
    """Напечатать планируемые каталоги и команды (для --dry-run)."""
    layout = ResultLayout(project_root, results_root)
    for idx, entry in enumerate(entries, start=1):
        file_dir = layout.target_dir(entry)
        stem = layout.stem(entry)
        src_name = layout.source_basename(entry)
        print(f"[{idx}/{len(entries)}] {entry['path']} -> {file_dir}")
        for spec in tools:
            out_path = file_dir / f"{stem}{spec.ext}"
            if shutil.which(spec.name) is None:
                print(f"    SKIP {spec.name}: утилита не найдена в PATH")
                continue
            cmd = build_command(spec, src_name, out_path)
            print(f"    $ {' '.join(cmd)}")


def print_results(
    entries: list[dict],
    rows: list,
    tools: list[ToolSpec],
    summary: list,
    report_paths: Iterable[Path],
) -> None:
    """Напечатать матрицу коэффициентов, сводку и список ошибок."""
    print()
    print("Коэффициент сжатия (% от исходного размера):")
    print_table(
        ["#", "Файл", "Тип", "Вход, Б"] + [spec.name for spec in tools],
        [
            [str(idx), entry["path"], entry["type"], fmt_bytes(entry["bytes"])]
            + ratio_matrix([entry], rows, tools)[0][3:]
            for idx, entry in enumerate(entries, start=1)
        ],
        right_align_from=3,
    )

    print()
    print("Итоги по упаковщикам:")
    print_table(
        ["Упаковщик", "OK", "Сбои", "Сумма выход, Б", "Коэфф.", "Экономия"],
        [
            [
                item.tool,
                str(item.ok),
                str(item.failed),
                fmt_bytes(item.total_out),
                f"{item.coefficient:.3f}x" if item.coefficient else "—",
                f"{item.savings_pct:.2f}%" if item.savings_pct is not None else "—",
            ]
            for item in summary
        ],
        right_align_from=1,
    )

    problems = [row for row in rows if row.status != STATUS_OK]
    if problems:
        print()
        print("Ошибки:")
        seen_verify = set()
        for row in problems:
            if row.status == "VERIFY-FAIL":
                if row.file in seen_verify:
                    continue
                seen_verify.add(row.file)
                print(f"  {row.file}: {row.status}")
            else:
                print(f"  {row.file}: {row.tool} — {row.status}")

    report_paths = list(report_paths)
    if report_paths:
        print()
        print("Отчёты:")
        for path in report_paths:
            print(f"  {path}")


def run_category_cli(
    category: CategorySpec,
    argv=None,
    project_root: Path = PROJECT_ROOT,
) -> int:
    """Точка входа категорийного скрипта."""
    args = parse_category_args(category, argv)
    if args.jobs < 1:
        print("--jobs должен быть >= 1", file=sys.stderr)
        return EXIT_CONFIG

    props_path = resolve_path(args.props, project_root)
    entries = load_entries(props_path)
    only_filter = SourceEntryFilter(args.only, set())
    entries = [
        entry
        for entry in entries
        if matches_category(entry, category) and only_filter([entry])
    ]
    if not entries:
        print(
            f"Нет файлов категории {category.key} ({category.type_name}), "
            "подходящих под фильтр --only"
        )
        return EXIT_CONFIG

    try:
        tools = select_tools(args.only_tools, args.skip_tools)
    except ValueError as exc:
        print(str(exc), file=sys.stderr)
        return EXIT_CONFIG

    results_root = resolve_path(args.results, project_root)
    results_root.mkdir(parents=True, exist_ok=True)

    if args.dry_run:
        print_dry_run(entries, tools, results_root, project_root)
        return EXIT_OK

    processor = BatchProcessor(
        tools=tools,
        results_root=results_root,
        project_root=project_root,
        timeout=args.timeout,
        keep=args.keep,
        verify=not args.no_verify,
        verify_sha256=args.verify_sha256,
    )
    runner = BatchRunner(processor)
    all_rows = runner.run(entries, jobs=args.jobs, fail_fast=args.fail_fast)

    generated = datetime.now().isoformat(timespec="seconds")
    summary = summarize(all_rows, tools)
    meta = ReportMeta(
        generated=generated,
        props=_rel_path(props_path, project_root),
        results_dir=_rel_path(results_root, project_root),
        summary=summary,
        category=category.key,
    )
    report_gen = ReportGenerator(entries, all_rows, tools, meta)

    json_path = (
        resolve_path(args.report_json, project_root)
        if args.report_json
        else results_root / category.json_name
    )
    report_gen.write_json(json_path)

    print_results(entries, all_rows, tools, summary, [json_path])
    problems = [row for row in all_rows if row.status != STATUS_OK]
    return EXIT_FAILURES if problems else EXIT_OK


def _rel_path(path: Path, project_root: Path) -> str:
    """Путь относительно корня проекта, если он внутри проекта."""
    return (
        str(path.relative_to(project_root))
        if path.is_relative_to(project_root)
        else str(path)
    )


def load_stat_json(path: Path) -> dict | None:
    """Прочитать JSON-статистику категории, если файл существует."""
    if not path.is_file():
        return None
    return json.loads(path.read_text(encoding="utf-8"))


__all__ = [
    "CategorySpec",
    "CATEGORIES",
    "CATEGORY_ORDER",
    "matches_category",
    "parse_category_args",
    "print_dry_run",
    "print_results",
    "run_category_cli",
    "load_stat_json",
]
