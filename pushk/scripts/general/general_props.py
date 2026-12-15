#!/usr/bin/env python3
"""Загрузка свойств исходных файлов и их верификация.

Выделено из pack_std.py для переиспользования и тестируемости.
"""

import hashlib
import json
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import TypedDict

from general.general_stdarch import EXIT_CONFIG, STATUS_OK, STATUS_VERIFY


class SourceEntry(TypedDict):
    """Элемент списка files в orig_data_props.json."""
    path: str
    bytes: int
    type: str
    md5: str
    sha256: str | None


@dataclass(frozen=True)
class VerifyResult:
    """Результат верификации исходного файла."""
    status: str
    actual_size: int
    detail: str


def load_entries(props_path: Path) -> list[SourceEntry]:
    """Прочитать свойства исходных файлов и проверить структуру.

    Возвращает список словарей с ключами path, bytes, type, md5, sha256.
    При ошибке завершает работу с кодом EXIT_CONFIG.
    """
    try:
        payload = json.loads(props_path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        sys.exit(f"Файл свойств не найден: {props_path}")
    except json.JSONDecodeError as exc:
        sys.exit(f"Ошибка разбора {props_path}: {exc}")

    files = payload.get("files")
    if not isinstance(files, list) or not files:
        sys.exit(f"В {props_path} нет непустого списка 'files'")

    required = ("path", "bytes", "type", "md5")
    for idx, entry in enumerate(files):
        if not isinstance(entry, dict):
            sys.exit(f"{props_path}: элемент files[{idx}] не объект")
        missing = [key for key in required if key not in entry]
        if missing:
            sys.exit(f"{props_path}: files[{idx}] без полей: {', '.join(missing)}")

    # Гарантируем наличие sha256 (может отсутствовать в старых props)
    for entry in files:
        entry.setdefault("sha256", None)

    return files  # type: ignore[return-value]


def hash_file(path: Path, algorithm: str) -> str:
    """Посчитать контрольную сумму файла (md5 / sha256)."""
    digest = hashlib.new(algorithm)
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def verify_source(src_path: Path, entry: SourceEntry, verify_sha256: bool) -> VerifyResult:
    """Сверить размер и контрольные суммы исходного файла.

    Возвращает VerifyResult: status == STATUS_OK при успехе.
    """
    if not src_path.is_file():
        return VerifyResult(STATUS_VERIFY, entry["bytes"], f"файл не найден: {src_path}")

    actual_size = src_path.stat().st_size
    if actual_size != entry["bytes"]:
        return VerifyResult(
            STATUS_VERIFY,
            actual_size,
            f"размер {actual_size} != ожидаемого {entry['bytes']}",
        )

    actual_md5 = hash_file(src_path, "md5")
    if actual_md5 != entry["md5"]:
        return VerifyResult(
            STATUS_VERIFY,
            actual_size,
            f"MD5 {actual_md5} != ожидаемого {entry['md5']}",
        )

    if verify_sha256:
        expected_sha = entry.get("sha256")
        if expected_sha:
            actual_sha = hash_file(src_path, "sha256")
            if actual_sha != expected_sha:
                return VerifyResult(
                    STATUS_VERIFY,
                    actual_size,
                    f"SHA256 {actual_sha} != ожидаемого {expected_sha}",
                )

    return VerifyResult(STATUS_OK, actual_size, "")


__all__ = [
    "SourceEntry",
    "VerifyResult",
    "load_entries",
    "hash_file",
    "verify_source",
]