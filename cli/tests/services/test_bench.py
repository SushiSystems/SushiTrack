# test_bench.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests what `st bench` reads from mot_engine, what it prints and how it picks CPUs."""

from __future__ import annotations

from contextlib import contextmanager
from types import SimpleNamespace

import pytest
from sushicore.command_surface import BenchRequest

from sushitrack_cli.errors import AffinityError
from sushitrack_cli.services import bench
from sushitrack_cli.services.affinity import choose_cpus, platform_backend
from sushitrack_cli.services.artifacts import executable_name

K_OUTPUT = (
    "[ PERF sushitrack ] MOT17-02: 40.0 us/frame  (100 frames)",
    "[ PERF sushitrack ] MOT17-04: 100.0 us/frame  (300 frames)",
)


@pytest.mark.small
def test_read_run_weights_each_sequence_by_its_frames():
    """Averages 40 us over 100 frames and 100 us over 300 frames to 85 us."""
    run = bench.read_run("\n".join(K_OUTPUT), "sushitrack")

    assert run == bench.TimedRun(frames=400, micros_per_frame=85.0)


@pytest.mark.small
def test_read_run_of_output_without_a_perf_line_is_none():
    """Gives no timing for output that carries no PERF line."""
    assert bench.read_run("mot_engine: nothing to do", "sushitrack") is None


@pytest.mark.small
def test_read_run_leaves_out_the_lines_of_another_tracker():
    """Gives no timing for a tracker whose name is on none of the PERF lines."""
    assert bench.read_run("\n".join(K_OUTPUT), "ocsort") is None


@pytest.mark.small
def test_summary_lines_give_the_median_with_its_spread():
    """Prints the middle run, the two extremes and the throughput of the middle run."""
    runs = [bench.TimedRun(400, value) for value in (90.0, 50.0, 60.0)]

    assert bench.summary_lines("mot17", runs) == [
        "mot17.frames 400 frames",
        "mot17.latency.median 60.0 us/frame",
        "mot17.latency.min 50.0 us/frame",
        "mot17.latency.max 90.0 us/frame",
        "mot17.throughput.median 16667 frames/s",
    ]


@pytest.mark.small
def test_summary_lines_add_the_quartiles_from_four_samples_up():
    """Prints the lower and upper quartile between the two extremes."""
    runs = [bench.TimedRun(400, value) for value in (50.0, 10.0, 40.0, 20.0, 30.0)]

    assert bench.summary_lines("mot17", runs)[1:6] == [
        "mot17.latency.median 30.0 us/frame",
        "mot17.latency.min 10.0 us/frame",
        "mot17.latency.q1 15.0 us/frame",
        "mot17.latency.q3 45.0 us/frame",
        "mot17.latency.max 50.0 us/frame",
    ]


@pytest.mark.small
@pytest.mark.parametrize("available, cores, chosen", [
    (tuple(range(12)), 1, (10,)),
    (tuple(range(12)), 2, (8, 10)),
    ((0, 1), 1, (0,)),
    ((0, 1), 2, (0, 1)),
    ((0,), 1, (0,)),
])
def test_choose_cpus_takes_separate_cores_from_the_top_first(available, cores, chosen):
    """Picks every other logical CPU from the top, then fills with the rest."""
    assert choose_cpus(available, cores) == chosen


@pytest.mark.small
def test_choose_cpus_refuses_more_cores_than_there_are():
    """Names the number of CPUs the process may use."""
    with pytest.raises(AffinityError, match="more than the 2 logical"):
        choose_cpus((0, 1), 3)


@pytest.mark.small
def test_a_platform_without_a_backend_is_refused():
    """Says which platforms `--cores` works on."""
    with pytest.raises(AffinityError, match="Windows and Linux"):
        platform_backend("darwin")


def _checkout(tmp_path):
    """Returns a stand-in (config, paths) pair whose tree holds a mot_engine file."""
    build_dir = tmp_path / "build"
    build_dir.mkdir()
    (build_dir / executable_name("mot_engine")).write_text("", encoding="utf-8")
    paths = SimpleNamespace(
        root=tmp_path, build=build_dir, config=tmp_path / "sushitrack.json",
        bridge=tmp_path / "bridge", benchmarks=tmp_path / "benchmarks",
        benchmark_names=lambda: ["mot17"], data_root=lambda name: tmp_path / name)
    cfg = SimpleNamespace(tool=None, test_tracker="sushitrack")
    return lambda build_type: (cfg, paths)


def _service(tmp_path, pinned_to):
    """Returns a benchmark service over a stand-in checkout that records the cores it is asked."""
    @contextmanager
    def pin(cores):
        pinned_to.append(cores)
        yield (10,)

    return bench.LatencyBenchmark(_checkout(tmp_path), pin=pin)


def _request(session, **extra):
    """Returns a release bench request with `--no-build` and *extra* options."""
    options = {"samples": 2, "no_build": True, "cores": 1, **extra}
    return BenchRequest(build_type="release", extra=options, obj=session.workspace)


@pytest.mark.medium
def test_bench_runs_a_warm_up_and_then_each_sample(tmp_path, session):
    """Starts the engine five times for two samples, three of them untimed, pinned as asked."""
    pinned_to = []
    for _ in range(5):
        session.runner.script(lines=K_OUTPUT)

    code = _service(tmp_path, pinned_to).bench(_request(session))

    assert code == 0
    assert len(session.commands) == 5
    assert pinned_to == [1]
    assert session.said("mot17.latency.median 85.0 us/frame")
    assert session.said("pinned.cpus 10")


@pytest.mark.medium
def test_bench_times_every_tracker_within_each_sample_when_comparing(tmp_path, session):
    """Names all three trackers in one start of the engine and prints a median for each."""
    lines = tuple(f"[ PERF {name} ] MOT17-02: {micros} us/frame  (100 frames)"
                  for name, micros in (("sushitrack", 10.0), ("bytetrack", 20.0), ("ocsort", 30.0)))
    for _ in range(5):
        session.runner.script(lines=lines)

    code = _service(tmp_path, []).bench(_request(session, compare=True))

    assert code == 0
    assert len(session.commands) == 5
    assert session.said("mot17.sushitrack.latency.median 10.0 us/frame")
    assert session.said("mot17.bytetrack.latency.median 20.0 us/frame")
    assert session.said("mot17.ocsort.latency.median 30.0 us/frame")


@pytest.mark.medium
def test_bench_refuses_compare_beside_a_named_tracker(tmp_path, session):
    """Ends as a usage error before anything is started."""
    code = _service(tmp_path, []).bench(_request(session, compare=True, tracker="ocsort"))

    assert code == 2
    assert session.commands == []


@pytest.mark.medium
def test_bench_returns_the_exit_code_of_a_failing_engine(tmp_path, session):
    """Stops at the first run that fails and hands its exit code back."""
    session.runner.script(exit_code=3, stderr="no data")

    code = _service(tmp_path, []).bench(_request(session))

    assert code == 3
    assert len(session.commands) == 1


@pytest.mark.medium
def test_bench_refuses_a_benchmark_it_does_not_have(tmp_path, session):
    """Exits 2 and starts nothing for a name with no data folder."""
    code = _service(tmp_path, []).bench(_request(session, benchmark="kitti"))

    assert code == 2
    assert session.commands == []
