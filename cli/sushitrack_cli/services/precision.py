# precision.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""The precisions `st infer` can run a SushiAI detector in."""

from __future__ import annotations

from enum import Enum


class Precision(str, Enum):
    """Names what the forward pass computes in, as `sushitrack_infer --precision` spells it."""

    FP32 = "fp32"
    FP16 = "fp16"
