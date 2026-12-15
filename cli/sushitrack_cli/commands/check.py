# check.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st check`."""

from __future__ import annotations

import typer
from sushicore.command_surface import register_check_command

from ..config import PROFILE, find_project_root
from ..services.conformance import RepositoryChecks


def register(app: typer.Typer) -> None:
    """Attaches `st check` to *app*."""
    register_check_command(app, RepositoryChecks(find_project_root), program=PROFILE.program,
                           examples=("st check --rule docs_truth",))
