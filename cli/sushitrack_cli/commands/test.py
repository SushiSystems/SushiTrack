# test.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st test`, the shared test command over st's trees."""

from __future__ import annotations

import typer
from sushicore.command_surface import K_BUILD_PANEL
from sushicore.testing import register_test_command

from ..config import context
from ..services import tests as test_svc


def register(app: typer.Typer) -> None:
    """Attaches `st test` to *app*."""
    register_test_command(app, test_svc.module_tests(context, panel=K_BUILD_PANEL))
