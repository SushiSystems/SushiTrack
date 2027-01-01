# test_infer.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""`st infer` launches the compiled `sushitrack_infer` binary through the workspace's runner."""

from __future__ import annotations

from types import SimpleNamespace

import pytest

from sushitrack_cli.services import artifacts, infer
from sushitrack_cli.services.precision import Precision

pytestmark = pytest.mark.medium


def _args(source, **overrides):
    """Return the options `st infer` parsed, all at their defaults, for *source*."""
    values = dict(
        source=source, detector="sushiai", model="model.json", weights="weights.sushi",
        detector_plugin=None, detector_config=None, detections=None, device="auto",
        precision=None, conf=None, nms=None, class_agnostic_nms=False, classes=None,
        reid_plugin=None, reid_config=None, tracker=None, tracker_plugin=None,
        tracker_config=None, emit_det=None, emit_pred=None, save=None,
        headless=False, stress=False, profile=None, forwarded=[],
    )
    values.update(overrides)
    return SimpleNamespace(**values)


def _checkout(tmp_path):
    """Return the paths of a checkout whose build/bin holds a built `sushitrack_infer`."""
    binary = tmp_path / "build" / "bin" / artifacts.executable_name(infer.INFER_BINARY)
    binary.parent.mkdir(parents=True)
    binary.write_text("", encoding="utf-8")
    return SimpleNamespace(root=tmp_path, inference_build=tmp_path / "build",
                           config=tmp_path / "sushitrack.json", binary=binary)


def test_infer_launches_sushitrack_infer_on_the_source(tmp_path, session):
    cfg = SimpleNamespace(test_tracker="sushitrack", tool=SimpleNamespace())
    paths = _checkout(tmp_path)

    code = infer.run(cfg, paths, _args("clip.mp4"), workspace=session.workspace)

    assert code == 0
    (command,) = session.commands
    assert command[0] == str(paths.binary)
    assert command[command.index("--source") + 1] == "clip.mp4"
    assert command[command.index("--detector") + 1] == "sushiai"
    assert command[command.index("--model") + 1] == "model.json"
    assert command[command.index("--weights") + 1] == "weights.sushi"


def test_infer_passes_the_precision_to_the_binary(tmp_path, session):
    cfg = SimpleNamespace(test_tracker="sushitrack", tool=SimpleNamespace())

    infer.run(cfg, _checkout(tmp_path), _args("clip.mp4", precision=Precision.FP16),
              workspace=session.workspace)

    (command,) = session.commands
    assert command[command.index("--precision") + 1] == "fp16"


def test_infer_refuses_a_precision_for_a_detector_that_has_none(tmp_path, session):
    cfg = SimpleNamespace(test_tracker="sushitrack", tool=SimpleNamespace())
    args = _args("img1", detector="mot-file", detections="det.txt", precision=Precision.FP16)

    code = infer.run(cfg, _checkout(tmp_path), args, workspace=session.workspace)

    assert code == 2 and session.commands == []
    assert session.said("--precision")


def test_infer_without_a_source_exits_two_and_says_so(tmp_path, session):
    cfg = SimpleNamespace(test_tracker="sushitrack", tool=SimpleNamespace())

    code = infer.run(cfg, _checkout(tmp_path), _args(None), workspace=session.workspace)

    assert code == 2 and session.commands == []
    assert session.said("--source")


def test_infer_reports_when_binary_is_not_built(tmp_path, session):
    cfg = SimpleNamespace(test_tracker="sushitrack", tool=SimpleNamespace())
    paths = SimpleNamespace(root=tmp_path, inference_build=tmp_path / "empty_build",
                            config=tmp_path / "sushitrack.json")

    code = infer.run(cfg, paths, _args("clip.mp4"), workspace=session.workspace)

    assert code == 1 and session.commands == []
    assert session.said("st build --inference")


def test_runtime_paths_prioritise_opencv_prefix_over_the_sushiai_package_and_set_qt_plugins(tmp_path, monkeypatch):
    """OpenCV's prefix bin precedes vcpkg bin on PATH and Qt6 platform plugins are configured."""
    import os
    import sys

    conda_lib = tmp_path / "conda" / "Library"
    (conda_lib / "cmake").mkdir(parents=True)
    (conda_lib / "bin").mkdir(parents=True)
    qt_platforms = conda_lib / "lib" / "qt6" / "plugins" / "platforms"
    qt_platforms.mkdir(parents=True)

    package_bin = tmp_path / "sushiai" / "bin"
    package_bin.mkdir(parents=True)
    config = (tmp_path / "sushiai" / "lib" / "cmake" / "SushiAI").as_posix()

    paths = _checkout(tmp_path)
    (paths.inference_build / "CMakeCache.txt").write_text(
        f"OpenCV_DIR:PATH={conda_lib / 'cmake'}\nSushiAI_DIR:PATH={config}\n", encoding="utf-8"
    )

    updated = infer._with_runtime_paths({}, paths)
    path_key = "PATH" if sys.platform == "win32" else "LD_LIBRARY_PATH"
    entries = updated[path_key].split(os.pathsep)
    assert str(conda_lib / "bin") in entries
    assert str(package_bin) in entries
    assert entries.index(str(conda_lib / "bin")) < entries.index(str(package_bin))
    assert updated["QT_QPA_PLATFORM_PLUGIN_PATH"] == str(qt_platforms)
