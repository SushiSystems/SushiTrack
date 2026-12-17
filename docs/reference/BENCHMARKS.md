# Benchmarks

**Describes:** `applications/benchmarks/mot_engine`

## Summary

SushiTrack against the bundled ByteTrack and OC-SORT references, on the same detections and at
matched parameters, on the MOT17 and MOT20 train sets and on DanceTrack.

SushiTrack v0.2.0 takes the least time per frame on all three data sets: ByteTrack takes 3.0 to
4.5 times as long and OC-SORT 6.3 to 9.1 times as long. It has the highest HOTA and IDF1 on each
data set; over all 76 sequences its HOTA is 48.1 % against 44.3 % for OC-SORT and 40.8 % for
ByteTrack, and it switches identity least often.

SushiTrack's settings were chosen on about half of these sequences, so the tables are no result on
held-out videos. The references run at this repository's settings. On that half, the best settings
found for OC-SORT raised its HOTA from 43.5 % to 45.5 %, against 47.5 % for SushiTrack.

## Reproduce

```bash
st build --type release
st eval --type release --compare --export applications/benchmarks/results/2026-12-17_accuracy
st bench --cores 1 --compare
```

The raw output of the run on this page:

- Accuracy, per sequence and per data set:
  [MOT17](../../applications/benchmarks/results/2026-12-17_accuracy/mot17/mot_results.csv),
  [MOT20](../../applications/benchmarks/results/2026-12-17_accuracy/mot20/mot_results.csv),
  [DanceTrack](../../applications/benchmarks/results/2026-12-17_accuracy/dancetrack/mot_results.csv).
  A JSON file with the same scores is beside each.
- Time per frame: [one run](../../applications/benchmarks/results/2026-12-17_latency.txt).

## Test bed

| | |
|---|---|
| Date | 2026-12-17 |
| CPU | AMD Ryzen 5 7600X, 6 cores |
| Operating system | Windows 10 IoT Enterprise LTSC 2021, 10.0.19044 |
| Compiler | Clang 21.0.0 |
| Flags | `-O3 -DNDEBUG -std=c++17 -ffast-math -fno-finite-math-only -funroll-loops`, `SUSHITRACK_X86_ISA=baseline` (no AVX) |
| Build type | Release |
| SushiTrack | The library code of commit `1621063`, which v0.2.0 ships |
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

The comparison ran once, on a desktop in normal use.

## Results

### Time per frame

Microseconds per frame on one core, median (lower–upper quartile). Lower is better.

| Data set | SushiTrack | ByteTrack | OC-SORT |
|---|---|---|---|
| MOT17 | 12.2 (12.0–12.2) | 45.7 (45.5–46.0) | 78.7 (78.3–79.9) |
| MOT20 | 86.2 (85.7–89.0) | 392.1 (386.7–399.4) | 787.0 (777.6–836.3) |
| DanceTrack | 6.1 (6.0–6.2) | 18.4 (18.1–18.4) | 38.3 (37.4–39.4) |

### Accuracy

Higher is better for HOTA, DetA, AssA, MOTA and IDF1; lower is better for IDSW, FP and FN.

#### MOT17

| Tracker | HOTA | DetA | AssA | MOTA | IDF1 | IDSW | FP | FN |
|---|---|---|---|---|---|---|---|---|
| SushiTrack | 47.8 % | 48.9 % | 47.9 % | 56.0 % | 56.5 % | 2274 | 10820 | 179027 |
| ByteTrack | 44.7 % | 48.5 % | 42.4 % | 55.1 % | 52.5 % | 4773 | 12806 | 177427 |
| OC-SORT | 44.1 % | 46.4 % | 43.2 % | 53.0 % | 52.2 % | 2836 | 9172 | 191275 |

#### MOT20

| Tracker | HOTA | DetA | AssA | MOTA | IDF1 | IDSW | FP | FN |
|---|---|---|---|---|---|---|---|---|
| SushiTrack | 44.8 % | 43.9 % | 50.7 % | 50.7 % | 50.1 % | 2760 | 23072 | 1176863 |
| ByteTrack | 41.9 % | 42.7 % | 46.9 % | 49.9 % | 46.3 % | 3680 | 26843 | 1184486 |
| OC-SORT | 38.7 % | 39.0 % | 41.5 % | 45.1 % | 44.0 % | 2972 | 29224 | 1254585 |

#### DanceTrack

| Tracker | HOTA | DetA | AssA | MOTA | IDF1 | IDSW | FP | FN |
|---|---|---|---|---|---|---|---|---|
| SushiTrack | 48.9 % | 72.1 % | 34.9 % | 85.5 % | 53.2 % | 2640 | 10119 | 38700 |
| ByteTrack | 37.9 % | 65.2 % | 23.3 % | 82.0 % | 42.8 % | 3863 | 15913 | 43198 |
| OC-SORT | 45.6 % | 69.7 % | 31.1 % | 80.2 % | 48.5 % | 2949 | 15974 | 50502 |

#### All 76 sequences

| Tracker | HOTA | DetA | AssA | MOTA | IDF1 | IDSW | FP | FN |
|---|---|---|---|---|---|---|---|---|
| SushiTrack | 48.1 % | 60.6 % | 41.4 % | 71.0 % | 54.1 % | 7674 | 44011 | 1394590 |
| ByteTrack | 40.8 % | 56.7 % | 32.8 % | 68.7 % | 46.8 % | 12316 | 55562 | 1405111 |
| OC-SORT | 44.3 % | 57.9 % | 36.7 % | 66.4 % | 49.4 % | 8757 | 54370 | 1496362 |

### Earlier runs

The raw output behind v0.1.0, measured on 2026-12-16 on the same machine:
[MOT17](../../applications/benchmarks/results/2026-12-16_accuracy/mot17/mot_results.csv),
[MOT20](../../applications/benchmarks/results/2026-12-16_accuracy/mot20/mot_results.csv),
[DanceTrack](../../applications/benchmarks/results/2026-12-16_accuracy/dancetrack/mot_results.csv) and
the time per frame of the [first](../../applications/benchmarks/results/2026-12-16_latency_run1.txt)
and [second](../../applications/benchmarks/results/2026-12-16_latency_run2.txt) run. SushiTrack had a
HOTA of 45.9 % over all sequences and took 12.8, 84.6 and 6.4 µs per frame.

The per-sequence pages of two earlier runs, on older code and an unrecorded machine, are kept as
history: [linear Kalman](BENCHMARKS_LINEAR_KALMAN.md) and [IMM](BENCHMARKS_IMM.md).

## Known gaps

- The settings have no score on videos held out from the choice of them.
- SushiTrack reports more false boxes than v0.1.0: 44011 false positives against 28058 over all
  sequences, for 19030 fewer misses. Both references report more: 54370 for OC-SORT and 55562 for
  ByteTrack.
- The DanceTrack detections are not from the detector the DanceTrack papers use, so these scores do
  not compare with published ones.
- Nothing here was measured on an ARM core or on a low-end x86 core. `st bench --cores 1` is the
  command to run there.
