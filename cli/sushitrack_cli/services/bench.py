# bench.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Times a tracker's update over the benchmark sequences on this machine."""

from __future__ import annotations

import re
import statistics
from collections.abc import Callable
from contextlib import AbstractContextManager
from dataclasses import dataclass
from pathlib import Path

from sushicore import cmake_cache
from sushicore.command_surface import BenchRequest

from ..workspace import Workspace, current_workspace
from . import affinity, machine
from . import build as build_svc
from .artifacts import find_binary
from .label import BENCHMARK, TRACKERS, display_name, resolve_tracker

K_WARMUP_ROUNDS = 3
"""The untimed rounds taken before the first sample."""

_PERF_LINE = re.compile(
    r"\[ PERF (?P<tracker>\S+) \] .+?: (?P<micros>[0-9.e+-]+) us/frame\s+\((?P<frames>\d+) frames\)")


@dataclass(frozen=True, slots=True)
class TimedRun:
    """Holds one run of the engine over one benchmark: its frames and their mean cost."""

    frames: int
    micros_per_frame: float


def read_run(output: str, tracker: str) -> TimedRun | None:
    """Returns the frame-weighted mean of *tracker*'s PERF lines in *output*, or None without one."""
    frames = 0
    total = 0.0
    for match in _PERF_LINE.finditer(output):
        if match["tracker"] != tracker:
            continue
        count = int(match["frames"])
        frames += count
        total += float(match["micros"]) * count
    return TimedRun(frames, total / frames) if frames else None


def summary_lines(benchmark: str, runs: list[TimedRun]) -> list[str]:
    """Returns the `<name> <value> <unit>` lines of *runs*: median, spread and throughput."""
    values = sorted(run.micros_per_frame for run in runs)
    median = statistics.median(values)
    spread = [("min", values[0]), ("max", values[-1])]
    if len(values) >= 4:
        lower, _, upper = statistics.quantiles(values, n=4)
        spread[1:1] = [("q1", lower), ("q3", upper)]
    return [
        f"{benchmark}.frames {runs[0].frames} frames",
        f"{benchmark}.latency.median {median:.1f} us/frame",
        *(f"{benchmark}.latency.{name} {value:.1f} us/frame" for name, value in spread),
        f"{benchmark}.throughput.median {1e6 / median:.0f} frames/s",
    ]


class _EngineFailure(Exception):
    """Carries the exit code of a mot_engine run that gave no timing."""

    def __init__(self, code: int) -> None:
        super().__init__(code)
        self.code = code


class LatencyBenchmark:
    """Serves `st bench`: runs mot_engine over each benchmark and prints the time per frame.

    Args:
        context: Returns the (config, paths) pair for the build type it is given.
        pin: Returns the context manager that holds the process on a number of CPUs.
    """

    __slots__ = ("_context", "_pin")

    def __init__(self, context: Callable[..., tuple],
                 pin: Callable[[int | None], AbstractContextManager[tuple[int, ...]]]
                 = affinity.pinned) -> None:
        self._context = context
        self._pin = pin

    def bench(self, request: BenchRequest) -> int:
        """Times the benchmarks *request* names and returns the exit code."""
        space = request.obj or current_workspace()
        console = space.console
        cfg, paths = self._context(build_type=request.build_type)
        options = request.extra

        data_dir = options.get("data")
        wanted = options.get("benchmark")
        if data_dir is not None and wanted is not None:
            console.error("--data and --benchmark are mutually exclusive.")
            return 2

        targets: list[tuple[str, Path]] = []
        if data_dir is not None:
            custom_root = Path(data_dir)
            if not custom_root.is_dir():
                console.error(f"Data directory not found: {custom_root}")
                return 1
            targets = [(custom_root.name or "custom", custom_root)]
        else:
            known = paths.benchmark_names()
            if wanted is not None and wanted not in known:
                console.error(f"Unknown benchmark '{wanted}'. Available: {', '.join(known)}.")
                return 2
            names = [wanted] if wanted is not None else known
            if not names:
                console.error(f"No benchmark data under {paths.benchmarks}; nothing was timed.")
                return 1
            targets = [(name, paths.data_root(name)) for name in names]

        plugins = list(options.get("tracker_plugin") or ())
        if options.get("compare") and options.get("tracker"):
            console.error("--compare times every tracker; leave out --tracker.")
            return 2
        trackers = (list(TRACKERS) if options.get("compare")
                    else [resolve_tracker(options.get("tracker") or cfg.test_tracker,
                                          allow_custom=bool(plugins))])

        if not options.get("no_build"):
            code = build_svc.build(cfg, paths, workspace=space)
            if code != 0:
                return code
        binary = find_binary(paths.build, BENCHMARK)
        if not binary:
            console.error(f"{BENCHMARK} not found under {paths.build}. "
                          f"Run `st build --type {request.build_type}` first.")
            return 1

        samples = int(options.get("samples") or 1)
        console.header("Bench")
        try:
            with self._pin(options.get("cores")) as cpus:
                runs = self._take(space, cfg, paths, binary, trackers, targets, samples,
                                  tracker_plugins=plugins)
        except _EngineFailure as failure:
            return failure.code

        lines = self._build_lines(request.build_type, paths.build)
        lines += [f"tracker {','.join(display_name(tracker) for tracker in trackers)}",
                  f"pinned.cpus {','.join(map(str, cpus)) if cpus else 'none'}",
                  f"samples {samples} runs"]
        for label, taken in runs.items():
            lines += summary_lines(label, taken)
        for line in lines:
            console.info(line)
        return 0

    def _take(self, space: Workspace, cfg, paths, binary: Path, trackers: list[str],
              targets: list[tuple[str, Path]], samples: int, *,
              tracker_plugins: list[str] = ()) -> dict[str, list[TimedRun]]:
        """Returns *samples* timed runs per label, taken in turns after the warm-up rounds."""
        env = space.build_env(cfg.tool, paths.build, paths.config)
        runs: dict[str, list[TimedRun]] = {}
        for turn in range(1 - K_WARMUP_ROUNDS, samples + 1):
            phase = f"sample {turn}/{samples}" if turn > 0 else "warm-up"
            for name, data_root in targets:
                taken = self._once(space, paths, binary, trackers, name, data_root, env,
                                   tracker_plugins=tracker_plugins)
                for tracker, run in taken.items():
                    label = name if len(trackers) == 1 else f"{name}.{tracker}"
                    space.console.info(f"{label} {phase}: {run.micros_per_frame:.1f} us/frame")
                    if turn > 0:
                        runs.setdefault(label, []).append(run)
        return runs

    def _once(self, space: Workspace, paths, binary: Path, trackers: list[str], name: str,
              data_root: Path, env: dict[str, str], *,
              tracker_plugins: list[str] = ()) -> dict[str, TimedRun]:
        """Returns one timed run of each of *trackers*, from one start of *binary* over *name*."""
        command = [str(binary), "--data", str(data_root),
                   "--settings", str(paths.bridge), "--no-profile"]
        for plugin in tracker_plugins:
            command += ["--tracker-plugin", str(plugin)]
        for tracker in trackers:
            command += ["--tracker", tracker]
        code, out, err = space.runner.capture(command, cwd=paths.root, env=env)
        if code != 0:
            space.console.error(f"{BENCHMARK} failed on {name} (exit {code}): "
                                f"{(err or out).strip()}")
            raise _EngineFailure(code)
        taken: dict[str, TimedRun] = {}
        for tracker in trackers:
            run = read_run(out, tracker)
            if run is None:
                space.console.error(f"{BENCHMARK} printed no PERF line for {tracker} on {name}.")
                raise _EngineFailure(1)
            taken[tracker] = run
        return taken

    @staticmethod
    def _build_lines(build_type: str, build_dir: Path) -> list[str]:
        """Returns the lines that name the machine and the build the numbers belong to."""
        isa = cmake_cache.cached_value(build_dir, "SUSHITRACK_X86_ISA") or "unknown"
        compiler = cmake_cache.cached_value(build_dir, "CMAKE_CXX_COMPILER") or "unknown"
        return [f"machine.cpu {machine.cpu_name()}",
                f"machine.os {machine.os_name()}",
                f"build.type {build_type}",
                f"build.isa {isa}",
                f"build.compiler {Path(compiler).name}"]
