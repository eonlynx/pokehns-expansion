#ifndef GUARD_MODE_SELECT_H
#define GUARD_MODE_SELECT_H

#include "global.h"
#include "main.h"

#define MODE_SELECT_CLASSIC 0
#define MODE_SELECT_TCG     1

// Shows the startup TCG/Classic selector in MODE_BOTH builds. `onConfirm` runs
// after the player confirms a mode; `onCancel` (optional) runs when B is pressed.
// `fadeFromBlack` selects the transition used when entering the selector.
void ModeSelect_Start(MainCallback onConfirm, MainCallback onCancel, bool8 fadeFromBlack);

// True when the boot selector already stored a mode choice for the next new game.
bool8 ModeSelect_HasPendingMode(void);

// Makes save-mode queries reflect the pending choice during the new-game intro.
void ModeSelect_ApplyPendingPreview(void);

// Reads and clears the mode chosen by the selector so NewGameInitData can apply
// it once the new save blocks exist.
bool8 ModeSelect_TakePendingMode(u8 *mode);

#endif // GUARD_MODE_SELECT_H
