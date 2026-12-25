#!/usr/bin/env python3
"""Lookup helpers for TCG Trainer/item card names and descriptions.

Trainer/Item cards that reuse the TCG ``gItemsInfo`` entry reachable through
``equivItemId`` store NULL text on the card and read the item table at runtime.
The 6 Trainer cards whose item entry has unrelated text, and all Pokemon cards
with card-specific details, keep explicit strings.
"""

import re
from pathlib import Path

from tcg_move_text import normalize_move_name, unescape_c

ROOT = Path(__file__).resolve().parent.parent
_CACHE = {}


def _same_name(left, right):
    return bool(left and right) and normalize_move_name(left) == normalize_move_name(right)


def load_items(root=None):
    """Return ``{ITEM_CONST: {"name": str|None, "description": str|None}}``."""
    root = Path(root) if root is not None else ROOT
    key = str(root)
    if key in _CACHE:
        return _CACHE[key]

    text = (root / "src/data/items.h").read_text(encoding="utf-8", errors="replace")

    shared_strings = {}
    for match in re.finditer(
        r'(?:static\s+)?const\s+u8\s+([A-Za-z0-9_]+)\[\]\s*=\s*_\(\s*((?:"(?:\\.|[^"\\])*"\s*)+)\);',
        text,
        re.S,
    ):
        bodies = re.findall(r'"((?:\\.|[^"\\])*)"', match.group(2), re.S)
        shared_strings[match.group(1)] = unescape_c("".join(bodies))

    start = text.index("const struct ItemInfo gItemsInfo[]")
    table = text[start:]
    starts = list(re.finditer(r"^    \[(ITEM_[A-Z0-9_]+)\]\s*=\s*$", table, re.M))
    items = {}
    for index, match in enumerate(starts):
        body = table[match.end(): starts[index + 1].start() if index + 1 < len(starts) else len(table)]
        name = None
        name_match = re.search(
            r'\.name\s*=\s*(?:ITEM_NAME\("((?:\\.|[^"\\])*)"\)|([A-Za-z0-9_]+))\s*,',
            body,
        )
        if name_match:
            if name_match.group(1) is not None:
                name = unescape_c(name_match.group(1))
            else:
                name = shared_strings.get(name_match.group(2))
        description = None
        desc_compound = re.search(
            r'\.description\s*=\s*COMPOUND_STRING\(\s*((?:"(?:\\.|[^"\\])*"\s*)+)\)',
            body,
            re.S,
        )
        if desc_compound:
            bodies = re.findall(r'"((?:\\.|[^"\\])*)"', desc_compound.group(1), re.S)
            description = unescape_c("".join(bodies))
        else:
            desc_symbol = re.search(r'\.description\s*=\s*([A-Za-z0-9_]+)\s*,', body)
            if desc_symbol:
                description = shared_strings.get(desc_symbol.group(1))
        items[match.group(1)] = {"name": name, "description": description}

    _CACHE[key] = items
    return items


def can_use_item_name(item_const, card_name, items=None):
    if not item_const or item_const == "ITEM_NONE" or not card_name:
        return False
    if items is None:
        items = load_items()
    item = items.get(item_const)
    if item is None or not item["name"] or item["name"].startswith("?"):
        return False
    return _same_name(card_name, item["name"])


def can_use_item_description(item_const, card_desc, items=None):
    if not item_const or item_const == "ITEM_NONE" or not card_desc:
        return False
    if items is None:
        items = load_items()
    item = items.get(item_const)
    if item is None or item["description"] is None or item["description"].startswith("?"):
        return False
    return unescape_c(card_desc) == item["description"]
