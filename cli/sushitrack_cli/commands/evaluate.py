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
    data: Optional[str] = typer.Option(
        None, "--data", metavar="DIR",
        help="External benchmark root containing <seq>/det/det.txt, <seq>/gt/gt.txt and "
             "optional benchmark.json."),
    scenario: Optional[str] = typer.Option(
        None, "--scenario", metavar="NAME",
        help="Sequence name or substring filter (default: every sequence)."),
    tracker: Optional[list[str]] = typer.Option(
        None, "--tracker", metavar="NAME",
        help="Tracker(s) to evaluate (repeatable): sushitrack, bytetrack, ocsort, plugin name "
             "or offline pred/<name> folder under --eval-only."),
    tracker_plugin: Optional[list[str]] = typer.Option(
        None, "--tracker-plugin", metavar="PATH",
        help="Dynamic tracker plugin shared library (sushitrack_tracker_plugin_v1). Repeatable."),
    compare: bool = typer.Option(
        False, "--compare", help="Run or score every tracker side by side."),
    eval_only: bool = typer.Option(
        False, "--eval-only",
        help="Skip inference; re-score the existing pred/*.txt files."),
    trackeval: bool = typer.Option(
        False, "--trackeval",
        help="Score with the official TrackEval script instead of the internal runner."),
    export: Optional[str] = typer.Option(
        None, "--export", metavar="DIR", help="Write CSV/JSON metric exports to DIR."),
    private: bool = typer.Option(
        False, "--private", help="Only sequences matching BenchmarkSpec private detector tags."),
    public: bool = typer.Option(
        False, "--public", help="Exclude sequences matching BenchmarkSpec private detector tags."),
    type: Optional[BuildType] = typer.Option(
        None, "--type", "-t", case_sensitive=False,
        help="Which build type's mot_engine to run (default: the configured build type)."),
) -> None:
    """Run MOT or custom benchmarks and print TrackEval metrics."""
    cfg, paths = context(build_type=type.value if type else None)
    plugins = list(tracker_plugin or ())
    allow_custom = bool(eval_only or plugins)

    if tracker:
        resolved = [label_svc.resolve_tracker(t, allow_custom=allow_custom) for t in tracker]
        primary = resolved[0]
        tracker_list = resolved
    else:
        primary = label_svc.resolve_tracker(cfg.test_tracker, allow_custom=allow_custom)
        tracker_list = None

    raise typer.Exit(label_svc.evaluate_sequences(
        cfg, paths, benchmark=benchmark, scenario=scenario, tracker=primary, compare=compare,
        eval_only=eval_only, trackeval=trackeval, export=export,
        private=private, public=public, workspace=ctx.obj,
        data_dir=data, trackers=tracker_list, tracker_plugins=plugins))


def register(app: typer.Typer) -> None:
    """Attaches `st eval` to *app*."""
    app.command(
        "eval", rich_help_panel=K_TRACKING_PANEL,
        epilog=example_epilog(
            "st eval --type release  # Every benchmark",
            "st eval --benchmark mot17 --compare",
            "st eval --data ./my_bench --compare --export ./results",
            "st eval --data ./my_bench --eval-only --tracker sushitrack --tracker my_tracker --compare",
            "st eval --trackeval --private",
        ),
    )(evaluate)
