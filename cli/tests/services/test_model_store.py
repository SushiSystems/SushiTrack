# test_model_store.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""What `ModelStore` promises: finding a model by name and adding one through SushiAI."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushitrack_cli.services.model_store import ModelStore, ModelStoreError

pytestmark = pytest.mark.medium


def _sushiai(tmp_path: Path) -> Path:
    recipe = tmp_path / "sushiai" / "applications" / "examples" / "yolox_x"
    recipe.mkdir(parents=True)
    (recipe / "model.json").write_text('{"name": "x"}', encoding="utf-8")
    (recipe / "map.json").write_text("{}", encoding="utf-8")
    programs = tmp_path / "sushiai" / "build" / "default-debug" / "applications" / "programs"
    programs.mkdir(parents=True)
    (programs / "sushiai_import").write_bytes(b"")
    return tmp_path / "sushiai"


def _importer(command: list[str], cwd: Path) -> int:
    Path(command[command.index("--output") + 1]).write_bytes(b"weights")
    return 0


def test_model_store_finds_a_model_it_added_by_name(tmp_path):
    checkpoint = tmp_path / "mot17x.pth.tar"
    checkpoint.write_bytes(b"checkpoint")
    store = ModelStore(tmp_path / "root")

    store.add("yolox-x", checkpoint, _sushiai(tmp_path), _importer)

    files = store.find("yolox-x")
    assert files.model.read_text(encoding="utf-8") == '{"name": "x"}'
    assert files.weights.read_bytes() == b"weights"


def test_model_store_names_the_add_command_for_an_unknown_name(tmp_path):
    with pytest.raises(ModelStoreError, match="st model add yolox-x"):
        ModelStore(tmp_path).find("yolox-x")


def test_model_store_refuses_a_name_sushiai_does_not_describe(tmp_path):
    with pytest.raises(ModelStoreError, match="no model file and name map"):
        ModelStore(tmp_path).add("unknown", tmp_path / "a.pth", _sushiai(tmp_path), _importer)


def test_model_store_does_not_list_a_model_whose_import_failed(tmp_path):
    checkpoint = tmp_path / "bad.pth"
    checkpoint.write_bytes(b"x")
    store = ModelStore(tmp_path / "root")

    with pytest.raises(ModelStoreError):
        store.add("yolox-x", checkpoint, _sushiai(tmp_path), lambda command, cwd: 1)

    assert store.names() == []


def test_model_store_builds_sushiai_first_when_the_importer_is_not_built(tmp_path):
    checkpoint = tmp_path / "mot17x.pth.tar"
    checkpoint.write_bytes(b"checkpoint")
    sushiai = _sushiai(tmp_path)
    (sushiai / "build" / "default-debug" / "applications" / "programs" / "sushiai_import").unlink()
    commands: list[list[str]] = []

    def run(command: list[str], cwd: Path) -> int:
        commands.append(command)
        return 0 if command[1] == "build" else _importer(command, cwd)

    ModelStore(tmp_path / "root").add("yolox-x", checkpoint, sushiai, run)

    assert [command[1] for command in commands] == ["build", "import"]
