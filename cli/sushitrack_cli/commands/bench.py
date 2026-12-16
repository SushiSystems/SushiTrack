# bench.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st bench`."""

from __future__ import annotations

from typing import Optional

import typer
from sushicore.command_surface import CommandParameter, register_bench_command

from ..config import PROFILE, context
from ..services.bench import LatencyBenchmark
from .declaration import build_types


def _parameters() -> tuple[CommandParameter, ...]:
    """Returns the options `st bench` adds to the shared `--type`."""
    return (
        CommandParameter("benchmark", Optional[str], typer.Option(
            None, "--benchmark", "-b", metavar="NAME",
            help="Benchmark to time: mot17, mot20 or dancetrack (default: every one).")),
        CommandParameter("data", Optional[str], typer.Option(
            None, "--data", metavar="DIR",
            help="External benchmark root containing <seq>/det/det.txt to time.")),
        CommandParameter("tracker", Optional[str], typer.Option(
            None, "--tracker", metavar="NAME",
            help="Tracker to time: sushitrack, bytetrack, ocsort or a loaded plugin name.")),
        CommandParameter("tracker_plugin", Optional[list[str]], typer.Option(
            None, "--tracker-plugin", metavar="PATH",
            help="Dynamic tracker plugin shared library (sushitrack_tracker_plugin_v1). Repeatable.")),
        CommandParameter("compare", bool, typer.Option(
            False, "--compare",
            help="Time all trackers side by side, in turns within each sample.")),
        CommandParameter("cores", Optional[int], typer.Option(
            None, "--cores", min=1, metavar="N",
            help="Pin the runs to N logical CPUs, taken from separate cores where the machine "
                 "has them (default: not pinned). Windows and Linux.")),
        CommandParameter("samples", int, typer.Option(
            15, "--samples", min=1, metavar="N",
            help="Timed runs of each benchmark, after three warm-up runs.")),
        CommandParameter("no_build", bool, typer.Option(
            False, "--no-build", help="Time what is already built.")),
    )


def register(app: typer.Typer) -> None:
    """Attaches `st bench` to *app*; it times a release build unless told otherwise."""
    register_bench_command(
        app, LatencyBenchmark(context), program=PROFILE.program,
        build_types=build_types(default="release"), parameters=_parameters(),
        examples=("st bench --cores 1  # One core, as on a single-core board",
                  "st bench --cores 2 --samples 15",
                  "st bench --benchmark mot20 --no-build"))
