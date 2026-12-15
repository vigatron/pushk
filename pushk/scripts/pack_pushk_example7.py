#!/usr/bin/env python3
"""Пример 7: упаковка PUSHK для data/cells/example7.cells.

Результат: results/cells/example7.cells/example7.pushk
Логи: tmp/pushk2/packtests/example7/ (каталог создаёт сама утилита).
Параметры -S/-B/-cd не задаются — действуют значения утилиты по умолчанию.
"""

import sys

from general.general_pushk import DEFAULT_LOGFOLDER, PROJECT_ROOT, run_pushk

# Исходный файл и результат по умолчанию (читаются пакетными скриптами).
SRCFILE = PROJECT_ROOT / "data" / "cells" / "example7.cells"
DSTFILE = PROJECT_ROOT / "results" / "cells" / "example7.cells" / "example7.pushk"

# Логи утилиты — в отдельную подпапку на файл, чтобы логи разных файлов
# не смешивались.
LOGFOLDER = DEFAULT_LOGFOLDER / "example7"


def main(quiet: bool = False) -> int:
    """Упаковать файл; `quiet=True` — без эха команды и лога утилиты."""
    return run_pushk(srcfile=SRCFILE, dstfile=DSTFILE,
                     logfolder=LOGFOLDER, quiet=quiet)


if __name__ == "__main__":
    sys.exit(main())
