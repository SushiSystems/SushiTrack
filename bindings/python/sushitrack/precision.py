# precision.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""The precisions a detector recipe can ask its framework for."""

from __future__ import annotations

from enum import Enum


class Precision(str, Enum):
    """Names what a detector computes in; `Precision("fp16")` reads the name."""

    FP32 = "fp32"
    FP16 = "fp16"
