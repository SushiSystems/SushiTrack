# label.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""The MOT label-based benchmark pipeline behind `st eval`."""

from __future__ import annotations

from collections.abc import Sequence
from pathlib import Path
import sys

from ..errors import UnknownTrackerError
from ..workspace import Workspace, current_workspace
from . import evaluate
from .artifacts import find_binary
from .profile_record import read_latency

#: The benchmark program `st eval` runs.
BENCHMARK = "mot_engine"

# Built-in registry keys -> display names.
TRACKERS = {
    "sushitrack": "SushiTrack",
    "bytetrack": "ByteTrack",
    "ocsort": "OCSORT",
}


def _load_spec(paths, data_root: Path, benchmark_name: str = ""):
    """Load BenchmarkSpec for *data_root* via the evaluator's schema owner."""
    repo_evaluator = (
        Path(__file__).resolve().parents[3] / "applications" / "benchmarks" / "mot_engine" / "evaluator"
    )
    configured = getattr(paths, "evaluator", None)
    for candidate in (configured, repo_evaluator):
        if candidate is not None and (Path(candidate) / "benchmark_spec.py").is_file():
            text = str(candidate)
            if text not in sys.path:
                sys.path.insert(0, text)
            break
    from benchmark_spec import BenchmarkSpec, load_benchmark_spec

    if not isinstance(data_root, (str, Path)):
        return BenchmarkSpec(name=benchmark_name or "custom", explicit=False)
    return load_benchmark_spec(data_root, fallback_name=benchmark_name)


def display_name(tracker: str) -> str:
    """Return the display label for a built-in or custom tracker name."""
    return TRACKERS.get(tracker.lower(), tracker)


def resolve_tracker(name, *, allow_custom: bool = False):
    """Normalise a tracker name to its registry key.

    When *allow_custom* is True (for `--eval-only` offline predictions or `--tracker-plugin`),
    any non-empty tracker identifier is accepted instead of restricting to built-in names.

    Raises:
        UnknownTrackerError: The registry holds no tracker of that name and *allow_custom* is False.
    """
    key = (name or "sushitrack").strip().lower()
    if key in TRACKERS:
        return key
    if allow_custom and key:
        return key
    unique_names = sorted(set(TRACKERS.values()))
    raise UnknownTrackerError(f"Unknown tracker '{name}'. "
                              f"Available: {', '.join(unique_names)}.")


def discover_pred_trackers(data_root: Path, seq_names: Sequence[str]) -> list[str]:
    """Return all tracker folder names present under `<data_root>/<seq>/pred/*`."""
    found: set[str] = set()
    for name in seq_names:
        pred_dir = data_root / name / "pred"
        if not pred_dir.is_dir():
            continue
        for entry in pred_dir.iterdir():
            if entry.is_dir() and (entry / f"{name}.txt").is_file():
                found.add(entry.name)
    return sorted(found)


def sequences(paths, benchmark, scenario=None, private=False, public=False, data_root=None):
    """Sequence names under the data root, filtered by name and BenchmarkSpec detector tags."""
    root = Path(data_root) if data_root is not None else paths.data_root(benchmark)
    if not root.is_dir():
        return []

    spec = _load_spec(paths, root, benchmark_name=str(benchmark or ""))
    available = sorted(d.name for d in root.iterdir()
                       if d.is_dir() and (d / "gt" / "gt.txt").exists())
    if scenario:
        matched = [scenario] if scenario in available else \
            [s for s in available if scenario.lower() in s.lower()]
    else:
        matched = available

    selected = []
    for name in matched:
        is_private = spec.is_private_sequence(name)
        has_detector_split = name.upper().startswith("MOT") or spec.explicit
        if has_detector_split:
            if private and not is_private:
                continue
            if public and is_private:
                continue
        selected.append(name)
    return selected


def _benchmark_args(paths, data_root, names, trackers, profiles=None, tracker_plugins=()):
    """The mot_engine arguments that run *trackers* over the sequences *names* of *data_root*."""
    args = ["--data", str(data_root), "--settings", str(paths.bridge)]
    if profiles is not None:
        args += ["--profiles", str(profiles)]
    for plugin in tracker_plugins:
        args += ["--tracker-plugin", str(plugin)]
    for tracker in trackers:
        args += ["--tracker", tracker]
    for name in names:
        args += ["--sequence", name]
    return args


def _parse_perf(stdout, console):
    """Extract ``[ PERF <tracker> ] <sequence>: <n> us/frame`` lines."""
    perf = {}
    for line in stdout.splitlines():
        if "[ PERF " not in line:
            continue
        try:
            start = line.index("[ PERF ") + len("[ PERF ")
            end = line.index(" ]", start)
            tracker = line[start:end].lower()
            sequence, _, timing = line[end + 2:].strip().partition(":")
            micros = float(timing.split("us/frame")[0].strip())
        except (ValueError, IndexError):
            console.warn(f"Skipped a PERF line that does not parse: {line.strip()!r}")
            continue
        perf.setdefault(tracker, {})[sequence.strip()] = micros
    return perf


def _use_records(profiles, trackers, names, perf, console):
    """Replace each PERF figure with the median of its profile record, where one exists."""
    for tracker in trackers:
        for name in names:
            latency = read_latency(Path(profiles) / f"{tracker}_{name}.sprec.json")
            if latency is None:
                continue
            perf.setdefault(tracker, {})[name] = latency.median_us
            console.info(f"  {tracker} {name}: median {latency.median_us:.1f} us/frame "
                         f"(quartiles {latency.low_us:.1f} to {latency.high_us:.1f}, "
                         f"{latency.periods} frames)")
    return perf


def _run_benchmark(space: Workspace, tool, paths, args):
    """Run mot_engine with *args* and parse its PERF lines from stdout."""
    console = space.console
    binary = find_binary(paths.build, BENCHMARK)
    if not binary:
        console.error(f"{BENCHMARK} not found. Run `st build` first.")
        return 1, {}

    console.command(" ".join([str(binary), *args]))
    code, out, err = space.runner.capture(
        [str(binary), *args], cwd=paths.root,
        env=space.build_env(tool, paths.build, paths.config))
    if code != 0:
        console.error(f"{BENCHMARK} failed (exit {code}): {(err or out).strip()}")
        return code, {}
    return 0, _parse_perf(out, console)


def evaluate_sequences(cfg, paths, benchmark=None, scenario=None, tracker="sushitrack",
                       compare=False, eval_only=False, trackeval=False,
                       export=None, private=False, public=False, workspace=None, *,
                       data_dir=None, trackers=None, tracker_plugins=()):
    """Run the engine over each selected benchmark (or external `--data` root) and score it."""
    space = workspace or current_workspace()
    console = space.console
    if private and public:
        console.error("--private and --public are mutually exclusive.")
        return 2
    if data_dir is not None and benchmark is not None:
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
        if benchmark is not None and benchmark not in known:
            console.error(f"Unknown benchmark '{benchmark}'. Available: {', '.join(known)}.")
            return 2
        for name in [benchmark] if benchmark else known:
            targets.append((name, paths.data_root(name)))

    console.header("Evaluate")
    explicit_trackers = list(trackers) if trackers else None
    matched = 0
    for name, root in targets:
        names = sequences(paths, name, scenario, private, public, data_root=root)
        if not names:
            continue
        matched += len(names)
        if explicit_trackers is not None:
            chosen = explicit_trackers
        elif compare:
            chosen = (discover_pred_trackers(root, names) or list(TRACKERS)) if eval_only else list(TRACKERS)
        else:
            chosen = [tracker]
        code = _evaluate_benchmark(
            space, cfg, paths, name, root, names, chosen, compare or len(chosen) > 1,
            eval_only, trackeval, export, tracker_plugins=tracker_plugins,
        )
        if code != 0:
            return code
    if not matched:
        searched = data_dir if data_dir is not None else paths.benchmarks
        console.error(f"No sequence matched under {searched}; nothing was scored.")
        return 1
    return 0


def _evaluate_benchmark(space, cfg, paths, benchmark, data_root, names, trackers, compare,
                        eval_only, trackeval, export, *, tracker_plugins=()):
    """Run the engine over one benchmark's sequences *names*, then score them."""
    console = space.console
    console.info(f"{benchmark}: {len(names)} sequence(s) x {len(trackers)} tracker(s): "
                 f"{', '.join(display_name(t) for t in trackers)}")
    perf = {}
    if not eval_only:
        profiles = paths.build / "profiles"
        code, perf = _run_benchmark(
            space, cfg.tool, paths,
            _benchmark_args(paths, data_root, names, trackers, profiles, tracker_plugins),
        )
        if code != 0:
            return code
        perf = _use_records(profiles, trackers, names, perf, console)
    if trackeval:
        return evaluate.run_official(paths, data_root, names, trackers, workspace=space)
    export_dir = None if export is None else str(Path(export) / benchmark)
    return evaluate.run_internal(paths, data_root, names, trackers, perf, export_dir,
                                 compare=compare, workspace=space)


def prediction_folders(paths):
    """Return the pred/ folder of every sequence of every benchmark, in name order."""
    return [prediction for benchmark in paths.benchmark_names()
            for prediction in sorted(paths.data_root(benchmark).glob("*/pred"))]
