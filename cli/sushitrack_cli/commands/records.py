# records.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st backlog`, `st design` and `st map` by handing sushicore the project's root."""

from __future__ import annotations

import typer
from sushicore.command_surface import register_records_commands

from ..config import PROFILE, find_project_root
from .declaration import StHelpGroup


def register(app: typer.Typer) -> None:
    """Attaches the Records commands to *app*; their rows print plainly, so scripts can read them."""
    register_records_commands(app, program=PROFILE.program, project_root=find_project_root, group_cls=StHelpGroup)
