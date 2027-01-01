# checkpoint_importers.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""The ways SushiAI's importer turns the files of another framework into a model."""

from __future__ import annotations

import shutil
from collections.abc import Callable, Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import Protocol, final

from .sushiai_package import SushiAiPackage

#: The file names every stored model has.
K_MODEL_FILE = "model.json"
K_WEIGHTS_FILE = "weights.sushi"
K_MAP_FILE = "map.json"

#: Runs a command line in a folder and returns its exit code.
RunCommand = Callable[[list[str], Path], int]


class CheckpointImporter(Protocol):
    """Converts one kind of checkpoint into a model file and a weight file."""

    def accepts(self, files: Sequence[Path]) -> bool:
        """Returns whether *files* are a checkpoint of this kind, by number and suffix."""

    def convert(self, files: Sequence[Path], target: Path, run: RunCommand) -> int:
        """Writes the two files into *target* and returns the exit code of the importer."""


@final
@dataclass(frozen=True, slots=True)
class RecipeImporter:
    """Fills a model SushiAI describes, such as YOLOX-X, from a PyTorch weight file.

    Attributes:
        package: The package that ships the importer and the recipes.
        name: The name of the model, whose recipe is a model file and a name map.
    """

    package: SushiAiPackage
    name: str

    @property
    def recipe(self) -> Path:
        """Returns the folder of the recipe, whether or not it exists."""
        return self.package.models / self.name.replace("-", "_")

    def accepts(self, files: Sequence[Path]) -> bool:
        """Returns whether the recipe exists and *files* is one weight file."""
        has_recipe = all((self.recipe / file).is_file() for file in (K_MODEL_FILE, K_MAP_FILE))
        return has_recipe and len(files) == 1

    def convert(self, files: Sequence[Path], target: Path, run: RunCommand) -> int:
        """Converts the weights under the recipe's names and copies its model file."""
        model = self.recipe / K_MODEL_FILE
        code = run([str(self.package.importer), "weights", str(model), str(files[0]),
                    "--map", str(self.recipe / K_MAP_FILE),
                    "--output", str(target / K_WEIGHTS_FILE)], self.package.prefix)
        if code == 0:
            shutil.copyfile(model, target / K_MODEL_FILE)
        return code


@final
@dataclass(frozen=True, slots=True)
class FrameworkImporter:
    """Converts a checkpoint that describes its own architecture.

    Attributes:
        package: The package that ships the importer.
        framework: The name the importer gives the format.
        suffixes: The suffix of each file, in the order the importer takes them.
    """

    package: SushiAiPackage
    framework: str
    suffixes: tuple[str, ...]

    def accepts(self, files: Sequence[Path]) -> bool:
        """Returns whether *files* hold one file of each suffix, in any order."""
        return sorted(file.suffix.lower() for file in files) == sorted(self.suffixes)

    def convert(self, files: Sequence[Path], target: Path, run: RunCommand) -> int:
        """Lets the importer write the model file and the weights from *files*."""
        ordered = sorted(files, key=lambda file: self.suffixes.index(file.suffix.lower()))
        return run([str(self.package.importer), self.framework, *map(str, ordered),
                    "--output", str(target), "--force"], self.package.prefix)


def importers_for(name: str, package: SushiAiPackage) -> tuple[CheckpointImporter, ...]:
    """Returns the importers to try for the model *name*, the first that accepts wins."""
    return (
        RecipeImporter(package, name),
        FrameworkImporter(package, "darknet", (".cfg", ".weights")),
        FrameworkImporter(package, "ultralytics", (".pt",)),
    )
