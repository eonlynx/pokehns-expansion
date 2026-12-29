#include "global.h"
#include "tcg_battle_ui.h"
#include "battle.h"
#include "constants/battle.h"

bool32 TcgBattleUi_IsShiftedBattle(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TCG) != 0;
}
