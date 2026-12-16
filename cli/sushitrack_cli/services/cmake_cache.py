# cmake_cache.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reads the variables a configured build tree records."""

from __future__ import annotations

from pathlib import Path


def read_cache(build_dir: Path) -> dict[str, str]:
    """Returns the variables of *build_dir*'s CMakeCache.txt that have a value; empty without one."""
    cache = Path(build_dir) / "CMakeCache.txt"
    if not cache.is_file():
        return {}
    variables: dict[str, str] = {}
    for line in cache.read_text(encoding="utf-8", errors="ignore").splitlines():
        name, colon, rest = line.partition(":")
        value = rest.partition("=")[2].strip()
        if colon and value and not value.endswith("-NOTFOUND"):
            variables[name] = value
    return variables
