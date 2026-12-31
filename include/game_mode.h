#ifndef GUARD_GAME_MODE_H
#define GUARD_GAME_MODE_H

#include "global.h"
#include "config/game_mode.h"

bool8 GameMode_HasBoth(void);
bool8 GameMode_HasTcgSupport(void);
bool8 GameMode_HasClassicSupport(void);

#if GAME_MODE_SUPPORT == MODE_TCG_ONLY
#define GameMode_IsTcg()     TRUE
#define GameMode_IsClassic() FALSE
#elif GAME_MODE_SUPPORT == MODE_CLASSIC_ONLY
#define GameMode_IsTcg()     FALSE
#define GameMode_IsClassic() TRUE
#else
bool8 GameMode_IsTcg(void);
bool8 GameMode_IsClassic(void);
#endif

#endif // GUARD_GAME_MODE_H
