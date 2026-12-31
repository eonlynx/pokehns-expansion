#ifndef GUARD_GAME_MODE_H
#define GUARD_GAME_MODE_H

#include "global.h"
#include "config/game_mode.h"

bool8 GameMode_IsTcg(void);
bool8 GameMode_IsClassic(void);
bool8 GameMode_HasBoth(void);
bool8 GameMode_HasTcgSupport(void);
bool8 GameMode_HasClassicSupport(void);

#endif // GUARD_GAME_MODE_H
