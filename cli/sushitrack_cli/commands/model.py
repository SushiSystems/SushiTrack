# model.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st model`."""

from __future__ import annotations

from pathlib import Path

import typer

from .. import console
from ..config import context
from ..services.inference_setup import K_DETECTOR_LIBRARY, run_inherited
from ..services.inference_tool import inference_tool
from ..services.model_store import ModelStore, ModelStoreError
from .declaration import K_TRACKING_PANEL, group


def add(
    name: str = typer.Argument(..., help="Name to store the model under, such as yolox-x."),
    checkpoint: Path = typer.Argument(..., help="PyTorch checkpoint to convert (.pth, .pth.tar)."),
) -> None:
    """Convert a checkpoint with SushiAI and store it, so `st infer --model NAME` finds it."""
    cfg, paths = context()
    source = inference_tool(cfg.tool).resolve_sushi(paths.root, K_DETECTOR_LIBRARY)
    if source is None:
        console.error("SushiAI is not installed. Run `st setup --inference` first.")
        raise typer.Exit(1)
    try:
        files = ModelStore(paths.root).add(name, checkpoint, source.path, run_inherited)
    except ModelStoreError as error:
        console.error(str(error))
        raise typer.Exit(1) from error
    console.success(f"Added {name} ({files.weights}). Run it with: "
                    f"st infer --model {name} --source <video>")


def show() -> None:
    """List the models `st infer --model NAME` can find."""
    _, paths = context()
    names = ModelStore(paths.root).names()
    if not names:
        console.info("No models yet. Add one with: st model add <name> <checkpoint>")
    for name in names:
        console.info(name)


def register(app: typer.Typer) -> None:
    """Attaches the `st model` group to *app*."""
    model = group("Detector models `st infer` finds by name.")
    model.command("add", epilog="st model add yolox-x weights/mot17x.pth.tar")(add)
    model.command("list", epilog="st model list")(show)
    app.add_typer(model, name="model", rich_help_panel=K_TRACKING_PANEL)
