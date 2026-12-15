# test_conformance.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests which checker `st check` starts, and what its report counts."""

from __future__ import annotations

import sys

import pytest
from sushicore.command_surface import CheckRequest

from sushitrack_cli.services.conformance import RepositoryChecks, count_findings

pytestmark = pytest.mark.medium


def _check(session, tmp_path, **options) -> int:
    """Runs the service over *tmp_path* with the request *options*."""
    return RepositoryChecks(lambda: tmp_path).check(
        CheckRequest(obj=session.workspace, **options))


def test_no_rule_runs_every_checker(session, tmp_path):
    """Starts the shared checker runner over the checkout."""
    assert _check(session, tmp_path) == 0

    assert session.commands == [[sys.executable, "-m", "sushicore.tools", "check", str(tmp_path)]]


@pytest.mark.parametrize("rule", ["docs_truth", "check_docs_truth"])
def test_a_rule_runs_its_checker_alone(rule, session, tmp_path):
    """Takes a rule with or without the `check_` prefix."""
    assert _check(session, tmp_path, rule=rule) == 0

    assert session.commands == [[
        sys.executable, "-m", "sushicore.tools.documentation.check_docs_truth", str(tmp_path)]]


def test_an_unknown_rule_starts_nothing(session, tmp_path):
    """Exits 2 and lists the rules there are."""
    assert _check(session, tmp_path, rule="nonsense") == 2

    assert session.commands == []
    assert session.said("docs_truth")


def test_a_failing_checker_fails_the_command(session, tmp_path):
    """Hands the checker's exit code back when no report was asked for."""
    session.runner.script(exit_code=1)

    assert _check(session, tmp_path, rule="docs_truth") == 1


def test_a_report_counts_the_findings_and_does_not_fail(session, tmp_path):
    """Prints the number of lines of each failed checker and exits 0."""
    session.runner.script(exit_code=1, lines=(
        "== documentation/check_docs_truth.py", "a.md:3: stale", "b.md:9: stale",
        "failed: documentation/check_docs_truth.py"))

    assert _check(session, tmp_path, report=True) == 0

    assert session.said("documentation/check_docs_truth.py 2 findings")


def test_count_findings_uses_the_fallback_name_without_a_heading():
    """Counts a single checker's output under the name it was run as."""
    assert count_findings("a.md:3: stale\n\nb.md:9: stale\n", "one") == {"one": 2}
