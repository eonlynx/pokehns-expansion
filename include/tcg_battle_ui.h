#ifndef GUARD_TCG_BATTLE_UI_H
#define GUARD_TCG_BATTLE_UI_H

#include "global.h"
#include "constants/battle.h"

// TCG battle screen layout. The active battle scene keeps the classic
// 240x160 composition shifted down by 18 px, leaving two 30 px bands for the
// rival Bench (top) and the player's Bench (bottom).
#define TCG_BATTLE_UI_SHIFT_Y       18
#define TCG_BENCH_BAND_H            30
#define TCG_BATTLE_SCENE_TOP        TCG_BENCH_BAND_H
#define TCG_BATTLE_SCENE_BOTTOM     (DISPLAY_HEIGHT - TCG_BENCH_BAND_H)

// Shared board geometry (panel sprite is 64x32; the visible card panel uses
// rows 4..29 of that cell).
#define TCG_UI_SLOT_W               64
#define TCG_UI_SLOT_H               32
#define TCG_UI_TOP_SLOT_Y           15
#define TCG_UI_BOTTOM_SLOT_Y        145
// Shared card-viewer raise transition (battle card view and TCG HAND card
// view use the same state machine, animation curve, VBlank scroll commit and
// deferred BG0 tilemap flush so fixes apply to both card viewers).
#define TCG_CARD_RAISE_PX      8
#define TCG_CARD_RAISE_FRAMES  8

struct TcgCardRaiseState
{
    bool8 up;
    bool8 animating;
    s16 anim;
    s16 from;
    s16 to;
    u8 frame;
    bool8 committedUp;
    bool8 commitPending;
    bool8 tilemapPending;
    s16 committedAnim;
};

void TcgCardRaise_Reset(struct TcgCardRaiseState *state);
void TcgCardRaise_Begin(struct TcgCardRaiseState *state, bool8 up);
bool8 TcgCardRaise_Tick(struct TcgCardRaiseState *state);
s16 TcgCardRaise_ResolveVOFS(struct TcgCardRaiseState *state, s16 baseVofs);
void TcgCardRaise_QueueTilemapCommit(struct TcgCardRaiseState *state);
bool8 TcgCardRaise_FlushTilemap(struct TcgCardRaiseState *state);

// Wild battle quick-ball menu sits flush at the far left of the top band,
// aligned vertically with the rival's BAG/RUN slots. Its 64x32 sprite is
// anchored at TCG_UI_BALL_MENU_SPRITE_X (the card occupies x=0..50) and the
// finger target sits at the card centre.
#define TCG_UI_BALL_MENU_X          25
#define TCG_UI_BALL_MENU_SPRITE_X   32

enum TcgBattleUiTargetKind
{
    TCG_UI_TARGET_NONE,
    TCG_UI_TARGET_FIELD,
    TCG_UI_TARGET_HAND,
    TCG_UI_TARGET_END_TURN,
    TCG_UI_TARGET_BALL_MENU,
};

struct TcgBattleUiTarget
{
    u8 kind;
    u8 side;
    u8 slot;
};

// Card viewer actions.
enum
{
    TCG_CARD_ACTION_PLAY = 0,
    TCG_CARD_ACTION_ATTACH,
    TCG_CARD_ACTION_RETREAT,
    TCG_CARD_ACTION_COUNT,
};

bool32 TcgBattleUi_IsShiftedBattle(void);
void TcgBattleUi_Reset(void);
void TcgBattleUi_ResetForMenu(void);
void TcgBattleUi_PreloadBattleStart(void);
void TcgBattleUi_OpenBoard(void);
void TcgBattleUi_CloseBoard(void);
bool32 TcgBattleUi_IsBoardActive(void);
void TcgBattleUi_MarkBagMenuOpened(void);
bool32 TcgBattleUi_ShouldShowBoardAfterMenu(void);
void TcgBattleUi_Refresh(void);
void TcgBattleUi_MoveFocus(u8 direction);
bool32 TcgBattleUi_MoveFocusToEndTurn(void);
bool32 TcgBattleUi_IsBallMenuAvailable(void);
void TcgBattleUi_SetBallMenuArrows(bool8 show);
void TcgBattleUi_BounceBallMenuIcon(void);
struct TcgBattleUiTarget TcgBattleUi_GetFocus(void);
void TcgBattleUi_SetFocus(u8 kind, u8 side, u8 slot);
s16 TcgBattleUi_GetBenchSlotCenterX(u8 side, u8 slot);
s16 TcgBattleUi_GetBenchSlotCenterY(u8 side);

// Card viewer / action menu. The viewer is owned by this module for drawing
// and cursor navigation; the battle controller owns the game rules.
void TcgBattleUi_OpenCard(u8 side, u8 slot);
void TcgBattleUi_OpenCardImmediate(u8 side, u8 slot);
void TcgBattleUi_PrepareCardViewAfterMenu(void);
bool32 TcgBattleUi_ResumeCardView(void);
void TcgBattleUi_FlushCardTilemap(void);
void TcgBattleUi_CloseCard(void);
void TcgBattleUi_CloseCardAnimated(void);
bool32 TcgBattleUi_IsCardOpen(void);
bool32 TcgBattleUi_IsCardClosing(void);
void TcgBattleUi_FlushCardDraw(void);
void TcgBattleUi_SetCardActions(u8 count, bool8 allowRetreat);
void TcgBattleUi_SetCardActionEnabled(u8 action, bool8 enabled);
bool32 TcgBattleUi_IsCardActionEnabled(u8 action);
void TcgBattleUi_MoveCardFocus(u8 direction);
u8 TcgBattleUi_GetCardFocusKind(void);
u8 TcgBattleUi_GetCardAction(void);
u8 TcgBattleUi_GetCardActionCount(void);
u8 TcgBattleUi_GetCardMove(void);
u8 TcgBattleUi_GetCardMoveCount(void);
void TcgBattleUi_SetCardMoveMode(bool8 moveMode);
bool32 TcgBattleUi_IsCardMoveMode(void);
bool32 TcgBattleUi_IsCardMoveInfoOpen(void);
bool32 TcgBattleUi_IsCardRaiseAnimating(void);
void TcgBattleUi_ToggleCardMoveInfo(void);
void TcgBattleUi_CloseCardMoveInfo(void);
void TcgBattleUi_CloseCardMoveInfoImmediate(void);
u8 TcgBattleUi_GetCardViewSide(void);
u8 TcgBattleUi_GetCardViewSlot(void);
bool32 TcgBattleUi_IsBenchPatternActive(void);
u16 TcgBattleUi_GetBenchPatternHofs(void);
u16 TcgBattleUi_GetBenchPatternVofs(void);
void TcgBattleUi_LoadCardPalette(void);
void TcgBattleUi_RestoreCardViewerPalettes(void);
void TcgBattleUi_ReapplyCardDimToPalette(u32 paletteOffset, u32 size);
void TcgBattleUi_ActivateBattleBackdropForIntro(void);
void TcgBattleUi_RevealGeneratedEnergy(u8 side);
void TcgBattleUi_ResetGeneratedEnergyIcon(u8 side);
void TcgBattleUi_UpdateBlend(void);
void TcgBattleUi_ActivateBattleBackdrop(void);
bool32 TcgBattleUi_IsBattleBackdropActive(void);
bool32 TcgBattleUi_IsClassicCaptureEpilogue(void);
void TcgBattleUi_BeginClassicCaptureEpilogue(void);
void TcgBattleUi_ConfigureMessageWindow(const u8 *text);
void TcgBattleUi_ClearMessageWindow(void);
void TcgBattleUi_HoldMessageWindow(void);
void TcgBattleUi_FlushPendingMessageClear(void);
void TcgBattleUi_TickMessageWindow(void);
bool32 TcgBattleUi_MessageUnderlayNeedsBottomClip(void);
u8 TcgBattleUi_GetMessageTextX(void);
s16 TcgBattleUi_GetCardSlideVOFS(void);
bool32 TcgBattleUi_GetMessageBoxRect(s16 *left, s16 *top, s16 *right, s16 *bottom);
void TcgBattleUi_DrawYesNoChoice(void);
void TcgBattleUi_SetYesNoCursor(u8 cursorPosition);
void TcgBattleUi_ClearYesNoWindow(void);
void TcgBattleUi_ShowSelectionCursor(u8 side, u8 slot);
void TcgBattleUi_HideSelectionCursor(void);

// Shared card-view data helpers so the party-menu hand card viewer and the
// battle card viewer render the same rows/descriptions/palette decisions.
struct TcgCardRowData
{
    u16 move;
    const u8 *name;
    const struct TcgAttackCost *cost;
    u8 damage;
    bool8 isPower;
};

u8 TcgBattleUi_BuildCardRowsForCard(u16 cardId, struct TcgCardRowData *rows);
const u8 *TcgBattleUi_GetCardRowDescriptionForCard(u16 cardId, u8 rowIndex);
void TcgBattleUi_LoadCardViewerPaletteForCard(u16 cardId);

// Card viewer window ids (TCG-only reuse of unused battle windows).
#define TCG_WIN_CARD_PANEL    B_WIN_LEVEL_UP_BOX
#define TCG_WIN_CARD_COST_1   B_WIN_PP
#define TCG_WIN_CARD_COST_2   B_WIN_DUMMY
#define TCG_WIN_CARD_COST_3   B_WIN_PP_REMAINING
#define TCG_WIN_CARD_WEAK     B_WIN_MOVE_TYPE
#define TCG_WIN_CARD_RETREAT  B_WIN_VS_OPPONENT
#define TCG_WIN_CARD_ACTION_1 B_WIN_VS_MULTI_PLAYER_1
#define TCG_WIN_CARD_ACTION_2 B_WIN_VS_MULTI_PLAYER_2
#define TCG_WIN_CARD_ACTION_3 B_WIN_VS_MULTI_PLAYER_3
#define TCG_WIN_CARD_HINT     B_WIN_VS_MULTI_PLAYER_4

#endif // GUARD_TCG_BATTLE_UI_H
