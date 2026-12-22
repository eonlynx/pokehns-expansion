#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_interface.h"
#include "tcg.h"
#include "tcg_message.h"
#include "tcg_visual.h"
#include "tcg_bench_ui.h"
#include "tcg_cursor.h"
#include "constants/characters.h"
#include "constants/party_menu.h"
#include "party_menu.h"
#include "battle_util2.h"
#include "battle_message.h"
#include "pokemon_storage_system.h"
#include "window.h"
#include "malloc.h"
#include "string_util.h"

// Phase 3C transition layer: these entry points keep the TCG controllers
// linkable while the real message windows, sprites, palettes and Bench layer
// are wired in Phase 4. They intentionally own no screen/graphics state.

static void TcgStubCopy(u8 *dst, const u8 *src)
{
    while ((*dst++ = *src++) != EOS)
        ;
}

void TcgMessage_GetSideName(u8 side, u8 *out)
{
    TcgStubCopy(out, (side == B_SIDE_PLAYER)
        ? COMPOUND_STRING("Your side")
        : COMPOUND_STRING("Opponent"));
}

void TcgMessage_GetSlotNameEx(u8 side, u8 slot, u8 *out, bool8 capitalizePrefix)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER)
        ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    u8 nickname[POKEMON_NAME_LENGTH + 1];

    out[0] = EOS;
    if (slot >= PARTY_SIZE || GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE)
        return;

    GetMonData(&party[slot], MON_DATA_NICKNAME, nickname);
    StringGet_Nickname(nickname);

    if (side == B_SIDE_PLAYER)
    {
        StringCopy(out, nickname);
        return;
    }

    if (Tcg_IsWildBattle())
        StringCopy(out, capitalizePrefix ? COMPOUND_STRING("Wild ") : COMPOUND_STRING("wild "));
    else
        StringCopy(out, capitalizePrefix ? COMPOUND_STRING("Foe ") : COMPOUND_STRING("foe "));
    StringCopy(out + StringLength(out), nickname);
}

void TcgMessage_GetSlotName(u8 side, u8 slot, u8 *out)
{
    TcgMessage_GetSlotNameEx(side, slot, out, TRUE);
}

void TcgMessage_GetSlotNameMid(u8 side, u8 slot, u8 *out)
{
    TcgMessage_GetSlotNameEx(side, slot, out, FALSE);
}

void TcgMessage_LowercaseSidePrefix(u8 *name)
{
    if (name == NULL)
        return;
    if (name[0] == 'F' && name[1] == 'o' && name[2] == 'e' && name[3] == ' ')
        name[0] = 'f';
    else if (name[0] == 'W' && name[1] == 'i' && name[2] == 'l' && name[3] == 'd' && name[4] == ' ')
        name[0] = 'w';
}

void TcgMessage_GetBattlerName(u8 battler, u8 *out)
{
    u8 nickname[POKEMON_NAME_LENGTH + 1];
    u8 side = GetBattlerSide(battler);
    u8 slot = gBattlerPartyIndexes[battler];
    struct Pokemon *party = (side == B_SIDE_PLAYER)
        ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];

    if (slot < PARTY_SIZE
     && GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE)
    {
        TcgMessage_GetSlotNameEx(side, slot, out, TRUE);
        return;
    }

    GetMonData(GetBattlerMon(battler), MON_DATA_NICKNAME, nickname);
    StringGet_Nickname(nickname);
    StringCopy(out, nickname);
}

void TcgMessage_BuildPlayerRetreat(u8 benchSlot, u8 *comeBack, u8 *go)
{
    (void)benchSlot;
    TcgStubCopy(comeBack, COMPOUND_STRING("Come back!"));
    TcgStubCopy(go, COMPOUND_STRING("Go!"));
}

void TcgMessage_BuildOpponentRetreat(u8 benchSlot, u8 *withdrew, u8 *sentOut)
{
    (void)benchSlot;
    TcgStubCopy(withdrew, COMPOUND_STRING("Withdrew!"));
    TcgStubCopy(sentOut, COMPOUND_STRING("Sent out!"));
}

void TcgMessage_BuildPlayerTrainerResult(u16 cardId, u8 target, const u8 *targetNick, u8 *line)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    (void)target;
    (void)targetNick;
    TcgStubCopy(line, (info != NULL && info->name != NULL) ? info->name : COMPOUND_STRING("Trainer card"));
}

void TcgMessage_BuildOpponentTrainerResult(u16 cardId, u8 *line)
{
    TcgMessage_BuildPlayerTrainerResult(cardId, 0, NULL, line);
}

void TcgMessage_BuildOpponentPlay(u16 cardId, u8 *line)
{
    TcgMessage_BuildPlayerTrainerResult(cardId, 0, NULL, line);
}

void TcgMessage_BuildOpponentPlace(u16 cardId, u8 *line)
{
    TcgMessage_BuildPlayerTrainerResult(cardId, 0, NULL, line);
}

void TcgMessage_BuildOpponentEvolve(u8 slot, u8 *line)
{
    u8 name[POKEMON_NAME_LENGTH + 16];
    u8 *ptr;

    // Build "<Foe/Wild name> evolved!" in one formatter so the caller never
    // prefixes the same name twice.
    TcgMessage_GetSlotName(B_SIDE_OPPONENT, slot, name);
    ptr = StringCopy(line, name);
    if (slot == 0)
        ptr = StringCopy(ptr, COMPOUND_STRING("\nevolved!"));
    else
        ptr = StringCopy(ptr, COMPOUND_STRING(" on\nthe Bench evolved!"));
    *ptr = EOS;
}

void TcgMessage_BuildOpponentSentOut(u8 *line)
{
    u8 sideName[POKEMON_NAME_LENGTH + 24];
    u8 nick[POKEMON_NAME_LENGTH + 1];
    u8 *ptr = line;

    TcgMessage_GetSideName(B_SIDE_OPPONENT, sideName);
    // The Trainer line already identifies the side: keep the sent-out mon name
    // bare so no repeated Foe/Wild prefix appears.
    GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_NICKNAME, nick);
    StringGet_Nickname(nick);
    ptr = StringCopy(ptr, sideName);
    ptr = StringCopy(ptr, COMPOUND_STRING(" sent out\n"));
    ptr = StringCopy(ptr, nick);
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
}

void TcgMessage_BuildPlayerPlay(u16 cardId, u8 *line)
{
    TcgMessage_BuildPlayerTrainerResult(cardId, 0, NULL, line);
}

void TcgMessage_BuildPlayerPlace(u16 cardId, u8 slot, u8 *line)
{
    (void)slot;
    TcgMessage_BuildPlayerTrainerResult(cardId, 0, NULL, line);
}

void TcgMessage_Reset(void) {}
void TcgMessage_ResetForBattleEnd(void) {}
bool32 TcgMessage_Cancel(u8 owner) { (void)owner; return FALSE; }
void TcgMessage_Show(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
bool32 TcgMessage_Queue(u8 windowId, const u8 *text, u16 autoDelay)
{
    (void)windowId; (void)text; (void)autoDelay;
    return FALSE;
}
bool32 TcgMessage_IsBusy(void) { return FALSE; }
bool32 TcgMessage_IsPrinting(u8 windowId) { (void)windowId; return FALSE; }
void TcgUi_RestoreBattlePalettes(void) {}
void TcgMessage_PrepareWindow(u8 windowId) { (void)windowId; }
void TcgMessage_Print(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
u32 TcgMessage_GetProgressAge(void) { return 0; }
#if TCG_DEBUG_LOGS
void TcgMessage_LogState(u32 tag) { (void)tag; }
#endif
bool32 TcgMessage_IsBusyRaw(void) { return FALSE; }

void TcgEffect_ResetMessages(void) {}
void TcgEffect_QueueMessage(const u8 *text) { (void)text; }
void TcgEffect_FlushMessages(void) {}
u16 TcgMessage_GetPendingCount(void) { return 0; }
u16 TcgEffect_GetPendingCount(void) { return 0; }
u32 TcgMessage_GetDroppedCount(void) { return 0; }
u16 TcgEffect_GetDroppedCount(void) { return 0; }

void TcgUi_ShowMessage(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
void TcgUi_ShowMessageEx(u8 windowId, const u8 *text, u16 autoDelay)
{
    (void)windowId; (void)text; (void)autoDelay;
}
bool32 TcgUi_IsSuspended(void) { return FALSE; }
void TcgUi_ClearWindowWithBattleFill(u8 windowId) { (void)windowId; }

void TcgBattlerVisual_Refresh(u8 side, u8 mode) { (void)side; (void)mode; }
void TcgBattlerVisual_SwitchChange(u8 side) { (void)side; }
void TcgBattlerVisual_PlaySwitchTransition(u8 side) { (void)side; }
void TcgBattlerVisual_HoldSwitchAfterReturn(u8 side) { (void)side; }
void TcgBattlerVisual_ReleaseSwitch(u8 side) { (void)side; }
bool32 TcgBattlerVisual_IsSwitchHeld(u8 side) { (void)side; return FALSE; }
void TcgBattlerVisual_Settle(u8 side) { (void)side; }
u8 TcgEnergy_GetAnimation(u8 energyType) { (void)energyType; return 0; }
void TcgEnergy_PlayAttachAnimation(u8 side, u8 slot, u8 energyType)
{
    (void)side; (void)slot; (void)energyType;
}
void TcgEnergy_PlayGenerateAnimation(u8 side, u8 energyType) { (void)side; (void)energyType; }
void TcgField_RefreshVisuals(void) {}
bool32 TcgAnim_IsBusy(void) { return FALSE; }
void TcgAnim_Reset(void) {}
bool32 TcgAnim_Acquire(void) { return TRUE; }
void TcgAnim_Release(void) {}
bool32 TcgAnim_Request(enum BattlerId battler, u16 animId)
{
    (void)battler; (void)animId;
    return FALSE;
}
bool32 TcgAnim_RequestPairWithArg(enum BattlerId attacker, enum BattlerId target, u16 animId, u16 argument)
{
    (void)attacker; (void)target; (void)animId; (void)argument;
    return FALSE;
}
void TcgAnim_StartTablePair(enum BattlerId attacker, enum BattlerId target, u16 animationId)
{
    (void)attacker; (void)target; (void)animationId;
}
bool32 TcgAnim_ChangesBackground(u16 animId) { (void)animId; return FALSE; }
void TcgAnim_RestoreBattleVisuals(void) {}
void TcgAnim_RestoreBattleLayer(void) {}
void TcgAnim_RestoreBattleLayerForAnimation(u16 animationId) { (void)animationId; }
void TcgAnim_EnsureActiveVisible(void) {}

void TcgBenchUi_GetSlotLayout(u8 side, u8 slot, s16 boxX, s16 boxY, struct TcgBenchSlotLayout *layout)
{
    (void)side; (void)slot; (void)boxX; (void)boxY;
    if (layout != NULL)
    {
        layout->originX = 0;
        layout->originY = 0;
        layout->iconX = 0;
        layout->iconY = 0;
        layout->hpX = 0;
        layout->hpY = 0;
    }
}
void TcgBenchUi_SetPriority(u8 priority) { (void)priority; }
void TcgBenchUi_Reset(void) {}
void TcgBenchUi_SetSelection(u8 side, u8 slot) { (void)side; (void)slot; }
void TcgBenchUi_HideSelection(void) {}
void TcgBenchUi_HideActionCursor(void) {}
void TcgBench_SetGroupPriority(u8 priority) { (void)priority; }
void TcgBench_RestoreGroupPriority(void) {}

void TcgCursor_LoadPalette(void) {}
u8 TcgCursor_GetPalette(void) { return 0; }

bool32 TcgBench_IsVisible(u8 side) { (void)side; return FALSE; }
void UpdateTcgBenchHealthboxes(void) {}
void TcgBattle_ResetAllRuntimeState(void) {}

void AllocateBattleGfxResources(void)
{
    if (gBattleAnimBgTileBuffer == NULL)
        gBattleAnimBgTileBuffer = AllocZeroed(0x2000);
    if (gBattleAnimBgTilemapBuffer == NULL)
        gBattleAnimBgTilemapBuffer = AllocZeroed(0x1000);
}

void CloseMainBattleScreen(void)
{
    FreeAllWindowBuffers();
}

void ShowDeckStorageSystem(MainCallback exitCallback)
{
    // Phase 4 replaces this transition stub with the TCG box viewer. Return to
    // the battle through the supplied callback so the battle flow can continue.
    if (exitCallback != NULL)
        SetMainCallback2(exitCallback);
}

// Phase 4 owns the full TCG hand projection into the party menu; the battle
// party menu itself can already be opened from the controller hook.
void OpenHandPartyMenuInBattle(void)
{
    OpenPartyMenuInBattle(PARTY_ACTION_CHOOSE_MON);
}

// Phase 4 ports the TCG hand-view state into party_menu.c.
void ResetTcgPartyMenuState(void)
{
}

bool32 IsBattleAnimScriptIdle(void)
{
    return !gAnimScriptActive && !gDoingBattleAnim;
}

void BattleAnim_AbortAll(void)
{
    ClearBattleAnimationVars();
    gDoingBattleAnim = FALSE;
}
