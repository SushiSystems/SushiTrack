# cli.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Builds the SushiTrack developer CLI (`st` / `sushitrack`) and runs it.

Each command word is declared by its module in :mod:`sushitrack_cli.commands`; the work behind it
is in :mod:`sushitrack_cli.services`.
"""

from __future__ import annotations

import sys
from collections.abc import Sequence
from pathlib import Path

import typer
from sushicore import entry as core_entry
from sushicore.root_options import register_root_options

from . import console
from .commands import REGISTRATIONS
from .commands.declaration import StHelpGroup
from .config import PROFILE

K_DISTRIBUTION = "sushitrack-cli"
K_PROGRAMS = ("st", "sushitrack")

app = typer.Typer(
    name="st",
    cls=StHelpGroup,
    help="SushiTrack developer CLI: build, test, run and measure the tracker.",
    no_args_is_help=True,
    add_completion=False,
    rich_markup_mode="rich",
)
register_root_options(app, distribution=K_DISTRIBUTION)
for _register in REGISTRATIONS:
    _register(app)


def _program_name() -> str:
    """Returns the name the process was started under when it is one of st's own, else `st`."""
    stem = Path(sys.argv[0]).stem.lower() if sys.argv else ""
    return stem if stem in K_PROGRAMS else PROFILE.program


def main(argv: Sequence[str] | None = None) -> None:
    """Runs st and exits; a failure the user can act on is one line and exit code 1.

    Args:
        argv: The arguments to parse; the process's own when None. An empty list prints the help.
    """
    app.info.name = _program_name()
    arguments = list(sys.argv[1:] if argv is None else argv) or ["--help"]
    core_entry.run(app, lambda message: console.error(message), argv=arguments)


def entry() -> None:
    """Runs :func:`main`; the `st` and `sushitrack` console scripts name this function."""
    main()


if __name__ == "__main__":
    main()
