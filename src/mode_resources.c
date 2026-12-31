#include "global.h"
#include "mode_resources.h"
#include "game_mode.h"

bool8 ModeResources_UseClassicPartyMenuAssets(bool8 viewingTcgHand)
{
    if (!GAME_MODE_HAS_CLASSIC)
        return FALSE;
    return !viewingTcgHand;
}

bool8 ModeResources_UseTcgHandAssets(bool8 viewingTcgHand)
{
    if (!GAME_MODE_HAS_TCG)
        return FALSE;
    return viewingTcgHand;
}

bool8 ModeResources_UseClassicBattlePresentation(void)
{
    if (!GAME_MODE_HAS_CLASSIC)
        return FALSE;
    return !GameMode_IsTcg();
}

bool8 ModeResources_UseTcgBattlePresentation(void)
{
    if (!GAME_MODE_HAS_TCG)
        return FALSE;
    return GameMode_IsTcg();
}
