#ifndef GUARD_TCG_CHALLENGES_H
#define GUARD_TCG_CHALLENGES_H

#include "global.h"
#include "tcg.h"

// Domains keep independent per-card random streams deterministic: every copy
// of a card ID receives the same value for the same domain and seed.
enum TcgChallengeDomain
{
    TCG_CHALLENGE_DOMAIN_TYPE = 1,
    TCG_CHALLENGE_DOMAIN_WEAKNESS,
    TCG_CHALLENGE_DOMAIN_POWER,
    TCG_CHALLENGE_DOMAIN_EVOLUTION,
    TCG_CHALLENGE_DOMAIN_MOVE,
    TCG_CHALLENGE_DOMAIN_MOVE_SLOT,
    TCG_CHALLENGE_DOMAIN_DECK,
    TCG_CHALLENGE_DOMAIN_STARTER,
};

// Implemented in tcg.c (game) and the host harness stub.
u32 TcgChallenges_GetRandomizerSeed(void);

u32 TcgChallenges_Hash(u32 seed, u32 value, u16 domain);

u8 TcgChallenges_GetCardEnergyType(const struct TcgCardInfo *info);
u8 TcgChallenges_GetCardWeaknessType(const struct TcgCardInfo *info);

u16 TcgChallenges_GetCardPowerId(const struct TcgCardInfo *info);
const u8 *TcgChallenges_GetCardPowerName(const struct TcgCardInfo *info);
const u8 *TcgChallenges_GetCardPowerDescription(const struct TcgCardInfo *info);

bool8 TcgChallenges_CanEvolveCard(const struct TcgCardInfo *evoInfo);
bool8 TcgChallenges_CanUsePokemonBreeder(void);
bool8 TcgChallenges_CanUseTrainerItem(u8 side, const struct TcgCardInfo *info);

u8 TcgChallenges_GetPrizeTargetCap(void);
u32 TcgChallenges_GetShopPriceMultiplier(void);

#endif // GUARD_TCG_CHALLENGES_H
