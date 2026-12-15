#!/usr/bin/env python3
"""Пример 8: упаковка PUSHK для data/cells/example8.cells.

Результат: results/cells/example8.cells/example8.pushk
Логи: tmp/pushk2/packtests/example8/ (каталог создаёт сама утилита).
Параметры -S/-B/-cd не задаются — действуют значения утилиты по умолчанию.
"""

import sys

from general.general_pushk import DEFAULT_LOGFOLDER, PROJECT_ROOT, run_pushk

# Исходный файл и результат по умолчанию (читаются пакетными скриптами).
SRCFILE = PROJECT_ROOT / "data" / "cells" / "example8.cells"
DSTFILE = PROJECT_ROOT / "results" / "cells" / "example8.cells" / "example8.pushk"

# Логи утилиты — в отдельную подпапку на файл, чтобы логи разных файлов
# не смешивались.
LOGFOLDER = DEFAULT_LOGFOLDER / "example8"


def main(quiet: bool = False) -> int:
    """Упаковать файл; `quiet=True` — без эха команды и лога утилиты."""
    return run_pushk(srcfile=SRCFILE, dstfile=DSTFILE,
                     logfolder=LOGFOLDER, quiet=quiet)


if __name__ == "__main__":
    sys.exit(main())
