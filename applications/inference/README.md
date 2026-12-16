# applications/inference

Layered C++17 inference and tracking application built on stock `SushiAI::vision_c` and isolated
OpenCV I/O, with narrow open ports for external detectors, ReID models and trackers.

## Owns

- `core/` (`sushitrack_infer_core`): pure C++17 pipeline and abstractions (`FrameView`,
  `FrameSource`, `Detector`, `FeatureExtractor`, `FrameSink`, `FrameRateMeter`, `ComponentRegistry`,
  `MotFileDetector`, `MotDetectionWriterSink`, `MotPredictionWriterSink`, `PluginDetector`,
  `PluginFeatureExtractor`, `ProfileFrameSink`, `TrackingPipeline`). Builds and unit-tests with no
  SushiAI or OpenCV dependency.
- `sushiai/`: the sole folder including `<SushiAI/c_api/vision_c.h>` (`SushiAIRuntimeHandle` with
  ABI handshake, `SushiAIDetector`).
- `opencv/`: the sole folder including `<opencv2/...>` (`OpenCvVideoSource`,
  `ImageSequenceSource`, `TrackOverlay`, `OpenCvDisplaySink`, `OpenCvVideoWriterSink`).
- `main.cpp` (`sushitrack_infer`): composition root built when `SUSHITRACK_BUILD_INFERENCE=ON`
  (`st build --inference`).

## Depends on

- `sushitrack_infer_core`: `tracker_adapters`, `mot_engine_runner`.
- `sushitrack_infer`: `sushitrack_infer_core`, `SushiAI::vision_c` (`PRIVATE`), OpenCV (`PRIVATE`).

## Entry points

- `st build --inference`
- `st infer --model <model.json> --weights <model.sushi> --source <video|index|dir>`
- `st infer --detector mot-file --detections <det.txt> --source <dir>`
- `st infer --detector plugin --detector-plugin <lib> --source <video>`
