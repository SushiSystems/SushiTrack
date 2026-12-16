# model_store.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Keeps the detector models `st infer --model <name>` finds by name."""

from __future__ import annotations

import shutil
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path
from typing import final

from .sushiai_package import SushiAiPackage

#: The folder below the project root that holds one folder per named model.
K_MODELS_FOLDER = "models"

K_MODEL_FILE = "model.json"
K_WEIGHTS_FILE = "weights.sushi"
K_MAP_FILE = "map.json"



class ModelStoreError(Exception):
    """A named model cannot be found or added; the message says what to do."""


@dataclass(frozen=True, slots=True)
class ModelFiles:
    """The two files a SushiAI detector loads."""

    model: Path
    weights: Path


@final
class ModelStore:
    """The named models of one checkout.

    Args:
        root: The SushiTrack checkout; models live below its `models/` folder.
    """

    def __init__(self, root: Path) -> None:
        self._folder = Path(root) / K_MODELS_FOLDER

    def find(self, name: str) -> ModelFiles:
        """Returns the files of the model *name*.

        Raises:
            ModelStoreError: No complete model has that name.
        """
        files = ModelFiles(self._folder / name / K_MODEL_FILE, self._folder / name / K_WEIGHTS_FILE)
        if files.model.is_file() and files.weights.is_file():
            return files
        known = ", ".join(self.names()) or "none yet"
        raise ModelStoreError(
            f"No model named '{name}' (installed: {known}). Add it with: "
            f"st model add {name} <checkpoint>")

    def names(self) -> list[str]:
        """Returns the names of the complete models, sorted."""
        if not self._folder.is_dir():
            return []
        return sorted(entry.name for entry in self._folder.iterdir()
                      if (entry / K_MODEL_FILE).is_file() and (entry / K_WEIGHTS_FILE).is_file())

    def add(self, name: str, checkpoint: Path, package: SushiAiPackage,
            run: Callable[[list[str], Path], int]) -> ModelFiles:
        """Converts *checkpoint* with SushiAI's importer and stores it as *name*.

        Args:
            package: The SushiAI package that ships the importer and the files of *name*.
            run: Runs a command line in a folder and returns its exit code.

        Raises:
            ModelStoreError: The model is already added, SushiAI describes no such model, the
                checkpoint is missing, or the import fails.
        """
        recipe = package.models / name.replace("-", "_")
        model, name_map = recipe / K_MODEL_FILE, recipe / K_MAP_FILE
        if not model.is_file() or not name_map.is_file():
            raise ModelStoreError(
                f"SushiAI has no model file and name map for '{name}' (looked in {recipe}).")
        source = Path(checkpoint).resolve()
        if not source.is_file():
            raise ModelStoreError(f"Checkpoint not found: {source}")
        target = self._folder.resolve() / name
        if name in self.names():
            raise ModelStoreError(
                f"'{name}' is already added, in {target}. Delete that folder to convert it again.")
        target.mkdir(parents=True, exist_ok=True)
        weights = target / K_WEIGHTS_FILE
        weights.unlink(missing_ok=True)
        code = run([str(package.importer), "weights", str(model), str(source),
                    "--map", str(name_map), "--output", str(weights)], package.prefix)
        if code != 0 or not weights.is_file():
            raise ModelStoreError(f"The importer did not produce {weights}; its output is above.")
        shutil.copyfile(model, target / K_MODEL_FILE)
        return ModelFiles(target / K_MODEL_FILE, weights)

