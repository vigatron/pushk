#!/usr/bin/env python3
"""Пакетная упаковка PUSHK всех файлов `data/vectors/*.bf16`.

Скрипт переиспользует одиночные обёртки `pack_pushk_vectors_a..d.py`:
для каждой вызывается её `main(quiet=True)`, затем собирается таблица
размеров. Результаты: `results/vectors/<файл>.bf16/<stem>.bf16.pushk`
(перезаписываются при каждом прогоне). Статистика прогона сохраняется в
`results/stat_pushk_bf16.json` (схема как у `stat_std_bf16.json`).

Код возврата: `0` — все файлы упакованы, `1` — был сбой или результат
не создан, `2` — ошибка конфигурации (нет бинаря).
"""

import argparse
import json
import sys
import time
from datetime import datetime
from pathlib import Path

import pack_pushk_vectors_a as pack_vectors_a
import pack_pushk_vectors_b as pack_vectors_b
import pack_pushk_vectors_c as pack_vectors_c
import pack_pushk_vectors_d as pack_vectors_d
from general.general_pushk import (
    PROJECT_ROOT,
    build_pushk_report,
    rel_path,
    run_pushk,
)

# Обёртки в порядке прогона.
PACKERS = (pack_vectors_a, pack_vectors_b, pack_vectors_c, pack_vectors_d)

DEFAULT_REPORT_JSON = PROJECT_ROOT / "results" / "stat_pushk_bf16.json"


def file_size(path) -> int:
    """Размер файла в байтах, 0 если файла нет."""
    try:
        return path.stat().st_size
    except OSError:
        return 0


def ratio(size: int, total: int) -> str:
    """Доля размера от исходного в процентах."""
    return f"{100.0 * size / total:.1f}%" if total else "-"


def main(argv=None) -> int:
    """Прогнать все обёртки, напечатать таблицу и записать JSON-отчёт."""
    parser = argparse.ArgumentParser(
        description="Пакетная упаковка PUSHK всех файлов data/vectors/*.bf16.",
    )
    parser.add_argument(
        "--dry-run", action="store_true",
        help="показать команды, ничего не запуская",
    )
    parser.add_argument(
        "--report-json",
        default=str(DEFAULT_REPORT_JSON),
        metavar="FILE",
        help="путь JSON-отчёта (по умолчанию results/stat_pushk_bf16.json)",
    )
    args = parser.parse_args(argv)

    if args.dry_run:
        failures = 0
        for packer in PACKERS:
            rc = run_pushk(
                srcfile=packer.SRCFILE,
                dstfile=packer.DSTFILE,
                logfolder=packer.LOGFOLDER,
                dry_run=True,
            )
            failures += rc != 0
        return 1 if failures else 0

    print(f"{'файл':<44}{'вход':>8}{'pushk':>8}{'ratio':>8}{'rc':>4}")
    total_src = total_dst = ok = 0
    failed = False
    rows = []
    for packer in PACKERS:
        started = time.monotonic()
        rc = packer.main(quiet=True)
        seconds = round(time.monotonic() - started, 2)
        src_size = file_size(packer.SRCFILE)
        dst_size = file_size(packer.DSTFILE)
        produced = rc == 0 and dst_size > 0
        status = "OK" if produced else "FAIL"
        if produced:
            total_src += src_size
            total_dst += dst_size
            ok += 1
        else:
            failed = True
            print(f"error: {packer.SRCFILE.name}: нет результата ({packer.DSTFILE})",
                  file=sys.stderr)
        rows.append({
            "file": rel_path(packer.SRCFILE),
            "type": "BF16",
            "tool": "pushk",
            "in_bytes": src_size,
            "out_bytes": dst_size if produced else None,
            "ratio_pct": (
                round(100.0 * dst_size / src_size, 2) if produced and src_size else None
            ),
            "seconds": seconds,
            "status": status,
            "rc": rc,
            "output": rel_path(packer.DSTFILE) if produced else "",
        })
        print(f"{packer.SRCFILE.name:<44}{src_size:>8}{dst_size:>8}"
              f"{ratio(dst_size, src_size):>8}{rc:>4}")

    print(f"итого {ok}/{len(PACKERS)}, {total_src} -> {total_dst} байт "
          f"({ratio(total_dst, total_src)})")

    report_path = Path(args.report_json)
    if not report_path.is_absolute():
        report_path = PROJECT_ROOT / report_path
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report = build_pushk_report(
        rows, "bf16", datetime.now().isoformat(timespec="seconds")
    )
    report_path.write_text(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    print(f"отчёт: {report_path}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
