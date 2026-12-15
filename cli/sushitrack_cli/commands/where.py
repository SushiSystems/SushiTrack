# where.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st where` and its old word `st paths`."""

from __future__ import annotations

import typer
from sushicore.command_surface import K_ENVIRONMENT_PANEL

from ..aliases import ALIASES
from ..config import context
from ..services import diag as diag_svc
from .declaration import example_epilog


def where(ctx: typer.Context) -> None:
    """Print the resolved project directories and whether each exists."""
    raise typer.Exit(diag_svc.paths_show(*context(), workspace=ctx.obj))


def register(app: typer.Typer) -> None:
    """Attaches `st where` to *app*, and `st paths` hidden."""
    app.command("where", rich_help_panel=K_ENVIRONMENT_PANEL,
                epilog=example_epilog("st where"))(where)
    ALIASES.command(app, "paths", where, "st paths")
