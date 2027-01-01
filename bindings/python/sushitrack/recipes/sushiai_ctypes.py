# sushiai_ctypes.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reference DetectorPort calling SushiAI::vision_c directly from Python via ctypes."""

from __future__ import annotations

import ctypes
from pathlib import Path
from typing import Any, final

from ..ports import DetectionItem
from ..precision import Precision

K_EXPECTED_ABI_VERSION = 2

#: The sushiai_precision_t value of each precision.
K_PRECISION_VALUES = {Precision.FP32: 0, Precision.FP16: 1}


class _FrameView(ctypes.Structure):
    _fields_ = [
        ("data", ctypes.POINTER(ctypes.c_uint8)),
        ("width", ctypes.c_int32),
        ("height", ctypes.c_int32),
        ("channels", ctypes.c_int32),
        ("row_stride_bytes", ctypes.c_size_t),
        ("format", ctypes.c_int32),
    ]


class _Detection(ctypes.Structure):
    _fields_ = [
        ("x1", ctypes.c_float),
        ("y1", ctypes.c_float),
        ("x2", ctypes.c_float),
        ("y2", ctypes.c_float),
        ("score", ctypes.c_float),
        ("class_id", ctypes.c_int32),
    ]


class _Options(ctypes.Structure):
    _fields_ = [
        ("score_threshold", ctypes.c_float),
        ("suppression_threshold", ctypes.c_float),
        ("class_agnostic_nms", ctypes.c_int32),
        ("max_detections", ctypes.c_int32),
        ("precision", ctypes.c_int32),
    ]


@final
class SushiAICtypesDetector:
    """DetectorPort backed by `sushiai_vision_c.{dll,so}` with ABI handshake."""

    def __init__(self, library_path: str | Path, model_json: str | Path,
                 weights_sushi: str | Path, *, device: int = 0,
                 score_threshold: float = -1.0, suppression_threshold: float = -1.0,
                 max_detections: int = 300,
                 precision: Precision | str = Precision.FP32) -> None:
        precision_value = K_PRECISION_VALUES[Precision(precision)]
        self._lib = ctypes.CDLL(str(library_path))
        self._lib.sushiai_abi_version.restype = ctypes.c_uint32
        loaded = int(self._lib.sushiai_abi_version())
        if loaded != K_EXPECTED_ABI_VERSION:
            raise RuntimeError(
                f"SushiAI::vision_c ABI mismatch: expected {K_EXPECTED_ABI_VERSION}, got {loaded}")

        self._lib.sushiai_vision_last_error.restype = ctypes.c_char_p
        self._lib.sushiai_runtime_create.argtypes = [ctypes.c_int32, ctypes.POINTER(ctypes.c_void_p)]
        self._lib.sushiai_runtime_destroy.argtypes = [ctypes.c_void_p]
        self._lib.sushiai_detector_create.argtypes = [
            ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p,
            ctypes.POINTER(_Options), ctypes.POINTER(ctypes.c_void_p),
        ]
        self._lib.sushiai_detector_detect.argtypes = [
            ctypes.c_void_p, ctypes.POINTER(_FrameView),
            ctypes.POINTER(_Detection), ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t),
        ]
        self._lib.sushiai_detector_destroy.argtypes = [ctypes.c_void_p]

        self._runtime = ctypes.c_void_p()
        if self._lib.sushiai_runtime_create(device, ctypes.byref(self._runtime)) != 0:
            raise RuntimeError(self._last_error())

        opts = _Options(score_threshold, suppression_threshold, -1, max_detections, precision_value)
        self._detector = ctypes.c_void_p()
        if self._lib.sushiai_detector_create(
            self._runtime, str(model_json).encode("utf-8"), str(weights_sushi).encode("utf-8"),
            ctypes.byref(opts), ctypes.byref(self._detector),
        ) != 0:
            self._lib.sushiai_runtime_destroy(self._runtime)
            self._runtime = ctypes.c_void_p()
            raise RuntimeError(self._last_error())

        self._max_detections = max_detections
        self._buf = (_Detection * max_detections)()

    def _last_error(self) -> str:
        raw = self._lib.sushiai_vision_last_error()
        return raw.decode("utf-8", errors="replace") if raw else "SushiAI call failed"

    def detect(self, frame: Any) -> list[DetectionItem]:
        """Run detection on a contiguous uint8 HWC BGR numpy array."""
        height, width, channels = frame.shape
        view = _FrameView(
            frame.ctypes.data_as(ctypes.POINTER(ctypes.c_uint8)),
            int(width), int(height), int(channels), int(frame.strides[0]), 1,
        )
        count = ctypes.c_size_t(0)
        rc = self._lib.sushiai_detector_detect(
            self._detector, ctypes.byref(view), self._buf, self._max_detections,
            ctypes.byref(count),
        )
        if rc != 0:
            raise RuntimeError(self._last_error())
        return [
            DetectionItem(
                float(self._buf[i].x1), float(self._buf[i].y1),
                float(self._buf[i].x2 - self._buf[i].x1),
                float(self._buf[i].y2 - self._buf[i].y1),
                float(self._buf[i].score), int(self._buf[i].class_id),
            )
            for i in range(min(count.value, self._max_detections))
        ]

    def close(self) -> None:
        """Release detector and runtime handles."""
        if getattr(self, "_detector", None):
            self._lib.sushiai_detector_destroy(self._detector)
            self._detector = ctypes.c_void_p()
        if getattr(self, "_runtime", None):
            self._lib.sushiai_runtime_destroy(self._runtime)
            self._runtime = ctypes.c_void_p()

    def __del__(self) -> None:
        self.close()
