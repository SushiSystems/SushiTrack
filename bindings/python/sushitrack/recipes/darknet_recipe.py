# darknet_recipe.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reference DetectorPort wrapping an external Darknet Python detector callback."""

from __future__ import annotations

from collections.abc import Callable
from typing import Any, final

from ..ports import DetectionItem
from ..precision import Precision


@final
class DarknetDetectorPort:
    """Converts Darknet `(label, confidence, (cx, cy, w, h))` rows to SushiTrack DetectionItems.

    Darknet computes in fp32 alone, so `precision="fp16"` raises ValueError. `st model add`
    converts a `.cfg` and its `.weights` once, and `st infer --precision fp16` runs them on SushiAI.
    """

    def __init__(self, detect_fn: Callable[[Any], list[tuple[str, float, tuple[float, float, float, float]]]],
                 class_map: dict[str, int] | None = None,
                 precision: Precision | str = Precision.FP32) -> None:
        if Precision(precision) is not Precision.FP32:
            raise ValueError(
                "Darknet has no fp16 inference; convert the model with `st model add <name> "
                "<cfg> <weights>` and run `st infer --model <name> --precision fp16`.")
        self._detect_fn = detect_fn
        self._class_map = class_map or {}

    def detect(self, frame: Any) -> list[DetectionItem]:
        """Invoke *detect_fn* and convert centre-size boxes into top-left `(x, y, w, h)`."""
        out: list[DetectionItem] = []
        for label_name, confidence, (cx, cy, w, h) in self._detect_fn(frame):
            if w <= 0.0 or h <= 0.0:
                continue
            cls_id = self._class_map.get(label_name, 0)
            score = float(confidence) / 100.0 if float(confidence) > 1.0 else float(confidence)
            out.append(DetectionItem(float(cx - w * 0.5), float(cy - h * 0.5),
                                     float(w), float(h), score, cls_id))
        return out
