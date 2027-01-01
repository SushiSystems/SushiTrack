# yolox_recipe.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reference DetectorPort wrapping an external user-installed YOLOX detector."""

from __future__ import annotations

from collections.abc import Callable, Sequence
from typing import Any, final

from ..ports import DetectionItem
from ..precision import Precision


@final
class ExternalYoloxDetectorPort:
    """Adapts a user-supplied YOLOX inference callable returning `[x1, y1, x2, y2, score, cls]`.

    For stock zero-PyTorch inference, import ByteTrack's `mot17x.pth.tar` once through
    `st model add yolox-x` and run it directly via `st infer --model yolox-x`.

    With `precision="fp16"` the callable is called with `half=True`; it converts its model and
    input to half itself, as YOLOX's `--fp16` does.
    """

    def __init__(self, predict_xyxy: Callable[..., Sequence[Sequence[float]]],
                 allowed_classes: set[int] | None = None,
                 precision: Precision | str = Precision.FP32) -> None:
        self._options = {"half": True} if Precision(precision) is Precision.FP16 else {}
        self._predict = predict_xyxy
        self._allowed = allowed_classes

    def detect(self, frame: Any) -> list[DetectionItem]:
        """Convert external YOLOX xyxy detections into top-left DetectionItems."""
        out: list[DetectionItem] = []
        for row in self._predict(frame, **self._options):
            x1, y1, x2, y2, score, cls_id = row[:6]
            label = int(cls_id)
            if self._allowed is not None and label not in self._allowed:
                continue
            w, h = float(x2 - x1), float(y2 - y1)
            if w > 0.0 and h > 0.0:
                out.append(DetectionItem(float(x1), float(y1), w, h, float(score), label))
        return out
