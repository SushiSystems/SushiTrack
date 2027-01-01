# test_checkpoint_importers.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Which checkpoint files each importer takes, and the command it gives SushiAI's importer."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushitrack_cli.services.checkpoint_importers import FrameworkImporter, importers_for
from sushitrack_cli.services.model_store import ModelStore, ModelStoreError
from sushitrack_cli.services.sushiai_package import SushiAiPackage

K_PACKAGE = SushiAiPackage(Path("package"))
K_DARKNET = FrameworkImporter(K_PACKAGE, "darknet", (".cfg", ".weights"))


def _framework_of(*files: str) -> str | None:
    """Returns the framework `importers_for` picks for *files* of a model with no recipe."""
    for importer in importers_for("mine", K_PACKAGE):
        if importer.accepts([Path(file) for file in files]):
            return importer.framework
    return None


@pytest.mark.small
@pytest.mark.parametrize(("files", "framework"), [
    (("yolov8n.pt",), "ultralytics"),
    (("yolov4.cfg", "yolov4.weights"), "darknet"),
    (("YOLOV4.WEIGHTS", "yolov4.cfg"), "darknet"),
    (("yolov4.cfg",), None),
    (("yolov4.weights",), None),
    (("a.pt", "b.pt"), None),
    (("yolox_s.pth",), None),
])
def test_the_suffixes_choose_the_framework(files, framework):
    assert _framework_of(*files) == framework


@pytest.mark.small
def test_a_darknet_import_names_the_cfg_before_the_weights():
    commands: list[list[str]] = []

    def run(command: list[str], cwd: Path) -> int:
        commands.append(command)
        return 0

    K_DARKNET.convert([Path("a.weights"), Path("a.cfg")], Path("models"), run)

    assert commands == [[str(K_PACKAGE.importer), "darknet", "a.cfg", "a.weights",
                         "--output", "models", "--force"]]


def _write_model(command: list[str], cwd: Path) -> int:
    """Stands in for an import that describes its own architecture."""
    target = Path(command[command.index("--output") + 1])
    (target / "model.json").write_text("{}", encoding="utf-8")
    (target / "weights.sushi").write_bytes(b"weights")
    return 0


@pytest.mark.medium
def test_model_store_adds_an_ultralytics_checkpoint_under_a_free_name(tmp_path):
    checkpoint = tmp_path / "best.pt"
    checkpoint.write_bytes(b"checkpoint")
    store = ModelStore(tmp_path / "root")

    store.add("my-detector", [checkpoint], SushiAiPackage(tmp_path / "sushiai"), _write_model)

    assert store.names() == ["my-detector"]


@pytest.mark.medium
def test_model_store_drops_the_weights_of_an_import_that_failed(tmp_path):
    checkpoint = tmp_path / "best.pt"
    checkpoint.write_bytes(b"checkpoint")
    store = ModelStore(tmp_path / "root")

    def fail_after_writing(command: list[str], cwd: Path) -> int:
        _write_model(command, cwd)
        return 1

    with pytest.raises(ModelStoreError):
        store.add("best", [checkpoint], SushiAiPackage(tmp_path / "sushiai"), fail_after_writing)

    assert store.names() == []
