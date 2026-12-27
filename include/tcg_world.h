#ifndef GUARD_TCG_WORLD_H
#define GUARD_TCG_WORLD_H

#include "global.h"

// TCG-only progression state. These bits live in SaveBlock3->tcg.progressFlags
// and never touch the HnS story flags/vars.
#define TCG_PROGRESS_INTRO_DONE      (1u << 0)
#define TCG_PROGRESS_MODE_CHOSEN     (1u << 1)
#define TCG_PROGRESS_RIVAL_REWARD    (1u << 2)
#define TCG_PROGRESS_STARTER_PACK    (1u << 3)
#define TCG_PROGRESS_JOHTO_CLEARED   (1u << 4)
#define TCG_PROGRESS_KANTO_CLEARED   (1u << 5)
#define TCG_PROGRESS_PACK_OPENED     (1u << 6)
#define TCG_PROGRESS_QUICK_SWAP_READY (1u << 7)
#define TCG_PROGRESS_GYM_BASE        8
#define TCG_PROGRESS_GYM_COUNT       16
#define TCG_WORLD_GYM_COUNT          16
#define TCG_WORLD_GEN1_CARD_MAX      431
#define TCG_WORLD_SHOP_TIER_COUNT    6
#define TCG_WORLD_PACK_COUNT         8
#define TCG_WORLD_PACK_SIZE          5

#define TCG_WORLD_GYM_BIT(gymId) \
    ((u32)1u << (TCG_PROGRESS_GYM_BASE + (gymId)))

u8 TcgWorld_HnsStarterDeckIndex(u8 starterMon);
u32 TcgWorld_StarterDeckMask(u8 starterMon);

u8 TcgWorld_GetGymDeckIndex(u8 gymId);
u8 TcgWorld_GetGymRewardPack(u8 gymId);
u32 TcgWorld_GymProgressBit(u8 gymId);
u32 TcgWorld_UpdateDerivedProgress(u32 progressFlags);
u8 TcgWorld_CountGymBits(u32 progressFlags, u8 firstGym, u8 count);

u8 TcgWorld_GetShopTier(u32 progressFlags);
const u16 *TcgWorld_GetShopInventory(u8 tier);
u8 TcgWorld_GetShopCardCount(u8 tier);
u16 TcgWorld_GetCardPrice(u16 cardId);

u8 TcgWorld_GetPackCount(void);
const u8 *TcgWorld_GetPackName(u8 packId);
u8 TcgWorld_GetPackSetCode(u8 packId);
u16 TcgWorld_GetPackPrice(u8 packId);
u8 TcgWorld_IsPackUnlocked(u8 packId, u32 progressFlags);
u8 TcgWorld_GetPackPoolCount(u8 packId);
u16 TcgWorld_GetPackPoolCard(u8 packId, u8 index);
u8 TcgWorld_OpenPack(u8 packId, u32 *state, u16 *outCards, u8 maxCards);

#endif // GUARD_TCG_WORLD_H
