#!/usr/bin/env python3
"""Сводный отчёт сравнения стандартных архиваторов и PUSHK для bf16.

Читает JSON-статистику `results/stat_std_bf16.json` и
`results/stat_pushk_bf16.json` и формирует компактный Markdown-отчёт
`results/stat_bf16.md`: таблица «File / Original / PUSHK / архиваторы»
с одной строкой на исходный файл (`data/vectors/*.bf16`).
Логика отчёта — в `general/general_stat.py`.
"""

import sys
from pathlib import Path

from general.general_stat import StatSpec, run_stat_cli

RESULTS_DIR = Path(__file__).resolve().parent.parent / "results"

SPEC = StatSpec(
    key="bf16",
    std_json=RESULTS_DIR / "stat_std_bf16.json",
    pushk_json=RESULTS_DIR / "stat_pushk_bf16.json",
    report_md=RESULTS_DIR / "stat_bf16.md",
    std_script="pack_std_bf16.py",
    pushk_script="pack_pushk_vectors.py",
)


def main(argv=None) -> int:
    return run_stat_cli(SPEC, argv)


if __name__ == "__main__":
    sys.exit(main())
