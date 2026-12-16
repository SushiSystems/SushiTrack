# test_stage_report.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""What `stage_times` promises about a profiled inference run."""

from __future__ import annotations

import pytest

from sushitrack_cli.services.stage_report import stage_times

pytestmark = pytest.mark.small

_SITES = [{"name": "device.run"}, {"name": "infer.track"}]


def _period(thread_of_zones: int) -> dict:
    return {
        "thread": 7, "begin_ns": 0, "end_ns": 100_000_000,
        "zones": [{"thread": thread_of_zones, "site": [0, 1],
                   "inclusive_ns": [80_000_000, 5_000_000]}],
    }


def test_stage_times_attribute_main_thread_zones_to_their_stages():
    rows = {row.name: row for row in stage_times({"sites": _SITES, "periods": [_period(7)]})}

    assert rows["model (GPU)"].milliseconds == pytest.approx(80.0)
    assert rows["tracker"].share == pytest.approx(0.05)
    assert rows["other"].milliseconds == pytest.approx(15.0)


def test_stage_times_ignore_zones_of_worker_threads():
    rows = {row.name: row for row in stage_times({"sites": _SITES, "periods": [_period(3)]})}

    assert rows["model (GPU)"].milliseconds == 0.0


def test_stage_times_are_empty_for_a_record_without_frames():
    assert stage_times({"sites": _SITES, "periods": []}) == []
