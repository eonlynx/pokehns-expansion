#ifndef GUARD_TCG_SHINY_H
#define GUARD_TCG_SHINY_H

#include "global.h"
#include "constants/species.h"

// Experience labels shown in the Challenge Menu. They are not literal
// per-card roll denominators: each mode maps to a share of the current
// obtainable Pokemon-card pool.
enum TcgShinyRatioMode
{
    TCG_SHINY_RATIO_8192 = 0,
    TCG_SHINY_RATIO_4096,
    TCG_SHINY_RATIO_2048,
    TCG_SHINY_RATIO_1024,
    TCG_SHINY_RATIO_512,
    TCG_SHINY_RATIO_COUNT,
};

#define TCG_SHINY_DEFAULT_RATIO TCG_SHINY_RATIO_8192
#define TCG_SHINY_MIN_CARDS     4

// Relative encounter weights, scaled by four so 0.5x and 0.25x stay integral.
#define TCG_SHINY_WEIGHT_NORMAL 4
#define TCG_SHINY_WEIGHT_UNSEEN 2
#define TCG_SHINY_WEIGHT_SEEN   1

#define TCG_SHINY_SPECIES_BYTES ((NUM_SPECIES + 7) / 8)

// Pure deterministic helpers (usable by the host harness).
u32 TcgShiny_HashCard(u32 seed, u16 cardId);
u16 TcgShiny_GetQuota(u8 ratioMode, u16 totalCards);
u16 TcgShiny_GetPoolCardCount(void);
u16 TcgShiny_GetPoolSpeciesCount(void);

// Save-backed per-run configuration.
void TcgShiny_InitForNewGame(u8 ratioMode);
void TcgShiny_EnsureInitialized(void);
void TcgShiny_SetRatioMode(u8 ratioMode);
void TcgShiny_SyncFromChallengeSettings(void);
u32 TcgShiny_GetSeed(void);
u8 TcgShiny_GetRatioMode(void);

// Per-card membership and species -> card encounter weighting.
bool8 TcgShiny_IsCardShiny(u16 cardId);
// True only once the player owns at least one copy of a hidden-shiny card;
// used for every player-facing display so unowned cards cannot spoil the set.
bool8 TcgShiny_IsCardShinyRevealed(u16 cardId);
bool8 TcgShiny_SpeciesHasSeenShiny(u16 species);
u16 TcgShiny_GetCardWeight(u16 cardId);

#endif // GUARD_TCG_SHINY_H
