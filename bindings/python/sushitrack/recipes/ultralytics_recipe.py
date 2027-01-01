# ultralytics_recipe.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reference DetectorPort wrapping an external Ultralytics YOLO model (optional user package)."""

from __future__ import annotations

from typing import Any, final

from ..ports import DetectionItem
from ..precision import Precision


def _half_options() -> dict[str, Any]:
    """Returns how the installed Ultralytics is asked for fp16: `quantize`, or `half` before it."""
    from ultralytics.utils import DEFAULT_CFG_DICT  # Imported lazily, as the model is.

    return {"quantize": 16} if "quantize" in DEFAULT_CFG_DICT else {"half": True}


@final
class UltralyticsDetectorPort:
    """Adapts `ultralytics.YOLO` to SushiTrack's DetectorPort without bundling Ultralytics.

    `precision="fp16"` asks Ultralytics for its own fp16, which needs a CUDA device.
    """

    def __init__(self, weights_path: str, *, conf: float = 0.25,
                 classes: list[int] | None = None,
                 precision: Precision | str = Precision.FP32) -> None:
        self._options = _half_options() if Precision(precision) is Precision.FP16 else {}
        from ultralytics import YOLO  # Imported lazily from the user's own environment.

        self._model = YOLO(weights_path)
        self._conf = conf
        self._classes = classes

    def detect(self, frame: Any) -> list[DetectionItem]:
        """Run Ultralytics prediction and convert xyxy boxes to top-left `(x, y, w, h)`."""
        results = self._model.predict(frame, conf=self._conf, classes=self._classes,
                                      verbose=False, **self._options)
        out: list[DetectionItem] = []
        for res in results:
            if res.boxes is None:
                continue
            xyxy = res.boxes.xyxy.cpu().tolist()
            confs = res.boxes.conf.cpu().tolist()
            clss = res.boxes.cls.cpu().tolist()
            for (x1, y1, x2, y2), score, cls_id in zip(xyxy, confs, clss):
                w, h = x2 - x1, y2 - y1
                if w > 0.0 and h > 0.0:
                    out.append(DetectionItem(float(x1), float(y1), float(w), float(h),
                                             float(score), int(cls_id)))
        return out
