# test_model_store.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""What `ModelStore` promises: finding a model by name and adding one through SushiAI."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushitrack_cli.services.model_store import ModelStore, ModelStoreError
from sushitrack_cli.services.sushiai_package import SushiAiPackage

pytestmark = pytest.mark.medium


def _sushiai(tmp_path: Path) -> SushiAiPackage:
    package = SushiAiPackage(tmp_path / "sushiai")
    recipe = package.models / "yolox_x"
    recipe.mkdir(parents=True)
    (recipe / "model.json").write_text('{"name": "x"}', encoding="utf-8")
    (recipe / "map.json").write_text("{}", encoding="utf-8")
    return package


def _importer(command: list[str], cwd: Path) -> int:
    Path(command[command.index("--output") + 1]).write_bytes(b"weights")
    return 0


def test_model_store_finds_a_model_it_added_by_name(tmp_path):
    checkpoint = tmp_path / "mot17x.pth.tar"
    checkpoint.write_bytes(b"checkpoint")
    store = ModelStore(tmp_path / "root")

    store.add("yolox-x", [checkpoint], _sushiai(tmp_path), _importer)

    files = store.find("yolox-x")
    assert files.model.read_text(encoding="utf-8") == '{"name": "x"}'
    assert files.weights.read_bytes() == b"weights"


def test_model_store_names_the_add_command_for_an_unknown_name(tmp_path):
    with pytest.raises(ModelStoreError, match="st model add yolox-x"):
        ModelStore(tmp_path).find("yolox-x")


def test_model_store_refuses_a_name_sushiai_does_not_describe(tmp_path):
    with pytest.raises(ModelStoreError, match="no model file and name map"):
        ModelStore(tmp_path).add("unknown", [tmp_path / "a.pth"], _sushiai(tmp_path), _importer)


def test_model_store_does_not_list_a_model_whose_import_failed(tmp_path):
    checkpoint = tmp_path / "bad.pth"
    checkpoint.write_bytes(b"x")
    store = ModelStore(tmp_path / "root")

    with pytest.raises(ModelStoreError):
        store.add("yolox-x", [checkpoint], _sushiai(tmp_path), lambda command, cwd: 1)

    assert store.names() == []


def test_model_store_refuses_a_name_that_is_already_added(tmp_path):
    checkpoint = tmp_path / "mot17x.pth.tar"
    checkpoint.write_bytes(b"checkpoint")
    package = _sushiai(tmp_path)
    store = ModelStore(tmp_path / "root")
    store.add("yolox-x", [checkpoint], package, _importer)

    with pytest.raises(ModelStoreError, match="already added"):
        store.add("yolox-x", [checkpoint], package, _importer)


def test_model_store_clears_the_weights_an_unfinished_import_left(tmp_path):
    checkpoint = tmp_path / "mot17x.pth.tar"
    checkpoint.write_bytes(b"checkpoint")
    leftover = tmp_path / "root" / "models" / "yolox-x" / "weights.sushi"
    leftover.parent.mkdir(parents=True)
    leftover.write_bytes(b"half")
    was_there: list[bool] = []

    def run(command: list[str], cwd: Path) -> int:
        was_there.append(leftover.exists())
        return _importer(command, cwd)

    ModelStore(tmp_path / "root").add("yolox-x", [checkpoint], _sushiai(tmp_path), run)

    assert was_there == [False]


def test_model_store_converts_with_the_importer_the_package_ships(tmp_path):
    checkpoint = tmp_path / "mot17x.pth.tar"
    checkpoint.write_bytes(b"checkpoint")
    package = _sushiai(tmp_path)
    commands: list[list[str]] = []

    def run(command: list[str], cwd: Path) -> int:
        commands.append(command)
        return _importer(command, cwd)

    ModelStore(tmp_path / "root").add("yolox-x", [checkpoint], package, run)

    assert [command[:2] for command in commands] == [[str(package.importer), "weights"]]
