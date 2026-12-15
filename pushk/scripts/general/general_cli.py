#!/usr/bin/env python3
"""Общие утилиты CLI: парсинг списков, фильтры, базовые аргументы.

Выделено из general_stdarch.py и pack_std.py для переиспользования.
"""

import argparse
from typing import Iterable

from general.general_stdarch import TOOLS_BY_NAME, ToolSpec


def split_names(value: str) -> list[str]:
    """Разобрать список имён через запятую."""
    return [item.strip() for item in value.split(",") if item.strip()]


def select_tools(only_names: str | list[str], skip_names: str | list[str]) -> list[ToolSpec]:
    """Выбрать упаковщики по именам, сохраняя порядок реестра.

    Принимает либо строку с разделителями-запятыми, либо уже разобранный список.
    Поднимает ValueError при неизвестных именах или пустом результате.
    """
    from general.general_stdarch import TOOL_SPECS  # избегаем циклического импорта

    if isinstance(only_names, str):
        only_names = split_names(only_names)
    if isinstance(skip_names, str):
        skip_names = split_names(skip_names)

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


class SourceEntryFilter:
    """Фильтр файлов по подстрокам пути и типам."""

    def __init__(self, only_patterns: list[str] | None = None, types: set[str] | None = None):
        self.only_patterns = [p.lower() for p in (only_patterns or [])]
        self.types = {t.upper() for t in (types or [])} if types else set()

    def __call__(self, entries: list[dict]) -> list[dict]:
        selected = []
        for entry in entries:
            if self.only_patterns and not any(
                pattern in entry["path"].lower() for pattern in self.only_patterns
            ):
                continue
            if self.types and entry["type"].upper() not in self.types:
                continue
            selected.append(entry)
        return selected


def add_common_pack_args(parser: argparse.ArgumentParser) -> None:
    """Добавить общие аргументы для скриптов упаковки."""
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
        default=1800,
        metavar="SEC",
        help="таймаут одного упаковщика, секунды (по умолчанию 1800)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="показать план команд, ничего не запуская",
    )


def add_batch_args(parser: argparse.ArgumentParser) -> None:
    """Добавить аргументы пакетной обработки (jobs, results dir, verify и т.д.)."""
    parser.add_argument(
        "--jobs",
        type=int,
        default=1,
        metavar="N",
        help="параллельных файлов (по умолчанию 1: 7z/rar требуют много RAM)",
    )
    parser.add_argument(
        "--results",
        default="results",
        metavar="DIR",
        help="каталог результатов (по умолчанию results/)",
    )
    parser.add_argument(
        "--keep",
        action="store_true",
        help="не удалять прежние результаты перед прогоном",
    )
    parser.add_argument(
        "--fail-fast",
        action="store_true",
        help="остановиться после первого файла с ошибкой",
    )
    parser.add_argument(
        "--no-verify",
        action="store_true",
        help="не сверять размер и контрольные суммы исходных файлов",
    )
    parser.add_argument(
        "--verify-sha256",
        action="store_true",
        help="дополнительно сверять SHA256",
    )


def add_report_args(parser: argparse.ArgumentParser) -> None:
    """Добавить аргументы отчётов."""
    parser.add_argument(
        "--report-md",
        default="",
        metavar="FILE",
        help="путь markdown-отчёта (по умолчанию <results>/pack_rates_std.md)",
    )
    parser.add_argument(
        "--no-csv",
        action="store_true",
        help="не писать CSV-отчёт",
    )
    parser.add_argument(
        "--no-json",
        action="store_true",
        help="не писать JSON-отчёт",
    )


def add_filter_args(parser: argparse.ArgumentParser) -> None:
    """Добавить аргументы фильтрации файлов."""
    parser.add_argument(
        "--only",
        action="append",
        default=[],
        metavar="SUBSTR",
        help="упаковывать только файлы, путь которых содержит подстроку (можно повторять)",
    )
    parser.add_argument(
        "--type",
        action="append",
        default=[],
        metavar="TYPE",
        help="фильтр по типу файла: ZXSCR, CELLS, XSVF, BF16 (можно повторять)",
    )


__all__ = [
    "split_names",
    "select_tools",
    "SourceEntryFilter",
    "add_common_pack_args",
    "add_batch_args",
    "add_report_args",
    "add_filter_args",
]