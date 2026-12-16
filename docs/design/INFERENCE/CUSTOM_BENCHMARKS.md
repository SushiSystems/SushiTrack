# Custom benchmarks and tracker validation

Companion page to [Inference](README.md), covering phase 7 and the `PROFILING` reconciliation.
Every limitation below was verified in `applications/benchmarks/` and `cli/sushitrack_cli/services/`.

## Verified gaps in SushiTrack's benchmark and evaluation stack

| # | Location | Verified defect |
| --- | --- | --- |
| B1 | `applications/benchmarks/mot_engine/main.cpp` | `make_adapter()` hardcodes an `if/else` chain for `sushitrack`, `bytetrack`, and `ocsort`, and never calls `TrackerRegistry` |
| B2 | `cli/sushitrack_cli/services/label.py` | `TRACKERS` hardcodes three names; `resolve_tracker()` raises `UnknownTrackerError` for any custom tracker even under `--eval-only` |
| B3 | `cli/sushitrack_cli/services/label.py` | `sequences()` identifies private detections solely by `name.upper().endswith("YOLOX")`, ignoring `-SUSHIAI`, `-DARKNET`, `-ULTRALYTICS`, or custom detector tags |
| B4 | `cli/sushitrack_cli/services/evaluate.py`, `applications/benchmarks/mot_engine/evaluator/data_loader.py` | `_BENCHMARKS = ("MOT17", "MOT20")` and `load_gt_file()` hardcode MOT17/MOT20 distractor sets and `PEDESTRIAN_CLASS = 1`, marking every non-pedestrian class as ignored on custom benchmarks |
| B5 | `cli/sushitrack_cli/commands/evaluate.py`, `bench.py`, `config.py` | `st eval` and `st bench` discover benchmarks only under `applications/benchmarks/<name>/data` or `data/<name>/data`; neither accepts `--data <dir>` for an external benchmark tree |
| B6 | `applications/benchmarks/mot_engine/mot_runner.cpp` (`B-51`) | Iterates only frame keys present in `det.txt` and skips frames with zero detections |

## Open benchmark directory and `benchmark.json`

Add `--data <dir>` to both `st eval` and `st bench`. When `--data` is given, `<dir>` is treated as a
benchmark root containing sequence subdirectories (`<seq>/det/det.txt`, `<seq>/seqinfo.ini`, and
`<seq>/gt/gt.txt` when scoring accuracy) plus an optional `<dir>/benchmark.json` manifest.

### Versioned manifest schema (`benchmark.json`)

Following the `file-formats` skill, `benchmark.json` starts with an explicit integer
`format_version`, refuses unknown keys and invalid types, and keeps defaults backward-compatible
when the file is absent:

```json
{
    "format_version": 1,
    "name": "campus_vehicles",
    "evaluator": "generic_2d",
    "default_fps": 30,
    "valid_classes": [1, 2, 3],
    "distractor_classes": [],
    "detector_tags": {
        "private": ["SUSHIAI", "ULTRALYTICS", "DARKNET", "YOLOX"],
        "public": ["DPM", "FRCNN", "SDP"]
    }
}
```

Source: not compiled

- When `benchmark.json` is absent:
  - Sequences starting with `MOT20` keep the MOT20 pedestrian and distractor rules (`{2, 6, 7, 8, 12}`).
  - Sequences starting with `MOT17` keep the MOT17 pedestrian and distractor rules (`{2, 7, 8, 12}`).
  - Other sequences (such as DanceTrack) score every row with `conf != 0` as valid, matching
    DanceTrack's ground-truth convention.
  - `--private` matches any sequence suffix in `detector_tags.private` (or `YOLOX` and `SUSHIAI` by
    default); `--public` excludes them.
- `data_loader.py` takes a `BenchmarkSpec` value parsed from `benchmark.json` and stops inferring
  class filters from path substrings.
- `evaluate.py`'s official TrackEval staging (`--trackeval`) reads `BenchmarkSpec.name` and drops
  the hardcoded `("MOT17", "MOT20")` tuple.

## Open tracker registration in `mot_engine`, `st eval` and `st bench`

1. **`mot_engine` uses `TrackerRegistry`.** `main.cpp` registers `sushitrack`, `bytetrack` and
   `ocsort` into a local `TrackerRegistry` instance (taking `--settings` paths cleanly via closures)
   and drops the `if/else` chain in `make_adapter()`.
2. **Dynamic tracker plugins.** Add repeatable `--tracker-plugin <path>` to `mot_engine`, `st infer`,
   `st eval` and `st bench`. Each plugin loads through `PluginTrackerAdapter`
   (`sushitrack_tracker_plugin_v1` from [Open ports](OPEN_PORTS.md)) and registers under its
   reported `name()` into `TrackerRegistry`.
3. **External offline predictions.** Allow `--tracker <name>` (repeatable) in `st eval` whenever
   `<name>` is registered in `TrackerRegistry`, supplied via `--tracker-plugin`, or (with
   `--eval-only`) matches an existing `<seq>/pred/<name>/<seq>.txt` folder on disk. `--compare`
   runs every built-in tracker plus every loaded plugin tracker (and, with `--eval-only`, scores
   every tracker folder present under `pred/`).
4. **Empty frames (`B-51`).** When `seqinfo.ini` states `seqLength`, `mot_runner.cpp` iterates
   `1..seqLength` and calls `adapter.update({}, dt)` on frames absent from `det.txt` so custom
   benchmarks with quiet intervals age lost tracks identically to live video.

## End-to-end user workflows

### Workflow A: Create a custom benchmark with stock SushiAI

1. Place sequences under `<my_bench>/<seq>/img1/*.jpg` with `seqinfo.ini` (and `gt/gt.txt` if
   measuring accuracy), plus `<my_bench>/benchmark.json`.
2. Generate detections with SushiAI:
   ```bash
   st infer --model models/yolox_x/model.json --weights models/yolox_x/mot17x.sushi \
       --source <my_bench>/<seq> --emit-det <my_bench>/<seq>/det/det.txt --headless
   ```
3. Run accuracy and latency comparisons across built-in and custom trackers:
   ```bash
   st eval --data <my_bench> --compare --export results/my_bench
   st bench --data <my_bench> --cores 1 --compare
   ```

### Workflow B: Validate trackers on detections from Darknet, Ultralytics or YOLOX

1. Run the external detector on the sequence and write MOTChallenge rows
   (`frame,-1,x,y,w,h,score,class,-1,-1`) into `<my_bench>/<seq>/det/det.txt`, using the user's own
   script or the reference Python/C++ port recipe.
2. Visually inspect tracks with the stock visualizer and zero GPU:
   ```bash
   st infer --detector mot-file --detections <my_bench>/<seq>/det/det.txt \
       --source <my_bench>/<seq> --tracker sushitrack
   ```
3. Score and time the exact same detections:
   ```bash
   st eval --data <my_bench> --compare
   st bench --data <my_bench> --cores 1 --compare
   ```

### Workflow C: Validate an external tracker against SushiTrack, ByteTrack and OC-SORT

- **In-process C/C++ tracker (accuracy + pinned-core latency):** Build a shared library exporting
  `sushitrack_tracker_plugin_v1` and pass `--tracker-plugin ./my_tracker.so` to `st infer`,
  `st eval --compare` and `st bench --cores 1 --compare`.
- **Any-language tracker (accuracy only):** Run the tracker externally over `<seq>/det/det.txt`,
  write `<seq>/pred/<my_tracker>/<seq>.txt`, and score side by side with:
  ```bash
  st eval --data <my_bench> --eval-only --tracker sushitrack --tracker bytetrack \
      --tracker ocsort --tracker <my_tracker> --compare
  ```

## Unified profiling with SushiAI (`PROFILING` reconciliation)

Because `SushiProfiler` is linked as a shared library (`SushiProfiler::SushiProfiler`), one process
holds one collector. When `sushitrack_infer` opens a session through `ProfileFrameSink` (`--profile
<dir>`) and marks `sushitrack.frame` around each frame:

- Frame decode (`OpenCvVideoSource` / `ImageSequenceSource`) records under a `Frame` zone.
- `SushiAIDetector` and `SushiAIFeatureExtractor` run in-process through `sushiai_vision_c`, so
  SushiAI's `SA_ZONE` sites (`copy/input`, `device/run`, `eval/decode`, `eval/nms`) land inside the
  exact same `sushitrack.frame` period.
- `TrackerAdapter::update` records SushiTrack's existing stage zones (`update`, `predict`,
  `match_high`, `match_low`, `solve`, `finalize`).

One `.sprec.json` file records decode, detection, ReID, and tracking together without Python
instrumentation. `docs/design/PROFILING/README.md` phase 8 and backlog items `B-27` and `B-28` stay
scoped to `bindings/python/sushitrack.py` and the optional Python port.
