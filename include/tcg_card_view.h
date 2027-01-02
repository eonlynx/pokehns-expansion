#ifndef GUARD_TCG_CARD_VIEW_H
#define GUARD_TCG_CARD_VIEW_H

#include "global.h"
#include "tcg.h"
#include "tcg_energy_icons.h"

// Shared card presentation model and view state. Rendering helpers here are
// independent of battle/hand controllers; battle and the party-menu hand both
// consume the same row/description/palette/cost definitions.

struct TcgCardRowData
{
    u16 move;
    const u8 *name;
    const struct TcgAttackCost *cost;
    u8 damage;
    bool8 isPower;
};

enum TcgCardViewVariant
{
    TCG_CARD_VIEW_FULL,
    TCG_CARD_VIEW_COMPACT,
    TCG_CARD_VIEW_SLOT,
    TCG_CARD_VIEW_MINI,
    TCG_CARD_VIEW_BACK,
};

enum TcgCardViewFlag
{
    TCG_CARD_VIEW_FACE_UP        = 1u << 0,
    TCG_CARD_VIEW_HOVERED        = 1u << 1,
    TCG_CARD_VIEW_SELECTED       = 1u << 2,
    TCG_CARD_VIEW_TAPPED         = 1u << 3,
    TCG_CARD_VIEW_DAMAGED        = 1u << 4,
    TCG_CARD_VIEW_DISABLED       = 1u << 5,
    TCG_CARD_VIEW_DIM_BACKGROUND = 1u << 6,
    TCG_CARD_VIEW_SHOW_MOVE_INFO = 1u << 7,
};

struct TcgCardViewConfig
{
    u8 variant;
    s16 x;
    s16 y;
    u8 priority;
    u8 maxActions;
    u8 actionMode;
};

struct TcgCardViewAction
{
    const u8 *label;
    u8 id;
    bool8 enabled;
    bool8 selected;
};

struct TcgCardViewState
{
    u16 cardId;
    u8 flags;
    u8 focusKind;
    u8 focusedAction;
    u8 focusedMove;
    u8 moveInfoRow;
    u8 enabledActionMask;
    u16 damage;
    u16 remainingHp;
    u8 attachedEnergy[NUM_ENERGY_TYPES];
    u8 specialCondition;
};

struct TcgCardView
{
    struct TcgCardViewConfig config;
    struct TcgCardViewState state;
};

void TcgCardView_Init(struct TcgCardView *view, u16 cardId, u8 variant);
void TcgCardView_SetCard(struct TcgCardView *view, u16 cardId);
void TcgCardView_SetVariant(struct TcgCardView *view, u8 variant);
void TcgCardView_SetState(struct TcgCardView *view, const struct TcgCardViewState *state);

// Presentation model helpers shared by every card-view host.
bool8 TcgCardView_HasWeakness(const struct TcgCardInfo *info);
u8 TcgCardView_GetRetreatCost(const struct TcgCardInfo *info);
u8 TcgCardView_GetRowSlot(u8 rowCount, u8 rowIndex);
s16 TcgCardView_GetRowTextY(u8 rowCount, u8 rowIndex);
u8 TcgCardView_BuildRows(u16 cardId, struct TcgCardRowData *rows);
u8 TcgCardView_BuildRowsForInfo(const struct TcgCardInfo *info, struct TcgCardRowData *rows);
const u8 *TcgCardView_GetRowDescription(u16 cardId, u8 rowIndex);
const u16 *TcgCardView_GetBasePalette(void);
u16 TcgCardView_GetBodyColor(const struct TcgCardInfo *info);
void TcgCardView_LoadPalette(u16 cardId);
void TcgCardView_LoadPalettesForInfo(const struct TcgCardInfo *info);
bool8 TcgCardView_SplitCardName(const u8 *name, u8 *line1, u8 *line2, s16 maxWidth);
u8 TcgCardView_BuildMoveInfoLines(u16 cardId, u8 rowIndex, u8 *line1, u8 *line2);
u8 TcgCardView_CardCostWindowTiles(const struct TcgEnergyCostLayout *layout);
void TcgCardView_DrawCostWindow(u32 winId, const struct TcgCardRowData *row);
void TcgCardView_DrawSmallCostWindow(u32 winId, u8 energyType, u8 count, s16 x,
                                     bool8 showPlus20, bool8 isRetreat);
void TcgCardView_DrawHeaderInfo(u32 winId, const struct TcgCardInfo *info, const u8 *colors);
void TcgCardView_DrawTrainerDescription(u32 winId, const struct TcgCardInfo *info, const u8 *colors);
void TcgCardView_DrawBottomInfo(u32 winId, const struct TcgCardInfo *info, u16 cardId, const u8 *colors);
void TcgCardView_DrawRetreatWindow(u32 winId, u8 retreat, u16 cardId);

#endif // GUARD_TCG_CARD_VIEW_H
