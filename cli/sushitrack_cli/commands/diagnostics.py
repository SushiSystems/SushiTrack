# diagnostics.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st config` and `st env`."""

from __future__ import annotations

import typer
from sushicore.command_surface import K_ENVIRONMENT_PANEL
from sushicore.diag_commands import register_diagnostic_commands

from ..config import PROFILE, context
from ..services import diag as diag_svc


def register(app: typer.Typer) -> None:
    """Attaches `st config` and `st env` to *app*."""
    register_diagnostic_commands(
        app, diag_svc.Diagnostics(context), program=PROFILE.program, panel=K_ENVIRONMENT_PANEL)
