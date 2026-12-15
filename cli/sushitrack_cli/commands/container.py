# container.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st container` and its old word `st docker`."""

from __future__ import annotations

import typer
from sushicore.command_surface import K_ENVIRONMENT_PANEL

from ..aliases import ALIASES
from ..config import context
from ..services import docker as docker_svc
from .declaration import K_FORWARDING, StHelpGroup, example_epilog, group


def container_build(
    ctx: typer.Context,
    no_cache: bool = typer.Option(
        False, "--no-cache", help="Rebuild every layer, ignoring Docker's cache."),
) -> None:
    """Build the SushiTrack Docker image."""
    cfg, paths = context()
    raise typer.Exit(docker_svc.build(cfg, paths, no_cache=no_cache,
                                      forwarded=list(ctx.args), workspace=ctx.obj))


def container_run(
    ctx: typer.Context,
    no_gpu: bool = typer.Option(
        False, "--no-gpu", help="Omit --gpus all (no GPU available, or a CPU-only run)."),
) -> None:
    """Start the developer container with this repo mounted.

    Args after `--` are the command to run inside the container, in place of
    an interactive bash: st container run -- bash -lc 'echo hi'
    """
    cfg, paths = context()
    raise typer.Exit(docker_svc.run(cfg, paths, no_gpu=no_gpu,
                                    command=list(ctx.args) or None, workspace=ctx.obj))


def register(app: typer.Typer) -> None:
    """Attaches `st container` to *app*, and `st docker` hidden."""
    container_app = group("Build the developer image and start a container from it.")
    container_app.command(
        "build", context_settings=K_FORWARDING,
        epilog=example_epilog("st container build", "st container build --no-cache"),
    )(container_build)
    container_app.command(
        "run", context_settings=K_FORWARDING,
        epilog=example_epilog("st container run", "st container run -- bash -lc 'echo hi'"),
    )(container_run)
    app.add_typer(container_app, name="container", rich_help_panel=K_ENVIRONMENT_PANEL)

    docker_app = typer.Typer(cls=StHelpGroup, help="The old spelling of `st container`.",
                             no_args_is_help=True)
    ALIASES.command(docker_app, "build", container_build, "st docker build",
                    hidden=False, context_settings=K_FORWARDING)
    ALIASES.command(docker_app, "run", container_run, "st docker run",
                    hidden=False, context_settings=K_FORWARDING)
    app.add_typer(docker_app, name="docker", hidden=True)
