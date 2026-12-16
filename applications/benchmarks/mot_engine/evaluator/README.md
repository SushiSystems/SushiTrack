# applications/benchmarks/mot_engine/evaluator

MOTChallenge accuracy evaluation and versioned `benchmark.json` manifest reader.

## Owns

- `benchmark_spec.py`: schema, reader and defaults for `benchmark.json`.
- `data_loader.py`: MOTChallenge `gt.txt` and `pred.txt` loaders parameterised by `BenchmarkSpec`.
- `trackeval_runner.py`: internal TrackEval runner reading optional `benchmark.json`.
- `report_generator.py`: console tables and CSV/JSON metric exports.

## `benchmark.json` schema

| Field | Type | Default | Meaning |
| --- | --- | --- | --- |
| `format_version` | integer | required (`1`) | Schema version; unknown versions are refused naming both versions |
| `name` | string | directory name | Benchmark label used for TrackEval grouping and exports |
| `evaluator` | string | `"generic_2d"` | Evaluation mode label |
| `default_fps` | integer | `30` | Fallback frame rate when `seqinfo.ini` is absent |
| `valid_classes` | list[int] or null | `null` (all non-distractor classes) | Ground-truth class IDs scored as valid |
| `distractor_classes` | list[int] | `[]` | Ground-truth class IDs ignored as distractors |
| `detector_tags.private` | list[string] | `["SUSHIAI", "ULTRALYTICS", "DARKNET", "YOLOX"]` | Sequence suffixes selected by `--private` |
| `detector_tags.public` | list[string] | `["DPM", "FRCNN", "SDP"]` | Sequence suffixes excluded by `--private` |

## Format version table

| `format_version` | Reader behaviour | Notes |
| --- | --- | --- |
| `1` | Reads directly | Current schema; rejects unknown top-level or `detector_tags` keys |
| Any other integer | Rejects with `BenchmarkFormatError` naming both versions | Never silently downgraded |
