# provision.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st setup`, `st doctor`, `st link` and `st unlink`."""

from __future__ import annotations

from typing import Optional

import typer
from sushicore.command_surface import K_ENVIRONMENT_PANEL
from sushicore.provision.commands import ModuleProvision, register_provision_commands
from sushicore.provision.outcome import finish
from sushicore.provision.setup_command import run_setup

from .. import console
from ..config import PROFILE, context, find_project_root, load_tool
from ..services.checks import st_checks
from ..services.inference_setup import inference_setup


def _register_setup(app: typer.Typer, module: ModuleProvision) -> None:
    """Replaces the shared `setup` with one that also takes `--inference`."""
    app.registered_commands = [command for command in app.registered_commands
                               if command.callback is None or command.callback.__name__ != "setup"]

    @app.command(rich_help_panel=module.panel, epilog="\n".join((
        "st setup",
        "st setup --inference  # Also SushiAI and OpenCV, for st infer",
        "st setup --dry-run  # Show what would be installed")))
    def setup(
        inference: bool = typer.Option(
            False, "--inference",
            help="Also fetch and provision SushiAI and install OpenCV, for `st infer`."),
        dry_run: bool = typer.Option(False, "--dry-run", help="Show, don't change."),
        yes: bool = typer.Option(
            False, "--yes", "-y", help="Assume yes on the LLVM-download prompt, for unattended runs."),
        toolchain: Optional[list[str]] = typer.Option(
            None, "--toolchain", help="Also install this toolchain. Repeatable."),
        no_gpu: bool = typer.Option(
            False, "--no-gpu", help="Skip the toolkit for this machine's GPU."),
        accept_licences: bool = typer.Option(
            False, "--accept-licences",
            help="Accept the third-party licences setup names, for unattended runs."),
    ) -> None:
        """Provision what this module needs to build, then report readiness."""
        outcome = run_setup(module, dry_run=dry_run, yes=yes, toolchains=toolchain or (),
                            gpu=not no_gpu, accept_licences=accept_licences)
        if not inference or outcome.code != 0:
            raise typer.Exit(finish(module.console(), outcome))
        passed_on = [flag for flag, given in (
            ("--yes", yes), ("--no-gpu", no_gpu), ("--accept-licences", accept_licences)) if given]
        steps = inference_setup(module.project_root(), module.load_config(), module.profile.key,
                                module.profile.program, module.console())
        raise typer.Exit(steps.run(module.console(), dry_run, passed_on))


def register(app: typer.Typer) -> None:
    """Attaches the four provisioning words to *app*."""
    module = ModuleProvision(
        profile=PROFILE,
        project_root=find_project_root,
        load_config=load_tool,
        console=console.current,
        extra_checks=lambda: st_checks(context()[1]),
        panel=K_ENVIRONMENT_PANEL,
    )
    staged = typer.Typer()
    register_provision_commands(staged, module)
    _register_setup(staged, module)
    staged.registered_commands.sort(
        key=lambda command: command.callback is None or command.callback.__name__ != "setup")
    app.registered_commands.extend(staged.registered_commands)
