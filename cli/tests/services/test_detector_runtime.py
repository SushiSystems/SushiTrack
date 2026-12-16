# test_detector_runtime.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""What `runtime_dirs` promises: the folders of the packages SushiAI was compiled against."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushitrack_cli.services.detector_runtime import runtime_dirs

pytestmark = pytest.mark.small


def test_runtime_dirs_come_from_the_tree_that_compiled_the_sushiai_package():
    packages = Path("home", "packages")
    config = packages / "sushiai" / "@6d92f0-sushitrack" / "prefix" / "lib" / "cmake" / "SushiAI"
    runtime = packages / "sushiruntime" / "@ff7425-v0.3.1" / "prefix"
    blas = packages / "sushiblas" / "@ff7425-v0.3.1" / "prefix"
    checkout = Path("sources", "sushiai", "v0.3.1")
    caches = {
        checkout / "build" / "pkg-6d92f0" / "CMakeCache.txt": {
            "SushiBLAS_DIR": str(blas / "lib" / "cmake" / "SushiBLAS"),
            "SushiRuntime_DIR": str(runtime / "lib" / "cmake" / "SushiRuntime"),
        },
    }

    found = runtime_dirs(config, checkout, lambda path: caches.get(path, {}))

    prefix = packages / "sushiai" / "@6d92f0-sushitrack" / "prefix"
    assert found == [prefix / "bin", prefix / "lib",
                     blas / "bin", blas / "lib", runtime / "bin", runtime / "lib"]


def test_runtime_dirs_without_a_checkout_are_the_package_folders_only():
    prefix = Path("home", "packages", "sushiai", "@6d92f0-sushitrack", "prefix")

    found = runtime_dirs(prefix / "lib" / "cmake" / "SushiAI", None, lambda path: {})

    assert found == [prefix / "bin", prefix / "lib"]
