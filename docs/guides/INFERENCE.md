# Inference pipeline

**Describes:** `applications/inference`, `cli/sushitrack_cli/services/infer.py`, `bindings/python/sushitrack`

`sushitrack_infer` is the stock C++ video and image-sequence inference program. It pairs a
`SushiAI` object detector with any tracker registered in `applications/tracker_bridge/` (or loaded
at run time from a tracker plugin) and writes optional video, MOT detections, MOT tracks and
SushiProfiler records.

## Building with inference enabled

Inference is off in the default library build so C++ tracker consumers need neither `SushiAI` nor
OpenCV. Turn it on with `--inference`:

```bash
st setup --inference
st build --type release --inference
```

The inference build has a tree of its own, `build/<compiler>-<type>-inference`, so it leaves the plain build in
place. `st infer` runs from that tree, and `st clean --inference` selects it.

`st` takes SushiAI as a package of the release `cli/sushistack.inference.deps.toml` pins, or of the
checkout next to this one or at `SUSHIAI_DIR`, built with SushiAI's own toolchain. CMake finds it
with `find_package(SushiAI CONFIG REQUIRED COMPONENTS vision_c)` and finds OpenCV (`core`,
`imgproc`, `imgcodecs`, `videoio`, `highgui`) when installed.

## Stock workflow with SushiAI

Convert a checkpoint once and give it a name, then run `st infer` with that name. For ByteTrack's
MOT17 detector:

```bash
st model add yolox-x <mot17x-checkpoint>
st infer --model yolox-x --source <video-or-img1> -t release
```

`st model add` converts with the importer that the SushiAI package of your inference build ships,
and stores the result in `models/`. `st model list` prints the names. It takes three kinds of
checkpoint, and no other framework has to be installed:

| From | Command |
| --- | --- |
| Ultralytics | `st model add yolov8n yolov8n.pt` |
| Darknet | `st model add yolov4 yolov4.cfg yolov4.weights` |
| YOLOX | `st model add yolox-x <checkpoint>.pth.tar` |

An Ultralytics or Darknet checkpoint describes its own architecture, so the name is yours to choose.
A YOLOX one holds weights alone; SushiAI ships the model file and the name map of ByteTrack's
`yolox-x`, and other sizes need both written first. A model you imported yourself runs by its two files:
`--model <model-json> --weights <weights-sushi>`.

`--source` accepts a video file, a camera index (`0`) or an image-sequence folder (`<seq>/img1`;
binary P6 `.ppm` sequences work even without OpenCV). `--emit-det <path>` writes MOTChallenge
detections (`det.txt`) and `--emit-pred <path>` writes MOTChallenge tracks so you can score the
run directly with `st eval --eval-only`.

### Half precision

```bash
st infer --model yolov8n --precision fp16 --source <video> -t release
```

`--precision fp16` runs the forward pass of a SushiAI detector in half precision, whichever
checkpoint the model came from. The stored weights stay as they are: a converted copy is made when
the program starts. Boxes and scores stay float32 and move slightly. A GPU with half matrix units,
such as an NVIDIA one of Turing or newer, gains most. SushiAI's `BENCHMARKS.md` holds the times and
the mAP of both precisions. INT8 is not available yet.

The flag is refused with `--detector mot-file` and `--detector plugin`, which run no SushiAI model.
The Python recipes take the same choice as `precision="fp16"`.

## Open ports for external detectors and trackers

You do not need `SushiAI` to drive or evaluate trackers in SushiTrack. Four open seams sit behind
the same core pipeline (`applications/inference/core/`):

1. **MOTChallenge files (no compiler needed):** export detections from Darknet, Ultralytics, YOLOX
   or ONNX Runtime to `det/det.txt` and replay them with
   `st infer --detector mot-file --detections <det-file> --source <img1-dir> --tracker sushitrack`
   or benchmark them directly with `st eval --data <dir>`.
2. **Dynamic C plugins (no recompilation of SushiTrack):** build a shared library exporting the
   pure-C ABI in `applications/inference/core/plugin_abi_v1.h` (for detectors or ReID extractors)
   or `applications/tracker_bridge/tracker_plugin_v1.h` (for external trackers) and load it with
   `--detector-plugin <path>`, `--reid-plugin <path>` or `--tracker-plugin <path>`.
3. **C++ interfaces:** link `sushitrack_infer_core` and implement `Detector`, `FrameSource`,
   `FeatureExtractor` or `FrameSink`, then register the factory in `ComponentRegistry`.
4. **Stdlib Python `Protocol` port:** import `DetectorPort`, `TrackerPort`, `run_tracking_loop`
   and `MotDetWriter` from `bindings/python/sushitrack/` (zero third-party dependencies). Reference
   adapters for `SushiAI` (`ctypes`), Ultralytics, Darknet and YOLOX sit in
   `bindings/python/sushitrack/recipes/`.

See [`applications/inference/README.md`](../../applications/inference/README.md) for the module
layout and plugin ABI files.
