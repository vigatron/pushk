#!/usr/bin/env python3
"""Работа с путями: раскладка результатов, очистка, разрешение путей.

Выделено из pack_std.py для переиспользования.
"""

from pathlib import Path
from typing import Iterable

from general.general_stdarch import ToolSpec


def resolve_path(value: str | Path, base: Path) -> Path:
    """Разрешить путь: абсолютный как есть, относительный — от базового."""
    path = Path(value)
    return path if path.is_absolute() else base / path


class ResultLayout:
    """Раскладка результатов: `data/<...>` -> `results/<...>/<stem>.<ext>`.

    Повторяет логику benchmarks.md: каталог результата — имя файла
    вместе с расширением.
    """

    def __init__(self, project_root: Path, results_root: Path):
        self.project_root = project_root
        self.results_root = results_root

    def target_dir(self, entry: dict) -> Path:
        """Каталог для результатов данного файла: `results/<rel parent>/<file.name>`."""
        rel = Path(entry["path"])
        parts = rel.parts
        if parts and parts[0] == "data":
            parts = parts[1:]
        rel_key = Path(*parts)
        return self.results_root / rel_key.parent / rel_key.name

    def stem(self, entry: dict) -> str:
        """Stem результата: имя файла без последнего расширения."""
        rel = Path(entry["path"])
        parts = rel.parts
        if parts and parts[0] == "data":
            parts = parts[1:]
        rel_key = Path(*parts)
        return rel_key.stem if rel_key.suffix else rel_key.name

    def source_basename(self, entry: dict) -> str:
        """Basename исходного файла (для команд архиваторов)."""
        return Path(entry["path"]).name

    def clean_outputs(self, file_dir: Path, stem: str, tools: Iterable[ToolSpec]) -> None:
        """Удалить прежние результаты этого скрипта, не трогая прочие файлы."""
        for spec in tools:
            (file_dir / f"{stem}{spec.ext}").unlink(missing_ok=True)
        (file_dir / "pack_std.log").unlink(missing_ok=True)

    def log_path(self, file_dir: Path) -> Path:
        """Путь к лог-файлу для данного файла."""
        return file_dir / "pack_std.log"


__all__ = [
    "resolve_path",
    "ResultLayout",
]