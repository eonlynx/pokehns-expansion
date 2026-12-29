#!/usr/bin/env python3
"""Regenerate the HNS-only TCG item source mapping C tables from the static manifest.

The manifest is the manual per-location/source map.  No ranking or frequency is
evaluated by the game; this script only bakes the committed manifest into the C
header/source tables used at runtime.
"""
import json
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "tools" / "tcg_item_sources_manifest.json"
HEADER = ROOT / "include" / "tcg_item_sources.h"
SOURCE = ROOT / "src" / "tcg_item_sources.c"


def arr(values):
    return "{ " + ", ".join(v or "ITEM_NONE" for v in values) + " }"


def main():
    data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    records = data["locations"]
    counts = Counter(r["card_label"] for r in records)
    expected = {k: v for k, v in data["card_target_counts"].items() if v}
    if dict(counts) != expected:
        raise SystemExit(f"manifest card counts mismatch: {dict(counts)} != {expected}")
    if len(records) != sum(expected.values()):
        raise SystemExit("manifest location count mismatch")

    header = '''#ifndef GUARD_TCG_ITEM_SOURCES_H
#define GUARD_TCG_ITEM_SOURCES_H

#include "global.h"

#if IS_HNS
u16 TcgSource_GetMappedItemForFlag(u16 flagId);
u16 TcgSource_GetTrainerHillPrizeItem(u8 setIdx, u8 listIdx, u8 prizeSlot);
u16 TcgSource_GetArenaPrizeItem(u8 isLong, u8 index);
u16 TcgSource_GetPalacePrizeItem(u8 isLate, u8 index);
u16 TcgSource_GetPyramidPrizeItem(u8 isLong, u8 index);
u16 TcgSource_GetTentPrizeItem(u8 tentId, u8 index);
u16 TcgSource_GetLotteryPrizeItem(u8 index);
u16 TcgSource_GetBugContestPrizeItem(u8 placement, u8 index);
u16 TcgSource_GetRadioRewardItem(u8 index);
u16 TcgSource_GetQuizPrizeItem(u8 questionId);
u16 TcgSource_GetFavorPrizeItem(u8 favorId);
u16 TcgSource_GetMomGiftItem(u8 index);
u16 TcgSource_GetMatchCallGiftItem(u8 trainerIndex, u8 itemIndex);
u16 TcgSource_GetStartPCItem(u8 index);
u16 TcgSource_GetBPShopItem(u8 mapGroup, u8 mapNum, u8 shopKind, u8 index);
u32 TcgSource_BuildShopCardList(u16 sourceId, u16 *out, u32 max);
extern u16 gTcgShopSourceId;
#define TCG_SHOP_CARD_FLAG 0x8000u
#define TCG_SHOP_ENTRY_IS_CARD(entry) (((u16)(entry) & TCG_SHOP_CARD_FLAG) != 0)
#define TCG_SHOP_ENTRY_ID(entry) ((u16)((u16)(entry) & ~TCG_SHOP_CARD_FLAG))
#endif

#endif // GUARD_TCG_ITEM_SOURCES_H
'''
    HEADER.write_text(header, encoding="utf-8", newline="\n")

    flags = data["flag_overrides"]
    pt = data["prize_tables"]
    th = [[[None] * 6 for _ in range(10)] for _ in range(2)]
    for r in records:
        hook = r.get("prize_hook")
        if hook and hook["type"] == "trainer_hill":
            th[hook["set"]][hook["list"]][hook["slot"]] = r["canonical_item"]
    th = [[[x or "ITEM_NONE" for x in row] for row in st] for st in th]

    bp_kind = {
        "sBPVitaminShopEntries": 0,
        "sBPHoldItemShopEntries": 1,
        "sBPHoldItemShopEntries2": 2,
        "sBPPowerShopEntries": 3,
        "sBPPokeBallShopEntries": 4,
        "sBPDecor1ShopEntries": 5,
        "sBPDecor2ShopEntries": 6,
    }
    bp = []
    for r in records:
        if r.get("mart_kind") != "bp":
            continue
        bp.append((r["bp_map"], bp_kind[r["bp_array"]], r["bp_index"], r["canonical_item"]))
    bp = sorted(set(bp))
    start_items = data["start_pc_items"]
    mc = [[x or "ITEM_NONE" for x in row] for row in pt["match_call"]["values"]]
    mc = [row + ["ITEM_NONE"] * (4 - len(row)) for row in mc]

    out = []
    out.append('''#include "global.h"
#include "tcg_item_sources.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/map_groups.h"
#include "constants/maps.h"

#if IS_HNS

EWRAM_DATA u16 gTcgShopSourceId = 0;

struct TcgSourceFlagOverride
{
    u16 flagId;
    u16 itemId;
};
''')
    out.append("static const struct TcgSourceFlagOverride sTcgSourceFlagOverrides[] =\n{")
    for entry in flags:
        out.append(f"    {{ {entry['flag']}, {entry['item']} }},")
    out.append("};")
    out.append('''
u16 TcgSource_GetMappedItemForFlag(u16 flagId)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sTcgSourceFlagOverrides); i++)
        if (sTcgSourceFlagOverrides[i].flagId == flagId)
            return sTcgSourceFlagOverrides[i].itemId;
    return ITEM_NONE;
}
''')
    out.append("static const u16 sTcgTrainerHillPrizes[2][10][6] =\n{")
    for si in range(2):
        out.append("    {")
        for li in range(10):
            out.append("        " + arr(th[si][li]) + ",")
        out.append("    },")
    out.append("};")
    out.append('''
u16 TcgSource_GetTrainerHillPrizeItem(u8 setIdx, u8 listIdx, u8 prizeSlot)
{
    if (setIdx >= 2 || listIdx >= 10 || prizeSlot >= 6)
        return ITEM_NONE;
    return sTcgTrainerHillPrizes[setIdx][listIdx][prizeSlot];
}
''')

    def two_table(prefix, key_early, key_late, fn, first_param, flag):
        out.append(f"static const u16 sTcg{prefix}Early[] = {arr(pt[key_early]['values'])};")
        out.append(f"static const u16 sTcg{prefix}Late[] = {arr(pt[key_late]['values'])};")
        out.append(f'''
u16 {fn}({first_param}, u8 index)
{{
    const u16 *table = {flag} ? sTcg{prefix}Late : sTcg{prefix}Early;
    u32 len = {flag} ? ARRAY_COUNT(sTcg{prefix}Late) : ARRAY_COUNT(sTcg{prefix}Early);
    if (index >= len)
        return ITEM_NONE;
    return table[index];
}}
''')
    two_table("Arena", "arena_short", "arena_long", "TcgSource_GetArenaPrizeItem", "u8 isLong", "isLong")
    two_table("Palace", "palace_early", "palace_late", "TcgSource_GetPalacePrizeItem", "u8 isLate", "isLate")
    two_table("Pyramid", "pyramid_short", "pyramid_long", "TcgSource_GetPyramidPrizeItem", "u8 isLong", "isLong")

    for key, name in [("tent_verdanturf", "sTcgTentVerdanturf"), ("tent_fallarbor", "sTcgTentFallarbor"), ("tent_slateport", "sTcgTentSlateport")]:
        out.append(f"static const u16 {name}[] = {arr(pt[key]['values'])};")
    out.append('''
u16 TcgSource_GetTentPrizeItem(u8 tentId, u8 index)
{
    const u16 *table;
    u32 len;
    switch (tentId)
    {
    case 0: table = sTcgTentVerdanturf; len = ARRAY_COUNT(sTcgTentVerdanturf); break;
    case 1: table = sTcgTentFallarbor; len = ARRAY_COUNT(sTcgTentFallarbor); break;
    case 2: table = sTcgTentSlateport; len = ARRAY_COUNT(sTcgTentSlateport); break;
    default: return ITEM_NONE;
    }
    if (index >= len)
        return ITEM_NONE;
    return table[index];
}
''')
    for key, fn, name in [
        ("lottery", "TcgSource_GetLotteryPrizeItem", "sTcgLotteryPrizes"),
        ("radio", "TcgSource_GetRadioRewardItem", "sTcgRadioRewards"),
        ("quiz", "TcgSource_GetQuizPrizeItem", "sTcgQuizPrizes"),
        ("favor", "TcgSource_GetFavorPrizeItem", "sTcgFavorPrizes"),
        ("mom", "TcgSource_GetMomGiftItem", "sTcgMomGifts"),
    ]:
        out.append(f"static const u16 {name}[] = {arr(pt[key]['values'])};")
        out.append(f'''
u16 {fn}(u8 index)
{{
    if (index >= ARRAY_COUNT({name}))
        return ITEM_NONE;
    return {name}[index];
}}
''')
    for key, name in [("bug_first", "sTcgBugFirst"), ("bug_second", "sTcgBugSecond"), ("bug_third", "sTcgBugThird")]:
        out.append(f"static const u16 {name}[] = {arr(pt[key]['values'])};")
    out.append('''
u16 TcgSource_GetBugContestPrizeItem(u8 placement, u8 index)
{
    const u16 *table;
    u32 len;
    switch (placement)
    {
    case 1: table = sTcgBugFirst; len = ARRAY_COUNT(sTcgBugFirst); break;
    case 2: table = sTcgBugSecond; len = ARRAY_COUNT(sTcgBugSecond); break;
    case 3: table = sTcgBugThird; len = ARRAY_COUNT(sTcgBugThird); break;
    default: return ITEM_NONE;
    }
    if (index >= len)
        return ITEM_NONE;
    return table[index];
}
''')
    out.append("static const u16 sTcgMatchCallGifts[][4] =\n{")
    for row in mc:
        out.append("    " + arr(row) + ",")
    out.append("};")
    out.append('''
u16 TcgSource_GetMatchCallGiftItem(u8 trainerIndex, u8 itemIndex)
{
    if (trainerIndex >= ARRAY_COUNT(sTcgMatchCallGifts) || itemIndex >= 4)
        return ITEM_NONE;
    return sTcgMatchCallGifts[trainerIndex][itemIndex];
}
''')
    out.append(f"static const u16 sTcgStartPCItems[] = {arr(start_items)};")
    out.append('''
u16 TcgSource_GetStartPCItem(u8 index)
{
    if (index >= ARRAY_COUNT(sTcgStartPCItems))
        return ITEM_NONE;
    return sTcgStartPCItems[index];
}
''')
    out.append('''
struct TcgSourceBPShopOverride
{
    u8 mapGroup;
    u8 mapNum;
    u8 shopKind;
    u8 itemIndex;
    u16 itemId;
};

static const struct TcgSourceBPShopOverride sTcgSourceBPOverrides[] =
{''')
    for mapid, kind, idx, val in bp:
        out.append(f"    {{ MAP_GROUP({mapid}), MAP_NUM({mapid}), {kind}, {idx}, {val} }},")
    out.append('''};

u16 TcgSource_GetBPShopItem(u8 mapGroup, u8 mapNum, u8 shopKind, u8 index)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sTcgSourceBPOverrides); i++)
    {
        const struct TcgSourceBPShopOverride *entry = &sTcgSourceBPOverrides[i];
        if (entry->mapGroup == mapGroup && entry->mapNum == mapNum
         && entry->shopKind == shopKind && entry->itemIndex == index)
            return entry->itemId;
    }
    return ITEM_NONE;
}

struct TcgShopGroupCards
{
    u16 sourceId;
    const u16 *cards;
    u32 count;
};
''')
    stores = data.get("mart_stores", [])
    for store in stores:
        # Store entries keep the order of the original non-TCG shop list(s),
        # including unreplaced real items such as Poke Balls or TMs.
        entries = []
        for entry in store["entries"]:
            if entry["kind"] == "card":
                entries.append(f"TCG_SHOP_CARD_FLAG | {entry['id']}")
            else:
                entries.append(entry["item"])
        joined = ", ".join(entries)
        out.append(f"static const u16 sTcgShopCards_{store['source_id']}[] = {{ {joined} }};")
    out.append("static const struct TcgShopGroupCards sTcgShopGroups[] =\n{")
    for store in stores:
        out.append(f"    {{ {store['source_id']}, sTcgShopCards_{store['source_id']}, ARRAY_COUNT(sTcgShopCards_{store['source_id']}) }},")
    out.append('''};

u32 TcgSource_BuildShopCardList(u16 sourceId, u16 *out, u32 max)
{
    u32 i, j, count = 0;

    if (sourceId == 0 || out == NULL || max == 0)
        return 0;
    for (i = 0; i < ARRAY_COUNT(sTcgShopGroups); i++)
    {
        const struct TcgShopGroupCards *group = &sTcgShopGroups[i];
        if (group->sourceId != sourceId)
            continue;
        for (j = 0; j < group->count && count < max; j++)
            out[count++] = group->cards[j];
        return count;
    }
    return 0;
}
''')
    out.append("#endif // IS_HNS\n")
    SOURCE.write_text("\n".join(out), encoding="utf-8", newline="\n")
    print(f"Generated {HEADER.relative_to(ROOT)} and {SOURCE.relative_to(ROOT)} from {len(records)} mapped locations.")


if __name__ == "__main__":
    main()
