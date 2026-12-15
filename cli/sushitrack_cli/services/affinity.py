# affinity.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Pins the current process, and so the programs it starts, to a number of logical CPUs."""

from __future__ import annotations

import sys
from collections.abc import Iterator, Sequence
from contextlib import contextmanager
from typing import Protocol

from ..errors import AffinityError


class AffinityBackend(Protocol):
    """What reads and sets the CPU set of the current process on one platform."""

    def read(self) -> tuple[int, ...]:
        """Returns the logical CPUs the current process may run on, ascending."""

    def write(self, cpus: Sequence[int]) -> None:
        """Restricts the current process to *cpus*."""


def platform_backend(platform_name: str = sys.platform) -> AffinityBackend:
    """Returns the backend of *platform_name*.

    Raises:
        AffinityError: The platform has no backend.
    """
    if platform_name == "win32":
        from . import affinity_windows
        return affinity_windows
    if platform_name.startswith("linux"):
        from . import affinity_linux
        return affinity_linux
    raise AffinityError(f"--cores is available on Windows and Linux, not on {platform_name}.")


def choose_cpus(available: Sequence[int], cores: int) -> tuple[int, ...]:
    """Returns *cores* of the *available* logical CPUs, from the top and every other one first.

    Hyper-threading siblings are numbered next to each other, so every other one lands on a core
    of its own, and counting from the top leaves CPU 0 and its interrupts until last.

    Raises:
        AffinityError: More CPUs are asked for than are available.
    """
    if cores > len(available):
        raise AffinityError(f"--cores {cores} asks for more than the {len(available)} logical "
                            "CPUs this process may use.")
    descending = sorted(available, reverse=True)
    preferred = descending[1::2] + descending[0::2]
    return tuple(sorted(preferred[:cores]))


@contextmanager
def pinned(cores: int | None) -> Iterator[tuple[int, ...]]:
    """Yields the CPUs the process is pinned to for the block, none when *cores* is None."""
    if cores is None:
        yield ()
        return
    backend = platform_backend()
    before = backend.read()
    chosen = choose_cpus(before, cores)
    backend.write(chosen)
    try:
        yield chosen
    finally:
        backend.write(before)
