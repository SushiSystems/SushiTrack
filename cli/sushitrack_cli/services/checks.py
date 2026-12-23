# checks.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Lists SushiTrack's own doctor checks for the shared `st doctor` and `st setup`."""

from __future__ import annotations

import platform

from sushicore.provision import home as provision_home
from sushicore.provision.checks import path_check, python_module_check, tool_check
from sushicore.provision.doctor import Check, CheckResult, FunctionCheck, State

from .. import config
from ..opencv_location import default_candidates, find_opencv
from .inference_setup import K_DETECTOR_LIBRARY
from .inference_tool import inference_tool

_INFERENCE_FIX = "st setup --inference"

_DOCKER_WINDOWS_FIX = "winget install Docker.DockerDesktop"

_DOCKER_DOCS_FIX = "https://docs.docker.com/engine/install/"

_DATA_FIX = "place MOT sequences as docs/reference/DATA_LAYOUT.md describes"


def _submodule(name, paths, folder, marker, group, required):
    """Return a check passing when the submodule under third_party/*folder* holds *marker*."""
    fix = f"git submodule update --init third_party/{folder}"
    return path_check(name, paths.third_party / folder / marker, group, required, fix)


def _docker_fix():
    """Return the Docker install fix for the running platform."""
    return _DOCKER_WINDOWS_FIX if platform.system() == "Windows" else _DOCKER_DOCS_FIX


def _python(module, group):
    """Return an optional check for *module* whose fix installs its pip package."""
    return python_module_check(module, group, False, f"pip install {module}")


def _located(name, locate):
    """Return an optional infer check passing when *locate* returns a path."""
    def fn():
        found = locate()
        if found is not None:
            return CheckResult(State.OK, str(found))
        return CheckResult(State.FAIL, "not found", _INFERENCE_FIX)
    return FunctionCheck(name, "infer", False, fn)


def _sushiai(paths):
    """Return the folder of the SushiAI checkout an inference build uses, or None."""
    source = inference_tool(config.load_tool()).resolve_sushi(paths.root, K_DETECTOR_LIBRARY)
    return source.path if source is not None else None


def _opencv():
    """Return the folder of the OpenCV an inference build links, or None."""
    return find_opencv(default_candidates(config.IS_WINDOWS, provision_home.root()))


def _datasets(paths):
    """Return an optional check passing when a sequence with ground truth exists."""
    def fn():
        counts = {name: len(list(paths.data_root(name).glob("*/gt/gt.txt")))
                  for name in paths.benchmark_names()}
        found = {name: count for name, count in counts.items() if count}
        if found:
            return CheckResult(State.OK, ", ".join(f"{name}: {count} sequence(s)"
                                                   for name, count in found.items()))
        return CheckResult(State.FAIL, f"none found under {paths.benchmarks}", _DATA_FIX)
    return FunctionCheck("datasets", "eval", False, fn)


def st_checks(paths) -> list[Check]:
    """Return every SushiTrack-specific check, grouped as build, infer and eval."""
    return [
        _submodule("eigen", paths, "eigen", "Eigen/Dense", "build", True),
        tool_check("docker", "docker", "build", False, _docker_fix()),
        _located("sushiai", lambda: _sushiai(paths)),
        _located("opencv", _opencv),
        _submodule("TrackEval", paths, "TrackEval",
                   "scripts/run_mot_challenge.py", "eval", False),
        _datasets(paths),
        _python("numpy", "eval"),
        _python("scipy", "eval"),
    ]
