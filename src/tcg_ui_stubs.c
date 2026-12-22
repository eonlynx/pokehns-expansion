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

// Phase 4A replaced the battle/message/visual/cursor/bench/card-icon stubs
// with the real TCG modules, and Phase 4B moved HAND into party_menu.c.
// Only ShowDeckStorageSystem remains until the deck PC is ported.

void ShowDeckStorageSystem(MainCallback exitCallback)
{
    // Phase 4B replaces this transition stub with the TCG deck/collection PC.
    if (exitCallback != NULL)
        SetMainCallback2(exitCallback);
}
