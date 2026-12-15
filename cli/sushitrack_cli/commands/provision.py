# provision.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st setup`, `st doctor`, `st link` and `st unlink`."""

from __future__ import annotations

import typer
from sushicore.command_surface import K_ENVIRONMENT_PANEL
from sushicore.provision.commands import ModuleProvision, register_provision_commands

from .. import console
from ..config import PROFILE, context, find_project_root, load_tool
from ..services.checks import st_checks


def register(app: typer.Typer) -> None:
    """Attaches the four provisioning words to *app*."""
    register_provision_commands(app, ModuleProvision(
        profile=PROFILE,
        project_root=find_project_root,
        load_config=load_tool,
        console=console.current,
        extra_checks=lambda: st_checks(context()[1]),
        panel=K_ENVIRONMENT_PANEL,
    ))
