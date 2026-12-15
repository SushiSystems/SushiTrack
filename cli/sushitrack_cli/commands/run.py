# run.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st run`."""

from __future__ import annotations

import typer
from sushicore.command_surface import register_run_command

from ..aliases import ALIASES
from ..config import PROFILE, context
from ..services.runner import BuiltPrograms
from .declaration import build_types


def register(app: typer.Typer) -> None:
    """Attaches `st run` to *app*."""
    register_run_command(
        app, BuiltPrograms(context), program=PROFILE.program, build_types=build_types(),
        aliases=ALIASES, old_pick=("--select", "-s"),
        examples=("st run mot_engine --type release -- --help",))
