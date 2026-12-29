#include "global.h"
#include "tcg.h"
#include "tcg_challenges.h"
#include "tcg_world.h"
#include "data/tcg_hns_world.h"

// Phase 6 HnS starter translation: Chikorita, Cyndaquil and Totodile map to
// the Grass/Bulbasaur, Fire/Charmander and Water/Squirtle thematic decks.
// VAR_STARTER_MON itself is never rewritten.
u8 TcgWorld_HnsStarterDeckIndex(u8 starterMon)
{
    switch (starterMon)
    {
    case 0:
        return DEFAULT_DECK_BULBASAUR;
    case 1:
        return DEFAULT_DECK_CHARMANDER;
    case 2:
        return DEFAULT_DECK_SQUIRTLE;
    default:
        return DEFAULT_DECK_BULBASAUR;
    }
}

u32 TcgWorld_StarterDeckMask(u8 starterMon)
{
    return (u32)1u << TcgWorld_HnsStarterDeckIndex(starterMon);
}

u8 TcgWorld_GetGymDeckIndex(u8 gymId)
{
    if (gymId >= TCG_WORLD_GYM_COUNT)
        return 0xFF;
    return sTcgGymDeckIndex[gymId];
}

u8 TcgWorld_GetGymRewardPack(u8 gymId)
{
    if (gymId >= TCG_WORLD_GYM_COUNT)
        return 0xFF;
    return sTcgGymRewardPack[gymId];
}

u32 TcgWorld_GymProgressBit(u8 gymId)
{
    if (gymId >= TCG_WORLD_GYM_COUNT)
        return 0;
    return TCG_WORLD_GYM_BIT(gymId);
}

u8 TcgWorld_CountGymBits(u32 progressFlags, u8 firstGym, u8 count)
{
    u8 total = 0;

    for (u8 i = 0; i < count && firstGym + i < TCG_WORLD_GYM_COUNT; i++)
    {
        if (progressFlags & TCG_WORLD_GYM_BIT(firstGym + i))
            total++;
    }
    return total;
}

// Johto/Kanto completion bits are derived only from the 16 gym progress bits.
u32 TcgWorld_UpdateDerivedProgress(u32 progressFlags)
{
    if (TcgWorld_CountGymBits(progressFlags, 0, 8) == 8)
        progressFlags |= TCG_PROGRESS_JOHTO_CLEARED;
    if (TcgWorld_CountGymBits(progressFlags, 8, 8) == 8)
        progressFlags |= TCG_PROGRESS_KANTO_CLEARED;
    return progressFlags;
}

u8 TcgWorld_GetShopTier(u32 progressFlags)
{
    u8 johto = TcgWorld_CountGymBits(progressFlags, 0, 8);
    u8 kanto = TcgWorld_CountGymBits(progressFlags, 8, 8);

    if (!(progressFlags & TCG_PROGRESS_INTRO_DONE))
        return 0;
    if (kanto >= 4)
        return 5;
    if (kanto >= 1 || johto >= 8)
        return 4;
    if (johto >= 6)
        return 3;
    if (johto >= 4)
        return 2;
    if (johto >= 2)
        return 1;
    return 0;
}

const u16 *TcgWorld_GetShopInventory(u8 tier)
{
    if (tier >= TCG_WORLD_SHOP_TIER_COUNT)
        return sTcgShopInventories[0];
    return sTcgShopInventories[tier];
}

u8 TcgWorld_GetShopCardCount(u8 tier)
{
    const u16 *items = TcgWorld_GetShopInventory(tier);
    u8 count = 0;

    while (items[count] != 0 && count < 255)
        count++;
    return count;
}

u16 TcgWorld_GetCardPrice(u16 cardId)
{
    const struct TcgCardInfo *info;
    u32 price;

    if (cardId == 0 || cardId > TCG_WORLD_GEN1_CARD_MAX)
        return 0;

    info = GetTcgCardInfo(cardId);
    if (info == NULL)
        return 0;

    switch (info->cardType)
    {
    case CARD_TYPE_POKEMON_BASIC:
        price = 200 + info->maxHp + (cardId % 5) * 25;
        break;
    case CARD_TYPE_POKEMON_STAGE1:
        price = 300 + info->maxHp + (cardId % 5) * 25;
        break;
    case CARD_TYPE_POKEMON_STAGE2:
        price = 450 + info->maxHp + (cardId % 5) * 25;
        break;
    case CARD_TYPE_TRAINER_ITEM:
        price = 150 + (cardId % 7) * 25;
        break;
    default:
        price = 250 + (cardId % 7) * 50;
        break;
    }

    // ULTRA EXPENSIVE!: applies to the TCG card shop as well as packs.
    price *= TcgChallenges_GetShopPriceMultiplier();
    return (price > 0xFFFF) ? 0xFFFF : (u16)price;
}

u8 TcgWorld_GetPackCount(void)
{
    return TCG_WORLD_PACK_COUNT;
}

const u8 *TcgWorld_GetPackName(u8 packId)
{
    if (packId >= TCG_WORLD_PACK_COUNT)
        return sTcgPackNames[0];
    return sTcgPackNames[packId];
}

u8 TcgWorld_GetPackSetCode(u8 packId)
{
    if (packId >= TCG_WORLD_PACK_COUNT)
        return 0;
    return sTcgPackSetCodes[packId];
}

u16 TcgWorld_GetPackPrice(u8 packId)
{
    u32 price;

    if (packId >= TCG_WORLD_PACK_COUNT)
        return 0;
    price = (u32)sTcgPackPrices[packId] * TcgChallenges_GetShopPriceMultiplier();
    return (price > 0xFFFF) ? 0xFFFF : (u16)price;
}

u8 TcgWorld_IsPackUnlocked(u8 packId, u32 progressFlags)
{
    u8 johto;
    u8 kanto;

    if (packId >= TCG_WORLD_PACK_COUNT || !(progressFlags & TCG_PROGRESS_INTRO_DONE))
        return FALSE;

    johto = TcgWorld_CountGymBits(progressFlags, 0, 8);
    kanto = TcgWorld_CountGymBits(progressFlags, 8, 8);

    switch (packId)
    {
    case 0:
        return TRUE;
    case 1:
        return johto >= 2;
    case 2:
        return johto >= 4;
    case 3:
        return johto >= 6;
    case 4:
        return johto >= 8;
    case 5:
        return kanto >= 2;
    case 6:
        return kanto >= 4;
    default:
        return kanto >= 6;
    }
}

u8 TcgWorld_GetPackPoolCount(u8 packId)
{
    if (packId >= TCG_WORLD_PACK_COUNT)
        return 0;
    return sTcgPackPoolCounts[packId];
}

u16 TcgWorld_GetPackPoolCard(u8 packId, u8 index)
{
    if (packId >= TCG_WORLD_PACK_COUNT || index >= sTcgPackPoolCounts[packId])
        return 0;
    return sTcgPackPools[packId][index];
}

// Deterministic 5-card booster opener. The GBA caller seeds *state from
// Random(); host tests use fixed seeds to verify repeatability and bounds.
u8 TcgWorld_OpenPack(u8 packId, u32 *state, u16 *outCards, u8 maxCards)
{
    u8 poolCount;
    u8 count = 0;
    u32 seed;

    if (state == NULL || outCards == NULL || maxCards == 0
     || packId >= TCG_WORLD_PACK_COUNT)
        return 0;

    poolCount = TcgWorld_GetPackPoolCount(packId);
    if (poolCount == 0)
        return 0;

    seed = *state;
    while (count < maxCards && count < TCG_WORLD_PACK_SIZE)
    {
        seed = seed * 1103515245u + 12345u;
        outCards[count++] = sTcgPackPools[packId][(seed >> 16) % poolCount];
    }
    *state = seed;
    return count;
}
