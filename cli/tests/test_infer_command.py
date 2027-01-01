# test_infer_command.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests for `st infer` command surface and `sushitrack_infer` dispatch."""

from __future__ import annotations

import types
from pathlib import Path

import pytest
from typer.testing import CliRunner

from sushitrack_cli.cli import app
from sushitrack_cli.services import infer as infer_svc


@pytest.mark.small
def test_infer_help_shows_sushiai_and_open_port_flags():
    """`st infer --help` exposes stock SushiAI and open-port options, with no YOLOX flags."""
    result = CliRunner().invoke(app, ["infer", "--help"])
    assert result.exit_code == 0
    assert "--model" in result.output
    assert "--weights" in result.output
    assert "--detector" in result.output
    assert "--detector-plugin" in result.output
    assert "--tracker-plugin" in result.output
    assert "--emit-det" in result.output
    assert "--precision" in result.output
    assert "--ckpt" not in result.output
    assert "--legacy" not in result.output


@pytest.mark.small
def test_infer_service_validates_required_detector_args(tmp_path: Path):
    """Missing model/weights for sushiai or missing detections for mot-file exits 2."""
    cfg = types.SimpleNamespace(test_tracker="sushitrack", tool=None)
    paths = types.SimpleNamespace(root=tmp_path, build=tmp_path / "build", config=tmp_path)

    base = dict(
        source="video.mp4", detector="sushiai", model=None, weights=None,
        detector_plugin=None, detector_config=None, detections=None,
        device="auto", precision=None, conf=None, nms=None, class_agnostic_nms=False,
        classes=None, reid_plugin=None, reid_config=None, tracker="sushitrack",
        tracker_plugin=None, tracker_config=None, emit_det=None, emit_pred=None,
        save=None, headless=True, stress=False, profile=None, forwarded=[],
    )
    assert infer_svc.run(cfg, paths, types.SimpleNamespace(**base)) == 2
    mot = dict(base, detector="mot-file")
    assert infer_svc.run(cfg, paths, types.SimpleNamespace(**mot)) == 2
    plug = dict(base, detector="plugin")
    assert infer_svc.run(cfg, paths, types.SimpleNamespace(**plug)) == 2
