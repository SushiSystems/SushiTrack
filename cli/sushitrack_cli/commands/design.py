# design.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st design`."""

from __future__ import annotations

import typer
from sushicore.command_surface import K_RECORDS_PANEL
from sushicore.design import register_design_commands

from ..config import PROFILE, find_project_root
from .declaration import StHelpGroup


def register(app: typer.Typer) -> None:
    """Attaches `st design` to *app*."""
    register_design_commands(app, program=PROFILE.program, panel=K_RECORDS_PANEL,
                             project_root=find_project_root, group_cls=StHelpGroup)
