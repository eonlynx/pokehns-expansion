#include "global.h"
#include "tcg.h"
#include "tcg_challenges.h"
#include "constants/battle.h"

static inline struct ChallengeSettings *TcgChallengeSettings(void)
{
    return &gSaveBlock3Ptr->challengeSettings;
}

u32 TcgChallenges_Hash(u32 seed, u32 value, u16 domain)
{
    u32 x = seed ^ (value * 0x9E3779B1u) ^ ((u32)domain * 0x85EBCA6Bu);

    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

// Randomizer TYPE: every copy of a card ID maps to the same new energy type.
u8 TcgChallenges_GetCardEnergyType(const struct TcgCardInfo *info)
{
    if (info == NULL)
        return NUM_ENERGY_TYPES;
    if (!Tcg_IsModeEnabled()
     || !TcgChallengeSettings()->tx_Random_Type
     || info->cardType > CARD_TYPE_POKEMON_STAGE2)
        return info->energyType;
    return TcgChallenges_Hash(TcgChallenges_GetRandomizerSeed(),
                              info->cardId, TCG_CHALLENGE_DOMAIN_TYPE)
         % NUM_ENERGY_TYPES;
}

// Randomizer EFFECTIVENESS: every copy of a card ID receives the same weakness.
u8 TcgChallenges_GetCardWeaknessType(const struct TcgCardInfo *info)
{
    if (info == NULL)
        return NUM_ENERGY_TYPES;
    if (!Tcg_IsModeEnabled()
     || !TcgChallengeSettings()->tx_Random_TypeEffectiveness
     || info->cardType > CARD_TYPE_POKEMON_STAGE2)
        return info->weaknessType;
    return TcgChallenges_Hash(TcgChallenges_GetRandomizerSeed(),
                              info->cardId, TCG_CHALLENGE_DOMAIN_WEAKNESS)
         % NUM_ENERGY_TYPES;
}

static const struct TcgCardInfo *TcgChallengeRandomPowerSource(
    const struct TcgCardInfo *info)
{
    u32 span = gTcgCardCount;
    u32 start;

    if (info == NULL || !Tcg_IsModeEnabled()
     || !TcgChallengeSettings()->tx_Random_Abilities
     || info->cardType > CARD_TYPE_POKEMON_STAGE2)
        return NULL;

    start = TcgChallenges_Hash(TcgChallenges_GetRandomizerSeed(),
                               info->cardId, TCG_CHALLENGE_DOMAIN_POWER) % span;
    for (u32 step = 0; step < span; step++)
    {
        const struct TcgCardInfo *candidate =
            GetTcgCardInfo((u16)(((start + step) % span) + 1));
        if (candidate != NULL && candidate->pokemonPowerId != 0)
            return candidate;
    }
    return NULL;
}

u16 TcgChallenges_GetCardPowerId(const struct TcgCardInfo *info)
{
    const struct TcgCardInfo *source = TcgChallengeRandomPowerSource(info);

    return (source != NULL) ? source->pokemonPowerId : info->pokemonPowerId;
}

const u8 *TcgChallenges_GetCardPowerName(const struct TcgCardInfo *info)
{
    const struct TcgCardInfo *source = TcgChallengeRandomPowerSource(info);

    return (source != NULL) ? source->powerName : info->powerName;
}

const u8 *TcgChallenges_GetCardPowerDescription(const struct TcgCardInfo *info)
{
    const struct TcgCardInfo *source = TcgChallengeRandomPowerSource(info);

    return (source != NULL) ? source->powerDescription : info->powerDescription;
}

// EVO LIMIT: FIRST blocks Stage 1 -> Stage 2; ALL blocks every evolution.
// The caller owns the TCG-mode gate because the setting is inert outside TCG.
bool8 TcgChallenges_CanEvolveCard(const struct TcgCardInfo *evoInfo)
{
    u8 limit;

    if (evoInfo == NULL)
        return FALSE;
    if (evoInfo->cardType != CARD_TYPE_POKEMON_STAGE1
     && evoInfo->cardType != CARD_TYPE_POKEMON_STAGE2)
        return FALSE;
    if (!Tcg_IsModeEnabled())
        return TRUE;
    limit = TcgChallengeSettings()->tx_Challenges_EvoLimit;
    if (limit == 2)
        return FALSE;
    if (limit == 1 && evoInfo->cardType == CARD_TYPE_POKEMON_STAGE2)
        return FALSE;
    return TRUE;
}

bool8 TcgChallenges_CanUsePokemonBreeder(void)
{
    if (!Tcg_IsModeEnabled())
        return TRUE;
    return TcgChallengeSettings()->tx_Challenges_EvoLimit == 0;
}

// PLAYER ITEMS / TRAINER ITEMS: only Trainer Item cards are blocked. Supporters
// remain playable, matching the RPG rule that only battle items are disabled.
bool8 TcgChallenges_CanUseTrainerItem(u8 side, const struct TcgCardInfo *info)
{
    struct ChallengeSettings *cs = TcgChallengeSettings();

    if (info == NULL || info->cardType != CARD_TYPE_TRAINER_ITEM)
        return TRUE;
    if (!Tcg_IsModeEnabled())
        return TRUE;
    if (side == B_SIDE_PLAYER && cs->tx_Challenges_NoItemPlayer)
        return FALSE;
    if (side == B_SIDE_OPPONENT && cs->tx_Challenges_NoItemTrainer)
        return FALSE;
    return TRUE;
}

// PARTY LIMIT in TCG caps the prize target (win condition), not the deck size.
u8 TcgChallenges_GetPrizeTargetCap(void)
{
    u8 limit;

    if (!Tcg_IsModeEnabled())
        return PARTY_SIZE;
    limit = TcgChallengeSettings()->tx_Challenges_PartyLimit;
    return (limit >= PARTY_SIZE) ? 1 : (PARTY_SIZE - limit);
}

u32 TcgChallenges_GetShopPriceMultiplier(void)
{
    static const u8 sMultipliers[] = { 1, 5, 10, 50 };
    u8 setting;

    if (!Tcg_IsModeEnabled())
        return 1;
    setting = TcgChallengeSettings()->tx_Challenges_Expensive;
    if (setting >= ARRAY_COUNT(sMultipliers))
        return 1;
    return sMultipliers[setting];
}
