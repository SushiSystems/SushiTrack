# conformance.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Runs the checkers of the repository for `st check`."""

from __future__ import annotations

import importlib.util
import sys
from collections.abc import Callable
from pathlib import Path

from sushicore.command_surface import CheckRequest

from ..workspace import current_workspace


def shared_checkers() -> dict[str, str]:
    """Returns the module of each shared checker, by the name `--rule` takes.

    The checkers are found as files: importing sushicore's runner of them reads the settings of
    the working directory, which `st --help` outside a checkout does not have.
    """
    spec = importlib.util.find_spec("sushicore.tools")
    folders = spec.submodule_search_locations if spec is not None else None
    return {path.stem.removeprefix("check_"): f"sushicore.tools.{path.parent.name}.{path.stem}"
            for folder in folders or ()
            for path in sorted(Path(folder).glob("*/check_*.py"))}


def count_findings(output: str, fallback: str) -> dict[str, int]:
    """Returns the printed lines of each failed checker in *output*, by checker name.

    Args:
        output: What the checker run printed.
        fallback: The name the lines count under when the output carries no `== name` heading.
    """
    counts: dict[str, int] = {}
    current = fallback
    for line in output.splitlines():
        if line.startswith("== "):
            current = line[3:].strip()
            counts.setdefault(current, 0)
        elif line.strip() and not line.startswith(("failed:", "clean:")):
            counts[current] = counts.get(current, 0) + 1
    return counts


class RepositoryChecks:
    """Serves `st check`: every checker of the repository, or the one `--rule` names.

    Args:
        project_root: Returns the root of the checkout the process runs in.
    """

    __slots__ = ("_project_root",)

    def __init__(self, project_root: Callable[[], Path]) -> None:
        self._project_root = project_root

    def check(self, request: CheckRequest) -> int:
        """Runs the checkers *request* selects and returns the exit code; a report returns 0."""
        space = request.obj or current_workspace()
        root = Path(self._project_root())
        command = [sys.executable, "-m", "sushicore.tools", "check", str(root)]
        name = "check"
        if request.rule is not None:
            checkers = shared_checkers()
            name = request.rule.removeprefix("check_")
            if name not in checkers:
                space.console.error(
                    f"Unknown rule '{request.rule}'. Available: {', '.join(sorted(checkers))}.")
                return 2
            command = [sys.executable, "-m", checkers[name], str(root)]

        if not request.report:
            return space.runner.run(command, root)

        code, out, err = space.runner.capture(command, cwd=root, encoding="utf-8")
        counts = count_findings(out + err, name) if code != 0 else {}
        for rule, count in counts.items():
            space.console.info(f"{rule} {count} findings")
        if not counts:
            space.console.success("No findings.")
        return 0
