# SushiAI gaps and consumer boundary

Companion page to [Inference](README.md), covering phases 1, 2, 3 and 8. Every gap below was
verified against the SushiAI, SushiTrack and SushiCore source trees.

## Verified gaps in SushiAI and SushiCore

| # | Area | Verified state in source | Cost to SushiTrack |
| --- | --- | --- | --- |
| G1 | Package CLI contract | `sushicore` (`package_builder.py`) invokes `sa build --type <t> --build-dir <rel> --lean` and `sa package --build-dir <rel> --prefix <p> --no-archive --force`. `SushiAI/cli/sushiai/cli.py` lacks `--build-dir`, `--lean` and the `package` command | `st build` cannot resolve `sushiai` through `sushicore` at all |
| G2 | SYCL and float-flag leakage | `SushiAI::sushiai` links `SushiBLAS::sushiblas` and `SushiRuntime::SushiRuntime` `PUBLIC`; their public headers include `<sycl/sycl.hpp>`. `SushiAI`'s `project.py` states that consumers require SYCL-aware `clang++`. `SushiTrackBuildPolicy.cmake` sets global `-ffast-math` / `/fp:fast`, contradicting SushiAI's `-ffp-contract=off` contract | Direct C++ linking forces SYCL `clang++` on SushiTrack, breaks MSVC/GCC builds and risks float-flag clashes |
| G3 | Mixed-toolchain check | `sushicore`'s `CompilerCheck` refuses any package whose cached `CMAKE_CXX_COMPILER` differs from the consumer's compiler | Even with a pure-C ABI DLL, MSVC or GCC SushiTrack builds fail package resolution unless `sushicore` allows compiler-independent C-ABI packages or SushiTrack uses `clang++` |
| G4 | `SushiLog` pin split and tagging | SushiTrack pins `sushilog` `v0.5.2`; SushiAI pins `v0.5.3`. SushiAI's latest git tag is `v0.1.0` while `CMakeLists.txt` is at `0.2.0` (538 commits ahead, untagged) | `hub pins` exits 1 on the split pin; `api-stability` forbids pinning unreleased commits |
| G5 | No library inference API | `HostReadback`, `prepare_inference`, `report_yolox_detections`, `report_anchor_detections` and `report_free_detections` live inside `applications/programs/source/` (`sushiai_program_shared`, uninstalled) and print directly to `std::cout` | Every consumer would duplicate ~500 lines of graph building, output binding, readback and NMS wiring |
| G6 | Dataset-coupled inference | `prepare_inference` requires a `Data::Dataset` and `Data::Batch`; `write_batch_inputs` requires `FittedSample` (carrying owning `Image`, labels, masks and tabular spans) | Real-time video streaming cannot feed a raw pixel buffer per frame without fake datasets and per-frame allocations |
| G7 | Anchor-free report defects | `detection_report_free.cpp` sets `plan.map_to_source = false` and ignores `run.detection.score_threshold` and `suppression_threshold` overrides | YOLOv8, YOLO11 and YOLO26 models return network-space coordinates instead of source-frame pixels and ignore runtime threshold overrides |
| G8 | Pixel format, stride and NMS mode | `Imaging::ImageView` assumes tightly packed RGB8; OpenCV frames are BGR8 with arbitrary row stride (`cv::Mat::step`). `make_yolox_nms_config` hardcodes `ClassMode::ClassAware` | Extra full-frame copy/swap on host before inference; multi-class detectors cannot select class-agnostic NMS or class filtering at call time |
| G9 | Runtime device selection | `inference.cpp` creates `SushiRuntime::Runtime` with default `RuntimeConfig{}`; no CPU/GPU selector reaches a consumer | Users cannot pass `--device cpu` or `--device gpu` to `st infer` |
| G10 | ABI version export | `SushiAI/version.hpp` exports `version_string()` only; no `sushiai_abi_version()` exists | Violates `dependencies` rule 5 for shared organisation libraries |
| G11 | ReID / embedding gaps | `onnx_operator_table.cpp` lacks `AveragePool` and `GlobalAveragePool` even though `nn::AvgPool2d` and `nn::GlobalAvgPool` exist; no `embedding` task type or L2-normalization runner exists; `EvaluationStep` compiles one static batch size | OSNet-x1.0 ONNX cannot import into SushiAI, and variable per-frame crop counts (`0..N`) cannot run without graph recompilation |
| G12 | Upstream CLI install (`B-49`) | `st setup` fetches library sources but installs none of their CLIs (`sl`, `sp`, `sr`, `sb`, `sa`) | Cold `st build` fails with `cannot run sa` unless the user or CI installs the fetched CLIs |

## Library inference layer (`modules/vision/inference/`)

Add one module `vision/inference` in SushiAI's `vision` tier (archived into `SushiAI::vision`).
Its dependencies point strictly downward: `core` (`failure`, `config`, `shape`, `execution`,
`allocation`, `profile`), `layers` (`nn`, `io`, `train`), and `vision` (`imaging`, `detect`,
`registration`). It adds no dependency on `vision/datasets` or `vision/codecs`, keeping file I/O
and training collators out of live video inference.

| Unit | Single responsibility | Reuses |
| --- | --- | --- |
| `FrameView` | Non-owning view over 8-bit pixels: `data`, `width`, `height`, `channels`, `row_stride_bytes`, `PixelFormat` (`Rgb8`, `Bgr8`) | `Imaging::ImageSize` |
| `ImagePreprocessor` | Fits a `FrameView` (Resize, Letterbox or DarknetLetterbox from `ModelSpec::input_fit`), swaps BGR/RGB on the fly when needed, applies `InputNormalise` into a preallocated host float32 buffer and returns `FitTransform` | `Imaging::resize_bilinear`, `plan_letterbox`, `apply_letterbox`, `plan_darknet_letterbox`, `apply_darknet_letterbox` |
| `HostReadback` | Moved from `applications/programs/source/` into `core/allocation` or `vision/inference`; binds device output tensors once and copies them into reusable host buffers on `refresh()` | `read_elements<float>` |
| `DetectionDecoder` | Abstract interface: `bind(ModelSpec, EvaluationStep, HostReadback)` and `decode(DetectOptions, std::vector<Detection>&)` | `Vision::Detect` |
| `DetectionDecoderRegistry` | Value-typed registry keyed by `task.type`; `Vision::register_detection_decoders` registers `anchor_detection`, `anchor_free_detection` and `yolox_detection` | Same value-registry pattern as `NodeRegistry` |
| `AnchorDetectionDecoder` | Decodes Darknet/YOLOv5 anchored heads and applies `select_nms_detections` | `Vision::Detect::Anchor::decode_head` |
| `FreeDetectionDecoder` | Decodes YOLOv8/11/26 anchor-free heads, honours runtime `score_threshold` and `suppression_threshold`, and maps boxes to source pixels | `FreeBatchDecoder`, `FreeModelFacts` |
| `YoloxDetectionDecoder` | Decodes YOLOX decoupled heads with configurable `ClassMode` and optional class filter | `Vision::Detect::Yolox::decode_yolox` |
| `DetectionSession` | Owns `ModelGraph`, `ModelState`, `TensorPool`, `EvaluationStep`, `HostReadback`, `ImagePreprocessor` and one bound `DetectionDecoder`. Compiles the graph once (`compile_count() == 1`); `detect(FrameView, DetectOptions, out)` performs zero heap allocations once output capacity stabilizes | `Train::EvaluationStep`, `IO::load_checkpoint` |
| `EmbeddingSession` | Owns one `EvaluationStep` compiled for a fixed microbatch `B` (default `16`). For `N` crops, preprocesses into the host tensor in chunks of `B`, zero-pads the final partial chunk, replays the one compiled step `ceil(N / B)` times, slices the first `N` rows and L2-normalizes each embedding | `Train::EvaluationStep`, `ImagePreprocessor` |

Once `modules/vision/inference/` exists, `applications/programs/source/detection_report_*.cpp`
delegates output binding and decoding to `DetectionDecoderRegistry`, so one implementation serves
both the CLI program and external callers. `sushiai_inference` keeps only CLI parsing, dataset
iteration, console printing, and mAP scoring.

### Detection output contract

Every decoder in `DetectionSession` emits `Vision::Inference::Detection`:

- `float x1, y1, x2, y2`: pixel coordinates in the source `FrameView` (mapped via
  `Imaging::box_in_source` and clipped to `[0, width] x [0, height]`).
- `float score`: finite confidence in `[0, 1]`.
- `std::int32_t class_id`: non-negative class index.
- Rows with non-positive area (`x2 <= x1` or `y2 <= y1`) or non-finite values are discarded.
- Rows are sorted by descending score, capped at `DetectOptions::max_detections`.

## Pure-C ABI shared library (`SushiAI::vision_c`)

SushiAI adds one thin shared library target `sushiai_vision_c` (export alias `SushiAI::vision_c`,
macro `SUSHIAI_VISION_C_API`, hidden default visibility) built when `SA_BUILD_VISION` is `ON`.
Its public header `<SushiAI/c_api/vision_c.h>` is valid C99 and C++17 and includes only `<stddef.h>`
and `<stdint.h>`. No SYCL, `SushiBLAS`, `SushiRuntime`, STL or codec header reaches the consumer.

```c
#define SUSHIAI_VISION_ABI_VERSION 1u

typedef enum {
    SUSHIAI_VISION_OK = 0,
    SUSHIAI_VISION_INVALID_ARGUMENT = 1,
    SUSHIAI_VISION_FILE_NOT_FOUND = 2,
    SUSHIAI_VISION_INVALID_MODEL = 3,
    SUSHIAI_VISION_UNSUPPORTED = 4,
    SUSHIAI_VISION_BUFFER_TOO_SMALL = 5,
    SUSHIAI_VISION_RUNTIME_ERROR = 6
} sushiai_vision_status_t;

typedef enum {
    SUSHIAI_PIXEL_RGB8 = 0,
    SUSHIAI_PIXEL_BGR8 = 1
} sushiai_pixel_format_t;

typedef enum {
    SUSHIAI_DEVICE_AUTO = 0,
    SUSHIAI_DEVICE_GPU = 1,
    SUSHIAI_DEVICE_CPU = 2
} sushiai_device_kind_t;

typedef struct {
    const uint8_t* data;
    int32_t width;
    int32_t height;
    int32_t channels;
    size_t row_stride_bytes; /* 0 means tightly packed width * channels */
    sushiai_pixel_format_t format;
} sushiai_frame_view_t;

typedef struct {
    float x1, y1, x2, y2;
    float score;
    int32_t class_id;
} sushiai_detection_t;

typedef struct {
    sushiai_device_kind_t device;
    float score_threshold;       /* < 0 keeps model task default */
    float suppression_threshold; /* < 0 keeps model task default */
    int32_t class_agnostic_nms;  /* -1 keeps task default, 0 aware, 1 agnostic */
    int32_t max_detections;      /* <= 0 keeps library default (300) */
} sushiai_detector_options_t;

typedef struct sushiai_runtime_s* sushiai_runtime_t;
typedef struct sushiai_detector_s* sushiai_detector_t;
typedef struct sushiai_embedder_s* sushiai_embedder_t;

SUSHIAI_VISION_C_API uint32_t sushiai_abi_version(void);
SUSHIAI_VISION_C_API const char* sushiai_vision_last_error(void);

SUSHIAI_VISION_C_API sushiai_vision_status_t sushiai_runtime_create(
    sushiai_device_kind_t device, sushiai_runtime_t* out_runtime);
SUSHIAI_VISION_C_API void sushiai_runtime_destroy(sushiai_runtime_t runtime);

SUSHIAI_VISION_C_API sushiai_vision_status_t sushiai_detector_create(
    sushiai_runtime_t runtime, const char* model_json_path, const char* weights_sushi_path,
    const sushiai_detector_options_t* options, sushiai_detector_t* out_detector);
SUSHIAI_VISION_C_API sushiai_vision_status_t sushiai_detector_detect(
    sushiai_detector_t detector, const sushiai_frame_view_t* frame,
    sushiai_detection_t* out_detections, size_t max_detections, size_t* out_count);
SUSHIAI_VISION_C_API void sushiai_detector_destroy(sushiai_detector_t detector);

/* Added in phase 8 (v0.2.0) as an additive extension to ABI version 1: */
SUSHIAI_VISION_C_API sushiai_vision_status_t sushiai_embedder_create(
    sushiai_runtime_t runtime, const char* model_json_path, const char* weights_sushi_path,
    int32_t microbatch_size, sushiai_embedder_t* out_embedder);
SUSHIAI_VISION_C_API size_t sushiai_embedder_dim(sushiai_embedder_t embedder);
SUSHIAI_VISION_C_API sushiai_vision_status_t sushiai_embedder_extract(
    sushiai_embedder_t embedder, const sushiai_frame_view_t* crops, size_t crop_count,
    float* out_embeddings, size_t out_floats);
SUSHIAI_VISION_C_API void sushiai_embedder_destroy(sushiai_embedder_t embedder);
```

Source: not compiled

Sharing one `sushiai_runtime_t` handle between `sushiai_detector_t` and `sushiai_embedder_t` keeps
one `SushiRuntime::Runtime` and one `SushiBLAS::Engine` per process. That avoids SushiAI's `B-208`,
where two runtimes in one process fault CUDA host copies on Windows. Every C entry point catches C++
exceptions at the boundary, stores a thread-local diagnostic readable via `sushiai_vision_last_error`,
and returns `sushiai_vision_status_t`.

## Packaging, pins and runtime deployment

1. **SushiAI CLI package support.** Add `--build-dir` and `--lean` (`SA_BUILD_TESTS=OFF`, skip
   `applications/examples` and `applications/programs` except when requested) to `sa build`, and add
   `sa package --build-dir <dir> --prefix <prefix> --no-archive --force`, matching `SushiBLAS`'s CLI
   and `sushicore`'s `CliPackageBuilder`.
2. **CMake export split.** Export `SushiAI::vision_c` in its own CMake component (`find_package(SushiAI
   CONFIG REQUIRED COMPONENTS vision_c)`) so a consumer requesting only `vision_c` does not invoke
   `find_dependency(SushiBLAS)`, `find_dependency(SushiRuntime)`, `find_dependency(JPEG)` or
   `find_dependency(PNG)` in `SushiAIConfig.cmake`. Those remain static/private inside
   `sushiai_vision_c.{dll,so}`.
3. **`sushicore` C-ABI package mode.** Add an optional `abi = "c"` flag to `[module]` in
   `sushistack.deps.toml` (default `"cpp"`). When `abi = "c"`, `KeyFactory` keys `PackageKey.toolchain`
   on the platform C ABI (`windows-msvc` or `linux-sysv`, detected from the compiler identity) rather
   than the compiler version hash, `PackageEnvironment` does not overwrite `SUSHISTACK_CXX` when a
   library declares `own_toolchain = true` (so `sa` keeps its SYCL `clang++`), and `CompilerCheck`
   verifies platform ABI compatibility instead of compiler equality. Every repo pins the same CRT
   (`MultiThreadedDLL` on Windows via `*AbiPinning.cmake` / `SushiTrackBuildPolicy.cmake`), so
   `SushiLog`, `SushiProfiler`, `SushiTrack` and `SushiAI::vision_c` share packages safely across
   MSVC, Clang and Linux GCC.
4. **Runtime DLL staging.** On Windows, `sushiai_vision_c.dll` links `SushiRuntime::shared_library`,
   `SushiLog::SushiLog`, optional `SushiProfiler::SushiProfiler` and `hwloc`. `SushiTrack`'s
   inference target copies runtime DLLs beside `sushitrack_infer.exe` through `TARGET_RUNTIME_DLLS`
   and `st`'s recorded `run_dirs`, and lists every redistributed binary in `NOTICE.md`.
5. **ABI handshake.** `SushiAIDetector` and `SushiAIFeatureExtractor` call `sushiai_abi_version()`
   before creating a runtime. A mismatch aborts initialization with one error naming `sushitrack_infer`,
   expected and loaded ABI versions, and the resolved library path (`dependencies` rule 5).
6. **Pin alignment and release sequence.**
   - First, align `SushiTrack` to `sushilog` `v0.5.3` so `SushiTrack` and `SushiAI` pin the same
     `SushiLog` release.
   - Second, land phases 1 and 2 in SushiAI and tag a SushiAI release (`v0.3.0`).
   - Third, pin `[sushisystems.sushiai]` with that tag and full commit hash in
     `SushiTrack/cli/sushistack.deps.toml`, honoring `SUSHIAI_DIR` -> `../sushiai` -> fetched copy.

## ReID import and embedding task (phase 8)

To run OSNet-x1.0 (or any ONNX ReID model) directly on SushiAI without ONNX Runtime:

- Add `onnx_op_average_pool.cpp` (`AveragePool` -> `avgpool2d`) and
  `onnx_op_global_average_pool.cpp` (`GlobalAveragePool` -> `global_avgpool`) to
  `modules/vision/importers/source/` and register both rows in `onnx_operator_table.cpp`.
- Add `"task": { "type": "embedding", "l2_normalise": true, "output": "<port>" }` (defaulting to the
  model's sole published output when omitted).
- Import once via `sa import onnx osnet_x1_0.onnx --task reid_task.json --output models/osnet_x1_0`,
  producing `model.json` and `weights.sushi` with the ImageNet normalization block inside `input`.
