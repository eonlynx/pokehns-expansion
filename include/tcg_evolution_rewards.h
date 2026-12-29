#ifndef GUARD_TCG_EVOLUTION_REWARDS_H
#define GUARD_TCG_EVOLUTION_REWARDS_H

#include "global.h"
#include "tcg_wins.h"

// Win thresholds that grant an evolution-card reward.  The base threshold is
// the only one where a duplicate is allowed when every eligible evolution
// species is already owned; later milestones re-check the stage only while a
// missing evolution species remains.
#define TCG_EVO_REWARD_STAGE1_WINS 20
#define TCG_EVO_REWARD_STAGE2_WINS 150

// Weight tuning.  Shiny cards use the save's deterministic profile through
// TCG_SHINY_WEIGHT_NORMAL/UNSEEN/SEEN (4/2/1), so non-shiny cards are always
// more likely than their shiny counterpart.
// A candidate from the evolution line of a triggered card gets x4 while that
// line is still missing its evolution of the current stage.
#define TCG_EVO_REWARD_TRIGGER_LINE_BOOST 4u
// Missing evolution cards are favoured over duplicate printings of already
// owned cards (used by the base-milestone duplicate fallback).
#define TCG_EVO_REWARD_UNOWNED_CARD_BOOST 5u

enum TcgEvolutionRewardStage
{
    TCG_EVO_REWARD_STAGE_NONE = 0,
    TCG_EVO_REWARD_STAGE_1 = 1,
    TCG_EVO_REWARD_STAGE_2 = 2,
};

struct TcgEvolutionRewardResult
{
    u16 cardId;
    u16 milestone;
    u8 stage;                     // enum TcgEvolutionRewardStage
    u8 usedDuplicateFallback;     // TRUE only at the stage's base milestone
};

u16 TcgEvoRewards_GetStageBaseWins(u8 stage);
bool8 TcgEvoRewards_IsStageCard(const struct TcgCardInfo *info, u8 stage);

// Registration is checked against the Pokedex first, with card-storage
// ownership as a fallback for the species.
bool8 TcgEvoRewards_IsSpeciesRegistered(u16 species);
bool8 TcgEvoRewards_IsSpeciesOwned(u16 species);
bool8 TcgEvoRewards_IsCardOwned(u16 cardId);

// Public weight helper for tests/diagnostics (uses the current save's shiny
// profile and collection ownership).
u32 TcgEvoRewards_GetCandidateWeight(u16 cardId, bool8 triggerLineMissing);

// Debug-only toggle (overworld debug menu): ignore the evolution-owned and
// base-species registration gate and allow any stage/type candidate, including
// duplicates of already-owned evolutions and unregistered lines.  Used to test
// reward selection after the player already owns every evolution.
void TcgEvoRewards_SetDebugAllowAnyRewards(bool8 allow);
bool8 TcgEvoRewards_GetDebugAllowAnyRewards(void);

// Selects at most one reward card for the battle.  out is zeroed when no
// reward is granted.  SelectForBattle uses Random32(); WithRoll is the pure
// deterministic entry point used by the host harness.
bool8 TcgEvoRewards_SelectForBattle(const struct TcgWinMilestoneCard *cards,
                                    u8 cardCount,
                                    struct TcgEvolutionRewardResult *out);
bool8 TcgEvoRewards_SelectForBattleWithRoll(const struct TcgWinMilestoneCard *cards,
                                            u8 cardCount, u32 randomValue,
                                            struct TcgEvolutionRewardResult *out);

#endif // GUARD_TCG_EVOLUTION_REWARDS_H
