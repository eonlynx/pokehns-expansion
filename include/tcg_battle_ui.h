#ifndef GUARD_TCG_BATTLE_UI_H
#define GUARD_TCG_BATTLE_UI_H

#include "global.h"

// TCG battle screen layout. The active battle scene keeps the classic
// 240x160 composition shifted down by 18 px, leaving two 30 px bands for the
// rival Bench (top) and the player's Bench (bottom).
#define TCG_BATTLE_UI_SHIFT_Y       18
#define TCG_BENCH_BAND_H            30
#define TCG_BATTLE_SCENE_TOP        TCG_BENCH_BAND_H
#define TCG_BATTLE_SCENE_BOTTOM     (DISPLAY_HEIGHT - TCG_BENCH_BAND_H)

bool32 TcgBattleUi_IsShiftedBattle(void);

#endif // GUARD_TCG_BATTLE_UI_H
