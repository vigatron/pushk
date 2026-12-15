#!/usr/bin/env python3
"""Пример a: упаковка PUSHK для data/vectors/qwen3.5-0.8b-vec-1024.bf16.

Результат: results/vectors/qwen3.5-0.8b-vec-1024.bf16/qwen3.5-0.8b-vec-1024.bf16.pushk
Логи: tmp/pushk2/packtests/qwen3.5-0.8b-vec-1024/ (каталог создаёт сама утилита).
Параметры -S/-B/-cd не задаются — действуют значения утилиты по умолчанию.
"""

import sys

from general.general_pushk import DEFAULT_LOGFOLDER, PROJECT_ROOT, run_pushk

# Исходный файл и результат по умолчанию (читаются пакетными скриптами).
SRCFILE = PROJECT_ROOT / "data" / "vectors" / "qwen3.5-0.8b-vec-1024.bf16"
DSTFILE = (PROJECT_ROOT / "results" / "vectors" / "qwen3.5-0.8b-vec-1024.bf16"
           / "qwen3.5-0.8b-vec-1024.bf16.pushk")

# Логи утилиты — в отдельную подпапку на файл, чтобы логи разных файлов
# не смешивались.
LOGFOLDER = DEFAULT_LOGFOLDER / "qwen3.5-0.8b-vec-1024"


def main(quiet: bool = False) -> int:
    """Упаковать файл; `quiet=True` — без эха команды и лога утилиты."""
    return run_pushk(srcfile=SRCFILE, dstfile=DSTFILE,
                     logfolder=LOGFOLDER, quiet=quiet)


if __name__ == "__main__":
    sys.exit(main())
