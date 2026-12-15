#!/usr/bin/env python3
"""Пакетная обработка файлов: прогон упаковщиков, прогресс, параллелизм.

Выделено из pack_std.py для переиспользования и тестируемости.
"""

import threading
import time
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable

from general.general_markdown import fmt_bytes
from general.general_props import SourceEntry, VerifyResult, verify_source
from general.general_stdarch import (
    STATUS_OK,
    STATUS_VERIFY,
    ToolResult,
    ToolSpec,
    run_tool,
)
from general.general_paths import ResultLayout


@dataclass(frozen=True)
class RowResult:
    """Строка результата для отчёта (совместима с general_report.RowResult)."""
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


class BatchProcessor:
    """Обрабатывает список файлов всеми выбранными упаковщиками."""

    def __init__(
        self,
        tools: list[ToolSpec],
        results_root: Path,
        project_root: Path,
        timeout: int = 1800,
        keep: bool = False,
        verify: bool = True,
        verify_sha256: bool = False,
    ):
        self.tools = tools
        self.layout = ResultLayout(project_root, results_root)
        self.timeout = timeout
        self.keep = keep
        self.verify = verify
        self.verify_sha256 = verify_sha256

    def process(self, entry: SourceEntry) -> list[RowResult]:
        """Обработать один файл всеми упаковщиками. Возвращает список RowResult."""
        src_path = self.layout.project_root / entry["path"]

        file_dir = self.layout.target_dir(entry)
        stem = self.layout.stem(entry)
        file_dir.mkdir(parents=True, exist_ok=True)
        if not self.keep:
            self.layout.clean_outputs(file_dir, stem, self.tools)

        # Верификация исходника
        if self.verify:
            verify_result = verify_source(src_path, entry, self.verify_sha256)
        elif src_path.is_file():
            verify_result = VerifyResult(STATUS_OK, src_path.stat().st_size, "")
        else:
            verify_result = VerifyResult(STATUS_VERIFY, entry["bytes"], f"файл не найден: {src_path}")

        log_chunks = []

        def make_row(spec: ToolSpec, status: str, rc: int | None,
                     out_size: int | None, output_rel: str = "", seconds: float = 0.0) -> RowResult:
            ratio = (
                round(out_size / verify_result.actual_size * 100, 2)
                if out_size is not None and verify_result.actual_size
                else None
            )
            return RowResult(
                file=entry["path"],
                type=entry["type"],
                tool=spec.name,
                in_bytes=verify_result.actual_size,
                out_bytes=out_size,
                ratio_pct=ratio,
                seconds=round(seconds, 2),
                status=status,
                rc=rc,
                output=output_rel,
            )

        # Если верификация не прошла — вернуть строки с ошибкой для всех упаковщиков
        if verify_result.status != STATUS_OK:
            log_chunks.append(f"# {entry['path']}")
            log_chunks.append(f"Верификация не пройдена: {verify_result.detail}")
            rows = [make_row(spec, STATUS_VERIFY, None, None) for spec in self.tools]
            self.layout.log_path(file_dir).write_text(
                "\n".join(log_chunks) + "\n", encoding="utf-8"
            )
            return rows

        # Верификация прошла — запускаем упаковщики
        log_chunks.append(f"# {entry['path']}")
        log_chunks.append(f"type={entry['type']}, bytes={verify_result.actual_size}, md5={entry['md5']}")
        log_chunks.append("")

        rows = []
        for spec in self.tools:
            out_path = file_dir / f"{stem}{spec.ext}"
            result = run_tool(spec, src_path, out_path, timeout=self.timeout)

            output_rel = ""
            if result.output is not None:
                output_rel = (
                    str(result.output.relative_to(self.layout.project_root))
                    if result.output.is_relative_to(self.layout.project_root)
                    else str(result.output)
                )
            log_chunks.append(result.log_text)
            log_chunks.append("")

            rows.append(make_row(
                spec, result.status, result.rc, result.out_size,
                output_rel, result.seconds,
            ))

        self.layout.log_path(file_dir).write_text(
            "\n".join(log_chunks).rstrip() + "\n", encoding="utf-8"
        )
        return rows


class BatchRunner:
    """Запускает пакетную обработку с прогрессом, параллелизмом, fail-fast."""

    def __init__(self, processor: BatchProcessor):
        self.processor = processor
        self._print_lock = threading.Lock()
        self._stop_event = threading.Event()

    def run(
        self,
        entries: list[SourceEntry],
        jobs: int = 1,
        fail_fast: bool = False,
    ) -> list[RowResult]:
        """Обработать все файлы. Возвращает объединённый список строк результатов."""
        all_rows: list[RowResult] = []

        def work(item: tuple[int, SourceEntry]) -> list[RowResult]:
            idx, entry = item
            if self._stop_event.is_set():
                return []
            started = time.monotonic()
            rows = self.processor.process(entry)
            elapsed = time.monotonic() - started
            ok_count = sum(1 for row in rows if row.status == STATUS_OK)
            in_size = rows[0].in_bytes if rows else entry["bytes"]

            with self._print_lock:
                print(
                    f"[{idx:>2}/{len(entries)}] {entry['path']:<46} {entry['type']:<6} "
                    f"{fmt_bytes(in_size):>9} B  OK {ok_count}/{len(rows)}  {elapsed:6.1f}s"
                )
                for row in rows:
                    if row.status != STATUS_OK:
                        print(
                            f"            {row.tool}: {row.status}"
                            f"{'  rc=' + str(row.rc) if row.rc is not None else ''}"
                        )

            if fail_fast and any(row.status != STATUS_OK for row in rows):
                self._stop_event.set()
            return rows

        if jobs == 1:
            for item in enumerate(entries, start=1):
                all_rows.extend(work(item))
                if self._stop_event.is_set():
                    break
        else:
            with ThreadPoolExecutor(max_workers=jobs) as executor:
                for rows in executor.map(work, enumerate(entries, start=1)):
                    all_rows.extend(rows or [])
                    if self._stop_event.is_set():
                        break

        return all_rows


__all__ = [
    "RowResult",
    "BatchProcessor",
    "BatchRunner",
]