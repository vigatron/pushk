#!/usr/bin/env python3
"""
update_external_tools.py — инициализация и обновление внешних утилит в extapps.

Все утилиты подключены как git submodules основного репозитория.
Скрипт держит каждый submodule на ветке "main" (не detached HEAD),
чтобы сборка через build_tools.py и ручная работа были предсказуемыми.

Режимы:
  (без флагов)  инициализировать отсутствующие submodules, затем обновить все до main
  --init        только инициализировать submodules (--recursive), без обновления
  --build       после обновления выполнить сборку и установку (build_tools.py)
  --only NAME   обрабатывать только указанную утилиту (флаг можно повторять)
  --jobs N      параллельные git-операции (по умолчанию 1)
  --dry-run     показать текущее состояние, ничего не менять

Скрипт не делает коммитов: обновлённые gitlink'и остаются в индексе/рабочем дереве
основного репозитория и коммитятся вручную.

При любой ошибке — печатает её и завершает работу с кодом 1.
"""

import argparse
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

TOOLS = [
    "pushk2pre1move",
    "pushk2pre2spc",
    "pushk2pre3rdrop",
    "pushk2pre4bf16",
    "pushk2pre5xsvf",
    "pushk2pre6splmr",
    "pushk2pre7rle",
    "pushk2scn1svg",
    "vhpack81treesvg",
]

SCRIPTS_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPTS_DIR.parent
EXAPPS_DIR = REPO_ROOT / "extapps"
MAIN_BRANCH = "main"


class UpdateError(Exception):
    """Ошибка обновления одного инструмента."""


@dataclass
class Result:
    name: str
    status: str
    old_sha: str = "-"
    new_sha: str = "-"


def run(cmd: list[str], cwd: Path) -> str:
    try:
        result = subprocess.run(
            cmd, cwd=str(cwd), capture_output=True, text=True, check=False
        )
    except FileNotFoundError as e:
        raise UpdateError(f"команда не найдена: {e}") from e
    if result.returncode != 0:
        message = [f"команда завершилась с кодом {result.returncode}: {' '.join(cmd)}"]
        if result.stdout:
            message.append("STDOUT:\n" + result.stdout)
        if result.stderr:
            message.append("STDERR:\n" + result.stderr)
        raise UpdateError("\n".join(message))
    return result.stdout


def is_initialized(tool_dir: Path) -> bool:
    return (tool_dir / ".git").exists()


def current_sha(tool_dir: Path) -> str:
    if not is_initialized(tool_dir):
        return "-"
    return run(["git", "rev-parse", "--short", "HEAD"], tool_dir).strip()


def current_branch(tool_dir: Path) -> str:
    if not is_initialized(tool_dir):
        return "-"
    return run(["git", "rev-parse", "--abbrev-ref", "HEAD"], tool_dir).strip()


def init_submodules(only: list[str] | None, dry_run: bool) -> None:
    print("=== Инициализация submodules ===")
    if dry_run:
        for name in only or TOOLS:
            tool_dir = EXAPPS_DIR / name
            state = "инициализирован" if is_initialized(tool_dir) else "ОТСУТСТВУЕТ"
            print(f"  {name}: {state}")
        return

    paths = [f"extapps/{name}" for name in (only or TOOLS)]
    for path in paths:
        print(f"  $ git submodule update --init --recursive {path}")
        run(["git", "submodule", "update", "--init", "--recursive", path], REPO_ROOT)


def update_tool(name: str) -> Result:
    tool_dir = EXAPPS_DIR / name

    if not tool_dir.is_dir() or not is_initialized(tool_dir):
        raise UpdateError(
            f"{name}: submodule не инициализирован, выполните: "
            f"python3 {SCRIPTS_DIR / 'update_external_tools.py'} --init"
        )

    old_sha = current_sha(tool_dir)

    run(["git", "fetch", "--prune", "origin"], tool_dir)
    run(["git", "checkout", MAIN_BRANCH], tool_dir)
    run(["git", "pull", "--ff-only", "origin", MAIN_BRANCH], tool_dir)
    # вложенные submodules инструмента (vhlib*) фиксируются его репозиторием
    run(["git", "submodule", "update", "--init", "--recursive"], tool_dir)

    new_sha = current_sha(tool_dir)
    status = "обновлён" if old_sha != new_sha else "без изменений"
    return Result(name=name, status=status, old_sha=old_sha, new_sha=new_sha)


def update_all(names: list[str], jobs: int) -> list[Result]:
    print("\n=== Обновление до ветки main ===")
    results: list[Result] = []
    errors: list[tuple[str, str]] = []

    def worker(name: str) -> None:
        try:
            results.append(update_tool(name))
        except UpdateError as e:
            errors.append((name, str(e)))

    if jobs == 1:
        for name in names:
            worker(name)
    else:
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            list(pool.map(worker, names))

    order = {name: i for i, name in enumerate(names)}
    results.sort(key=lambda r: order.get(r.name, 0))

    print(f"\n{'Утилита':<18} {'Статус':<14} {'было':<9} {'стало':<9}")
    print("-" * 54)
    for r in results:
        print(f"{r.name:<18} {r.status:<14} {r.old_sha:<9} {r.new_sha:<9}")

    if errors:
        print("\nERROR: не удалось обновить:", file=sys.stderr)
        for name, message in errors:
            print(f"  - {name}: {message}", file=sys.stderr)
        raise UpdateError(f"ошибок: {len(errors)}")

    updated = sum(1 for r in results if r.status == "обновлён")
    print(f"\nОбновлено: {updated}, без изменений: {len(results) - updated}.")
    print("Проверьте 'git status' и закоммитьте обновлённые gitlink'и.")
    return results


def run_build(names: list[str]) -> None:
    print("\n=== Сборка и установка ===")
    cmd = [sys.executable, str(SCRIPTS_DIR / "build_tools.py")]
    for name in names:
        cmd += ["--only", name]
    result = subprocess.run(cmd, cwd=str(REPO_ROOT), check=False)
    if result.returncode != 0:
        raise UpdateError(f"build_tools.py завершился с кодом {result.returncode}")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Инициализация и обновление внешних утилит в extapps (git submodules)",
    )
    parser.add_argument(
        "--init",
        action="store_true",
        help="только инициализировать submodules, без обновления",
    )
    parser.add_argument(
        "--build",
        action="store_true",
        help="после обновления собрать и установить утилиты (build_tools.py)",
    )
    parser.add_argument(
        "--only",
        action="append",
        metavar="NAME",
        default=None,
        help="обрабатывать только указанную утилиту (флаг можно повторять)",
    )
    parser.add_argument(
        "--jobs",
        type=int,
        default=1,
        metavar="N",
        help="количество параллельных git-операций (по умолчанию 1)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="показать состояние submodules, ничего не менять",
    )
    return parser.parse_args()


def main() -> None:
    args = parse_args()

    names = args.only if args.only else list(TOOLS)
    unknown = [n for n in names if n not in TOOLS]
    if unknown:
        print(f"ERROR: неизвестные утилиты: {', '.join(unknown)}", file=sys.stderr)
        sys.exit(1)

    print(f"Repo root : {REPO_ROOT}")
    print(f"Extapps   : {EXAPPS_DIR}")

    try:
        init_submodules(names, args.dry_run)

        if args.dry_run:
            print("\n=== Состояние submodules (dry-run) ===")
            print(f"{'Утилита':<18} {'Ветка':<8} {'SHA':<9}")
            print("-" * 40)
            for name in names:
                tool_dir = EXAPPS_DIR / name
                print(f"{name:<18} {current_branch(tool_dir):<8} {current_sha(tool_dir):<9}")
            print("\nИзменения не вносились (--dry-run).")
            return

        if args.init:
            print("\nИнициализация завершена.")
            return

        update_all(names, max(1, args.jobs))

        if args.build:
            run_build(names)

    except UpdateError as e:
        print(f"ERROR: {e}", file=sys.stderr)
        sys.exit(1)

    print("\nГотово.")


if __name__ == "__main__":
    main()
