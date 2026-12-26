#ifndef GUARD_TCG_VISUAL_H
#define GUARD_TCG_VISUAL_H

#include "global.h"
#include "battle.h"

enum TcgBattlerVisualMode
{
    TCG_VISUAL_EVOLVE,
    TCG_VISUAL_DEVOLVE,
};

void TcgBattlerVisual_Refresh(u8 side, u8 mode);
void TcgBattlerVisual_SwitchChange(u8 side);
void TcgBattlerVisual_PlaySwitchTransition(u8 side);
void TcgBattlerVisual_HoldSwitchAfterReturn(u8 side);
void TcgBattlerVisual_ReleaseSwitch(u8 side);
bool32 TcgBattlerVisual_IsSwitchHeld(u8 side);
void TcgBattlerVisual_Settle(u8 side);
u8 TcgEnergy_GetAnimation(u8 energyType);
void TcgEnergy_PlayAttachAnimation(u8 side, u8 slot, u8 energyType);
void TcgEnergy_PlayGenerateAnimation(u8 side, u8 energyType);
void TcgField_RefreshVisuals(void);
bool32 TcgAnim_IsBusy(void);
bool32 TcgAnim_Acquire(void);
void TcgAnim_Release(void);
bool32 TcgAnim_Request(enum BattlerId battler, u16 animId);
bool32 TcgAnim_RequestPairWithArg(enum BattlerId attacker, enum BattlerId target, u16 animId, u16 argument);
void TcgAnim_StartTablePair(enum BattlerId attacker, enum BattlerId target, u16 animationId);
bool32 TcgAnim_ChangesBackground(u16 animId);
void TcgAnim_Reset(void);
void TcgAnim_AbortAndReset(void);
void TcgAnim_RestoreBattleVisuals(void);
void TcgAnim_RestoreBattleLayer(void);

#endif // GUARD_TCG_VISUAL_H
