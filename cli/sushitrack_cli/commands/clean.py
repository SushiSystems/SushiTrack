# clean.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st clean`."""

from __future__ import annotations

import typer
from sushicore.clean_command import CleanExtra, register_clean_command
from sushicore.command_surface import K_BUILD_PANEL

from ..config import K_TREE_VARIANTS, PROFILE, context
from ..services import build as build_svc
from ..services import label as label_svc


def register(app: typer.Typer) -> None:
    """Attaches `st clean` to *app*."""
    register_clean_command(
        app, lambda ctx: build_svc.clean_target(context()[1], workspace=ctx.obj),
        program=PROFILE.program, panel=K_BUILD_PANEL, variants=K_TREE_VARIANTS,
        names={None: build_svc.K_DEFAULT_TREE,
               **{sanitizer.value: name
                  for sanitizer, name in build_svc.K_SANITIZER_TREES.items()}},
        build_types=[build_type.value for build_type in build_svc.BuildType], whole_build=True,
        with_all=build_svc.package_folders,
        extra=CleanExtra("--predictions",
                         "Select the pred/ folder of every benchmark sequence, which a clean of "
                         "the build never takes.",
                         lambda target: label_svc.prediction_folders(target.paths)))
