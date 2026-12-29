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

bool8 TcgChallenges_GetAttackSource(const struct TcgCardInfo *info, u8 slot,
                                    const struct TcgCardInfo **sourceInfo, u8 *sourceSlot);
u16 TcgChallenges_GetAttackMove(const struct TcgCardInfo *info, u8 slot);
u8 TcgChallenges_GetAttackDamage(const struct TcgCardInfo *info, u8 slot);
u16 TcgChallenges_GetAttackEffect(const struct TcgCardInfo *info, u8 slot);
const u8 *TcgChallenges_GetAttackName(const struct TcgCardInfo *info, u8 slot);
const u8 *TcgChallenges_GetAttackDescription(const struct TcgCardInfo *info, u8 slot);
const struct TcgAttackCost *TcgChallenges_GetAttackCost(const struct TcgCardInfo *info, u8 slot);
void TcgChallenges_GetAttackCostValue(const struct TcgCardInfo *info, u8 slot, struct TcgAttackCost *out);
const struct TcgAttackRule *TcgChallenges_GetAttackRule(const struct TcgCardInfo *info, u8 slot);
bool8 TcgChallenges_IsAttackBenchOnly(const struct TcgCardInfo *info, u8 slot);

u16 TcgChallenges_GetEffectivePreEvoSpecies(const struct TcgCardInfo *evoInfo);
bool8 TcgChallenges_IsEvolutionMatch(const struct TcgCardInfo *currentInfo,
                                     const struct TcgCardInfo *evoInfo);
bool8 TcgChallenges_CanBreederEvolve(const struct TcgCardInfo *basicInfo,
                                     const struct TcgCardInfo *stage2Info);
bool8 TcgChallenges_CanEvolveCard(const struct TcgCardInfo *evoInfo);
bool8 TcgChallenges_CanUsePokemonBreeder(void);
bool8 TcgChallenges_CanUseTrainerItem(u8 side, const struct TcgCardInfo *info);

u8 TcgChallenges_GetPrizeTargetCap(void);
u32 TcgChallenges_GetShopPriceMultiplier(void);
u16 TcgChallenges_GetPostKnockOutCardCount(u16 currentCount, bool8 loseAllCopies);

#endif // GUARD_TCG_CHALLENGES_H
