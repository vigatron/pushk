#!/usr/bin/env python3
"""Упаковка data/fpga/*.xsvf стандартными архиваторами (максимальные настройки).

Результат статистики по умолчанию: results/stat_std_xsvf.json.
"""

import sys
from pathlib import Path

from general.general_stdpack import CATEGORIES, run_category_cli

PROJECT_ROOT = Path(__file__).resolve().parent.parent


def main(argv=None) -> int:
    return run_category_cli(CATEGORIES["xsvf"], argv, PROJECT_ROOT)


if __name__ == "__main__":
    sys.exit(main())
