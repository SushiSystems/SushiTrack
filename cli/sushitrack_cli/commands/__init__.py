# __init__.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Lists the command modules of `st` in registration order.

Typer keeps words in the order they were attached and the help page draws each panel in that
order, so a row's place here is its place on the page.
"""

from __future__ import annotations

from . import (bench, build, check, clean, container, diagnostics, docs, evaluate, infer, model,
               package, provision, records, run, status, test, where)

__all__ = ["REGISTRATIONS"]

#: One row per command module; `sushitrack_cli.cli` calls each with the root application.
REGISTRATIONS = (
    build.register,
    test.register,
    check.register,
    clean.register,
    package.register,
    docs.register,
    run.register,
    bench.register,
    evaluate.register,
    infer.register,
    model.register,
    provision.register,
    diagnostics.register,
    where.register,
    status.register,
    container.register,
    records.register,
)
