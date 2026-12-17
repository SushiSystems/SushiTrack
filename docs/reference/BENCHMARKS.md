# Benchmarks

**Describes:** `applications/benchmarks/mot_engine`

## Summary

SushiTrack against the bundled ByteTrack and OC-SORT references, on the same detections and at
matched parameters, on the MOT17 and MOT20 train sets and on DanceTrack.

SushiTrack takes the least time per frame on all three data sets: ByteTrack takes 2.9 to
4.9 times as long and OC-SORT 6.0 to 10.2 times as long. It has the highest HOTA on MOT17,
on MOT20 and over all 76 sequences (45.9 % against 44.3 % for OC-SORT and 40.8 % for
ByteTrack). OC-SORT scores higher on DanceTrack and switches identity less often.

## Reproduce

```bash
st build --type release
st eval --type release --compare --export applications/benchmarks/results/2026-12-16_accuracy
st bench --cores 1 --compare
```

The raw output of the run on this page:

- Accuracy, per sequence and per data set:
  [MOT17](../../applications/benchmarks/results/2026-12-16_accuracy/mot17/mot_results.csv),
  [MOT20](../../applications/benchmarks/results/2026-12-16_accuracy/mot20/mot_results.csv),
  [DanceTrack](../../applications/benchmarks/results/2026-12-16_accuracy/dancetrack/mot_results.csv).
  A JSON file with the same scores is beside each.
- Time per frame: [first run](../../applications/benchmarks/results/2026-12-16_latency_run1.txt),
  [second run](../../applications/benchmarks/results/2026-12-16_latency_run2.txt).

## Test bed

| | |
|---|---|
| Date | 2026-12-16 |
| CPU | AMD Ryzen 5 7600X, 6 cores |
| Operating system | Windows 10 IoT Enterprise LTSC 2021, 10.0.19044 |
| Compiler | Clang 21.0.0 |
| Flags | `-O3 -DNDEBUG -std=c++17 -ffast-math -fno-finite-math-only -funroll-loops`, `SUSHITRACK_X86_ISA=baseline` (no AVX) |
| Build type | Release |
| SushiTrack | The library code of commit `160a99c` |
| ByteTrack, OC-SORT | The references in this repository, compiled in the same build |
| Configuration | `assets/sushitrack.json`, `kalman_type` 0, ReID off; no GPU |

## Method

Scores are from TrackEval, one pass per tracker over every sequence: 28 in MOT17 (seven videos,
four detection sets), 8 in MOT20, 40 in DanceTrack. A percentage in the all-sequences table is the
mean of the three data sets weighted by their number of sequences, and a count is their sum.

The timed region is the tracker's `update` call. Reading detections, writing results and starting
the program are outside it. A sample is one start of `mot_engine` over one data set, which runs the
three trackers one after another, so a change in the machine's speed reaches all three. The process
is pinned to one logical CPU. Each cell is the median of 15 samples taken after 3 warm-up samples,
with the lower and upper quartile.

The whole comparison ran twice, and the table shows the first run. Between the two runs SushiTrack's
medians moved by at most 1.6 %, and the largest move of any median was 4.4 %
(OC-SORT on MOT20).

## Results

### Time per frame

Microseconds per frame on one core, median (lower–upper quartile). Lower is better.

| Data set | SushiTrack | ByteTrack | OC-SORT |
|---|---|---|---|
| MOT17 | 12.8 (12.6–13.0) | 47.8 (46.6–48.8) | 81.5 (79.7–82.6) |
| MOT20 | 84.6 (83.6–87.0) | 412.5 (401.9–425.6) | 863.5 (829.7–907.0) |
| DanceTrack | 6.4 (6.4–6.7) | 18.5 (18.3–19.3) | 38.6 (38.2–39.0) |

### Accuracy

Higher is better for HOTA, DetA, AssA, MOTA and IDF1; lower is better for IDSW, FP and FN.

#### MOT17

| Tracker | HOTA | DetA | AssA | MOTA | IDF1 | IDSW | FP | FN |
|---|---|---|---|---|---|---|---|---|
| SushiTrack | 47.3 % | 48.2 % | 47.6 % | 55.0 % | 55.6 % | 2895 | 7089 | 185967 |
| ByteTrack | 44.7 % | 48.5 % | 42.4 % | 55.1 % | 52.5 % | 4773 | 12806 | 177427 |
| OC-SORT | 44.1 % | 46.4 % | 43.2 % | 53.0 % | 52.2 % | 2836 | 9172 | 191275 |

#### MOT20

| Tracker | HOTA | DetA | AssA | MOTA | IDF1 | IDSW | FP | FN |
|---|---|---|---|---|---|---|---|---|
| SushiTrack | 44.8 % | 43.9 % | 50.8 % | 50.6 % | 50.1 % | 2904 | 13741 | 1185193 |
| ByteTrack | 41.9 % | 42.7 % | 46.9 % | 49.9 % | 46.3 % | 3680 | 26843 | 1184486 |
| OC-SORT | 38.7 % | 39.0 % | 41.5 % | 45.1 % | 44.0 % | 2972 | 29224 | 1254585 |

#### DanceTrack

| Tracker | HOTA | DetA | AssA | MOTA | IDF1 | IDSW | FP | FN |
|---|---|---|---|---|---|---|---|---|
| SushiTrack | 45.1 % | 72.1 % | 29.6 % | 85.1 % | 46.5 % | 3571 | 7228 | 42460 |
| ByteTrack | 37.9 % | 65.2 % | 23.3 % | 82.0 % | 42.8 % | 3863 | 15913 | 43195 |
| OC-SORT | 45.6 % | 69.7 % | 31.1 % | 80.2 % | 48.5 % | 2949 | 15976 | 50485 |

#### All 76 sequences

| Tracker | HOTA | DetA | AssA | MOTA | IDF1 | IDSW | FP | FN |
|---|---|---|---|---|---|---|---|---|
| SushiTrack | 45.9 % | 60.3 % | 38.5 % | 70.4 % | 50.3 % | 9370 | 28058 | 1413620 |
| ByteTrack | 40.8 % | 56.7 % | 32.8 % | 68.7 % | 46.8 % | 12316 | 55562 | 1405108 |
| OC-SORT | 44.3 % | 57.9 % | 36.7 % | 66.5 % | 49.4 % | 8757 | 54372 | 1496345 |

### Earlier runs

The per-sequence pages of two earlier runs, on older code and an unrecorded machine, are kept as
history: [linear Kalman](BENCHMARKS_LINEAR_KALMAN.md) and [IMM](BENCHMARKS_IMM.md).

## Known gaps

- OC-SORT scores higher than SushiTrack on DanceTrack: 45.6 % against 45.1 % HOTA,
  48.5 % against 46.5 % IDF1. Cause not measured.
- OC-SORT switches identity less often: 8757 switches against 9370 over all sequences. Cause
  not measured.
- ByteTrack misses fewer boxes: 1405108 false negatives against 1413620 over all
  sequences. Cause not measured.
- The `mot_engine` of the measured commit did not call the tracker on a frame with no detections, so
  no number here includes such frames.
- The scores are those of the settings in the measured commit. `assets/sushitrack.json` has since
  changed `iou_type`, `match_thresh`, `enable_ocm` and `observation_recovery_thresh`, chosen on half
  of the videos of this page; they have no score on videos held out from that choice.
- Nothing here was measured on an ARM core or on a low-end x86 core. `st bench --cores 1` is the
  command to run there.
