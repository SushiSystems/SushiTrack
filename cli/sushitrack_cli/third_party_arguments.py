# third_party_arguments.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the places CMake finds the third-party libraries of a build in."""

from __future__ import annotations

from collections.abc import Sequence
from pathlib import Path

from sushicore.provision import home as provision_home
from sushicore.toolchain_args import vcpkg_prefix

from .services.opencv_install import default_candidates, find_opencv


def port_arguments(tool, root: Path, existing_defines: Sequence[str]) -> list[str]:
    """Return the ``-D`` argument that has CMake look first where ``st setup`` installs the ports.

    None off Windows, without a vcpkg tree, or when *existing_defines* already name a prefix.
    """
    if not tool.is_windows or any(d.startswith("-DCMAKE_PREFIX_PATH=") for d in existing_defines):
        return []
    prefix = vcpkg_prefix(tool, root)
    return [f"-DCMAKE_PREFIX_PATH={prefix}"] if prefix else []


def opencv_arguments(tool, existing_defines: Sequence[str]) -> list[str]:
    """Return the ``-D`` flags that let an ``--inference`` configure find OpenCV.

    SushiAI needs none: it is a pinned package and arrives with the other packages.
    """
    if any(d.startswith("-DOpenCV_DIR=") for d in existing_defines):
        return []
    found = find_opencv(default_candidates(tool.is_windows, provision_home.root()))
    return [f"-DOpenCV_DIR={found}"] if found is not None else []
