# Changelog

## Unreleased

- 2027-01-01 — deps: Raised SushiAI, which `st setup --inference` fetches, from v0.5.0 to v0.6.0, whose C interface has ABI version 2 (`cli/sushistack.inference.deps.toml`).
- 2027-01-01 — cli: Added `--precision <fp32 | fp16>` to `st infer`; `fp16` runs a SushiAI detector in half precision (`commands/infer.py`, `main.cpp`).
- 2027-01-01 — cli: Changed `st model add` to take an Ultralytics `.pt` and a Darknet `.cfg` with its `.weights` beside a YOLOX checkpoint (`checkpoint_importers.py`).
- 2027-01-01 — python: Added `Precision` and the `precision` argument of the detector recipes; the SushiAI recipe needs ABI version 2, a breaking change (`precision.py`, `sushiai_ctypes.py`).
- 2026-12-31 — cli: Changed the name of a build tree from `default-<type>` to `<compiler>-<type>` and its flags, such as `clang-release-inference`; a tree with the old name is used on (`build_trees.py`).
- 2026-12-31 — deps: Raised `sushicore` to 0.32.4, whose `setup` installs intel/llvm v7.2.1 instead of a nightly (`cli/pyproject.toml`).
- 2026-12-30 — deps: Raised SushiAI, which `st setup --inference` fetches, from v0.3.1 to v0.5.0 (`cli/sushistack.inference.deps.toml`).
- 2026-12-30 — cli: Fixed `st setup` refusing `--inference`, because the shared setup replaced the one of SushiTrack (`commands/provision.py`).
- 2026-12-28 — deps: Raised `sushicore` to 0.31.1, the version every Sushi repository takes (`cli/pyproject.toml`).
- 2026-12-27 — deps: Raised `sushicore` to 0.31.0, which reads both versions of a benchmark's results and leaves slowed rows out of a report (`cli/pyproject.toml`).
- 2026-12-27 — cli: Raised `sushicore` to 0.30.0, which holds the devices of a machine and their levels (`cli/pyproject.toml`).
- 2026-12-26 — cli: Removed `st setup --no-gpu` (breaking); `SUSHI_DEVICES=cpu` in the environment leaves the GPU toolkits of `--inference` out (`commands/provision.py`).
- 2026-12-26 — tests: Changed the tests of the environment cache to read and write it through sushicore, whose format has a version now (`cli/tests/test_env.py`).
- 2026-12-25 — cli: Raised sushicore to 0.29.3, which ends what a stopped command left running and never waits for a dead build edge (`cli/pyproject.toml`).
- 2026-12-25 — cli: Raised sushicore to 0.29.0 with the other repositories of the stack (`cli/pyproject.toml`).
- 2026-12-25 — cli: Raised sushicore to 0.28.0 and took the compiler a package build hands down from it (`cli/sushitrack_cli/config.py`).
- 2026-12-25 — cli: Fixed the build report missing builds before which ninja rewrote its log (`cli/sushitrack_cli/services/build.py`).
- 2026-12-23 — cli: Raised sushicore to 0.27.1, whose build starts a fetched library's CLI from its checkout, so `st setup` is all a clean machine needs before `st build` (`cli/pyproject.toml`, B-49).
- 2026-12-23 — cli: Split finding OpenCV from installing it, so the build arguments no longer import a service (`cli/sushitrack_cli/opencv_location.py`).
- 2026-12-23 — cli: Fixed `st build` on Windows taking a GoogleTest found through `PATH`: it now looks first in the vcpkg tree `st setup` installs into (`cli/sushitrack_cli/third_party_arguments.py`).
- 2026-12-23 — cli: Fixed `st build` naming its targets, which skipped the step that copies the vcpkg DLLs beside the programs and the header compile checks (`cli/sushitrack_cli/services/build.py`, B-59).
- 2026-12-23 — cli: Raised sushicore to 0.27.0 with the other repositories of the stack (`cli/pyproject.toml`).
- 2026-12-23 — cli: Raised sushicore to 0.26.0 with the other repositories of the stack (`cli/pyproject.toml`).
- 2026-12-17 — cmake: Adopted `SushiBuild` on CMake 3.29, added reused library and test precompiled headers, enabled unity test batching and single-pass runtime staging; not built yet (`docs/design/BUILD_THROUGHPUT/README.md`).
- 2026-12-17 — cli: Moved inference builds to a build tree of their own, which `st infer` runs from and `st clean` selects with the same flag (`cli/`).
- 2026-12-17 — cli: Raised sushicore to 0.25.8 with the other repositories of the stack (`cli/pyproject.toml`).
## v0.2.0 — 2026-12-17

- 2026-12-17 — benchmarks: Recorded the scores and the time per frame of v0.2.0 on the train sets (`docs/reference/BENCHMARKS.md`).
- 2026-12-17 — cli: Raised sushicore to 0.25.7, the first release that carries `st map` (`cli/pyproject.toml`).
- 2026-12-17 — tracking: Added a parameter to the `Tracker` constructor, a field to `TrackerConfig` and the virtual `KalmanFilter::measurement_std`; C++ consumers recompile (`include/SushiTrack/`).
- 2026-12-17 — tracking: Fixed the width of a box flatter than one pixel growing with `enable_xyah` (`Tracklet::update_rect_xyah`).
- 2026-12-17 — tracking: Fixed a second detection of an object starting a tentative track beside the lost track recovered in the same frame (`Tracker::suppress_overlapping_inits`).
- 2026-12-17 — c_api: Added `observation_recovery_thresh` as the last field of `sushitrack_params_t`; a program built against the older header must be recompiled (`include/SushiTrack/c_api/sushitrack_c.h`).
- 2026-12-17 — tracking: Added a stage that recovers lost tracks at their last observed box, off by default in the C API (`source/association/last_observation_cost_calculator.cpp`).
- 2026-12-17 — association: Added the height-modulated IoU as `iou_type` 4 (`source/association/height_iou_cost_calculator.cpp`).
- 2026-12-17 — configuration: Changed the shipped settings to `iou_type` 4, `match_thresh` 0.85, `observation_recovery_thresh` 0.7 and `enable_ocm` 0 (`assets/sushitrack.json`).
- 2026-12-17 — tracking: Made the tracker ignore empty, inverted and oversized boxes as it ignores non-finite ones (`source/detection/usable_box.hpp`).
- 2026-12-17 — filtering: Fixed the Kalman covariance losing positive definiteness after a long gap (`source/filtering/kalman_filter.cpp`).
- 2026-12-17 — filtering: Fixed the IMM mode probabilities depending on the size of the scene (`source/filtering/imm_filter.cpp`).
- 2026-12-17 — filtering: Fixed the IMM scaling the horizontal acceleration noise by the aspect ratio with `enable_xyah` (B-52).
- 2026-12-17 — association: Fixed the assignment solver returning a wrong match for costs above one million (`source/association/lapjv.cpp`).
- 2026-12-17 — cli: Added `st map`, a zoomable map of the repository's modules and who depends on whom, shown when the installed sushicore is newer than 0.25.6 (`cli/`).
- 2026-12-17 — cli: Made `st infer --profile` print the time each stage of a frame took, from the SushiProfiler record (`cli/sushitrack_cli/services/stage_report.py`).
- 2026-12-17 — inference: Redrew the preview window and the `--save` video with a fixed palette, id labels, motion trails and a status panel (`applications/inference/opencv/track_overlay.cpp`).
- 2026-12-17 — inference: Fixed the preview showing 30 FPS for every video; it shows the measured rate (`applications/inference/core/frame_rate_meter.cpp`).
- 2026-12-17 — cli: Fixed `st model add` failing with the importer's error when the model is already added or an earlier import did not finish (`cli/sushitrack_cli/services/model_store.py`).
- 2026-12-17 — cli: Made `st infer` and `st model add` take the importer, the model files and the libraries from the SushiAI package, in place of SushiAI's build folders (`cli/sushitrack_cli/services/sushiai_package.py`).
- 2026-12-17 — cli: Raised sushicore to 0.25.6, so a download `st setup` refuses no longer breaks the next run on Windows (`cli/pyproject.toml`).
- 2026-12-17 — ci: Fixed the nightly run failing on a 403 from an apt source no job uses, and on a Debug link against the distribution's GTest (`.github/workflows/nightly.yml`).
- 2026-12-17 — ci: Fixed the ThreadSanitizer job reporting the first use of a static in SushiLog as a race, since the packages are built without TSan (B-55).
