# infer.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares `st infer`."""

from __future__ import annotations

import types
from typing import Optional

import typer

from ..config import context
from ..services import infer as infer_svc
from ..services.build import BuildType
from ..services.precision import Precision
from .declaration import K_FORWARDING, K_TRACKING_PANEL, example_epilog


def infer(
    ctx: typer.Context,
    source: Optional[str] = typer.Option(
        None, "--source", metavar="PATH",
        help="Video file, camera index or image-sequence folder (required)."),
    detector: str = typer.Option(
        "sushiai", "--detector", metavar="NAME",
        help="Detector backend: sushiai | mot-file | plugin."),
    model: Optional[str] = typer.Option(
        None, "--model", metavar="PATH",
        help="A model added with `st model add`, or a SushiAI model file (.json) with --weights."),
    weights: Optional[str] = typer.Option(
        None, "--weights", metavar="PATH",
        help="SushiAI weight file (.sushi), when --model is a file."),
    detector_plugin: Optional[str] = typer.Option(
        None, "--detector-plugin", metavar="PATH",
        help="Shared library implementing sushitrack_detector_plugin_v1."),
    detector_config: Optional[str] = typer.Option(
        None, "--detector-config", metavar="PATH",
        help="Optional JSON config file forwarded to a detector plugin."),
    detections: Optional[str] = typer.Option(
        None, "--detections", metavar="PATH",
        help="MOTChallenge det.txt file for --detector mot-file."),
    device: str = typer.Option(
        "auto", "--device", metavar="KIND",
        help="SushiAI execution device: auto | gpu | cpu."),
    precision: Optional[Precision] = typer.Option(
        None, "--precision", case_sensitive=False,
        help="What a SushiAI detector computes in: fp32 (the default) or fp16, which a recent GPU "
             "runs faster."),
    conf: Optional[float] = typer.Option(
        None, "--conf", help="Override detection confidence threshold."),
    nms: Optional[float] = typer.Option(
        None, "--nms", help="Override NMS suppression threshold."),
    class_agnostic_nms: bool = typer.Option(
        False, "--class-agnostic-nms", help="Suppress overlapping boxes across classes."),
    classes: Optional[str] = typer.Option(
        None, "--classes", metavar="IDS",
        help="Comma-separated class IDs to keep (default: all classes)."),
    reid_plugin: Optional[str] = typer.Option(
        None, "--reid-plugin", metavar="PATH",
        help="Shared library implementing sushitrack_reid_plugin_v1."),
    reid_config: Optional[str] = typer.Option(
        None, "--reid-config", metavar="PATH",
        help="Optional JSON config file forwarded to a ReID plugin."),
    tracker: Optional[str] = typer.Option(
        None, "--tracker", metavar="NAME",
        help="Registered tracker (sushitrack | bytetrack | ocsort) or loaded plugin name."),
    tracker_plugin: Optional[str] = typer.Option(
        None, "--tracker-plugin", metavar="PATH",
        help="Shared library implementing sushitrack_tracker_plugin_v1."),
    tracker_config: Optional[str] = typer.Option(
        None, "--tracker-config", metavar="PATH",
        help="Optional tracker configuration file."),
    emit_det: Optional[str] = typer.Option(
        None, "--emit-det", metavar="PATH",
        help="Write detections in MOTChallenge det.txt format."),
    emit_pred: Optional[str] = typer.Option(
        None, "--emit-pred", metavar="PATH",
        help="Write tracks in MOTChallenge pred.txt format."),
    save: Optional[str] = typer.Option(
        None, "--save", metavar="PATH",
        help="Write annotated output video (skipped with --headless or --stress)."),
    headless: bool = typer.Option(
        False, "--headless", help="Disable display window and video encoding."),
    stress: bool = typer.Option(
        False, "--stress", help="Headless maximum-throughput mode."),
    profile: Optional[str] = typer.Option(
        None, "--profile", metavar="DIR",
        help="Record the run with SushiProfiler into DIR and print the time each stage took."),
    type: Optional[BuildType] = typer.Option(
        None, "--type", "-t", case_sensitive=False,
        help="Which build type's sushitrack_infer binary to run."),
) -> None:
    """Run stock SushiAI or open-port video/sequence tracking via sushitrack_infer."""
    cfg, paths = context(build_type=type.value if type else None)
    args = types.SimpleNamespace(
        source=source, detector=detector, model=model, weights=weights,
        detector_plugin=detector_plugin, detector_config=detector_config,
        detections=detections, device=device, precision=precision, conf=conf, nms=nms,
        class_agnostic_nms=class_agnostic_nms, classes=classes,
        reid_plugin=reid_plugin, reid_config=reid_config,
        tracker=tracker, tracker_plugin=tracker_plugin, tracker_config=tracker_config,
        emit_det=emit_det, emit_pred=emit_pred, save=save,
        headless=headless, stress=stress, profile=profile,
        forwarded=list(ctx.args),
    )
    raise typer.Exit(infer_svc.run(cfg, paths, args, workspace=ctx.obj))


def register(app: typer.Typer) -> None:
    """Attaches `st infer` to *app*."""
    app.command(
        "infer", rich_help_panel=K_TRACKING_PANEL, context_settings=K_FORWARDING,
        epilog=example_epilog(
            "st infer --model yolox-x --source data/MOT17-04.mp4 -t release",
            "st infer --model yolov8n --precision fp16 --source data/MOT17-04.mp4 -t release",
            "st infer --detector mot-file --detections det.txt --source data/MOT17-04 --headless",
        ),
    )(infer)
