# Inference

**Status:** Open — owner rulings recorded; phases 1 to 7 and 10 planned for v0.1.0, phases 8 and 9 for a release after v0.2.0
**About:** SushiAI runs stock detection and ReID inside SushiTrack while narrow C++, C-plugin, Python and MOT-file ports stay open for external detectors, trackers and custom benchmarks.
**Modules:** `applications/inference`, `applications/tracker_bridge`, `applications/benchmarks`

## Problem

SushiTrack's video demo (`applications/inference/`) depends on a vendored Megvii `third_party/yolox`
submodule, PyTorch, CUDA and ONNX Runtime. One 497-line Python script (`pipeline.py`) mixes YOLOX
inference, OSNet feature extraction, video and image-sequence reading, hardcoded person-only class
filtering (`labels == 0`), MOT detection logging and OpenCV drawing. Both `tracker_bridge.py` and
`tracker_bridge.cpp` pass a hardcoded `dt = 1.0` and never call `set_frame_rate(fps)`, which breaks
wall-clock tracking and frame-rate-scaled lost buffers during live runs.

Benchmarking and validation are closed to outside detectors and trackers in four places:
`applications/benchmarks/mot_engine/main.cpp` branches on three hardcoded tracker names instead of
calling `TrackerRegistry`, `cli/sushitrack_cli/services/label.py` rejects any tracker outside
`TRACKERS` and treats `-YOLOX` as the only private-detector suffix, `evaluate.py` assumes `MOT17` or
`MOT20`, and `data_loader.py` ignores every ground-truth class other than pedestrian class `1`.

SushiAI already imports Darknet, Ultralytics, ONNX, Caffe and ByteTrack's `yolox_x` checkpoints into
`.json` and `.sushi` files (`docs/design/MODEL_IMPORT/README.md` in SushiAI). SushiTrack still
cannot consume SushiAI as a stock dependency because SushiAI exposes no library inference API outside
`applications/programs/`, lacks `sa package` and `sa build --build-dir --lean` for `sushicore`,
exports SYCL headers transitively through `SushiBLAS` and `SushiRuntime`, and pins `SushiLog` `v0.5.3`
while SushiTrack pins `v0.5.2`.

## Solution

Stock demos and inference run in C++17 (`sushitrack_infer`) on SushiAI for detection and
appearance embeddings, with OpenCV restricted to video I/O and drawing. The `sushitrack` core library
stays pure C++17 with no dependency on SushiAI, SYCL, or OpenCV, so weak-CPU targets, `st package`,
and external C/C++/Python tracker consumers keep building with any C++17 compiler.

To avoid forcing a SYCL compiler onto SushiTrack, SushiAI extracts its detection and embedding
execution into `modules/vision/inference/` and exports a pure-C ABI shared library
(`SushiAI::vision_c`, with `sushiai_abi_version()`). That boundary hides `SushiRuntime`, `SushiBLAS`,
SYCL, `hwloc`, `libjpeg-turbo`, and `libpng` behind host C types. Any C++17 compiler (MSVC, GCC,
Clang) and Python `ctypes` can call SushiAI vision models without SYCL headers on the include path.

Open ports sit beside the stock path without bundling third-party detector packages in this
repository. External detector libraries (Darknet, Ultralytics, YOLOX, ONNX Runtime) and custom
trackers connect through four narrow seams:

1. **C++ interfaces and value-typed registries** (`FrameSource`, `Detector`, `FeatureExtractor`,
   `TrackerAdapter`, `FrameSink`) inside `applications/inference/` and `applications/tracker_bridge/`.
2. **Dynamic C plugin ABIs** (`sushitrack_detector_plugin_v1`, `sushitrack_reid_plugin_v1`,
   `sushitrack_tracker_plugin_v1`) loaded at runtime by `sushitrack_infer` and `mot_engine`.
3. **A stdlib-only Python `Protocol` port** paired with reference adapter recipes for Ultralytics,
   Darknet, YOLOX and SushiAI `ctypes`, keeping third-party ML packages out of SushiTrack.
4. **Standard MOTChallenge file interchange and custom benchmark manifests** (`det.txt`, `pred.txt`,
   `--data <dir>`, optional `benchmark.json`) so any detector or tracker can run demos, score HOTA
   and MOTA in `st eval`, and time latency in `st bench`.

Users with Darknet `.cfg`/`.weights`, Ultralytics `.pt` or YOLOX `.pth.tar`/`.onnx` models can
either import them once via `sa import` and run on stock SushiAI, or keep running their native
runtime through an open port to cross-check trackers and build custom benchmarks. Once stock SushiAI
inference lands, `third_party/yolox` and mandatory PyTorch/ONNX Runtime dependencies are removed.

### Owner rulings

1. **SushiAI consumer boundary:** export the pure-C ABI shared library `SushiAI::vision_c` beside
   the existing C++ `SushiAI::vision` target, and keep `sushiai_abi_version()` as the load-time
   handshake.
2. **Mixed-toolchain packaging in `sushicore`:** add a `c_abi` package mode (`abi = "c"` in
   `[module]` of `sushistack.deps.toml`) keyed by platform C ABI (`windows-msvc` or `linux-sysv`)
   instead of raw compiler version, letting a C-ABI package build with its own CLI toolchain while
   consumers link it with MSVC, GCC or Clang.
3. **`SUSHITRACK_BUILD_INFERENCE` default:** `OFF` by default; `st build --inference` or
   `-DSUSHITRACK_BUILD_INFERENCE=ON` turns it on.
4. **OpenCV dependency:** approved optional `opencv4` (`required = false`, Apache License 2.0 for
   4.5+) in `cli/sushistack.deps.toml`, wrapped privately in `applications/inference/opencv/`.
5. **Stock model distribution:** document `sa import` recipes with no weights stored in git.
6. **Python port location:** place the stdlib Python `Protocol` port under
   `bindings/python/sushitrack/`.
7. **Box clipping:** always clip source-pixel detections to `[0, width] x [0, height]` via
   `box_in_source`.
8. **Release `v0.1.0` scope:** ship `v0.1.0` after phases 1 to 7 and 10 (stock SushiAI detection,
   OpenCV, open ports, custom benchmarks, YOLOX removal); ship SushiAI ReID (phases 8 and 9) in
   a release after `v0.2.0`.
9. **`st infer` CLI flags:** replace the YOLOX-only flags before `v0.1.0` with no legacy aliases.

## Literature review

Tracking-by-detection separates frame-level perception from data association: SORT (Bewley et al.,
ICIP 2016), DeepSORT (Wojke et al., ICIP 2017), ByteTrack (Zhang et al., ECCV 2022) and OC-SORT
(Cao et al., CVPR 2023) all consume per-frame boxes, scores, classes and optional L2-normalized
embeddings without coupling the tracker to any detector framework. That contract is taken directly.

MOTChallenge (Leal-Taixé et al., 2015) and DanceTrack (Sun et al., CVPR 2022) standardize sequence
directories (`img1/`, `det/det.txt`, `gt/gt.txt`, `seqinfo.ini`) and prediction files, and HOTA
(Luiten et al., IJCV 2021) separates detection accuracy (`DetA`) from association accuracy (`AssA`).
Keeping MOT files as a built-in offline port lets any external detector or tracker enter both
`st infer` and `st eval` without glue code.

Three alternatives were set aside:

- **Linking `SushiAI::vision` statically into `SushiTrack` without a C ABI.** `SushiBLAS` and
  `SushiRuntime` public headers include `<sycl/sycl.hpp>`, which forces a SYCL-capable `clang++`
  compiler across SushiTrack's inference build, conflicts with `SushiTrackBuildPolicy.cmake`'s
  directory-wide `-ffast-math` / `/fp:fast` flags against SushiAI's deterministic float contract,
  leaks `hwloc`, `JPEG`, and `PNG` onto consumer link lines, and blocks Python `ctypes` access.
- **Spawning `sushiai_inference` as a subprocess or stdin/stdout pipe.** Starting a process per
  frame recreates the runtime and recompiles the graph every frame; a pipe daemon duplicates
  framing, error reporting, and profiling that an in-process C ABI handles directly.
- **Keeping `third_party/yolox` as an in-repo fallback beside SushiAI.** Retaining an unused
  detector submodule violates `sushiskills` boundary 1 and blocks `B-23`. External YOLOX usage moves
  to an adapter recipe over the open port.

## Design

### Architecture and dependency boundary

```
                         SushiTrack repository
┌─────────────────────────────────────────────────────────────────────────┐
│ sushitrack core (C++17, pure C ABI: sushitrack_c.h)                     │
│   Links: Eigen, nlohmann/json, SushiLog, optional SushiProfiler         │
│   No SushiAI, no SYCL, no OpenCV                                        │
└───────────────┬─────────────────────────────────────────┬───────────────┘
                │                                         │
                ▼                                         ▼
┌───────────────────────────────┐         ┌───────────────────────────────┐
│ applications/tracker_bridge   │         │ applications/benchmarks       │
│   TrackerAdapter, Registry    │◄────────┤   mot_engine + TrackEval      │
│   + PluginTrackerAdapter      │         │   --data DIR, benchmark.json  │
└───────────────┬───────────────┘         └───────────────────────────────┘
                │
                ▼
┌─────────────────────────────────────────────────────────────────────────┐
│ applications/inference (optional: SUSHITRACK_BUILD_INFERENCE)           │
│   TrackingPipeline (depends on abstractions only)                       │
│   ├─ FrameSource:      OpenCvVideoSource | ImageSequenceSource          │
│   ├─ Detector:         SushiAIDetector [stock] | MotFile | Plugin       │
│   ├─ FeatureExtractor: SushiAIFeatureExtractor | Null | Plugin          │
│   └─ FrameSink:        Display | VideoWriter | MotDet | MotPred | Prof  │
└───────────────┬───────────────────────────────┬─────────────────────────┘
                │ PRIVATE (pure C ABI)          │ PRIVATE
                ▼                               ▼
┌───────────────────────────────┐   ┌─────────────────────────────────────┐
│ SushiAI::vision_c (shared)    │   │ OpenCV (core, imgproc, videoio,     │
│   sushiai_vision_c.{dll,so}   │   │ highgui): wrapped in one adapter    │
│   Hides SYCL, SushiBLAS,      │   │ folder; no cv::Mat in port APIs     │
│   SushiRuntime, codecs        │   └─────────────────────────────────────┘
└───────────────────────────────┘
```

### Targets and link scopes

| Target | Repository | Kind | Links `PRIVATE` | Built when |
| --- | --- | --- | --- | --- |
| `sushiai_vision_c` | SushiAI | Shared (C ABI) | `sushiai_vision`, `sushiai`, `SushiBLAS`, `SushiRuntime`, `SushiLog` | `SA_BUILD_VISION` is `ON` |
| `sushitrack` | SushiTrack | Shared (C ABI) | `SushiLog`, optional `SushiProfiler` | Always |
| `tracker_bridge` | SushiTrack | Shared (C ABI) | `tracker_adapters` (`sushitrack`, `bytetrack`, `ocsort`) | `SUSHITRACK_BUILD_APPLICATIONS` |
| `mot_engine` | SushiTrack | Executable | `mot_engine_runner`, `tracker_adapters`, `SushiProfiler` | `SUSHITRACK_BUILD_APPLICATIONS` |
| `sushitrack_infer_core` | SushiTrack | Static library | `tracker_adapters`, `SushiLog`, `SushiProfiler` | `SUSHITRACK_BUILD_APPLICATIONS` |
| `sushitrack_infer` | SushiTrack | Executable | `sushitrack_infer_core`, `SushiAI::vision_c`, OpenCV | `SUSHITRACK_BUILD_INFERENCE` |

Splitting `sushitrack_infer_core` (pipeline, registries, `MotFileDetector`, plugin loaders, MOT
writers) from `sushitrack_infer` (SushiAI and OpenCV adapters) lets `st test` run full pipeline unit
and integration tests with in-memory fakes even on CI machines that lack SYCL or OpenCV.

### SOLID seams

| Principle | Seam in this design | Defect removed |
| --- | --- | --- |
| Single responsibility | Separate `FrameSource`, `Detector`, `FeatureExtractor`, `FrameSink`, `TrackingPipeline` units; SushiAI separates `ImagePreprocessor`, `DetectionDecoder`, `DetectionSession`, `EmbeddingSession` | 497-line `pipeline.py` monolith; detection decoding mixed with `std::cout` in SushiAI `applications/programs/` |
| Open/closed | Value-typed `DetectionDecoderRegistry`, `DetectorRegistry`, `TrackerRegistry`; C plugin ABIs; `benchmark.json` descriptors | Hardcoded `if/else` in `mot_engine/main.cpp`, `TRACKERS` dict in `label.py`, `-YOLOX` suffix check, MOT17/MOT20 branches in `data_loader.py` |
| Liskov substitution | Every `Detector` emits clipped top-left `(x, y, w, h)` with finite score in `[0, 1]`; `NullFeatureExtractor` is a no-op; every `TrackerAdapter` honours `set_frame_rate(fps)` and empty frames | Hardcoded `dt = 1.0` in `tracker_bridge`, `labels == 0` filter in `YOLOXDetector`, `map_to_source = false` in `detection_report_free.cpp` |
| Interface segregation | `FrameSource` separated from `FrameSink`; `Detector` separated from `FeatureExtractor`; `vision_c.h` exposes inference only, with no training or SYCL types | Callers linking `SushiAI::vision` today pull autograd, training, `SushiBLAS` and SYCL headers |
| Dependency inversion | `TrackingPipeline` depends on interfaces and `FrameView` (raw pixels + stride), never on `SushiAI` or `cv::Mat` | `pipeline.py` imports `cv2`, `torch`, `yolox` and `onnxruntime` directly |
| Unneeded dependencies | Remove `third_party/yolox` submodule and PyTorch/ONNX Runtime from SushiTrack once stock SushiAI inference ships | Bundled YOLOX submodule and `B-30` test finding in `tools/known_findings.toml` |

### Detail pages

The per-repository gaps, exact C/C++/Python interface contracts and benchmark schemas live in three
pages beside this document:

- [SushiAI gaps and consumer boundary](SUSHIAI_GAPS.md): `sa package` / `--lean` / `--build-dir`,
  SYCL isolation via `SushiAI::vision_c`, `sushilog` pin alignment, `modules/vision/inference/`,
  anchor-free coordinate and threshold fixes, ONNX pooling operators and microbatched ReID.
- [Open detector, ReID and tracker ports](OPEN_PORTS.md): C++ pipeline units, C plugin ABIs,
  `tracker_bridge` `dt` and frame-rate fixes, stdlib Python `Protocol` port with Darknet,
  Ultralytics and YOLOX recipes, `st infer` CLI flags and `third_party/yolox` removal.
- [Custom benchmarks and tracker validation](CUSTOM_BENCHMARKS.md): removing hardcoded tracker and
  MOT17/MOT20 checks, `--data <dir>`, versioned `benchmark.json`, `--emit-det` benchmark authoring,
  external tracker scoring and unified `SushiProfiler` timelines.

### Reconciliation with existing designs and backlog

No existing design topic in SushiTrack or SushiAI owns `applications/inference/`,
`applications/tracker_bridge/` or `applications/benchmarks/`, so no existing topic is deleted or
superseded. Existing records connect to this topic as follows:

| Record | Repository | Relationship |
| --- | --- | --- |
| `PROFILING` phase 8 | SushiTrack | Stock C++ `sushitrack_infer` links `SushiProfiler` directly and records `sushitrack.frame` plus SushiAI zones in one process; `PROFILING` phase 8 narrows to `bindings/python/sushitrack.py` and the optional Python port |
| `B-23`, `B-22` | SushiTrack | `B-23` (SushiAI + OpenCV inference) maps to phases 4 to 6 and 10 of this topic; `B-22` (`v0.1.0` release) clears once the generated version and the `v0.1.0` phases finish |
| Python logging and profiling | SushiTrack | Stock C++ inference logs through `SushiLog` and profiles through `SushiProfiler` natively; the Python work stays scoped to the binding only |
| `B-49`, `B-51` | SushiTrack | `B-49` (installing upstream library CLIs in `st setup`) also gates building `SushiAI` packages automatically; `B-51` (`mot_engine` skipping empty frames) affects custom benchmarks with empty frames |
| `MODEL_IMPORT`, `DOMAIN_MODULES` | SushiAI | Supplies the `.json` + `.sushi` format, `sa import` (Darknet, Ultralytics, ONNX, Caffe, YOLOX-X weights) and `SushiAI::vision`; this topic consumes that door and never duplicates foreign importers |
| `B-185`, `B-213` | SushiAI | Non-square inputs (`800 x 1440` YOLOX-X) and box clipping intersect `ImagePreprocessor` and `DetectionSession` |

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | SushiAI: add `modules/vision/inference/` (`ImagePreprocessor`, `DetectionDecoderRegistry`, `DetectionSession`) fixing anchor-free `map_to_source`, threshold overrides and configurable NMS class mode, and route `sushiai_inference` through it | planned |
| 2 | SushiAI: export pure-C ABI shared library `SushiAI::vision_c` with `sushiai_abi_version()`, add `sa build --build-dir --lean` and `sa package`, and cut a release tag | planned |
| 3 | Stack wiring: align SushiTrack's `sushilog` pin to `v0.5.3`, resolve `sushicore` C-ABI toolchain policy, pin the released SushiAI tag and optional OpenCV port in `cli/sushistack.deps.toml` | planned |
| 4 | SushiTrack: build `sushitrack_infer_core` (`FrameView`, `FrameSource`, `Detector`, `FeatureExtractor`, `FrameSink`, `TrackingPipeline`, `MotFileDetector`, `MotDet`/`MotPred` writers) with `Small_` unit tests and fix `tracker_bridge` `dt` and frame rate | planned |
| 5 | SushiTrack: build `sushitrack_infer` (`SushiAIDetector` with ABI check, `OpenCvVideoSource`, `ImageSequenceSource`, `OpenCvDisplaySink`, `OpenCvVideoWriterSink`, unified `SushiProfiler` session) behind `SUSHITRACK_BUILD_INFERENCE` and wire `st infer` | planned |
| 6 | Open native and Python ports: add `sushitrack_{detector,reid,tracker}_plugin_v1` C plugin loaders, stdlib Python `Protocol` port, and reference adapter recipes for Ultralytics, Darknet, external YOLOX and SushiAI `ctypes` | planned |
| 7 | Custom benchmarks and tracker validation: route `mot_engine` through `TrackerRegistry` plus `--tracker-plugin`, add `--data <dir>` and versioned `benchmark.json` to `st eval` and `st bench`, and remove hardcoded tracker and MOT17/MOT20 checks | planned |
| 8 | SushiAI ReID: add ONNX `AveragePool` and `GlobalAveragePool` translators, `embedding` task type and fixed-microbatch `EmbeddingSession` to `SushiAI::vision_c`, and cut the next SushiAI release | planned |
| 9 | SushiTrack ReID: add `SushiAIFeatureExtractor` to `sushitrack_infer` behind `FeatureExtractor` and verify OSNet-x1.0 parity against the reference embedding pipeline | planned |
| 10 | Cleanup and verification: remove `third_party/yolox` submodule, update `NOTICE.md`, `.config/conda/environment.yml` and manual pages (`INFERENCE.md`, `CLI.md`, `EVALUATION.md`, `INSTALL.md`, `FAQ.md`), and verify MOT17 YOLOX-X parity on SushiAI | planned |

## Open questions

None.
