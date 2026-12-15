#!/usr/bin/env python3
"""Упаковка data/vectors/*.bf16 стандартными архиваторами (максимальные настройки).

Результат статистики по умолчанию: results/stat_std_bf16.json.
"""

import sys
from pathlib import Path

from general.general_stdpack import CATEGORIES, run_category_cli

PROJECT_ROOT = Path(__file__).resolve().parent.parent


def main(argv=None) -> int:
    return run_category_cli(CATEGORIES["bf16"], argv, PROJECT_ROOT)


if __name__ == "__main__":
    sys.exit(main())
