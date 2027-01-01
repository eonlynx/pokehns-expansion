#include "global.h"
#include "tcg.h"
#include "tcg_turn.h"
#include "tcg_message.h"
#include "battle.h"
#include "string_util.h"
#include "constants/battle.h"
#include "constants/characters.h"

static EWRAM_DATA bool8 sTcgTurnBusy;
// Number of completed turns for each side in this duel. This is tracked per
// side instead of inferring the first turn from gBattleTurnCounter: trainer
// rival-first runs the rival opening turn during the intro (without an engine
// round), while a wild rival-first runs it as engine round 0, so the player's
// first turn can be round 0 or round 1 depending on the battle type.
static EWRAM_DATA u8 sTcgSideTurnsTaken[NUM_BATTLE_SIDES];

void TcgTurn_Reset(void)
{
    sTcgTurnBusy = FALSE;
    gTcgBattleState.busyOwner = TCG_BUSY_NONE;
    memset(sTcgSideTurnsTaken, 0, sizeof(sTcgSideTurnsTaken));
    // InitTcgBattleState() runs this at battle setup, before the intro Active
    // is placed. The intro placement stamps turnMonPlaced, so a counter left
    // over from the previous duel would make the Active look as if it had
    // been placed on a future turn of this duel.
    gBattleTurnCounter = 0;
}

static bool8 TcgIsFirstEvolutionTurn(u8 side)
{
    // Neither side may evolve on its own first turn.
    return (sTcgSideTurnsTaken[side] == 0) ? TRUE : FALSE;
}

u8 TcgEvolveTurnFailureReason(u8 side, u8 slot)
{
    u8 index;

    if (side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE)
        return TCG_EVOLVE_NO_TARGET;
    if (TcgIsFirstEvolutionTurn(side))
        return TCG_EVOLVE_FIRST_TURN;

    index = side * PARTY_SIZE + slot;
    if (gTcgBattleState.turnMonPlaced[index] == (u8)gBattleTurnCounter)
        return TCG_EVOLVE_SAME_TURN;
    if (gTcgBattleState.turnMonEvolved[index] == (u8)gBattleTurnCounter)
        return TCG_EVOLVE_ALREADY_EVOLVED;

    return TCG_EVOLVE_OK;
}

void TcgTurn_AssertOwnership(enum BattleSide side)
{
#if defined(TCG_DEBUG_ASSERTS)
    if (gTcgBattleState.turnStarted)
        assertf(gTcgBattleState.currentTurnSide == side,
                "TCG turn owner mismatch: expected %d, got %d", side, gTcgBattleState.currentTurnSide);
#endif
}

void TcgTurn_SetBusyOwner(u8 owner, bool32 busy)
{
    sTcgTurnBusy = busy;
    gTcgBattleState.busyOwner = busy ? owner : TCG_BUSY_NONE;
}

void TcgTurn_Supervise(void)
{
    // A busy owner must be released by its owner. Kept as the single hook for
    // the symmetric player/AI supervisor; the opponent monitor and message
    // watchdog already provide the bounded recovery.
    if (!sTcgTurnBusy)
        gTcgBattleState.busyOwner = TCG_BUSY_NONE;
}

bool32 TcgTurn_Begin(enum BattleSide side)
{
    if (side >= NUM_BATTLE_SIDES)
        return FALSE;
    if (gTcgBattleState.turnStarted)
        return FALSE;

    gTcgBattleState.currentTurnSide = side;
    TcgClampHandState();
    TcgSanitizeBattleSpecies();
    for (u8 battler = 0; battler < MAX_BATTLERS_COUNT; battler++)
    {
        // H3.73: a rival-first opening starts before the player has an Active.
        // Keep status sync/icon refresh off battlers whose party slot is still
        // empty; GetBattlerMon() would resolve the empty sentinel mon and the
        // healthbox path would read its absent species.
        if (GetMonData(GetBattlerMon(battler), MON_DATA_SPECIES) != SPECIES_NONE)
            TcgStatus_SyncFromParty(battler);
    }
    BeginTcgTurn(side);
    // The lower healthbox + bench icons are one atomic group. Reconstruct the
    // group at every turn boundary so a prior move/Power/Trainer animation
    // cannot leave the bench hidden for the rest of the duel.
    UpdateTcgBenchHealthboxes();
    return TRUE;
}

void TcgTurn_End(void)
{
    u8 side = gTcgBattleState.currentTurnSide;

    if (side < NUM_BATTLE_SIDES && gTcgBattleState.turnStarted
     && sTcgSideTurnsTaken[side] < 0xFF)
        sTcgSideTurnsTaken[side]++;
    gTcgBattleState.currentTurnSide ^= 1;
    gTcgBattleState.turnStarted = FALSE;
    gTcgBattleState.energyAttachedSide = 0xFF;
    // Unattached Energy stays in the Energy Zone across turns: it is only
    // consumed by AttachTurnEnergyToSlot(), and GenerateTurnEnergy() only
    // fills an empty zone on the owner's next turn.
    sTcgTurnBusy = FALSE;
    gTcgBattleState.busyOwner = TCG_BUSY_NONE;
    // No AI task may survive the side boundary. A late opponent attachment
    // during the player's turn is the H3.61 symptom.
    TcgOpponent_CancelPendingTasks();
    TcgOpponent_EngineActionConsumed();
}

bool32 TcgTurn_IsActiveSide(enum BattleSide side)
{
    return side < NUM_BATTLE_SIDES && gTcgBattleState.currentTurnSide == side;
}

bool32 TcgTurn_IsBusy(void)
{
    return sTcgTurnBusy;
}

void TcgTurn_SetBusy(bool32 busy)
{
    sTcgTurnBusy = busy;
    gTcgBattleState.busyOwner = busy
        ? (gTcgBattleState.currentTurnSide == B_SIDE_PLAYER ? TCG_BUSY_PLAYER : TCG_BUSY_OPPONENT)
        : TCG_BUSY_NONE;
}

void TcgTurn_ShowBanner(enum BattleSide side)
{
    u8 line[48];
    u8 *ptr;

    TcgMessage_GetSideName(side, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, TCG_TEXT_TURN_PLAYER_SUFFIX);
    *ptr = EOS;

    TcgUi_ShowMessageAutoEx(B_WIN_MSG, line, 70);
}
