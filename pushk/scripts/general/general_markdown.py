#!/usr/bin/env python3
"""Общие примитивы построения Markdown-документов и таблиц.

Ядро генерации Markdown-вывода для скриптов проекта: форматирование
ячеек, заголовки, строки и разделители таблиц с явным выравниванием
колонок, сборка документа и запись файла. Используется `pack_std.py`
при построении отчёта `results/pack_rates_std.md`; остальные скрипты
с Markdown-выводом должны вызывать этот модуль вместо собственных
реализаций таблиц.

Модуль только импортируется (CLI нет — внешних программ не запускает):

    from general.general_markdown import format_table, heading, write_markdown_file

Гарантии формата:

* строка таблицы: `| ячейка | ячейка |` (пробелы вокруг разделителей);
* разделитель: `|` + `|`.join(токенов) + `|` без пробелов, где токен
  задаётся именем выравнивания (`ALIGN_LEFT` — `---`, `ALIGN_RIGHT` —
  `--:`, `ALIGN_CENTER` — `:-:`) или готовым литеральным токеном вида
  `:--` (короткий левый маркер существующих отчётов);
* экранируются только `|` (`\\|`) и переводы строк в ячейках; обратные
  кавычки не трогаются, чтобы вызывающий мог сам оборачивать значения
  в code span (см. `code_span`);
* документ заканчивается ровно одним переводом строки.
"""

import re
from pathlib import Path

# Значение пустой ячейки по умолчанию.
EMPTY_CELL = "—"

# Выравнивания колонок таблицы.
ALIGN_LEFT = "left"
ALIGN_RIGHT = "right"
ALIGN_CENTER = "center"

_ALIGN_TOKENS = {
    ALIGN_LEFT: "---",
    ALIGN_RIGHT: "--:",
    ALIGN_CENTER: ":-:",
}

# Готовый литеральный токен разделителя (например, ":--" в существующих
# отчётах) допустим наряду с именами выравниваний.
_SEPARATOR_TOKEN_RE = re.compile(r":?-{2,}:?")


def escape_md_cell(value):
    """Привести значение ячейки к безопасному Markdown-тексту.

    Нестроковые значения преобразуются через `str()`. Символ `|` в
    значении экранируется (`\\|`), переводы строк заменяются пробелом
    (ячейка таблицы не может содержать разрыв строки).
    """
    text = str(value)
    text = text.replace("\r\n", " ").replace("\n", " ").replace("\r", " ")
    return text.replace("|", "\\|")


def code_span(value):
    """Оформить значение как Markdown code span: `` `значение` ``."""
    return f"`{value}`"


def fmt_bytes(value, none=EMPTY_CELL):
    """Форматировать число байт с пробелами между тысячами.

    `none` — текст для `None` (в таблицах отчётов `—`, в консольном
    выводе скриптов допустим `-`).
    """
    if value is None:
        return none
    return f"{value:,}".replace(",", " ")


def fmt_ratio(value, none=EMPTY_CELL):
    """Форматировать коэффициент сжатия в процентах (`22.5%`)."""
    if value is None:
        return none
    return f"{value:.1f}%"


def heading(level, text):
    """Заголовок Markdown уровня `level` (1..6)."""
    if not 1 <= level <= 6:
        raise ValueError(f"уровень заголовка должен быть 1..6, задан {level}")
    return f"{'#' * level} {text}"


def md_row(cells):
    """Одна строка таблицы: `| ячейка | ячейка |` с экранированием ячеек."""
    return "| " + " | ".join(escape_md_cell(cell) for cell in cells) + " |"


def md_separator(aligns):
    """Строка-разделитель таблицы по списку выравниваний колонок.

    Каждый элемент — имя `ALIGN_*` или готовый токен (`---`, `--:`,
    `:-:`, `:--`); иначе `ValueError`.
    """
    tokens = []
    for align in aligns:
        if align in _ALIGN_TOKENS:
            tokens.append(_ALIGN_TOKENS[align])
        elif isinstance(align, str) and _SEPARATOR_TOKEN_RE.fullmatch(align):
            tokens.append(align)
        else:
            raise ValueError(f"неизвестное выравнивание колонки: {align!r}")
    return "|" + "|".join(tokens) + "|"


def format_table(headers, rows, aligns=None):
    """Таблица целиком как список строк: заголовок, разделитель, данные.

    `aligns` — список `ALIGN_*` длиной с число колонок; по умолчанию все
    колонки выравниваются влево (`---`). Поднимает `ValueError` при
    несовпадении длины `aligns` с числом колонок.
    """
    headers = list(headers)
    if aligns is None:
        aligns = [ALIGN_LEFT] * len(headers)
    elif len(aligns) != len(headers):
        raise ValueError(
            f"aligns: {len(aligns)} элементов при {len(headers)} колонках"
        )
    lines = [md_row(headers), md_separator(aligns)]
    lines.extend(md_row(row) for row in rows)
    return lines


def format_document(lines):
    """Собрать строки документа в текст с одним завершающим переводом строки."""
    return "\n".join(lines).rstrip() + "\n"


def write_markdown_file(path, lines):
    """Записать документ в `path` (utf-8); родительский каталог создаётся."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(format_document(lines), encoding="utf-8")
    return path


def print_table(headers, rows, right_align_from=None):
    """Напечатать простую выровненную таблицу в консоль.

    `right_align_from` — индекс колонки, начиная с которой выравнивание
    по правому краю (включительно). `None` — всё по левому краю.
    """
    widths = [len(header) for header in headers]
    for row in rows:
        for idx, cell in enumerate(row):
            widths[idx] = max(widths[idx], len(cell))

    def render(row):
        cells = []
        for idx, cell in enumerate(row):
            if right_align_from is not None and idx >= right_align_from:
                cells.append(cell.rjust(widths[idx]))
            else:
                cells.append(cell.ljust(widths[idx]))
        return "  ".join(cells).rstrip()

    print(render(headers))
    print("  ".join("-" * width for width in widths))
    for row in rows:
        print(render(row))
