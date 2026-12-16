# infer.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Launches the compiled `sushitrack_infer` executable behind `st infer`."""

from __future__ import annotations

import os
import sys
from pathlib import Path

from ..workspace import current_workspace
from .artifacts import find_binary
from .model_store import ModelStore, ModelStoreError

#: Name of the compiled C++17 stock inference binary.
INFER_BINARY = "sushitrack_infer"


def _read_cache_var(cmake_cache: Path, var_name: str) -> str:
    """Read the value of *var_name* from a CMakeCache.txt file, or empty string when absent."""
    if not cmake_cache.is_file():
        return ""
    prefix = f"{var_name}:"
    for line in cmake_cache.read_text(encoding="utf-8", errors="ignore").splitlines():
        if line.startswith(prefix) and "=" in line:
            value = line.split("=", 1)[1].strip()
            if value and not value.endswith("-NOTFOUND"):
                return value
    return ""


def _opencv_runtime_setup(build_dir: Path) -> tuple[list[Path], Path | None]:
    """Return OpenCV runtime library folders and Qt platform-plugin folder from CMakeCache.txt."""
    raw = _read_cache_var(build_dir / "CMakeCache.txt", "OpenCV_DIR")
    if not raw:
        return [], None
    current = Path(raw)
    prefix: Path | None = None
    marker = "bin" if sys.platform == "win32" else "lib"
    for _ in range(5):
        if (current / marker).is_dir():
            prefix = current
            break
        if current.parent == current:
            break
        current = current.parent
    if prefix is None:
        return [], None

    bins = [p for p in (prefix / "bin", prefix / "lib") if p.is_dir()]
    qt_platforms: Path | None = None
    for candidate in (
        prefix / "lib" / "qt6" / "plugins" / "platforms",
        prefix / "lib" / "qt5" / "plugins" / "platforms",
        prefix / "plugins" / "platforms",
    ):
        if candidate.is_dir():
            qt_platforms = candidate
            break
    return bins, qt_platforms


def _extra_runtime_dirs(paths) -> tuple[list[str], Path | None]:
    """Collect runtime library directories in conflict-free order plus Qt platforms dir.

    OpenCV's own prefix is placed first so conda-forge/system OpenCV loads its own transitive
    DLLs (harfbuzz, libpng16, ogg, opus, vorbis, vulkan-1, Qt6) ahead of vcpkg's shared bin.
    """
    candidates: list[Path] = []
    root = Path(paths.root)
    build_dir = Path(paths.build)

    opencv_bins, qt_platforms = _opencv_runtime_setup(build_dir)
    candidates.extend(opencv_bins)

    sushiai_dir = _read_cache_var(build_dir / "CMakeCache.txt", "SushiAI_DIR")
    if sushiai_dir:
        prefix = Path(sushiai_dir).parent.parent.parent
        candidates.extend([prefix / "bin", prefix / "lib"])
    home = Path(os.environ.get("SUSHISYSTEMS_HOME", root.parent / ".sushisystems"))
    candidates.append(home / "toolchains" / "llvm-sycl" / "bin")
    for dep in ("sushiblas", "sushiruntime", "sushiai"):
        dep_dir = home / "packages" / dep
        if dep_dir.is_dir():
            links = sorted(
                list(dep_dir.glob("@*-sushiai")) + list(dep_dir.glob("@*-sushitrack")),
                key=lambda p: p.stat().st_mtime,
                reverse=True,
            )
            for link in links:
                candidates.extend([link / "prefix" / "bin", link / "prefix" / "lib"])

    # vcpkg bin goes last so it supplies jpeg62/hwloc without shadowing OpenCV's own DLLs.
    candidates.append(home / "vcpkg" / "installed" / "x64-windows" / "bin")

    seen: set[str] = set()
    dirs: list[str] = []
    for cand in candidates:
        if cand.is_dir():
            text = str(cand)
            if text not in seen:
                seen.add(text)
                dirs.append(text)
    return dirs, qt_platforms


def _with_runtime_paths(env: dict[str, str], paths) -> dict[str, str]:
    """Return a copy of *env* with OpenCV and SushiAI runtime folders in safe priority order."""
    extra, qt_platforms = _extra_runtime_dirs(paths)
    updated = dict(env)
    if extra:
        key = "PATH" if sys.platform == "win32" else "LD_LIBRARY_PATH"
        existing = updated.get(key, "")
        updated[key] = os.pathsep.join(extra + ([existing] if existing else []))
    if qt_platforms is not None and not updated.get("QT_QPA_PLATFORM_PLUGIN_PATH"):
        updated["QT_QPA_PLATFORM_PLUGIN_PATH"] = str(qt_platforms)
    return updated


def run(cfg, paths, args, workspace=None):
    """Translate CLI options to `sushitrack_infer` arguments and run the binary."""
    space = workspace or current_workspace()
    console = space.console

    if not args.source:
        console.error("--source <video path, camera index or sequence folder> is required.")
        return 2

    detector = (args.detector or "sushiai").lower()
    if detector == "sushiai" and args.model and not args.weights and not Path(args.model).exists():
        try:
            named = ModelStore(paths.root).find(args.model)
        except ModelStoreError as error:
            console.error(str(error))
            return 2
        args.model, args.weights = str(named.model), str(named.weights)
    if detector == "sushiai" and (not args.model or not args.weights):
        console.error("--detector sushiai requires both --model <model.json> and --weights <model.sushi>.")
        return 2
    if detector == "mot-file" and not args.detections:
        console.error("--detector mot-file requires --detections <det.txt>.")
        return 2
    if detector == "plugin" and not args.detector_plugin:
        console.error("--detector plugin requires --detector-plugin <library path>.")
        return 2

    binary = find_binary(paths.build, INFER_BINARY)
    if not binary:
        console.error(f"{INFER_BINARY} not found in {paths.build}. Run `st build --inference` first.")
        return 1

    tracker = args.tracker or cfg.test_tracker
    command = [
        str(binary),
        "--source", str(args.source),
        "--detector", detector,
        "--device", str(args.device),
        "--tracker", str(tracker),
    ]
    optional_values = (
        ("model", "--model"),
        ("weights", "--weights"),
        ("detector_plugin", "--detector-plugin"),
        ("detector_config", "--detector-config"),
        ("detections", "--detections"),
        ("conf", "--conf"),
        ("nms", "--nms"),
        ("classes", "--classes"),
        ("reid_plugin", "--reid-plugin"),
        ("reid_config", "--reid-config"),
        ("tracker_plugin", "--tracker-plugin"),
        ("tracker_config", "--tracker-config"),
        ("emit_det", "--emit-det"),
        ("emit_pred", "--emit-pred"),
        ("save", "--save"),
        ("profile", "--profile"),
    )
    for attr, flag in optional_values:
        value = getattr(args, attr, None)
        if value is not None:
            command += [flag, str(value)]

    if getattr(args, "class_agnostic_nms", False):
        command.append("--class-agnostic-nms")
    if getattr(args, "headless", False):
        command.append("--headless")
    if getattr(args, "stress", False):
        command.append("--stress")
    command.extend(getattr(args, "forwarded", ()))

    console.header("Infer")
    console.info(f"Detector: {detector}  |  tracker: {tracker}  |  source: {args.source}")
    env = _with_runtime_paths(space.build_env(cfg.tool, paths.build, paths.config), paths)
    return space.runner.run(command, paths.root, env=env)
