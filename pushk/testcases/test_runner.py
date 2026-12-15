#!/usr/bin/env python3
"""Общее ядро запуска тестов проекта.

Для каждого выбранного теста в каталоге testcases (testcase_<xx>_<name>):
  1. выполняется чистая сборка (build/ удаляется, затем cmake configure + build);
  2. тест запускается через ctest, анализируется код возврата.

Точки входа test_classes.py / test_external.py / test_all.py задают только
диапазон ID тестов, заголовок и префикс файла отчёта; вся логика — здесь.

Отчёт с результатами (с датой) сохраняется в testcases/test_results/ только
если все выбранные тесты прошли. Если хотя бы один тест упал (сборка или
запуск) — возвращается код 1, файл отчёта не сохраняется.
"""

import re
import shutil
import subprocess
from datetime import datetime
from pathlib import Path

# Каталог со скрипта (testcases/) и папка отчётов внутри него.
SCRIPT_DIR = Path(__file__).resolve().parent
TEST_RESULTS_DIR = SCRIPT_DIR / "test_results"

# Известная классификация тестов: 01-10 — классы, 11-17 — external tools.
# Каталоги вне этого диапазона требуют явной классификации, а не молча попадают
# в какой-либо набор.
KNOWN_MIN_ID = 1
KNOWN_MAX_ID = 17

_TESTCASE_RE = re.compile(r"^testcase_(\d+)_")


def parse_test_id(name):
    """Вернуть числовой ID из имени testcase_<xx>_<name> или None."""
    match = _TESTCASE_RE.match(name)
    return int(match.group(1)) if match else None


def find_tests(min_id, max_id):
    """Вернуть каталоги тестов с ID в [min_id, max_id], отсортированные по ID."""
    found = []
    for p in SCRIPT_DIR.iterdir():
        if not (p.is_dir() and p.name.startswith("testcase_") and (p / "CMakeLists.txt").is_file()):
            continue
        test_id = parse_test_id(p.name)
        if test_id is None or not (KNOWN_MIN_ID <= test_id <= KNOWN_MAX_ID):
            print(f"Предупреждение: тест вне классификации {KNOWN_MIN_ID:02d}-{KNOWN_MAX_ID} "
                  f"пропущен: {p.name}")
            continue
        if min_id <= test_id <= max_id:
            found.append((test_id, p))
    found.sort(key=lambda item: (item[0], item[1].name))
    return [p for _, p in found]


def run(cmd, cwd=None):
    """Запустить команду, вернуть (returncode, combined_output)."""
    proc = subprocess.run(
        cmd,
        cwd=cwd,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    return proc.returncode, proc.stdout


def build_and_test(test_dir):
    """Чистая сборка и запуск одного теста.

    Возвращает (ok: bool, detail: str).
    """
    build_dir = test_dir / "build"

    # Чистая сборка: удаляем существующий build/.
    if build_dir.exists():
        shutil.rmtree(build_dir)

    # Конфигурация.
    rc, out = run(["cmake", "-S", str(test_dir), "-B", str(build_dir)])
    if rc != 0:
        return False, f"cmake configure failed (code {rc})\n{out}"

    # Сборка.
    rc, out = run(["cmake", "--build", str(build_dir)])
    if rc != 0:
        return False, f"cmake build failed (code {rc})\n{out}"

    # Запуск через ctest.
    rc, out = run(
        ["ctest", "--test-dir", str(build_dir), "--output-on-failure"]
    )
    if rc != 0:
        return False, f"ctest failed (code {rc})\n{out}"

    return True, "ok"


def run_suite(min_id, max_id, title, report_prefix):
    """Собрать и запустить тесты с ID в [min_id, max_id].

    Отчёт пишется в testcases/test_results/<report_prefix>_<дата>.txt только
    при полном успехе. Возвращает код завершения: 0 — все тесты прошли, 1 — иначе.
    """
    tests = find_tests(min_id, max_id)
    if not tests:
        print("Тесты не найдены в", SCRIPT_DIR)
        return 1

    total = len(tests)
    results = []  # список (name, ok, detail)
    all_ok = True

    print(f"Найдено тестов: {total}")
    for i, test_dir in enumerate(tests, start=1):
        name = test_dir.name
        print(f"[{i}/{total}] BUILD+RUN {name} ...", flush=True)
        ok, detail = build_and_test(test_dir)
        results.append((name, ok, detail))
        status = "PASS" if ok else "FAIL"
        print(f"[{i}/{total}] {status} {name}", flush=True)
        if not ok:
            all_ok = False

    # Отчёт формируется в памяти; на диск пишется только при полном успехе.
    now = datetime.now()
    lines = [
        title,
        f"Дата: {now.strftime('%Y-%m-%d %H:%M:%S')}",
        f"Всего тестов: {total}",
        "",
    ]
    for name, ok, _detail in results:
        lines.append(f"[{'PASS' if ok else 'FAIL'}] {name}")
    lines.append("")
    lines.append(f"Итог: {'ВСЕ ТЕСТЫ ПРОШЛИ' if all_ok else 'ЕСТЬ ПАДАЮЩИЕ ТЕСТЫ'}")

    report = "\n".join(lines) + "\n"

    if not all_ok:
        # Провал: печатаем детали в консоль, файл НЕ сохраняем.
        print("\n=== ОТЧЁТ (не сохранён, есть провалы) ===")
        print(report)
        for name, ok, detail in results:
            if not ok:
                print(f"--- {name} ---\n{detail}")
        return 1

    # Успех: сохраняем файл с датой в testcases/test_results/.
    TEST_RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    report_path = TEST_RESULTS_DIR / f"{report_prefix}_{now.strftime('%Y-%m-%d_%H%M%S')}.txt"
    report_path.write_text(report, encoding="utf-8")
    print(f"\n{report}")
    print(f"Отчёт сохранён: {report_path}")
    return 0
