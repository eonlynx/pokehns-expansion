#!/usr/bin/env python3
"""Build and run the versioned TCG native host harness.

The harness compiles the pure TCG modules against the minimal stubs in
test/tcg_host/stub.  No GBA/ROM toolchain is used and no ROM build is run.

Usage:
    python3 test/tcg_host/run_tests.py
    python3 test/tcg_host/run_tests.py --clean
"""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HOST_DIR = Path(__file__).resolve().parent
STUB_DIR = HOST_DIR / "stub"
BUILD_DIR = ROOT / "build" / "tcg_host_test"
EXE = BUILD_DIR / ("tcg_host_test.exe" if os.name == "nt" else "tcg_host_test")
HNS_MODE_EXE = BUILD_DIR / ("hns_mode_test.exe" if os.name == "nt" else "hns_mode_test")
HNS_MODE_CHECKS = 5

HOST_SOURCES = [
    "src/tcg_hand.c",
    "src/tcg_turn.c",
    "src/tcg_field.c",
    "src/tcg_trainer_rules.c",
    "src/tcg_trainer_cards.c",
    "src/tcg_flow.c",
    "src/tcg_attack_rules.c",
    "src/tcg_save.c",
    "src/tcg_shiny.c",
    "src/tcg_world.c",
    "src/tcg_challenges.c",
    "src/tcg_wins.c",
    "src/tcg_evolution_rewards.c",
    "src/tcg_text.c",
]

MIN_CHECKS = 2600


def find_compiler():
    env_cc = os.environ.get("HOST_CC") or os.environ.get("CC")
    if env_cc:
        found = shutil.which(env_cc) or (env_cc if Path(env_cc).is_file() else None)
        if found:
            return str(found)
    found = shutil.which("gcc")
    if found:
        return found
    candidates = []
    for root in (Path(os.environ.get("DEVKITPRO", r"C:\devkitPro")), Path(r"C:\devkitPro")):
        candidates.extend([
            root / "msys2/mingw64/bin/gcc.exe",
            root / "msys2/usr/bin/gcc.exe",
        ])
    candidates.append(Path(r"C:\msys64\mingw64\bin\gcc.exe"))
    for candidate in candidates:
        if candidate.is_file():
            return str(candidate)
    return None


def build():
    compiler = find_compiler()
    if compiler is None:
        raise SystemExit(
            "Host gcc not found. Put gcc on PATH or set HOST_CC/CC to the host compiler."
        )
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    base_cmd = [
        compiler,
        "-std=gnu17",
        "-O0",
        "-g",
        "-ffunction-sections",
        "-fdata-sections",
        "-Wl,--gc-sections",
        "-include", str(STUB_DIR / "global.h"),
        "-include", str(STUB_DIR / "battle.h"),
        "-I", str(STUB_DIR),
        "-I", str(ROOT / "include"),
    ]
    cmd = base_cmd + [
        str(HOST_DIR / "main.c"),
        *[str(ROOT / src) for src in HOST_SOURCES],
        "-o", str(EXE),
    ]
    hns_mode_cmd = [
        *base_cmd,
        "-DIS_HNS=1",
        str(HOST_DIR / "hns_mode_test.c"),
        str(ROOT / "src/tcg_save.c"),
        "-o", str(HNS_MODE_EXE),
    ]
    print("Building native harness:", " ".join(cmd))
    env = os.environ.copy()
    if os.name == "nt":
        compiler_dir = str(Path(compiler).parent)
        extra = [
            compiler_dir,
            r"C:\devkitPro\msys2\usr\bin",
            r"C:\devkitPro\devkitARM\bin",
        ]
        parts = [p for p in env.get("PATH", "").split(os.pathsep) if p]
        for entry in reversed(extra):
            if entry.lower() not in [p.lower() for p in parts]:
                parts.insert(0, entry)
        env["PATH"] = os.pathsep.join(parts)
    for build_cmd in (cmd, hns_mode_cmd):
        result = subprocess.run(build_cmd, cwd=ROOT, env=env)
        if result.returncode != 0:
            raise SystemExit(result.returncode)


def run():
    result = subprocess.run(
        [str(EXE)],
        cwd=ROOT,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    print(result.stdout, end="")
    if result.returncode != 0:
        return result.returncode
    match = re.search(r"Native baseline:\s*(\d+)\s+checks,\s*(\d+)\s+failures", result.stdout)
    if not match:
        print("ERROR: harness summary line not found", file=sys.stderr)
        return 1
    checks, failures = int(match.group(1)), int(match.group(2))
    if failures != 0 or checks < MIN_CHECKS:
        print(
            f"ERROR: expected 0 failures and >= {MIN_CHECKS} checks; got {checks} checks, {failures} failures",
            file=sys.stderr,
        )
        return 1
    print(f"[HOST PASS] {checks} checks, 0 failures")
    return 0


def run_hns_mode_test():
    result = subprocess.run(
        [str(HNS_MODE_EXE)],
        cwd=ROOT,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    print(result.stdout, end="")
    if result.returncode != 0:
        return result.returncode
    match = re.search(r"HNS MODE baseline:\s*(\d+)\s+checks,\s*(\d+)\s+failures", result.stdout)
    if not match:
        print("ERROR: HNS mode summary line not found", file=sys.stderr)
        return 1
    checks, failures = int(match.group(1)), int(match.group(2))
    if failures != 0 or checks < HNS_MODE_CHECKS:
        print(
            f"ERROR: expected 0 failures and >= {HNS_MODE_CHECKS} HNS mode checks; "
            f"got {checks} checks, {failures} failures",
            file=sys.stderr,
        )
        return 1
    print(f"[HNS MODE PASS] {checks} checks, {failures} failures")
    return 0


def verify_hns_map_coverage():
    """Independently confirm every map/script-referenced HnS trainer has a deck."""
    manifest_path = ROOT / "tools/hns_deck_assignment.tsv"
    lines = manifest_path.read_text(encoding="utf-8").splitlines()
    rows = {}
    for line in lines[1:]:
        fields = line.split("\t")
        if len(fields) != 9:
            raise SystemExit(f"ERROR: malformed HnS manifest row: {line!r}")
        rows[fields[1]] = fields

    token = re.compile(r"\b(TRAINER_[A-Z0-9_]+_HNS)\b")
    refs = set()
    for folder in ("data/maps", "data/scripts", "data"):
        base = ROOT / folder
        if not base.is_dir():
            continue
        for path in base.rglob("*"):
            if not path.is_file() or path.suffix not in (".inc", ".s", ".json"):
                continue
            try:
                text = path.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            refs.update(token.findall(text))

    if not refs:
        raise SystemExit("ERROR: no HnS trainer references found in maps/scripts")
    missing = []
    for const in sorted(refs):
        row = rows.get(const)
        if row is None or row[7] != "yes" or not row[3].isdigit() or not (0 <= int(row[3]) < 215):
            missing.append(const)
    marked = {const for const, row in rows.items() if len(row) > 7 and row[7] == "yes"}
    if missing or marked != refs:
        raise SystemExit(
            f"ERROR: HnS map-referenced trainers without legal decks: missing={missing[:10]} "
            f"extra_marked={sorted(marked - refs)[:10]}"
        )
    print(f"[HNS MAP PASS] {len(refs)} referenced trainers, all with legal non-empty decks")


def verify_hns_tcg_world():
    """Audit Phase 6 shop/pack tables against the real base card catalog."""
    cards_text = (ROOT / "src/data/tcg_cards.h").read_text(encoding="utf-8", errors="replace")
    cards = {}
    for match in re.finditer(r"\[(\d+)\] = \{\n(.*?)\n    \},", cards_text, re.S):
        cid = int(match.group(1))
        body = match.group(2)
        if cid <= 0 or cid > 431:
            continue
        set_match = re.search(r"\.setCode = '(.)'", body)
        id_match = re.search(r"\.cardId = (\d+),", body)
        if id_match is None or int(id_match.group(1)) != cid or set_match is None:
            raise SystemExit(f"ERROR: malformed base catalog card row {cid}")
        cards[cid] = set_match.group(1)
    if len(cards) != 431:
        raise SystemExit(f"ERROR: expected 431 base Gen 1 cards, found {len(cards)}")
    base_sets = "ABFLMPRS"
    for cid, set_code in cards.items():
        if set_code not in base_sets:
            raise SystemExit(f"ERROR: base card {cid} has non-Gen-1 set {set_code!r}")

    world_text = (ROOT / "src/data/tcg_hns_world.h").read_text(encoding="utf-8", errors="replace")
    shop_arrays = re.findall(
        r"static const u16 sTcgShopInventory_(\d+)\[\] = \{([^}]*)\};", world_text, re.S
    )
    if len(shop_arrays) != 6:
        raise SystemExit(f"ERROR: expected 6 TCG shop inventories, found {len(shop_arrays)}")
    for tier, raw in shop_arrays:
        nums = [int(x) for x in re.findall(r"\d+", raw)]
        if len(nums) < 2 or nums[-1] != 0 or 0 in nums[:-1]:
            raise SystemExit(f"ERROR: shop tier {tier} is not zero-terminated or is empty")
        for cid in nums[:-1]:
            if cid not in cards:
                raise SystemExit(f"ERROR: shop tier {tier} references non-Gen-1 card {cid}")

    pack_sets_match = re.search(
        r"sTcgPackSetCodes\[TCG_WORLD_PACK_COUNT\] = \{([^}]*)\};", world_text
    )
    if pack_sets_match is None:
        raise SystemExit("ERROR: pack set code table missing")
    pack_sets = re.findall(r"'(.)'", pack_sets_match.group(1))
    if sorted(pack_sets) != sorted(base_sets):
        raise SystemExit(f"ERROR: pack sets do not cover the 8 base Gen 1 sets: {pack_sets}")

    pool_counts_match = re.search(
        r"sTcgPackPoolCounts\[TCG_WORLD_PACK_COUNT\] = \{([^}]*)\};", world_text
    )
    if pool_counts_match is None:
        raise SystemExit("ERROR: pack pool count table missing")
    pool_counts = [int(x) for x in re.findall(r"\d+", pool_counts_match.group(1))]

    seen_cards = set()
    for idx, set_code in enumerate(pack_sets):
        pool_match = re.search(
            rf"static const u16 sTcgPackPool_{idx}\[\] = \{{(.*?)\}};", world_text, re.S
        )
        if pool_match is None:
            raise SystemExit(f"ERROR: pack pool {idx} missing")
        nums = [int(x) for x in re.findall(r"\d+", pool_match.group(1))]
        if len(nums) != pool_counts[idx] or not nums:
            raise SystemExit(f"ERROR: pack pool {idx} count mismatch")
        expected = {cid for cid, sc in cards.items() if sc == set_code}
        if set(nums) != expected:
            raise SystemExit(
                f"ERROR: pack pool {idx} does not exactly cover base set {set_code}"
            )
        seen_cards.update(nums)
    if seen_cards != set(cards):
        raise SystemExit("ERROR: booster pools must cover all 431 base Gen 1 cards")

    names = re.findall(r'static const u8 sTcgPackName_\d+\[\] = _\("([^"]+)"\);', world_text)
    if len(names) != 8 or any(not name.strip() for name in names):
        raise SystemExit("ERROR: eight non-empty booster pack names are required")

    # HnS-only script isolation: our new TCG script/native hooks must never
    # appear in FRLG/Emerald map scripts.
    for path in (ROOT / "data/maps").glob("*/scripts.inc"):
        if path.parent.name.endswith("_hns"):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if "TcgHns_" in text or "TcgWorld_" in text:
            raise SystemExit(f"ERROR: HnS TCG hook leaked into non-HnS map {path}")

    event_scripts = (ROOT / "data/event_scripts.s").read_text(encoding="utf-8", errors="replace")
    if (
        '#if IS_HNS\n\t.include "data/scripts/field_move_scripts_hns.inc"\n'
        '\t.include "data/scripts/tcg_hns.inc"\n#else'
    ) not in event_scripts:
        raise SystemExit("ERROR: data/scripts/tcg_hns.inc is not inside the IS_HNS block")

    story_src = (ROOT / "src/tcg_hns_story.c").read_text(encoding="utf-8", errors="replace")
    if "#if IS_HNS" not in story_src or "FlagSet" in story_src or "FlagClear" in story_src:
        raise SystemExit("ERROR: HnS TCG story module must be IS_HNS-gated and use progressFlags")

    defined_natives = set(re.findall(r"void\s+(TcgHns_Script_\w+)\s*\(", story_src))
    referenced_natives = set()
    for path in list((ROOT / "data/maps").glob("*_hns/scripts.inc")) + [
        ROOT / "data/scripts/tcg_hns.inc"
    ]:
        text = path.read_text(encoding="utf-8", errors="replace")
        referenced_natives.update(re.findall(r"callnative\s+(TcgHns_Script_\w+)", text))
    missing = sorted(referenced_natives - defined_natives)
    if missing:
        raise SystemExit(f"ERROR: HnS TCG scripts call undefined natives: {missing}")

    print(
        f"[HNS TCG WORLD PASS] {len(shop_arrays)} Gen 1 shop tiers, "
        f"{len(pack_sets)} booster sets covering 431 base cards, "
        f"{len(referenced_natives)} gated HnS natives"
    )


def verify_tcg_card_name_dedup():
    """Audit species/item-derived card names and explicit variant/Trainer overrides."""
    sys.path.insert(0, str(ROOT / "tools"))
    from tcg_species_names import (
        load_species_names,
        normalize_gender_glyphs,
        tcg_species_display_name,
        tcg_upper_ascii,
    )
    from tcg_item_text import can_use_item_name, load_items

    species_names = load_species_names(ROOT)
    items = load_items(ROOT)
    cards_text = (ROOT / "src/data/tcg_cards.h").read_text(encoding="utf-8", errors="replace")
    constants_text = (ROOT / "include/constants/tcg_cards.h").read_text(encoding="utf-8", errors="replace")
    num_match = re.search(r"#define\s+NUM_TCG_CARDS\s+(\d+)", constants_text)
    if num_match is None:
        raise SystemExit("ERROR: NUM_TCG_CARDS missing")
    expected_cards = int(num_match.group(1))

    raw_names = {
        match.group(1): match.group(2)
        for match in re.finditer(
            r'static const u8 (sCardName_\d+)\[\] = _\("((?:\\.|[^"\\])*)"\);',
            cards_text,
        )
    }
    aliases = {
        match.group(1): match.group(2)
        for match in re.finditer(r"^#define (sCardName_\d+) (sCardName_\d+)\s*$", cards_text, re.M)
    }

    def resolve_chain(symbol):
        chain = []
        seen = set()
        current = symbol
        while True:
            if current in seen:
                raise SystemExit(f"ERROR: cyclic card name alias chain at {symbol}")
            seen.add(current)
            chain.append(current)
            if current in raw_names:
                return chain, raw_names[current]
            if current not in aliases:
                raise SystemExit(f"ERROR: dangling card name symbol {current} (from {symbol})")
            current = aliases[current]

    def unescape(text):
        return text.replace("\\n", "\n").replace('\\"', '"').replace("\\\\", "\\")

    blocks = re.findall(r"\[(\d+)\] = \{(.*?)\n    \},", cards_text, re.S)
    if len(blocks) != expected_cards:
        raise SystemExit(f"ERROR: parsed {len(blocks)} card rows, expected {expected_cards}")

    species_derived_ids = set()
    item_derived_ids = set()
    derived_species = set()
    explicit_names = {}
    used_symbols = set()
    trainer_explicit = 0
    for sid, body in blocks:
        cid = int(sid)
        name_match = re.search(r"\.name = ([^,]+),", body)
        species_match = re.search(r"\.species = ([^,]+),", body)
        type_match = re.search(r"\.cardType = ([^,]+),", body)
        item_match = re.search(r"\.equivItemId = ([^,]+),", body)
        if not (name_match and species_match and type_match and item_match):
            raise SystemExit(f"ERROR: card {cid} missing name/species/type/equivItemId")
        symbol = name_match.group(1).strip()
        species = species_match.group(1).strip()
        card_type = type_match.group(1).strip()
        item_const = item_match.group(1).strip()
        is_trainer = card_type.startswith("CARD_TYPE_TRAINER")

        if symbol == "NULL":
            species_name = species_names.get(species) if species != "SPECIES_NONE" else None
            if species_name:
                derived = tcg_species_display_name(species_name)
                if not derived or derived.startswith("?"):
                    raise SystemExit(f"ERROR: card {cid} has unusable speciesName {species_name!r}")
                species_derived_ids.add(cid)
                derived_species.add(species)
            elif item_const != "ITEM_NONE":
                item = items.get(item_const)
                if item is None or not item.get("name") or item["name"].startswith("?"):
                    raise SystemExit(f"ERROR: card {cid} maps to item {item_const} without a name")
                item_derived_ids.add(cid)
            else:
                raise SystemExit(f"ERROR: card {cid} derives a name without a species or item mapping")
        else:
            chain, raw_name = resolve_chain(symbol)
            display = unescape(raw_name)
            used_symbols.update(chain)
            explicit_names[cid] = display
            if is_trainer:
                trainer_explicit += 1
            species_name = species_names.get(species) if species != "SPECIES_NONE" else None
            if species_name:
                canonical = tcg_species_display_name(species_name)
                candidate = tcg_upper_ascii(display)
                if candidate == canonical or (
                    candidate == normalize_gender_glyphs(canonical) and candidate != canonical
                ):
                    raise SystemExit(
                        f"ERROR: card {cid} keeps duplicate species name {display!r}; use .name = NULL"
                    )
            item = items.get(item_const)
            # Explicit Trainer-card presentation is allowed to match its source
            # item name now that overworld items keep vanilla metadata.

    all_symbols = set(raw_names) | set(aliases)
    unused_symbols = sorted(all_symbols - used_symbols)
    if unused_symbols:
        raise SystemExit(f"ERROR: unreferenced sCardName symbols remain: {unused_symbols[:8]}")
    lowercase_names = [
        unescape(name) for name in raw_names.values()
        if any("a" <= ch <= "z" for ch in unescape(name))
    ]
    if lowercase_names:
        raise SystemExit(f"ERROR: TCG card names must stay uppercase: {lowercase_names[:4]}")

    if not {25, 26, 30, 31}.issubset(species_derived_ids):
        raise SystemExit("ERROR: Nidoran cards must derive species names with gender glyphs")
    for cid, glyph in ((25, "♀"), (26, "♀"), (30, "♂"), (31, "♂")):
        body = dict(blocks)[str(cid)]
        species = re.search(r"\.species = ([^,]+),", body).group(1).strip()
        if not tcg_species_display_name(species_names[species]).endswith(glyph):
            raise SystemExit(f"ERROR: card {cid} does not derive expected Nidoran glyph {glyph}")
    if not {297, 298, 567, 625}.issubset(species_derived_ids):
        raise SystemExit("ERROR: Mr. Mime/Mr. Rime/Sirfetch'd cards must derive canonical uppercase species names")
    if item_derived_ids:
        raise SystemExit(
            "ERROR: Trainer/special cards must keep explicit names after item-table restoration: "
            f"{sorted(item_derived_ids)[:8]}"
        )
    missing_trainer_names = [cid for cid in range(382, 432) if cid not in explicit_names]
    if missing_trainer_names:
        raise SystemExit(f"ERROR: Trainer cards missing explicit names: {missing_trainer_names[:8]}")
    if explicit_names.get(384) != "ENERGY REMOVAL" or explicit_names.get(385) != "PROFESSOR OAK":
        raise SystemExit("ERROR: mismatched Trainer card/item rows must keep explicit card names")
    if explicit_names.get(395) != "SUPER ENERGY REM." or explicit_names.get(398) != "GUST OF WIND":
        raise SystemExit("ERROR: mismatched Trainer card/item rows must keep explicit card names")
    if explicit_names.get(410) != "SWITCH" or explicit_names.get(412) != "POK\u00e9MON TRADER":
        raise SystemExit("ERROR: mismatched Trainer card/item rows must keep explicit card names")
    if explicit_names.get(6) != "DARK IVYSAUR" or explicit_names.get(85) != "DARK CHARIZARD":
        raise SystemExit("ERROR: Dark variant cards must keep their explicit card names")
    if trainer_explicit == 0:
        raise SystemExit("ERROR: unmatched Trainer cards must keep explicit card names")

    print(
        f"[TCG CARD NAMES PASS] {len(species_derived_ids)} species-derived card names "
        f"({len(derived_species)} species), {len(item_derived_ids)} item-derived names, "
        f"{len(explicit_names)} explicit variant/Trainer names, {len(raw_names)} stored name strings"
    )


def verify_tcg_move_text_dedup():
    """Audit move-name/description sharing while preserving distinct card text."""
    sys.path.insert(0, str(ROOT / "tools"))
    from tcg_move_text import (
        can_use_move_table_description,
        can_use_move_table_name,
        load_move_text,
        unescape_c,
    )

    moves = load_move_text(ROOT)
    lowercase_moves = [
        name for info in moves.values()
        if info.get("name") and any("a" <= ch <= "z" for ch in info["name"])
        for name in [info["name"]]
    ]
    if lowercase_moves:
        raise SystemExit(f"ERROR: TCG move names must stay uppercase: {lowercase_moves[:4]}")
    cards_text = (ROOT / "src/data/tcg_cards.h").read_text(encoding="utf-8", errors="replace")
    raw = {
        match.group(1): match.group(2)
        for match in re.finditer(
            r'static const u8 (sCardM[12](?:Name|Desc)_\d+)\[\] = _\("((?:\\.|[^"\\])*)"\);',
            cards_text,
        )
    }
    aliases = {
        match.group(1): match.group(2)
        for match in re.finditer(
            r"^#define (sCardM[12](?:Name|Desc)_\d+) (sCardM[12](?:Name|Desc)_\d+)\s*$",
            cards_text,
            re.M,
        )
    }

    def resolve(symbol):
        chain = []
        seen = set()
        current = symbol
        while True:
            if current in seen:
                raise SystemExit(f"ERROR: cyclic move text alias chain at {symbol}")
            seen.add(current)
            chain.append(current)
            if current in raw:
                return chain, unescape_c(raw[current])
            if current not in aliases:
                raise SystemExit(f"ERROR: dangling move text symbol {current} (from {symbol})")
            current = aliases[current]

    blocks = re.findall(r"\[(\d+)\] = \{(.*?)\n    \},", cards_text, re.S)
    cards = {int(sid): body for sid, body in blocks}
    used_symbols = set()
    name_null = 0
    name_explicit = 0
    desc_null = 0
    desc_explicit = 0

    for cid, body in sorted(cards.items()):
        for slot in (1, 2):
            move_match = re.search(rf"\.move{slot} = ([^,\n]+),", body)
            name_match = re.search(rf"\.move{slot}Name = ([^,\n]+),", body)
            desc_match = re.search(rf"\.move{slot}Description = ([^,\n]+),", body)
            if not (move_match and name_match and desc_match):
                raise SystemExit(f"ERROR: card {cid} slot {slot} missing move fields")
            move = move_match.group(1).strip()
            name_symbol = name_match.group(1).strip()
            desc_symbol = desc_match.group(1).strip()
            move_info = moves.get(move)
            if move == "MOVE_NONE":
                if name_symbol != "NULL" or desc_symbol != "NULL":
                    raise SystemExit(f"ERROR: inactive card {cid} slot {slot} stores move text")
                continue
            if move_info is None or not move_info.get("name"):
                raise SystemExit(f"ERROR: card {cid} slot {slot} move {move} missing from moves_info.h")

            if name_symbol == "NULL":
                name_null += 1
            else:
                chain, display = resolve(name_symbol)
                used_symbols.update(chain)
                if can_use_move_table_name(move, display, moves):
                    raise SystemExit(
                        f"ERROR: card {cid} slot {slot} still duplicates move name {display!r}"
                    )
                name_explicit += 1

            if desc_symbol == "NULL":
                if move_info.get("description") is None:
                    raise SystemExit(
                        f"ERROR: card {cid} slot {slot} has no move description fallback for {move}"
                    )
                desc_null += 1
            else:
                chain, display = resolve(desc_symbol)
                used_symbols.update(chain)
                if can_use_move_table_description(move, display, moves):
                    raise SystemExit(
                        f"ERROR: card {cid} slot {slot} still duplicates move description {display!r}"
                    )
                desc_explicit += 1

    all_symbols = set(raw) | set(aliases)
    unused_symbols = sorted(all_symbols - used_symbols)
    if unused_symbols:
        raise SystemExit(f"ERROR: unreferenced sCardM*Name/Desc symbols remain: {unused_symbols[:8]}")

    def card_body(cid):
        return dict(blocks)[str(cid)]

    if moves["MOVE_POISON_POWDER"]["name"] != "POISONPOWDER":
        raise SystemExit("ERROR: canonical Poisonpowder move name changed unexpectedly")
    if moves["MOVE_WHIRLWIND"]["name"] != "WHIRLWIND":
        raise SystemExit("ERROR: canonical Whirlwind move name changed unexpectedly")
    for cid, slot in ((4, 1), (4, 2), (14, 1), (111, 1), (111, 2), (255, 1), (340, 2)):
        body = card_body(cid)
        if f".move{slot}Name = NULL," not in body:
            raise SystemExit(f"ERROR: card {cid} slot {slot} should reuse the move-table name")
    body14 = card_body(14)
    if ".move1Description = sCardM1Desc_14," not in body14:
        raise SystemExit("ERROR: card 14 keeps its distinct Whirlwind description")
    if ".move1Description = NULL," not in card_body(4):
        raise SystemExit("ERROR: card 4 shares its identical Vine Whip description")
    if str(card_body(194)).find(".move1Name = sCardM1Name_194,") < 0:
        raise SystemExit("ERROR: long Magnemite attack name must remain explicit")
    if str(card_body(255)).find(".move2Name = sCardM2Name_255,") < 0:
        raise SystemExit("ERROR: long High Jump Kick name must remain explicit")

    print(
        f"[TCG MOVE TEXT PASS] {name_null} move names from moves_info ({name_explicit} explicit "
        f"overrides), {desc_null} descriptions from moves_info ({desc_explicit} distinct card "
        f"descriptions), {len(raw)} stored strings"
    )


def verify_tcg_item_text_dedup():
    """Audit Trainer/item card text shared with gItemsInfo."""
    sys.path.insert(0, str(ROOT / "tools"))
    from tcg_item_text import can_use_item_description, can_use_item_name, load_items
    from tcg_species_names import load_species_names
    from tcg_move_text import unescape_c

    items = load_items(ROOT)
    lowercase_items = [
        info["name"] for info in items.values()
        if info.get("name") and any("a" <= ch <= "z" for ch in info["name"])
    ]
    if lowercase_items:
        raise SystemExit(f"ERROR: TCG item names must stay uppercase: {lowercase_items[:4]}")
    species_names = load_species_names(ROOT)
    cards_text = (ROOT / "src/data/tcg_cards.h").read_text(encoding="utf-8", errors="replace")
    raw = {
        match.group(1): match.group(2)
        for match in re.finditer(
            r'static const u8 (sCard(?:Name|Desc)_\d+)\[\] = _\("((?:\\.|[^"\\])*)"\);',
            cards_text,
        )
    }
    aliases = {
        match.group(1): match.group(2)
        for match in re.finditer(
            r"^#define (sCard(?:Name|Desc)_\d+) (sCard(?:Name|Desc)_\d+)\s*$", cards_text, re.M
        )
    }

    def resolve(symbol):
        chain = []
        seen = set()
        current = symbol
        while True:
            if current in seen:
                raise SystemExit(f"ERROR: cyclic card/item alias chain at {symbol}")
            seen.add(current)
            chain.append(current)
            if current in raw:
                return chain, raw[current], unescape_c(raw[current])
            if current not in aliases:
                raise SystemExit(f"ERROR: dangling card/item symbol {current} (from {symbol})")
            current = aliases[current]

    blocks = re.findall(r"\[(\d+)\] = \{(.*?)\n    \},", cards_text, re.S)
    cards = {int(sid): body for sid, body in blocks}
    used_symbols = set()
    item_name_null = 0
    item_desc_null = 0
    explicit_name = 0
    explicit_desc = 0

    for cid, body in sorted(cards.items()):
        item_match = re.search(r"\.equivItemId = ([^,]+),", body)
        species_match = re.search(r"\.species = ([^,]+),", body)
        name_match = re.search(r"\.name = ([^,]+),", body)
        desc_match = re.search(r"\.description = ([^,]+),", body)
        if not (item_match and species_match and name_match and desc_match):
            raise SystemExit(f"ERROR: card {cid} missing item text fields")
        item_const = item_match.group(1).strip()
        species = species_match.group(1).strip()
        name_symbol = name_match.group(1).strip()
        desc_symbol = desc_match.group(1).strip()
        item = items.get(item_const) if item_const != "ITEM_NONE" else None

        if name_symbol == "NULL":
            if species == "SPECIES_NONE":
                raise SystemExit(f"ERROR: Trainer card {cid} has no explicit preserved name")
        else:
            chain, _, display = resolve(name_symbol)
            used_symbols.update(chain)
            explicit_name += 1

        if desc_symbol == "NULL":
            if species == "SPECIES_NONE":
                raise SystemExit(f"ERROR: Trainer card {cid} has no explicit preserved description")
        else:
            chain, raw_body, display = resolve(desc_symbol)
            used_symbols.update(chain)
            explicit_desc += 1

    all_symbols = set(raw) | set(aliases)
    unused_symbols = sorted(all_symbols - used_symbols)
    if unused_symbols:
        raise SystemExit(f"ERROR: unreferenced sCardName/sCardDesc symbols remain: {unused_symbols[:8]}")

    if item_name_null or item_desc_null:
        raise SystemExit("ERROR: Trainer/special cards must not fall back to the restored vanilla item text")
    for cid, expected_name, expected_desc in (
        (382, "SUPER POTION", "Discard 1 Energy\nto heal 40 HP\nfrom your Pok\u00e9mon."),
        (383, "IMAKUNI?", "Confuses your own\nActive Pok\u00e9mon.\nPlay with care!"),
        (387, "POTION", "Heal 20 HP damage\nfrom 1 of your\nPok\u00e9mon."),
        (399, "MYSTERIOUS FOSSIL", "Play as a 10 HP\nBasic Pok\u00e9mon.\nEvolves to Fossil."),
        (407, "CLEFAIRY DOLL", "Play as a 10 HP\nBasic Pok\u00e9mon.\nGives 0 Prizes."),
        (410, "SWITCH", "Switch Active Pok\u00e9mon\nwith 1 Benched\nPok\u00e9mon for free."),
        (420, "BILL", "Draw 2 cards from\nyour deck into\nyour hand."),
        (426, "POK\u00e9 RECEIVER", "Flip a coin.\nIf heads, draw 1\nBasic from deck."),
    ):
        body = cards[cid]
        name_symbol = re.search(r"\.name = ([^,]+),", body).group(1).strip()
        desc_symbol = re.search(r"\.description = ([^,]+),", body).group(1).strip()
        if name_symbol == "NULL" or desc_symbol == "NULL":
            raise SystemExit(f"ERROR: card {cid} must keep explicit name and description")
        _, _, name_display = resolve(name_symbol)
        _, _, desc_display = resolve(desc_symbol)
        if name_display != expected_name or desc_display != expected_desc:
            raise SystemExit(
                f"ERROR: card {cid} preserved text changed: name={name_display!r} desc={desc_display!r}"
            )
    for cid, expected in (
        (384, "ENERGY REMOVAL"),
        (385, "PROFESSOR OAK"),
        (395, "SUPER ENERGY REM."),
        (398, "GUST OF WIND"),
        (412, "POK\u00e9MON TRADER"),
    ):
        body = cards[cid]
        name_symbol = re.search(r"\.name = ([^,]+),", body).group(1).strip()
        if name_symbol == "NULL":
            raise SystemExit(f"ERROR: card {cid} must keep explicit name {expected!r}")
        _, _, display = resolve(name_symbol)
        if display != expected:
            raise SystemExit(f"ERROR: card {cid} explicit name changed to {display!r}")
    if items["ITEM_SUPER_POTION"]["name"] != "SUPER POTION":
        raise SystemExit("ERROR: canonical Super Potion item name changed unexpectedly")

    print(
        f"[TCG ITEM TEXT PASS] {item_name_null} Trainer/special names and "
        f"{item_desc_null} descriptions reuse gItemsInfo ({explicit_name} explicit names, "
        f"{explicit_desc} explicit descriptions, {len(raw)} stored name/desc strings)"
    )


def verify_tcg_item_sources_manifest():
    """Audit the manual per-location TCG item source map and its generated tables."""
    manifest_path = ROOT / "tools/tcg_item_sources_manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    records = manifest["locations"]
    target = manifest["card_target_counts"]
    card_items = manifest["card_canonical_items"]
    expected = [54, 45, 31, 30, 29, 28, 27, 27, 26, 26, 25, 25, 24, 24, 24, 23, 21, 21, 19, 19, 14, 13, 12, 11, 11, 10, 9, 9, 9, 9, 9, 8, 8, 8, 7, 7, 7, 7, 7, 7, 6, 6, 6, 5, 5, 4, 4, 4, 4, 4]
    if sorted(target.values(), reverse=True) != expected or sum(target.values()) != 778:
        raise SystemExit("ERROR: TCG source target counts no longer match the filtered non-TCG ranking")
    if len(records) != 778 or len(target) != 50 or len(card_items) != 50:
        raise SystemExit(f"ERROR: expected 778 mapped locations / 50 cards, got {len(records)} / {len(target)}")
    deck_order = [
        "Bill", "ProfessorOak", "Switch", "Potion", "PokemonTrader", "GustOfWind", "FullHeal",
        "Defender", "PlusPower", "BillsTeleporter", "ScoopUp", "TheBosssWay", "Pokeball",
        "PokemonBreeder", "MasterBall", "NightlyGarbageRun", "ComputerSearch", "SuperPotion",
        "ImposterProfessorOak", "ItemFinder", "MoonStone", "Gambler", "Lass", "PokemonCenter",
        "MysteriousFossil", "MrFuji", "ImakuniCard", "PokemonFlute", "ComputerError", "Revive",
        "FossilExcavation", "Sleep", "ImposterOaksRevenge", "Digger", "GoopGasAttack",
        "PokemonRecall", "TheRocketsTrap", "ClefairyDoll", "SuperScoopUp", "MaxRevive", "Pokedex",
        "Recycle", "EnergyRemoval", "DevolutionSpray", "Challenge", "SuperEnergyRemoval",
        "BillsComputer", "Maintenance", "RocketsSneakAttack", "HereComesTeamRocket",
    ]
    if manifest["target_ranking_cards"] != deck_order:
        raise SystemExit("ERROR: TCG card ranking is not in deck-appearance order (Pokeball/Poke Receiver rank 13, MasterBall/Master Receiver rank 15)")
    actual = {card: 0 for card in target}
    for r in records:
        if r["canonical_item"] != card_items[r["card_label"]]:
            raise SystemExit(f"ERROR: location {r['source']} uses wrong canonical item for {r['card_label']}")
        actual[r["card_label"]] += 1
    if actual != {k: v for k, v in target.items() if v}:
        raise SystemExit(f"ERROR: mapped location counts differ from target ranking: {actual} != {target}")

    items_text = (ROOT / "src/data/items.h").read_text(encoding="utf-8", errors="replace")
    top_items = set(manifest["filtered_source_ranking"])
    if set(card_items.values()) != top_items or len(set(card_items.values())) != 50:
        raise SystemExit("ERROR: card canonical items must be a bijection over the 50 mapped source items")
    forbidden_pockets = ("POCKET_KEY_ITEMS", "POCKET_POKE_BALLS", "POCKET_TM_HM", "POCKET_BERRIES", "POCKET_TREASURES")
    for item in card_items.values():
        if item.startswith(("ITEM_TM_", "ITEM_HM_")):
            raise SystemExit(f"ERROR: TM/HM used as TCG source item: {item}")
        marker = f"[{item}] ="
        start = items_text.find(marker)
        if start < 0:
            raise SystemExit(f"ERROR: source item {item} missing from items.h")
        end = items_text.find("\n    },", start)
        block = items_text[start:end]
        if any(p in block for p in forbidden_pockets):
            raise SystemExit(f"ERROR: real/forbidden pocket item used as TCG source: {item}")
        # Items with no battle, summary or hold effect (Nugget/Pearl/Heart Scale/etc.)
        # must remain ordinary items in TCG mode, never card-source proxies.
        if ("fieldUseFunc = ItemUseOutOfBattle_CannotUse" in block
                and ".battleUsage =" not in block and ".holdEffect =" not in block):
            raise SystemExit(f"ERROR: no-effect item used as TCG source: {item}")

    excluded_items = {
        "ITEM_RARE_CANDY", "ITEM_FLUFFY_TAIL", "ITEM_EXP_CANDY_L",
        "ITEM_FIRE_STONE", "ITEM_WATER_STONE", "ITEM_THUNDER_STONE", "ITEM_LEAF_STONE",
        "ITEM_MOON_STONE", "ITEM_SUN_STONE", "ITEM_SHINY_STONE", "ITEM_DUSK_STONE",
        "ITEM_DAWN_STONE", "ITEM_ICE_STONE",
    }
    if excluded_items & set(manifest["filtered_source_ranking"]) or excluded_items & {r["original_item"] for r in records}:
        raise SystemExit("ERROR: excluded Rare Candy/Fluffy Tail/Exp Candy L/evolution stone still mapped as a TCG source")
    item_starts = list(re.finditer(r"^\s*\[(ITEM_[A-Z0-9_]+)\]\s*=\s*\{", items_text, re.M))
    item_blocks = {}
    for i, m in enumerate(item_starts):
        end = item_starts[i + 1].start() if i + 1 < len(item_starts) else len(items_text)
        item_blocks[m.group(1)] = items_text[m.start():end]
    for it, block in item_blocks.items():
        if ".sortType = ITEM_TYPE_EVOLUTION_STONE," in block and it not in excluded_items:
            raise SystemExit(f"ERROR: evolution stone {it} must remain non-replaceable")
    if "ITEM_KINGS_ROCK" not in manifest["filtered_source_ranking"] or "ITEM_KINGS_ROCK" not in card_items.values():
        raise SystemExit("ERROR: King's Rock should stay replaceable")
    if sum(1 for r in records if r["original_item"] == "ITEM_KINGS_ROCK") != 11:
        raise SystemExit("ERROR: King's Rock locations missing from the mapping")

    # None of the excluded items may donate its icon to a TCG card. Existing
    # non-card key items (e.g. RARECANDY BOX) keep their original icons.
    cards_text = (ROOT / "src/data/tcg_cards.h").read_text(encoding="utf-8", errors="replace")
    if 'static const u8 sCardName_396[] = _("MOONLIGHT");' not in cards_text:
        raise SystemExit("ERROR: TCG MoonStone card must be named MOONLIGHT to avoid colliding with the remaining Moon Stone item")
    for cid in range(382, 432):
        card_match = re.search(r"\[%d\] = \{(.*?)\n    \}," % cid, cards_text, re.S)
        if card_match is None:
            raise SystemExit(f"ERROR: card {cid} missing from tcg_cards.h")
        for field in ("equivItemId", "iconItemId"):
            fm = re.search(r"\.%s = (ITEM_[A-Z0-9_]+)," % field, card_match.group(1))
            if fm is None:
                raise SystemExit(f"ERROR: card {cid} missing {field}")
            if fm.group(1) in excluded_items:
                raise SystemExit(f"ERROR: card {cid} {field} still uses excluded item {fm.group(1)}")
    generator = (ROOT / "tools/generate_tcg_data.py").read_text(encoding="utf-8", errors="replace")
    gen_block = re.search(r"ITEM_TO_TRAINER_CARD = \{(.*?)\n\}", generator, re.S)
    gen_pairs = dict(re.findall(r"'(ITEM_[A-Z0-9_]+)': '([A-Za-z0-9]+)'", gen_block.group(1) if gen_block else ""))
    if gen_pairs != {item: card for card, item in card_items.items()}:
        raise SystemExit("ERROR: generate_tcg_data.py ITEM_TO_TRAINER_CARD is out of sync with the manifest")

    if len(manifest["flag_overrides"]) != 184 or len(manifest["bp_shop_overrides"]) != 40:
        raise SystemExit("ERROR: hidden/visible flag or BP shop override table size changed unexpectedly")
    stores = manifest["mart_stores"]
    group_records = [r for r in records if r.get("mart_kind") == "group"]
    if (len(stores) != 34 or sum(len(s["calls"]) for s in stores) != 39
            or sum(len(s["cards"]) for s in stores) != len(group_records)):
        raise SystemExit("ERROR: mart store source mapping no longer matches its mapped locations/call sites")
    group_card_by_item = {
        (r["mart_group"], r["original_item"]): r["card_id"]
        for r in records if r.get("mart_kind") == "group"
    }
    shop_card_count = 0
    shop_item_count = 0
    for store in stores:
        entries = store["entries"]
        if not entries or len(entries) != len(store["source_items"]):
            raise SystemExit(f"ERROR: shop source {store['source_id']} has a misaligned mixed inventory")
        group_key = "|".join(store["group"])
        mapped_cards = []
        for item, entry in zip(store["source_items"], entries):
            if entry["kind"] == "card":
                if item not in store["items"]:
                    raise SystemExit(f"ERROR: shop source {store['source_id']} maps an unexpected card slot {item}")
                if entry["id"] != group_card_by_item[(group_key, item)]:
                    raise SystemExit(f"ERROR: shop source {store['source_id']} card slot mismatch at {item}")
                mapped_cards.append(entry["id"])
                shop_card_count += 1
            elif entry["kind"] == "item":
                if entry["item"] != item:
                    raise SystemExit(f"ERROR: shop source {store['source_id']} real item shifted from its non-TCG slot")
                if item in store["items"]:
                    raise SystemExit(f"ERROR: shop source {store['source_id']} replaced item left as a real item")
                shop_item_count += 1
            else:
                raise SystemExit(f"ERROR: unknown shop entry kind in source {store['source_id']}")
        if len(mapped_cards) != len(set(mapped_cards)) or mapped_cards != store["cards"]:
            raise SystemExit(f"ERROR: shop source {store['source_id']} mapped cards do not follow its non-TCG order")
    if shop_card_count != len(group_records) or shop_item_count == 0:
        raise SystemExit("ERROR: mixed mart inventory lost replaced cards or unreplaced real items")
    if len(manifest.get("location_duplicate_repairs", [])) != 3:
        raise SystemExit("ERROR: same-location duplicate card repairs were lost")
    generated = (ROOT / "src/tcg_item_sources.c").read_text(encoding="utf-8", errors="replace")
    if (generated.count("{ FLAG_") != 184 or generated.count("MAP_GROUP(") != 40
            or "TcgSource_BuildShopCardList(" not in generated or "gTcgShopSourceId" not in generated
            or "TCG_SHOP_CARD_FLAG |" not in generated or "ITEM_POKE_BALL" not in generated):
        raise SystemExit("ERROR: generated TCG source C tables are out of sync with the manifest")
    macros = (ROOT / "asm/macros/event.inc").read_text(encoding="utf-8", errors="replace")
    story = (ROOT / "src/tcg_hns_story.c").read_text(encoding="utf-8", errors="replace")
    sample_map = (ROOT / "data/maps/Akala_Forest_hns/scripts.inc").read_text(encoding="utf-8", errors="replace")
    if ("TcgHns_Script_ResolveTcgItemVar" not in macros
            or "if (Tcg_IsModeEnabled())\n        VarSet(varId, tcgItem);" not in story
            or "tcg_finditem ITEM_PP_UP, ITEM_REVIVAL_HERB, 1" not in sample_map
            or "\tfinditem ITEM_PP_UP, 1" not in sample_map
            or "\tfinditem ITEM_FULL_RESTORE, 1" not in sample_map):
        raise SystemExit("ERROR: script item overrides must choose their TCG item at runtime and keep the original item for non-TCG")
    print("[TCG ITEM SOURCES PASS] 778 per-location mappings, 50 cards, ranking counts preserved, runtime non-TCG isolated, excluded items/icon donation audited")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clean", action="store_true", help="remove build output before building")
    args = parser.parse_args()
    if args.clean and EXE.exists():
        EXE.unlink()
    build()
    result = run()
    if result != 0:
        return result
    result = run_hns_mode_test()
    if result != 0:
        return result
    verify_hns_map_coverage()
    verify_hns_tcg_world()
    verify_tcg_card_name_dedup()
    verify_tcg_move_text_dedup()
    verify_tcg_item_text_dedup()
    verify_tcg_item_sources_manifest()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
