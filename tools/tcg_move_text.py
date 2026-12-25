#!/usr/bin/env python3
"""Lookup helpers for the canonical TCG move names/descriptions.

Card attacks that display the same name (ignoring case, spaces and punctuation)
as their assigned move in ``src/data/moves_info.h`` store ``move*Name = NULL``
and use the move table's name.  Descriptions are only shared when the text is
exactly identical; distinct card-specific descriptions stay on the card.
"""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
_CACHE = {}


def unescape_c(text):
    return re.sub(
        r"\\(.)",
        lambda m: {"n": "\n", '"': '"', "'": "'", "\\": "\\"}.get(m.group(1), m.group(0)),
        text,
    )


def _string_literal_body(expr):
    parts = re.findall(r'"((?:\\.|[^"\\])*)"', expr, re.S)
    return "".join(parts)


def load_move_text(root=None):
    """Return ``{MOVE_CONST: {"name": str, "description": str|None}}``."""
    root = Path(root) if root is not None else ROOT
    key = str(root)
    if key in _CACHE:
        return _CACHE[key]

    text = (root / "src/data/moves_info.h").read_text(encoding="utf-8", errors="replace")
    # Shared description/named string arrays like `static const u8 sX[] = _("...");`
    shared_strings = {}
    for match in re.finditer(
        r'static const u8 (s[A-Za-z0-9_]+)\[\]\s*=\s*_\(\s*((?:"(?:\\.|[^"\\])*"\s*)+)\);',
        text,
        re.S,
    ):
        shared_strings[match.group(1)] = unescape_c(_string_literal_body(match.group(2)))

    moves = {}
    starts = list(re.finditer(r"^\s*\[(MOVE_[A-Z0-9_]+)\]\s*=", text, re.M))
    for index, start in enumerate(starts):
        body = text[start.end(): starts[index + 1].start() if index + 1 < len(starts) else len(text)]
        name = None
        name_match = re.search(
            r'\.name\s*=\s*(?:COMPOUND_STRING\(\s*((?:"(?:\\.|[^"\\])*"\s*)+)\)|_\(\s*((?:"(?:\\.|[^"\\])*"\s*)+)\))',
            body,
            re.S,
        )
        if name_match:
            name = unescape_c(_string_literal_body(name_match.group(1) or name_match.group(2)))
        description = None
        desc_compound = re.search(
            r'\.description\s*=\s*COMPOUND_STRING\(\s*((?:"(?:\\.|[^"\\])*"\s*)+)\)',
            body,
            re.S,
        )
        if desc_compound:
            description = unescape_c(_string_literal_body(desc_compound.group(1)))
        else:
            desc_symbol = re.search(r"\.description\s*=\s*(s[A-Za-z0-9_]+)\s*,", body)
            if desc_symbol:
                description = shared_strings.get(desc_symbol.group(1))
        moves[start.group(1)] = {"name": name, "description": description}

    _CACHE[key] = moves
    return moves


def normalize_move_name(name):
    """Compare move names ignoring case, spaces, hyphens and punctuation."""
    return "".join(ch.lower() for ch in name if ch.isalnum())


def can_use_move_table_name(move_const, card_name, moves=None):
    if not card_name or not move_const or move_const in ("MOVE_NONE", "MOVE_RETREAT"):
        return False
    if moves is None:
        moves = load_move_text()
    move = moves.get(move_const)
    if move is None or not move["name"]:
        return False
    return normalize_move_name(card_name) == normalize_move_name(move["name"])


def can_use_move_table_description(move_const, card_desc, moves=None):
    if not card_desc or not move_const or move_const in ("MOVE_NONE", "MOVE_RETREAT"):
        return False
    if moves is None:
        moves = load_move_text()
    move = moves.get(move_const)
    if move is None or move["description"] is None:
        return False
    return unescape_c(card_desc) == move["description"]
