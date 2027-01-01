# Command line reference

**Describes:** `cli/sushitrack_cli/commands`

`st` uses the command words the other Sushi CLIs use (`se`, `sr`, `sb`), in the same panels and
with the same flags: `--type, -t` picks the build type wherever a build tree is read, `--no-build`
skips the build a command would start with, and everything after a bare `--` goes to the program
being run. `eval`, `infer` and `model` are the words only a tracker has.

| Panel | Command | Purpose |
|---|---|---|
| Build | `st build` | Configure when needed, then build |
| | `st test` | Run the tests by size label |
| | `st check` | Run the repository's checkers |
| | `st clean` | List the build trees, and remove them and `package/` only with `--yes` |
| | `st package {cpp,python}` | Build, then assemble `package/` for a consumer |
| | `st docs bundle --release X.Y.Z` | Pack the published manual pages into the documentation bundle |
| Run | `st run [name]` | Build, then run a program, by name or from a picker |
| | `st bench` | Build, then time the tracker per frame on this machine |
| Tracking | `st eval` | MOT benchmarks scored with TrackEval metrics |
| | `st infer` | C++ video inference pipeline driven by `SushiAI`, MOT files or detector plugins |
| | `st model add` / `st model list` | Convert a detector checkpoint and store it by name / list the names |
| Environment | `st setup` / `st doctor` | Provision the dependencies / report readiness to build |
| | `st link` / `st unlink` | Register or remove this checkout in a SushiStack workspace |
| | `st config` / `st env` | Resolved configuration / environment the build runs under |
| | `st where` | Resolved project directories |
| | `st status` | What is built, what is missing, which data sets are present |
| | `st container build` / `st container run` | Image build / bind-mounted container |
| Records | `st backlog` / `st design` | The backlog in `docs/backlog/` / the design topics in `docs/design/` |
| Records | `st map` | The map of the repository's modules and who depends on whom |

Configuration is layered: built-in defaults → `cli/config.toml` → `cli/config.local.toml`
→ `ST_*` environment variables (`ST_BUILD_TYPE`, `ST_GENERATOR`,
`ST_CMAKE`, `ST_DOCKER_IMAGE`, `ST_TRACKER`, …). `st config`
prints which layer each value came from.

## `st build`

| Flag | Effect |
|---|---|
| `--type, -t <type>` | `debug` / `relwithdebinfo` / `minsizerel` / `release`; default: the configured build type, which is `debug`. Each type builds in `build/<compiler>-<type>` |
| `--sanitize {address,thread}` | Build SushiTrack's own targets with ASan and UBSan, or with TSan, in a tree of its own; GCC or Clang only |
| `--define, -D VAR=VALUE` | Extra `-D` option forwarded to cmake (repeatable) |
| `--jobs, -j <n>` | Parallel build jobs |
| `--no-test` | Build without the test programs |
| `--inference` | Enable `SUSHITRACK_BUILD_INFERENCE=ON` and build `sushitrack_infer` with `SushiAI::vision_c` and OpenCV, in `build/<compiler>-<type>-inference`. A plain tree configured with it on is refused until `st clean --type <type> --yes` removes it |
| `--report, -r` | Print the time and peak memory per kind of edge and write `build_report.json` into the tree |

```bash
st build                                  # the configured type, debug unless set
st build --type release
st build -D SUSHITRACK_X86_ISA=avx2       # an x86 build for Haswell or later
st build --sanitize address
```

## `st test`

Runs the tests through CTest, selected by size label. Every GoogleTest suite opens with its size,
`Small_`, `Medium_` or `Large_`, and the build registers it under that label, so a new test file
is picked up with no CLI change. [Test suites](../guides/TESTING.md) says what each size may use.

| Flag | Effect |
|---|---|
| `--label, -l <label>` | `small`, `medium`, `large` or `quarantined`; repeatable. Default: `small` and `medium`. Quarantined tests run only when named |
| `--filter, -f <regex>` | `ctest -R` over the shard names, `<program>.<size>_shard_<i>of<N>` |
| `--repeat, -r <n>` | `ctest --repeat until-fail:<n>`: re-run each test until it fails; flaky-test hunting |
| `--jobs, -j <n>` | Run up to N tests concurrently (`ctest --parallel`) |
| `--cli` | Run the pytest suite of the `st` package instead of CTest, with the same labels |
| `--sanitize {address,thread}` | Build with that sanitizer first, as `st build --sanitize` does |

```bash
st test                              # small and medium
st test --label small
st test --label small --sanitize address   # under ASan and UBSan
st test --label small -f 'RectTest'
st test --label medium --repeat 3
st test --label large                # needs real hardware
st test --label quarantined
st test --cli                        # the st package's own tests
```

For GTest-level knobs (shuffle, break-on-failure) run the binary directly instead:

```bash
st run sushitrack_tests -- --gtest_shuffle --gtest_break_on_failure
```

## `st check`

Runs the checkers CI runs, as `python -m sushicore.tools check .` does, and exits non-zero when
one fails.

| Flag | Effect |
|---|---|
| `--rule <name>` | Run one shared checker, named without its `check_` prefix, such as `docs_truth` |
| `--report, -r` | Print how many lines each failing checker reported, and exit 0 |

```bash
st check
st check --rule docs_truth
st check --report
```

## `st clean`

Says which build trees it would remove, with their sizes, and removes them only with `--yes`.
Without it nothing is removed and the exit code is 2, so a script that expected the trees gone
sees that they are not. `st build` takes no `--clean`: a build never removes a tree. One configured with another generator,
or for another source folder, is refused with a message that names `st clean`, because CMake cannot
change either in place.

| Flag | Effect |
|---|---|
| `--type, -t <type>` | Select the tree of this build type, repeatable. Without it and `--sanitize`, every tree is selected |
| `--sanitize <address\|thread>` | Select the trees of that sanitizer |
| `--all` | Select `build/` whole: every tree, the gate's state and the generated files |
| `--predictions` | Select the `pred/` folder of every benchmark sequence instead; a clean of the build never takes it |
| `--yes, -y` | Remove what the command listed |

A clean that no `--type` or `--sanitize` narrows also removes the assembled package directory
(`package/` by default, overridable in the `paths` section of `cli/config.toml`).

```bash
st clean                      # list every tree, remove none
st clean --yes                # remove every tree and package/
st clean --type debug --yes   # remove the plain Debug tree only
st clean --predictions --yes  # remove the pred/ folders
```

## `st package`

`st package {cpp,python}` builds the tree, then assembles `package/` from it for a C/C++ or a
Python consumer. The layouts are under [Deploy packages](../guides/DEPLOY_PACKAGES.md).

| Flag | Effect |
|---|---|
| `--type, -t <type>` | The build type to package; default: the configured build type |
| `--no-build` | Assemble from what is already built |

```bash
st package cpp --type release
st package python --type release
st package cpp --no-build
```

`st deploy` and `st build --deploy` are the old spellings, removed after 2027-03-25.

## `st docs bundle`

Packs the manual pages `docs/publish.toml` lists into `docs-bundle-<release>.tar.gz`, the
archive `docs.sushisystems.io` reads, and writes `docs-bundle-<release>.tar.gz.sha256` beside
it. The command comes from `sushicore` and behaves the same in every Sushi CLI.

| Flag | Meaning |
|---|---|
| `--release X.Y.Z` | The release the bundle is named after, three integers. Required; `v1.2.3` and `1.2.3-rc1` are refused |
| `--out DIR` | The folder the archive is written to. Default: `build/docs/bundle` under the repository root |

It prints the archive's path with its page count, then `sha256` and the digest. The bundle
records the checked-out commit, so the command needs a git checkout. SushiTrack publishes no
API reference: the bundle holds pages alone, and a bare `st docs` prints the group's help and
exits with code 2.

Every Markdown file under `getting_started/`, `guides/`, `architecture/` and `reference/` is
published. The command stops with one line and exit code 1 when a page has no level-one
heading, when `docs/README.md` does not link it, or when one of its links names a file that
does not exist.

```bash
st docs bundle --release 1.2.3
st docs bundle --release 1.2.3 --out build/site
```

## `st run`

Builds the tree, then runs an executable from it. The target is matched by exact name first, then
by substring; with no target, or with `--pick`, `st` lists the built examples, each with the
`@brief` of its source, and asks which one to run. Arguments after `--` go to the executable.

| Flag | Effect |
|---|---|
| `--type, -t <type>` | The tree to run from; default: the configured build type |
| `--no-build` | Run what is already built |
| `--pick` | Show the picker even when a target is given |
| `--all` | With `--pick`, list every program of the tree, tests and benchmarks included |

`--select, -s` is the old spelling of `--pick`, hidden, and removed after 2027-03-25.

```bash
st run
st run --pick --all
st run sushitrack_tests
st run sushitrack_tests --no-build -- --gtest_filter='Small_TrackletTest.*'
```

## `st bench`

Times the tracker's `update` on the benchmark sequences of this machine. It builds the release
tree, runs `mot_engine` three times per benchmark to warm up, then `--samples` times in turns, and
prints `<name> <value> <unit>` lines: the CPU, the build, and for each benchmark the frame-weighted
time per frame as median, quartiles (from four samples up), fastest and slowest.

| Flag | Effect |
|---|---|
| `--cores <n>` | Pin the runs to `n` logical CPUs, taken from separate cores where the machine has them. Windows and Linux. Without it the runs are not pinned |
| `--samples <n>` | Timed runs of each benchmark after the warm-up; default 15 |
| `--benchmark, -b <name>` | `mot17`, `mot20`, `dancetrack` or a folder under `applications/benchmarks/`; default: every one |
| `--data <dir>` | Custom benchmark directory holding sequence folders (and an optional `benchmark.json`) |
| `--tracker <name>` | Tracker to time (repeatable); default `sushitrack`. Built-ins: `sushitrack`, `bytetrack`, `ocsort` |
| `--tracker-plugin <path>` | Shared library exporting `tracker_plugin_v1.h` (repeatable) |
| `--compare` | Time all built-in trackers, in turns within each sample, so that a change in the machine's speed reaches all three. The lines are named `<benchmark>.<tracker>` |
| `--type, -t <type>` | The tree to time; default `release` |
| `--no-build` | Time what is already built |

```bash
st bench --cores 1
st bench --cores 1 --compare
st bench --benchmark mot20 --tracker bytetrack --no-build
```

It needs the sequences' `det/det.txt` files and no Python package beyond the CLI's own, so it
runs on a target board as it is. A run rewrites the predictions under each sequence's `pred/`.

## `st eval`

The MOT label benchmark. Not a CTest suite: it runs `mot_engine` over
det.txt-backed scenarios, reads the per-frame latency of each pair from its profile record in
`profiles/` under the build tree (the `[ PERF ]` line when a pair has none), then runs TrackEval and prints a metrics table (HOTA / DetA / AssA /
MOTA / IDF1 / IDSW / FP / FN / Lat).

| Flag | Effect |
|---|---|
| `--benchmark, -b <name>` | `mot17`, `mot20`, `dancetrack` or a folder under `applications/benchmarks/`; default: every benchmark, each run and scored on its own |
| `--data <dir>` | Custom benchmark directory holding sequence folders (and an optional `benchmark.json`) |
| `--scenario <name>` | Sequence filter (exact match or case-insensitive substring) |
| `--tracker <name>` | Tracker to run or score (repeatable); default `sushitrack`. Accepts built-ins (`sushitrack`, `bytetrack`, `ocsort`), plugin trackers or custom names under `--eval-only` |
| `--tracker-plugin <path>` | Shared library exporting `tracker_plugin_v1.h` (repeatable) |
| `--compare` | Run all three built-in trackers side-by-side |
| `--eval-only` | Skip the binary; re-score existing `pred/*.txt` files |
| `--trackeval` | Use the official `third_party/TrackEval/scripts/run_mot_challenge.py` instead of the internal runner |
| `--export <dir>` | Export TrackEval JSON/CSV to `<dir>/<benchmark>` |
| `--private` | Only private-detector sequences (declared in `benchmark.json`, or `*-YOLOX` on MOT17/MOT20) |
| `--public` | All sequences except private-detector ones |
| `--type, -t <type>` | The tree whose `mot_engine` runs; default: the configured build type |

```bash
st eval --type release               # every benchmark
st eval --benchmark mot17 --compare
st eval --scenario MOT17-04-DPM --compare
st eval --data <custom-bench-dir> --tracker sushitrack --tracker my_tracker --tracker-plugin <plugin-lib>
st eval --eval-only --export ./results
st eval --trackeval --private
```

The internal runner needs the evaluator's own dependencies (numpy, scipy,
TrackEval) from `.config/conda/environment.yml`; `--trackeval` bypasses it. A benchmark is a folder of
`applications/benchmarks/` with a `data/` folder, or any directory passed to `--data`, optionally
carrying a `benchmark.json` manifest; its sequences are the folders there that hold
`det/det.txt` and `gt/gt.txt`.

## `st infer`

Launches the C++ inference program `sushitrack_infer` (built with `st build --inference`).
Arguments after `--` are forwarded to `sushitrack_infer` untouched.

| Flag | Default | Effect |
|---|---|---|
| `--source <path>` | required | Video file path, image-sequence directory (`<seq>/img1`) or camera index |
| `--detector <name>` | `sushiai` | Detector backend (`sushiai`, `mot-file` or `plugin`) |
| `--model <name or path>` | – | A model added with `st model add`, or a `SushiAI` model `.json` (for `--detector sushiai`) |
| `--weights <path>` | – | `SushiAI` model weights `.sushi`, when `--model` is a file |
| `--detections <path>` | – | MOTChallenge `det.txt` path (for `--detector mot-file`) |
| `--detector-plugin <path>` | – | Shared library exporting `plugin_abi_v1.h` (for `--detector plugin`) |
| `--detector-config <path>` | – | JSON config file forwarded to the detector plugin |
| `--reid-plugin <path>` | – | Shared library exporting a ReID feature-extractor plugin |
| `--reid-config <path>` | – | JSON config file forwarded to the ReID plugin |
| `--tracker <name>` | `sushitrack` | Tracker selector (`sushitrack`, `bytetrack`, `ocsort` or plugin name) |
| `--tracker-plugin <path>` | – | Shared library exporting `tracker_plugin_v1.h` |
| `--tracker-config <path>` | – | Optional tracker configuration file |
| `--device {auto,gpu,cpu}` | `auto` | `SushiAI` execution device |
| `--precision {fp32,fp16}` | `fp32` | What a `SushiAI` detector computes in; refused with another detector |
| `--conf <float>` | model default | Override detection confidence threshold |
| `--nms <float>` | model default | Override NMS IoU threshold |
| `--class-agnostic-nms` | off | Suppress overlapping boxes across classes |
| `--classes <ids>` | all | Comma-separated class IDs to keep |
| `--save <path>` | – | Write annotated output video (requires OpenCV) |
| `--emit-det <path>` | – | Write detections in MOTChallenge `det.txt` format |
| `--emit-pred <path>` | – | Write tracks in MOTChallenge prediction format |
| `--profile <dir>` | – | Write a unified SushiProfiler `.sprec.json` record into `DIR` |
| `--headless` | off | Disable UI display window and video encoding |
| `--stress` | off | Headless max-throughput mode |
| `-t, --type <type>` | configured type | The tree whose `sushitrack_infer` binary runs |

```bash
st infer --detector sushiai --model <model-json> --weights <weights-sushi> --source <video-or-img1> --tracker sushitrack --classes 0

st infer --detector mot-file --detections applications/benchmarks/mot20/data/MOT20-01/det/det.txt \
    --source applications/benchmarks/mot20/data/MOT20-01/img1 --tracker sushitrack --headless

st infer --source 0 --detector sushiai --model <model-json> --weights <weights-sushi> --tracker sushitrack --stress
```

`--source` accepts a video file, a camera index or an image-sequence directory (`<path>/img1`).
See [Inference pipeline](../guides/INFERENCE.md) for plugin ABIs and the Python port.

`--profile <dir>` records the run with SushiProfiler and prints the mean time per frame of each stage:
reading, preprocessing, the copies to and from the GPU, the model, decoding, tracking and drawing,
then what is left over and the whole frame. A run longer than 10 frames leaves out its first 5.

## `st model`

`st model add <name> <files...>` converts a checkpoint with `sushiai_import` and stores the model in
`models/<name>/`. The files are an Ultralytics `.pt`, a Darknet `.cfg` with its `.weights`, or a
PyTorch weight file of a model SushiAI describes, such as `yolox-x`. The importer and those
descriptions come from the SushiAI package of an inference build, so run `st build --inference`
first. To convert a model again, delete its folder in `models/`.
`st model list` prints the names `st infer --model` can find.

```bash
st model add yolox-x <mot17x-checkpoint>
st model add yolov8n yolov8n.pt
st model add yolov4 yolov4.cfg yolov4.weights
st infer --model yolov8n --precision fp16 --source video.mp4 -t release
```

## Environment

`setup`, `doctor`, `link` and `unlink` come from `sushicore` and behave the same in every
Sushi CLI, except `st setup --inference`, which is SushiTrack's own.

| Command | Flags |
|---|---|
| `st setup` | `--inference` also fetches and provisions SushiAI and installs OpenCV; `--dry-run` shows what would be installed; `--yes` answers the LLVM-download prompt; `--toolchain NAME` (repeatable) also installs `intel-llvm`, `adaptivecpp` or `oneapi` |
| `st doctor` | `--for GROUP` limits the report to `build`, `test`, `infer` or `eval`; non-zero exit when a required check fails |
| `st link` / `st unlink` | `--workspace PATH` names the SushiStack workspace |

Four words read the checkout and change nothing.

| Command | Prints |
|---|---|
| `st config` | Every resolved setting, its value and the layer it came from |
| `st env` | The build-relevant variables of the environment cmake, ctest and the test binaries run under; `--all, -a` prints every variable |
| `st where` | Every resolved project directory and whether it exists. `st paths` is the old spelling, removed after 2027-03-25 |
| `st status` | The build tree, the library, the test binaries, `tracker_bridge`, the data sets and `package/`, each with its state |

## `st container build` / `st container run`

`docker build` / `docker run` are issued directly; there are no shell wrappers. `run` mounts the repo at the configured `docker.workdir` and passes `--gpus all` unless `--no-gpu` is given:
`docker run -it --rm --gpus all -v "<root>:/workspace/sushitrack" -w /workspace/sushitrack sushitrack bash`. Args after `--` replace the default `bash` with the command run inside the container.

```bash
st container build
st container build --no-cache
st container run
st container run -- bash -lc "echo hi"
```

`st docker build` and `st docker run` are the old spellings. They still run, are left out
of `st --help` and `st --describe`, print one notice naming the new spelling when standard
error is a terminal, and are removed after 2027-03-25. `ST_NO_DEPRECATION_NOTICE=1`
silences the notice, for these and for every other old spelling.

## Records

`st backlog` and `st design` come from `sushicore` and behave the same in every Sushi CLI:
`st backlog next`, `st backlog add issue ...`, `st design list`, `st design owner <path>`.
`--help` on either lists the rest.

`st map` comes from `sushicore` too. It opens a zoomable map of the repository's modules; `--out <path>` picks the page it writes
and `--no-open` only writes it. `st map who <module>` lists what depends on a module, `deps` what it
depends on, `why` the chain between two, `detach` what keeps modules from being unplugged, and
`problems` the cycles and the undeclared or unused dependencies.

## Root options

| Option | Effect |
|---|---|
| `--version` | Prints `sushitrack-cli <version>`, the installed package version, and exits |
| `--describe` | Prints every visible command and its parameters as JSON and exits |
| `--help` | Prints the help page; a bare `st` prints the same page |

## Exit codes

| Code | Meaning |
|---|---|
| 0 | The command succeeded |
| 1 | The command failed: a missing build tree, binary or script, a failed package or evaluation, a failing checker, a directory `st clean` could not remove, no sequence for `st eval` to score, a malformed `cli/config.toml`, an unknown build type or tracker, a required `st doctor` check, or a page `st docs bundle` refuses |
| 2 | A usage error: an unknown command or option, `--private` with `--public`, a missing `--source`, `st docs bundle` without `--release`, a bare `st docs` |
| 127 | A tool the command needs (`cmake`, `ctest`, `docker`) is not installed |
| 130 | Interrupted with Ctrl+C |
| other | The exit code of the child process (`cmake`, `ctest`, `docker`, the executable `st run` started) |
