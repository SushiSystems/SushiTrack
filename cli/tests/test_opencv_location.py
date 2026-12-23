# test_opencv_location.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Which OpenCV an inference build links when a machine has several."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushitrack_cli.opencv_location import find_opencv, opencv_config_dirs

pytestmark = pytest.mark.medium

K_HOME = Path("home")
K_DEPS = Path("deps")


def test_a_windows_machine_searches_the_callers_choice_then_vcpkg_then_conda():
    """Lists OpenCV_DIR, the vcpkg port, the active environment and the one `st setup` creates."""
    found = opencv_config_dirs(True, {"OpenCV_DIR": "mine", "CONDA_PREFIX": "active"}, K_HOME,
                               K_DEPS, None)
    assert found == [
        Path("mine"),
        Path("deps/vcpkg/installed/x64-windows/share/opencv4"),
        Path("active/Library/cmake"),
        Path("home/.conda/envs/sushitrack/Library/cmake"),
    ]


def test_a_linux_machine_searches_no_vcpkg_tree():
    """Lists only the conda environment `st setup` creates when nothing else is named."""
    assert opencv_config_dirs(False, {}, K_HOME, K_DEPS, None) == [
        Path("home/.conda/envs/sushitrack/lib/cmake/opencv4")]


def test_the_environments_beside_the_conda_program_are_searched_last(tmp_path):
    """Lists the environment of a conda installed for every user after the one in the home folder."""
    found = opencv_config_dirs(False, {}, K_HOME, K_DEPS, str(tmp_path / "condabin" / "conda"))
    assert found[-1] == tmp_path.resolve() / "envs/sushitrack/lib/cmake/opencv4"


def test_the_first_folder_that_holds_a_config_is_taken(tmp_path):
    """Skips a folder without OpenCVConfig.cmake and takes the first one that has it."""
    folders = [tmp_path / name for name in ("empty", "first", "second")]
    for folder in folders:
        folder.mkdir()
    for folder in folders[1:]:
        (folder / "OpenCVConfig.cmake").write_text("", encoding="utf-8")
    assert find_opencv(folders) == folders[1]


def test_no_folder_with_a_config_finds_nothing(tmp_path):
    """Returns None when no folder holds OpenCVConfig.cmake."""
    assert find_opencv([tmp_path]) is None
