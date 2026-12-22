#ifndef GUARD_TCG_TURN_H
#define GUARD_TCG_TURN_H

#include "global.h"
#include "battle.h"

void TcgTurn_Reset(void);
bool32 TcgTurn_Begin(enum BattleSide side);
void TcgTurn_End(void);
bool32 TcgTurn_StartSide(enum BattleSide side);
void TcgTurn_EndSide(void);
void TcgTurn_AssertOwnership(enum BattleSide side);
void TcgTurn_SetBusyOwner(u8 owner, bool32 busy);
void TcgTurn_Supervise(void);
bool32 TcgTurn_IsActiveSide(enum BattleSide side);
bool32 TcgTurn_IsBusy(void);
void TcgTurn_SetBusy(bool32 busy);
void TcgTurn_ShowBanner(enum BattleSide side);

#endif // GUARD_TCG_TURN_H
