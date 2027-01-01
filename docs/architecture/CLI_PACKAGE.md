# The `st` package

**Describes:** `cli/sushitrack_cli`

The CLI lives in `cli/` as the package `sushitrack-cli`. Its commands are in the
[command line reference](../reference/CLI.md).

| File | Purpose |
|---|---|
| `cli/pyproject.toml` | Package metadata; installed with pipx, provides the `st` and `sushitrack` entry points |
| `cli/sushitrack_cli/cli.py` | Builds the Typer application by calling each row of `commands.REGISTRATIONS`, and the two entry functions |
| `cli/sushitrack_cli/commands/` | One module per command word, except `records.py` for `backlog`, `design` and `map`, each with a `register(app)`: it declares the arguments, the help panel and the examples, and hands over to a service. `build`, `run`, `bench` and `check` are declared through `sushicore.command_surface`. `declaration.py` holds what the modules share |
| `cli/sushitrack_cli/aliases.py` | The old command spellings `st` still answers to, each with its last day |
| `cli/sushitrack_cli/errors.py` | The failures `st` prints as one line with exit code 1 |
| `cli/sushitrack_cli/config.py` | Layered TOML config, `ST_*` overrides, project-root and path resolution via `sushicore.module_config` |
| `cli/sushitrack_cli/console.py` | `sushicore`'s console, theme and icon set, wired in lazily |
| `cli/sushitrack_cli/env.py` | vcvars discovery and build-environment snapshotting on Windows |
| `cli/sushitrack_cli/library_packages.py` | The Sushi libraries `st` links as built packages: the request, the compiler arguments and the run-time folders |
| `cli/sushitrack_cli/opencv_location.py` | The folders that may hold OpenCV, in the order they are searched |
| `cli/sushitrack_cli/build_trees.py` | The name of the build tree of each compiler, build type, sanitizer and `--inference` |
| `cli/sushitrack_cli/third_party_arguments.py` | Where CMake looks for GoogleTest and OpenCV: the vcpkg tree of `st setup` on Windows, and the OpenCV of an `--inference` build |
| `cli/sushitrack_cli/process.py` | The `sushicore` process runner every service shares |
| `cli/sushitrack_cli/workspace.py` | The `Workspace` each service acts through: the console, the runner, the capturer and the environment; `st` passes none, so the real ones apply |
| `cli/sushitrack_cli/__main__.py` | Entry for `python -m sushitrack_cli` |
| `cli/sushitrack_cli/services/` | build, tests (ctest and the pytest suite), label (`st eval`, `st clean --predictions`), infer with its setup, OpenCV install and model store (`st model`), evaluate (TrackEval), deploy (`st package`), docker, diag, artifacts, checks (`st doctor`), conformance (`st check`), runner, bench with its affinity adapters and machine description |
| `cli/sushitrack_cli/templates/` | The example sources and READMEs `st package` writes into a package |
| `cli/config.toml` | Tracked CLI defaults (`cli`, `paths`, `build`, `docker`, `test`, `tool` sections) |
| `cli/tests/` | The pytest suite for the CLI, mirroring `cli/sushitrack_cli/`; `st test --cli` runs it, with no build |
| `cli/sushistack.deps.toml` | SushiStack dependency fragment: the SushiLog pin and GoogleTest, the only port SushiTrack does not vendor |

`.config/docker/Dockerfile`: CUDA 12.1 devel base, installs `build-essential`, `cmake`, `git`, `python3`, `python3-pip`, `libgtest-dev`, `libgl1-mesa-glx`, `libglib2.0-0`, then pip-installs the pinned wheel set, copies the project, and installs the CLI with `pip3 install`, which puts `st` on `PATH`.

## Decisions the sources cite

### The root marker

`PROFILE` in `cli/sushitrack_cli/config.py` describes SushiTrack to the shared `sushicore`
machinery. Its root marker is the C API header, `include/SushiTrack/c_api/sushitrack_c.h`. A bare
`CMakeLists.txt` exists in any enclosing checkout, but this path only ever sits at the SushiTrack
root.

### Environment overrides

`ENV_OVERRIDES` in `cli/sushitrack_cli/config.py` maps a config field to the environment variable
that overrides it. The table is sectioned, not flat.
`sushicore.profile.ModuleProfile.env_overrides()` assumes one `ToolSettings` field per override, so
the table stays local to `config.py` and is not derived from the shared profile.

### The library packages

`st build` links SushiLog, and any library its fragment adds, as a built package and never
compiles it. Each build asks `cfg.tool.sushi_packages` for the packages of its closure, with the
compiler `ToolSettings.resolved_compiler` finds and the build type of the command, builds a
missing one through the library's own CLI, and prints one `reused` or `built` line per library.
The configure passes `-D<Package>_DIR` for each package and no `-D<NAME>_DIR`. The packages take the
build type sushicore's `package_build_type` names: release for Debug, Release and MinSizeRel;
RelWithDebInfo links its own kind.

The packages are built with the compiler of the tree, so `st` passes `-DCMAKE_CXX_COMPILER` and
`-DCMAKE_C_COMPILER` to every configure, and both are in the configure stamp. `SUSHISTACK_CXX`
outranks the configured `cxx`.

`build` writes the run-time folders of the packages to `.sushitrack_package_dirs.json` in its
tree. `env.load_build_env` reads the file and puts the folders first on `PATH` (Windows) or
`LD_LIBRARY_PATH` (Linux), so every command that runs the tree starts a program with the folders
the build linked.

### The lazy console

`cli/sushitrack_cli/console.py` is a thin wrapper around `sushicore`. The theme, icon and renderer
logic and the `[cli]` config schema live there, shared with every other Sushi CLI; sushicore's
README says how to change the colours.

`sushicore.cli_console.LazyConsole` builds the console on first use. Constructing it needs this
repository's `cli/` directory, and locating that fails outside a checkout: `config_dir()` calls
`find_project_root()`, which raises `SystemExit`. `cli.py` imports `console` transitively, so a
console built at import time would stop every `st` invocation outside a checkout, `st --help`
included. The module assigns `__getattr__` (PEP 562) instead: attributes resolve on first access,
so importing it never touches the filesystem or the project layout.

The lifecycle lives in `LazyConsole`. `console.is_built()` and `console.config_sources()` expose
whether it has built and which files it layers, and `cli/tests/test_console.py` pins that this CLI is
wired to it through them.
