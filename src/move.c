#include "global.h"
#include "battle.h"
#include "main.h"
#include "move.h"
#include "tcg.h"

#include "data/moves_info.h"
#include "data/vanilla_moves_info.h"

// Non-TCG battles must use the original move metadata compacted into the TCG
// card data merge. TCG card battles keep the merged table for their attacks.
const struct MoveInfo *GetMoveInfo(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    if (!Tcg_IsModeEnabled() && gVanillaMovesInfo[moveId].name != NULL)
        return &gVanillaMovesInfo[moveId];
    return &gMovesInfo[moveId];
}
