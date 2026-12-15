# affinity_linux.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reads and sets the CPUs the current process may run on, through the Linux scheduler calls."""

from __future__ import annotations

import os
from collections.abc import Sequence


def read() -> tuple[int, ...]:
    """Returns the logical CPUs the current process may run on, ascending."""
    return tuple(sorted(os.sched_getaffinity(0)))


def write(cpus: Sequence[int]) -> None:
    """Restricts the current process, and every process it starts, to *cpus*."""
    os.sched_setaffinity(0, set(cpus))
