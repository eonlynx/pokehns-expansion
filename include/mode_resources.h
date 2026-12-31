#ifndef GUARD_MODE_RESOURCES_H
#define GUARD_MODE_RESOURCES_H

#include "global.h"

// Central mode-capability policy for runtime resource loading. Modes are
// mutually exclusive per save, so callers can skip loading assets that belong
// exclusively to the inactive mode.
bool8 ModeResources_UseClassicPartyMenuAssets(bool8 viewingTcgHand);
bool8 ModeResources_UseTcgHandAssets(bool8 viewingTcgHand);
bool8 ModeResources_UseClassicBattlePresentation(void);
bool8 ModeResources_UseTcgBattlePresentation(void);

#endif // GUARD_MODE_RESOURCES_H
