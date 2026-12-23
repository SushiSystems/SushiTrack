# inference_setup.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Provisions what `st build --inference` needs beyond a plain build: SushiAI and OpenCV."""

from __future__ import annotations

import shutil
import subprocess
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path
from typing import final

from sushicore import deps_fragment
from sushicore.provision import home as provision_home
from sushicore.provision import sushi_setup, sushi_sources
from sushicore.provision.dependency_home import DEFAULT_HOME
from sushicore.provision.git_client import GitClient, IGitClient
from sushicore.provision.install_context import InstallContext
from sushicore.provision.pin_chain import walk

from ..opencv_location import default_candidates, find_opencv
from .inference_tool import K_INFERENCE_FRAGMENT
from .opencv_install import OpenCvInstall

#: The library an inference build links directly; its own setup provisions what it builds with.
K_DETECTOR_LIBRARY = "sushiai"

#: Seconds to wait for another process that is fetching into the same home.
K_FETCH_TIMEOUT = 600.0


@dataclass(frozen=True, slots=True)
class LibraryCheckout:
    """One library of the inference chain: where its source is and the command that builds it."""

    name: str
    path: Path
    cli: str


def run_inherited(command: list[str], cwd: Path | None = None) -> int:
    """Runs *command* on the caller's terminal and returns its exit code."""
    return subprocess.run(command, cwd=cwd, check=False).returncode


@final
class InferenceSetup:
    """Fetches SushiAI and the libraries below it, installs their CLIs and provisions them.

    Args:
        root: The SushiTrack checkout.
        checkouts: Fetches what is missing and returns the chain's checkouts, or None on failure.
        opencv: Makes OpenCV available.
        which: Resolves a program name to its path, or None.
        run: Runs a command line in a folder and returns its exit code.
    """

    def __init__(self, root: Path,
                 checkouts: Callable[[bool], list[LibraryCheckout] | None],
                 opencv: OpenCvInstall,
                 run: Callable[[list[str], Path | None], int] = run_inherited,
                 which: Callable[[str], str | None] = shutil.which) -> None:
        self._root = root
        self._checkouts = checkouts
        self._opencv = opencv
        self._run = run
        self._which = which

    def run(self, console, dry_run: bool, setup_arguments: list[str]) -> int:
        """Provisions the inference build and returns the exit code.

        Args:
            setup_arguments: Options handed on to SushiAI's own `setup`, such as `--yes`.
        """
        console.header("Inference setup")
        chain = self._checkouts(dry_run)
        if chain is None:
            return 1
        for library in chain:
            if not self._ensure_cli(console, library, dry_run):
                return 1
        detector = next((item for item in chain if item.name == K_DETECTOR_LIBRARY), None)
        if detector is None:
            if not dry_run:
                console.error(f"{K_DETECTOR_LIBRARY} was not found after fetching its pin.")
                return 1
        elif not dry_run:
            console.info(f"Provisioning SushiAI in {detector.path}")
            code = self._run([detector.cli, "setup", *setup_arguments], detector.path)
            if code != 0:
                return code
        if not self._opencv.ensure(console, dry_run):
            return 1
        console.success("Ready. Build it with: st build --inference -t release")
        return 0

    def _ensure_cli(self, console, library: LibraryCheckout, dry_run: bool) -> bool:
        """Installs the command line of *library* with pipx when it is not on PATH."""
        if not library.cli or self._which(library.cli):
            return True
        pipx = self._which("pipx")
        if not pipx:
            console.error(f"'{library.cli}' builds {library.name} and is not installed, and pipx "
                          f"is not on PATH. Install pipx, then run this again.")
            return False
        command = [pipx, "install", str(library.path / "cli")]
        console.info(f"Installing '{library.cli}', which builds {library.name}")
        if dry_run:
            console.info(" ".join(command))
            return True
        if self._run(command, None) != 0:
            console.error(f"pipx could not install {library.path / 'cli'}; its output is above.")
            return False
        return True


def fetch_checkouts(root: Path, tool, consumer: str, program: str, console,
                    git: IGitClient) -> Callable[[bool], list[LibraryCheckout] | None]:
    """Returns a function that fetches the inference chain of *root* and lists its checkouts."""

    def fetch(dry_run: bool) -> list[LibraryCheckout] | None:
        pins = deps_fragment.pins_at(root / K_INFERENCE_FRAGMENT)
        context = InstallContext(cfg=tool, consumer=consumer, program=program, dry_run=dry_run,
                                 home=DEFAULT_HOME)
        if not sushi_setup.prepare(context, root, pins, git, K_FETCH_TIMEOUT, console):
            return None
        chain: list[LibraryCheckout] = []
        for pin in walk(consumer, root, pins).pins:
            source = sushi_sources.resolve(root, pin.name, pin.version)
            if source is None:
                continue
            fragment = deps_fragment.read_present(source.path / "cli" / "sushistack.deps.toml")
            chain.append(LibraryCheckout(pin.name, source.path, fragment.cli if fragment else ""))
        return chain

    return fetch


def inference_setup(root: Path, tool, consumer: str, program: str, console) -> InferenceSetup:
    """Returns the setup of *root* wired to git, conda and the real processes."""
    deps_home = provision_home.root(home=DEFAULT_HOME)
    opencv = OpenCvInstall(
        lambda: find_opencv(default_candidates(tool.is_windows, deps_home)),
        lambda command: run_inherited(command), tool.is_windows)
    checkouts = fetch_checkouts(root, tool, consumer, program, console, GitClient(console=console))
    return InferenceSetup(root, checkouts, opencv)
