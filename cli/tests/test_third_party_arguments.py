# test_third_party_arguments.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Where a build has CMake look for the third-party libraries."""

from __future__ import annotations

from pathlib import Path
from types import SimpleNamespace

import pytest

from sushitrack_cli import third_party_arguments

pytestmark = pytest.mark.small


def _tool(windows=True, vcpkg="/stack/vcpkg"):
    """Build tool settings with the vcpkg tree at *vcpkg*, or with none when it is empty."""
    return SimpleNamespace(is_windows=windows, resolved_vcpkg=lambda root: vcpkg,
                           vcpkg_triplet="x64-windows")


def test_the_vcpkg_tree_of_the_triplet_is_named():
    """Names the folder vcpkg installs the ports of the triplet into."""
    assert third_party_arguments.port_arguments(_tool(), Path("."), ()) == [
        "-DCMAKE_PREFIX_PATH=/stack/vcpkg/installed/x64-windows"]


@pytest.mark.parametrize(("tool", "defines"), [
    (_tool(windows=False), ()),
    (_tool(vcpkg=""), ()),
    (_tool(), ("-DCMAKE_PREFIX_PATH=/mine",)),
])
def test_no_tree_is_named_without_one_or_against_the_callers_prefix(tool, defines):
    """Adds nothing off Windows, without a vcpkg tree, or beside a prefix the caller gave."""
    assert third_party_arguments.port_arguments(tool, Path("."), defines) == []


def test_an_opencv_the_caller_names_is_kept():
    """Looks for no OpenCV when the caller already gives its folder."""
    assert third_party_arguments.opencv_arguments(_tool(), ("-DOpenCV_DIR=/mine",)) == []
