#!/usr/bin/env python3
"""Упаковка data/zx/*.scr стандартными архиваторами (максимальные настройки).

Результат статистики по умолчанию: results/stat_std_zxscr.json.
"""

import sys
from pathlib import Path

from general.general_stdpack import CATEGORIES, run_category_cli

PROJECT_ROOT = Path(__file__).resolve().parent.parent


def main(argv=None) -> int:
    return run_category_cli(CATEGORIES["zxscr"], argv, PROJECT_ROOT)


if __name__ == "__main__":
    sys.exit(main())
