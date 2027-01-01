# build_trees.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the build tree of each compiler, build type, sanitizer and feature."""

from __future__ import annotations

from collections.abc import Sequence
from pathlib import Path

from sushicore.tree_catalog import TreeCatalog
from sushicore.tree_name import TreeName
from sushicore.tree_variants import TreeFeature, TreeVariants

#: The word of each `--sanitize` value in the name of its tree.
K_SANITIZER_WORD = {"address": "asan", "thread": "tsan"}

#: The features a tree can be built with; each gives the tree a name of its own.
K_TREE_VARIANTS = TreeVariants((TreeFeature("inference", "SUSHITRACK_BUILD_INFERENCE"),))
K_INFERENCE_FEATURES = ("inference",)


def build_tree(root: Path, compiler: str, build_type: str, sanitizer: str = "",
               inference: bool = False) -> Path:
    """Returns the tree of these four below *root*, such as `build/clang-release-inference`.

    Args:
        compiler: The word of the compiler, as `Paths.compiler` holds it.
        sanitizer: The `--sanitize` value, empty for none.
    """
    word = K_SANITIZER_WORD[sanitizer] if sanitizer else ""
    features = K_INFERENCE_FEATURES if inference else ()
    return TreeName(compiler, build_type, word, features).directory(root)


def tree_catalog(build_types: Sequence[str]) -> TreeCatalog:
    """Returns the kinds of tree `st build` makes of *build_types*, for `st clean`."""
    return TreeCatalog(TreeCatalog.of_build_types(build_types), K_SANITIZER_WORD, K_TREE_VARIANTS)
