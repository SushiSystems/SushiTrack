# sushiai_package.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""The SushiAI package an inference build links, and what that package ships."""

from __future__ import annotations

import sys
from collections.abc import Iterable
from dataclasses import dataclass
from pathlib import Path
from typing import final

from .cmake_cache import read_cache


@final
@dataclass(frozen=True, slots=True)
class SushiAiPackage:
    """One installed SushiAI package.

    Attributes:
        prefix: The folder the package is installed in.
    """

    prefix: Path

    @property
    def runtime_dirs(self) -> list[Path]:
        """Returns the folders that hold every library a process using the package loads."""
        return [self.prefix / "bin", self.prefix / "lib"]

    @property
    def importer(self) -> Path:
        """Returns where the package keeps the program that converts checkpoints."""
        suffix = ".exe" if sys.platform == "win32" else ""
        return self.prefix / "bin" / f"sushiai_import{suffix}"

    @property
    def models(self) -> Path:
        """Returns the folder holding the model file and the name map of each model."""
        return self.prefix / "share" / "sushiai" / "models"


def package_of_tree(build_dir: Path) -> SushiAiPackage | None:
    """Returns the package *build_dir* was configured with, or None when it has none."""
    config = read_cache(build_dir).get("SushiAI_DIR", "")
    # SushiAI_DIR is <prefix>/lib/cmake/SushiAI.
    return SushiAiPackage(Path(config).parents[2]) if config else None


def package_with_importer(build_dirs: Iterable[Path]) -> SushiAiPackage | None:
    """Returns the first package of *build_dirs* that ships the importer, or None."""
    for build_dir in build_dirs:
        package = package_of_tree(build_dir)
        if package is not None and package.importer.is_file():
            return package
    return None
