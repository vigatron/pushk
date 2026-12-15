#!/usr/bin/env python3
"""Запуск тестов external tools: testcase_11 ... testcase_17.

Тесты классов (testcase_01 ... testcase_10) этим скриптом не запускаются,
для них предназначен test_classes.py. Общая логика — в test_runner.py.

Предпосылка: утилиты должны быть предварительно собраны в extapps/_build/
(см. extapps/build_tools.py). Если бинарь утилиты отсутствует, C++-тест
печатает "skipped" и может завершиться с кодом 0 — следите за выводом.
"""

import sys

from test_runner import run_suite


def main():
    """Запустить набор тестов external tools (ID 11-17)."""
    return run_suite(
        11,
        17,
        "Результаты тестов external tools pushk2",
        "test_results_external",
    )


if __name__ == "__main__":
    sys.exit(main())
