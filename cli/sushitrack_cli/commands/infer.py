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
from .declaration import K_FORWARDING, K_TRACKING_PANEL, example_epilog


def infer(
    ctx: typer.Context,
    source: Optional[str] = typer.Option(
        None, "--source", metavar="PATH", help="Video path or camera index (required)."),
    tracker: Optional[str] = typer.Option(
        None, "--tracker", metavar="NAME",
        help="Tracker to drive: sushitrack | bytetrack | ocsort."),
    name: str = typer.Option("yolox-s", "--name", "-n", help="YOLOX model name."),
    ckpt: Optional[str] = typer.Option(None, "--ckpt", "-c", help="YOLOX checkpoint path."),
    device: str = typer.Option("gpu", "--device", help="cpu or gpu."),
    conf: float = typer.Option(0.1, "--conf", help="Detection confidence threshold."),
    nms: float = typer.Option(0.45, "--nms", help="NMS threshold."),
    tsize: Optional[tuple[int, int]] = typer.Option(
        None, "--tsize", metavar="H W",
        help="Inference resolution H W (square: pass the same value twice)."),
    num_classes: int = typer.Option(80, "--num-classes", help="YOLOX class count."),
    legacy: bool = typer.Option(False, "--legacy", help="Legacy YOLOX normalisation."),
    stress: bool = typer.Option(False, "--stress", help="Headless maximum-throughput mode."),
    no_save: bool = typer.Option(False, "--no-save", help="Do not write an output video."),
    save_name: Optional[str] = typer.Option(
        None, "--save_name", help="Output video filename."),
    mot_label: bool = typer.Option(
        False, "--mot-label", help="Write detections to output/det.txt."),
    no_screen: bool = typer.Option(False, "--no-screen", help="Disable the UI display."),
    reid: bool = typer.Option(False, "--reid", help="Enable OSNet ReID embedding extraction."),
    reid_model: str = typer.Option(
        "osnet_x1_0.onnx", "--reid-model", help="Path to the ReID ONNX model."),
    type: Optional[BuildType] = typer.Option(
        None, "--type", "-t", case_sensitive=False,
        help="Which build type's tracker_bridge to load (default: the configured build type)."),
) -> None:
    """Run the YOLOX video inference pipeline through tracker_bridge."""
    cfg, paths = context(build_type=type.value if type else None)
    args = types.SimpleNamespace(
        source=source, tracker=tracker, name=name, ckpt=ckpt, device=device,
        conf=conf, nms=nms, tsize=tsize, num_classes=num_classes, legacy=legacy,
        stress=stress, no_save=no_save, save_name=save_name, mot_label=mot_label,
        no_screen=no_screen, reid=reid, reid_model=reid_model,
        forwarded=list(ctx.args))
    raise typer.Exit(infer_svc.run(cfg, paths, args, workspace=ctx.obj))


def register(app: typer.Typer) -> None:
    """Attaches `st infer` to *app*."""
    app.command(
        "infer", rich_help_panel=K_TRACKING_PANEL, context_settings=K_FORWARDING,
        epilog=example_epilog(
            "st infer -n yolox-x -c third_party/weight/mot17x.pth.tar "
            "--source third_party/video/MOT17-04.mp4 --num-classes 1 --legacy",
            "st infer --source 0 --tracker sushitrack --no-save --no-screen --stress",
        ),
    )(infer)
