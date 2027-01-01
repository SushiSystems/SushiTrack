# build.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st build`."""

from __future__ import annotations

from typing import Optional

import typer
from sushicore.command_surface import CommandParameter, register_build_command

from ..aliases import ALIASES
from ..config import PROFILE, configured_jobs, context
from ..services.build import Sanitizer, TreeBuild
from ..services.deploy import DeployKind
from .declaration import build_types


def _announce_deploy(kind: Optional[DeployKind]) -> Optional[DeployKind]:
    """Announces the old `--deploy` spelling when the flag was given, and returns its value."""
    if kind is not None:
        ALIASES.announce(ALIASES.alias_for("st build --deploy"))
    return kind


def register(app: typer.Typer) -> None:
    """Attaches `st build` to *app*, with `--inference` and the old `--deploy` flag hidden."""
    deploy = CommandParameter(
        "deploy", Optional[DeployKind],
        typer.Option(None, "--deploy", case_sensitive=False, hidden=True,
                     callback=_announce_deploy))
    inference = CommandParameter(
        "inference", bool,
        typer.Option(False, "--inference",
                     help="Also build sushitrack_infer on SushiAI::vision_c and OpenCV, in a tree of "
                          "its own: build/<compiler>-<type>-inference."))
    register_build_command(
        app, TreeBuild(context), program=PROFILE.program, build_types=build_types(),
        sanitizers=tuple(item.value for item in Sanitizer), parameters=(inference, deploy),
        examples=("st build --report  # Time and memory per kind of edge",
                  "st build --inference  # Also build sushitrack_infer on SushiAI and OpenCV",
                  "st build -D SUSHITRACK_X86_ISA=avx2  # Haswell or later only"),
        configured_jobs=configured_jobs)
