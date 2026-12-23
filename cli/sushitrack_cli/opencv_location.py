# opencv_location.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Finds the OpenCV an inference build links."""

from __future__ import annotations

import os
import shutil
from collections.abc import Mapping, Sequence
from pathlib import Path

#: The conda environment `st setup --inference` creates.
K_CONDA_ENV = "sushitrack"


def opencv_config_dirs(is_windows: bool, environ: Mapping[str, str], home: Path,
                       deps_home: Path, conda: str | None) -> list[Path]:
    """Returns the folders that may hold OpenCVConfig.cmake, the preferred one first."""
    below = Path("Library", "cmake") if is_windows else Path("lib", "cmake", "opencv4")
    found: list[Path] = []
    explicit = environ.get("OpenCV_DIR", "").strip()
    if explicit:
        found.append(Path(explicit))
    if is_windows:
        found.append(deps_home / "vcpkg" / "installed" / "x64-windows" / "share" / "opencv4")
    active = environ.get("CONDA_PREFIX", "").strip()
    if active:
        found.append(Path(active) / below)
    found.append(home / ".conda" / "envs" / K_CONDA_ENV / below)
    if conda:
        found.append(Path(conda).resolve().parent.parent / "envs" / K_CONDA_ENV / below)
    return found


def find_opencv(candidates: Sequence[Path]) -> Path | None:
    """Returns the first of *candidates* that holds OpenCVConfig.cmake, or None."""
    return next((path for path in candidates if (path / "OpenCVConfig.cmake").is_file()), None)


def default_candidates(is_windows: bool, deps_home: Path) -> list[Path]:
    """Returns the candidate folders of this process: its environment, home folder and conda."""
    return opencv_config_dirs(is_windows, os.environ, Path.home(), deps_home,
                              shutil.which("conda"))
