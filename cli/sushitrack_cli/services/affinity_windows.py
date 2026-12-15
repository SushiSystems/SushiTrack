# affinity_windows.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reads and sets the CPUs the current process may run on, through the Windows API."""

from __future__ import annotations

import ctypes
from collections.abc import Sequence
from typing import Any


def _kernel32() -> Any:
    """Returns kernel32 with the signatures of the three calls this module makes."""
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    mask_pointer = ctypes.POINTER(ctypes.c_size_t)
    kernel32.GetCurrentProcess.restype = ctypes.c_void_p
    kernel32.GetProcessAffinityMask.argtypes = [ctypes.c_void_p, mask_pointer, mask_pointer]
    kernel32.SetProcessAffinityMask.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
    return kernel32


def read() -> tuple[int, ...]:
    """Returns the logical CPUs the current process may run on, ascending."""
    kernel32 = _kernel32()
    process_mask = ctypes.c_size_t()
    system_mask = ctypes.c_size_t()
    if not kernel32.GetProcessAffinityMask(kernel32.GetCurrentProcess(),
                                           ctypes.byref(process_mask), ctypes.byref(system_mask)):
        raise OSError(ctypes.get_last_error(), "GetProcessAffinityMask failed")
    value = process_mask.value
    return tuple(cpu for cpu in range(value.bit_length()) if value >> cpu & 1)


def write(cpus: Sequence[int]) -> None:
    """Restricts the current process, and every process it starts, to *cpus*."""
    kernel32 = _kernel32()
    mask = sum(1 << cpu for cpu in cpus)
    if not kernel32.SetProcessAffinityMask(kernel32.GetCurrentProcess(), mask):
        raise OSError(ctypes.get_last_error(), "SetProcessAffinityMask failed")
