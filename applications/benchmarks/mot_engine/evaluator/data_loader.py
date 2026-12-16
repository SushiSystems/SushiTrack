# data_loader.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""File loader for MOT Challenge data and prediction files."""

import os
from dataclasses import dataclass
from pathlib import Path
from typing import List, Optional

import messages as console
from benchmark_spec import BenchmarkSpec, load_benchmark_spec


@dataclass
class Detection:
    """
    @brief Data structure for object bounding box.
    @var id     Identity identifier.
    @var bbox   Coordinates [x, y, w, h] in pixels.
    @var ignore Flag for exclusion from scoring.
    @var role   Classification role (valid, distractor, zero_marked).
    @var score  Confidence score.
    """
    id:     int
    bbox:   List[float]
    ignore: bool  = False
    role:   str   = "valid"
    score:  float = 1.0


#: @brief Identifier for the pedestrian class in MOT Challenge datasets.
PEDESTRIAN_CLASS         = 1

#: @brief Set of class IDs considered distractors in MOT17.
DISTRACTOR_CLASSES_MOT17 = {2, 7, 8, 12}

#: @brief Set of class IDs considered distractors in MOT20.
DISTRACTOR_CLASSES_MOT20 = {2, 6, 7, 8, 12}


def _detect_benchmark(filepath: str) -> str:
    """
    @brief Identifies MOT17 or MOT20 benchmark from path.
    @param filepath Path to data file.
    @return Benchmark identifier string.
    """
    if "MOT20" in filepath.upper():
        return "MOT20"
    return "MOT17"


def _report_skipped(filepath: str, skipped: int, rows: int) -> None:
    """
    @brief Warns that rows of a file were skipped.
    @param filepath Path to the file.
    @param skipped Rows with fewer than six fields.
    @param rows Rows read.
    """
    if skipped:
        console.warn(f"{filepath}: skipped {skipped} of {rows} rows with fewer than six fields")


def load_gt_file(filepath: str, spec: Optional[BenchmarkSpec] = None) -> dict:
    """
    @brief Parses MOTChallenge ground-truth file using BenchmarkSpec class rules.
    @param filepath Path to ground-truth file.
    @param spec Optional BenchmarkSpec; inferred from benchmark.json or sequence name when omitted.
    @return Frame identifier mapping to Detection lists.
    """
    data: dict = {}
    if not os.path.exists(filepath):
        console.warn(f"{filepath} does not exist; it holds no rows")
        return data
    rows = 0
    skipped = 0

    gt_path = Path(filepath).resolve()
    seq_name = gt_path.parent.parent.name if gt_path.parent.name == "gt" else gt_path.parent.name
    effective_spec = spec
    if effective_spec is None:
        data_root = gt_path.parent.parent.parent if gt_path.parent.name == "gt" else gt_path.parent.parent
        effective_spec = load_benchmark_spec(data_root)
    valid_classes, distractors = effective_spec.classes_for_sequence(seq_name)

    with open(filepath, "r", encoding="utf-8") as f:
        for line in f:
            parts = line.strip().split(",")
            rows += 1
            if len(parts) < 6:
                skipped += 1
                continue

            frame  = int(parts[0])
            obj_id = int(float(parts[1]))
            x, y, w, h = map(float, parts[2:6])

            conf = float(parts[6]) if len(parts) >= 7 else 1.0
            cls  = int(float(parts[7])) if len(parts) >= 8 else PEDESTRIAN_CLASS

            if conf == 0:
                role = "zero_marked"
            elif cls in distractors:
                role = "distractor"
            elif valid_classes is not None and cls not in valid_classes:
                role = "zero_marked"
            else:
                role = "valid"

            data.setdefault(frame, []).append(Detection(
                id=obj_id,
                bbox=[x, y, w, h],
                ignore=(role != "valid"),
                role=role,
            ))

    _report_skipped(filepath, skipped, rows)
    return data


def load_pred_file(filepath: str) -> dict:
    """
    @brief Parses tracker prediction file.
    @param filepath Path to prediction file.
    @return Frame identifier mapping to Detection lists.
    """
    data: dict = {}
    if not os.path.exists(filepath):
        console.warn(f"{filepath} does not exist; it holds no rows")
        return data
    rows = 0
    skipped = 0

    with open(filepath, "r", encoding="utf-8") as f:
        for line in f:
            parts = line.strip().split(",")
            rows += 1
            if len(parts) < 6:
                skipped += 1
                continue

            frame  = int(parts[0])
            obj_id = int(float(parts[1]))
            x, y, w, h = map(float, parts[2:6])
            conf = float(parts[6]) if len(parts) >= 7 else 1.0

            data.setdefault(frame, []).append(Detection(
                id=obj_id,
                bbox=[x, y, w, h],
                score=conf,
            ))

    _report_skipped(filepath, skipped, rows)
    return data
