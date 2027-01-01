# Open detector, ReID and tracker ports

Companion page to [Inference](README.md), covering phases 4, 5, 6, 9 and 10.

## The gaps the design started from

Phases 4 to 6 closed all of them, and the Python files the table names are gone.

| # | Location | Defect before phase 4 |
| --- | --- | --- |
| T1 | `.gitmodules`, `third_party/yolox` | Bundles Megvii YOLOX as a git submodule solely for `applications/inference/pipeline.py`, adding a `B-30` test finding in `tools/known_findings.toml` |
| T2 | `applications/inference/pipeline.py` | Packs five responsibilities into one 497-line file: `YOLOXDetector` (ported Megvii `preproc` + PyTorch), `OSNetExtractor` (ONNX Runtime), video/sequence reader, tracking loop + MOT writer (with a Turkish comment at line 278), and OpenCV renderer |
| T3 | `applications/inference/pipeline.py` | Hardcodes `mask = labels == 0` in `YOLOXDetector.inference`, discarding every non-person class |
| T4 | `applications/inference/demo.py` | Hardcodes `YOLOXDetector` instantiation, `sys.path.append(third_party/yolox)` and a filename check (`"mot17" in ckpt.lower()`) to force `(800, 1440)` |
| T5 | `applications/inference/tracker_bridge.py`, `applications/tracker_bridge/tracker_bridge.cpp` | Passes hardcoded `dt = 1.0` to both `sushitrack.Tracker.update` and `TrackerAdapter::update`, and never calls `set_frame_rate(fps)`. `tracker_bridge.h` exposes no `dt` parameter and no `set_frame_rate` entry point |
| T6 | `cli/sushitrack_cli/commands/infer.py`, `services/infer.py` | Exposes YOLOX-only flags (`--name`, `--ckpt`, `--legacy`, `--tsize`, `--num-classes`) and launches `demo.py` unconditionally |
| T7 | `docs/guides/ULTRALYTICS_INTEGRATION.md` | Provides copy-paste Python snippets with no shared port protocol or adapter tests |

## C++ inference architecture (`applications/inference/`)

Replace the Python monolith with a layered C++17 module split into two CMake targets:
`sushitrack_infer_core` (zero SushiAI, zero OpenCV) and `sushitrack_infer` (wires the stock
SushiAI and OpenCV adapters).

```
applications/inference/
├── CMakeLists.txt
├── core/                           # sushitrack_infer_core (pure C++17, unit-tested without GPU/OpenCV)
│   ├── frame_view.hpp              # PixelFormat, FrameView, Frame
│   ├── frame_source.hpp            # FrameSource interface
│   ├── detector.hpp                # Detector interface, DetectionFilter
│   ├── feature_extractor.hpp       # FeatureExtractor interface, NullFeatureExtractor
│   ├── frame_sink.hpp              # FrameResult, FrameSink interface
│   ├── component_registry.hpp      # DetectorRegistry, FeatureExtractorRegistry (value types)
│   ├── mot_file_detector.{hpp,cpp} # Replays MOT det.txt + optional .emb sidecar
│   ├── mot_writers.{hpp,cpp}       # MotDetectionWriterSink, MotPredictionWriterSink
│   ├── plugin_loader.{hpp,cpp}     # Shared-library loader (LoadLibrary / dlopen)
│   ├── plugin_detector.{hpp,cpp}   # Loads sushitrack_detector_plugin_v1
│   ├── plugin_extractor.{hpp,cpp}  # Loads sushitrack_reid_plugin_v1
│   ├── profile_sink.{hpp,cpp}      # Marks sushitrack.frame on SushiProfiler
│   └── tracking_pipeline.{hpp,cpp} # Pure orchestrator over the five interfaces
├── sushiai/                        # The one folder that includes <SushiAI/c_api/vision_c.h>
│   ├── sushiai_runtime_handle.{hpp,cpp}
│   ├── sushiai_detector.{hpp,cpp}
│   └── sushiai_feature_extractor.{hpp,cpp}
├── opencv/                         # The one folder that includes <opencv2/...>
│   ├── opencv_video_source.{hpp,cpp}
│   ├── image_sequence_source.{hpp,cpp}
│   ├── opencv_display_sink.{hpp,cpp}
│   └── opencv_video_writer_sink.{hpp,cpp}
├── main.cpp                        # Composition root: parses args, builds components, runs pipeline
└── python_port/                    # Optional stdlib-only Protocol port + reference adapter recipes
```

### Core C++ interfaces

Every port header depends only on the C++17 standard library and `TrackerBridge` data records
(`MOTDetection`, `TrackResult`, `TrackerAdapter`). Neither `SushiAI` nor `cv::Mat` appears in any
interface header.

- **`FrameSource`:** `bool next(Frame& out)`, `int fps() const`, `int width() const`,
  `int height() const`, `int total_frames() const` (`-1` for live cameras).
  `ImageSequenceSource` parses `seqinfo.ini` (`imDir`, `imExt`, `frameRate`) and sorts frame files
  naturally. `OpenCvVideoSource` wraps `cv::VideoCapture` for video files and camera indices.
- **`Detector`:** `void detect(const FrameView& frame, std::vector<TrackerBridge::MOTDetection>& out)`.
  Every implementation writes top-left `(x, y, w, h)` in source-frame pixels (`w > 0`, `h > 0`),
  finite `score` in `[0, 1]`, and integer `label`. `SushiAIDetector` converts `sushiai_detection_t`
  (`x1, y1, x2, y2`) to `(x1, y1, x2 - x1, y2 - y1)` and applies the optional class filter set by
  `--classes`. When `--classes` is omitted, every class passes through; the hardcoded `labels == 0`
  filter is dropped.
- **`FeatureExtractor`:**
  `void extract(const FrameView& frame, std::vector<TrackerBridge::MOTDetection>& dets)`.
  Populates `det.feature` in place for each detection. `NullFeatureExtractor` returns immediately.
  `SushiAIFeatureExtractor` slices clipped crop views (zero-copy `sushiai_frame_view_t` pointers with
  the parent frame's `row_stride_bytes`) and calls `sushiai_embedder_extract`.
- **`FrameSink`:** `bool on_frame(const FrameResult& result)` (returning `false` stops the loop, e.g.
  on `ESC`/`q` or window close) and `void finish()`. Sinks compose freely: a single run can draw to a
  window, encode an `.mp4`, write `det.txt`, write `pred.txt` and record a SushiProfiler timeline.
- **`TrackingPipeline`:** Calls `tracker.set_frame_rate(source.fps())` once before frame 1, computes
  `dt = 1.0f / static_cast<float>(source.fps())` (or measured frame interval in wall-clock camera
  mode), runs `detector.detect` -> `extractor.extract` -> `tracker.update(dets, dt)` -> each
  `FrameSink::on_frame`, and calls `finish()` on exit. Empty detection frames still call
  `tracker.update({}, dt)` so lost tracks age accurately.

### `tracker_bridge` fixes

Extend `applications/tracker_bridge/tracker_bridge.h` with two additive C entry points (keeping
`tracker_process_c` binary-compatible):

- `tracker_set_frame_rate_c(void* tracker, int fps)` -> calls `TrackerAdapter::set_frame_rate(fps)`.
- `tracker_process_dt_c(void* tracker, const CDetection* dets, int n, float dt, CTrackResult* out,
  int* out_n, int max_out)` -> forwards `dt` instead of `1.0f`.

## Dynamic C plugin ABIs (native open port)

Researchers who have a C/C++ detector (Darknet C API, TensorRT, OpenVINO, ONNX Runtime C++) or a
custom C++ tracker can drop a shared library into `st infer`, `st eval` or `st bench` without
recompiling SushiTrack. Each plugin exports one factory symbol returning a versioned descriptor table:

| Plugin kind | Exported symbol | Required table entries |
| --- | --- | --- |
| Detector | `sushitrack_detector_plugin_v1` | `abi_version`, `name`, `create(config_json)`, `detect(handle, frame_view, out_dets, max_dets, out_count)`, `destroy(handle)`, `last_error()` |
| ReID extractor | `sushitrack_reid_plugin_v1` | `abi_version`, `name`, `create(config_json)`, `extract(handle, frame_view, dets, det_count, out_feats, out_dim)`, `destroy(handle)`, `last_error()` |
| Tracker | `sushitrack_tracker_plugin_v1` | `abi_version`, `name`, `create(config_json)`, `set_frame_rate(handle, fps)`, `update(handle, dets, det_count, dt, out_tracks, max_tracks, out_count)`, `destroy(handle)`, `last_error()` |

`PluginDetector`, `PluginFeatureExtractor` and `PluginTrackerAdapter` verify `abi_version == 1` on
load, refuse mismatches with one clear diagnostic naming the plugin path and both versions, and
register into the same registries as built-in implementations.

## Python open port and external library recipes

Python stays an open port for Ultralytics, external YOLOX, Darknet Python bindings, and rapid
tracker prototyping, with no third-party packages required by SushiTrack itself.

### Stdlib `Protocol` contracts

One thin, stdlib-only module defines four protocols plus a reusable frame loop and MOT file helpers:

- `DetectorPort`: `detect(frame) -> Sequence[tuple[float, float, float, float, float, int]]`
  returning top-left `(x, y, w, h, score, label)`.
- `FeatureExtractorPort`: `extract(frame, detections) -> Sequence[Sequence[float]]`.
- `TrackerPort`: `set_frame_rate(fps: int) -> None` and
  `update(detections, dt: float) -> Sequence[TrackOutput]`.
  Two adapters implement `TrackerPort`: `SushiTrackPort` (wrapping `bindings/python/sushitrack.py`,
  passing real `dt`) and `BridgeTrackerPort` (wrapping `tracker_bridge.{dll,so}` for ByteTrack,
  OC-SORT or any loaded C plugin).
- `FrameSinkPort`: `on_frame(frame_id, frame, detections, tracks) -> bool` and `finish() -> None`.
  Built-in pure-stdlib sinks: `MotDetWriter` and `MotPredWriter`.

### External library recipes (zero repo dependencies)

Each external framework lives as a short, self-contained recipe showing both the native SushiAI
import path and the direct open-port path:

| Library | Stock SushiAI route (no external runtime) | Direct open-port route (keep external runtime) |
| --- | --- | --- |
| Darknet (YOLOv3/v4/v7) | `st model add <name> <cfg> <weights>` -> `st infer --model <name>` | Implement `sushitrack_detector_plugin_v1` over `libdarknet`, or export MOT `det.txt` -> `st infer --detector mot-file` |
| Ultralytics (YOLOv5/v8/11/26) | `st model add <name> <model.pt>` -> `st infer --model <name>` | Wrap `YOLO(...).predict` in `DetectorPort`, or hook `SushiTrack` into `model.track()` (`ULTRALYTICS_INTEGRATION.md`) |
| YOLOX (Megvii / ByteTrack) | `st model add yolox-x mot17x.pth.tar` -> `st infer --model yolox-x` | Implement `DetectorPort` in the user's own YOLOX environment, or export `det.txt` -> `st infer --detector mot-file` |
| ONNX / Caffe / TensorRT | `sa import onnx` or `sa import caffe` -> `st infer` | Implement `sushitrack_detector_plugin_v1` or `DetectorPort` |

Both routes take the precision: `st infer --precision` for SushiAI, and the `precision` argument of a
Python recipe for the framework it wraps. A recipe whose framework has no fp16 raises `ValueError`
and names the SushiAI route, so a request is never answered in another precision than it asked for.

## `st infer` CLI surface

`st infer` launches the compiled `sushitrack_infer` binary (building it when
`SUSHITRACK_BUILD_INFERENCE` is active) and replaces `applications/inference/demo.py`.

| Flag | Default | Purpose |
| --- | --- | --- |
| `--source <path\|index>` | required | Video file, camera index or image-sequence folder (`img1/` + `seqinfo.ini`) |
| `--model <model.json>` | required for `sushiai` | SushiAI model architecture file |
| `--weights <model.sushi>` | required for `sushiai` | SushiAI weight file |
| `--detector <name>` | `sushiai` | `sushiai`, `mot-file` or `plugin` |
| `--detector-plugin <path>` | none | Shared library implementing `sushitrack_detector_plugin_v1` |
| `--detector-config <path>` | none | Optional JSON config forwarded to a detector plugin |
| `--detections <det.txt>` | none | MOT detection file when `--detector mot-file` is selected |
| `--device <auto\|gpu\|cpu>` | `auto` | Execution device handed to `SushiAI` |
| `--precision <fp32\|fp16>` | `fp32` | What the SushiAI detector computes in |
| `--conf <float>` | model task default | Override detection confidence threshold |
| `--nms <float>` | model task default | Override NMS suppression threshold |
| `--classes <id,...>` | all | Comma-separated class IDs to keep |
| `--reid-model <model.json>` | none | SushiAI ReID model file (enables appearance embeddings) |
| `--reid-weights <file.sushi>` | none | SushiAI ReID weight file |
| `--reid-plugin <path>` | none | Shared library implementing `sushitrack_reid_plugin_v1` |
| `--tracker <name>` | `sushitrack` | Registered tracker (`sushitrack`, `bytetrack`, `ocsort`) or plugin name |
| `--tracker-plugin <path>` | none | Shared library implementing `sushitrack_tracker_plugin_v1` |
| `--tracker-config <path>` | `assets/sushitrack.json` | Tracker configuration file |
| `--emit-det <path>` | none | Write detections in MOTChallenge `det.txt` format |
| `--emit-pred <path>` | none | Write tracks in MOTChallenge `pred.txt` format |
| `--save <video.mp4>` | none | Write annotated output video (disabled in `--headless` / `--stress`) |
| `--headless` / `--stress` | off | Skip display window and video encoding for throughput runs |
| `--profile <dir>` | none | Write a unified SushiProfiler `.sprec.json` record |

## Removing YOLOX and PyTorch from SushiTrack (phase 10)

The removal went ahead of the parity run, which is still to be made on a MOT17 sequence: detections
of SushiAI's `yolox_x` against the archived reference `det.txt`, and agreement of TrackEval's HOTA and
IDF1. The removal was:

1. Remove the `third_party/yolox` git submodule from `.gitmodules` and the working tree.
2. Delete `third_party/licenses/YOLOX_APACHE_2_0.txt`, the YOLOX row and ported-file entry in
   `NOTICE.md`, and the `third_party/yolox` finding in `tools/known_findings.toml`.
3. Remove `pytorch`, `torchvision`, `torchaudio` and `pytorch-cuda` from
   `.config/conda/environment.yml` (keeping only Python, CMake, Ninja, GoogleTest and TrackEval's
   `numpy`/`scipy` for `st eval`).
4. Replace `applications/inference/demo.py`, `pipeline.py`, `tracker_bridge.py` and `messages.py`
   with the C++ application and the stdlib Python port.
5. Update `README.md`, `docs/guides/INFERENCE.md`, `docs/guides/ULTRALYTICS_INTEGRATION.md`,
   `docs/reference/CLI.md`, `docs/getting_started/INSTALL.md` and `docs/guides/FAQ.md` in the same
   commit.
