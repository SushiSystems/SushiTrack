# benchmark_spec.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Owns the versioned `benchmark.json` manifest schema and defaults for MOT evaluation."""

from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path
from typing import final

#: Current `benchmark.json` format version written and accepted by this module.
K_BENCHMARK_FORMAT_VERSION = 1

#: Allowed top-level keys of `benchmark.json` format_version 1.
K_ALLOWED_KEYS = frozenset({
    "format_version",
    "name",
    "evaluator",
    "default_fps",
    "valid_classes",
    "distractor_classes",
    "detector_tags",
})

#: Default private detector suffixes recognised when `benchmark.json` omits `detector_tags`.
K_DEFAULT_PRIVATE_TAGS: tuple[str, ...] = ("SUSHIAI", "ULTRALYTICS", "DARKNET", "YOLOX")

#: Default public detector suffixes recognised when `benchmark.json` omits `detector_tags`.
K_DEFAULT_PUBLIC_TAGS: tuple[str, ...] = ("DPM", "FRCNN", "SDP")

#: MOT17 pedestrian class and distractor class sets.
K_MOT17_VALID_CLASSES: frozenset[int] = frozenset({1})
K_MOT17_DISTRACTOR_CLASSES: frozenset[int] = frozenset({2, 7, 8, 12})

#: MOT20 pedestrian class and distractor class sets.
K_MOT20_VALID_CLASSES: frozenset[int] = frozenset({1})
K_MOT20_DISTRACTOR_CLASSES: frozenset[int] = frozenset({2, 6, 7, 8, 12})


class BenchmarkFormatError(ValueError):
    """Raised when `benchmark.json` is malformed or has an unsupported format_version."""


@final
@dataclass(frozen=True, slots=True)
class BenchmarkSpec:
    """Parsed benchmark metadata governing class filtering, detector tags and evaluator name."""

    name: str
    evaluator: str = "generic_2d"
    default_fps: int = 30
    #: Valid class IDs to score; None means every non-distractor row with conf != 0 is valid.
    valid_classes: frozenset[int] | None = None
    distractor_classes: frozenset[int] = frozenset()
    private_detector_tags: tuple[str, ...] = K_DEFAULT_PRIVATE_TAGS
    public_detector_tags: tuple[str, ...] = K_DEFAULT_PUBLIC_TAGS
    explicit: bool = False

    def is_private_sequence(self, sequence_name: str) -> bool:
        """Return True when *sequence_name* ends with a configured private detector tag."""
        upper = sequence_name.upper()
        return any(upper.endswith(tag.upper()) for tag in self.private_detector_tags)

    def classes_for_sequence(self, sequence_name: str) -> tuple[frozenset[int] | None, frozenset[int]]:
        """Return `(valid_classes, distractor_classes)` for *sequence_name*."""
        if self.explicit:
            return self.valid_classes, self.distractor_classes
        upper = sequence_name.upper()
        if upper.startswith("MOT20"):
            return K_MOT20_VALID_CLASSES, K_MOT20_DISTRACTOR_CLASSES
        if upper.startswith("MOT17"):
            return K_MOT17_VALID_CLASSES, K_MOT17_DISTRACTOR_CLASSES
        return None, frozenset()

    def benchmark_label_for_sequence(self, sequence_name: str) -> str:
        """Return the TrackEval benchmark group name for *sequence_name*."""
        if self.explicit:
            return self.name
        upper = sequence_name.upper()
        if upper.startswith("MOT20"):
            return "MOT20"
        if upper.startswith("MOT17"):
            return "MOT17"
        return self.name or "CUSTOM"


def load_benchmark_spec(data_root: str | Path, fallback_name: str = "") -> BenchmarkSpec:
    """Load `<data_root>/benchmark.json` when present, or return backward-compatible defaults.

    Raises:
        BenchmarkFormatError: The file is invalid JSON, carries an unsupported `format_version`,
            contains unknown keys, or has wrong field types.
    """
    root = Path(data_root)
    manifest = root / "benchmark.json"
    default_name = fallback_name or root.name or "custom"
    if not manifest.is_file():
        return BenchmarkSpec(name=default_name, explicit=False)

    try:
        raw = json.loads(manifest.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        raise BenchmarkFormatError(f"{manifest}: invalid JSON: {exc}") from exc

    if not isinstance(raw, dict):
        raise BenchmarkFormatError(f"{manifest}: root value must be a JSON object")

    version = raw.get("format_version")
    if not isinstance(version, int) or isinstance(version, bool):
        raise BenchmarkFormatError(f"{manifest}: 'format_version' must be an integer")
    if version != K_BENCHMARK_FORMAT_VERSION:
        raise BenchmarkFormatError(
            f"{manifest}: unsupported format_version {version}; "
            f"this build supports format_version {K_BENCHMARK_FORMAT_VERSION}")

    unknown = sorted(set(raw.keys()) - K_ALLOWED_KEYS)
    if unknown:
        raise BenchmarkFormatError(f"{manifest}: unknown key(s): {', '.join(unknown)}")

    name = raw.get("name", default_name)
    if not isinstance(name, str) or not name.strip():
        raise BenchmarkFormatError(f"{manifest}: 'name' must be a non-empty string")

    evaluator = raw.get("evaluator", "generic_2d")
    if not isinstance(evaluator, str) or not evaluator.strip():
        raise BenchmarkFormatError(f"{manifest}: 'evaluator' must be a non-empty string")

    default_fps = raw.get("default_fps", 30)
    if not isinstance(default_fps, int) or isinstance(default_fps, bool) or default_fps <= 0:
        raise BenchmarkFormatError(f"{manifest}: 'default_fps' must be a positive integer")

    valid_raw = raw.get("valid_classes")
    if valid_raw is None:
        valid_classes = None
    elif isinstance(valid_raw, list) and all(isinstance(v, int) and not isinstance(v, bool) for v in valid_raw):
        valid_classes = frozenset(valid_raw)
    else:
        raise BenchmarkFormatError(f"{manifest}: 'valid_classes' must be a list of integers or null")

    distractor_raw = raw.get("distractor_classes", [])
    if isinstance(distractor_raw, list) and all(
        isinstance(v, int) and not isinstance(v, bool) for v in distractor_raw
    ):
        distractor_classes = frozenset(distractor_raw)
    else:
        raise BenchmarkFormatError(f"{manifest}: 'distractor_classes' must be a list of integers")

    tags_raw = raw.get("detector_tags", {})
    if not isinstance(tags_raw, dict):
        raise BenchmarkFormatError(f"{manifest}: 'detector_tags' must be an object")
    unknown_tags = sorted(set(tags_raw.keys()) - {"private", "public"})
    if unknown_tags:
        raise BenchmarkFormatError(
            f"{manifest}: unknown detector_tags key(s): {', '.join(unknown_tags)}")

    private_raw = tags_raw.get("private", list(K_DEFAULT_PRIVATE_TAGS))
    public_raw = tags_raw.get("public", list(K_DEFAULT_PUBLIC_TAGS))
    if not (isinstance(private_raw, list) and all(isinstance(t, str) and t for t in private_raw)):
        raise BenchmarkFormatError(f"{manifest}: 'detector_tags.private' must be a list of strings")
    if not (isinstance(public_raw, list) and all(isinstance(t, str) and t for t in public_raw)):
        raise BenchmarkFormatError(f"{manifest}: 'detector_tags.public' must be a list of strings")

    return BenchmarkSpec(
        name=name.strip(),
        evaluator=evaluator.strip(),
        default_fps=default_fps,
        valid_classes=valid_classes,
        distractor_classes=distractor_classes,
        private_detector_tags=tuple(private_raw),
        public_detector_tags=tuple(public_raw),
        explicit=True,
    )
