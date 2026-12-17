# Frequently asked questions

**Describes:** `include/SushiTrack/c_api/sushitrack_c.h`, `bindings/python/sushitrack.py`

This page answers the questions a developer meeting SushiTrack for the first time tends to ask:
what it is, what it needs, how to build and call it, where it runs, what it leaves to the caller
and how it is licensed. Each answer links to the manual page that holds the detail.

## What is SushiTrack?

SushiTrack is a multi-object tracking library in C++17. It takes the detections of one frame and
returns tracks with stable identities. A detection is a box with a top-left origin, a score and a
label: `(x, y, width, height, score, label)`.

The pipeline follows the ByteTrack two-stage association: detections at or above `track_thresh`
are matched first, then the tracks left over try the low-score detections. Appearance ReID,
Mahalanobis gating, the NSA and IMM motion estimators, observation-centric momentum and
observation-centric re-update are optional and off in the compiled defaults. The
[architecture overview](../architecture/OVERVIEW.md) describes each stage.

The repository also holds a Python binding and stdlib open-port package (`bindings/python/`), the
`st` developer CLI, a MOTChallenge and custom-dataset benchmark engine and a C++ video inference
pipeline (`sushitrack_infer`) backed by `SushiAI` and open detector/tracker plugin ports.

## What do I need to build SushiTrack?

A C++17 compiler, CMake 3.22 or later, Ninja, GoogleTest and Python 3.11. `.config/conda/environment.yml`
defines a conda environment that installs Python, CMake, Ninja, GoogleTest and the Python
packages the evaluator and the inference pipeline use:

```bash
conda env create -f .config/conda/environment.yml
conda activate sushitrack
```

Eigen and TrackEval are git submodules, so run `git submodule update --init` after
cloning. Docker is optional; CUDA inference in the container needs Engine 20.10 or later with the
NVIDIA Container Toolkit. [Installing](../getting_started/INSTALL.md) lists every version.

## How do I install the `st` command?

`st` is the developer CLI of this repository, also installed as `sushitrack`. It is a Python
package in `cli/`, installed with pipx:

```bash
pipx install cli/
```

`cli/pyproject.toml` names the `sushicore` version, and pip resolves it from PyPI. The conda
environment and the Docker image name none; see [Installing](../getting_started/INSTALL.md#standalone).

`st --help` lists every command and `st --version` prints the installed version of
`sushitrack-cli`.

## How do I build and test SushiTrack?

```bash
st build
st test
```

`st build` configures and compiles the library and every test target; `st build --no-test`
compiles the library only, and `st build --inference` also builds `sushitrack_infer` with
`SushiAI::vision_c` and OpenCV. The build type is `debug` unless `--type` names `release`,
`relwithdebinfo` or `minsizerel`, and each type builds in its own tree. The library lands at
`build/default-<type>/bin/sushitrack.{dll,so}`.

`st test` runs the small and medium tests together. `st test --label small` runs one size. [Building](../getting_started/BUILD.md) holds
the CMake options and the [command line reference](../reference/CLI.md) holds every flag.

## How do I use SushiTrack from Python?

After `st build`, put `bindings/python` on `PYTHONPATH`. The module finds the library under
`build/` by itself.

```python
from sushitrack import Tracker

tracker = Tracker(config="auto")              # reads sushitrack.json
tracks = tracker.update([(100.0, 100.0, 50.0, 80.0, 0.9, 0)], dt=1.0 / 30.0)
for t in tracks:
    print(t.track_id, t.x, t.y, t.width, t.height)
tracker.close()
```

Source: not compiled

`bindings/python/sushitrack.py` is a `ctypes` binding with no dependency outside the standard
library. For a project outside this repository, `st package python` assembles `package/`
with the binding and the native library side by side; copy its `sushitrack/` directory into your
source tree. The [binding README](../../bindings/python/README.md) lists the constructor arguments
and the order in which the module looks for the library, and
[Deploy packages](DEPLOY_PACKAGES.md) shows the package layout.

## How do I use SushiTrack from a C or C++ project?

Through the C API in `include/SushiTrack/c_api/sushitrack_c.h`, linked against the compiled `sushitrack`
shared library. The header includes `SushiTrack/c_api/sushitrack_export.hpp`, which holds preprocessor
macros only, and nothing else from the library, so a C consumer needs no Eigen and no C++ header.
Fill a `sushitrack_params_t` with `sushitrack_get_default_params`, create the tracker with
`sushitrack_create_ex`, and call `sushitrack_update` once per frame with an array of
`sushitrack_object_t`; it returns a `sushitrack_status_t` and writes the number of
`sushitrack_track_t` records through its last argument. The
[C API reference](../reference/C_API.md) has the status codes and the track fields.

`st package cpp` assembles `package/` with the headers, the library, a default
`sushitrack.json` and `example/example.c` with its `CMakeLists.txt`. Add `package/include` to the
include path and link against `package/lib/sushitrack.lib` on Windows or
`package/lib/libsushitrack.so` on Linux. [Deploy packages](DEPLOY_PACKAGES.md) covers how the
runtime library is found at load time.

## Which platforms and compilers does SushiTrack support?

SushiTrack builds on Windows and Linux. The compilers listed are MSVC 19.20 or later, GCC 9 or
later and Clang 10 or later. The library is built as a shared library with hidden-by-default
symbol visibility on every platform; only functions carrying `SUSHITRACK_API` are exported.

A deploy package is platform-specific: `st package` copies the artefacts of the operating
system it runs on, a `.dll` and `.lib` on Windows or a `.so` on Linux. There is no
cross-compilation, so shipping both platforms means running the deploy once on each.

`st container build` builds an image from `.config/docker/Dockerfile` on a CUDA 12.1, Ubuntu 22.04 base, and
`st container run` starts it with the repository mounted at `/workspace/sushitrack`. See
[Installing](../getting_started/INSTALL.md#docker).

## How do I change the tracker's parameters?

Edit `sushitrack.json`. The library parses the file itself, so a compiled build is retuned with no
recompilation. It looks for the file in the `SUSHITRACK_CONFIG` environment variable first, then
searches upward from the working directory for `sushitrack.json`. A key absent from the file keeps
its compiled default.

The shipped `sushitrack.json` enables the tentative lifecycle, observation-centric re-update and
the recovery of lost tracks at their last observed box, and compares boxes with HMIoU. A caller
that fills `sushitrack_params_t` in code and passes it to the create call bypasses the file and
gets the compiled defaults: those three off, and DIoU. In Python, `Tracker(config="auto")` resolves
the file through the library, and keyword overrides win over the file.
[Configuration](../reference/CONFIGURATION.md) lists every parameter with its default.

## How does SushiTrack compare with ByteTrack and OC-SORT?

Measured on v0.2.0, it takes the least time per frame of the three on MOT17, MOT20 and DanceTrack
and has the highest HOTA on each. Its settings were chosen on about half of those sequences, so the
scores are no held-out result.
[Benchmarks](../reference/BENCHMARKS.md) has the tables, the machine and the raw output.

`st eval --compare` scores all three trackers side by side and `st bench --compare` times them; see
the [evaluation pipeline](EVALUATION.md) and the [command line reference](../reference/CLI.md#st-bench).

## How does SushiTrack relate to the other Sushi Systems parts?

The `st` CLI is built on `sushicore`, the Sushi Systems package that gives every Sushi CLI (`sr`,
`se`, `sa`, `sb`, `sd`, `hub`) its console, configuration layering and build driver. `st setup`,
`st doctor`, `st link` and `st unlink` come from `sushicore` and behave the same in each of them.

Inside a SushiStack workspace, `hub add sushitrack` installs the CLI, and `st link` and
`st unlink` register a checkout in a workspace or remove it. `cli/sushistack.deps.toml` is the
SushiStack dependency fragment; it names GoogleTest, the only port SushiTrack does not vendor.
`st setup` provisions what that fragment lists.

The library itself links Eigen and JSON for Modern C++. The Python binding depends on the compiled
library and on nothing else in the repository.

## What does SushiTrack not do?

The manual states these limits:

- It does not compute appearance embeddings. With `enable_reid=1`, each detection carries an
  external embedding as a seventh tuple element.
- It associates across all detections regardless of `label`. Partition the detections before
  `update` if you need per-class tracking.
- A single tracker instance is not designed for concurrent `update` calls. Construct one instance
  per stream.
- The C API does not report which input detection produced each track.
- It does not bundle third-party detector weights or Python deep-learning runtimes. Stock video
  inference uses `SushiAI` (`st model add` + `st infer`); external frameworks connect through the
  MOT-file, C plugin or stdlib Python `Protocol` ports in [Inference pipeline](INFERENCE.md) and
  [Ultralytics integration](ULTRALYTICS_INTEGRATION.md).
- No built Docker image is published.

Contributions from outside Sushi Systems are not accepted yet. Recorded defects are in
[Known issues](../backlog/README.md).

## How is SushiTrack licensed?

SushiTrack is open source under the Apache License 2.0, and [`LICENSE`](../../LICENSE) is the
binding text. Any use is allowed, commercial use included, as long as the licence and the notices
travel with the code.

Third-party code keeps its own licence, listed in [`NOTICE.md`](../../NOTICE.md). The MOT17,
MOT20 and DanceTrack sequences are not in the repository; each machine downloads them, under their
own licences, as the [Data layout](../reference/DATA_LAYOUT.md) describes.
