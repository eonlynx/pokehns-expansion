#!/usr/bin/env python3
"""Generate the HnS-only trainer -> Gen 1 thematic deck table.

Phase 5: HnS trainers (TRAINERS_COUNT_HNS = 653 IDs, including the retired
ID 330 slot) receive legal temporary decks from the existing gThematicDecks
pool (215 Gen 1/GB1+GB2 decks, all validated against the card catalog).

Selection policy (deterministic, no runtime RNG):
  * Gym Leaders (Johto/Kanto + post-OBC), Elite Four, Champion, Rivals, Rocket
    Admins, Professor, Red/Steven and frontier brains use curated thematic
    decks matching their signature species/types.
  * Other trainers with a clear team affinity use the highest-scoring legal
    deck by species/type/stage affinity (deterministic hash tie-break).
  * Generic trainers (including IDs 0 and 330) use a deterministic hash +
    rotation over the legal deck pool.
  * Every cardless HnS species has its own surrogate card generated from the
    single tools/tcg_species_fallback.py table. Each trainer's 20-card deck
    replaces matching donor cards with those species' own surrogate cards.
    Every substitution is written to tools/hns_deck_assignment.tsv.

Writes:
  - src/data/trainer_tcg_decks_hns.h  (gTrainerToDeckMapHns + gTrainerVariantDecksHns, IS_HNS only)
  - tools/hns_deck_assignment.tsv     (audited assignment/substitution manifest)

Run after tools/generate_species_surrogates.py and updating trainers_hns.party / tcg_decks.h.
"""

from collections import Counter
from pathlib import Path
import re
import sys

TOOLS_DIR = Path(__file__).resolve().parent
ROOT = TOOLS_DIR.parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

from tcg_party_parser import parse_party
from tcg_species_fallback import FALLBACK, STAGE_TO_CARD_TYPE

TRAINERS_COUNT_HNS = 653
HNS_RETIRED_SLOT = 330
# The thematic pool uses the 431 real base cards (IDs 1..431); surrogate
# cards (432+) are substituted per trainer from FALLBACK.
BASE_CARD_MAX = 431

OUTPUT_HEADER = ROOT / "src/data/trainer_tcg_decks_hns.h"
OUTPUT_MANIFEST = ROOT / "tools/hns_deck_assignment.tsv"

# Minimum affinity score and per-party threshold for treating a non-curated
# trainer as having a clear thematic team.
CLEAR_AFFINITY_MIN_SCORE = 8
CLEAR_AFFINITY_PER_MON = 3

STAGE_BY_CARD_TYPE = {
    "CARD_TYPE_POKEMON_BASIC": 0,
    "CARD_TYPE_POKEMON_STAGE1": 1,
    "CARD_TYPE_POKEMON_STAGE2": 2,
}

# Curated trainers: gym leaders, Elite Four, champions, rivals, Rocket admins,
# special trainers and frontier brains.  Deck indices refer to gThematicDecks.
CURATED_DECK_BY_CONST = {
    # --- Johto Gym Leaders -------------------------------------------------
    "TRAINER_FALKNER_1_HNS": 199,       # Flyin Pokemon (Pidgey line / Flying)
    "TRAINER_FALKNER_2_HNS": 30,        # Legendary Birds (Flying team)
    "TRAINER_FALKNER_POSTOBC_HNS": 134,  # Eye Of The Sto (Pidgeot / Fearow)
    "TRAINER_BUGSY_1_HNS": 106,         # Bug Collecting
    "TRAINER_BUGSY_2_HNS": 148,         # Texture Tuner7 (Scyther / Venomoth)
    "TRAINER_BUGSY_POSTOBC_HNS": 77,    # Remaining Gree (Beedrill / Venonat)
    "TRAINER_WHITNEY_1_HNS": 212,       # Normal Safa 1 (Clefairy / Normal)
    "TRAINER_WHITNEY_2_HNS": 133,       # Snorlax Guard (Normal)
    "TRAINER_WHITNEY_POSTOBC_HNS": 133,
    "TRAINER_MORTY_1_HNS": 26,          # Agatha Ghost (Gengar / Haunter)
    "TRAINER_MORTY_2_HNS": 130,         # Bad Dream (Gastly / Haunter)
    "TRAINER_MORTY_POSTOBC_HNS": 61,    # Phantom (Drowzee / Gastly / Gengar)
    "TRAINER_PRYCE_1_HNS": 22,          # Lorelei Ice (Dewgong / Jynx / Cloyster)
    "TRAINER_PRYCE_2_HNS": 23,          # Arctic Freeze (Ice)
    "TRAINER_PRYCE_1_2_HNS": 22,
    "TRAINER_PRYCE_1_3_HNS": 23,
    "TRAINER_PRYCE_POSTOBC_HNS": 23,
    "TRAINER_JASMINE_1_HNS": 10,        # Brock Rock (Steel/Rock fallback)
    "TRAINER_JASMINE_2_HNS": 11,        # Rock Crusher
    "TRAINER_JASMINE_1_2_HNS": 10,
    "TRAINER_JASMINE_1_3_HNS": 11,
    "TRAINER_JASMINE_POSTOBC_HNS": 67,  # Awesome Fossil
    "TRAINER_CHUCK_1_HNS": 25,          # Muscles Fight (Hitmonlee/Hitmonchan)
    "TRAINER_CHUCK_2_HNS": 24,          # Bruno Might (Fighting)
    "TRAINER_CHUCK_1_2_HNS": 25,
    "TRAINER_CHUCK_1_3_HNS": 24,
    "TRAINER_CHUCK_POSTOBC_HNS": 74,    # I Love To Figh (Fighting)
    "TRAINER_CLAIR_1_HNS": 29,          # Dragon Flame (Dragonair/Gyarados)
    "TRAINER_CLAIR_2_HNS": 28,          # Lance Dragon (Dragonite)
    "TRAINER_CLAIR_3_HNS": 29,
    "TRAINER_CLAIR_POSTOBC_HNS": 28,

    # --- Kanto Gym Leaders -------------------------------------------------
    "TRAINER_BROCK_HNS": 10,            # Brock Rock (Geodude/Onix/Golem)
    "TRAINER_BROCK_POSTOBC_HNS": 67,    # Awesome Fossil (Rock)
    "TRAINER_MISTY_HNS": 5,             # Misty Crush (Staryu/Starmie/Lapras)
    "TRAINER_MISTY_POSTOBC_HNS": 123,   # Water Stream
    "TRAINER_LTSURGE_HNS": 8,           # Surge Shock (Pikachu/Raichu)
    "TRAINER_LTSURGE_POSTOBC_HNS": 192,  # Power Generato (Electric)
    "TRAINER_ERIKA_HNS": 6,             # Erika Perfume (Oddish/Gloom/Vileplume)
    "TRAINER_ERIKA_POSTOBC_HNS": 194,   # Flower Garden
    "TRAINER_SABRINA_HNS": 14,          # Sabrina ESP (Abra/Alakazam)
    "TRAINER_SABRINA_POSTOBC_HNS": 58,  # Psychic Elite
    "TRAINER_JANINE_HNS": 13,           # Venom Sting (Poison)
    "TRAINER_JANINE_POSTOBC_HNS": 82,   # Dark Science (Poison)
    "TRAINER_BLAINE_HNS": 3,            # Blaine Quiz (Fire)
    "TRAINER_BLAINE_POSTOBC_HNS": 102,  # Grand Fire
    "TRAINER_BLUE_HNS": 21,             # Champion Blue
    "TRAINER_BLUE_2_HNS": 20,           # Rival Silph (mixed champion rematch)
    "TRAINER_BLUE_POSTOBC_HNS": 21,

    # --- Elite Four and Champion ------------------------------------------
    "TRAINER_WILL_1_HNS": 58,           # Psychic Elite
    "TRAINER_WILL_2_HNS": 15,           # Strange Psy
    "TRAINER_WILL_POSTOBC_HNS": 60,     # Psychokinesis
    "TRAINER_BRUNO_1_HNS": 24,          # Bruno Might
    "TRAINER_BRUNO_2_HNS": 25,          # Muscles Fight
    "TRAINER_BRUNO_POSTOBC_HNS": 74,    # I Love To Figh
    "TRAINER_KAREN_1_HNS": 17,          # Team Rocket (Dark/team theme)
    "TRAINER_KAREN_2_HNS": 137,         # Very Rare C II (Persian/Normal)
    "TRAINER_KAREN_POSTOBC_HNS": 17,    # Team Rocket (Dark/team theme)
    "TRAINER_KOGA_1_HNS": 12,           # Koga Ninja (Ekans/Koffing/Grimer)
    "TRAINER_KOGA_2_HNS": 13,           # Venom Sting (Nido/Beedrill)
    "TRAINER_KOGA_POSTOBC_HNS": 139,    # Poison Mist
    "TRAINER_LANCE_1_HNS": 28,          # Lance Dragon (Dragonite/Gyarados)
    "TRAINER_LANCE_2_HNS": 29,          # Dragon Flame
    "TRAINER_LANCE_3_HNS": 105,         # Great Dragon (Charizard/Dratini)
    "TRAINER_LANCE_POSTOBC_HNS": 177,   # Legendary Drag

    # --- Rivals (starter signature) ---------------------------------------
    "TRAINER_RIVAL_CHIKORITA_1_HNS": 0,   # Bulbasaur Deck (Grass starter)
    "TRAINER_RIVAL_CHIKORITA_2_HNS": 0,
    "TRAINER_RIVAL_CHIKORITA_3_HNS": 1,   # Venusaur Bloom
    "TRAINER_RIVAL_CHIKORITA_4_HNS": 1,
    "TRAINER_RIVAL_CHIKORITA_5_HNS": 1,
    "TRAINER_RIVAL_CHIKORITA_6_HNS": 179,  # Flower Power
    "TRAINER_RIVAL_CHIKORITA_7_HNS": 194,  # Flower Garden
    "TRAINER_RIVAL_CYNDAQUIL_1_HNS": 2,   # Charmander Dec (Fire starter)
    "TRAINER_RIVAL_CYNDAQUIL_2_HNS": 2,
    "TRAINER_RIVAL_CYNDAQUIL_3_HNS": 3,   # Blaine Quiz (Charmeleon/Charizard)
    "TRAINER_RIVAL_CYNDAQUIL_4_HNS": 3,
    "TRAINER_RIVAL_CYNDAQUIL_5_HNS": 3,
    "TRAINER_RIVAL_CYNDAQUIL_6_HNS": 2,   # Charmander Dec (Charizard)
    "TRAINER_RIVAL_CYNDAQUIL_7_HNS": 2,
    "TRAINER_RIVAL_TOTODILE_1_HNS": 4,    # Squirtle Deck (Water starter)
    "TRAINER_RIVAL_TOTODILE_2_HNS": 4,
    "TRAINER_RIVAL_TOTODILE_3_HNS": 144,  # Tsunami Starte (Wartortle/Blastoise)
    "TRAINER_RIVAL_TOTODILE_4_HNS": 144,
    "TRAINER_RIVAL_TOTODILE_5_HNS": 163,  # Torrential Flo (Blastoise)
    "TRAINER_RIVAL_TOTODILE_6_HNS": 163,
    "TRAINER_RIVAL_TOTODILE_7_HNS": 163,

    # --- Team Rocket Admins ------------------------------------------------
    "TRAINER_GIOVANNI_HNS": 16,         # Giovanni Boss
    "TRAINER_PROTON_1_HNS": 17,         # Team Rocket
    "TRAINER_PROTON_2_HNS": 200,        # Lovely Nidoran (Muk/Nidoqueen)
    "TRAINER_ARCHER_HNS": 17,           # Team Rocket
    "TRAINER_ARCHER_1_HNS": 17,
    "TRAINER_ARCHER_4_HNS": 137,        # Very Rare C II (Porygon/Normal)
    "TRAINER_ARCHER_5_HNS": 137,
    "TRAINER_PETREL_1_HNS": 10,         # Brock Rock (Rock team)
    "TRAINER_PETREL_2_HNS": 11,         # Rock Crusher
    "TRAINER_ARIANA_1_HNS": 17,         # Team Rocket
    "TRAINER_ARIANA_2_HNS": 200,        # Lovely Nidoran

    # --- Special trainers and frontier brains -----------------------------
    "TRAINER_RED_HNS": 55,              # Ten Thousand V (Pikachu signature)
    "TRAINER_RED_POSTOBC_HNS": 30,      # Legendary Birds (all starters team)
    "TRAINER_STEVEN_HNS": 67,           # Awesome Fossil (Steel/Rock team)
    "TRAINER_SAMSON_OAK_HNS": 6,        # Erika Perfume (Exeggutor/Alolan grass)
    "TRAINER_ANABEL_BF_BRAIN_HNS": 58,  # Psychic Elite (Beldum)
    "TRAINER_TUCKER_BF_BRAIN_HNS": 90,  # Beach (Cloyster/Qwilfish water)
    "TRAINER_SPENSER_BF_BRAIN_HNS": 15,  # Strange Psy (Beldum)
    "TRAINER_GRETA_BF_BRAIN_HNS": 31,   # Mythic Mewtwo (Beldum)
    "TRAINER_NOLAND_BF_BRAIN_HNS": 66,  # Great Earthqua (Sandslash/Golem)
    "TRAINER_LUCY_BF_BRAIN_HNS": 60,    # Psychokinesis (Beldum)
    "TRAINER_BRANDON_BF_BRAIN_HNS": 14,  # Sabrina ESP (Beldum)
    "TRAINER_TANYA_HNS": 194,           # Flower Garden (Bellossom/Sunflora)
    "TRAINER_MILKMAN_HNS": 133,         # Snorlax Guard (Miltank normal)
    "TRAINER_ALLAN_HNS": 212,           # Normal Safa 1 (Granbull normal)
}

# Trainer classes that MUST be explicitly curated (checked by the generator).
CURATED_REQUIRED_CLASSES = {
    "Leader Hns",
    "Leader Kanto Hns",
    "Elite Four Hns",
    "Champion Hns",
    "Rival Hns",
    "Rocket Admin Hns",
    "Pkmn Trainer 1 Hns",
    "Professor Hns",
}


def fail(message):
    raise SystemExit(f"generate_hns_tcg_decks: {message}")


def parse_cards(root):
    text = (root / "src/data/tcg_cards.h").read_text(encoding="utf-8", errors="replace")
    cards = {}
    for match in re.finditer(r"\n    \[(\d+)\] = \{\n(.*?)\n    \},", text, re.S):
        card_id = int(match.group(1))
        body = match.group(2)

        def field(pattern, default=""):
            found = re.search(pattern, body)
            return found.group(1) if found else default

        cards[card_id] = {
            "cardId": card_id,
            "species": field(r"\.species = (SPECIES_[A-Z0-9_]+)", "SPECIES_NONE"),
            "cardType": field(r"\.cardType = (CARD_TYPE_[A-Z0-9_]+)"),
            "energyType": field(r"\.energyType = (ENERGY_[A-Z0-9_]+)"),
            "preEvoSpecies": field(r"\.preEvoSpecies = (SPECIES_[A-Z0-9_]+)", "SPECIES_NONE"),
        }
    if not cards:
        fail("no card rows parsed from src/data/tcg_cards.h")
    return cards


def parse_decks(root):
    text = (root / "src/data/tcg_decks.h").read_text(encoding="utf-8", errors="replace")
    default_start = text.find("const struct TcgDefaultDeck gDefaultDecks")
    thematic_start = text.find("const struct TcgDeck gThematicDecks")
    if default_start < 0 or thematic_start < 0:
        fail("gDefaultDecks/gThematicDecks not found in src/data/tcg_decks.h")

    def parse_section(section):
        decks = []
        for match in re.finditer(
            r"\.name = _\(\"([^\"]+)\"\).*?\.cards = \{([^}]+)\}", section, re.S
        ):
            name = match.group(1)
            cards = [int(part.strip()) for part in match.group(2).split(",") if part.strip()]
            decks.append((name, cards))
        return decks

    return parse_section(text[default_start:thematic_start]), parse_section(text[thematic_start:])


def validate_deck(cards, card_info):
    errors = []
    if len(cards) != 20:
        errors.append(f"size {len(cards)} != 20")
    counts = Counter(cards)
    for card_id, count in counts.items():
        if card_id not in card_info:
            errors.append(f"unknown card id {card_id}")
            continue
        if count > 2:
            errors.append(f"card {card_id} copied {count} times")
    species_counts = Counter(
        card_info[c]["species"]
        for c in cards
        if c in card_info and card_info[c]["species"] != "SPECIES_NONE"
    )
    for species, count in species_counts.items():
        if count > 2:
            errors.append(f"species {species} copied {count} times")

    has_basic = any(
        c in card_info
        and card_info[c]["cardType"] == "CARD_TYPE_POKEMON_BASIC"
        and card_info[c]["species"] != "SPECIES_NONE"
        and c != 399  # CARD_MYSTERIOUS_FOSSIL
        for c in cards
    )
    if not has_basic:
        errors.append("no legal Basic Pokemon")

    for card_id in cards:
        if card_id not in card_info:
            continue
        info = card_info[card_id]
        if info["cardType"] == "CARD_TYPE_POKEMON_STAGE1":
            pre = info["preEvoSpecies"]
            if not any(
                c in card_info
                and card_info[c]["cardType"] == "CARD_TYPE_POKEMON_BASIC"
                and card_info[c]["species"] == pre
                for c in cards
            ):
                errors.append(f"stage1 card {card_id} misses Basic {pre}")
        elif info["cardType"] == "CARD_TYPE_POKEMON_STAGE2":
            pre = info["preEvoSpecies"]
            stage1 = [
                c
                for c in cards
                if c in card_info
                and card_info[c]["cardType"] == "CARD_TYPE_POKEMON_STAGE1"
                and card_info[c]["species"] == pre
            ]
            if not stage1:
                errors.append(f"stage2 card {card_id} misses Stage1 {pre}")
            else:
                basic_pre = card_info[stage1[0]]["preEvoSpecies"]
                if not any(
                    c in card_info
                    and card_info[c]["cardType"] == "CARD_TYPE_POKEMON_BASIC"
                    and card_info[c]["species"] == basic_pre
                    for c in cards
                ):
                    errors.append(f"stage2 card {card_id} misses Basic {basic_pre}")
    return errors


def substitute_surrogates(deck_cards, party_species, card_info, surrogates):
    """Replace matching donor cards with the trainer's own species surrogates."""
    missing = []
    for species in party_species:
        if species in FALLBACK and species not in missing:
            missing.append(species)
    if not missing:
        return list(deck_cards)

    # Own party species take priority over family prerequisites; walk only the
    # direct pre-evolution chain so unrelated branches sharing a donor card
    # cannot overwrite the trainer's actual species (deterministic order).
    replacement_order = []
    for species in missing:
        replacement_order.append(species)
        pre = FALLBACK[species]["pre"]
        while pre in FALLBACK:
            if pre not in replacement_order:
                replacement_order.append(pre)
            pre = FALLBACK[pre]["pre"]

    replacement = {}
    for species in replacement_order:
        surrogate = surrogates.get(species)
        if surrogate is None:
            continue
        info = FALLBACK[species]
        replacement.setdefault((info["base"], STAGE_TO_CARD_TYPE[info["stage"]]), surrogate)

    new_deck = []
    for cid in deck_cards:
        info = card_info.get(cid)
        if info is None:
            return list(deck_cards)
        new_deck.append(replacement.get((info["species"], info["cardType"]), cid))
    if new_deck != deck_cards and not validate_deck(new_deck, card_info):
        return new_deck
    return list(deck_cards)


def parse_trainer_constants(root):
    text = (root / "include/constants/opponents_hns.h").read_text(encoding="utf-8")
    id_by_const = {}
    const_by_id = {}
    for match in re.finditer(r"^\s*#define\s+(TRAINER_[A-Z0-9_]+)\s+(\d+)\b", text, re.M):
        const, trainer_id = match.group(1), int(match.group(2))
        id_by_const[const] = trainer_id
        const_by_id[trainer_id] = const
    count_match = re.search(r"^#define\s+TRAINERS_COUNT_HNS\s+(\d+)\b", text, re.M)
    if not count_match or int(count_match.group(1)) != TRAINERS_COUNT_HNS:
        fail("TRAINERS_COUNT_HNS is not 653 as expected")
    return id_by_const, const_by_id


def parse_classes(root):
    text = (
        root / "src/data/trainers_hns.party"
    ).read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")
    classes = {}
    for block in re.split(r"\n(?==== )", text):
        match = re.match(r"^=== (TRAINER_[A-Z0-9_]+) ===", block)
        if not match:
            continue
        cls = re.search(r"^Class:\s*(.+)$", block, re.M)
        classes[match.group(1)] = cls.group(1).strip() if cls else ""
    return classes


def parse_species_types(root):
    species_types = {}
    paths = sorted((root / "src/data/pokemon/species_info").glob("*.h"))
    paths.append(root / "src/data/pokemon/species_info.h")
    for path in paths:
        text = path.read_text(encoding="utf-8", errors="replace")
        for match in re.finditer(
            r"\[(SPECIES_[A-Z0-9_]+)\]\s*=\s*\{(.*?)\n    \},", text, re.S
        ):
            species = match.group(1)
            body = match.group(2)
            types_match = re.search(r"\.types\s*=\s*MON_TYPES\(([^)]*)\)", body)
            if not types_match or species in species_types:
                continue
            types = []
            for token in types_match.group(1).split(","):
                token = token.strip()
                if not token:
                    continue
                if token.startswith("TYPE_"):
                    types.append(token[len("TYPE_"):])
                elif "FAMILY_TYPE" in token:
                    # Updated-type configs resolve family placeholders to Fairy
                    # for Ralts/Togepi lines; only used for type affinity.
                    types.append("FAIRY")
            if types:
                species_types[species] = types

    species_text = (root / "include/constants/species.h").read_text(
        encoding="utf-8", errors="replace"
    )
    aliases = {}
    for match in re.finditer(
        r"^\s*#define\s+(SPECIES_[A-Z0-9_]+)\s+(SPECIES_[A-Z0-9_]+)\b", species_text, re.M
    ):
        aliases[match.group(1)] = match.group(2)
    for alias, target in aliases.items():
        if alias not in species_types and target in species_types:
            species_types[alias] = species_types[target]
    species_types.setdefault("SPECIES_UNOWN", ["PSYCHIC"])
    return species_types


def load_map_references(root, known_constants):
    references = set()
    token_re = re.compile(r"\b(TRAINER_[A-Z0-9_]+_HNS)\b")
    for folder in ("data/maps", "data/scripts", "data"):
        base = root / folder
        if not base.is_dir():
            continue
        for path in base.rglob("*"):
            if not path.is_file() or path.suffix not in (".inc", ".s", ".json"):
                continue
            try:
                text = path.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            for match in token_re.finditer(text):
                references.add(match.group(1))
    unknown = sorted(references - known_constants)
    if unknown:
        fail(f"map/script references unknown HnS trainer constants: {unknown}")
    return references


def mix32(value):
    """Deterministic 32-bit mixing function (no RNG / no Python hash seed)."""
    x = (value + 0x9E3779B9) & 0xFFFFFFFF
    x ^= x >> 16
    x = (x * 0x7FEB352D) & 0xFFFFFFFF
    x ^= x >> 15
    x = (x * 0x846CA68B) & 0xFFFFFFFF
    x ^= x >> 16
    return x


def generic_deck_index(trainer_id, pool_size):
    # Fixed hash mixed with a prime rotation over the legal thematic pool.
    return (mix32(0x54434748 ^ trainer_id) + trainer_id * 37) % pool_size


def score_decks(party_species, decks, card_info, species_types, card_stage_by_species, fallback):
    party = []
    for species in party_species:
        effective = fallback.get(species, species)
        types = species_types.get(species) or species_types.get(effective) or []
        stage = card_stage_by_species.get(effective, 0)
        party.append((effective, types, stage))

    # Deck metadata cached once per generator run.
    deck_meta = []
    for _name, cards in decks:
        species_set = {
            card_info[c]["species"]
            for c in cards
            if c in card_info and card_info[c]["species"] != "SPECIES_NONE"
        }
        cards_typed = [
            (sp, species_types.get(sp, []), card_stage_by_species.get(sp, 0))
            for sp in species_set
        ]
        deck_meta.append((species_set, cards_typed))

    scores = []
    for species_set, cards_typed in deck_meta:
        total = 0
        for effective, types, stage in party:
            best_for_mon = 10 if effective in species_set else 0
            for card_species, card_types, card_stage in cards_typed:
                overlap = sum(1 for t in types if t in card_types)
                if overlap == 0:
                    continue
                candidate = 3 * overlap
                if card_stage == stage:
                    candidate += 1
                if candidate > best_for_mon:
                    best_for_mon = candidate
            total += best_for_mon
        scores.append(total)
    return scores


def build_assignments(
    trainers_by_id,
    id_by_const,
    const_by_id,
    classes,
    decks,
    card_info,
    species_types,
    fallback,
    map_refs,
):
    card_stage_by_species = {}
    for info in card_info.values():
        stage = STAGE_BY_CARD_TYPE.get(info["cardType"])
        species = info["species"]
        if stage is not None and species not in ("", "SPECIES_NONE"):
            card_stage_by_species.setdefault(species, stage)

    pool_size = len(decks)
    if pool_size == 0:
        fail("thematic deck pool is empty")

    # Validate curated keys and special-class coverage before selecting.
    unknown_curated = sorted(set(CURATED_DECK_BY_CONST) - set(id_by_const))
    if unknown_curated:
        fail(f"curated mapping contains unknown constants: {unknown_curated}")
    for trainer_const, deck_index in sorted(CURATED_DECK_BY_CONST.items()):
        if not (0 <= deck_index < pool_size):
            fail(f"curated deck index {deck_index} for {trainer_const} is out of range")

    special_missing = []
    for trainer_id, trainer in trainers_by_id.items():
        cls = classes.get(trainer["id"], "")
        if cls in CURATED_REQUIRED_CLASSES and trainer["id"] not in CURATED_DECK_BY_CONST:
            special_missing.append((trainer["id"], cls))
    if special_missing:
        fail(f"special trainers without curated decks: {special_missing}")

    assignments = []
    method_counts = Counter()
    for trainer_id in range(TRAINERS_COUNT_HNS):
        trainer = trainers_by_id.get(trainer_id)
        if trainer is None:
            party_species = []
            trainer_const = const_by_id.get(trainer_id, "")
            trainer_class = ""
        else:
            party_species = trainer["species"]
            trainer_const = trainer["id"]
            trainer_class = classes.get(trainer_const, "")

        substitutions = []
        for species in party_species:
            if species in FALLBACK:
                pair = (species, "CARD_" + species[len("SPECIES_"):])
                if pair not in substitutions:
                    substitutions.append(pair)

        scores = score_decks(
            party_species,
            decks,
            card_info,
            species_types,
            card_stage_by_species,
            fallback,
        )
        best_score = max(scores) if scores else 0

        if trainer_const in CURATED_DECK_BY_CONST:
            deck_index = CURATED_DECK_BY_CONST[trainer_const]
            source = "curated"
        else:
            clear_affinity = bool(party_species) and best_score >= max(
                CLEAR_AFFINITY_MIN_SCORE, CLEAR_AFFINITY_PER_MON * len(party_species)
            )
            if clear_affinity:
                # Highest score, deterministic hash tie-break between equal decks.
                deck_index = min(
                    range(pool_size),
                    key=lambda i: (-scores[i], mix32(0x51A7C0DE ^ (trainer_id * 131 + i))),
                )
                source = "thematic"
            else:
                deck_index = generic_deck_index(trainer_id % pool_size, pool_size)
                source = "hash"

        if not (0 <= deck_index < pool_size):
            fail(f"trainer {trainer_const or trainer_id} resolved to invalid deck {deck_index}")

        method_counts[source] += 1
        assignments.append(
            {
                "trainer_id": trainer_id,
                "trainer_const": trainer_const,
                "trainer_class": trainer_class,
                "party_species": party_species,
                "deck_index": deck_index,
                "deck_name": decks[deck_index][0],
                "source": source,
                "score": scores[deck_index] if scores else 0,
                "best_score": best_score,
                "map_referenced": trainer_const in map_refs,
                "substitutions": substitutions,
            }
        )

    return assignments, method_counts


def write_header(assignments, const_by_id):
    lines = [
        "// Autogenerated by tools/generate_hns_tcg_decks.py; do not edit by hand.",
        "// HnS-only trainer ID -> base thematic deck index plus each trainer's final",
        "// surrogate-substituted 20-card deck. FRLG/Emerald tables are untouched;",
        "// substitutions are audited in tools/hns_deck_assignment.tsv.",
        "#ifndef GUARD_DATA_TRAINER_TCG_DECKS_HNS_H",
        "#define GUARD_DATA_TRAINER_TCG_DECKS_HNS_H",
        "",
        "#if IS_HNS",
        "",
        '#include "global.h"',
        '#include "constants/opponents_hns.h"',
        "",
        "const u16 gTrainerToDeckMapHns[TRAINERS_COUNT_HNS] = {",
    ]
    for row in assignments:
        trainer_id = row["trainer_id"]
        const = const_by_id.get(trainer_id)
        if const:
            lines.append(f"    [{const}] = {row['deck_index']},")
        else:
            lines.append(
                f"    [{trainer_id}] = {row['deck_index']}, // retired slot {HNS_RETIRED_SLOT}"
            )
    lines.extend(["};", "", "const struct TcgDeck gTrainerVariantDecksHns[TRAINERS_COUNT_HNS] = {"])
    for row in assignments:
        trainer_id = row["trainer_id"]
        const = const_by_id.get(trainer_id)
        if const:
            lines.append(f"    [{const}] = {{")
        else:
            lines.append(f"    [{trainer_id}] = {{ // retired slot {HNS_RETIRED_SLOT}")
        cards_str = ", ".join(str(card_id) for card_id in row["deck_cards"])
        lines.append(f'        .name = _("{row["deck_name"]}"),')
        lines.append(f"        .wallpaper = {row['deck_index'] % 4},")
        lines.append(f"        .cards = {{ {cards_str} }},")
        lines.append("    },")
    lines.extend(
        [
            "};",
            "",
            "#endif // IS_HNS",
            "#endif // GUARD_DATA_TRAINER_TCG_DECKS_HNS_H",
            "",
        ]
    )
    OUTPUT_HEADER.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def write_manifest(assignments):
    lines = [
        "\t".join(
            [
                "trainer_id",
                "trainer_const",
                "trainer_class",
                "deck_index",
                "deck_name",
                "source",
                "score",
                "map_referenced",
                "substitutions",
            ]
        )
    ]
    for row in assignments:
        substitutions = "|".join(
            f"{missing}->{fallback}" for missing, fallback in row["substitutions"]
        ) or "-"
        const = row["trainer_const"] or "-"
        trainer_class = row["trainer_class"] or "-"
        lines.append(
            "\t".join(
                [
                    str(row["trainer_id"]),
                    const,
                    trainer_class,
                    str(row["deck_index"]),
                    row["deck_name"],
                    row["source"],
                    str(row["score"]),
                    "yes" if row["map_referenced"] else "no",
                    substitutions,
                ]
            )
        )
    OUTPUT_MANIFEST.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def main():
    for path in (
        ROOT / "src/data/tcg_cards.h",
        ROOT / "src/data/tcg_decks.h",
        ROOT / "src/data/trainers_hns.party",
        ROOT / "include/constants/opponents_hns.h",
    ):
        if not path.is_file():
            fail(f"missing required source file {path}")

    card_info = parse_cards(ROOT)
    default_decks, thematic_decks = parse_decks(ROOT)
    if len(default_decks) != 32:
        fail(f"expected 32 default decks, parsed {len(default_decks)}")
    if len(thematic_decks) != 215:
        fail(f"expected 215 thematic decks, parsed {len(thematic_decks)}")

    # 1. Validate the entire legal pool; selected decks are a subset of this.
    for label, decks in (("default", default_decks), ("thematic", thematic_decks)):
        for index, (name, cards) in enumerate(decks):
            errors = validate_deck(cards, card_info)
            if any(card_id > BASE_CARD_MAX for card_id in cards):
                errors.append("uses FRLG-only surrogate card (>431)")
            if errors:
                fail(f"{label} deck [{index}] {name!r} is illegal: {errors}")

    id_by_const, const_by_id = parse_trainer_constants(ROOT)
    classes = parse_classes(ROOT)
    party = parse_party(ROOT / "src/data/trainers_hns.party", ROOT)
    trainers_by_id = {}
    for entry in party:
        const = entry["id"]
        if const not in id_by_const:
            fail(f"party trainer {const} has no HnS constant")
        trainers_by_id[id_by_const[const]] = entry
    if len(trainers_by_id) != 651:
        fail(f"expected 651 HnS party blocks, parsed {len(trainers_by_id)}")
    missing_party_ids = [
        i for i in range(TRAINERS_COUNT_HNS) if i not in trainers_by_id
    ]
    if missing_party_ids != [0, HNS_RETIRED_SLOT]:
        fail(f"unexpected HnS trainer IDs without party: {missing_party_ids}")
    if const_by_id.get(0) != "TRAINER_NONE":
        fail("TRAINER_NONE is not trainer ID 0")

    # 2. Every HnS party species must have its own card (real or surrogate).
    card_species = {
        info["species"] for info in card_info.values() if info["species"] != "SPECIES_NONE"
    }
    base_card_species = {
        info["species"]
        for card_id, info in card_info.items()
        if card_id <= BASE_CARD_MAX and info["species"] != "SPECIES_NONE"
    }
    party_species = {sp for entry in party for sp in entry["species"]}
    missing_species = sorted(party_species - card_species)
    if missing_species:
        fail(f"HnS party species without a card: {missing_species}")
    fallback_bases = {sp: info["base"] for sp, info in FALLBACK.items()}
    bad_targets = sorted(
        (sp, target) for sp, target in fallback_bases.items() if target not in base_card_species
    )
    if bad_targets:
        fail(f"fallback donors are not base Gen 1 card species: {bad_targets}")
    surrogates = {
        info["species"]: card_id
        for card_id, info in card_info.items()
        if info["species"] in FALLBACK
    }

    species_types = parse_species_types(ROOT)
    map_refs = load_map_references(ROOT, set(id_by_const))

    # 3. Assign every ID 0..652 (TRAINER_NONE and retired 330 included).
    assignments, method_counts = build_assignments(
        trainers_by_id,
        id_by_const,
        const_by_id,
        classes,
        thematic_decks,
        card_info,
        species_types,
        fallback_bases,
        map_refs,
    )
    if len(assignments) != TRAINERS_COUNT_HNS:
        fail(f"expected {TRAINERS_COUNT_HNS} assignments, got {len(assignments)}")

    for row in assignments:
        base_name, base_cards = thematic_decks[row["deck_index"]]
        row["deck_cards"] = substitute_surrogates(
            base_cards, row["party_species"], card_info, surrogates
        )
        errors = validate_deck(row["deck_cards"], card_info)
        if errors:
            fail(
                f"trainer {row['trainer_const'] or row['trainer_id']} final deck invalid: {errors}"
            )

    referenced_ids = {id_by_const[const] for const in map_refs}
    for row in assignments:
        if row["trainer_id"] in referenced_ids:
            if not (0 <= row["deck_index"] < len(thematic_decks)):
                fail(f"map-referenced trainer {row['trainer_const']} has an empty/invalid deck")
            errors = validate_deck(row["deck_cards"], card_info)
            if errors:
                fail(f"map-referenced trainer {row['trainer_const']} deck invalid: {errors}")

    # 4. Curated special decks should have real affinity to their vanilla team.
    for row in assignments:
        if row["source"] == "curated" and row["score"] <= 0:
            fail(
                f"curated deck {row['deck_index']} ({row['deck_name']}) has zero affinity "
                f"for {row['trainer_const']}"
            )

    write_header(assignments, const_by_id)
    write_manifest(assignments)

    substitutions_total = sum(len(row["substitutions"]) for row in assignments)
    substituted_trains = sum(
        1
        for row in assignments
        if row["deck_cards"] != thematic_decks[row["deck_index"]][1]
    )
    print(
        f"HnS decks: {len(assignments)} IDs -> {len(thematic_decks)} legal Gen 1 decks "
        f"(curated={method_counts['curated']}, thematic={method_counts['thematic']}, "
        f"hash={method_counts['hash']}, surrogate-decks={substituted_trains})"
    )
    print(
        f"HnS species: {len(party_species)} party species, {len(FALLBACK)} surrogate cards, "
        f"{substitutions_total} own-card substitutions recorded"
    )
    print(f"Map references: {len(map_refs)} unique HnS trainers, all with legal decks")
    print(f"Wrote {OUTPUT_HEADER.relative_to(ROOT)}")
    print(f"Wrote {OUTPUT_MANIFEST.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
