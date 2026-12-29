#include "global.h"
#include "tcg.h"
#include "tcg_evolution_rewards.h"
#include "tcg_shiny.h"
#include "tcg_challenges.h"
#include "tcg_wins.h"
#include "pokedex.h"
#include "random.h"
#include "constants/pokedex.h"
#include "constants/species.h"

#define TCG_EVO_REWARD_SPECIES_BYTES ((NUM_SPECIES + 7) / 8)
#define TCG_EVO_REWARD_MAX_TRIGGER_LINES DECK_SIZE

static EWRAM_DATA bool8 sDebugAllowAnyRewards = FALSE;

struct TcgEvolutionTriggerInfo
{
    u16 typeMask;
    u16 lineBaseSpecies[TCG_EVO_REWARD_MAX_TRIGGER_LINES];
    u8 lineCount;
    u16 maxMilestone;
    bool8 any;
};

static bool8 TcgEvoRewards_IsValidSpecies(u16 species)
{
    return (species != SPECIES_NONE
         && species < NUM_SPECIES
         && species != SPECIES_EGG) ? TRUE : FALSE;
}

static bool8 TcgEvoRewards_BitGet(const u8 *bits, u16 species)
{
    return ((bits[species >> 3] >> (species & 7)) & 1u) ? TRUE : FALSE;
}

static void TcgEvoRewards_BitSet(u8 *bits, u16 species)
{
    bits[species >> 3] |= (u8)(1u << (species & 7));
}

u16 TcgEvoRewards_GetStageBaseWins(u8 stage)
{
    if (stage == TCG_EVO_REWARD_STAGE_1)
        return TCG_EVO_REWARD_STAGE1_WINS;
    if (stage == TCG_EVO_REWARD_STAGE_2)
        return TCG_EVO_REWARD_STAGE2_WINS;
    return 0;
}

bool8 TcgEvoRewards_IsStageCard(const struct TcgCardInfo *info, u8 stage)
{
    if (info == NULL)
        return FALSE;
    if (stage == TCG_EVO_REWARD_STAGE_1)
        return (info->cardType == CARD_TYPE_POKEMON_STAGE1) ? TRUE : FALSE;
    if (stage == TCG_EVO_REWARD_STAGE_2)
        return (info->cardType == CARD_TYPE_POKEMON_STAGE2) ? TRUE : FALSE;
    return FALSE;
}

static const struct TcgCardInfo *TcgEvoRewards_FindSpeciesCard(u16 species)
{
    u16 cardId;

    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

        if (info != NULL
         && info->species == species
         && info->cardType <= CARD_TYPE_POKEMON_STAGE2)
            return info;
    }
    return NULL;
}

// Follow the TCG pre-evolution metadata to the base (Basic) species of the
// line.  This deliberately uses the card catalogue instead of RPG species
// evolution tables, so forms such as Alolan Exeggutor follow their own card
// metadata and Exeggutor (a Stage 1 card in this catalogue) stays Stage 1.
static u16 TcgEvoRewards_GetLineBaseSpecies(u16 species)
{
    u16 current = species;
    u8 depth;

    for (depth = 0; depth < 3; depth++)
    {
        const struct TcgCardInfo *info = TcgEvoRewards_FindSpeciesCard(current);

        if (info == NULL || info->cardType == CARD_TYPE_POKEMON_BASIC)
            break;
        if (info->preEvoSpecies == SPECIES_NONE
         || info->preEvoSpecies == current)
            break;
        current = info->preEvoSpecies;
    }
    return current;
}

bool8 TcgEvoRewards_IsCardOwned(u16 cardId)
{
    return (TcgSave_GetCardCount(cardId) > 0) ? TRUE : FALSE;
}

bool8 TcgEvoRewards_IsSpeciesOwned(u16 species)
{
    u16 cardId;

    if (!TcgEvoRewards_IsValidSpecies(species))
        return FALSE;
    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

        if (info != NULL
         && info->species == species
         && TcgSave_GetCardCount(cardId) > 0)
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgEvoRewards_IsSpeciesRegisteredWithBits(u16 species, const u8 *ownedBits)
{
    enum NationalDexOrder dexNum;

    if (!TcgEvoRewards_IsValidSpecies(species))
        return FALSE;

    // Prefer the Pokedex captured flag: in TCG it is rebuilt from the owned
    // card collection, so it is the canonical "have this Pokemon" record.
    dexNum = SpeciesToNationalPokedexNum(species);
    if (dexNum != NATIONAL_DEX_NONE && dexNum <= NATIONAL_DEX_COUNT
     && GetSetPokedexFlag(dexNum, FLAG_GET_CAUGHT))
        return TRUE;

    // Collection fallback in case the dex flags have not been synced yet.
    if (ownedBits != NULL)
        return TcgEvoRewards_BitGet(ownedBits, species);
    return TcgEvoRewards_IsSpeciesOwned(species);
}

bool8 TcgEvoRewards_IsSpeciesRegistered(u16 species)
{
    return TcgEvoRewards_IsSpeciesRegisteredWithBits(species, NULL);
}

static void TcgEvoRewards_BuildOwnedSpeciesBits(u8 *ownedBits)
{
    u16 cardId;

    memset(ownedBits, 0, TCG_EVO_REWARD_SPECIES_BYTES);
    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

        if (info != NULL
         && TcgEvoRewards_IsValidSpecies(info->species)
         && TcgSave_GetCardCount(cardId) > 0)
            TcgEvoRewards_BitSet(ownedBits, info->species);
    }
}

static bool8 TcgEvoRewards_LineInTriggerList(const struct TcgEvolutionTriggerInfo *trigger,
                                             u16 lineBaseSpecies)
{
    u8 i;

    for (i = 0; i < trigger->lineCount; i++)
        if (trigger->lineBaseSpecies[i] == lineBaseSpecies)
            return TRUE;
    return FALSE;
}

static void TcgEvoRewards_CollectTriggers(const struct TcgWinMilestoneCard *cards,
                                          u8 cardCount, u8 stage,
                                          struct TcgEvolutionTriggerInfo *out)
{
    u16 baseWins = TcgEvoRewards_GetStageBaseWins(stage);
    u8 i;

    memset(out, 0, sizeof(*out));
    if (baseWins == 0)
        return;

    for (i = 0; i < cardCount; i++)
    {
        u16 crossed = TcgWins_GetCrossedMilestone(cards[i].previousWins,
                                                  cards[i].newWins);
        const struct TcgCardInfo *info;

        if (crossed < baseWins)
            continue;
        info = GetTcgCardInfo(cards[i].cardId);
        if (info == NULL)
            continue;

        out->any = TRUE;
        if (crossed > out->maxMilestone)
            out->maxMilestone = crossed;

        // Trainer cards contribute their printed colorless type; Pokemon
        // cards contribute their effective elemental type.
        {
            u8 type = TcgChallenges_GetCardEnergyType(info);

            if (type < NUM_ENERGY_TYPES)
                out->typeMask |= (u16)(1u << type);
        }

        if (TcgEvoRewards_IsValidSpecies(info->species)
         && info->cardType <= CARD_TYPE_POKEMON_STAGE2)
        {
            u16 base = TcgEvoRewards_GetLineBaseSpecies(info->species);

            if (TcgEvoRewards_IsValidSpecies(base)
             && !TcgEvoRewards_LineInTriggerList(out, base)
             && out->lineCount < TCG_EVO_REWARD_MAX_TRIGGER_LINES)
                out->lineBaseSpecies[out->lineCount++] = base;
        }
    }

    // COLORLESS is always part of the reward type pool.
    out->typeMask |= (u16)(1u << ENERGY_COLORLESS);
}

static bool8 TcgEvoRewards_IsCandidateEligible(u16 cardId, u8 stage,
                                               const struct TcgEvolutionTriggerInfo *trigger,
                                               const u8 *ownedBits,
                                               bool8 requireRegistration,
                                               u16 *outRootSpecies,
                                               u16 *outSpecies)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    u8 type;

    if (info == NULL)
        return FALSE;
    // encounterWeight 0 cards are generated trainer-only surrogates (or
    // otherwise non-obtainable cards), never valid reward cards.
    if (info->encounterWeight == 0)
        return FALSE;
    if (!TcgEvoRewards_IsStageCard(info, stage))
        return FALSE;
    if (!TcgEvoRewards_IsValidSpecies(info->species))
        return FALSE;

    type = TcgChallenges_GetCardEnergyType(info);
    if (type >= NUM_ENERGY_TYPES || !(trigger->typeMask & (1u << type)))
        return FALSE;

    {
        u16 root = TcgEvoRewards_GetLineBaseSpecies(info->species);

        if (!TcgEvoRewards_IsValidSpecies(root))
            return FALSE;
        if (requireRegistration
         && !TcgEvoRewards_IsSpeciesRegisteredWithBits(root, ownedBits))
            return FALSE;
        if (outRootSpecies != NULL)
            *outRootSpecies = root;
    }
    if (outSpecies != NULL)
        *outSpecies = info->species;
    return TRUE;
}

// Base weight is 1.  The deterministic shiny profile scales normal cards by
// TCG_SHINY_WEIGHT_NORMAL (4) and shiny cards by UNSEEN (2) or SEEN (1), so a
// shiny variant is rarer than a normal one.  Tune the two reward multipliers
// above without touching the selection routine.
static u32 TcgEvoRewards_GetWeightInternal(u16 cardId, u16 species,
                                           bool8 triggerLineMissing,
                                           bool8 cardUnowned)
{
    u32 weight = 1u;

    if (TcgShiny_IsCardShiny(cardId))
    {
        if (TcgShiny_SpeciesHasSeenShiny(species))
            weight *= TCG_SHINY_WEIGHT_SEEN;
        else
            weight *= TCG_SHINY_WEIGHT_UNSEEN;
    }
    else
    {
        weight *= TCG_SHINY_WEIGHT_NORMAL;
    }

    if (triggerLineMissing)
        weight *= TCG_EVO_REWARD_TRIGGER_LINE_BOOST;
    if (cardUnowned)
        weight *= TCG_EVO_REWARD_UNOWNED_CARD_BOOST;
    return weight;
}

u32 TcgEvoRewards_GetCandidateWeight(u16 cardId, bool8 triggerLineMissing)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

    if (info == NULL
     || !TcgEvoRewards_IsValidSpecies(info->species)
     || info->encounterWeight == 0)
        return 0;
    return TcgEvoRewards_GetWeightInternal(cardId, info->species,
                                           triggerLineMissing,
                                           !TcgEvoRewards_IsCardOwned(cardId));
}

void TcgEvoRewards_SetDebugAllowAnyRewards(bool8 allow)
{
    sDebugAllowAnyRewards = allow ? TRUE : FALSE;
}

bool8 TcgEvoRewards_GetDebugAllowAnyRewards(void)
{
    return sDebugAllowAnyRewards;
}

static bool8 TcgEvoRewards_TryStage(const struct TcgWinMilestoneCard *cards,
                                    u8 cardCount, u8 stage, u32 randomValue,
                                    struct TcgEvolutionRewardResult *out)
{
    struct TcgEvolutionTriggerInfo trigger;
    u8 ownedSpeciesBits[TCG_EVO_REWARD_SPECIES_BYTES];
    u16 baseWins;
    bool8 allowDuplicateFallback;
    bool8 allowAnyRewards = TcgEvoRewards_GetDebugAllowAnyRewards();
    bool8 requireRegistration = allowAnyRewards ? FALSE : TRUE;
    bool8 anyCandidate = FALSE;
    bool8 hasMissingSpecies = FALSE;
    u16 cardId;
    u32 totalWeight = 0;
    u32 roll;

    TcgEvoRewards_CollectTriggers(cards, cardCount, stage, &trigger);
    if (!trigger.any)
        return FALSE;

    baseWins = TcgEvoRewards_GetStageBaseWins(stage);
    // Exactly the base milestone may fall back to a duplicate when every
    // eligible evolution species is already owned.  Higher milestones are
    // missing-only and grant nothing once every eligible species is owned.
    allowDuplicateFallback = (trigger.maxMilestone == baseWins) ? TRUE : FALSE;

    TcgEvoRewards_BuildOwnedSpeciesBits(ownedSpeciesBits);

    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        u16 species = 0;

        if (!TcgEvoRewards_IsCandidateEligible(cardId, stage, &trigger,
                                               ownedSpeciesBits,
                                               requireRegistration,
                                               NULL, &species))
            continue;
        anyCandidate = TRUE;
        if (!TcgEvoRewards_BitGet(ownedSpeciesBits, species))
        {
            hasMissingSpecies = TRUE;
            break;
        }
    }

    if (!anyCandidate)
        return FALSE;
    if (!allowAnyRewards && !hasMissingSpecies && !allowDuplicateFallback)
        return FALSE;

    // Weight pass.  If any evolution species is missing, owned species are
    // discarded completely (owning one printing of a species is enough -- the
    // reward does not chase the remaining printings of that same Pokemon).
    // The debug toggle includes every eligible card and bypasses this filter.
    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        u16 root = 0;
        u16 species = 0;
        bool8 speciesMissing;
        bool8 triggerBoost;
        bool8 cardUnowned;
        u32 weight;

        if (!TcgEvoRewards_IsCandidateEligible(cardId, stage, &trigger,
                                               ownedSpeciesBits,
                                               requireRegistration,
                                               &root, &species))
            continue;
        speciesMissing = TcgEvoRewards_BitGet(ownedSpeciesBits, species) ? FALSE : TRUE;
        if (!allowAnyRewards && hasMissingSpecies && !speciesMissing)
            continue;

        triggerBoost = ((allowAnyRewards || hasMissingSpecies)
                     && TcgEvoRewards_LineInTriggerList(&trigger, root)) ? TRUE : FALSE;
        cardUnowned = (TcgSave_GetCardCount(cardId) == 0) ? TRUE : FALSE;
        weight = TcgEvoRewards_GetWeightInternal(cardId, species,
                                                 triggerBoost, cardUnowned);
        totalWeight += weight;
    }

    if (totalWeight == 0)
        return FALSE;

    roll = randomValue % totalWeight;
    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        u16 root = 0;
        u16 species = 0;
        bool8 speciesMissing;
        bool8 triggerBoost;
        bool8 cardUnowned;
        u32 weight;

        if (!TcgEvoRewards_IsCandidateEligible(cardId, stage, &trigger,
                                               ownedSpeciesBits,
                                               requireRegistration,
                                               &root, &species))
            continue;
        speciesMissing = TcgEvoRewards_BitGet(ownedSpeciesBits, species) ? FALSE : TRUE;
        if (!allowAnyRewards && hasMissingSpecies && !speciesMissing)
            continue;

        triggerBoost = ((allowAnyRewards || hasMissingSpecies)
                     && TcgEvoRewards_LineInTriggerList(&trigger, root)) ? TRUE : FALSE;
        cardUnowned = (TcgSave_GetCardCount(cardId) == 0) ? TRUE : FALSE;
        weight = TcgEvoRewards_GetWeightInternal(cardId, species,
                                                 triggerBoost, cardUnowned);
        if (weight == 0)
            continue;
        if (roll < weight)
        {
            out->cardId = cardId;
            out->milestone = trigger.maxMilestone;
            out->stage = stage;
            out->usedDuplicateFallback = (!allowAnyRewards && !hasMissingSpecies) ? TRUE : FALSE;
            return TRUE;
        }
        roll -= weight;
    }

    return FALSE;
}

bool8 TcgEvoRewards_SelectForBattleWithRoll(const struct TcgWinMilestoneCard *cards,
                                            u8 cardCount, u32 randomValue,
                                            struct TcgEvolutionRewardResult *out)
{
    if (out == NULL)
        return FALSE;
    memset(out, 0, sizeof(*out));
    if (cards == NULL || cardCount == 0)
        return FALSE;

    // Higher stage first so a Stage 2 threshold takes priority when one
    // battle crosses both Stage 1 and Stage 2 milestones.  At most one card
    // is granted per battle.
    if (TcgEvoRewards_TryStage(cards, cardCount, TCG_EVO_REWARD_STAGE_2,
                               randomValue, out))
        return TRUE;
    if (TcgEvoRewards_TryStage(cards, cardCount, TCG_EVO_REWARD_STAGE_1,
                               randomValue, out))
        return TRUE;
    return FALSE;
}

bool8 TcgEvoRewards_SelectForBattle(const struct TcgWinMilestoneCard *cards,
                                    u8 cardCount,
                                    struct TcgEvolutionRewardResult *out)
{
    // Weighted RNG uses a full u32 so wide pools cannot overflow.
    return TcgEvoRewards_SelectForBattleWithRoll(cards, cardCount,
                                                 Random32(), out);
}
