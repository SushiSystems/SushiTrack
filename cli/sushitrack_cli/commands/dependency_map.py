# dependency_map.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Mounts the dependency map of sushicore as `st map`."""

from __future__ import annotations

from importlib.util import find_spec

import typer
from sushicore.command_surface import K_RECORDS_PANEL

from ..config import PROFILE, find_project_root
from .declaration import StHelpGroup


def register(app: typer.Typer) -> None:
    """Attaches `st map` to *app* when the installed sushicore carries the dependency map."""
    if find_spec("sushicore.map") is None:
        return
    from sushicore.map import register_map_command

    register_map_command(
        app,
        program=PROFILE.program,
        panel=K_RECORDS_PANEL,
        project_root=find_project_root,
        group_cls=StHelpGroup,
    )
