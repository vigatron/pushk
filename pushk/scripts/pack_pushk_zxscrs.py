#!/usr/bin/env python3
"""Пакетная упаковка PUSHK всех файлов `data/zx/*.scr`.

Для каждого файла вызывается `general_pushk.run_pushk` с хинтом
`-userhint-vhzxscr` (подхватывается по расширению). Результаты:
`results/zx/<файл>.scr/<stem>.pushk` (перезаписываются при каждом
прогоне, рядом с архивами `pack_std_zxscr.py`). Статистика прогона
сохраняется в `results/stat_pushk_zxscr.json` (схема как у
`stat_std_zxscr.json`).

Код возврата: `0` — все файлы упакованы, `1` — был сбой или результат
не создан, `2` — ошибка конфигурации (нет бинаря или исходных файлов).
"""

import argparse
import json
import sys
import time
from datetime import datetime
from pathlib import Path

from general.general_pushk import (
    DEFAULT_LOGFOLDER,
    PROJECT_ROOT,
    build_pushk_report,
    rel_path,
    run_pushk,
)

DATA_DIR = PROJECT_ROOT / "data" / "zx"
RESULTS_DIR = PROJECT_ROOT / "results" / "zx"
DEFAULT_REPORT_JSON = PROJECT_ROOT / "results" / "stat_pushk_zxscr.json"


def find_sources(data_dir: Path = DATA_DIR) -> list[Path]:
    """Найти исходные .scr в стабильном порядке."""
    return sorted(data_dir.glob("*.scr"))


def target_for(srcfile: Path) -> Path:
    """Путь результата .pushk для исходного SCR."""
    return RESULTS_DIR / srcfile.name / f"{srcfile.stem}.pushk"


def logfolder_for(srcfile: Path) -> Path:
    """Каталог логов утилиты для исходного SCR."""
    return DEFAULT_LOGFOLDER / srcfile.stem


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
    """Упаковать все SCR, напечатать таблицу и записать JSON-отчёт."""
    parser = argparse.ArgumentParser(
        description="Пакетная упаковка PUSHK всех файлов data/zx/*.scr.",
    )
    parser.add_argument(
        "--dry-run", action="store_true",
        help="показать команды, ничего не запуская",
    )
    parser.add_argument(
        "--report-json",
        default=str(DEFAULT_REPORT_JSON),
        metavar="FILE",
        help="путь JSON-отчёта (по умолчанию results/stat_pushk_zxscr.json)",
    )
    args = parser.parse_args(argv)

    sources = find_sources()
    if not sources:
        print(f"error: нет файлов *.scr в {DATA_DIR}", file=sys.stderr)
        return 2

    if args.dry_run:
        failures = 0
        for srcfile in sources:
            rc = run_pushk(
                srcfile=srcfile,
                dstfile=target_for(srcfile),
                logfolder=logfolder_for(srcfile),
                dry_run=True,
            )
            failures += rc != 0
        return 1 if failures else 0

    print(f"{'файл':<24}{'вход':>8}{'pushk':>8}{'ratio':>8}{'rc':>4}")
    total_src = total_dst = ok = 0
    failed = False
    rows = []
    for srcfile in sources:
        dstfile = target_for(srcfile)
        logfolder = logfolder_for(srcfile)
        started = time.monotonic()
        rc = run_pushk(
            srcfile=srcfile,
            dstfile=dstfile,
            logfolder=logfolder,
            quiet=True,
        )
        seconds = round(time.monotonic() - started, 2)
        src_size = file_size(srcfile)
        dst_size = file_size(dstfile)
        produced = rc == 0 and dst_size > 0
        status = "OK" if produced else "FAIL"
        if produced:
            total_src += src_size
            total_dst += dst_size
            ok += 1
        else:
            failed = True
            print(f"error: {srcfile.name}: нет результата ({dstfile})",
                  file=sys.stderr)
        rows.append({
            "file": rel_path(srcfile),
            "type": "ZXSCR",
            "tool": "pushk",
            "in_bytes": src_size,
            "out_bytes": dst_size if produced else None,
            "ratio_pct": (
                round(100.0 * dst_size / src_size, 2)
                if produced and src_size else None
            ),
            "seconds": seconds,
            "status": status,
            "rc": rc,
            "output": rel_path(dstfile) if produced else "",
        })
        print(f"{srcfile.name:<24}{src_size:>8}{dst_size:>8}"
              f"{ratio(dst_size, src_size):>8}{rc:>4}")

    print(f"итого {ok}/{len(sources)}, {total_src} -> {total_dst} байт "
          f"({ratio(total_dst, total_src)})")

    report_path = Path(args.report_json)
    if not report_path.is_absolute():
        report_path = PROJECT_ROOT / report_path
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report = build_pushk_report(
        rows, "zxscr", datetime.now().isoformat(timespec="seconds")
    )
    report_path.write_text(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    print(f"отчёт: {report_path}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
