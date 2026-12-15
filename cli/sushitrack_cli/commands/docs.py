# docs.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st docs`."""

from __future__ import annotations

import typer
from sushicore.command_surface import K_BUILD_PANEL
from sushicore.docs_bundle import register_docs_commands

from .. import console
from ..config import PROFILE, find_project_root
from .declaration import StHelpGroup


def register(app: typer.Typer) -> None:
    """Attaches `st docs` to *app*."""
    register_docs_commands(
        app, program=PROFILE.program, panel=K_BUILD_PANEL, project_root=find_project_root,
        report=lambda line: console.success(line), group_cls=StHelpGroup)
