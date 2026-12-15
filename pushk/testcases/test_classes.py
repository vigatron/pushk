#!/usr/bin/env python3
"""Запуск тестов классов проекта: testcase_01 ... testcase_10.

Сюда входят в том числе testcase_06_exttoolspath (тестирует класс
VHExternalToolsPath — путь к инструментам, а не конкретную утилиту),
testcase_07_crc32 (тестирует класс VHPack81CRC32) и
testcase_08 ... testcase_10 (reserved-заглушки).

External tools фильтры (testcase_11 ... testcase_17) этим скриптом не запускаются,
для них предназначен test_external.py. Общая логика — в test_runner.py.
"""

import sys

from test_runner import run_suite


def main():
    """Запустить набор тестов классов (ID 01-10)."""
    return run_suite(
        1,
        10,
        "Результаты тестов классов pushk2",
        "test_results_classes",
    )


if __name__ == "__main__":
    sys.exit(main())
