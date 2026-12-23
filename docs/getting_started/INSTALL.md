# Installing

**Describes:** `cli/pyproject.toml`, `cli/sushistack.deps.toml`, `cli/sushistack.inference.deps.toml`, `sushi-module.toml`

SushiTrack takes the boxes your detector finds in each frame of a video and gives every object an
ID that stays with it from frame to frame. It's a C++17 library with a Python binding.

You need:

- Git and Python 3.11
- CMake 3.22 or newer
- a C++17 compiler: MSVC 19.20+, GCC 9+ or Clang 10+

Eigen is already in the repository. GoogleTest and Ninja come with the
[conda environment](#conda-environment), or from your system. On Windows `st setup` installs
GoogleTest through vcpkg, and `st build` looks there first.

## Standalone

```bash
git clone https://github.com/SushiSystems/SushiTrack.git
cd SushiTrack
git submodule update --init
pipx install cli/                 # or: pip install -e cli
st setup
st build
st test
```

That installs `st`, the command you'll use for everything here, along with `sushicore` from PyPI at
the version `cli/pyproject.toml` pins. `st --help` shows the rest.

`st setup` downloads SushiLog and SushiProfiler, the two Sushi libraries SushiTrack builds against.
That's all the tracker needs. If you're working on one of them locally, keep your checkout next to
this one or point `SUSHILOG_DIR` or `SUSHIPROFILER_DIR` at it.

## Running it on a video

Detection runs on SushiAI, and reading a video and drawing the window take OpenCV. One flag gets
both:

```bash
st setup --inference                 # SushiAI and OpenCV
st build --inference -t release      # builds SushiAI too, and links it
```

`--inference` fetches the SushiAI release `cli/sushistack.inference.deps.toml` pins, installs the
CLIs that build it with `pipx`, and provisions its compiler. On Windows it takes OpenCV from
conda-forge, so you need conda on the path; on Linux install `libopencv-dev` first. The first build
compiles SushiRuntime, SushiBLAS and SushiAI and takes a while. Later builds reuse them.

If you already have a SushiAI checkout, keep it next to this one or point `SUSHIAI_DIR` at it and
that's the one that gets built. [Inference pipeline](../guides/INFERENCE.md) takes it from there.

Compiler flags, symbol visibility and where the binaries end up are on the
[build system page](../architecture/BUILD_SYSTEM.md).

## With SushiHub

If you already use SushiHub, let it do the cloning:

```bash
hub add sushitrack            # clone it into the workspace
hub install-cli sushitrack    # put st on the path
hub link sushitrack <path>    # adopt a checkout you already have, instead of hub add
```

A checkout you made by hand links as it is. `hub link` doesn't change anything in it.

## Conda environment

If you'll use the Python evaluator or Python open ports, this gets you Python 3.11 and the
required packages in one go:

```bash
conda env create -f .config/conda/environment.yml
conda activate sushitrack
```

The exact versions are in `.config/conda/environment.yml`.

## Docker

```bash
st container build   # builds the image from .config/docker/Dockerfile (CUDA 12.1, Ubuntu 22.04)
st container run     # docker run -it --rm --gpus all -v $(pwd):/workspace/sushitrack sushitrack bash
```

Your checkout is mounted at `/workspace/sushitrack`, so anything the container writes shows up on
your disk, and `st` works inside it. For CUDA inference you need Docker 20.10 or newer and the
NVIDIA Container Toolkit.
