#ifndef GUARD_TCG_AI_H
#define GUARD_TCG_AI_H

#include "global.h"

enum TcgAiTier
{
    TCG_AI_BASIC,
    TCG_AI_STANDARD,
    TCG_AI_SMART,
    TCG_AI_PREDICTIVE,
};

// Shared turn-step order used by both the rival and the auto-battle player.
enum TcgAiStep
{
    TCG_AI_STEP_DRAW,
    TCG_AI_STEP_EVOLVE,
    TCG_AI_STEP_BENCH,
    TCG_AI_STEP_POWER,
    TCG_AI_STEP_TRAINERS_PRE,
    TCG_AI_STEP_ENERGY,
    TCG_AI_STEP_RETREAT,
    TCG_AI_STEP_TRAINERS_POST,
    TCG_AI_STEP_ATTACK_OR_END,
    TCG_AI_STEP_COUNT,
};

enum TcgAiTier TcgAI_GetTier(u8 side);
u8 TcgAI_HandCount(u8 side);
u16 TcgAI_HandCard(u8 side, u8 index);
void TcgAI_RemoveHandAt(u8 side, u8 index);
u8 TcgAI_FindAttackSlot(u8 side, u16 *outDamage);
bool32 TcgAI_FindEvolution(u8 side, u16 *outCardId, u8 *outSlot);
bool32 TcgAI_FindBasic(u8 side, u16 *outCardId, u8 *outSlot);
u8 TcgAI_ChooseEnergySlot(u8 side);
s8 TcgAI_ChooseRetreatSlot(u8 side);
bool32 TcgAI_TryPower(u8 side, u8 *outSlot, u16 *outCard);
s8 TcgAI_FindTrainerCard(u8 side);

#endif // GUARD_TCG_AI_H
