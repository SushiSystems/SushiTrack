# status.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st status`."""

from __future__ import annotations

import typer
from sushicore.command_surface import K_ENVIRONMENT_PANEL

from ..config import context
from ..services import diag as diag_svc
from .declaration import example_epilog


def status(ctx: typer.Context) -> None:
    """Show what is built, what is missing and which data sets are present."""
    raise typer.Exit(diag_svc.status(*context(), workspace=ctx.obj))


def register(app: typer.Typer) -> None:
    """Attaches `st status` to *app*."""
    app.command("status", rich_help_panel=K_ENVIRONMENT_PANEL,
                epilog=example_epilog("st status"))(status)
