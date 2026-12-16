# test_custom_benchmarks.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Unit tests for `benchmark.json`, open detector tags, multi-class GT and custom trackers."""

from __future__ import annotations

import json
import sys
from pathlib import Path

import pytest

_EVALUATOR_DIR = (
    Path(__file__).resolve().parents[2] / "applications" / "benchmarks" / "mot_engine" / "evaluator"
)
if str(_EVALUATOR_DIR) not in sys.path:
    sys.path.insert(0, str(_EVALUATOR_DIR))

from benchmark_spec import BenchmarkFormatError, load_benchmark_spec  # noqa: E402
from data_loader import load_gt_file  # noqa: E402
from sushitrack_cli.errors import UnknownTrackerError  # noqa: E402
from sushitrack_cli.services import label as label_svc  # noqa: E402


@pytest.mark.small
def test_benchmark_spec_reads_v1_and_rejects_unknown_version_or_keys(tmp_path: Path):
    """benchmark.json requires format_version == 1 and rejects unknown keys or newer versions."""
    manifest = tmp_path / "benchmark.json"
    manifest.write_text(json.dumps({
        "format_version": 1,
        "name": "campus_vehicles",
        "default_fps": 20,
        "valid_classes": [1, 2, 3],
        "distractor_classes": [9],
        "detector_tags": {"private": ["SUSHIAI", "DARKNET"], "public": ["DPM"]},
    }), encoding="utf-8")

    spec = load_benchmark_spec(tmp_path)
    assert spec.name == "campus_vehicles"
    assert spec.default_fps == 20
    assert spec.valid_classes == frozenset({1, 2, 3})
    assert spec.distractor_classes == frozenset({9})
    assert spec.is_private_sequence("SEQ01-SUSHIAI")
    assert spec.is_private_sequence("SEQ01-DARKNET")
    assert not spec.is_private_sequence("SEQ01-DPM")

    manifest.write_text(json.dumps({"format_version": 99}), encoding="utf-8")
    with pytest.raises(BenchmarkFormatError) as err:
        load_benchmark_spec(tmp_path)
    assert "99" in str(err.value)
    assert "1" in str(err.value)

    manifest.write_text(json.dumps({"format_version": 1, "unknown_key": True}), encoding="utf-8")
    with pytest.raises(BenchmarkFormatError):
        load_benchmark_spec(tmp_path)


@pytest.mark.small
def test_data_loader_honours_custom_multiclass_benchmark_spec(tmp_path: Path):
    """Non-pedestrian classes listed in benchmark.json valid_classes are scored as valid."""
    (tmp_path / "benchmark.json").write_text(json.dumps({
        "format_version": 1,
        "name": "vehicles",
        "valid_classes": [2, 3],
        "distractor_classes": [9],
    }), encoding="utf-8")
    gt_file = tmp_path / "seq01" / "gt" / "gt.txt"
    gt_file.parent.mkdir(parents=True)
    gt_file.write_text(
        "1,1,10,20,30,40,1,2,1\n"
        "1,2,50,60,30,40,1,3,1\n"
        "1,3,90,90,10,10,1,9,1\n"
        "1,4,15,15,10,10,1,1,1\n",
        encoding="utf-8",
    )

    loaded = load_gt_file(str(gt_file))
    roles = {det.id: det.role for det in loaded[1]}
    assert roles == {1: "valid", 2: "valid", 3: "distractor", 4: "zero_marked"}


@pytest.mark.small
def test_resolve_tracker_allows_custom_names_only_when_permitted(tmp_path: Path):
    """Built-in tracker check stays strict by default and opens for --eval-only / plugins."""
    with pytest.raises(UnknownTrackerError):
        label_svc.resolve_tracker("my_custom_tracker", allow_custom=False)
    assert label_svc.resolve_tracker("my_custom_tracker", allow_custom=True) == "my_custom_tracker"

    pred = tmp_path / "seq1" / "pred" / "my_custom_tracker" / "seq1.txt"
    pred.parent.mkdir(parents=True)
    pred.write_text("1,1,10,10,20,20,0.9,-1,-1,-1\n", encoding="utf-8")
    assert label_svc.discover_pred_trackers(tmp_path, ["seq1"]) == ["my_custom_tracker"]
