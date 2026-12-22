#!/usr/bin/env python3
"""Shared parser for src/data/*.party trainer definitions.

The generator scripts must not depend on build artifacts such as the generated
trainers_frlg.h.  This module reads the source .party file directly and maps
the displayed species names to SPECIES_* constants from the current repo.
"""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def load_species_map(root=None):
    root = Path(root) if root is not None else ROOT
    text = (root / "include/constants/species.h").read_text(encoding="utf-8", errors="replace")
    species = {}
    for match in re.finditer(r"^\s*#define\s+(SPECIES_[A-Z0-9_]+)\s+\d+", text, re.M):
        const = match.group(1)
        key = re.sub(r"[^a-z0-9]", "", const[len("SPECIES_"):].lower())
        species[key] = const
    # Form/base aliases such as SPECIES_DUDUNSPARCE -> SPECIES_DUDUNSPARCE_TWO_SEGMENT
    # are numeric defines indirectly; parties use the short name, so expose the
    # alias key as well without overriding canonical numeric spellings.
    for match in re.finditer(r"^\s*#define\s+(SPECIES_[A-Z0-9_]+)\s+(SPECIES_[A-Z0-9_]+)\b", text, re.M):
        const = match.group(1)
        key = re.sub(r"[^a-z0-9]", "", const[len("SPECIES_"):].lower())
        species.setdefault(key, const)
    return species


def _normalize_species_name(name, species_map):
    candidate = name.split(" @ ")[0].strip()
    # Strip optional gender suffix used by some HnS party entries.
    candidate = re.sub(r"\s*\([MF]\)\s*$", "", candidate).strip()
    key = re.sub(r"[^a-z0-9]", "", candidate.lower())
    if key in species_map:
        return species_map[key]
    # Expansion names some alternate forms without the form suffix in parties.
    for suffix in ("normal", "incarnate", "midday", "solo", "red"):
        if key + suffix in species_map:
            return species_map[key + suffix]
    return None


def parse_party(path, root=None):
    """Return [{'id': 'TRAINER_X', 'species': ['SPECIES_...', ...]}, ...].

    Preserves file order, including the leading TRAINER_NONE block when present.
    Unknown non-field species lines raise an error instead of being silently
    dropped, so a new party format cannot corrupt trainer/deck matching.
    """
    root = Path(root) if root is not None else ROOT
    species_map = load_species_map(root)
    text = Path(path).read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")
    blocks = re.split(r"\n(?==== )", text)
    trainers = []
    for block in blocks:
        match = re.match(r"^=== (TRAINER_[A-Z0-9_]+) ===", block)
        if not match:
            continue
        species = []
        for raw_line in block.splitlines()[1:]:
            line = raw_line.strip()
            if not line or line.startswith("==="):
                continue
            if ":" in line or line.startswith("//") or line.startswith("- "):
                continue
            if line.endswith(" Nature"):
                continue
            const = _normalize_species_name(line, species_map)
            if const is None:
                raise ValueError(
                    f"Unrecognized species line {line!r} in {Path(path).name} block {match.group(1)}"
                )
            species.append(const)
        trainers.append({"id": match.group(1), "species": species})
    return trainers
