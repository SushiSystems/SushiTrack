# evaluate.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""TrackEval metric evaluation, internal wrapper or the official script."""

import shutil
import sys
from pathlib import Path

from ..workspace import current_workspace


def _load_spec(paths, data_root):
    """Load BenchmarkSpec from *data_root*/benchmark.json using the evaluator module."""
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
    from benchmark_spec import load_benchmark_spec

    return load_benchmark_spec(data_root)


def _load_evaluator(console, paths):
    """Import the repo's evaluator lazily. Returns the module trio or None."""
    evaluator_dir = str(paths.evaluator)
    if evaluator_dir not in sys.path:
        sys.path.insert(0, evaluator_dir)
    try:
        from trackeval_runner import TrackEvalRunner
        from report_generator import (export_trackeval_results,
                                      print_trackeval_table)
    except ImportError as exc:
        # The message names the evaluator's own dependencies: numpy, scipy, TrackEval.
        console.error(
            f"Internal evaluator unavailable: {exc}.\n"
            f"Its dependencies come from .config/conda/environment.yml "
            f"(conda env create -f .config/conda/environment.yml), or install the missing "
            f"package directly.\n"
            f"To score without it, run `st eval --trackeval` and use the "
            f"official TrackEval script.")
        return None
    return TrackEvalRunner, print_trackeval_table, export_trackeval_results


def run_internal(paths, data_root, sequences, trackers, perf, export_dir=None,
                 compare=False, workspace=None):
    """Evaluate the sequences under *data_root* with the repo's own TrackEval wrapper.

    Args:
        workspace: What the evaluation prints through; none uses the real console.
    """
    console = (workspace or current_workspace()).console
    loaded = _load_evaluator(console, paths)
    if loaded is None:
        return 1
    runner_cls, print_table, export_results = loaded

    if not data_root.is_dir():
        console.error(f"Data directory not found: {data_root}")
        return 1

    console.header("TrackEval (internal)")
    try:
        runner = runner_cls(data_root=str(data_root))
        results = runner.evaluate(
            trackers=list(trackers),
            scenarios=list(sequences),
            # The binary reports microseconds per frame; the report wants FPS.
            perf_fps={tracker: {seq: 1_000_000.0 / micros
                                for seq, micros in per_seq.items()}
                      for tracker, per_seq in perf.items() if per_seq},
        )
    except Exception as exc:
        console.error(f"Evaluation failed: {exc}")
        return 1

    if not results:
        console.error("No evaluation results. Verify that pred/*.txt files exist.")
        return 1
    print_table(results, compare=compare)
    if export_dir:
        export_results(results, export_dir)
        console.success(f"Results exported to {export_dir}")
    return 0


def _stage_official_data(data_root, sequences, trackers, trackeval_dir, spec):
    """Copy predictions and ground truth into TrackEval's expected tree.

    Returns the set of benchmark labels staged so official TrackEval scores every group
    without hardcoding MOT17/MOT20.
    """
    shutil.rmtree(trackeval_dir / "data", ignore_errors=True)
    staged = 0
    benchmarks: set[str] = set()

    for tracker in trackers:
        for seq_dir in sorted(Path(data_root).iterdir()):
            name = seq_dir.name
            if name not in sequences or not (seq_dir / "gt" / "gt.txt").exists():
                continue
            prediction = seq_dir / "pred" / tracker / f"{name}.txt"
            if not prediction.exists():
                continue
            benchmark = spec.benchmark_label_for_sequence(name)
            benchmarks.add(benchmark)
            tracker_dir = (trackeval_dir / "data" / "trackers" / "mot_challenge"
                           / f"{benchmark}-train" / tracker / "data")
            tracker_dir.mkdir(parents=True, exist_ok=True)
            shutil.copy2(prediction, tracker_dir / f"{name}.txt")
            staged += 1

            gt_dir = (trackeval_dir / "data" / "gt" / "mot_challenge"
                      / f"{benchmark}-train" / name)
            if not (gt_dir / "gt" / "gt.txt").exists():
                (gt_dir / "gt").mkdir(parents=True, exist_ok=True)
                shutil.copy2(seq_dir / "gt" / "gt.txt", gt_dir / "gt" / "gt.txt")
                seqinfo = seq_dir / "seqinfo.ini"
                if seqinfo.exists():
                    shutil.copy2(seqinfo, gt_dir / "seqinfo.ini")
    return staged, sorted(benchmarks)


def run_official(paths, data_root, sequences, trackers, workspace=None):
    """Run third_party/TrackEval's run_mot_challenge.py over the staged results.

    Args:
        workspace: What the run prints and starts the script through; none uses the real ones.
    """
    space = workspace or current_workspace()
    console = space.console
    trackeval_dir = paths.third_party / "TrackEval"
    script = trackeval_dir / "scripts" / "run_mot_challenge.py"
    if not script.exists():
        console.error(f"Official TrackEval script not found at {script}. "
                      f"Initialise the submodule: git submodule update --init")
        return 1

    console.header("TrackEval (official)")
    spec = _load_spec(paths, data_root)
    staged, benchmarks = _stage_official_data(data_root, sequences, trackers, trackeval_dir, spec)
    if not staged:
        console.error("No prediction files to evaluate. Run `st eval` "
                      "without --eval-only first.")
        return 1

    failures = 0
    for benchmark in benchmarks:
        available, all_sequences = [], set()
        for tracker in trackers:
            tracker_data = (trackeval_dir / "data" / "trackers" / "mot_challenge"
                            / f"{benchmark}-train" / tracker / "data")
            if not tracker_data.is_dir():
                continue
            names = [f.stem for f in tracker_data.iterdir() if f.suffix == ".txt"]
            if names:
                available.append(tracker)
                all_sequences.update(names)
        if not available:
            continue

        seqmap_dir = trackeval_dir / "data" / "gt" / "mot_challenge" / "seqmaps"
        seqmap_dir.mkdir(parents=True, exist_ok=True)
        (seqmap_dir / f"{benchmark}-train.txt").write_text(
            "name\n" + "".join(f"{name}\n" for name in sorted(all_sequences)),
            encoding="utf-8")

        command = [sys.executable, str(script), "--BENCHMARK", benchmark,
                   "--TRACKERS_TO_EVAL", *available,
                   "--SPLIT_TO_EVAL", "train"]
        if len(sequences) == 1:
            command += ["--SEQ_INFO", sequences[0]]
        if space.runner.run(command, trackeval_dir) != 0:
            failures += 1
    return 1 if failures else 0
