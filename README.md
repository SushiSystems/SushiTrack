# SushiTrack

SushiTrack is a multi-object tracking library in C++17 for people who turn per-frame detections
into tracks with stable identities. It uses the ByteTrack two-stage association with optional
ReID, Mahalanobis gating, an IMM motion estimator and observation-centric momentum, and it is used
through a C API (`include/SushiTrack/c_api/sushitrack_c.h`) or the Python binding in
`bindings/python/`.

After `st build`, with `bindings/python` on `PYTHONPATH`:

```python
from sushitrack import Tracker

tracker = Tracker(config="auto")              # reads sushitrack.json
tracks = tracker.update([(100.0, 100.0, 50.0, 80.0, 0.9, 0)], dt=1.0 / 30.0)
for t in tracks:
    print(t.track_id, t.x, t.y, t.width, t.height)
tracker.close()
```

Source: not compiled

A detection is `(x, y, width, height, score, label)` with a top-left origin. The C API takes
the same data as `sushitrack_object_t`; see [docs/reference/C_API.md](docs/reference/C_API.md).

## Build

The build needs a C++17 compiler, CMake, Ninja, GoogleTest, Python 3.11, and the SushiLog and
SushiProfiler packages that `st setup` fetches;
[docs/getting_started/INSTALL.md](docs/getting_started/INSTALL.md) lists the versions. Eigen and
TrackEval are git submodules.

### Standalone

```bash
git submodule update --init
pipx install cli/
st setup
st build
st test
```

### With SushiHub

`hub add sushitrack` and `hub install-cli sushitrack`, or `hub link sushitrack <path>` for a
checkout you already have.

## Status

The library, its C API, the Python binding, the test suites and the MOT17, MOT20 and DanceTrack
benchmarks under `applications/benchmarks/` build and run on Windows and Linux; CI builds and
tests both, and runs the small tests under ASan and UBSan. The benchmark sequences are not in git; [the data layout](docs/reference/DATA_LAYOUT.md)
names their sources.
`st backlog list` prints the open work and defects.

## Benchmarks

Against the bundled ByteTrack and OC-SORT at matched parameters, measured on v0.2.0 on 2026-12-17.
Scores are over the MOT17 and MOT20 train sets and DanceTrack. Time is the median `update()` per frame on one
core of a Ryzen 5 7600X, in a release build without AVX.

| Tracker | HOTA | IDF1 | IDSW | MOT17, µs/frame | MOT20, µs/frame | DanceTrack, µs/frame |
| --- | --- | --- | --- | --- | --- | --- |
| SushiTrack | 48.1 % | 54.1 % | 7674 | 12.2 | 86.2 | 6.1 |
| ByteTrack | 40.8 % | 46.8 % | 12316 | 45.7 | 392.1 | 18.4 |
| OC-SORT | 44.3 % | 49.4 % | 8757 | 78.7 | 787.0 | 38.3 |

SushiTrack's settings were chosen on about half of these sequences, so this is no held-out result.
[Benchmarks](docs/reference/BENCHMARKS.md) holds each data set, the spread and the raw output.

## Documentation

[docs/README.md](docs/README.md) is the index of the manual: installing, building, the
architecture, the command line, the configuration parameters and the recorded benchmarks.
Contributors start at [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md).

## Licence

SushiTrack is open source under the Apache License 2.0; [LICENSE](LICENSE) is the binding text. Third-party code keeps
its own licence, listed in [NOTICE.md](NOTICE.md).
