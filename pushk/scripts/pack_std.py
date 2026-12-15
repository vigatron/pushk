#!/usr/bin/env python3
"""Упаковка тестовых файлов benchmarks.md классическими архиваторами.

Оркестратор вызывает категорийные скрипты:
- pack_std_zxscr.py -> results/stat_std_zxscr.json
- pack_std_cells.py -> results/stat_std_cells.json
- pack_std_xsvf.py  -> results/stat_std_xsvf.json
- pack_std_bf16.py  -> results/stat_std_bf16.json

По их JSON формируются агрегированные отчёты:
`results/pack_rates_std.md`, `results/pack_std_report.csv`,
`results/pack_std_report.json`.
"""

import subprocess
import sys
from datetime import datetime
from pathlib import Path

from general.general_cli import (
    SourceEntryFilter,
    add_batch_args,
    add_common_pack_args,
    add_filter_args,
    add_report_args,
    select_tools,
)
from general.general_paths import resolve_path
from general.general_props import load_entries
from general.general_report import ReportGenerator, ReportMeta, RowResult, summarize
from general.general_stdarch import (
    EXIT_CONFIG,
    EXIT_FAILURES,
    EXIT_OK,
    STATUS_OK,
    ToolSpec,
)
from general.general_stdpack import (
    CATEGORIES,
    CATEGORY_ORDER,
    load_stat_json,
    matches_category,
    print_results,
)


# Каталог со скриптом (scripts/) и корень проекта.
SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent

# Подготовленные свойства исходных файлов.
PROPS_FILE = SCRIPT_DIR / "orig_data_props.json"

# Каталог результатов по умолчанию и имена отчётов.
DEFAULT_RESULTS_DIR = PROJECT_ROOT / "results"
REPORT_MD_NAME = "pack_rates_std.md"
REPORT_CSV_NAME = "pack_std_report.csv"
REPORT_JSON_NAME = "pack_std_report.json"


def parse_args(argv=None):
    """Разобрать параметры командной строки."""
    import argparse
    parser = argparse.ArgumentParser(
        description=(
            "Упаковка тестовых файлов benchmarks.md классическими архиваторами "
            "с максимальными настройками."
        )
    )
    parser.add_argument(
        "--props",
        default=str(PROPS_FILE),
        metavar="FILE",
        help=f"свойства исходных файлов (по умолчанию scripts/{PROPS_FILE.name})",
    )
    add_filter_args(parser)
    add_common_pack_args(parser)
    add_batch_args(parser)
    add_report_args(parser)
    return parser.parse_args(argv)


def build_category_command(
    spec,
    args,
    props_path: Path,
    results_root: Path,
) -> list[str]:
    """Собрать команду вызова категорийного скрипта."""
    cmd = [
        sys.executable,
        str(SCRIPT_DIR / spec.script_name),
        "--props", str(props_path),
        "--results", str(results_root),
        "--report-json", str(results_root / spec.json_name),
        "--jobs", str(args.jobs),
        "--timeout", str(args.timeout),
    ]
    for pattern in args.only:
        cmd.extend(["--only", pattern])
    if args.only_tools:
        cmd.extend(["--only-tools", args.only_tools])
    if args.skip_tools:
        cmd.extend(["--skip-tools", args.skip_tools])
    if args.keep:
        cmd.append("--keep")
    if args.dry_run:
        cmd.append("--dry-run")
    if args.fail_fast:
        cmd.append("--fail-fast")
    if args.no_verify:
        cmd.append("--no-verify")
    if args.verify_sha256:
        cmd.append("--verify-sha256")
    return cmd


def collect_rows(
    active_specs,
    results_root: Path,
    entries: list[dict],
    tools: list[ToolSpec],
) -> list[RowResult]:
    """Собрать строки результатов из JSON категорий в порядке отчёта."""
    by_key: dict[tuple[str, str], RowResult] = {}
    for spec in active_specs:
        payload = load_stat_json(results_root / spec.json_name)
        if payload is None:
            continue
        for item in payload.get("results", []):
            row = RowResult(
                file=item["file"],
                type=item["type"],
                tool=item["tool"],
                in_bytes=item["in_bytes"],
                out_bytes=item["out_bytes"],
                ratio_pct=item["ratio_pct"],
                seconds=item["seconds"],
                status=item["status"],
                rc=item["rc"],
                output=item["output"],
            )
            by_key[(row.file, row.tool)] = row

    rows: list[RowResult] = []
    for entry in entries:
        for spec in tools:
            row = by_key.get((entry["path"], spec.name))
            if row is not None:
                rows.append(row)
    return rows


def main(argv=None) -> int:
    """Точка входа: вызвать категорийные скрипты и сформировать отчёты."""
    args = parse_args(argv)

    if args.jobs < 1:
        print("--jobs должен быть >= 1", file=sys.stderr)
        return EXIT_CONFIG

    props_path = resolve_path(args.props, PROJECT_ROOT)
    entries = load_entries(props_path)
    entries = SourceEntryFilter(args.only, set(args.type))(entries)
    if not entries:
        print("Нет файлов, подходящих под фильтр --only/--type", file=sys.stderr)
        return EXIT_CONFIG

    try:
        tools = select_tools(args.only_tools, args.skip_tools)
    except ValueError as exc:
        print(str(exc), file=sys.stderr)
        return EXIT_CONFIG

    results_root = resolve_path(args.results, PROJECT_ROOT)
    results_root.mkdir(parents=True, exist_ok=True)

    active_specs = [
        CATEGORIES[key]
        for key in CATEGORY_ORDER
        if any(matches_category(entry, CATEGORIES[key]) for entry in entries)
    ]
    if not active_specs:
        print("Не найдено категорий для выбранных файлов", file=sys.stderr)
        return EXIT_CONFIG

    failed = False
    config_error = False
    ran_specs = []
    for spec in active_specs:
        print(f"=== Категория {spec.key}: {spec.script_name} ===", flush=True)
        cmd = build_category_command(spec, args, props_path, results_root)
        rc = subprocess.run(cmd).returncode
        ran_specs.append(spec)
        if rc == EXIT_CONFIG:
            config_error = True
        elif rc != EXIT_OK:
            failed = True
        if rc != EXIT_OK and args.fail_fast:
            break

    if args.dry_run:
        if config_error:
            return EXIT_CONFIG
        return EXIT_FAILURES if failed else EXIT_OK

    if config_error:
        return EXIT_CONFIG

    all_rows = collect_rows(ran_specs, results_root, entries, tools)
    generated = datetime.now().isoformat(timespec="seconds")
    summary = summarize(all_rows, tools)
    meta = ReportMeta(
        generated=generated,
        props=_rel_path(props_path, PROJECT_ROOT),
        results_dir=_rel_path(results_root, PROJECT_ROOT),
        summary=summary,
    )
    report_gen = ReportGenerator(entries, all_rows, tools, meta)

    report_md = (
        resolve_path(args.report_md, PROJECT_ROOT)
        if args.report_md
        else results_root / REPORT_MD_NAME
    )
    report_gen.write_markdown(report_md)

    report_paths = [report_md]
    if not args.no_csv:
        csv_path = results_root / REPORT_CSV_NAME
        report_gen.write_csv(csv_path)
        report_paths.append(csv_path)
    if not args.no_json:
        json_path = results_root / REPORT_JSON_NAME
        report_gen.write_json(json_path)
        report_paths.append(json_path)

    print_results(entries, all_rows, tools, summary, report_paths)

    problems = [row for row in all_rows if row.status != STATUS_OK]
    return EXIT_FAILURES if (failed or problems) else EXIT_OK


def _rel_path(path: Path, project_root: Path) -> str:
    """Путь относительно корня проекта, если он внутри проекта."""
    return (
        str(path.relative_to(project_root))
        if path.is_relative_to(project_root)
        else str(path)
    )


if __name__ == "__main__":
    sys.exit(main())
