# Frequently asked questions

**Describes:** `include/SushiTrack/c_api/sushitrack_c.h`, `bindings/python/sushitrack.py`

Short answers for a developer meeting SushiTrack for the first time. Each one links to the page
that holds the detail.

## What is SushiTrack?

SushiTrack is a multi-object tracking library in C++17 with a C API and a Python binding. You give
it the boxes your detector found in one frame, each as `(x, y, width, height, score, label)`, and it
returns tracks whose IDs stay the same from frame to frame. It does not compute appearance
embeddings, and it matches across labels, so split detections by class first if you need per-class
tracking. The [architecture overview](../architecture/OVERVIEW.md) explains the pipeline.

## What do I need to build it?

Windows or Linux, Git, Python 3.11 or later, CMake 3.29 or later and a C++17 compiler: MSVC 19.20+,
GCC 9+ or Clang 10+. Ninja and GoogleTest come from the conda environment in
`.config/conda/environment.yml` or from your system. On Windows `st setup` installs GoogleTest
through vcpkg. [Installing](../getting_started/INSTALL.md) has the full steps, Docker included.

## How do I get it and build it?

```bash
git clone https://github.com/SushiSystems/SushiTrack.git
cd SushiTrack
git submodule update --init
pipx install cli/
st setup
st build
```

`st` is the command line tool for this repository. `st test` then runs the small and medium tests,
and `st --help` lists every command. See [Building](../getting_started/BUILD.md), the
[command line reference](../reference/CLI.md) and [Test suites](TESTING.md).

## How do I use it from Python?

After `st build`, put `bindings/python` on `PYTHONPATH`; the module finds the library under
`build/`.

```python
from sushitrack import Tracker

with Tracker(config="auto") as tracker:
    for t in tracker.update([(100.0, 100.0, 50.0, 80.0, 0.9, 0)], dt=1.0 / 30.0):
        print(t.track_id, t.x, t.y, t.width, t.height)
```

Source: not compiled

Use one tracker per video stream. For your own project, `st package python` puts the binding and
the library together; see [Deploy packages](DEPLOY_PACKAGES.md) and the
[binding README](../../bindings/python/README.md).

## How do I use it from a C or C++ project?

Include `SushiTrack/c_api/sushitrack_c.h` and link the `sushitrack` shared library. The header needs
no Eigen and no C++ header. Create a tracker with `sushitrack_create_ex`, then call
`sushitrack_update` once per frame. `st package cpp` assembles the headers, the library, a default
config and a working example under `package/`. See the [C API reference](../reference/C_API.md) and
[Deploy packages](DEPLOY_PACKAGES.md).

## How do I run it on a video?

Detection runs on SushiAI and video handling uses OpenCV; the `--inference` flag brings in both.
Start from a YOLOX checkpoint; an Ultralytics `.pt` and a Darknet `.cfg` with its `.weights` work too:

```bash
st setup --inference
st build --inference -t release
st model add yolox-x <checkpoint.pth>
st infer --model yolox-x --source <video> -t release
```

[Inference pipeline](INFERENCE.md) also covers other detectors, and
[Ultralytics integration](ULTRALYTICS_INTEGRATION.md) covers `model.track()`. To score trackers,
see the [evaluation pipeline](EVALUATION.md) and [Benchmarks](../reference/BENCHMARKS.md).

## How do I change the tracker's settings?

Edit a `sushitrack.json`; the library reads it at run time, so nothing is recompiled. It takes the
file named by `SUSHITRACK_CONFIG`, or else searches upward from the working directory. The
repository's copy is `assets/sushitrack.json`, which that search does not reach, so set the
variable when you run your own script. Parameters passed to the create call in code bypass the
file. [Configuration](../reference/CONFIGURATION.md) lists every parameter.

## How does it relate to the other Sushi Systems parts?

The library uses SushiLog for logging and SushiProfiler for profiling; `st setup` fetches both.
Only the video program needs SushiAI. The `st` tool is built on `sushicore`, the base of the Sushi
command line tools. With SushiHub, `hub add sushitrack` clones the repository and
installs `st`, and `hub link sushitrack <path>` adopts a checkout you already have. See [Installing](../getting_started/INSTALL.md#with-sushihub).

## What licence is it under?

Apache License 2.0, so commercial use is allowed. [`LICENSE`](../../LICENSE) is the binding text.
Third-party code keeps its own licence, listed in [`NOTICE.md`](../../NOTICE.md). Benchmark data
sets are not part of the repository and carry their own licences; see
[Data layout](../reference/DATA_LAYOUT.md).

## Where do I report a problem?

Check [Known issues](../backlog/README.md) and the [changelog](../reference/CHANGELOG.md) first. If
your problem is not there, open an issue on
[GitHub](https://github.com/SushiSystems/SushiTrack/issues) with your platform, compiler, the
command you ran and its output.
