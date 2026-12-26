#!/usr/bin/env python3
"""Resolve species display data used to deduplicate TCG card names.

TCG cards whose printed name is just the species name store ``.name = NULL``
and derive their uppercase display name from ``gSpeciesInfo[].speciesName``
at runtime, matching the HnS non-TCG tables.  Variant cards (Dark Charizard,
Alolan Diglett, Trainer cards, and mismatched special names) keep an explicit
name string.
"""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

_SPECIES_NAME_RE = re.compile(r'\.speciesName\s*=\s*_\("([^"]*)"\)')
_SPECIES_ENTRY_RE = re.compile(
    r"\[(SPECIES_[A-Z0-9_]+)\]\s*=\s*\{(.*?)\n    \},", re.S
)
_SPECIES_ALIAS_RE = re.compile(
    r"#define\s+(SPECIES_[A-Z0-9_]+)\s+(SPECIES_[A-Z0-9_]+)\b"
)
_SPECIES_MACRO_CALL_RE = re.compile(
    r"\[(SPECIES_[A-Z0-9_]+)\]\s*=\s*([A-Z_][A-Z0-9_]*)\s*\("
)
_CACHE = {}


def load_species_names(root=None):
    """Return ``{species_constant_or_alias: speciesName}``."""
    root = Path(root) if root is not None else ROOT
    key = str(root)
    if key in _CACHE:
        return _CACHE[key]

    aliases = {}
    species_h = root / "include/constants/species.h"
    for line in species_h.read_text(encoding="utf-8", errors="replace").splitlines():
        match = _SPECIES_ALIAS_RE.match(line)
        if match:
            aliases[match.group(1)] = match.group(2)

    names = {}
    macro_names = {}
    files = [root / "src/data/pokemon/species_info.h"] + sorted(
        (root / "src/data/pokemon/species_info").glob("*.h")
    )
    for path in files:
        text = path.read_text(encoding="utf-8", errors="replace")
        for match in _SPECIES_ENTRY_RE.finditer(text):
            name_match = _SPECIES_NAME_RE.search(match.group(2))
            if name_match:
                names[match.group(1)] = name_match.group(1)

        # Some families (e.g. Unown) define entries through a helper macro.
        lines = text.splitlines()
        line_index = 0
        while line_index < len(lines):
            line = lines[line_index]
            if re.match(r"\s*#define\s+\w+\(", line):
                chunk = [line]
                while chunk[-1].rstrip().endswith("\\") and line_index + 1 < len(lines):
                    line_index += 1
                    chunk.append(lines[line_index])
                joined = "\n".join(chunk)
                define_match = re.match(r"\s*#define\s+(\w+)\(", joined)
                name_match = _SPECIES_NAME_RE.search(joined)
                if define_match and name_match:
                    macro_names[define_match.group(1)] = name_match.group(1)
            line_index += 1

        for match in _SPECIES_MACRO_CALL_RE.finditer(text):
            macro_name = match.group(2)
            if macro_name in macro_names:
                names[match.group(1)] = macro_names[macro_name]

    resolved = dict(names)
    for alias, target in aliases.items():
        current = target
        seen = set()
        while current in aliases and current not in seen:
            seen.add(current)
            current = aliases[current]
        if current in names:
            resolved[alias] = names[current]
    _CACHE[key] = resolved
    return resolved


def tcg_upper_ascii(name):
    """Uppercase ASCII letters only, matching HnS's POKéMON-style names."""
    return "".join(
        chr(ord(char) - 32) if "a" <= char <= "z" else char for char in name
    )


def tcg_species_display_name(name):
    """Mirror TcgCard_GetName's canonical uppercase species display name."""
    return tcg_upper_ascii(name)


def normalize_gender_glyphs(name):
    """Accept legacy ASCII NidoranF/NidoranM card labels for dedup matching."""
    return name.replace("♀", "F").replace("♂", "M")


def is_species_derived_card_name(species_symbol, card_name, names=None):
    if not card_name:
        return False
    if names is None:
        names = load_species_names()
    species_name = names.get(species_symbol)
    if not species_name:
        return False
    display = tcg_species_display_name(species_name)
    candidate = tcg_upper_ascii(card_name)
    return candidate == display or candidate == normalize_gender_glyphs(display)
