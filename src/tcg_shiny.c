#include "global.h"
#include "tcg.h"
#include "tcg_shiny.h"
#include "random.h"
#include "constants/species.h"

#define TCG_SHINY_MODE_VALID      0xA0u
#define TCG_SHINY_MODE_VALUE_MASK 0x0Fu
#define TCG_SHINY_CARD_BYTES      ((NUM_TCG_CARDS + 1 + 7) / 8)
#define TCG_SHINY_SINGLE_SALT     0xA5A55A5Au
#define TCG_SHINY_DEFAULT_SEED    0x54435348u

// Runtime-only cache of the deterministic set for (seed, ratio_mode). No shiny
// card list is ever stored in the save.
static EWRAM_DATA u8 sShinyCardBits[TCG_SHINY_CARD_BYTES];
static EWRAM_DATA u32 sShinyCacheSeed;
static EWRAM_DATA u8 sShinyCacheMode;
static EWRAM_DATA bool8 sShinyCacheValid;

static u8 TcgShiny_ClampMode(u8 ratioMode)
{
    return (ratioMode < TCG_SHINY_RATIO_COUNT) ? ratioMode : TCG_SHINY_DEFAULT_RATIO;
}

static struct TcgSaveData *TcgShiny_ValidSave(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    return (save != NULL && save->magic == TCG_SAVE_MAGIC) ? save : NULL;
}

static bool8 TcgShiny_BitGet(const u8 *bits, u32 index)
{
    return ((bits[index >> 3] >> (index & 7)) & 1u) ? TRUE : FALSE;
}

static void TcgShiny_BitSet(u8 *bits, u32 index)
{
    bits[index >> 3] |= (u8)(1u << (index & 7));
}

static u32 TcgShiny_GenerateSeed(void)
{
    u32 seed = Random32();

    seed ^= ((u32)Random() << 16) | Random();
    seed ^= 0x9E3779B9u;
    if (seed == 0)
        seed = TCG_SHINY_DEFAULT_SEED;
    return seed;
}

u32 TcgShiny_HashCard(u32 seed, u16 cardId)
{
    u32 x = seed ^ ((u32)cardId * 0x9E3779B1u);

    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

// Labels are experience profiles, not literal 1/N rolls. Percentages are
// rounded to the nearest card over the live obtainable Pokemon-card pool.
u16 TcgShiny_GetQuota(u8 ratioMode, u16 totalCards)
{
    static const u16 sPermille[TCG_SHINY_RATIO_COUNT] = { 14, 26, 48, 100, 185 };
    u32 quota;

    if (totalCards == 0)
        return 0;
    ratioMode = TcgShiny_ClampMode(ratioMode);
    quota = ((u32)totalCards * sPermille[ratioMode] + 500) / 1000;
    if (quota < TCG_SHINY_MIN_CARDS)
        quota = TCG_SHINY_MIN_CARDS;
    if (quota > totalCards)
        quota = totalCards;
    return (u16)quota;
}

// Obtainable Pokemon cards only: exclude Trainer cards, species-less special
// cards and generated fallback/surrogate cards (encounterWeight == 0).
static bool8 TcgShiny_IsPoolCard(u16 cardId)
{
    const struct TcgCardInfo *info;

    if (cardId == 0 || cardId > gTcgCardCount)
        return FALSE;
    info = GetTcgCardInfo(cardId);
    if (info == NULL || info->species == SPECIES_NONE || info->encounterWeight == 0)
        return FALSE;
    return (info->cardType == CARD_TYPE_POKEMON_BASIC
         || info->cardType == CARD_TYPE_POKEMON_STAGE1
         || info->cardType == CARD_TYPE_POKEMON_STAGE2)
        ? TRUE : FALSE;
}

u16 TcgShiny_GetPoolCardCount(void)
{
    u16 cardId;
    u16 count = 0;

    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
        if (TcgShiny_IsPoolCard(cardId))
            count++;
    return count;
}

u16 TcgShiny_GetPoolSpeciesCount(void)
{
    u8 seenSpecies[TCG_SHINY_SPECIES_BYTES];
    u16 cardId;
    u16 speciesCount = 0;

    memset(seenSpecies, 0, sizeof(seenSpecies));
    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        u16 species;

        if (!TcgShiny_IsPoolCard(cardId))
            continue;
        species = GetTcgCardInfo(cardId)->species;
        if (species < NUM_SPECIES && !TcgShiny_BitGet(seenSpecies, species))
        {
            TcgShiny_BitSet(seenSpecies, species);
            speciesCount++;
        }
    }
    return speciesCount;
}

// One pass marks every species with a pool card, then turns seenBits into
// single-card-species bits by clearing entries also present in multiBits.
// Returns the number of distinct pool species.
static u16 TcgShiny_MarkSpeciesAndSingles(u8 *seenBits, u8 *multiBits)
{
    u16 cardId;
    u16 speciesCount = 0;
    u16 i;

    memset(seenBits, 0, TCG_SHINY_SPECIES_BYTES);
    memset(multiBits, 0, TCG_SHINY_SPECIES_BYTES);
    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        u16 species;

        if (!TcgShiny_IsPoolCard(cardId))
            continue;
        species = GetTcgCardInfo(cardId)->species;
        if (species >= NUM_SPECIES)
            continue;
        if (!TcgShiny_BitGet(seenBits, species))
        {
            TcgShiny_BitSet(seenBits, species);
            speciesCount++;
        }
        else
        {
            TcgShiny_BitSet(multiBits, species);
        }
    }

    for (i = 0; i < TCG_SHINY_SPECIES_BYTES; i++)
        seenBits[i] &= (u8)~multiBits[i];
    return speciesCount;
}

static bool8 TcgShiny_CardAlreadySelected(u16 cardId)
{
    return TcgShiny_BitGet(sShinyCardBits, cardId);
}

static bool8 TcgShiny_SelectsCard(u32 seed, u16 cardId, bool8 protectSingles,
                                  const u8 *singleBits, const u8 *speciesUsed)
{
    const struct TcgCardInfo *info;
    u16 species;

    if (!TcgShiny_IsPoolCard(cardId) || TcgShiny_CardAlreadySelected(cardId))
        return FALSE;
    info = GetTcgCardInfo(cardId);
    species = info->species;
    if (species < NUM_SPECIES && TcgShiny_BitGet(speciesUsed, species))
        return FALSE;

    if (protectSingles && species < NUM_SPECIES
     && TcgShiny_BitGet(singleBits, species))
    {
        u32 protectionHash = TcgShiny_HashCard(seed ^ TCG_SHINY_SINGLE_SALT,
                                               (u16)(cardId ^ 0x5A5Au));
        // Single-card species only get 1/4 of the normal selection chance.
        if ((protectionHash & 3u) != 0)
            return FALSE;
    }
    return TRUE;
}

static u16 TcgShiny_PickNextCard(u32 seed, bool8 protectSingles,
                                 const u8 *singleBits, const u8 *speciesUsed)
{
    u16 cardId;
    u16 bestCard = 0;
    u32 bestHash = 0;

    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        u32 hash;

        if (!TcgShiny_SelectsCard(seed, cardId, protectSingles, singleBits, speciesUsed))
            continue;
        hash = TcgShiny_HashCard(seed, cardId);
        if (bestCard == 0
         || hash < bestHash
         || (hash == bestHash && cardId < bestCard))
        {
            bestCard = cardId;
            bestHash = hash;
        }
    }
    return bestCard;
}

static void TcgShiny_BuildCache(u32 seed, u8 ratioMode)
{
    u8 singleBits[TCG_SHINY_SPECIES_BYTES];
    u8 speciesUsed[TCG_SHINY_SPECIES_BYTES];
    u16 totalCards = TcgShiny_GetPoolCardCount();
    u16 totalSpecies = TcgShiny_MarkSpeciesAndSingles(singleBits, speciesUsed);
    u16 quota = TcgShiny_GetQuota(ratioMode, totalCards);
    u16 speciesCap;
    u8 attempt;

    memset(sShinyCardBits, 0, sizeof(sShinyCardBits));
    if (quota == 0 || totalSpecies == 0)
    {
        sShinyCacheSeed = seed;
        sShinyCacheMode = ratioMode;
        sShinyCacheValid = TRUE;
        return;
    }

    speciesCap = (quota + totalSpecies - 1) / totalSpecies;
    if (speciesCap < 1)
        speciesCap = 1;

    for (attempt = 0; attempt < 2; attempt++)
    {
        bool8 protectSingles = (attempt == 0) ? TRUE : FALSE;
        u16 remaining = quota;
        u16 round;

        memset(sShinyCardBits, 0, sizeof(sShinyCardBits));
        for (round = 0; round < speciesCap && remaining > 0; round++)
        {
            memset(speciesUsed, 0, sizeof(speciesUsed));
            while (remaining > 0)
            {
                u16 selected = TcgShiny_PickNextCard(seed, protectSingles,
                                                     singleBits, speciesUsed);
                const struct TcgCardInfo *info;
                u16 species;

                if (selected == 0)
                    break;
                TcgShiny_BitSet(sShinyCardBits, selected);
                info = GetTcgCardInfo(selected);
                species = info->species;
                if (species < NUM_SPECIES)
                    TcgShiny_BitSet(speciesUsed, species);
                remaining--;
            }
        }

        if (remaining == 0)
            break;
    }

    sShinyCacheSeed = seed;
    sShinyCacheMode = ratioMode;
    sShinyCacheValid = TRUE;
}

void TcgShiny_EnsureInitialized(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    u8 setting;

    if (save == NULL)
        return;
    if (save->magic != TCG_SAVE_MAGIC)
    {
        Tcg_EnsureSaveData();
        save = TcgSave_Get();
        if (save == NULL || save->magic != TCG_SAVE_MAGIC)
            return;
    }

    if (save->shinySeed == 0
     || (save->shinyRatioMode & 0xF0) != TCG_SHINY_MODE_VALID)
    {
        setting = (gSaveBlock3Ptr != NULL)
            ? gSaveBlock3Ptr->challengeSettings.tx_Features_ShinyChance
            : TCG_SHINY_DEFAULT_RATIO;
        save->shinySeed = TcgShiny_GenerateSeed();
        save->shinyRatioMode = (u8)(TCG_SHINY_MODE_VALID | TcgShiny_ClampMode(setting));
        sShinyCacheValid = FALSE;
    }
}

void TcgShiny_InitForNewGame(u8 ratioMode)
{
    struct TcgSaveData *save = TcgSave_Get();

    ratioMode = TcgShiny_ClampMode(ratioMode);
    if (save != NULL)
    {
        save->shinySeed = TcgShiny_GenerateSeed();
        save->shinyRatioMode = (u8)(TCG_SHINY_MODE_VALID | ratioMode);
    }
    sShinyCacheValid = FALSE;
}

void TcgShiny_SetRatioMode(u8 ratioMode)
{
    struct TcgSaveData *save;

    TcgShiny_EnsureInitialized();
    save = TcgShiny_ValidSave();
    if (save != NULL)
        save->shinyRatioMode = (u8)(TCG_SHINY_MODE_VALID | TcgShiny_ClampMode(ratioMode));
    sShinyCacheValid = FALSE;
}

void TcgShiny_SyncFromChallengeSettings(void)
{
    struct TcgSaveData *save;
    u8 setting;

    TcgShiny_EnsureInitialized();
    save = TcgShiny_ValidSave();
    if (save == NULL || gSaveBlock3Ptr == NULL)
        return;

    setting = TcgShiny_ClampMode(gSaveBlock3Ptr->challengeSettings.tx_Features_ShinyChance);
    if ((save->shinyRatioMode & TCG_SHINY_MODE_VALUE_MASK) != setting
     || (save->shinyRatioMode & 0xF0) != TCG_SHINY_MODE_VALID)
    {
        save->shinyRatioMode = (u8)(TCG_SHINY_MODE_VALID | setting);
        sShinyCacheValid = FALSE;
    }
}

u32 TcgShiny_GetSeed(void)
{
    struct TcgSaveData *save;

    TcgShiny_EnsureInitialized();
    save = TcgShiny_ValidSave();
    return (save != NULL) ? save->shinySeed : 0;
}

u8 TcgShiny_GetRatioMode(void)
{
    struct TcgSaveData *save;

    TcgShiny_EnsureInitialized();
    save = TcgShiny_ValidSave();
    if (save == NULL)
        return TCG_SHINY_DEFAULT_RATIO;
    return TcgShiny_ClampMode(save->shinyRatioMode & TCG_SHINY_MODE_VALUE_MASK);
}

bool8 TcgShiny_IsCardShiny(u16 cardId)
{
    struct TcgSaveData *save;
    u8 mode;

    if (!Tcg_IsModeEnabled() || !TcgShiny_IsPoolCard(cardId))
        return FALSE;

    TcgShiny_EnsureInitialized();
    save = TcgShiny_ValidSave();
    if (save == NULL)
        return FALSE;

    mode = TcgShiny_ClampMode(save->shinyRatioMode & TCG_SHINY_MODE_VALUE_MASK);
    if (!sShinyCacheValid
     || sShinyCacheSeed != save->shinySeed
     || sShinyCacheMode != mode)
    {
        TcgShiny_BuildCache(save->shinySeed, mode);
    }
    return TcgShiny_BitGet(sShinyCardBits, cardId);
}

bool8 TcgShiny_IsCardShinyRevealed(u16 cardId)
{
    if (!TcgShiny_IsCardShiny(cardId))
        return FALSE;
    return (TcgSave_GetCardCount(cardId) > 0) ? TRUE : FALSE;
}

bool8 TcgShiny_SpeciesHasSeenShiny(u16 species)
{
    u16 cardId;

    if (species == SPECIES_NONE)
        return FALSE;
    for (cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        if (!TcgShiny_IsPoolCard(cardId)
         || GetTcgCardInfo(cardId)->species != species)
            continue;
        if (TcgShiny_IsCardShiny(cardId) && TcgSave_GetCardCount(cardId) > 0)
            return TRUE;
    }
    return FALSE;
}

u16 TcgShiny_GetCardWeight(u16 cardId)
{
    const struct TcgCardInfo *info;
    u16 species;
    u16 baseWeight;

    if (cardId == 0 || cardId > gTcgCardCount)
        return 0;
    info = GetTcgCardInfo(cardId);
    if (info == NULL || info->encounterWeight == 0)
        return 0;
    species = info->species;
    baseWeight = info->encounterWeight;

    if (!TcgShiny_IsCardShiny(cardId))
        return baseWeight * TCG_SHINY_WEIGHT_NORMAL;
    if (TcgShiny_SpeciesHasSeenShiny(species))
        return baseWeight * TCG_SHINY_WEIGHT_SEEN;
    return baseWeight * TCG_SHINY_WEIGHT_UNSEEN;
}
