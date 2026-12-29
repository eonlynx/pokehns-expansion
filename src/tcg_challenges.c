#include "global.h"
#include "tcg.h"
#include "tcg_challenges.h"
#include "tcg_attack_rules.h"
#include "constants/battle.h"
#include "constants/moves.h"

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

    // Randomizing ABILITIES swaps the Ability of cards that already have one;
    // it must never grant an Ability to a card that was printed without one,
    // so the card pool keeps the same proportion of Ability cards.
    if (info == NULL || !Tcg_IsModeEnabled()
     || !TcgChallengeSettings()->tx_Random_Abilities
     || info->cardType > CARD_TYPE_POKEMON_STAGE2
     || info->pokemonPowerId == 0)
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
    struct TcgCardInfo snapshot;
    const struct TcgCardInfo *source;

    if (info == NULL)
        return 0;
    snapshot = *info;
    info = &snapshot;
    source = TcgChallengeRandomPowerSource(info);
    return (source != NULL) ? source->pokemonPowerId : info->pokemonPowerId;
}

const u8 *TcgChallenges_GetCardPowerName(const struct TcgCardInfo *info)
{
    struct TcgCardInfo snapshot;
    const struct TcgCardInfo *source;

    if (info == NULL)
        return NULL;
    snapshot = *info;
    info = &snapshot;
    source = TcgChallengeRandomPowerSource(info);
    return (source != NULL) ? source->powerName : info->powerName;
}

const u8 *TcgChallenges_GetCardPowerDescription(const struct TcgCardInfo *info)
{
    struct TcgCardInfo snapshot;
    const struct TcgCardInfo *source;

    if (info == NULL)
        return NULL;
    snapshot = *info;
    info = &snapshot;
    source = TcgChallengeRandomPowerSource(info);
    return (source != NULL) ? source->powerDescription : info->powerDescription;
}

static bool8 TcgIsEvolutionPreviousStage(const struct TcgCardInfo *previous,
                                         const struct TcgCardInfo *evo)
{
    if (previous == NULL || evo == NULL || previous->species == SPECIES_NONE)
        return FALSE;
    if (evo->cardType == CARD_TYPE_POKEMON_STAGE1)
        return previous->cardType == CARD_TYPE_POKEMON_BASIC;
    if (evo->cardType == CARD_TYPE_POKEMON_STAGE2)
        return previous->cardType == CARD_TYPE_POKEMON_STAGE1;
    return FALSE;
}

// Randomizer EVOLUTIONS: each evolving card ID maps deterministically to one
// previous-stage species. Copies of the same card ID always share the mapping.
u16 TcgChallenges_GetEffectivePreEvoSpecies(const struct TcgCardInfo *evoInfo)
{
    struct ChallengeSettings *cs = TcgChallengeSettings();
    u8 wantedType;
    u32 span = gTcgCardCount;
    u32 start;
    u16 originalCardId;
    u16 printedPreEvo;

    if (evoInfo == NULL)
        return SPECIES_NONE;
    originalCardId = evoInfo->cardId;
    printedPreEvo = evoInfo->preEvoSpecies;
    if (!Tcg_IsModeEnabled()
     || !cs->tx_Random_Evolutions
     || cs->tx_Random_EvolutionMethods
     || evoInfo->cardType < CARD_TYPE_POKEMON_STAGE1
     || evoInfo->cardType > CARD_TYPE_POKEMON_STAGE2)
        return printedPreEvo;

    wantedType = (evoInfo->cardType == CARD_TYPE_POKEMON_STAGE1)
        ? CARD_TYPE_POKEMON_BASIC : CARD_TYPE_POKEMON_STAGE1;
    start = TcgChallenges_Hash(TcgChallenges_GetRandomizerSeed(),
                               originalCardId, TCG_CHALLENGE_DOMAIN_EVOLUTION) % span;
    for (u32 step = 0; step < span; step++)
    {
        const struct TcgCardInfo *candidate =
            GetTcgCardInfo((u16)(((start + step) % span) + 1));
        if (candidate != NULL
         && candidate->cardType == wantedType
         && candidate->species != SPECIES_NONE)
            return candidate->species;
    }
    return printedPreEvo;
}

// Evolution compatibility for TCG challenges:
// - normal: printed preEvoSpecies match;
// - EVO LINES: any Basic may evolve into any Stage 1 and any Stage 1 into any
//   Stage 2 (species link relaxed);
// - EVOLUTIONS: each evolving card uses its seeded previous-stage species.
bool8 TcgChallenges_IsEvolutionMatch(const struct TcgCardInfo *currentInfo,
                                     const struct TcgCardInfo *evoInfo)
{
    struct ChallengeSettings *cs = TcgChallengeSettings();
    struct TcgCardInfo currentCopy, evoCopy;

    if (currentInfo == NULL || evoInfo == NULL)
        return FALSE;
    currentCopy = *currentInfo;
    evoCopy = *evoInfo;
    currentInfo = &currentCopy;
    evoInfo = &evoCopy;
    if (!TcgIsEvolutionPreviousStage(currentInfo, evoInfo))
        return FALSE;
    if (!Tcg_IsModeEnabled())
        return currentInfo->species == evoInfo->preEvoSpecies;
    if (cs->tx_Random_EvolutionMethods)
        return TRUE;
    if (cs->tx_Random_Evolutions)
    {
        // Keep printed lines legal so prebuilt/starter decks are not bricked,
        // while adding the seeded per-card-ID cross-evolution link.
        if (currentInfo->species == evoInfo->preEvoSpecies)
            return TRUE;
        return currentInfo->species == TcgChallenges_GetEffectivePreEvoSpecies(evoInfo);
    }
    return currentInfo->species == evoInfo->preEvoSpecies;
}

// Pokemon Breeder skips the Stage 1 card in the normal rules. EVO LINES makes
// every Basic compatible with every Stage 2; EVOLUTIONS follows the seeded
// Stage 2 -> Stage 1 -> Basic chain.
bool8 TcgChallenges_CanBreederEvolve(const struct TcgCardInfo *basicInfo,
                                     const struct TcgCardInfo *stage2Info)
{
    struct ChallengeSettings *cs = TcgChallengeSettings();
    struct TcgCardInfo basicCopy, stage2Copy;

    if (basicInfo == NULL || stage2Info == NULL)
        return FALSE;
    basicCopy = *basicInfo;
    stage2Copy = *stage2Info;
    basicInfo = &basicCopy;
    stage2Info = &stage2Copy;
    if (basicInfo->cardType != CARD_TYPE_POKEMON_BASIC
     || stage2Info->cardType != CARD_TYPE_POKEMON_STAGE2
     || basicInfo->species == SPECIES_NONE)
        return FALSE;
    if (!Tcg_IsModeEnabled())
    {
        for (u16 c = 1; c <= gTcgCardCount; c++)
        {
            const struct TcgCardInfo *mid = GetTcgCardInfo(c);
            if (mid != NULL
             && mid->cardType == CARD_TYPE_POKEMON_STAGE1
             && mid->species == stage2Info->preEvoSpecies
             && mid->preEvoSpecies == basicInfo->species)
                return TRUE;
        }
        return FALSE;
    }
    if (cs->tx_Random_EvolutionMethods)
        return TRUE;
    for (u16 c = 1; c <= gTcgCardCount; c++)
    {
        const struct TcgCardInfo *mid = GetTcgCardInfo(c);
        if (mid != NULL
         && TcgChallenges_IsEvolutionMatch(basicInfo, mid)
         && TcgChallenges_IsEvolutionMatch(mid, stage2Info))
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgChallengeAttackSlotValid(const struct TcgCardInfo *info, u8 slot)
{
    u16 move;

    if (info == NULL || slot > 1)
        return FALSE;
    move = (slot == 0) ? info->move1 : info->move2;
    return move != MOVE_NONE;
}

// Randomizer MOVES: deterministic full-attack swap, keyed by card ID and slot.
// Every copy of the same card receives the same source attack.
bool8 TcgChallenges_GetAttackSource(const struct TcgCardInfo *info, u8 slot,
                                    const struct TcgCardInfo **sourceInfo, u8 *sourceSlot)
{
    const struct TcgCardInfo *source = info;
    u16 originalCardId = (info != NULL) ? info->cardId : 0;
    u8 chosenSlot = slot;
    u32 span = gTcgCardCount;
    u32 start;

    if (!TcgChallengeAttackSlotValid(info, slot))
    {
        if (sourceInfo != NULL)
            *sourceInfo = info;
        if (sourceSlot != NULL)
            *sourceSlot = slot;
        return FALSE;
    }
    if (Tcg_IsModeEnabled()
     && TcgChallengeSettings()->tx_Random_Moves
     && info->cardType <= CARD_TYPE_POKEMON_STAGE2)
    {
        start = TcgChallenges_Hash(TcgChallenges_GetRandomizerSeed(),
                                   originalCardId,
                                   TCG_CHALLENGE_DOMAIN_MOVE + slot) % span;
        for (u32 step = 0; step < span; step++)
        {
            const struct TcgCardInfo *candidate =
                GetTcgCardInfo((u16)(((start + step) % span) + 1));
            if (candidate != NULL
             && (candidate->move1 != MOVE_NONE || candidate->move2 != MOVE_NONE))
            {
                u32 choice = TcgChallenges_Hash(TcgChallenges_GetRandomizerSeed(),
                                                originalCardId,
                                                TCG_CHALLENGE_DOMAIN_MOVE_SLOT + slot);
                source = candidate;
                chosenSlot = (choice & 1) ? 1 : 0;
                if (!TcgChallengeAttackSlotValid(source, chosenSlot))
                    chosenSlot ^= 1;
                break;
            }
        }
    }
    if (sourceInfo != NULL)
        *sourceInfo = source;
    if (sourceSlot != NULL)
        *sourceSlot = chosenSlot;
    return TRUE;
}

static const struct TcgCardInfo *TcgChallengeAttackInfo(
    const struct TcgCardInfo *info, u8 slot, u8 *sourceSlot)
{
    const struct TcgCardInfo *source = info;
    u8 chosen = slot;

    TcgChallenges_GetAttackSource(info, slot, &source, &chosen);
    if (sourceSlot != NULL)
        *sourceSlot = chosen;
    return source;
}

u16 TcgChallenges_GetAttackMove(const struct TcgCardInfo *info, u8 slot)
{
    u8 sourceSlot;
    const struct TcgCardInfo *source = TcgChallengeAttackInfo(info, slot, &sourceSlot);

    if (source == NULL)
        return MOVE_NONE;
    return (sourceSlot == 0) ? source->move1 : source->move2;
}

u8 TcgChallenges_GetAttackDamage(const struct TcgCardInfo *info, u8 slot)
{
    u8 sourceSlot;
    const struct TcgCardInfo *source = TcgChallengeAttackInfo(info, slot, &sourceSlot);

    if (source == NULL)
        return 0;
    return (sourceSlot == 0) ? source->move1Damage : source->move2Damage;
}

u16 TcgChallenges_GetAttackEffect(const struct TcgCardInfo *info, u8 slot)
{
    u8 sourceSlot;
    const struct TcgCardInfo *source = TcgChallengeAttackInfo(info, slot, &sourceSlot);

    if (source == NULL)
        return 0;
    return (sourceSlot == 0) ? source->move1Effect : source->move2Effect;
}

const u8 *TcgChallenges_GetAttackName(const struct TcgCardInfo *info, u8 slot)
{
    u8 sourceSlot;
    const struct TcgCardInfo *source = TcgChallengeAttackInfo(info, slot, &sourceSlot);

    if (source == NULL)
        return NULL;
    return (sourceSlot == 0) ? source->move1Name : source->move2Name;
}

const u8 *TcgChallenges_GetAttackDescription(const struct TcgCardInfo *info, u8 slot)
{
    u8 sourceSlot;
    const struct TcgCardInfo *source = TcgChallengeAttackInfo(info, slot, &sourceSlot);

    if (source == NULL)
        return NULL;
    return (sourceSlot == 0) ? source->move1Description : source->move2Description;
}

// Small ring of effective cost buffers. Randomized attacks keep their energy
// count and Colorless requirement, but every non-Colorless requirement is
// retyped to the card's effective energy type (including a randomized TYPE).
#define TCG_ADJUSTED_COST_SLOTS 8
static EWRAM_DATA struct TcgAttackCost sTcgAdjustedAttackCosts[TCG_ADJUSTED_COST_SLOTS];
static u8 sTcgAdjustedCostCursor;

// Retype only ONE non-Colorless energy type in a randomized attack cost:
// prefer the source card's printed type (the attack's affinity), otherwise the
// first non-Colorless energy present. Any secondary non-Colorless requirement
// is preserved. Colorless costs are always preserved.
static void TcgChallengeAdjustAttackCost(const struct TcgAttackCost *raw,
                                         u8 targetType, u8 affinityType,
                                         bool8 requireAffinity,
                                         struct TcgAttackCost *out)
{
    u8 replaceType = 0xFF;
    u8 firstType = 0xFF;
    u8 distinct = 0;

    *out = *raw;
    if (targetType >= NUM_ENERGY_TYPES)
        targetType = ENERGY_COLORLESS;

    for (u8 t = 0; t < NUM_ENERGY_TYPES; t++)
    {
        if (t == ENERGY_COLORLESS || raw->energyCount[t] == 0)
            continue;
        if (firstType == 0xFF)
            firstType = t;
        if (t == affinityType)
            replaceType = t;
        distinct++;
    }
    if (distinct == 0)
        return;
    if (replaceType == 0xFF)
    {
        // An own-card attack whose cost was not the card's printed type is an
        // off-type move: TYPE randomization must leave it untouched.
        if (requireAffinity)
            return;
        replaceType = firstType;
    }
    if (replaceType == targetType)
        return;

    out->energyCount[replaceType] = 0;
    out->energyCount[targetType] += raw->energyCount[replaceType];
}

void TcgChallenges_GetAttackCostValue(const struct TcgCardInfo *info, u8 slot,
                                      struct TcgAttackCost *out)
{
    struct TcgAttackCost zero = {0};
    u8 targetType;
    u8 affinityType;
    bool8 randomMoves;
    bool8 swapped;
    bool8 adjust;
    u8 sourceSlot = slot;
    const struct TcgCardInfo *source;
    const struct TcgAttackCost *raw;

    if (out == NULL)
        return;
    if (info == NULL)
    {
        *out = zero;
        return;
    }
    targetType = TcgChallenges_GetCardEnergyType(info);
    randomMoves = Tcg_IsModeEnabled() && TcgChallengeSettings()->tx_Random_Moves;
    source = TcgChallengeAttackInfo(info, slot, &sourceSlot);
    raw = (source != NULL)
        ? ((sourceSlot == 0) ? &source->move1Cost : &source->move2Cost)
        : NULL;
    if (raw == NULL)
    {
        *out = zero;
        return;
    }
    swapped = randomMoves && source != NULL && source->cardId != info->cardId;
    adjust = Tcg_IsModeEnabled()
          && (swapped || targetType != info->energyType);
    if (!adjust)
    {
        *out = *raw;
        return;
    }

    // A swapped attack is retyped toward the target card's effective type.
    // An own-card attack is retyped only when its cost actually used the
    // card's printed type; off-type moves keep their original energy.
    affinityType = swapped ? source->energyType : info->energyType;
    TcgChallengeAdjustAttackCost(raw, targetType, affinityType,
                                 !swapped, out);
}

const struct TcgAttackCost *TcgChallenges_GetAttackCost(const struct TcgCardInfo *info, u8 slot)
{
    struct TcgAttackCost *buffer;
    u8 targetType;
    u8 affinityType;
    bool8 randomMoves;
    bool8 swapped;
    bool8 needsAdjust;
    u8 sourceSlot = slot;
    const struct TcgCardInfo *source;
    const struct TcgAttackCost *raw;

    if (info == NULL)
        return NULL;
    targetType = TcgChallenges_GetCardEnergyType(info);
    randomMoves = Tcg_IsModeEnabled() && TcgChallengeSettings()->tx_Random_Moves;
    source = TcgChallengeAttackInfo(info, slot, &sourceSlot);
    if (source == NULL)
        return NULL;
    raw = (sourceSlot == 0) ? &source->move1Cost : &source->move2Cost;
    swapped = randomMoves && source->cardId != info->cardId;
    needsAdjust = Tcg_IsModeEnabled()
        && (swapped || targetType != info->energyType);
    // Without a randomizer adjustment, return the card's own persistent cost.
    // Never return a pointer into a stack copy: callers keep this pointer
    // while drawing/using the attack and would read stale garbage.
    if (!needsAdjust)
        return raw;

    affinityType = swapped ? source->energyType : info->energyType;
    buffer = &sTcgAdjustedAttackCosts[sTcgAdjustedCostCursor];
    sTcgAdjustedCostCursor = (sTcgAdjustedCostCursor + 1) % TCG_ADJUSTED_COST_SLOTS;
    TcgChallengeAdjustAttackCost(raw, targetType, affinityType,
                                 !swapped, buffer);
    return buffer;
}

const struct TcgAttackRule *TcgChallenges_GetAttackRule(const struct TcgCardInfo *info, u8 slot)
{
    u8 sourceSlot = slot;
    const struct TcgCardInfo *source = info;

    TcgChallenges_GetAttackSource(info, slot, &source, &sourceSlot);
    if (source == NULL)
        return NULL;
    return TcgAttackRules_Get(source->cardId, sourceSlot);
}

bool8 TcgChallenges_IsAttackBenchOnly(const struct TcgCardInfo *info, u8 slot)
{
    const struct TcgAttackRule *rule = TcgChallenges_GetAttackRule(info, slot);

    if (rule == NULL || TcgChallenges_GetAttackDamage(info, slot) > 0)
        return FALSE;
    return rule->postKind == TCG_POST_DARK_STARMIE
        || rule->postKind == TCG_POST_BENCH_CHOOSE;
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

// KO PENALTY: LOSE 1 removes one owned copy of each KO'd card, while
// LOSE ALL removes every owned copy of that card from the collection.
u16 TcgChallenges_GetPostKnockOutCardCount(u16 currentCount, bool8 loseAllCopies)
{
    if (currentCount == 0 || loseAllCopies)
        return 0;
    return currentCount - 1;
}
