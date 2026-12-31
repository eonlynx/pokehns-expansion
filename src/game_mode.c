#include "global.h"
#include "game_mode.h"

#if GAME_MODE_BOTH_ACTIVE
#include "tcg.h"
#endif

bool8 GameMode_IsTcg(void)
{
#if GAME_MODE_SUPPORT == MODE_TCG_ONLY
    return TRUE;
#elif GAME_MODE_SUPPORT == MODE_CLASSIC_ONLY
    return FALSE;
#else
    return Tcg_IsModeEnabled();
#endif
}

bool8 GameMode_IsClassic(void)
{
#if GAME_MODE_SUPPORT == MODE_CLASSIC_ONLY
    return TRUE;
#elif GAME_MODE_SUPPORT == MODE_TCG_ONLY
    return FALSE;
#else
    return !Tcg_IsModeEnabled();
#endif
}

bool8 GameMode_HasBoth(void)
{
    return GAME_MODE_BOTH_ACTIVE ? TRUE : FALSE;
}

bool8 GameMode_HasTcgSupport(void)
{
    return GAME_MODE_HAS_TCG ? TRUE : FALSE;
}

bool8 GameMode_HasClassicSupport(void)
{
    return GAME_MODE_HAS_CLASSIC ? TRUE : FALSE;
}
