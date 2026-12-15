#!/usr/bin/env python3
"""Сводный отчёт сравнения стандартных архиваторов и PUSHK для cells.

Читает JSON-статистику `results/stat_std_cells.json` и
`results/stat_pushk_cells.json` и формирует компактный Markdown-отчёт
`results/stat_cells.md`: таблица «File / Original / PUSHK / архиваторы»
с одной строкой на исходный файл. Логика отчёта — в `general/general_stat.py`.
"""

import sys
from pathlib import Path

from general.general_stat import StatSpec, run_stat_cli

RESULTS_DIR = Path(__file__).resolve().parent.parent / "results"

SPEC = StatSpec(
    key="cells",
    std_json=RESULTS_DIR / "stat_std_cells.json",
    pushk_json=RESULTS_DIR / "stat_pushk_cells.json",
    report_md=RESULTS_DIR / "stat_cells.md",
    std_script="pack_std_cells.py",
    pushk_script="pack_pushk_cells.py",
)


def main(argv=None) -> int:
    return run_stat_cli(SPEC, argv)


if __name__ == "__main__":
    sys.exit(main())
