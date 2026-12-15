# package.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st package` and its old word `st deploy`."""

from __future__ import annotations

from typing import Optional

import typer
from sushicore.command_surface import K_BUILD_PANEL

from ..aliases import ALIASES
from ..config import context
from ..services import deploy as deploy_svc
from ..services.build import BuildType
from ..services.deploy import DeployKind
from .declaration import example_epilog


def package(
    ctx: typer.Context,
    kind: DeployKind = typer.Argument(..., help="Consumer to assemble for: cpp | python."),
    type: Optional[BuildType] = typer.Option(
        None, "--type", "-t", case_sensitive=False,
        help="Build type to package (default: the configured build type)."),
    no_build: bool = typer.Option(
        False, "--no-build", help="Assemble from what is already built."),
) -> None:
    """Build, then assemble package/ for C/C++ or Python consumers."""
    raise typer.Exit(deploy_svc.package(
        context, kind.value, build_type=type.value if type else None, build=not no_build,
        workspace=ctx.obj))


def register(app: typer.Typer) -> None:
    """Attaches `st package` to *app*, and `st deploy` hidden."""
    app.command(
        "package", rich_help_panel=K_BUILD_PANEL,
        epilog=example_epilog(
            "st package cpp --type release",
            "st package python",
            "st package cpp --no-build  # Assemble from what is built",
        ),
    )(package)
    ALIASES.command(app, "deploy", package, "st deploy")
