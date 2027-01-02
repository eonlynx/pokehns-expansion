#include "global.h"
#include "tcg_message.h"
#include "tcg_battle_ui.h"
#include "tcg_energy_icons.h"
#include "malloc.h"
#include "tcg_cursor.h"
#include "battle.h"
#include "battle_message.h"
#include "battle_setup.h"
#include "challenge_menu.h"
#include "data.h"
#include "pokemon.h"
#include "tcg.h"
#include "bg.h"
#include "graphics.h"
#include "main.h"
#include "palette.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "window.h"
#include "constants/battle.h"
#include "constants/characters.h"
#include "constants/rgb.h"

// H4.2: a single chained effect (multi-coin summary + Weakness/PlusPower +
// status rider + Bench damage + KO line) can produce more than eight lines.
// The effect staging buffer and the sequential queue therefore keep 24 slots,
// matching the worst-case audited chain without dropping the oldest feedback.
#define TCG_MSG_QUEUE_SIZE      24
#define TCG_MSG_LENGTH          192
#define TCG_MSG_MAX_WAIT        180
#define TCG_MSG_MIN_AUTO_HOLD_FRAMES 30
#define TCG_MSG_FAST_AUTO_HOLD_FRAMES 15
#define TCG_MSG_WATCHDOG_FRAMES 300
#define TCG_MSG_HANG_FRAMES 120
#define TCG_EFFECT_MSG_SIZE     24
#define TCG_EFFECT_MSG_LENGTH   96

struct TcgQueuedMessage
{
    u8 windowId;
    u8 owner;
    u16 autoDelay;
    bool8 waitForInput;
    u8 text[TCG_MSG_LENGTH];
};

struct TcgMessageStorage
{
    struct TcgQueuedMessage queue[TCG_MSG_QUEUE_SIZE];
    struct TcgQueuedMessage current;
    u8 effectMessages[TCG_EFFECT_MSG_SIZE][TCG_EFFECT_MSG_LENGTH];
    bool8 effectAutoAdvance[TCG_EFFECT_MSG_SIZE];
};

// The battle message queue is ~7 KiB; allocate it from the shared heap for
// the duration of a TCG battle instead of reserving permanent EWRAM.
static EWRAM_DATA struct TcgMessageStorage *sTcgMessageStorage = NULL;
#define sTcgMessageQueue   (sTcgMessageStorage->queue)
#define sTcgCurrentMessage (sTcgMessageStorage->current)
#define sTcgEffectMessages (sTcgMessageStorage->effectMessages)
#define sTcgEffectAutoAdvance (sTcgMessageStorage->effectAutoAdvance)

static bool8 TcgMessage_EnsureStorage(void)
{
    if (sTcgMessageStorage == NULL)
        sTcgMessageStorage = AllocZeroed(sizeof(*sTcgMessageStorage));
    return sTcgMessageStorage != NULL;
}

static EWRAM_DATA u8 sTcgMessageHead;
static EWRAM_DATA u8 sTcgMessageTail;
static EWRAM_DATA u8 sTcgMessageCount;
static EWRAM_DATA u8 sTcgMessageTaskId;
static EWRAM_DATA u8 sTcgFallbackWindow;
static EWRAM_DATA bool8 sTcgCurrentActive;
static EWRAM_DATA bool8 sTcgFallbackActive;
static EWRAM_DATA u32 sTcgMessageCooldownFrame;
static EWRAM_DATA u32 sTcgFallbackDeadlineFrame;
static EWRAM_DATA u32 sTcgFallbackHoldEndFrame;
static EWRAM_DATA u32 sTcgAutoPrintHoldEndFrame;
static EWRAM_DATA bool8 sTcgFallbackAuto;
static EWRAM_DATA bool8 sTcgFallbackWasPrinting;
static EWRAM_DATA bool8 sTcgAutoPrintHoldPending;
static EWRAM_DATA u32 sTcgMessageLastProgressFrame;

// The battle menus live on BG0. A message shown while the action menu is
// scrolled down would be printed outside the visible screen, exactly like a
// vanilla printstring whose controller forgot to reset gBattle_BG0_Y. The UI
// message owner saves the menu scroll, moves BG0 to the message box, and puts
// the menu back when the whole queue has drained.
static EWRAM_DATA u16 sTcgUiSavedBg0X;
static EWRAM_DATA u16 sTcgUiSavedBg0Y;
static EWRAM_DATA bool8 sTcgUiSuspended;
static EWRAM_DATA u8 sTcgEffectMessageCount;
static EWRAM_DATA u32 sTcgMessageDroppedCount;
static EWRAM_DATA u32 sTcgEffectDroppedCount;
static EWRAM_DATA bool8 sTcgBattleEnding;
bool32 TcgMessage_BattleIsEnding(void)
{
    return sTcgBattleEnding;
}

void TcgMessage_BeginBattle(void)
{
    sTcgBattleEnding = FALSE;
}

static void TcgMessage_Copy(u8 *dest, const u8 *src);
static void Task_TcgMessage(u8 taskId);

#if TCG_DEBUG_LOGS
static void TcgMessage_LogHang(const char *where)
{
    u32 taskFunc = 0;

    if (sTcgMessageTaskId < NUM_TASKS && gTasks[sTcgMessageTaskId].isActive)
        taskFunc = (u32)gTasks[sTcgMessageTaskId].func;

    TCG_LOG(
        "[TCG-HANG] msg-%s count=%d active=%d task=%d/%08X susp=%d win=%d fallback=%d print=%d age=%u cool=%u",
        where, sTcgMessageCount, sTcgCurrentActive, sTcgMessageTaskId, taskFunc,
        sTcgUiSuspended, (s32)sTcgCurrentMessage.windowId, sTcgFallbackActive,
        (sTcgFallbackActive ? TcgMessage_IsPrinting(sTcgFallbackWindow) : 0),
        gMain.vblankCounter1 - sTcgMessageLastProgressFrame, sTcgMessageCooldownFrame);
}
#else
#define TcgMessage_LogHang(where) ((void)0)
#endif

u32 TcgMessage_GetProgressAge(void)
{
    return gMain.vblankCounter1 - sTcgMessageLastProgressFrame;
}

static u16 TcgMessage_AutoHoldFrames(void)
{
    // fastBattle stores ON as 0 (the options menu uses inverted On/Off indices).
    if (!gSaveBlock3Ptr->challengeSettings.fastBattle)
        return TCG_MSG_FAST_AUTO_HOLD_FRAMES;
    return TCG_MSG_MIN_AUTO_HOLD_FRAMES;
}

static bool32 TcgMessage_IsFallbackPrinting(void)
{
    u32 now = gMain.vblankCounter1;

    if (!sTcgFallbackActive)
        return FALSE;
    if (TcgMessage_IsPrinting(sTcgFallbackWindow))
    {
        if (sTcgFallbackAuto)
            sTcgFallbackWasPrinting = TRUE;
        // Active printing is forward progress, not a hang. Refresh the deadline so
        // slow text speeds never cut a message off mid-sentence.
        sTcgFallbackDeadlineFrame = now + TCG_MSG_WATCHDOG_FRAMES;
        return TRUE;
    }
    if (sTcgFallbackAuto)
    {
        if (sTcgFallbackWasPrinting)
        {
            sTcgFallbackWasPrinting = FALSE;
            sTcgFallbackHoldEndFrame = now + TcgMessage_AutoHoldFrames();
        }
        if (now < sTcgFallbackHoldEndFrame)
        {
            if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
                sTcgFallbackHoldEndFrame = 0;
            else
            {
                sTcgFallbackDeadlineFrame = now + TCG_MSG_WATCHDOG_FRAMES;
                return TRUE;
            }
        }
    }
    return FALSE;
}

bool32 TcgMessage_AutoPrintStillHolding(void)
{
    u32 now = gMain.vblankCounter1;

    if (!sTcgAutoPrintHoldPending)
        return FALSE;
    if (IsTextPrinterActiveOnWindow(B_WIN_MSG))
        return TRUE;
    if (sTcgAutoPrintHoldEndFrame == 0)
    {
        sTcgAutoPrintHoldEndFrame = now + TcgMessage_AutoHoldFrames();
        return TRUE;
    }
    if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
    {
        sTcgAutoPrintHoldEndFrame = 0;
    }
    else if (now < sTcgAutoPrintHoldEndFrame)
    {
        return TRUE;
    }
    sTcgAutoPrintHoldPending = FALSE;
    sTcgAutoPrintHoldEndFrame = 0;
    return FALSE;
}

bool32 TcgMessage_IsBusyRaw(void)
{
    if (IsTextPrinterWaitingForInputOnWindow(B_WIN_MSG))
    {
        if (sTcgFallbackActive)
            sTcgFallbackDeadlineFrame = gMain.vblankCounter1 + TCG_MSG_WATCHDOG_FRAMES;
        return TRUE;
    }

    if (sTcgMessageCount != 0 || sTcgCurrentActive)
        return TRUE;

    if (sTcgMessageTaskId < NUM_TASKS
     && gTasks[sTcgMessageTaskId].isActive
     && gTasks[sTcgMessageTaskId].func == Task_TcgMessage)
        return TRUE;

    if (TcgMessage_IsFallbackPrinting())
        return TRUE;

    // A fallback print is only a live owner until its deadline. A stale
    // fallback must not make the rival monitor believe the turn is advancing.
    return sTcgFallbackActive
        && gMain.vblankCounter1 < sTcgFallbackDeadlineFrame;
}

bool32 TcgMessage_IsWaitingForInput(void)
{
    return IsTextPrinterWaitingForInputOnWindow(B_WIN_MSG);
}

#if TCG_DEBUG_LOGS
void TcgMessage_LogState(u32 tag)
{
    u32 taskFunc = 0;

    if (sTcgMessageTaskId < NUM_TASKS && gTasks[sTcgMessageTaskId].isActive)
        taskFunc = (u32)gTasks[sTcgMessageTaskId].func;

    TCG_LOG(
        "[TCG-MSG] tag=%d count=%d cur=%d susp=%d task=%d/%08X win=%d fallback=%d print=%d age=%u",
        tag, sTcgMessageCount, sTcgCurrentActive, sTcgUiSuspended,
        sTcgMessageTaskId, taskFunc, (s32)sTcgCurrentMessage.windowId,
        sTcgFallbackActive, TcgMessage_IsPrinting(B_WIN_MSG),
        gMain.vblankCounter1 - sTcgMessageLastProgressFrame);
}
#endif
static void TcgUi_Begin(u8 windowId);
static void TcgUi_End(void);
static void TcgUi_EndInternal(bool8 keepMessage);
static void TcgMessage_TouchProgress(void);

static void TcgMessage_Copy(u8 *dest, const u8 *src)
{
    u32 i;

    if (src == NULL)
    {
        dest[0] = EOS;
        return;
    }

    for (i = 0; i < TCG_MSG_LENGTH - 1 && src[i] != EOS; i++)
        dest[i] = src[i];

    dest[i] = EOS;
}

void TcgMessage_PrepareWindow(u8 windowId)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    if (windowId == B_WIN_YESNO)
        return;
    TcgUi_ClearWindowWithBattleFill(windowId);
}

static bool8 TcgMessage_ForceAutoAdvance(void)
{
    if (ChallengeMenu_IsAutoBattleActive())
        return TRUE;
    return gTcgBattleState.currentTurnSide == B_SIDE_OPPONENT
        && (gTcgBattleState.turnStarted || gTcgBattleState.opponentOpeningTurnActive);
}

static void TcgMessage_PrintInternal(u8 windowId, const u8 *text, bool8 appendPrompt, bool8 honorPrompts)
{
    if (TcgBattleUi_IsCardMoveInfoOpen())
        TcgBattleUi_CloseCardMoveInfoImmediate();
    if (sTcgBattleEnding)
    {
        TCG_LOG("[TCG-MSG] printSuppressed win=%d text=%s", windowId, text != NULL ? text : (const u8 *)"");
        return;
    }
    u8 *printedText = BattleGetTextCopyBuffer(windowId);
    u32 len = 0;
    u32 srcPos = 0;
    bool8 bottomCardMsg = (gBattleTypeFlags & BATTLE_TYPE_TCG)
        && windowId == B_WIN_MSG && TcgBattleUi_IsCardOpen();

    // Any new print supersedes a pending automatic-message hold. Engine auto
    // prints re-arm it immediately after printing below.
    sTcgAutoPrintHoldPending = FALSE;
    sTcgAutoPrintHoldEndFrame = 0;

    // Preserve prompt codes from engine strings when manual pauses are
    // allowed; TCG queued/announcement manual messages append their own
    // clear-prompt so the printer shows the down arrow and waits for A.
    // Automatic messages and rival-turn prints (except explicit manual
    // overrides such as fainted narration) strip prompts.
    if (text != NULL)
    {
        while (srcPos < 255 && text[srcPos] != EOS && len < 255)
        {
            u8 c = text[srcPos++];

            if (!honorPrompts && (c == CHAR_PROMPT_CLEAR || c == CHAR_PROMPT_SCROLL))
                continue;
            // Notices under the card viewer live in a single 16 px strip:
            // flatten their explicit line breaks into spaces so the whole
            // sentence stays on one line instead of clipping at the screen
            // bottom.
            if (bottomCardMsg && c == CHAR_NEWLINE)
                c = CHAR_SPACE;
            printedText[len++] = c;
        }
    }
    if (appendPrompt
     && honorPrompts
     && len > 0
     && len < 255
     && printedText[len - 1] != CHAR_PROMPT_CLEAR
     && printedText[len - 1] != CHAR_PROMPT_SCROLL)
    {
        printedText[len++] = CHAR_PROMPT_CLEAR;
    }
    printedText[len] = EOS;

    // Single print pipeline: palette -> fill/place -> printer. Keeping this in
    // one function prevents engine prints, TcgMessage and TcgUi from restoring
    // the palette or placing the window in different orders.
    TCG_LOG(
        "[TCG-MSG] print win=%d len=%u bg0=%d/%d",
        windowId, len, gBattle_BG0_X, gBattle_BG0_Y);
    if (windowId == B_WIN_MSG && !sTcgBattleEnding)
        TcgBattleUi_ConfigureMessageWindow(printedText);
    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && windowId == B_WIN_MSG && len <= 249)
    {
        u32 i;

        // Force transparent glyph background/accent at render time. The HnS
        // font paints each glyph's fill with the accent colour, so both
        // slots must be 0 to keep the message box's dark backdrop visible
        // instead of opaque textbox-coloured rectangles around the letters.
        for (i = len + 1; i > 0; i--)
            printedText[(i - 1) + 6] = printedText[i - 1];
        printedText[0] = EXT_CTRL_CODE_BEGIN;
        printedText[1] = EXT_CTRL_CODE_BACKGROUND;
        printedText[2] = 0;
        printedText[3] = EXT_CTRL_CODE_BEGIN;
        printedText[4] = EXT_CTRL_CODE_ACCENT;
        printedText[5] = 0;
        len += 6;
    }
    TcgMessage_PrepareWindow(windowId);
    // PrepareWindow already filled, placed and copied the window. Tell the
    // battle printer not to fill/tilemap/copy it a second time; glyph updates
    // only need the window tile data copy performed by RunTextPrinters.
    BattlePutTextOnWindow(printedText, windowId | B_WIN_COPYTOVRAM);
}

void TcgMessage_Print(u8 windowId, const u8 *text)
{
    bool8 autoAdvance = TcgMessage_ForceAutoAdvance();

    TcgMessage_PrintInternal(windowId, text, FALSE, !autoAdvance);
}

void TcgMessage_ArmAutoPrintHold(const u8 *text)
{
    bool8 autoAdvance = TcgMessage_ForceAutoAdvance();

    // Promptless engine strings (for example the automatic intro "drew 5
    // cards!" line) advance without waiting for A even on the player's turn.
    if (!autoAdvance && text != NULL)
    {
        u32 i;
        bool8 hasPrompt = FALSE;

        for (i = 0; i < 255 && text[i] != EOS; i++)
        {
            if (text[i] == CHAR_PROMPT_CLEAR || text[i] == CHAR_PROMPT_SCROLL)
            {
                hasPrompt = TRUE;
                break;
            }
        }
        autoAdvance = !hasPrompt;
    }

    if (autoAdvance && !sTcgBattleEnding)
    {
        sTcgAutoPrintHoldPending = TRUE;
        sTcgAutoPrintHoldEndFrame = 0;
    }
}

void TcgMessage_PrintManual(u8 windowId, const u8 *text)
{
    if (ChallengeMenu_IsAutoBattleActive())
    {
        TcgMessage_Print(windowId, text);
        TcgMessage_ArmAutoPrintHold(text);
        return;
    }
    // Explicit manual exception (for example "<name> fainted!") stays
    // A-press gated even while the rival turn is advancing automatically.
    TcgMessage_PrintInternal(windowId, text, TRUE, TRUE);
}

static void TcgMessage_TouchProgress(void)
{
    sTcgMessageLastProgressFrame = gMain.vblankCounter1;
}

static const u16 sTcgBattleTextPalette[] = INCBIN_U16("graphics/battle_interface/text_tcg.gbapal");

// Keypad icons use palette-bank 0 slots 1..3. Match the naming screen's
// white B/A button with dark outline and light accents instead of the vanilla
// red/blue battle-textbox slots.
static const u16 sTcgKeypadIconPalette[] =
{
    RGB(12, 12, 12),
    RGB(26, 26, 25),
};

void TcgUi_LoadBattleTextPalette(void)
{
    // Same colors as gBattleWindowTextPalette except palette 5 indices 8/9,
    // which hold the usable / non-activatable Ability name cyan pair.
    LoadPalette(sTcgBattleTextPalette, BG_PLTT_ID(5), PLTT_SIZE_4BPP);
    LoadPalette(sTcgKeypadIconPalette, BG_PLTT_ID(0) + 2, sizeof(sTcgKeypadIconPalette));
}

void TcgUi_RestoreBattlePalettes(void)
{
    if (sTcgBattleEnding)
        return;
    // Single palette owner for the TCG textbox (BG palette 0), window frame
    // (BG palette 1), menu text (BG palette 5) and the private cursor palette.
    // Messages, animation exits and interface closes all route here so a late
    // animation cleanup cannot leave menu text or window borders black.
    LoadPalette(gBattleTextboxPalette, BG_PLTT_ID(0), PLTT_SIZE_4BPP);
    if (gSaveBlock2Ptr != NULL)
    {
        LoadPalette(GetWindowFrameTilesPal(gSaveBlock2Ptr->optionsWindowFrameType)->pal,
                    BG_PLTT_ID(1), PLTT_SIZE_4BPP);
    }
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        TcgUi_LoadBattleTextPalette();
        TcgBattleUi_LoadCardPalette();
        TcgBattleUi_UpdateBlend();
    }
    else
        LoadPalette(gBattleWindowTextPalette, BG_PLTT_ID(5), PLTT_SIZE_4BPP);
    TcgCursor_LoadPalette();
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);
        TcgBattleUi_RestoreCardViewerPalettes();
        // Restoring the battle textbox/window/cursor palettes while the card
        // viewer is open must not lift that board dim for a frame.
        TcgBattleUi_ReapplyCardDimToPalette(0, PLTT_SIZE);
    }
}

void TcgUi_ClearWindowWithBattleFill(u8 windowId)
{
    if (windowId >= WINDOWS_MAX || sTcgBattleEnding)
        return;

    // Re-fill and re-place the window. Clearing a window's tilemap entries
    // exposes BG0's black backdrop, which showed as a one-frame black box at
    // turn boundaries. Filling with the battle palette color keeps the box
    // seamless even when the clear happens a frame before the next print.
    DeactivateTextPrinterOnWindow(windowId);

    // Palette first, then the fill/place copy. Both are committed on the next
    // VBlank, so the first visible frame already has the correct colors.
    TcgUi_RestoreBattlePalettes();

    FillWindowPixelBuffer(windowId, (gBattleTypeFlags & BATTLE_TYPE_TCG && windowId == B_WIN_MSG)
        ? PIXEL_FILL(0) : BattleGetWindowFillValue(windowId));
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void TcgUi_Begin(u8 windowId)
{
    if (!sTcgUiSuspended)
    {
        sTcgUiSavedBg0X = gBattle_BG0_X;
        sTcgUiSavedBg0Y = gBattle_BG0_Y;
        sTcgUiSuspended = TRUE;
    }

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
}

static void TcgUi_EndInternal(bool8 keepMessage)
{
    // Only a queue/fallback owner that opened the UI overlay may close it.
    // Persistent prompt messages (Show + Yes/No, e.g. the wild encounter
    // confirm) keep sTcgUiSuspended FALSE so the prompt stays on screen until
    // the caller answers it and calls TcgMessage_Reset().
    if (!sTcgUiSuspended)
        return;
    gBattle_BG0_X = sTcgUiSavedBg0X;
    gBattle_BG0_Y = sTcgUiSavedBg0Y;
    sTcgUiSuspended = FALSE;
    TcgUi_RestoreBattlePalettes();
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        if (keepMessage)
            TcgBattleUi_HoldMessageWindow();
        else
            TcgBattleUi_ClearMessageWindow();
    }
}

static void TcgUi_End(void)
{
    TcgUi_EndInternal(FALSE);
}

static void TcgMessage_ResetInternal(bool8 restoreBattleUi)
{
    if (sTcgMessageTaskId < NUM_TASKS
     && gTasks[sTcgMessageTaskId].isActive
     && gTasks[sTcgMessageTaskId].func == Task_TcgMessage)
        DestroyTask(sTcgMessageTaskId);

    sTcgMessageTaskId = TASK_NONE;
    sTcgMessageHead = 0;
    sTcgMessageTail = 0;
    sTcgMessageCount = 0;
    sTcgCurrentActive = FALSE;
    sTcgFallbackActive = FALSE;
    sTcgFallbackWindow = 0xFF;
    sTcgMessageCooldownFrame = 0;
    sTcgFallbackDeadlineFrame = 0;
    sTcgFallbackHoldEndFrame = 0;
    sTcgAutoPrintHoldEndFrame = 0;
    sTcgFallbackAuto = FALSE;
    sTcgFallbackWasPrinting = FALSE;
    sTcgAutoPrintHoldPending = FALSE;
    sTcgMessageLastProgressFrame = 0;
    sTcgMessageDroppedCount = 0;
    sTcgEffectDroppedCount = 0;
    TcgEffect_ResetMessages();

    if (restoreBattleUi)
    {
        bool8 wasSuspended = sTcgUiSuspended;

        TcgStatus_FlushPendingIcons();
        TcgUi_EndInternal(TRUE);
        DeactivateAllTextPrinters();
        TcgUi_RestoreBattlePalettes();
        // A reset usually hands over to a follow-up message (wild escape,
        // End Turn narration, promotion, ...). Keep the current textbox and
        // darkened backdrop on screen until that message replaces them
        // instead of flashing an empty frame; interactive returns flush it
        // immediately (OpenBoard/OpenCard/selection) and the frame tick clears
        // it if nothing replaces it.
        if (!wasSuspended && (gBattleTypeFlags & BATTLE_TYPE_TCG))
            TcgBattleUi_HoldMessageWindow();
    }
    else
    {
        // Battle teardown happens after the screen is already faded to black.
        // Cancel ownership without clearing windows or reloading battle
        // palettes; LoadPalette writes gPlttBufferFaded directly and would
        // flash the old textbox on the black screen before the map loads.
        TcgStatus_ClearPendingIcons();
        sTcgUiSuspended = FALSE;
        sTcgUiSavedBg0X = 0;
        sTcgUiSavedBg0Y = 0;
        DeactivateAllTextPrinters();
    }
}

void TcgMessage_Reset(void)
{
    if (!TcgMessage_EnsureStorage())
        return;

    // A late in-battle reset arriving during the end-of-battle fade must not
    // unlock the palette guard that keeps the final text blacked out.
    if (!(sTcgBattleEnding && gPaletteFade.active))
        sTcgBattleEnding = FALSE;

    TCG_LOG(
        "[TCG-MSG] reset ending=%d count=%d cur=%d task=%d susp=%d fallback=%d age=%u",
        sTcgBattleEnding, sTcgMessageCount, sTcgCurrentActive, sTcgMessageTaskId,
        sTcgUiSuspended, sTcgFallbackActive,
        gMain.vblankCounter1 - sTcgMessageLastProgressFrame);

    TcgMessage_ResetInternal(TRUE);
}

void TcgMessage_SuspendForFullScreenView(void)
{
    if (sTcgMessageStorage == NULL)
        return;

    // The ~7 KiB queue is the difference between the battle heap and the
    // Pokedex entry page's allocations (2 tilemaps + window buffers +
    // PokedexView). Drop it for the full-screen detour; queue users allocate
    // it again lazily after the battle UI is restored.
    TcgMessage_ResetInternal(FALSE);
    Free(sTcgMessageStorage);
    sTcgMessageStorage = NULL;
}

void TcgMessage_ResetForBattleEnd(void)
{
    // Freeze TCG palette/window/print re-entry for the whole fade to the map.
    // Some teardown tasks/controllers still run until the fade reaches black;
    // without this lock they can reload the battle text palette or redraw the
    // final "You got away safely!" text after it has already faded.
    sTcgBattleEnding = TRUE;

    if (sTcgMessageStorage != NULL)
    {
        TCG_LOG(
            "[TCG-MSG] battle-end-reset count=%d cur=%d task=%d susp=%d fallback=%d",
            sTcgMessageCount, sTcgCurrentActive, sTcgMessageTaskId,
            sTcgUiSuspended, sTcgFallbackActive);

        TcgMessage_ResetInternal(FALSE);
        Free(sTcgMessageStorage);
        sTcgMessageStorage = NULL;
    }
    else
    {
        TcgMessage_ResetInternal(FALSE);
    }
}

bool32 TcgMessage_Cancel(u8 owner)
{
    if (sTcgCurrentActive && sTcgCurrentMessage.owner == owner)
    {
        TcgMessage_Reset();
        return TRUE;
    }
    return FALSE;
}

void TcgEffect_ResetMessages(void)
{
    sTcgEffectMessageCount = 0;
    sTcgEffectDroppedCount = 0;
}

u16 TcgMessage_GetPendingCount(void)
{
    return (u16)sTcgMessageCount + (sTcgCurrentActive ? 1 : 0);
}

u16 TcgEffect_GetPendingCount(void)
{
    return sTcgEffectMessageCount;
}

u32 TcgMessage_GetDroppedCount(void)
{
    return sTcgMessageDroppedCount;
}

u16 TcgEffect_GetDroppedCount(void)
{
    return (u16)sTcgEffectDroppedCount;
}

static void TcgEffect_QueueMessageInternal(const u8 *text, bool8 autoAdvance)
{
    if (text == NULL || text[0] == EOS)
        return;
    if (!TcgMessage_EnsureStorage())
        return;

    if (TcgMessage_ForceAutoAdvance())
        autoAdvance = TRUE;

    // Keep the newest feedback when a single move produces more lines than
    // the buffer can hold. Older lines are the least likely to be missed.
    if (sTcgEffectMessageCount >= TCG_EFFECT_MSG_SIZE)
    {
        sTcgEffectDroppedCount++;
        for (u8 i = 1; i < TCG_EFFECT_MSG_SIZE; i++)
        {
            TcgMessage_Copy(sTcgEffectMessages[i - 1], sTcgEffectMessages[i]);
            sTcgEffectAutoAdvance[i - 1] = sTcgEffectAutoAdvance[i];
        }
        sTcgEffectMessageCount--;
    }

    TcgMessage_Copy(sTcgEffectMessages[sTcgEffectMessageCount], text);
    sTcgEffectAutoAdvance[sTcgEffectMessageCount] = autoAdvance;
    sTcgEffectMessageCount++;
}

void TcgEffect_QueueMessage(const u8 *text)
{
    TcgEffect_QueueMessageInternal(text, FALSE);
}

void TcgEffect_QueueMessageAuto(const u8 *text)
{
    TcgEffect_QueueMessageInternal(text, TRUE);
}

void TcgEffect_FlushMessages(void)
{
    if (sTcgEffectMessageCount != 0)
        TCG_LOG( "[TCG-MSG] flush count=%d", sTcgEffectMessageCount);

    for (u8 i = 0; i < sTcgEffectMessageCount; i++)
    {
        if (sTcgEffectAutoAdvance[i])
            TcgUi_ShowMessageAuto(B_WIN_MSG, sTcgEffectMessages[i]);
        else
            TcgUi_ShowMessage(B_WIN_MSG, sTcgEffectMessages[i]);
    }
    sTcgEffectMessageCount = 0;
}

static void TcgMessage_SetFallback(u8 windowId, bool8 autoAdvance)
{
    sTcgFallbackWindow = windowId;
    sTcgFallbackActive = TRUE;
    sTcgFallbackAuto = autoAdvance;
    sTcgFallbackWasPrinting = FALSE;
    sTcgFallbackHoldEndFrame = 0;
    sTcgFallbackDeadlineFrame = gMain.vblankCounter1 + TCG_MSG_WATCHDOG_FRAMES;
}

void TcgMessage_Show(u8 windowId, const u8 *text)
{
    TCG_LOG(
        "[TCG-MSG] show win=%d len=%d bg0=%d/%d",
        windowId, text != NULL ? StringLength(text) : 0,
        gBattle_BG0_X, gBattle_BG0_Y);
    TcgMessage_Print(windowId, text);
    TcgMessage_SetFallback(windowId, FALSE);
}

void TcgMessage_ShowWait(u8 windowId, const u8 *text)
{
    bool8 autoAdvance = TcgMessage_ForceAutoAdvance();

    TCG_LOG(
        "[TCG-MSG] showWait win=%d len=%d bg0=%d/%d",
        windowId, text != NULL ? StringLength(text) : 0,
        gBattle_BG0_X, gBattle_BG0_Y);
    TcgMessage_PrintInternal(windowId, text, !autoAdvance, !autoAdvance);
    TcgMessage_SetFallback(windowId, autoAdvance);
}

static bool32 TcgMessage_QueueInternal(u8 windowId, const u8 *text, u16 autoDelay,
                                       bool8 waitForInput, bool8 forceManual)
{
    struct TcgQueuedMessage *entry;
    u8 taskId;

    if (text == NULL)
        return FALSE;
    if (!TcgMessage_EnsureStorage())
        return FALSE;

    if (!forceManual && TcgMessage_ForceAutoAdvance())
        waitForInput = FALSE;
    if (!waitForInput && autoDelay != 0)
    {
        if (!gSaveBlock3Ptr->challengeSettings.fastBattle)
            autoDelay = TCG_MSG_FAST_AUTO_HOLD_FRAMES;
        else if (autoDelay < TCG_MSG_MIN_AUTO_HOLD_FRAMES)
            autoDelay = TCG_MSG_MIN_AUTO_HOLD_FRAMES;
    }

    TCG_LOG("[TCG-MSG] queue win=%d auto=%d wait=%d ending=%d count=%d",
            windowId, autoDelay, waitForInput, sTcgBattleEnding, sTcgMessageCount);

    // Backpressure without destroying the owner. When the queue is full the
    // oldest pending message is dropped; the current message and its printer
    // are never reset behind the caller's back.
    if (sTcgMessageCount >= TCG_MSG_QUEUE_SIZE)
    {
        sTcgMessageDroppedCount++;
        sTcgMessageHead = (sTcgMessageHead + 1) % TCG_MSG_QUEUE_SIZE;
        sTcgMessageCount--;
    }

    entry = &sTcgMessageQueue[sTcgMessageTail];
    entry->windowId = windowId;
    entry->owner = TCG_MSG_OWNER_SYSTEM;
    entry->autoDelay = autoDelay;
    entry->waitForInput = waitForInput;
    TcgMessage_Copy(entry->text, text);
    sTcgMessageTail = (sTcgMessageTail + 1) % TCG_MSG_QUEUE_SIZE;
    sTcgMessageCount++;

    TCG_LOG(
        "[TCG-MSG] queue win=%d auto=%d count=%d task=%d susp=%d",
        windowId, autoDelay, sTcgMessageCount, sTcgMessageTaskId, sTcgUiSuspended);

    if (sTcgMessageTaskId != TASK_NONE
     && sTcgMessageTaskId < NUM_TASKS
     && gTasks[sTcgMessageTaskId].isActive
     && gTasks[sTcgMessageTaskId].func == Task_TcgMessage)
        return TRUE;

    taskId = CreateTask(Task_TcgMessage, 1);
    if (taskId >= NUM_TASKS || !gTasks[taskId].isActive || gTasks[taskId].func != Task_TcgMessage)
    {
        // Roll back this entry so a failed owner never leaves a message that
        // nobody can print. The caller may fail open with a direct fallback.
        TCG_LOG(
            "[TCG-MSG] queue-task-failed task=%d count=%d", taskId, sTcgMessageCount);
        sTcgMessageTail = (sTcgMessageTail + TCG_MSG_QUEUE_SIZE - 1) % TCG_MSG_QUEUE_SIZE;
        sTcgMessageCount--;
        return FALSE;
    }

    sTcgMessageTaskId = taskId;
    gTasks[taskId].data[0] = 0;
    gTasks[taskId].data[1] = 0;
    TcgMessage_TouchProgress();
    return TRUE;
}

bool32 TcgMessage_Queue(u8 windowId, const u8 *text, u16 autoDelay)
{
    return TcgMessage_QueueInternal(windowId, text, autoDelay, TRUE, FALSE);
}

void TcgUi_ShowMessageEx(u8 windowId, const u8 *text, u16 autoDelay)
{
    if (text == NULL)
        return;

    TCG_LOG("[TCG-MSG] uiShow win=%d auto=%d ending=%d text=%s",
            windowId, autoDelay, sTcgBattleEnding, text);

    if (TcgMessage_Queue(windowId, text, autoDelay))
        return;

    // Task table exhausted: print immediately and keep the UI suspended only
    // until the printer (and the auto-message minimum hold) ends.
    TcgUi_Begin(windowId);
    {
        bool8 autoAdvance = TcgMessage_ForceAutoAdvance();
        TcgMessage_PrintInternal(windowId, text, !autoAdvance, !autoAdvance);
        TcgMessage_SetFallback(windowId, autoAdvance);
    }
}

void TcgUi_ShowMessage(u8 windowId, const u8 *text)
{
    TcgUi_ShowMessageEx(windowId, text, 70);
}

void TcgUi_ShowMessageAutoEx(u8 windowId, const u8 *text, u16 autoDelay)
{
    if (text == NULL)
        return;

    TCG_LOG("[TCG-MSG] uiShowAuto win=%d auto=%d ending=%d text=%s",
            windowId, autoDelay, sTcgBattleEnding, text);

    if (TcgMessage_QueueInternal(windowId, text, autoDelay, FALSE, FALSE))
        return;

    TcgUi_Begin(windowId);
    TcgMessage_PrintInternal(windowId, text, FALSE, FALSE);
    TcgMessage_SetFallback(windowId, TRUE);
}

void TcgUi_ShowMessageAuto(u8 windowId, const u8 *text)
{
    TcgUi_ShowMessageAutoEx(windowId, text, 70);
}

void TcgUi_ShowMessageManualEx(u8 windowId, const u8 *text, u16 autoDelay)
{
    if (text == NULL)
        return;

    if (ChallengeMenu_IsAutoBattleActive())
    {
        TcgUi_ShowMessageEx(windowId, text, autoDelay);
        return;
    }

    TCG_LOG("[TCG-MSG] uiShowManual win=%d auto=%d ending=%d text=%s",
            windowId, autoDelay, sTcgBattleEnding, text);

    if (TcgMessage_QueueInternal(windowId, text, autoDelay, TRUE, TRUE))
        return;

    TcgUi_Begin(windowId);
    TcgMessage_PrintInternal(windowId, text, TRUE, TRUE);
    TcgMessage_SetFallback(windowId, FALSE);
}

void TcgUi_ShowMessageManual(u8 windowId, const u8 *text)
{
    TcgUi_ShowMessageManualEx(windowId, text, 70);
}

bool32 TcgUi_IsSuspended(void)
{
    return sTcgUiSuspended;
}

bool32 TcgMessage_IsPrinting(u8 windowId)
{
    return IsTextPrinterActiveOnWindow(windowId);
}

bool32 TcgMessage_IsBusy(void)
{
    if (gMain.vblankCounter1 < sTcgMessageCooldownFrame)
        return TRUE;

    if (sTcgMessageCount != 0 || sTcgCurrentActive)
    {
        if (sTcgMessageTaskId >= NUM_TASKS
         || !gTasks[sTcgMessageTaskId].isActive
         || gTasks[sTcgMessageTaskId].func != Task_TcgMessage)
        {
            // The queue lost its owner. Do not wait forever for a printer that
            // nobody advances.
            TcgMessage_LogHang("lost-owner");
            TcgMessage_Reset();
            return FALSE;
        }

        if (gMain.vblankCounter1 - sTcgMessageLastProgressFrame > TCG_MSG_HANG_FRAMES
         && gMain.vblankCounter1 - sTcgMessageLastProgressFrame <= TCG_MSG_HANG_FRAMES + 1)
        {
            TcgMessage_LogHang("slow");
        }

        if (gMain.vblankCounter1 - sTcgMessageLastProgressFrame > TCG_MSG_WATCHDOG_FRAMES)
        {
            TcgMessage_LogHang("timeout");
            TcgMessage_Reset();
            return FALSE;
        }
        return TRUE;
    }

    if (sTcgMessageTaskId < NUM_TASKS
     && gTasks[sTcgMessageTaskId].isActive
     && gTasks[sTcgMessageTaskId].func == Task_TcgMessage)
    {
        if (gMain.vblankCounter1 - sTcgMessageLastProgressFrame > TCG_MSG_WATCHDOG_FRAMES)
        {
            TcgMessage_LogHang("idle-timeout");
            TcgMessage_Reset();
            return FALSE;
        }
        return TRUE;
    }

    if (IsTextPrinterWaitingForInputOnWindow(B_WIN_MSG))
    {
        if (sTcgFallbackActive)
            sTcgFallbackDeadlineFrame = gMain.vblankCounter1 + TCG_MSG_WATCHDOG_FRAMES;
        return TRUE;
    }

    if (sTcgFallbackActive)
    {
        if (TcgMessage_IsFallbackPrinting())
            return TRUE;

        sTcgFallbackActive = FALSE;
        sTcgFallbackWindow = 0xFF;
        sTcgFallbackDeadlineFrame = 0;
        sTcgFallbackHoldEndFrame = 0;
        sTcgFallbackAuto = FALSE;
        sTcgFallbackWasPrinting = FALSE;
        TcgUi_End();
        TcgStatus_FlushPendingIcons();
    }

    // UI suspension is only ever opened by the queue/fallback owner. If no
    // owner remains, a leaked suspend would block every player menu forever
    // while the last "drew cards" line stays on screen. Release it here.
    if (sTcgUiSuspended)
    {
        TcgMessage_LogHang("ui-leak");
        TcgUi_End();
    }
    return FALSE;
}

static void Task_TcgMessage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (gMain.vblankCounter1 - sTcgMessageLastProgressFrame > TCG_MSG_WATCHDOG_FRAMES)
    {
        TcgMessage_Reset();
        return;
    }

    switch (data[0])
    {
    case 0:
        if (sTcgMessageCount == 0)
        {
            TCG_LOG( "[TCG-MSG] drained");
            sTcgCurrentActive = FALSE;
            sTcgMessageTaskId = TASK_NONE;
            TcgUi_End();
            TcgStatus_FlushPendingIcons();
            DestroyTask(taskId);
            return;
        }

        // A notice printed while Move Info is raised must not snap the card
        // down. Start the regular lowering animation and wait for it to land
        // before touching the bottom message strip.
        if (TcgBattleUi_IsCardMoveInfoOpen())
        {
            TcgBattleUi_CloseCardMoveInfo();
            TcgMessage_TouchProgress();
            return;
        }
        if (TcgBattleUi_IsCardRaiseAnimating())
        {
            TcgMessage_TouchProgress();
            return;
        }

        sTcgCurrentMessage = sTcgMessageQueue[sTcgMessageHead];
        sTcgMessageHead = (sTcgMessageHead + 1) % TCG_MSG_QUEUE_SIZE;
        sTcgMessageCount--;
        sTcgCurrentActive = TRUE;
        data[1] = 0;
        data[2] = (sTcgCurrentMessage.autoDelay != 0)
            ? sTcgCurrentMessage.autoDelay : TCG_MSG_MAX_WAIT;
        // Defensive clamp: a corrupted queue entry must not create an
        // effectively infinite delay in the rival message handshake.
        if (data[2] <= 0 || data[2] > TCG_MSG_MAX_WAIT)
            data[2] = TCG_MSG_MAX_WAIT;
        data[3] = 0;
        TCG_LOG(
            "[TCG-MSG] pop win=%d auto=%d remaining=%d",
            sTcgCurrentMessage.windowId, data[2], sTcgMessageCount);
        TcgUi_Begin(sTcgCurrentMessage.windowId);
        TcgMessage_PrintInternal(sTcgCurrentMessage.windowId, sTcgCurrentMessage.text,
                                 sTcgCurrentMessage.waitForInput, sTcgCurrentMessage.waitForInput);
        TcgMessage_TouchProgress();
        data[0] = 1;
        break;
    case 1:
        if (++data[3] == TCG_MSG_HANG_FRAMES)
        {
            TcgMessage_LogHang("print");
        }
        if (TcgMessage_IsPrinting(sTcgCurrentMessage.windowId))
            TcgMessage_TouchProgress();
        if (!TcgMessage_IsPrinting(sTcgCurrentMessage.windowId))
        {
            TCG_LOG(
                "[TCG-MSG] printed win=%d frames=%d",
                sTcgCurrentMessage.windowId, data[3]);
            TcgMessage_TouchProgress();
            if (sTcgCurrentMessage.waitForInput)
            {
                sTcgMessageCooldownFrame = gMain.vblankCounter1 + 2;
                sTcgCurrentActive = FALSE;
                data[0] = 0;
            }
            else
            {
                data[1] = 0;
                data[0] = 2;
            }
        }
        break;
    case 2:
        data[1]++;
        if (JOY_NEW(A_BUTTON) || data[1] >= data[2])
        {
            TCG_LOG(
                "[TCG-MSG] done win=%d hold=%d/%d",
                sTcgCurrentMessage.windowId, data[1], data[2]);
            sTcgMessageCooldownFrame = gMain.vblankCounter1 + 2;
            sTcgCurrentActive = FALSE;
            TcgMessage_TouchProgress();
            data[0] = 0;
        }
        break;
    }
}

// --- Shared TCG name/prefix helpers -----------------------------------------
// HnS battle wording addresses a rival trainer's Pokémon as "The opposing
// <name>" (mid-sentence "the opposing <name>") and a wild Pokémon as
// "The wild <name>"/"the wild <name>". The player is addressed by name without
// a prefix.

void TcgMessage_GetSideName(u8 side, u8 *out)
{
    if (side == B_SIDE_PLAYER)
    {
        StringCopy(out, gSaveBlock2Ptr->playerName);
        return;
    }

    if (Tcg_IsWildBattle())
    {
        TcgMessage_GetSlotNameEx(B_SIDE_OPPONENT, 0, out, TRUE);
        return;
    }

    {
        const u8 *className = GetTrainerClassNameFromId(TRAINER_BATTLE_PARAM.opponentA);
        const u8 *name = GetTrainerNameFromId(TRAINER_BATTLE_PARAM.opponentA);

        if (className != NULL && className[0] != EOS)
        {
            StringCopy(out, className);
            StringCopy(out + StringLength(out), COMPOUND_STRING(" "));
        }
        StringCopy(out + StringLength(out), (name != NULL && name[0] != EOS) ? name : COMPOUND_STRING("Rival"));
    }
}

void TcgMessage_GetSlotNameEx(u8 side, u8 slot, u8 *out, bool8 capitalizePrefix)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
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
        StringCopy(out, capitalizePrefix ? COMPOUND_STRING("The wild ") : COMPOUND_STRING("the wild "));
    else
        StringCopy(out, capitalizePrefix ? COMPOUND_STRING("The opposing ") : COMPOUND_STRING("the opposing "));
    StringCopy(out + StringLength(out), nickname);
}

void TcgMessage_GetSlotName(u8 side, u8 slot, u8 *out)
{
    TcgMessage_GetSlotNameEx(side, slot, out, TRUE);
}

// Mid-sentence form: "the opposing Wartortle" / "the wild Caterpie". Only the
// sentence-start form capitalizes the HnS prefix.
void TcgMessage_GetSlotNameMid(u8 side, u8 slot, u8 *out)
{
    TcgMessage_GetSlotNameEx(side, slot, out, FALSE);
}

void TcgMessage_LowercaseSidePrefix(u8 *name)
{
    if (name == NULL)
        return;
    // HnS sentence-start prefixes are "The opposing " and "The wild "; lower
    // just the article when the name is used mid-sentence.
    if (name[0] == 'T' && name[1] == 'h' && name[2] == 'e' && name[3] == ' ')
        name[0] = 't';
    else if (name[0] == 'F' && name[1] == 'o' && name[2] == 'e' && name[3] == ' ')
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

    // Single prefix owner: use the shared slot-name formatter whenever the
    // battler still maps to a real party slot. The raw fallback only covers a
    // promotion/transition where the slot is already PARTY_SIZE.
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
    struct Pokemon *party = gParties[B_TRAINER_PLAYER];
    u8 oldName[POKEMON_NAME_LENGTH + 1];
    u8 newName[POKEMON_NAME_LENGTH + 1];
    u8 *ptr;

    GetMonData(&party[0], MON_DATA_NICKNAME, oldName);
    StringGet_Nickname(oldName);
    GetMonData(&party[benchSlot], MON_DATA_NICKNAME, newName);
    StringGet_Nickname(newName);

    ptr = StringCopy(comeBack, oldName);
    ptr = StringCopy(ptr, COMPOUND_STRING(", that's enough!\nCome back!"));
    *ptr = EOS;

    ptr = StringCopy(go, COMPOUND_STRING("Go! "));
    ptr = StringCopy(ptr, newName);
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
}

void TcgMessage_BuildOpponentRetreat(u8 benchSlot, u8 *withdrew, u8 *sentOut)
{
    struct Pokemon *party = gParties[B_TRAINER_OPPONENT_A];
    u8 oldName[POKEMON_NAME_LENGTH + 1];
    u8 newName[POKEMON_NAME_LENGTH + 1];
    u8 *ptr;

    // The swap has already happened when this runs: the outgoing Active is
    // now in benchSlot and the incoming Active is party[0].
    GetMonData(&party[benchSlot], MON_DATA_NICKNAME, oldName);
    StringGet_Nickname(oldName);
    GetMonData(&party[0], MON_DATA_NICKNAME, newName);
    StringGet_Nickname(newName);

    if (Tcg_IsWildBattle())
    {
        // Use the shared prefix formatter instead of rebuilding the wild
        // prefix here.
        TcgMessage_GetSlotName(B_SIDE_OPPONENT, benchSlot, withdrew);
        ptr = withdrew + StringLength(withdrew);
        ptr = StringCopy(ptr, COMPOUND_STRING("\nwas switched out!"));
        *ptr = EOS;

        TcgMessage_GetSlotName(B_SIDE_OPPONENT, 0, sentOut);
        ptr = sentOut + StringLength(sentOut);
        ptr = StringCopy(ptr, COMPOUND_STRING("\nstepped in!"));
        *ptr = EOS;
        return;
    }

    {
        u8 trainer[POKEMON_NAME_LENGTH + 24];
        TcgMessage_GetSideName(B_SIDE_OPPONENT, trainer);

        ptr = StringCopy(withdrew, trainer);
        ptr = StringCopy(ptr, COMPOUND_STRING("\nwithdrew "));
        ptr = StringCopy(ptr, oldName);
        *ptr++ = CHAR_EXCL_MARK;
        *ptr = EOS;

        ptr = StringCopy(sentOut, trainer);
        ptr = StringCopy(ptr, COMPOUND_STRING(" sent\nout "));
        ptr = StringCopy(ptr, newName);
        *ptr++ = CHAR_EXCL_MARK;
        *ptr = EOS;
    }
}

// --- Card use/result formatters ---------------------------------------------
void TcgMessage_BuildPlayerTrainerResult(u16 cardId, u8 target, const u8 *targetNick, u8 *line)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *cardName = TcgCard_GetName(info);
    const u8 *subject = gSaveBlock2Ptr->playerName;
    u8 *ptr = line;
    u8 lowerNick[TCG_SLOT_NAME_BUFFER_LEN];

    if (cardName == NULL)
        cardName = TCG_TEXT_THE_CARD;
    StringCopy(lowerNick, (targetNick != NULL) ? targetNick : COMPOUND_STRING(""));
    TcgMessage_LowercaseSidePrefix(lowerNick);

    switch (cardId)
    {
    case CARD_POTION:
    case CARD_SUPER_POTION:
        ptr = StringCopy(ptr, cardName);
        ptr = StringCopy(ptr, TCG_TEXT_RESTORED);
        ptr = StringCopy(ptr, lowerNick);
        ptr = StringCopy(ptr, TCG_TEXT_HP_SUFFIX);
        break;
    case CARD_FULL_HEAL:
        ptr = StringCopy(ptr, cardName);
        ptr = StringCopy(ptr, TCG_TEXT_CURED);
        ptr = StringCopy(ptr, lowerNick);
        ptr = StringCopy(ptr, TCG_TEXT_CURED_SUFFIX);
        break;
    case CARD_POKEMON_CENTER:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" healed\nall Pokémon!"));
        break;
    case CARD_REVIVE:
    case CARD_MAX_REVIVE:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" placed\na Pokémon!"));
        break;
    case CARD_POKEMON_FLUTE:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, COMPOUND_STRING(" was placed\non your Bench!"));
        break;
    case CARD_SWITCH:
        ptr = StringCopy(ptr, COMPOUND_STRING("Go! "));
        ptr = StringCopy(ptr, targetNick);
        *ptr++ = CHAR_EXCL_MARK;
        break;
    case CARD_GUST_OF_WIND:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_DRAGGED_OUT);
        break;
    case CARD_SCOOP_UP:
    case CARD_SUPER_SCOOP_UP:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_RETURNED_TO_HAND);
        break;
    case CARD_MR_FUJI:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_SHUFFLED_INTO_DECK);
        break;
    case CARD_DEVOLUTION_SPRAY:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_DEVOLVED);
        break;
    case CARD_POKEMON_BREEDER:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_EVOLVED);
        break;
    case CARD_ENERGY_REMOVAL:
    case CARD_SUPER_ENERGY_REMOVAL:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_ENERGY_REMOVED);
        ptr = StringCopy(ptr, TCG_TEXT_EXCLAMATION);
        break;
    case CARD_PLUSPOWER:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_ATTACK_ROSE);
        break;
    case CARD_DEFENDER:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_DEFENSE_ROSE);
        break;
    case CARD_SLEEP:
    {
        u8 foeNick[TCG_SLOT_NAME_BUFFER_LEN];
        TcgMessage_GetSlotName(B_SIDE_OPPONENT, 0, foeNick);
        ptr = StringCopy(ptr, foeNick);
        ptr = StringCopy(ptr, TCG_TEXT_ASLEEP);
        break;
    }
    case CARD_IMAKUNI:
        ptr = StringCopy(ptr, targetNick);
        ptr = StringCopy(ptr, TCG_TEXT_CONFUSED);
        break;
    case CARD_GOOP_GAS_ATTACK:
        ptr = StringCopy(ptr, TCG_TEXT_POWERS_BLOCKED);
        break;
    case CARD_BILL:
    case CARD_PROFESSOR_OAK:
    case CARD_BILLS_TELEPORTER:
    case CARD_CHALLENGE:
        ptr = StringCopy(ptr, gSaveBlock2Ptr->playerName);
        ptr = StringCopy(ptr, TCG_TEXT_DREW_CARDS);
        break;
    case CARD_HERE_COMES_TEAM_ROCKET:
        ptr = StringCopy(ptr, gSaveBlock2Ptr->playerName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" drew 2 cards!"));
        break;
    case CARD_COMPUTER_ERROR:
        ptr = StringCopy(ptr, TCG_TEXT_COMPUTER_ERROR_RESULT);
        break;
    case CARD_IMPOSTER_PROF_OAK:
        TcgMessage_GetSideName(B_SIDE_OPPONENT, ptr);
        ptr += StringLength(ptr);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled\nits hand; drew 5!"));
        break;
    case CARD_IMPOSTER_OAK_REVENGE:
        TcgMessage_GetSideName(B_SIDE_OPPONENT, ptr);
        ptr += StringLength(ptr);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled\nits hand; drew 4!"));
        break;
    case CARD_LASS:
        ptr = StringCopy(ptr, TCG_TEXT_LASS_RESULT);
        break;
    case CARD_ROCKET_SNEAK_ATTACK:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled a\nTrainer card away!"));
        break;
    case CARD_THE_ROCKETS_TRAP:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled up to\n3 cards away!"));
        break;
    case CARD_GAMBLER:
        ptr = StringCopy(ptr, gSaveBlock2Ptr->playerName);
        ptr = StringCopy(ptr, TCG_TEXT_SHUFFLED_HAND);
        break;
    case CARD_POKEDEX:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" reordered the\ntop 5 cards!"));
        break;
    case CARD_RECYCLE:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" put a card\non the deck!"));
        break;
    case CARD_POKEMON_RETRANSFER:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" put an\nEvolution on deck!"));
        break;
    case CARD_ITEM_FINDER:
        ptr = StringCopy(ptr, gSaveBlock2Ptr->playerName);
        ptr = StringCopy(ptr, TCG_TEXT_RECOVERED_CARD);
        break;
    case CARD_POKE_RECEIVER:
        ptr = StringCopy(ptr, gSaveBlock2Ptr->playerName);
        ptr = StringCopy(ptr, TCG_TEXT_GOT_BASIC);
        break;
    case CARD_MASTER_BALL:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" took\na Pokémon!"));
        break;
    case CARD_BILLS_PC:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" moved a card\ninto the deck!"));
        break;
    case CARD_MOON_STONE:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" drew an\nEvolution card!"));
        break;
    case CARD_THE_BOSSS_WAY:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" searched\nfor an Evolution!"));
        break;
    case CARD_COMPUTER_SEARCH:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" searched\nfor a card!"));
        break;
    case CARD_FOSSIL_EXCAVATION:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" recovered\na Fossil!"));
        break;
    case CARD_NIGHTLY_GARBAGE_RUN:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" recovered\na Pokémon!"));
        break;
    case CARD_POKEMON_TRADER:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" traded\na card!"));
        break;
    case CARD_MAINTENANCE:
        ptr = StringCopy(ptr, subject);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled\n2 cards!"));
        break;
    default:
        ptr = StringCopy(ptr, cardName);
        ptr = StringCopy(ptr, TCG_TEXT_EFFECT_RESOLVED);
        break;
    }
    *ptr = EOS;
}


void TcgMessage_BuildOpponentTrainerResult(u16 cardId, u8 *line)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *cardName = TcgCard_GetName(info);
    u8 sideName[POKEMON_NAME_LENGTH + 24];
    u8 ownName[TCG_SLOT_NAME_BUFFER_LEN];
    u8 ownNameMid[TCG_SLOT_NAME_BUFFER_LEN];
    u8 targetName[TCG_SLOT_NAME_BUFFER_LEN];
    u8 rawName[POKEMON_NAME_LENGTH + 1];
    u8 *ptr = line;

    if (cardName == NULL)
        cardName = TCG_TEXT_THE_CARD;
    TcgMessage_GetSideName(B_SIDE_OPPONENT, sideName);
    TcgMessage_GetSlotName(B_SIDE_OPPONENT, 0, ownName);
    StringCopy(ownNameMid, ownName);
    TcgMessage_LowercaseSidePrefix(ownNameMid);
    TcgMessage_GetSlotName(B_SIDE_PLAYER, 0, targetName);

    GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_NICKNAME, rawName);
    StringGet_Nickname(rawName);

    switch (cardId)
    {
    case CARD_BILL:
    case CARD_PROFESSOR_OAK:
    case CARD_BILLS_TELEPORTER:
    case CARD_CHALLENGE:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" drew\ncards!"));
        break;
    case CARD_HERE_COMES_TEAM_ROCKET:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" drew 2 cards!"));
        break;
    case CARD_COMPUTER_ERROR:
        ptr = StringCopy(ptr, TCG_TEXT_COMPUTER_ERROR_RESULT);
        break;
    case CARD_IMPOSTER_PROF_OAK:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled\nyour hand; draw 5!"));
        break;
    case CARD_IMPOSTER_OAK_REVENGE:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled\nyour hand; draw 4!"));
        break;
    case CARD_LASS:
        ptr = StringCopy(ptr, TCG_TEXT_LASS_RESULT);
        break;
    case CARD_ROCKET_SNEAK_ATTACK:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled\nyour Trainer card away!"));
        break;
    case CARD_THE_ROCKETS_TRAP:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled\n3 of your cards away!"));
        break;
    case CARD_GAMBLER:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled its\nhand away!"));
        break;
    case CARD_POKEDEX:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" reordered the\ntop 5 cards!"));
        break;
    case CARD_RECYCLE:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" put a card\non its deck!"));
        break;
    case CARD_POKEMON_RETRANSFER:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" put an\nEvolution on deck!"));
        break;
    case CARD_ITEM_FINDER:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" recovered\na card!"));
        break;
    case CARD_POKE_RECEIVER:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" got a\nBasic Pokémon!"));
        break;
    case CARD_MASTER_BALL:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" took\na Pokémon!"));
        break;
    case CARD_BILLS_PC:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" moved a card\ninto the deck!"));
        break;
    case CARD_MOON_STONE:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" drew an\nEvolution card!"));
        break;
    case CARD_THE_BOSSS_WAY:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" searched for\nan Evolution!"));
        break;
    case CARD_COMPUTER_SEARCH:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" searched for\na card!"));
        break;
    case CARD_FOSSIL_EXCAVATION:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" recovered\na Fossil!"));
        break;
    case CARD_NIGHTLY_GARBAGE_RUN:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" recovered\na Pokémon!"));
        break;
    case CARD_POTION:
    case CARD_SUPER_POTION:
        ptr = StringCopy(ptr, cardName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" restored\n"));
        ptr = StringCopy(ptr, ownNameMid);
        ptr = StringCopy(ptr, COMPOUND_STRING("'s HP!"));
        break;
    case CARD_FULL_HEAL:
        ptr = StringCopy(ptr, cardName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" cured\n"));
        ptr = StringCopy(ptr, ownNameMid);
        *ptr++ = CHAR_EXCL_MARK;
        break;
    case CARD_POKEMON_CENTER:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" healed\nall its Pokémon!"));
        break;
    case CARD_REVIVE:
    case CARD_MAX_REVIVE:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" placed\na Basic Pokémon!"));
        break;
    case CARD_SWITCH:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" sent\nout "));
        ptr = StringCopy(ptr, rawName);
        *ptr++ = CHAR_EXCL_MARK;
        break;
    case CARD_GUST_OF_WIND:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" dragged out\na Pokémon!"));
        break;
    case CARD_SCOOP_UP:
    case CARD_SUPER_SCOOP_UP:
        ptr = StringCopy(ptr, ownName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" returned\nto hand!"));
        break;
    case CARD_MR_FUJI:
        ptr = StringCopy(ptr, ownName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" was shuffled\ninto the deck!"));
        break;
    case CARD_DEVOLUTION_SPRAY:
        ptr = StringCopy(ptr, ownName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" devolved!"));
        break;
    case CARD_POKEMON_BREEDER:
        ptr = StringCopy(ptr, ownName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" evolved!"));
        break;
    case CARD_ENERGY_REMOVAL:
    case CARD_SUPER_ENERGY_REMOVAL:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" removed\nan Energy card!"));
        break;
    case CARD_PLUSPOWER:
        ptr = StringCopy(ptr, ownName);
        ptr = StringCopy(ptr, COMPOUND_STRING("'s Attack\nrose!"));
        break;
    case CARD_DEFENDER:
        ptr = StringCopy(ptr, ownName);
        ptr = StringCopy(ptr, COMPOUND_STRING("'s Defense\nrose!"));
        break;
    case CARD_SLEEP:
        ptr = StringCopy(ptr, targetName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" fell asleep!"));
        break;
    case CARD_IMAKUNI:
        ptr = StringCopy(ptr, targetName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" became\nconfused!"));
        break;
    case CARD_GOOP_GAS_ATTACK:
        ptr = StringCopy(ptr, TCG_TEXT_POWERS_BLOCKED);
        break;
    case CARD_DIGGER:
        ptr = StringCopy(ptr, COMPOUND_STRING("Digger dealt\n10 damage!"));
        break;
    case CARD_POKEMON_FLUTE:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" placed\na Pokémon!"));
        break;
    case CARD_POKEMON_TRADER:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" traded a card\nwith the deck!"));
        break;
    case CARD_MAINTENANCE:
        ptr = StringCopy(ptr, sideName);
        ptr = StringCopy(ptr, COMPOUND_STRING(" shuffled 2 cards\ninto the deck!"));
        break;
    default:
        ptr = StringCopy(ptr, cardName);
        ptr = StringCopy(ptr, COMPOUND_STRING("'s effect\nresolved!"));
        break;
    }
    *ptr = EOS;
}

void TcgMessage_BuildOpponentPlay(u16 cardId, u8 *line)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *cardName = TcgCard_GetName(info);
    u8 sideName[POKEMON_NAME_LENGTH + 24];
    u8 *ptr = line;

    TcgMessage_GetSideName(B_SIDE_OPPONENT, sideName);
    ptr = StringCopy(ptr, sideName);
    ptr = StringCopy(ptr, COMPOUND_STRING("\nused "));
    ptr = StringCopy(ptr, (cardName != NULL) ? cardName : TCG_TEXT_A_CARD);
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
}

void TcgMessage_BuildOpponentSentOut(u8 *line)
{
    u8 sideName[POKEMON_NAME_LENGTH + 24];
    u8 nick[POKEMON_NAME_LENGTH + 1];
    u8 *ptr = line;

    TcgMessage_GetSideName(B_SIDE_OPPONENT, sideName);
    // H3.88: after "<Trainer> sent out" the Pokemon name is bare. The Trainer
    // already identifies the side, so the sent-out line must not add a prefix.
    GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_NICKNAME, nick);
    StringGet_Nickname(nick);
    ptr = StringCopy(ptr, sideName);
    ptr = StringCopy(ptr, COMPOUND_STRING(" sent out\n"));
    ptr = StringCopy(ptr, nick);
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
}

void TcgMessage_BuildOpponentPlace(u16 cardId, u8 *line)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *cardName = TcgCard_GetName(info);
    u8 sideName[POKEMON_NAME_LENGTH + 24];
    u8 *ptr = line;

    TcgMessage_GetSideName(B_SIDE_OPPONENT, sideName);
    ptr = StringCopy(ptr, sideName);
    ptr = StringCopy(ptr, COMPOUND_STRING(" placed\n"));
    ptr = StringCopy(ptr, (cardName != NULL) ? cardName : TCG_TEXT_A_CARD);
    ptr = StringCopy(ptr, COMPOUND_STRING(" on the bench!"));
    *ptr = EOS;
}



void TcgMessage_BuildOpponentEvolve(u8 slot, u8 *line)
{
    u8 name[TCG_SLOT_NAME_BUFFER_LEN];
    u8 *ptr;

    TcgMessage_GetSlotName(B_SIDE_OPPONENT, slot, name);
    ptr = StringCopy(line, name);
    if (slot == 0)
        ptr = StringCopy(ptr, COMPOUND_STRING("\nevolved!"));
    else
        ptr = StringCopy(ptr, COMPOUND_STRING(" on\nthe Bench evolved!"));
    *ptr = EOS;
}

void TcgMessage_BuildPlayerPlay(u16 cardId, u8 *line)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *cardName = TcgCard_GetName(info);
    u8 *ptr = StringCopy(line, gSaveBlock2Ptr->playerName);

    ptr = StringCopy(ptr, COMPOUND_STRING(" used\n"));
    ptr = StringCopy(ptr, (cardName != NULL) ? cardName : TCG_TEXT_A_CARD);
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
}

void TcgMessage_BuildEnergyGenerated(u8 side, u8 energyType, u8 *line)
{
    static const u8 sEnergyNames[NUM_ENERGY_TYPES][12] = {
        [ENERGY_GRASS]     = _("Grass"),
        [ENERGY_FIRE]      = _("Fire"),
        [ENERGY_WATER]     = _("Water"),
        [ENERGY_LIGHTNING] = _("Lightning"),
        [ENERGY_PSYCHIC]   = _("Psychic"),
        [ENERGY_FIGHTING]  = _("Fighting"),
        [ENERGY_DARKNESS]  = _("Darkness"),
        [ENERGY_METAL]     = _("Metal"),
        [ENERGY_COLORLESS] = _("Colorless"),
    };
    u8 *ptr;

    if (energyType >= NUM_ENERGY_TYPES)
        energyType = ENERGY_COLORLESS;
    if (side == B_SIDE_PLAYER)
    {
        ptr = StringCopy(line, TCG_TEXT_ENERGY_GENERATED);
    }
    else
    {
        TcgMessage_GetSideName(B_SIDE_OPPONENT, line);
        ptr = line + StringLength(line);
        ptr = StringCopy(ptr, COMPOUND_STRING(" generated a\n"));
    }
    ptr = StringCopy(ptr, sEnergyNames[energyType]);
    ptr = StringCopy(ptr, TCG_TEXT_ENERGY_GENERATED_SUFFIX);
    *ptr = EOS;
}

void TcgMessage_BuildPlayerPlace(u16 cardId, u8 slot, u8 *line)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *cardName = TcgCard_GetName(info);
    u8 *ptr = StringCopy(line, gSaveBlock2Ptr->playerName);

    (void)slot;
    ptr = StringCopy(ptr, COMPOUND_STRING(" placed\n"));
    ptr = StringCopy(ptr, (cardName != NULL) ? cardName : TCG_TEXT_A_CARD);
    ptr = StringCopy(ptr, COMPOUND_STRING(" on the bench!"));
    *ptr = EOS;
}
