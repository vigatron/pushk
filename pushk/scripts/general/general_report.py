#!/usr/bin/env python3
"""Генерация отчётов: Markdown, CSV, JSON.

Выделено из pack_std.py для переиспользования.
"""

import csv
import json
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable

from general.general_markdown import (
    ALIGN_LEFT,
    ALIGN_RIGHT,
    code_span,
    fmt_bytes,
    fmt_ratio,
    format_table,
    heading,
    write_markdown_file,
)
from general.general_stdarch import STATUS_OK, ToolSpec


@dataclass(frozen=True)
class RowResult:
    """Строка результата для отчёта (плоская запись)."""
    file: str
    type: str
    tool: str
    in_bytes: int
    out_bytes: int | None
    ratio_pct: float | None
    seconds: float
    status: str
    rc: int | None
    output: str


@dataclass(frozen=True)
class SummaryItem:
    """Сводка по одному упаковщику."""
    tool: str
    flags: str
    ok: int
    failed: int
    total_in: int
    total_out: int
    coefficient: float | None
    savings_pct: float | None


@dataclass(frozen=True)
class ReportMeta:
    """Метаданные для шапки отчёта."""
    generated: str
    props: str
    results_dir: str
    summary: list[SummaryItem]
    category: str | None = None


class ReportGenerator:
    """Генератор отчётов в трёх форматах."""

    def __init__(
        self,
        entries: list[dict],
        rows: list[RowResult],
        tools: list[ToolSpec],
        meta: ReportMeta,
    ):
        self.entries = entries
        self.rows = rows
        self.tools = tools
        self.meta = meta

    # ------------------------------------------------------------------ Markdown
    def generate_markdown(self) -> list[str]:
        """Вернуть строки Markdown-документа (без записи в файл)."""
        lines = []
        lines.append(heading(1, "Pack rates (std archivers)"))
        lines.append("")
        lines.append(f"Сформировано: `{self.meta.generated}`")
        lines.append("")
        lines.append(f"Источник свойств: `{self.meta.props}`")
        lines.append("")
        lines.append(
            "Режим: максимальные настройки классических архиваторов "
            "(порт `pack_all.sh` из `ai/description/benchmarks.md`)."
        )
        lines.append("")

        lines.append(heading(2, "Настройки упаковщиков"))
        lines.append("")
        lines.extend(format_table(
            ["Упаковщик", "Флаги", "Результат"],
            [[code_span(spec.name), code_span(spec.flags), code_span(spec.ext)]
             for spec in self.tools],
        ))
        lines.append("")

        headers = ["#", "Файл", "Тип", "Вход, Б"] + [spec.name for spec in self.tools]
        aligns = [ALIGN_RIGHT, ":--", ":--", ALIGN_RIGHT] + [ALIGN_RIGHT] * len(self.tools)

        def matrix_rows(matrix_fn):
            return [
                [str(idx), code_span(entry["path"]), entry["type"],
                 fmt_bytes(entry["bytes"])]
                + matrix_fn([entry], self.rows, self.tools)[0][3:]
                for idx, entry in enumerate(self.entries, start=1)
            ]

        lines.append(heading(2, "Коэффициент сжатия (% от исходного размера)"))
        lines.append("")
        lines.extend(format_table(headers, matrix_rows(ratio_matrix), aligns=aligns))
        lines.append("")

        lines.append(heading(2, "Размер результатов, байт"))
        lines.append("")
        lines.extend(format_table(headers, matrix_rows(size_matrix), aligns=aligns))
        lines.append("")

        lines.append(heading(2, "Итоги по упаковщикам"))
        lines.append("")
        summary_rows = []
        for item in self.meta.summary:
            coefficient = f"{item.coefficient:.3f}x" if item.coefficient else "—"
            savings = f"{item.savings_pct:.2f}%" if item.savings_pct is not None else "—"
            summary_rows.append([
                code_span(item.tool), code_span(item.flags),
                item.ok, item.failed,
                fmt_bytes(item.total_in), fmt_bytes(item.total_out),
                coefficient, savings,
            ])
        lines.extend(format_table(
            ["Упаковщик", "Флаги", "OK", "Сбои", "Сумма вход, Б",
             "Сумма выход, Б", "Коэфф.", "Экономия"],
            summary_rows,
            aligns=[ALIGN_LEFT, ALIGN_LEFT] + [ALIGN_RIGHT] * 6,
        ))
        lines.append("")

        problems = [row for row in self.rows if row.status != STATUS_OK]
        if problems:
            lines.append(heading(2, "Ошибки"))
            lines.append("")
            lines.extend(format_table(
                ["Файл", "Упаковщик", "Статус"],
                [[code_span(row.file), code_span(row.tool),
                  code_span(row.status)] for row in problems],
            ))
            lines.append("")

        return lines

    def write_markdown(self, path: Path) -> Path:
        """Записать Markdown-отчёт в файл."""
        lines = self.generate_markdown()
        return write_markdown_file(path, lines)

    # --------------------------------------------------------------------- CSV
    def write_csv(self, path: Path) -> Path:
        """Записать CSV-отчёт."""
        fieldnames = [
            "file", "type", "tool", "in_bytes", "out_bytes",
            "ratio_pct", "seconds", "status", "rc", "output",
        ]
        path.parent.mkdir(parents=True, exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="") as fh:
            writer = csv.DictWriter(fh, fieldnames=fieldnames)
            writer.writeheader()
            for row in self.rows:
                writer.writerow({
                    "file": row.file,
                    "type": row.type,
                    "tool": row.tool,
                    "in_bytes": row.in_bytes,
                    "out_bytes": row.out_bytes,
                    "ratio_pct": row.ratio_pct,
                    "seconds": row.seconds,
                    "status": row.status,
                    "rc": row.rc,
                    "output": row.output,
                })
        return path

    # --------------------------------------------------------------------- JSON
    def write_json(self, path: Path) -> Path:
        """Записать JSON-отчёт."""
        payload = {
            "generated": self.meta.generated,
            "props": self.meta.props,
            "results_dir": self.meta.results_dir,
        }
        if self.meta.category is not None:
            payload["category"] = self.meta.category
        payload.update({
            "tools": [
                {
                    "name": spec.name,
                    "ext": spec.ext,
                    "flags": spec.flags,
                    "stdout_mode": spec.stdout_mode,
                }
                for spec in self.tools
            ],
            "files": self.entries,
            "results": [
                {
                    "file": row.file,
                    "type": row.type,
                    "tool": row.tool,
                    "in_bytes": row.in_bytes,
                    "out_bytes": row.out_bytes,
                    "ratio_pct": row.ratio_pct,
                    "seconds": row.seconds,
                    "status": row.status,
                    "rc": row.rc,
                    "output": row.output,
                }
                for row in self.rows
            ],
            "summary": [
                {
                    "tool": item.tool,
                    "flags": item.flags,
                    "ok": item.ok,
                    "failed": item.failed,
                    "total_in": item.total_in,
                    "total_out": item.total_out,
                    "coefficient": item.coefficient,
                    "savings_pct": item.savings_pct,
                }
                for item in self.meta.summary
            ],
        })
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        return path


# ---------------------------------------------------------------------------
# Вспомогательные функции для матриц и сводки (pure functions)
# ---------------------------------------------------------------------------

def summarize(rows: list[RowResult], tools: list[ToolSpec]) -> list[SummaryItem]:
    """Агрегировать результаты по упаковщикам."""
    summary = []
    for spec in tools:
        tool_rows = [row for row in rows if row.tool == spec.name]
        ok_rows = [row for row in tool_rows if row.status == STATUS_OK]
        failed = [row for row in tool_rows if row.status != STATUS_OK]
        total_in = sum(row.in_bytes for row in ok_rows)
        total_out = sum(row.out_bytes for row in ok_rows if row.out_bytes is not None)
        coefficient = (total_in / total_out) if total_out else None
        savings = (100 - total_out / total_in * 100) if total_in else None
        summary.append(SummaryItem(
            tool=spec.name,
            flags=spec.flags,
            ok=len(ok_rows),
            failed=len(failed),
            total_in=total_in,
            total_out=total_out,
            coefficient=round(coefficient, 3) if coefficient else None,
            savings_pct=round(savings, 2) if savings is not None else None,
        ))
    return summary


def ratio_matrix(entries: list[dict], rows: list[RowResult], tools: list[ToolSpec]) -> list[list[str]]:
    """Матрица коэффициентов сжатия: строки — файлы, столбцы — упаковщики."""
    by_key = {(row.file, row.tool): row for row in rows}
    matrix = []
    for entry in entries:
        line = [entry["path"], entry["type"], fmt_bytes(entry["bytes"])]
        for spec in tools:
            row = by_key.get((entry["path"], spec.name))
            line.append(fmt_ratio(row.ratio_pct) if row and row.status == STATUS_OK else "—")
        matrix.append(line)
    return matrix


def size_matrix(entries: list[dict], rows: list[RowResult], tools: list[ToolSpec]) -> list[list[str]]:
    """Матрица размеров результатов: строки — файлы, столбцы — упаковщики."""
    by_key = {(row.file, row.tool): row for row in rows}
    matrix = []
    for entry in entries:
        line = [entry["path"], entry["type"], fmt_bytes(entry["bytes"])]
        for spec in tools:
            row = by_key.get((entry["path"], spec.name))
            if row and row.status == STATUS_OK:
                line.append(fmt_bytes(row.out_bytes))
            else:
                line.append("—")
        matrix.append(line)
    return matrix


__all__ = [
    "RowResult",
    "SummaryItem",
    "ReportMeta",
    "ReportGenerator",
    "summarize",
    "ratio_matrix",
    "size_matrix",
]