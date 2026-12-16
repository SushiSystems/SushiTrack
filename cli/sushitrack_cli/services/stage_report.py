# stage_report.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Summarises where each frame's time went in a profiled `st infer` run."""

from __future__ import annotations

import json
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import final

#: The rows of the report, each with the zones whose time it sums.
K_STAGES: tuple[tuple[str, tuple[str, ...]], ...] = (
    ("read frame", ("infer.read",)),
    ("preprocess (CPU)", ("host.preprocess",)),
    ("copy to GPU", ("copy.input",)),
    ("model (GPU)", ("device.run",)),
    ("copy back", ("copy.output",)),
    ("decode + NMS", ("eval.decode", "eval.nms")),
    ("tracker", ("infer.track",)),
    ("draw + output", ("infer.output",)),
)

#: Frames left out at the start, where kernels and caches warm up.
K_WARMUP_FRAMES = 5


@final
@dataclass(frozen=True, slots=True)
class StageTime:
    """The mean time one stage takes per frame.

    Attributes:
        name: The stage as the report names it.
        milliseconds: Mean milliseconds per frame.
        share: The stage's fraction of the whole frame, 0 to 1.
    """

    name: str
    milliseconds: float
    share: float


def stage_times(document: dict) -> list[StageTime]:
    """Returns the per-frame stage times of a decoded `.sprec.json`, the whole frame last.

    Returns:
        One row per stage of `K_STAGES`, then "other" and "frame"; empty when the record holds
        no frame.
    """
    periods = document.get("periods", [])
    if len(periods) > 2 * K_WARMUP_FRAMES:
        periods = periods[K_WARMUP_FRAMES:]
    if not periods:
        return []
    sites = [site["name"] for site in document.get("sites", [])]
    totals: dict[str, float] = {}
    frame = 0.0
    for period in periods:
        frame += (period["end_ns"] - period["begin_ns"]) / 1e6
        for zones in period.get("zones", []):
            if zones["thread"] != period["thread"]:
                continue
            for site, inclusive in zip(zones["site"], zones["inclusive_ns"]):
                totals[sites[site]] = totals.get(sites[site], 0.0) + inclusive / 1e6
    count = len(periods)
    frame /= count
    rows = [(name, sum(totals.get(zone, 0.0) for zone in zones) / count)
            for name, zones in K_STAGES]
    rows.append(("other", max(0.0, frame - sum(value for _, value in rows))))
    rows.append(("frame", frame))
    return [StageTime(name, value, value / frame if frame else 0.0) for name, value in rows]


def format_stage_times(rows: Sequence[StageTime]) -> list[str]:
    """Returns *rows* as aligned lines of text, one per stage."""
    return [f"  {row.name:<18} {row.milliseconds:7.1f} ms  {row.share:6.1%}" for row in rows]


def newest_record(folder: Path) -> Path | None:
    """Returns the most recently written `.sprec.json` in *folder*, or None."""
    records = sorted(Path(folder).glob("*.sprec.json"), key=lambda path: path.stat().st_mtime)
    return records[-1] if records else None


def report_lines(folder: Path) -> list[str]:
    """Returns the report of the newest record in *folder*; empty when there is nothing to say."""
    record = newest_record(folder)
    if record is None:
        return []
    try:
        document = json.loads(record.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return []
    rows = stage_times(document)
    return [f"Time per frame ({record.name}):", *format_stage_times(rows)] if rows else []
