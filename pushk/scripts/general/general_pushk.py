#!/usr/bin/env python3
"""Общий хелпер вызова компрессора PUSHK (`build/pushk2`).

Модуль используется скриптами-примерами `pack_pushk_example< N >.py`
и может вызываться напрямую из командной строки:

    python3 scripts/general/general_pushk.py \
        -srcfile data/cells/example7.cells \
        -dstfile results/cells/example7.cells/example7.pushk

Обязательные параметры утилиты формируются всегда: `-pack`, `-srcfile`,
`-dstfile`, `-logfolder`. Параметры `-S`, `-B`, `-cd` передаются только
если заданы явно, иначе действуют значения утилиты по умолчанию
(1024 / 1024 / 0). Хинт типа файла выводится из расширения (`-userhint-*`).
"""

import argparse
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

# Прямой запуск (python3 scripts/general/general_pushk.py): каталог
# scripts добавляется в sys.path, чтобы пакет `general` был доступен,
# если модуль начнёт импортировать другие части пакета.
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

# Каталог со скриптом (scripts/general/) и корень проекта.
SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent.parent

# Собранная программа упаковки.
PACK_BINARY = PROJECT_ROOT / "build" / "pushk2"

# Каталог логов по умолчанию (внутри проекта, папка tmp разрешена правилами).
DEFAULT_LOGFOLDER = PROJECT_ROOT / "tmp" / "pushk2" / "packtests"

# Хинты типа файла: расширение -> ключ командной строки утилиты.
FILE_TYPE_HINTS = {
    "vhcells256": "-userhint-vhcells256",
    "vhzxscr": "-userhint-vhzxscr",
    "xsvf": "-userhint-xsvf",
    "bf16array": "-userhint-bf16array",
}

# Расширение файла -> тип (хинт).
EXTENSION_TYPES = {
    ".cells": "vhcells256",
    ".scr": "vhzxscr",
    ".xsvf": "xsvf",
    ".bf16": "bf16array",
}

# Значение --type, отключающее хинт.
TYPE_NONE = "none"


def rel_path(path, project_root: Path = PROJECT_ROOT) -> str:
    """Путь относительно корня проекта, если он внутри проекта."""
    path = Path(path).resolve()
    return (
        str(path.relative_to(project_root))
        if path.is_relative_to(project_root)
        else str(path)
    )


def build_pushk_report(rows: list[dict], category: str, generated: str,
                       project_root: Path = PROJECT_ROOT) -> dict:
    """Собрать JSON-отчёт по результатам прогона PUSHK.

    Схема согласована с `stat_std_<категория>.json`: шапка прогона,
    упаковщик `pushk`, файлы, строки результатов и сводка.
    """
    ok_rows = [row for row in rows if row["status"] == "OK"]
    total_in = sum(row["in_bytes"] for row in ok_rows)
    total_out = sum(row["out_bytes"] for row in ok_rows if row["out_bytes"] is not None)
    coefficient = (total_in / total_out) if total_out else None
    savings = (100 - total_out / total_in * 100) if total_in else None

    return {
        "generated": generated,
        "category": category,
        "results_dir": rel_path(project_root / "results", project_root),
        "tools": [
            {
                "name": "pushk",
                "ext": ".pushk",
                "flags": "-pack (default utility parameters)",
            }
        ],
        "files": [
            {
                "path": row["file"],
                "bytes": row["in_bytes"],
                "type": row["type"],
            }
            for row in rows
        ],
        "results": rows,
        "summary": [
            {
                "tool": "pushk",
                "flags": "-pack (default utility parameters)",
                "ok": len(ok_rows),
                "failed": len(rows) - len(ok_rows),
                "total_in": total_in,
                "total_out": total_out,
                "coefficient": round(coefficient, 3) if coefficient else None,
                "savings_pct": round(savings, 2) if savings is not None else None,
            }
        ],
    }


def resolve_binary(explicit=None) -> Path:
    """Найти бинарь компрессора: явный путь, PUSHK2_BIN, build/, PATH."""
    if explicit:
        # Явно заданный путь используется только он: опечатка не должна
        # молча подменяться другим бинарём.
        path = Path(explicit)
        if not (path.is_file() and os.access(path, os.X_OK)):
            raise FileNotFoundError(f"не найден исполняемый файл pushk2: {path}")
        return path

    candidates = []
    if os.environ.get("PUSHK2_BIN"):
        candidates.append(Path(os.environ["PUSHK2_BIN"]))
    candidates.append(PACK_BINARY)
    for candidate in candidates:
        if candidate.is_file() and os.access(candidate, os.X_OK):
            return candidate
    found = shutil.which("pushk2")
    if found:
        return Path(found)
    raise FileNotFoundError(
        "не найден бинарь pushk2 (ожидался "
        f"{PACK_BINARY}, переменная PUSHK2_BIN или PATH)"
    )


def type_for(srcfile: Path) -> str:
    """Определить тип (хинт) по расширению исходного файла."""
    return EXTENSION_TYPES.get(Path(srcfile).suffix.lower(), "")


def hint_for(srcfile: Path, file_type=None) -> str:
    """Вернуть ключ `-userhint-*` для исходного файла.

    `file_type`:
      * `None` или `"auto"` — тип определяется по расширению;
      * одно из имён `FILE_TYPE_HINTS` — явный хинт;
      * `"none"` — без хинта.
    """
    if file_type in (None, "auto"):
        file_type = type_for(srcfile)
    if file_type in ("", TYPE_NONE):
        return ""
    if file_type not in FILE_TYPE_HINTS:
        known = ", ".join(sorted(FILE_TYPE_HINTS))
        raise ValueError(f"неизвестный тип файла '{file_type}' (известны: {known})")
    return FILE_TYPE_HINTS[file_type]


def build_pushk_command(srcfile, dstfile, file_type=None, scan_block=None,
                        pack_block=None, color_drop=None,
                        logfolder=DEFAULT_LOGFOLDER, binary=None) -> list:
    """Сформировать аргументы командной строки `build/pushk2`.

    `scan_block`/`pack_block`/`color_drop` (параметры `-S`/`-B`/`-cd`)
    добавляются только когда заданы явно; при `None` действуют значения
    утилиты по умолчанию.
    """
    cmd = [
        str(resolve_binary(binary)),
        "-pack",
        "-srcfile", str(srcfile),
        "-dstfile", str(dstfile),
        "-logfolder", str(logfolder),
    ]
    hint = hint_for(srcfile, file_type)
    if hint:
        cmd.append(hint)
    if scan_block is not None:
        cmd += ["-S", str(int(scan_block))]
    if pack_block is not None:
        cmd += ["-B", str(int(pack_block))]
    if color_drop is not None:
        cmd += ["-cd", str(int(color_drop))]
    return cmd


def run_pushk(srcfile, dstfile, file_type=None, scan_block=None,
              pack_block=None, color_drop=None, logfolder=DEFAULT_LOGFOLDER,
              binary=None, dry_run=False, quiet=False) -> int:
    """Запустить `build/pushk2` и вернуть код возврата.

    Каталог результата создаётся заранее; каталог логов создаёт сама
    утилита. Код `2` — ошибка конфигурации, `1` — ошибка утилиты.
    При `quiet=True` (пакетный режим) эхо команды и stdout успешного
    прогона не печатаются, ошибки выводятся всегда.
    """
    try:
        cmd = build_pushk_command(
            srcfile=Path(srcfile),
            dstfile=Path(dstfile),
            file_type=file_type,
            scan_block=scan_block,
            pack_block=pack_block,
            color_drop=color_drop,
            logfolder=Path(logfolder),
            binary=binary,
        )
    except (FileNotFoundError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    if not quiet:
        print(shlex.join(cmd))
    if dry_run:
        return 0

    Path(dstfile).parent.mkdir(parents=True, exist_ok=True)

    proc = subprocess.run(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    if proc.stdout and not (quiet and proc.returncode == 0):
        print(proc.stdout, end="" if proc.stdout.endswith("\n") else "\n")
    return proc.returncode


def build_parser() -> argparse.ArgumentParser:
    """Разобрать аргументы командной строки хелпера."""
    parser = argparse.ArgumentParser(
        description="Запуск компрессора PUSHK (build/pushk2) в режиме -pack.",
    )
    parser.add_argument("-srcfile", required=True, help="исходный файл")
    parser.add_argument("-dstfile", required=True, help="выходной файл .pushk")
    parser.add_argument(
        "-S", dest="scan_block", type=int, default=None,
        help="блок сканирования (по умолчанию: значение утилиты)",
    )
    parser.add_argument(
        "-B", dest="pack_block", type=int, default=None,
        help="блок упаковки (по умолчанию: значение утилиты)",
    )
    parser.add_argument(
        "-cd", dest="color_drop", type=int, default=None,
        help="блок R-Drop (по умолчанию: значение утилиты)",
    )
    parser.add_argument(
        "--type", dest="file_type", default="auto",
        help="тип файла: auto (по расширению), none или имя хинта "
             f"({', '.join(sorted(FILE_TYPE_HINTS))})",
    )
    parser.add_argument(
        "--logs", dest="logfolder", default=str(DEFAULT_LOGFOLDER),
        help=f"каталог логов (по умолчанию: {DEFAULT_LOGFOLDER})",
    )
    parser.add_argument(
        "--binary", dest="binary", default=None,
        help="путь к pushk2 (по умолчанию: build/pushk2, PUSHK2_BIN, PATH)",
    )
    parser.add_argument(
        "--dry-run", dest="dry_run", action="store_true",
        help="показать команду, ничего не запуская",
    )
    return parser


def main(argv=None) -> int:
    """Точка входа CLI хелпера."""
    args = build_parser().parse_args(argv)
    return run_pushk(
        srcfile=Path(args.srcfile),
        dstfile=Path(args.dstfile),
        file_type=args.file_type,
        scan_block=args.scan_block,
        pack_block=args.pack_block,
        color_drop=args.color_drop,
        logfolder=Path(args.logfolder),
        binary=args.binary,
        dry_run=args.dry_run,
    )


if __name__ == "__main__":
    sys.exit(main())
