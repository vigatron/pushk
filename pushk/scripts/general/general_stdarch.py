#!/usr/bin/env python3
"""Общий хелпер упаковки стандартными архиваторами с максимальными настройками.

Ядро процедуры сжатия классическими архиваторами: реестр упаковщиков
(`TOOL_SPECS`, порт референсного `pack_all.sh` из
`ai/description/benchmarks.md`), построение команд и запуск для одного
файла. Используется скриптом `pack_std.py` (пакетный прогон файлов
benchmarks с отчётами) и может запускаться напрямую из командной строки
для одного файла:

    python3 scripts/general/general_stdarch.py \
        -srcfile data/cells/example7.cells \
        --outdir results/cells/example7.cells \
        --only-tools 7z,xz

Результат: `<outdir>/<stem исходного файла>.<ext упаковщика>` для каждого
выбранного упаковщика. Исходный файл не изменяется: архиваторы получают
basename при рабочем каталоге исходного файла, потоковые утилиты
(`stdout_mode=True`) пишут в stdout, который перенаправляется в файл
результата.

Коды возврата CLI: `0` — все прогоны успешны, `1` — были
`FAIL`/`TIMEOUT`/`SKIP`, `2` — ошибка конфигурации (нет исходного файла,
неизвестный упаковщик).
"""

import argparse
import shlex
import shutil
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path
from typing import NamedTuple

# Прямой запуск (python3 scripts/general/general_stdarch.py): каталог
# scripts добавляется в sys.path, чтобы пакет `general` был доступен,
# если модуль начнёт импортировать другие части пакета.
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

# Статусы прогонов одного упаковщика.
STATUS_OK = "OK"
STATUS_FAIL = "FAIL"
STATUS_SKIP = "SKIP"
STATUS_TIMEOUT = "TIMEOUT"
STATUS_VERIFY = "VERIFY-FAIL"

# Коды возврата CLI.
EXIT_OK = 0
EXIT_FAILURES = 1
EXIT_CONFIG = 2

# Таймаут одного упаковщика по умолчанию, секунды.
DEFAULT_TIMEOUT = 1800


@dataclass(frozen=True)
class ToolSpec:
    """Описание упаковщика: имя, расширение результата, флаги, режим запуска.

    `flags` — единственный источник параметров сжатия (строка для отчётов
    и командной строки). Служебные элементы (`a` — команда добавления в
    архив, `-c` — вывод в stdout) в `flags` не входят и добавляются
    `build_command()` по полям `command` и `stdout_mode`.

    `stdout_mode=True` — утилита пишет результат в stdout (потоковые
    компрессоры), иначе результат создаётся по пути `{out}`.
    """

    name: str
    ext: str
    flags: str
    stdout_mode: bool
    command: str | None = None


# Параметры сжатия архиваторов (единственный источник истины).
TOOL_SPECS = (
    ToolSpec("zip", ".zip", "-9", False),
    ToolSpec("rar", ".rar", "-m5", False, command="a"),
    ToolSpec("lzma", ".lzma", "-9e", True),
    ToolSpec("7z", ".7z", "-mx9", False, command="a"),
    ToolSpec("xz", ".xz", "-9e", True),
    ToolSpec("zstd", ".zst", "--ultra -22", True),
    ToolSpec("brotli", ".br", "-q 11", True),
    ToolSpec("bzip2", ".bz2", "-9", True),
    ToolSpec("gzip", ".gz", "-9", True),
    ToolSpec("arj", ".arj", "-jm", False, command="a"),
)

TOOLS_BY_NAME = {spec.name: spec for spec in TOOL_SPECS}


class ToolResult(NamedTuple):
    """Итог запуска одного упаковщика для одного файла.

    `output` — путь созданного файла результата или `None`, если файл не
    создан. Порядок полей совпадает с прежним кортежем `run_tool` в
    `pack_std.py` (позиционная распаковка не ломается), но вместо
    относительной строки — абсолютный `Path`: вызывающий сам решает, как
    его отображать.
    """

    status: str
    rc: int | None
    out_size: int | None
    output: Path | None
    seconds: float
    log_text: str


def split_names(value):
    """Разобрать список имён через запятую."""
    return [item.strip() for item in value.split(",") if item.strip()]


def select_tools(only_names, skip_names):
    """Выбрать упаковщики по именам, сохраняя порядок реестра.

    Поднимает `ValueError` при неизвестных именах или пустом результате;
    вызывающий (CLI) маппит это в код возврата `EXIT_CONFIG`.
    """
    unknown = [name for name in list(only_names) + list(skip_names) if name not in TOOLS_BY_NAME]
    if unknown:
        raise ValueError(f"Неизвестные упаковщики: {', '.join(sorted(set(unknown)))}")

    tools = list(TOOL_SPECS)
    if only_names:
        tools = [spec for spec in tools if spec.name in only_names]
    if skip_names:
        tools = [spec for spec in tools if spec.name not in skip_names]
    if not tools:
        raise ValueError("Не осталось упаковщиков для запуска")
    return tools


def build_command(spec, src_name, out_path):
    """Собрать argv упаковщика для конкретного файла.

    `src_name` — basename исходного файла (архиваторы запускаются при
    рабочем каталоге исходного файла), `out_path` подставляется как есть
    в шаблон `{out}` спецификации. Параметры сжатия берутся из
    `spec.flags`; `a` и `-c` добавляются автоматически.
    """
    flags = shlex.split(spec.flags)
    if spec.stdout_mode:
        return [spec.name, *flags, "-c", src_name]

    cmd = [spec.name]
    if spec.command:
        cmd.append(spec.command)
    cmd.extend(flags)
    cmd.extend([str(out_path), src_name])
    return cmd


def run_tool(spec, src_path, dst_path, timeout=DEFAULT_TIMEOUT):
    """Запустить упаковщик для одного файла.

    Создаёт родительский каталог результата. Возвращает `ToolResult`:
    `SKIP` — утилита не найдена в PATH, `TIMEOUT` — превышен таймаут
    (частичный выход удаляется), `FAIL(rc=N)` / `FAIL(no-output)` —
    ошибка утилиты или отсутствие результата, `OK` — успех.
    """
    src_path = Path(src_path)
    # Абсолютный путь обязателен: подпроцесс запускается с cwd=каталог
    # источника, и относительный {out} разрешился бы от него, а не от
    # текущего каталога вызывающего (как в случае stdout_mode).
    dst_path = Path(dst_path).absolute()
    dst_path.parent.mkdir(parents=True, exist_ok=True)

    cmd = build_command(spec, src_path.name, dst_path)
    started = time.monotonic()

    log_lines = [f"$ {' '.join(cmd)}"]

    try:
        if spec.stdout_mode:
            with open(dst_path, "wb") as out_fh:
                proc = subprocess.run(
                    cmd,
                    cwd=src_path.parent,
                    stdout=out_fh,
                    stderr=subprocess.PIPE,
                    timeout=timeout,
                )
            stderr = (proc.stderr or b"").decode("utf-8", errors="replace")
            if stderr.strip():
                log_lines.append(stderr.rstrip())
            rc = proc.returncode
        else:
            proc = subprocess.run(
                cmd,
                cwd=src_path.parent,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                timeout=timeout,
            )
            output = (proc.stdout or b"").decode("utf-8", errors="replace")
            if output.strip():
                log_lines.append(output.rstrip())
            rc = proc.returncode
    except FileNotFoundError:
        seconds = time.monotonic() - started
        log_lines.append("утилита не найдена в PATH")
        return ToolResult(STATUS_SKIP, None, None, None, seconds, "\n".join(log_lines))
    except subprocess.TimeoutExpired:
        seconds = time.monotonic() - started
        log_lines.append(f"превышен таймаут {timeout} с")
        dst_path.unlink(missing_ok=True)
        return ToolResult(STATUS_TIMEOUT, None, None, None, seconds, "\n".join(log_lines))

    seconds = time.monotonic() - started
    produced = dst_path.is_file()
    out_size = dst_path.stat().st_size if produced else None

    if rc != 0:
        status = f"{STATUS_FAIL}(rc={rc})"
    elif not produced:
        status = f"{STATUS_FAIL}(no-output)"
    else:
        status = STATUS_OK

    log_lines.append(f"rc={rc}, status={status}, out={out_size}, time={seconds:.2f}s")
    return ToolResult(
        status, rc, out_size, dst_path if produced else None,
        seconds, "\n".join(log_lines),
    )


def pack_file(src_path, out_dir, tools=None, timeout=DEFAULT_TIMEOUT, stem=None):
    """Упаковать один файл всеми выбранными упаковщиками.

    Результат каждого — `out_dir/<stem><ext>`; `stem` по умолчанию —
    имя исходного файла без последнего расширения. Возвращает список
    `ToolResult` в порядке `tools` (по умолчанию весь `TOOL_SPECS`).
    Поднимает `FileNotFoundError`, если исходный файл не найден.
    """
    src_path = Path(src_path)
    if not src_path.is_file():
        raise FileNotFoundError(f"исходный файл не найден: {src_path}")

    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    if stem is None:
        stem = src_path.stem if src_path.suffix else src_path.name
    if tools is None:
        tools = TOOL_SPECS

    return [
        run_tool(spec, src_path, out_dir / f"{stem}{spec.ext}", timeout=timeout)
        for spec in tools
    ]


def build_parser():
    """Разобрать параметры командной строки хелпера."""
    parser = argparse.ArgumentParser(
        description="Упаковка одного файла стандартными архиваторами "
                    "с максимальными настройками.",
    )
    parser.add_argument(
        "-srcfile",
        required=True,
        metavar="FILE",
        help="исходный файл",
    )
    parser.add_argument(
        "--outdir",
        required=True,
        metavar="DIR",
        help="каталог результатов: <stem><ext> каждого упаковщика",
    )
    parser.add_argument(
        "--only-tools",
        default="",
        metavar="LIST",
        help="список упаковщиков через запятую (по умолчанию все)",
    )
    parser.add_argument(
        "--skip-tools",
        default="",
        metavar="LIST",
        help="исключить упаковщики (через запятую)",
    )
    parser.add_argument(
        "--timeout",
        type=int,
        default=DEFAULT_TIMEOUT,
        metavar="SEC",
        help=f"таймаут одного упаковщика, секунды (по умолчанию {DEFAULT_TIMEOUT})",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="показать план команд, ничего не запуская",
    )
    return parser


def main(argv=None):
    """Точка входа CLI: упаковать один файл выбранными упаковщиками."""
    args = build_parser().parse_args(argv)

    src_path = Path(args.srcfile)
    if not src_path.is_file():
        print(f"error: исходный файл не найден: {src_path}", file=sys.stderr)
        return EXIT_CONFIG
    if args.timeout < 1:
        print("error: --timeout должен быть >= 1", file=sys.stderr)
        return EXIT_CONFIG

    try:
        tools = select_tools(split_names(args.only_tools), split_names(args.skip_tools))
    except ValueError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return EXIT_CONFIG

    out_dir = Path(args.outdir)
    stem = src_path.stem if src_path.suffix else src_path.name

    if args.dry_run:
        for spec in tools:
            out_path = out_dir / f"{stem}{spec.ext}"
            if shutil.which(spec.name) is None:
                print(f"SKIP {spec.name}: утилита не найдена в PATH")
                continue
            cmd = build_command(spec, src_path.name, out_path)
            print(f"    $ {shlex.join(cmd)}")
        return EXIT_OK

    results = pack_file(src_path, out_dir, tools=tools, timeout=args.timeout, stem=stem)

    all_ok = True
    for spec, result in zip(tools, results):
        out_size = f"{result.out_size} B" if result.out_size is not None else "—"
        print(
            f"{spec.name:<8} {result.status:<16} {out_size:>12}  "
            f"{result.seconds:6.2f}s"
        )
        if result.status != STATUS_OK:
            all_ok = False
            for line in result.log_text.splitlines():
                print(f"    {line}", file=sys.stderr)

    return EXIT_OK if all_ok else EXIT_FAILURES


if __name__ == "__main__":
    sys.exit(main())
