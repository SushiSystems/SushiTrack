# evaluate.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st eval`."""

from __future__ import annotations

from typing import Optional

import typer

from ..config import context
from ..services import label as label_svc
from ..services.build import BuildType
from .declaration import K_TRACKING_PANEL, example_epilog


def evaluate(
    ctx: typer.Context,
    benchmark: Optional[str] = typer.Option(
        None, "--benchmark", "-b", metavar="NAME",
        help="Benchmark under applications/benchmarks/ to run: mot17, mot20 or dancetrack "
             "(default: every benchmark)."),
    scenario: Optional[str] = typer.Option(
        None, "--scenario", metavar="NAME",
        help="Sequence name or substring filter (default: every sequence)."),
    tracker: Optional[str] = typer.Option(
        None, "--tracker", metavar="NAME",
        help="Tracker to run: sushitrack | bytetrack | ocsort."),
    compare: bool = typer.Option(
        False, "--compare", help="Run every tracker side by side."),
    eval_only: bool = typer.Option(
        False, "--eval-only",
        help="Skip inference; re-score the existing pred/*.txt files."),
    trackeval: bool = typer.Option(
        False, "--trackeval",
        help="Score with the official TrackEval script instead of the internal runner."),
    export: Optional[str] = typer.Option(
        None, "--export", metavar="DIR", help="Write CSV/JSON metric exports to DIR."),
    private: bool = typer.Option(
        False, "--private", help="Only MOT sequences with private (YOLOX) detections."),
    public: bool = typer.Option(
        False, "--public", help="Exclude MOT sequences with private detections."),
    type: Optional[BuildType] = typer.Option(
        None, "--type", "-t", case_sensitive=False,
        help="Which build type's mot_engine to run (default: the configured build type)."),
) -> None:
    """Run the MOT benchmarks and print TrackEval metrics.

    Drives the mot_engine program over each benchmark's det.txt-backed sequences, then
    scores the predictions (HOTA / DetA / AssA / MOTA / IDF1 / IDSW / latency).
    """
    cfg, paths = context(build_type=type.value if type else None)
    key = label_svc.resolve_tracker(tracker or cfg.test_tracker)
    raise typer.Exit(label_svc.evaluate_sequences(
        cfg, paths, benchmark=benchmark, scenario=scenario, tracker=key, compare=compare,
        eval_only=eval_only, trackeval=trackeval, export=export,
        private=private, public=public, workspace=ctx.obj))


def register(app: typer.Typer) -> None:
    """Attaches `st eval` to *app*."""
    app.command(
        "eval", rich_help_panel=K_TRACKING_PANEL,
        epilog=example_epilog(
            "st eval --type release  # Every benchmark",
            "st eval --benchmark mot17 --compare",
            "st eval --scenario MOT17-04-DPM --compare",
            "st eval --eval-only --export ./results",
            "st eval --trackeval --private",
        ),
    )(evaluate)
