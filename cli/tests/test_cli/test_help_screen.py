# test_help_screen.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests that st's help screen groups its commands under the shared panels, in order."""

from __future__ import annotations

from importlib.util import find_spec

from typer.testing import CliRunner

import pytest

from sushitrack_cli.cli import app

pytestmark = pytest.mark.medium

K_GROUPS = {
    "Build": ["build", "test", "check", "clean", "package", "docs"],
    "Run": ["run", "bench"],
    "Tracking": ["eval", "infer", "model"],
    "Environment": ["setup", "doctor", "link", "unlink", "config", "env", "where", "status",
                    "container"],
    "Records": ["backlog", "design"],
}


def _run(*args: str) -> str:
    result = CliRunner().invoke(app, list(args))
    assert result.exit_code == 0, result.output
    return result.output


def _commands_by_heading(page: str) -> dict[str, list[str]]:
    """The first word of each command row, keyed by the heading printed above it."""
    grouped: dict[str, list[str]] = {}
    heading = ""
    for line in page.splitlines():
        stripped = line.strip()
        if line and not line.startswith(" "):
            heading = stripped
            grouped[heading] = []
        elif line.startswith("  ") and stripped and heading:
            grouped[heading].append(stripped.split()[0])
    return grouped


def test_map_is_listed_exactly_when_sushicore_carries_it():
    """`st map` sits under Records with a sushicore that has the dependency map, else nowhere."""
    records = _commands_by_heading(_run("--help"))["Records"]
    assert ("map" in records) == (find_spec("sushicore.map") is not None)


def test_root_help_lists_the_groups_in_order():
    lines = [line.rstrip() for line in _run("--help").splitlines()]
    positions = [lines.index(heading) for heading in K_GROUPS if heading in lines]
    assert positions == sorted(positions)
    assert len(positions) == len(K_GROUPS)


def test_every_command_sits_under_its_own_group():
    grouped = _commands_by_heading(_run("--help"))
    for heading, names in K_GROUPS.items():
        assert set(grouped.get(heading, [])) >= set(names)


def test_a_bare_invocation_prints_the_same_page():
    result = CliRunner().invoke(app, [])
    assert result.output.strip() == _run("--help").strip()


@pytest.mark.parametrize("word", ["container", "docker"])
def test_the_container_sub_app_draws_its_own_page_under_both_words(word):
    """Draws the sub-application's help page for `container` and for `docker`."""
    out = _run(word, "--help")
    assert "build" in out and "run" in out
