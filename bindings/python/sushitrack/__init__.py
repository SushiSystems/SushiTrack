# __init__.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Stdlib-only Python open ports for plugging external detectors and trackers into SushiTrack."""

from __future__ import annotations

import importlib.util
import sys
from pathlib import Path

from .mot_io import MotDetWriter, MotPredWriter, load_mot_detections
from .ports import (
    BridgeTrackerPort,
    DetectionItem,
    DetectorPort,
    FeatureExtractorPort,
    FrameSinkPort,
    NullFeatureExtractorPort,
    SushiTrackPort,
    TrackerPort,
    TrackOutput,
    run_tracking_loop,
)
from .precision import Precision

__all__ = [
    "BridgeTrackerPort",
    "DetectionItem",
    "DetectorPort",
    "FeatureExtractorPort",
    "FrameSinkPort",
    "MotDetWriter",
    "MotPredWriter",
    "NullFeatureExtractorPort",
    "Precision",
    "SushiTrackPort",
    "TrackOutput",
    "TrackerPort",
    "load_mot_detections",
    "run_tracking_loop",
]


def _reexport_c_binding() -> None:
    """Re-export public symbols from the sibling ctypes binding module ``sushitrack.py``."""
    binding_file = Path(__file__).resolve().parent.parent / "sushitrack.py"
    if not binding_file.is_file():
        return
    spec = importlib.util.spec_from_file_location("_sushitrack_c_binding", binding_file)
    if spec is None or spec.loader is None:
        return
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    for name in getattr(module, "__all__", ()):
        globals()[name] = getattr(module, name)
        if name not in __all__:
            __all__.append(name)


_reexport_c_binding()
