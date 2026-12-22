#include "global.h"
#include "battle.h"
#include "tcg.h"
#include "tcg_message.h"
#include "tcg_visual.h"
#include "tcg_bench_ui.h"
#include "tcg_cursor.h"
#include "constants/party_menu.h"
#include "party_menu.h"
#include "battle_util2.h"
#include "battle_message.h"
#include "pokemon_storage_system.h"
#include "window.h"

// Phase 4A replaces the battle/message/visual/cursor/bench/card-icon stubs with
// the real TCG modules. Only the shared-menu hooks ported in 4B remain here.

void ShowDeckStorageSystem(MainCallback exitCallback)
{
    // Phase 4B replaces this transition stub with the TCG deck/collection PC.
    if (exitCallback != NULL)
        SetMainCallback2(exitCallback);
}

void OpenHandPartyMenuInBattle(void)
{
    // Phase 4B replaces this with the TCG hand projection in party_menu.c.
    OpenPartyMenuInBattle(PARTY_ACTION_CHOOSE_MON);
}

void ResetTcgPartyMenuState(void)
{
    // Phase 4B ports the TCG hand-view state into party_menu.c.
}
