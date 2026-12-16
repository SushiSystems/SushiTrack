# test_inference_setup.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""What `InferenceSetup` promises: the order of its steps and where it stops."""

from __future__ import annotations

from pathlib import Path
from types import SimpleNamespace

import pytest

from sushitrack_cli.services.inference_setup import InferenceSetup, LibraryCheckout
from sushitrack_cli.services.opencv_install import OpenCvInstall

pytestmark = pytest.mark.small

K_CHAIN = [LibraryCheckout("sushiruntime", Path("/src/sushiruntime"), "sr"),
           LibraryCheckout("sushiai", Path("/src/sushiai"), "sa")]


def _console() -> SimpleNamespace:
    quiet = lambda *_: None
    return SimpleNamespace(header=quiet, info=quiet, success=quiet, error=quiet)


def _setup(ran, chain=K_CHAIN, installed=("sr", "sa", "pipx"), code=0):
    def run(command, cwd):
        ran.append((command, cwd))
        return code

    opencv = OpenCvInstall(lambda: Path("/opencv"), lambda command: 0, is_windows=True)
    return InferenceSetup(Path("/st"), lambda dry_run: chain, opencv, run,
                          lambda name: name if name in installed else None)


def test_inference_setup_runs_sushiai_setup_in_its_checkout():
    ran = []

    code = _setup(ran).run(_console(), dry_run=False, setup_arguments=["--yes"])

    assert code == 0
    assert ran == [(["sa", "setup", "--yes"], Path("/src/sushiai"))]


def test_inference_setup_installs_a_missing_library_cli_with_pipx():
    ran = []

    _setup(ran, installed=("sa", "pipx")).run(_console(), dry_run=False, setup_arguments=[])

    assert ran[0] == (["pipx", "install", str(Path("/src/sushiruntime") / "cli")], None)


def test_inference_setup_stops_when_a_cli_is_missing_and_pipx_is_too():
    ran = []

    code = _setup(ran, installed=("sa",)).run(_console(), dry_run=False, setup_arguments=[])

    assert (code, ran) == (1, [])


def test_inference_setup_returns_the_code_of_a_failing_sushiai_setup():
    code = _setup([], code=7).run(_console(), dry_run=False, setup_arguments=[])

    assert code == 7


def test_inference_setup_dry_run_runs_nothing():
    ran = []

    code = _setup(ran, installed=("pipx",)).run(_console(), dry_run=True, setup_arguments=[])

    assert (code, ran) == (0, [])


def test_inference_setup_fails_when_the_pins_cannot_be_fetched():
    code = _setup([], chain=None).run(_console(), dry_run=False, setup_arguments=[])

    assert code == 1


@pytest.mark.parametrize(("is_windows", "conda"), [(True, None), (False, "/bin/conda")])
def test_opencv_install_fails_without_running_anything_when_it_has_no_source(is_windows, conda):
    ran = []
    install = OpenCvInstall(lambda: None, lambda command: ran.append(command) or 0, is_windows,
                            lambda name: conda)

    assert (install.ensure(_console(), dry_run=False), ran) == (False, [])


def test_opencv_install_creates_the_conda_environment_when_none_is_found():
    ran: list[list[str]] = []
    install = OpenCvInstall(lambda: Path("/found") if ran else None,
                            lambda command: ran.append(command) or 0, True, lambda name: "conda")

    assert install.ensure(_console(), dry_run=False)
    assert ran == [["conda", "create", "-y", "-n", "sushitrack", "-c", "conda-forge",
                    "--override-channels", "libopencv=4.13"]]
