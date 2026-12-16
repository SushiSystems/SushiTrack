# inference_tool.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the dependency fragment of an inference build and the tool settings that read it."""

from __future__ import annotations

from dataclasses import fields
from typing import ClassVar, final

from ..config import ToolSettings

#: The fragment, below the project root, that adds SushiAI and OpenCV to st's libraries.
K_INFERENCE_FRAGMENT = "cli/sushistack.inference.deps.toml"


@final
class InferenceToolSettings(ToolSettings):
    """The ``[tool]`` settings of a build that links SushiAI."""

    fragment: ClassVar[str | None] = K_INFERENCE_FRAGMENT


def inference_tool(tool: ToolSettings) -> ToolSettings:
    """Returns *tool* reading the inference fragment; settings of another type come back as they are."""
    if not isinstance(tool, ToolSettings):
        return tool
    return InferenceToolSettings(**{item.name: getattr(tool, item.name) for item in fields(tool)})
