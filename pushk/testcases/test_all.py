#!/usr/bin/env python3
"""Историческая точка входа запуска тестов (сохранена для совместимости).

Выполняет только тесты классов testcase_01 ... testcase_10, без тестов
external tools фильтров (testcase_11 ... testcase_17 — для них
test_external.py). Полностью делегирует в test_classes.py, поэтому
поведение и файл отчёта совпадают с ним. Общая логика — в test_runner.py.
"""

import sys

from test_classes import main

if __name__ == "__main__":
    sys.exit(main())
