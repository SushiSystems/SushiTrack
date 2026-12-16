# Evaluation pipeline

**Describes:** `cli/sushitrack_cli/services/evaluate.py`, `applications/benchmarks`

`st eval` measures SushiTrack against ByteTrack, OC-SORT and any custom tracker on MOT17, MOT20,
DanceTrack or any custom benchmark folder passed with `--data <dir>`. One engine,
`applications/benchmarks/mot_engine/`, runs and scores every benchmark in two steps; `--benchmark`
or `--data` picks one, and without either each built-in benchmark is run and scored on its own.

## The engine program

`mot_engine` runs each tracker over each sequence of the benchmark `--data` names. For each
pair it:

1. Reads `det/det.txt` and `seqinfo.ini` (`frameRate` and `seqLength` in `mot_sequence.hpp`).
2. Builds the tracker from a local `TrackerRegistry` populated with the built-in adapters
   (`SushiTrackAdapter`, `ByteTrackAdapter`, `OCSORTAdapter`) plus any shared library passed via
   `--tracker-plugin <path>` (`applications/tracker_bridge/tracker_plugin_v1.h`).
3. Calls `update` for every frame `1..max(seqLength, max_det_frame)` so empty detection frames
   still age lost tracks, and writes tracks to `<sequence>/pred/<tracker>/<sequence>.txt`
   (`mot_runner.hpp`).
4. Writes a SushiProfiler record, `<tracker>_<sequence>.sprec.json` under `profiles/` in the build tree, with one
   period of the timeline `sushitrack.frame` per frame (`frame_recorder.hpp`). `st eval` reads the
   median and the quartiles of the periods from it (`cli/sushitrack_cli/services/profile_record.py`).
5. Prints `[ PERF <tracker> ] <sequence>: <us> us/frame` and `[ PROFILE <tracker> ] <sequence>: <path>`.
   `st eval` takes the `PERF` figure only for a pair that has no record, and a pair with neither
   prints `N/A` for its latency. A sequence with no detections and no `seqLength` prints neither line.

SushiTrack loads `assets/sushitrack.json` through `SUSHITRACK_CONFIG`; ByteTrack and OC-SORT read
`applications/tracker_bridge/bytetrack.json` and `applications/tracker_bridge/ocsort.json`. The
program decides nothing and is not a test; its own tests sit in
`tests/applications/benchmarks/mot_engine/`.

## The evaluator

`applications/benchmarks/mot_engine/evaluator/` scores the predictions:

- `benchmark_spec.py`: loads an optional `benchmark.json` manifest (format version 1) describing custom classes, private-detector tags and TrackEval flags. See [`applications/benchmarks/mot_engine/evaluator/README.md`](../../applications/benchmarks/mot_engine/evaluator/README.md) for the schema.
- `trackeval_runner.py`: wraps the TrackEval Python module. Builds per-benchmark sequence maps, configures `MotChallenge2DBox` dataset from `BenchmarkSpec`, runs `HOTA`, `CLEAR`, `Identity` metrics.
- `report_generator.py`: `print_trackeval_table(results, compare)` formats the per-tracker, per-sequence table; `export_trackeval_results(results, dir)` writes JSON/CSV.
- `run_eval.py`: a standalone command line for `TrackEvalRunner`, independent of the benchmark program.

`st eval` runs the program, then the evaluator. `--eval-only` skips the program and re-scores the
predictions already on disk (including any custom tracker name whose `pred/<name>/` folder exists);
`--trackeval` runs the upstream `third_party/TrackEval/scripts/run_mot_challenge.py` instead of the
evaluator.
