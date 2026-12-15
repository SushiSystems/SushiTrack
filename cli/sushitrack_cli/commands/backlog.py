# backlog.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st backlog`."""

from __future__ import annotations

import typer
from sushicore.backlog import register_backlog_commands
from sushicore.command_surface import K_RECORDS_PANEL

from ..config import PROFILE, find_project_root
from .declaration import StHelpGroup


def register(app: typer.Typer) -> None:
    """Attaches `st backlog` to *app*."""
    register_backlog_commands(app, program=PROFILE.program, panel=K_RECORDS_PANEL,
                              project_root=find_project_root, group_cls=StHelpGroup)
