# model_store.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Keeps the detector models `st infer --model <name>` finds by name."""

from __future__ import annotations

from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import final

from .checkpoint_importers import K_MODEL_FILE, K_WEIGHTS_FILE, RunCommand, importers_for
from .sushiai_package import SushiAiPackage

#: The folder below the project root that holds one folder per named model.
K_MODELS_FOLDER = "models"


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

    def add(self, name: str, files: Sequence[Path], package: SushiAiPackage,
            run: RunCommand) -> ModelFiles:
        """Converts the checkpoint *files* with SushiAI's importer and stores it as *name*.

        Args:
            files: One PyTorch weight file, or the `.cfg` and the `.weights` of a Darknet model.
            package: The SushiAI package that ships the importer and the recipes.
            run: Runs a command line in a folder and returns its exit code.

        Raises:
            ModelStoreError: The model is already added, no importer takes the files, one is
                missing, or the import fails.
        """
        sources = [Path(file).resolve() for file in files]
        importer = next((candidate for candidate in importers_for(name, package)
                         if candidate.accepts(sources)), None)
        if importer is None:
            raise ModelStoreError(
                f"SushiAI has no model file and name map for '{name}' (looked in {package.models}), "
                "and the files are neither a Darknet .cfg with its .weights nor an Ultralytics .pt.")
        for source in sources:
            if not source.is_file():
                raise ModelStoreError(f"Checkpoint not found: {source}")
        target = self._folder.resolve() / name
        if name in self.names():
            raise ModelStoreError(
                f"'{name}' is already added, in {target}. Delete that folder to convert it again.")
        target.mkdir(parents=True, exist_ok=True)
        stored = ModelFiles(target / K_MODEL_FILE, target / K_WEIGHTS_FILE)
        stored.weights.unlink(missing_ok=True)
        code = importer.convert(sources, target, run)
        if code != 0 or not stored.model.is_file() or not stored.weights.is_file():
            stored.weights.unlink(missing_ok=True)
            raise ModelStoreError(
                f"The importer did not produce {stored.weights}; its output is above.")
        return stored
