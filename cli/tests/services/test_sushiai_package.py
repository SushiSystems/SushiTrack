# test_sushiai_package.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""What `SushiAiPackage` and its lookups promise about an inference build's SushiAI package."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushitrack_cli.services.sushiai_package import (
    SushiAiPackage,
    package_of_tree,
    package_with_importer,
)


def _tree_of(folder: Path, prefix: Path) -> Path:
    folder.mkdir(parents=True)
    config = (prefix / "lib" / "cmake" / "SushiAI").as_posix()
    (folder / "CMakeCache.txt").write_text(f"SushiAI_DIR:PATH={config}\n", encoding="utf-8")
    return folder


@pytest.mark.small
def test_runtime_dirs_are_inside_the_package():
    prefix = Path("home", "packages", "sushiai", "prefix")

    assert SushiAiPackage(prefix).runtime_dirs == [prefix / "bin", prefix / "lib"]


@pytest.mark.medium
def test_package_of_tree_is_the_prefix_of_the_cached_config_folder(tmp_path):
    prefix = tmp_path / "prefix"
    tree = _tree_of(tmp_path / "tree", prefix)

    assert package_of_tree(tree) == SushiAiPackage(prefix)


@pytest.mark.medium
def test_package_of_tree_is_none_for_a_tree_never_configured(tmp_path):
    assert package_of_tree(tmp_path / "tree") is None


@pytest.mark.medium
def test_package_with_importer_passes_over_a_package_that_ships_none(tmp_path):
    bare, full = tmp_path / "bare", tmp_path / "full"
    importer = SushiAiPackage(full).importer
    importer.parent.mkdir(parents=True)
    importer.write_bytes(b"")
    trees = [_tree_of(tmp_path / "debug", bare), _tree_of(tmp_path / "release", full)]

    assert package_with_importer(trees) == SushiAiPackage(full)
