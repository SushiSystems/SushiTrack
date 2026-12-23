# opencv_install.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Installs the OpenCV an inference build links from conda-forge when none exists."""

from __future__ import annotations

import shutil
from collections.abc import Callable
from pathlib import Path
from typing import final

from ..opencv_location import K_CONDA_ENV

#: The conda-forge package and release line that environment holds.
K_CONDA_SPEC = "libopencv=4.13"


@final
class OpenCvInstall:
    """Makes an OpenCV available to the inference build.

    Args:
        find: Returns the OpenCV config folder, or None when there is none.
        which: Resolves a program name to its path, or None.
        run: Runs a command line and returns its exit code.
        is_windows: Whether conda-forge is the source; elsewhere the system package manager is.
    """

    def __init__(self, find: Callable[[], Path | None],
                 run: Callable[[list[str]], int], is_windows: bool,
                 which: Callable[[str], str | None] = shutil.which) -> None:
        self._find = find
        self._run = run
        self._is_windows = is_windows
        self._which = which

    def ensure(self, console, dry_run: bool) -> bool:
        """Installs OpenCV when none is found; returns whether an inference build can link one."""
        found = self._find()
        if found is not None:
            console.success(f"OpenCV found: {found}")
            return True
        if not self._is_windows:
            console.error("OpenCV was not found. Install it with: sudo apt install libopencv-dev")
            return False
        conda = self._which("conda")
        if not conda:
            console.error("OpenCV was not found and conda is not on PATH. Install Miniconda "
                          "(https://docs.conda.io/projects/miniconda) and run this again.")
            return False
        command = [conda, "create", "-y", "-n", K_CONDA_ENV, "-c", "conda-forge",
                   "--override-channels", K_CONDA_SPEC]
        console.info(f"Installing OpenCV into the conda environment '{K_CONDA_ENV}' (about 2 GB).")
        if dry_run:
            console.info(" ".join(command))
            return True
        if self._run(command) != 0 or self._find() is None:
            console.error("conda could not install OpenCV; its output is above.")
            return False
        console.success(f"OpenCV installed: {self._find()}")
        return True
