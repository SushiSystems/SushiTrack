# aliases.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Holds the old spellings st still answers to, each with its last day."""

from __future__ import annotations

from datetime import date

from sushicore.aliases import Alias, AliasTable

from .config import PROFILE

#: The last day every transitional spelling works.
K_REMOVED_AFTER = date(2027, 3, 25)

#: The table st registers its old command words through.
ALIASES = AliasTable(PROFILE.program, (
    Alias("st run --select", "st run --pick", K_REMOVED_AFTER),
    Alias("st build --deploy", "st package", K_REMOVED_AFTER),
    Alias("st deploy", "st package", K_REMOVED_AFTER),
    Alias("st paths", "st where", K_REMOVED_AFTER),
    Alias("st docker build", "st container build", K_REMOVED_AFTER),
    Alias("st docker run", "st container run", K_REMOVED_AFTER),
))
