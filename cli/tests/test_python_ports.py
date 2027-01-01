# test_python_ports.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Unit tests for the stdlib Python open ports and MOT I/O helpers."""

from __future__ import annotations

import ctypes
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

_BINDINGS_PYTHON = Path(__file__).resolve().parents[2] / "bindings" / "python"
if str(_BINDINGS_PYTHON) not in sys.path:
    sys.path.insert(0, str(_BINDINGS_PYTHON))

from sushitrack.mot_io import MotDetWriter, MotPredWriter, load_mot_detections  # noqa: E402
from sushitrack.ports import (  # noqa: E402
    DetectionItem,
    TrackOutput,
    run_tracking_loop,
)
from sushitrack.precision import Precision  # noqa: E402
from sushitrack.recipes import sushiai_ctypes  # noqa: E402
from sushitrack.recipes.darknet_recipe import DarknetDetectorPort  # noqa: E402
from sushitrack.recipes.ultralytics_recipe import UltralyticsDetectorPort  # noqa: E402
from sushitrack.recipes.yolox_recipe import ExternalYoloxDetectorPort  # noqa: E402


class _FakeDetector:
    def __init__(self, per_frame):
        self._per_frame = list(per_frame)
        self._i = 0

    def detect(self, _frame):
        items = self._per_frame[self._i]
        self._i += 1
        return items


class _SpyTracker:
    def __init__(self):
        self.fps = 0
        self.calls = []

    def set_frame_rate(self, fps: int) -> None:
        self.fps = fps

    def update(self, detections, dt: float):
        self.calls.append((len(detections), dt))
        return [
            TrackOutput(i + 1, d.x, d.y, d.w, d.h, d.score)
            for i, d in enumerate(detections)
        ]


@pytest.mark.small
def test_tracking_loop_forwards_real_fps_dt_and_empty_frames(tmp_path: Path):
    """run_tracking_loop passes real dt, updates on empty frames, and writes MOT files."""
    detector = _FakeDetector([
        [(10.0, 20.0, 30.0, 40.0, 0.9, 1)],
        [],
        [DetectionItem(12.0, 22.0, 30.0, 40.0, 0.85, 2)],
    ])
    tracker = _SpyTracker()
    det_path = tmp_path / "det.txt"
    pred_path = tmp_path / "pred.txt"

    count = run_tracking_loop(
        frames=["f1", "f2", "f3"],
        detector=detector,
        tracker=tracker,
        sinks=[MotDetWriter(det_path), MotPredWriter(pred_path)],
        fps=25,
    )

    assert count == 3
    assert tracker.fps == 25
    assert [c[0] for c in tracker.calls] == [1, 0, 1]
    assert tracker.calls[0][1] == pytest.approx(1.0 / 25.0)
    loaded = load_mot_detections(det_path)
    assert set(loaded.keys()) == {1, 3}
    assert pred_path.read_text(encoding="utf-8").count("\n") == 2


@pytest.mark.small
def test_darknet_and_external_yolox_recipes_convert_to_top_left_boxes():
    """Reference recipes convert centre-size and xyxy boxes without external ML packages."""
    darknet = DarknetDetectorPort(
        lambda _f: [("car", 85.0, (100.0, 50.0, 40.0, 20.0))],
        class_map={"car": 2},
    )
    dets = darknet.detect(None)
    assert len(dets) == 1
    assert (dets[0].x, dets[0].y, dets[0].w, dets[0].h, dets[0].label) == (80.0, 40.0, 40.0, 20.0, 2)
    assert dets[0].score == pytest.approx(0.85)

    yolox = ExternalYoloxDetectorPort(
        lambda _f: [[10.0, 20.0, 50.0, 80.0, 0.9, 0], [5.0, 5.0, 15.0, 25.0, 0.7, 3]],
        allowed_classes={3},
    )
    ydets = yolox.detect(None)
    assert len(ydets) == 1
    assert (ydets[0].x, ydets[0].y, ydets[0].w, ydets[0].h, ydets[0].label) == (5.0, 5.0, 10.0, 20.0, 3)


@pytest.mark.small
def test_package_reexports_ctypes_binding_and_ports():
    """Importing sushitrack from bindings/python exposes both the C binding and open ports."""
    import sushitrack

    assert hasattr(sushitrack, "Tracker")
    assert hasattr(sushitrack, "TrackState")
    assert hasattr(sushitrack, "find_library")

    class _FakeBindingTracker:
        def update(self, dets, dt=1.0 / 30.0):
            return [SimpleNamespace(track_id=7, x=1.0, y=2.0, width=10.0, height=20.0, score=0.95)]

    port = sushitrack.SushiTrackPort(_FakeBindingTracker())
    tracks = port.update([DetectionItem(1.0, 2.0, 10.0, 20.0, 0.95, 0)], dt=0.04)
    assert len(tracks) == 1
    assert (tracks[0].track_id, tracks[0].w, tracks[0].h) == (7, 10.0, 20.0)


@pytest.mark.small
def test_external_yolox_recipe_asks_its_callable_for_half():
    """fp16 reaches the user's callable as `half=True`, and fp32 adds no keyword."""
    asked: list[dict] = []

    def predict(_frame, **options):
        asked.append(options)
        return []

    ExternalYoloxDetectorPort(predict).detect(None)
    ExternalYoloxDetectorPort(predict, precision="fp16").detect(None)

    assert asked == [{}, {"half": True}]


@pytest.mark.small
@pytest.mark.parametrize(("settings", "asked_for"), [
    ({"quantize": None}, {"quantize": 16}),
    ({"half": False}, {"half": True}),
])
def test_ultralytics_recipe_asks_for_fp16_as_the_installed_version_names_it(
        monkeypatch, settings, asked_for):
    """A version with `quantize` warns about `half`, and one without it does not know `quantize`."""
    asked: list[dict] = []

    class _Model:
        def __init__(self, _weights):
            pass

        def predict(self, _frame, *, conf, classes, verbose, **options):
            asked.append(options)
            return []

    monkeypatch.setitem(sys.modules, "ultralytics", SimpleNamespace(YOLO=_Model))
    monkeypatch.setitem(sys.modules, "ultralytics.utils", SimpleNamespace(DEFAULT_CFG_DICT=settings))

    UltralyticsDetectorPort("yolov8n.pt").detect(None)
    UltralyticsDetectorPort("yolov8n.pt", precision=Precision.FP16).detect(None)

    assert asked == [{}, asked_for]


@pytest.mark.small
def test_darknet_recipe_refuses_fp16_and_names_the_way_to_it():
    """Darknet computes in fp32 alone, so the refusal points at the conversion."""
    with pytest.raises(ValueError, match="st model add"):
        DarknetDetectorPort(lambda _frame: [], precision="fp16")


@pytest.mark.small
def test_sushiai_recipe_lays_its_options_out_as_abi_version_2():
    """`sushiai_detector_options_t` of vision_c.h holds five fields of four bytes."""
    assert sushiai_ctypes.K_EXPECTED_ABI_VERSION == 2
    assert ctypes.sizeof(sushiai_ctypes._Options) == 20
    assert sushiai_ctypes._Options.precision.offset == 16
