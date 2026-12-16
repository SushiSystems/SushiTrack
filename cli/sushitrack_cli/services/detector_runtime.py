# detector_runtime.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Finds the shared libraries the SushiAI detector loads at run time."""

from __future__ import annotations

import re
from collections.abc import Callable, Mapping
from pathlib import Path

from sushicore import deps_fragment
from sushicore.provision import sushi_sources

from .inference_tool import K_INFERENCE_FRAGMENT

#: The CMake variables naming the packages SushiAI is compiled against.
K_LIBRARY_VARIABLES = ("SushiBLAS_DIR", "SushiRuntime_DIR")

#: A resolved package folder, `@<key>-<consumer>`; the key names the tree that built it.
K_PACKAGE_FOLDER = re.compile(r"^@([0-9a-f]+)-")


def locate_sushiai(root: Path) -> Path | None:
    """Returns the SushiAI checkout an inference build of *root* uses, or None."""
    fragment = Path(root) / K_INFERENCE_FRAGMENT
    if not fragment.is_file():
        return None
    pin = next((p for p in deps_fragment.pins_at(fragment) if p.name == "sushiai"), None)
    source = sushi_sources.resolve(Path(root), "sushiai", pin.version) if pin else None
    return source.path if source is not None else None


def runtime_dirs(sushiai_config: Path, checkout: Path | None,
                 read_cache: Callable[[Path], Mapping[str, str]]) -> list[Path]:
    """Returns the library folders of SushiAI and of the packages it was compiled against.

    The folders are read from the CMake cache of the tree that compiled SushiAI, so they are
    the versions its headers came from.

    Args:
        sushiai_config: The `SushiAI_DIR` the SushiTrack build tree was configured with.
        checkout: The SushiAI checkout, or None when there is none.
        read_cache: Returns the variables of a `CMakeCache.txt`, empty when it is absent.
    """
    prefix = sushiai_config.parents[2]
    folders = [prefix / "bin", prefix / "lib"]
    package = K_PACKAGE_FOLDER.match(prefix.parent.name)
    if package is None:
        tree = sushiai_config
    elif checkout is not None:
        tree = checkout / "build" / f"pkg-{package.group(1)}"
    else:
        return folders
    cache = read_cache(tree / "CMakeCache.txt")
    for variable in K_LIBRARY_VARIABLES:
        value = cache.get(variable, "")
        if value:
            library = Path(value).parents[2]
            folders += [library / "bin", library / "lib"]
    return folders
