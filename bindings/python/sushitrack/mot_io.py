# mot_io.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Pure-stdlib MOTChallenge det.txt and pred.txt readers and FrameSinkPort writers."""

from __future__ import annotations

from collections.abc import Sequence
from pathlib import Path
from typing import Any, final

from .ports import DetectionItem, TrackOutput


def load_mot_detections(path: str | Path) -> dict[int, list[DetectionItem]]:
    """Read a MOTChallenge `det.txt` file into a 1-based frame-to-detections map."""
    frames: dict[int, list[DetectionItem]] = {}
    with Path(path).open("r", encoding="utf-8") as handle:
        for raw in handle:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            parts = line.split(",")
            if len(parts) < 7:
                continue
            frame_id = int(float(parts[0]))
            x, y, w, h, score = (float(parts[i]) for i in range(2, 7))
            label = int(float(parts[7])) if len(parts) >= 8 else 1
            if w <= 0.0 or h <= 0.0:
                continue
            frames.setdefault(frame_id, []).append(DetectionItem(x, y, w, h, score, label))
    return frames


@final
class MotDetWriter:
    """FrameSinkPort writing per-frame detections in MOTChallenge `det.txt` format."""

    def __init__(self, path: str | Path) -> None:
        target = Path(path)
        target.parent.mkdir(parents=True, exist_ok=True)
        self._handle = target.open("w", encoding="utf-8")

    def on_frame(self, frame_id: int, _frame: Any, detections: Sequence[DetectionItem],
                 _tracks: Sequence[TrackOutput]) -> bool:
        """Append one MOT row per detection."""
        for det in detections:
            self._handle.write(
                f"{frame_id},-1,{det.x:.4f},{det.y:.4f},{det.w:.4f},{det.h:.4f},"
                f"{det.score:.4f},{det.label},-1,-1\n"
            )
        return True

    def finish(self) -> None:
        """Close the output file."""
        self._handle.close()


@final
class MotPredWriter:
    """FrameSinkPort writing per-frame confirmed tracks in MOTChallenge `pred.txt` format."""

    def __init__(self, path: str | Path) -> None:
        target = Path(path)
        target.parent.mkdir(parents=True, exist_ok=True)
        self._handle = target.open("w", encoding="utf-8")

    def on_frame(self, frame_id: int, _frame: Any, _detections: Sequence[DetectionItem],
                 tracks: Sequence[TrackOutput]) -> bool:
        """Append one MOT row per track."""
        for trk in tracks:
            self._handle.write(
                f"{frame_id},{trk.track_id},{trk.x:.4f},{trk.y:.4f},{trk.w:.4f},{trk.h:.4f},"
                f"{trk.score:.4f},-1,-1,-1\n"
            )
        return True

    def finish(self) -> None:
        """Close the output file."""
        self._handle.close()
