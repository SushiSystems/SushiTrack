# declaration.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Holds what every command module shares: the panels, the help page class and the build types."""

from __future__ import annotations

import typer
from sushicore.command_surface import BuildTypes
from sushicore.typer_help import help_group

from .. import console
from ..config import K_BUILD_TYPE_CHOICES, default_build_type

#: The panel of the commands that only a tracker has; the other panels are sushicore's.
K_TRACKING_PANEL = "Tracking"

#: The context a command takes when what follows its options belongs to the program it runs.
K_FORWARDING = {"allow_extra_args": True, "ignore_unknown_options": True}

#: The Typer group class that draws sushicore's help page on st's console.
StHelpGroup = help_group(console.current)


def example_epilog(*lines: str) -> str:
    """Joins example lines into the one-per-line epilog the help page draws."""
    return "\n".join(lines)


def group(help_text: str) -> typer.Typer:
    """Returns a sub-application that draws sushicore's help page and shows it when bare."""
    return typer.Typer(cls=StHelpGroup, help=help_text, no_args_is_help=True)


def build_types(default: str | None = None) -> BuildTypes:
    """Returns the values of `--type`, defaulting to *default* or to the configured build type."""
    return BuildTypes(K_BUILD_TYPE_CHOICES, default or default_build_type())
