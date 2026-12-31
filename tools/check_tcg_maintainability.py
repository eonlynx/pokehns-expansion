#!/usr/bin/env python3
"""Lightweight maintainability checks for the TCG architecture.

Run from the repository root:
    python tools/check_tcg_maintainability.py
"""
from pathlib import Path
import sys

ROOT = Path(".")
errors = []


def check(condition, message):
    if not condition:
        errors.append(message)


def read(rel):
    path = Path(rel)
    if not path.exists():
        errors.append(f"missing required file: {rel}")
        return ""
    return path.read_text(encoding="utf-8", errors="replace")


for doc in [
    "docs/architecture/README.md",
    "docs/architecture/game_modes.md",
    "docs/architecture/tcg/overview.md",
    "docs/architecture/tcg/battle_flow.md",
    "docs/architecture/tcg/card_view.md",
    "docs/architecture/tcg/hand_view.md",
    "docs/architecture/tcg/resources_and_memory.md",
    "docs/architecture/testing/tcg_harness.md",
]:
    read(doc)

# Mode decisions should be centralized; only the save reader and facade may
# call Tcg_IsModeEnabled directly.
for path in Path("src").rglob("*.c"):
    rel = path.as_posix()
    if rel in ("src/tcg_save.c", "src/game_mode.c"):
        continue
    text = path.read_text(encoding="utf-8", errors="replace")
    check("Tcg_IsModeEnabled()" not in text,
          f"direct Tcg_IsModeEnabled() call in {rel}; use GameMode_IsTcg()")

# Card presentation primitives must stay centralized.
party = read("src/party_menu.c")
battle = read("src/tcg_battle_ui.c")
card_view = read("src/tcg/ui/card_view.c")
transition = read("src/tcg/ui/card_transition.c")
check("TcgNewHand_DrawCardCost" not in party and "TcgNewHand_DrawSmallCostWindow" not in party,
      "legacy hand card-cost drawing duplicated in src/party_menu.c")
check("TcgNewHand_SplitCardName" not in party,
      "legacy hand name-splitting duplicated in src/party_menu.c")
check("TcgUi_DrawCardCostWindow" not in battle and "TcgUi_DrawCardSmallCostWindow" not in battle,
      "legacy battle card-cost drawing duplicated in src/tcg_battle_ui.c")
check("TcgCardView_BuildRowsForInfo" in card_view and "TcgCardRaise_FlushTilemap" in transition,
      "shared TcgCardView/card transition implementation missing")
check("TcgCardRaise_FlushTilemap" in battle and "TcgCardRaise_FlushTilemap" in party,
      "battle/hand must both flush through shared TcgCardRaise state")

# No legacy hand overlay/view remnants.
for rel in ["src/party_menu.c", "src/tcg_battle_ui.c", "src/battle_main.c"]:
    text = read(rel)
    check("sTcgHandNewView" not in text, f"legacy sTcgHandNewView in {rel}")
    check("TcgBattleUi_OpenHandBackground" not in text,
          f"legacy battle hand overlay in {rel}")

if errors:
    print("TCG maintainability checks FAILED:")
    for err in errors:
        print(" -", err)
    sys.exit(1)
print("TCG maintainability checks passed.")
