# ports.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Stdlib-only Protocol seams and tracker adapters for Python open ports."""

from __future__ import annotations

import ctypes
from collections.abc import Iterable, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Protocol, final


@final
@dataclass(slots=True)
class DetectionItem:
    """One top-left `(x, y, w, h)` detection in source pixels with optional ReID embedding."""

    x: float
    y: float
    w: float
    h: float
    score: float
    label: int = 0
    feature: tuple[float, ...] = ()


@final
@dataclass(frozen=True, slots=True)
class TrackOutput:
    """One confirmed track emitted by a TrackerPort."""

    track_id: int
    x: float
    y: float
    w: float
    h: float
    score: float


class DetectorPort(Protocol):
    """Detects objects in one frame as top-left `(x, y, w, h, score, label)` tuples or DetectionItems."""

    def detect(self, frame: Any) -> Sequence[DetectionItem | tuple[float, float, float, float, float, int]]:
        """Return detections for *frame*."""


class FeatureExtractorPort(Protocol):
    """Computes appearance embeddings aligned 1:1 with *detections*."""

    def extract(self, frame: Any, detections: Sequence[DetectionItem]) -> Sequence[Sequence[float]]:
        """Return one float sequence per detection."""


class TrackerPort(Protocol):
    """Associates per-frame detections into confirmed tracks with real frame rate and dt."""

    def set_frame_rate(self, fps: int) -> None:
        """Configure timing parameters for *fps* frames per second."""

    def update(self, detections: Sequence[DetectionItem], dt: float) -> Sequence[TrackOutput]:
        """Advance the tracker by *dt* seconds with *detections*."""


class FrameSinkPort(Protocol):
    """Receives per-frame detections and tracks; returning False stops the loop."""

    def on_frame(self, frame_id: int, frame: Any, detections: Sequence[DetectionItem],
                 tracks: Sequence[TrackOutput]) -> bool:
        """Handle one processed frame."""

    def finish(self) -> None:
        """Flush and release sink resources."""


@final
class NullFeatureExtractorPort:
    """No-op FeatureExtractorPort used when ReID is disabled."""

    def extract(self, frame: Any, detections: Sequence[DetectionItem]) -> Sequence[Sequence[float]]:
        """Return an empty embedding for each detection."""
        return [() for _ in detections]


class _CDetection(ctypes.Structure):
    """ctypes layout matching `CDetection` in applications/tracker_bridge/tracker_bridge.h."""

    _fields_ = [
        ("x", ctypes.c_float),
        ("y", ctypes.c_float),
        ("w", ctypes.c_float),
        ("h", ctypes.c_float),
        ("score", ctypes.c_float),
        ("label", ctypes.c_int),
        ("feat", ctypes.POINTER(ctypes.c_float)),
        ("feat_dim", ctypes.c_int),
    ]


class _CTrackResult(ctypes.Structure):
    """ctypes layout matching `CTrackResult` in applications/tracker_bridge/tracker_bridge.h."""

    _fields_ = [
        ("track_id", ctypes.c_int),
        ("x", ctypes.c_float),
        ("y", ctypes.c_float),
        ("w", ctypes.c_float),
        ("h", ctypes.c_float),
        ("score", ctypes.c_float),
    ]


@final
class BridgeTrackerPort:
    """Drives any tracker registered in `tracker_bridge` via ctypes with real fps and dt."""

    def __init__(self, library_path: str | Path, tracker_name: str = "sushitrack",
                 max_results: int = 1024) -> None:
        """Load *library_path* and instantiate *tracker_name*."""
        self._lib = ctypes.CDLL(str(library_path))
        self._lib.create_tracker.argtypes = [ctypes.c_char_p]
        self._lib.create_tracker.restype = ctypes.c_void_p
        self._lib.delete_tracker.argtypes = [ctypes.c_void_p]
        self._lib.delete_tracker.restype = None
        self._lib.tracker_set_frame_rate_c.argtypes = [ctypes.c_void_p, ctypes.c_int]
        self._lib.tracker_set_frame_rate_c.restype = ctypes.c_int
        self._lib.tracker_process_dt_c.argtypes = [
            ctypes.c_void_p,
            ctypes.POINTER(_CDetection),
            ctypes.c_int,
            ctypes.c_float,
            ctypes.POINTER(_CTrackResult),
            ctypes.POINTER(ctypes.c_int),
            ctypes.c_int,
        ]
        self._lib.tracker_process_dt_c.restype = ctypes.c_int

        self._handle = self._lib.create_tracker(tracker_name.encode("utf-8"))
        if not self._handle:
            raise RuntimeError(f"tracker_bridge could not create tracker '{tracker_name}'")
        self._max_results = max_results
        self._out_buf = (_CTrackResult * max_results)()

    def set_frame_rate(self, fps: int) -> None:
        """Forward *fps* to `tracker_set_frame_rate_c`."""
        rc = self._lib.tracker_set_frame_rate_c(self._handle, int(fps))
        if rc != 0:
            raise RuntimeError(f"tracker_set_frame_rate_c({fps}) failed with status {rc}")

    def update(self, detections: Sequence[DetectionItem], dt: float) -> list[TrackOutput]:
        """Forward *detections* and real *dt* to `tracker_process_dt_c`."""
        count = len(detections)
        c_dets = (_CDetection * count)() if count else None
        kept_arrays: list[Any] = []
        for idx, det in enumerate(detections):
            feat_ptr = ctypes.POINTER(ctypes.c_float)()
            feat_dim = len(det.feature)
            if feat_dim > 0:
                arr = (ctypes.c_float * feat_dim)(*det.feature)
                kept_arrays.append(arr)
                feat_ptr = ctypes.cast(arr, ctypes.POINTER(ctypes.c_float))
            c_dets[idx] = _CDetection(det.x, det.y, det.w, det.h, det.score, int(det.label),
                                      feat_ptr, feat_dim)

        out_n = ctypes.c_int(0)
        rc = self._lib.tracker_process_dt_c(
            self._handle, c_dets, count, ctypes.c_float(dt),
            self._out_buf, ctypes.byref(out_n), self._max_results,
        )
        if rc not in (0, 2):
            raise RuntimeError(f"tracker_process_dt_c failed with status {rc}")
        return [
            TrackOutput(
                int(self._out_buf[i].track_id), float(self._out_buf[i].x),
                float(self._out_buf[i].y), float(self._out_buf[i].w),
                float(self._out_buf[i].h), float(self._out_buf[i].score),
            )
            for i in range(out_n.value)
        ]

    def close(self) -> None:
        """Release the native tracker handle."""
        if getattr(self, "_handle", None):
            self._lib.delete_tracker(self._handle)
            self._handle = None

    def __del__(self) -> None:
        self.close()


@final
class SushiTrackPort:
    """Adapts a `bindings/python/sushitrack.py` `Tracker` object to TrackerPort."""

    def __init__(self, tracker: Any) -> None:
        """Wrap an existing SushiTrack Python `Tracker` instance."""
        self._tracker = tracker

    def set_frame_rate(self, fps: int) -> None:
        """Configure frame rate when the underlying binding exposes `set_frame_rate`."""
        setter = getattr(self._tracker, "set_frame_rate", None)
        if callable(setter):
            setter(int(fps))

    def update(self, detections: Sequence[DetectionItem], dt: float) -> list[TrackOutput]:
        """Forward detections and real *dt* to `Tracker.update`."""
        payload = [
            (d.x, d.y, d.w, d.h, d.score, d.label, list(d.feature) if d.feature else None)
            for d in detections
        ]
        tracks = self._tracker.update(payload, dt=dt)
        return [
            TrackOutput(
                int(t.track_id),
                float(t.x),
                float(t.y),
                float(getattr(t, "width", getattr(t, "w", 0.0))),
                float(getattr(t, "height", getattr(t, "h", 0.0))),
                float(t.score),
            )
            for t in tracks
        ]


def _normalise_detections(
    raw: Sequence[DetectionItem | tuple[float, float, float, float, float, int]],
) -> list[DetectionItem]:
    """Convert raw detector tuples into DetectionItem records."""
    items: list[DetectionItem] = []
    for entry in raw:
        if isinstance(entry, DetectionItem):
            items.append(entry)
        else:
            x, y, w, h, score, label = entry
            items.append(DetectionItem(float(x), float(y), float(w), float(h), float(score),
                                       int(label)))
    return items


def run_tracking_loop(
    frames: Iterable[Any],
    detector: DetectorPort,
    tracker: TrackerPort,
    sinks: Sequence[FrameSinkPort] = (),
    *,
    fps: int = 30,
    extractor: FeatureExtractorPort | None = None,
) -> int:
    """Run detect -> extract -> track -> sinks over *frames* using real `dt = 1 / fps`.

    Empty detection frames still call `tracker.update([], dt)` so lost tracks age properly.
    Returns the number of frames processed.
    """
    safe_fps = max(1, int(fps))
    dt = 1.0 / float(safe_fps)
    tracker.set_frame_rate(safe_fps)
    reid = extractor or NullFeatureExtractorPort()

    processed = 0
    try:
        for frame_id, frame in enumerate(frames, start=1):
            dets = _normalise_detections(detector.detect(frame))
            if dets:
                feats = reid.extract(frame, dets)
                for det, feat in zip(dets, feats):
                    det.feature = tuple(float(v) for v in feat)
            tracks = list(tracker.update(dets, dt))
            processed += 1

            keep_running = True
            for sink in sinks:
                if not sink.on_frame(frame_id, frame, dets, tracks):
                    keep_running = False
            if not keep_running:
                break
    finally:
        for sink in sinks:
            sink.finish()
    return processed
