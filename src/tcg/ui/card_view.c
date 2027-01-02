#include "global.h"
#include "tcg_card_view.h"
#include "tcg_challenges.h"
#include "tcg_energy_icons.h"
#include "tcg_message.h"
#include "menu.h"
#include "constants/characters.h"
#include "constants/moves.h"
#include "constants/rgb.h"
#include "move.h"
#include "palette.h"
#include "string_util.h"
#include "text.h"
#include "window.h"

static const u16 sTcgCardBgPalette[16] =
{
    [0] = RGB(0, 0, 0),
    [1] = RGB(31, 31, 31),
    [2] = RGB(6, 7, 6),
    [3] = RGB(22, 22, 22),
    [4] = RGB(27, 28, 28),
    [5] = RGB(25, 25, 25),
    [6] = RGB(7, 7, 7),
    [7] = RGB(31, 31, 31),
    [8] = RGB(6, 7, 11),
    [9] = RGB(16, 16, 16),
    [10] = RGB(31, 28, 8),
    [11] = RGB(20, 20, 20),
};

static const u16 sTcgCardBodyColors[NUM_ENERGY_TYPES] =
{
    [ENERGY_GRASS]     = RGB(12, 22, 13),
    [ENERGY_FIRE]      = RGB(24, 13, 10),
    [ENERGY_WATER]     = RGB(10, 11, 26),
    [ENERGY_LIGHTNING] = RGB(25, 21, 7),
    [ENERGY_PSYCHIC]   = RGB(18, 10, 25),
    [ENERGY_FIGHTING]  = RGB(22, 13, 7),
    [ENERGY_DARKNESS]  = RGB(9, 9, 15),
    [ENERGY_METAL]     = RGB(15, 17, 20),
    [ENERGY_COLORLESS] = RGB(21, 21, 21),
};

static const u8 sTcgCardCostTextColors[3] = {1, 3, 4};
static const u8 sTextWeakPlus20[] = _("+20");
static const u8 sEmptyDesc[] = _("");
static const u8 sTextCardTrainer[] = _("TRAINER");
static const u8 sTextCardSupporter[] = _("SUPPORTER");
static const u8 sTextCardItem[] = _("ITEM");

void TcgCardView_Init(struct TcgCardView *view, u16 cardId, u8 variant)
{
    if (view == NULL)
        return;
    view->config.variant = variant;
    view->state.cardId = cardId;
    view->state.flags = TCG_CARD_VIEW_FACE_UP;
    view->state.focusKind = 0;
    view->state.focusedAction = 0;
    view->state.focusedMove = 0;
    view->state.moveInfoRow = 0;
    view->state.enabledActionMask = 0;
    view->state.damage = 0;
    view->state.remainingHp = 0;
    view->state.specialCondition = 0;
}

void TcgCardView_SetCard(struct TcgCardView *view, u16 cardId)
{
    if (view == NULL)
        return;
    view->state.cardId = cardId;
}

void TcgCardView_SetVariant(struct TcgCardView *view, u8 variant)
{
    if (view == NULL)
        return;
    view->config.variant = variant;
}

void TcgCardView_SetState(struct TcgCardView *view, const struct TcgCardViewState *state)
{
    if (view == NULL || state == NULL)
        return;
    view->state = *state;
}

u8 TcgCardView_BuildRowsForInfo(const struct TcgCardInfo *info, struct TcgCardRowData *rows)
{
    u8 count = 0;
    u8 i;

    if (info == NULL || rows == NULL)
        return 0;
    if (TcgChallenges_GetCardPowerId(info) != 0 && count < 3)
    {
        const u8 *name = TcgChallenges_GetCardPowerName(info);

        rows[count].move = MOVE_HELPING_HAND;
        rows[count].name = (name != NULL && name[0] != EOS) ? name : TcgCard_GetName(info);
        rows[count].cost = NULL;
        rows[count].damage = 0;
        rows[count].isPower = TRUE;
        count++;
    }
    for (i = 0; i < 2 && count < 3; i++)
    {
        enum Move move = TcgChallenges_GetAttackMove(info, i);

        if (move == MOVE_NONE || move == MOVE_RETREAT)
            continue;
        rows[count].move = move;
        rows[count].name = TcgChallenges_GetAttackName(info, i);
        if (rows[count].name == NULL || rows[count].name[0] == EOS)
            rows[count].name = GetMoveName(move);
        rows[count].cost = TcgChallenges_GetAttackCost(info, i);
        rows[count].damage = TcgChallenges_GetAttackDamage(info, i);
        rows[count].isPower = FALSE;
        count++;
    }
    return count;
}

bool8 TcgCardView_HasWeakness(const struct TcgCardInfo *info)
{
    return info != NULL && !TcgCard_IsTrainerLike(info)
        && info->weaknessType < NUM_ENERGY_TYPES;
}

u8 TcgCardView_GetRetreatCost(const struct TcgCardInfo *info)
{
    if (info == NULL || TcgCard_IsTrainerLike(info) || info->retreatCost == 0)
        return 0;
    return (info->retreatCost > 2) ? 2 : info->retreatCost;
}

u8 TcgCardView_GetRowSlot(u8 rowCount, u8 rowIndex)
{
    return (rowCount == 1) ? 1 : rowIndex;
}

s16 TcgCardView_GetRowTextY(u8 rowCount, u8 rowIndex)
{
    u8 slot = TcgCardView_GetRowSlot(rowCount, rowIndex);
    s16 y = (slot == 0) ? 74 : (slot == 1) ? 90 : 106;

    if (rowCount == 2)
        y += 8;
    return y;
}

u8 TcgCardView_BuildRows(u16 cardId, struct TcgCardRowData *rows)
{
    return TcgCardView_BuildRowsForInfo(GetTcgCardInfo(cardId), rows);
}

const u8 *TcgCardView_GetRowDescription(u16 cardId, u8 rowIndex)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    struct TcgCardRowData rows[3];
    u8 count = TcgCardView_BuildRowsForInfo(info, rows);
    const struct TcgCardRowData *row;
    const u8 *desc = NULL;

    if (count == 0 || rowIndex >= count)
        return sEmptyDesc;
    row = &rows[rowIndex];
    if (row->isPower
     || (row->move == MOVE_HELPING_HAND && info != NULL
         && TcgChallenges_GetCardPowerId(info) != 0))
        desc = TcgChallenges_GetCardPowerDescription(info);
    else if (row->move == MOVE_RETREAT)
        desc = TCG_TEXT_RETREAT_DESCRIPTION;
    else
    {
        u8 slot = rowIndex;

        if (info != NULL && TcgChallenges_GetCardPowerId(info) != 0 && slot > 0)
            slot--;
        desc = TcgChallenges_GetAttackDescription(info, slot);
    }
    if (desc == NULL || desc[0] == EOS)
        desc = GetMoveDescription((enum Move)row->move);
    return (desc != NULL) ? desc : sEmptyDesc;
}

const u16 *TcgCardView_GetBasePalette(void)
{
    return sTcgCardBgPalette;
}

u16 TcgCardView_GetBodyColor(const struct TcgCardInfo *info)
{
    if (info != NULL && !TcgCard_IsTrainerLike(info) && info->energyType < NUM_ENERGY_TYPES)
        return sTcgCardBodyColors[info->energyType];
    return sTcgCardBodyColors[ENERGY_COLORLESS];
}

void TcgCardView_LoadPalettesForInfo(const struct TcgCardInfo *info)
{
    u16 pal[16];
    u16 energyPal[16];
    u16 body = TcgCardView_GetBodyColor(info);
    u8 i;

    for (i = 0; i < 16; i++)
        pal[i] = sTcgCardBgPalette[i];
    pal[3] = body;
    LoadPalette(pal, BG_PLTT_ID(10), PLTT_SIZE_4BPP);

    // Bank 8 holds the shared energy icon palette; index 1 is unused by the
    // icon frames and is repurposed as the card body fill for cost windows.
    for (i = 0; i < 16; i++)
        energyPal[i] = TcgEnergyIcons_GetPalette()[i];
    energyPal[1] = body;
    LoadPalette(energyPal, BG_PLTT_ID(TCG_ENERGY_ICON_PALETTE_BATTLE), PLTT_SIZE_4BPP);
}

void TcgCardView_LoadPalette(u16 cardId)
{
    TcgCardView_LoadPalettesForInfo(GetTcgCardInfo(cardId));
}

void TcgCardView_DrawHeaderInfo(u32 winId, const struct TcgCardInfo *info, const u8 *colors)
{
    u8 buf[20];
    u8 *ptr;

    if (TcgCard_IsTrainerLike(info))
    {
        StringCopy(buf, sTextCardTrainer);
    }
    else
    {
        ptr = StringCopy(buf, COMPOUND_STRING("HP "));
        if (info != NULL)
            ptr = ConvertIntToDecimalStringN(ptr, info->maxHp, STR_CONV_MODE_LEFT_ALIGN, 3);
        else
            ptr = StringCopy(ptr, COMPOUND_STRING("--"));
        *ptr = EOS;
    }
    AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW,
        106 - GetStringWidth(FONT_SMALL_NARROW, buf, 0), 7, 0, 0,
        colors, TEXT_SKIP_DRAW, buf);
}

void TcgCardView_DrawTrainerDescription(u32 winId, const struct TcgCardInfo *info, const u8 *colors)
{
    u8 desc[TCG_CARD_DESC_BUFFER_SIZE];

    if (!TcgCard_IsTrainerLike(info))
        return;
    if (TcgCard_GetDescriptionText(info, desc, sizeof(desc), FONT_SMALL_NARROW, 100) == NULL)
        return;
    // Match the first attack row's screen top (panel starts at y=8; the small
    // narrow glyphs add 4 px, so local y=80 lands on screen y=92).
    AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW, 6, 80, 0, 0,
        colors, TEXT_SKIP_DRAW, desc);
}

void TcgCardView_DrawBottomInfo(u32 winId, const struct TcgCardInfo *info, u16 cardId, const u8 *colors)
{
    u8 code[16];
    // Small energy icons/weakness +20 render at screen y 132..139. The small
    // narrow glyphs have a 4 px top offset inside the panel (which starts at
    // screen y 8), so panel-local y 120 lands their pixels on the same row.
    const s16 y = 120;

    if (TcgCard_IsTrainerLike(info))
    {
        const u8 *kind = (info != NULL && info->cardType == CARD_TYPE_TRAINER_SUPPORTER)
            ? sTextCardSupporter : sTextCardItem;

        AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW, 6, y, 0, 0,
            colors, TEXT_SKIP_DRAW, kind);
    }
    else if (TcgCardView_GetRetreatCost(info) > 0)
    {
        // The wider retreat window owns the card code too so it can sit right
        // next to the one- or two-icon cost layout.
        return;
    }
    TcgFormatCardCode(cardId, code);
    AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW,
        106 - GetStringWidth(FONT_SMALL_NARROW, code, 0), y, 0, 0,
        colors, TEXT_SKIP_DRAW, code);
}

void TcgCardView_DrawRetreatWindow(u32 winId, u8 retreat, u16 cardId)
{
    struct TcgAttackCost cost;
    struct TcgEnergyCostLayout layout;
    const u8 colors[3] = {1, 3, 4};
    u8 code[16];
    s16 codeRight = (retreat >= 2) ? 24 : 32;

    FillWindowPixelBuffer(winId, PIXEL_FILL(1));
    // 48 px-wide window covering the bottom-right corner of the card: normal
    // right border rows 0..12, then the rounded bottom-right corner rows 13..15.
    FillWindowPixelRect(winId, PIXEL_FILL(3), 47, 0, 1, 13);
    FillWindowPixelRect(winId, PIXEL_FILL(4), 46, 0, 1, 13);
    FillWindowPixelRect(winId, PIXEL_FILL(4), 45, 13, 2, 1);
    FillWindowPixelRect(winId, PIXEL_FILL(3), 47, 13, 1, 1);
    FillWindowPixelRect(winId, PIXEL_FILL(4), 0, 14, 46, 1);
    FillWindowPixelRect(winId, PIXEL_FILL(3), 46, 14, 2, 1);
    FillWindowPixelRect(winId, PIXEL_FILL(3), 0, 15, 47, 1);
    FillWindowPixelRect(winId, PIXEL_FILL(0), 47, 15, 1, 1);

    memset(&cost, 0, sizeof(cost));
    cost.energyCount[ENERGY_COLORLESS] = 1;
    if (TcgEnergyCost_BuildLayoutWithSize(&cost, FONT_SMALL, 32, TRUE, &layout))
    {
        if (retreat >= 2)
        {
            TcgEnergyCost_DrawToWindow(winId, &layout, 28, 0, colors);
            TcgEnergyCost_DrawToWindow(winId, &layout, 36, 0, colors);
        }
        else
        {
            TcgEnergyCost_DrawToWindow(winId, &layout, 36, 0, colors);
        }
    }

    TcgFormatCardCode(cardId, code);
    AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW,
        codeRight - GetStringWidth(FONT_SMALL_NARROW, code, 0), 0, 0, 0,
        colors, TEXT_SKIP_DRAW, code);
    PutWindowTilemap(winId);
    CopyWindowToVram(winId, COPYWIN_GFX);
}

static void TcgCardView_CopyNameRange(u8 *dst, const u8 *src, u32 start, u32 end)
{
    u32 i;

    for (i = start; i < end; i++)
        dst[i - start] = src[i];
    dst[end - start] = EOS;
}

bool8 TcgCardView_SplitCardName(const u8 *name, u8 *line1, u8 *line2, s16 maxWidth)
{
    u32 total = StringLength(name);
    u32 i, split = 0;
    s32 bestWorst = 0x7FFF;
    bool8 found = FALSE;
    bool8 skipSpace = FALSE;
    u8 pass;

    if (name == NULL || line1 == NULL || line2 == NULL)
        return FALSE;
    for (pass = 0; pass < 2 && !found; pass++)
    {
        for (i = 1; i < total; i++)
        {
            s32 width1, width2, worst;

            if (pass == 0 && name[i] != CHAR_SPACE)
                continue;
            if (pass == 1 && name[i] == CHAR_SPACE)
                continue;
            TcgCardView_CopyNameRange(line1, name, 0, i);
            TcgCardView_CopyNameRange(line2, name, i + (pass == 0 ? 1 : 0), total);
            if (line1[0] == EOS || line2[0] == EOS)
                continue;
            width1 = GetStringWidth(FONT_SMALL_NARROW, line1, 0);
            width2 = GetStringWidth(FONT_SMALL_NARROW, line2, 0);
            if (width1 > maxWidth || width2 > maxWidth)
                continue;
            worst = (width1 > width2) ? width1 : width2;
            if (!found || worst < bestWorst)
            {
                split = i;
                skipSpace = (pass == 0);
                bestWorst = worst;
                found = TRUE;
            }
        }
    }
    if (!found)
        return FALSE;
    TcgCardView_CopyNameRange(line1, name, 0, split);
    TcgCardView_CopyNameRange(line2, name, split + (skipSpace ? 1 : 0), total);
    return TRUE;
}

u8 TcgCardView_BuildMoveInfoLines(u16 cardId, u8 rowIndex, u8 *line1, u8 *line2)
{
    const u8 *desc = TcgCardView_GetRowDescription(cardId, rowIndex);
    u8 formatted[TCG_CARD_DESC_BUFFER_SIZE];
    u8 line = 0;
    u32 i, p1 = 0, p2 = 0;

    if (line1 == NULL || line2 == NULL)
        return 0;
    line1[0] = EOS;
    line2[0] = EOS;
    TcgFormatCardText(desc, formatted, sizeof(formatted), FONT_SMALL_NARROW, 232);
    for (i = 0; formatted[i] != EOS; i++)
    {
        u8 c = formatted[i];

        if (c == CHAR_NEWLINE)
        {
            if (line == 0)
            {
                line = 1;
                continue;
            }
            c = CHAR_SPACE;
        }
        if (line == 0 && p1 < TCG_CARD_DESC_BUFFER_SIZE - 1)
        {
            line1[p1++] = c;
            line1[p1] = EOS;
        }
        else if (line == 1 && p2 < TCG_CARD_DESC_BUFFER_SIZE - 1)
        {
            line2[p2++] = c;
            line2[p2] = EOS;
        }
    }
    return (line2[0] != EOS) ? 2 : 1;
}

u8 TcgCardView_CardCostWindowTiles(const struct TcgEnergyCostLayout *layout)
{
    u16 px = 6 + layout->width;
    u8 tiles = (px + 7) / 8;

    if (tiles < 2)
        tiles = 2;
    if (tiles > 5)
        tiles = 5;
    return tiles;
}

void TcgCardView_DrawCostWindow(u32 winId, const struct TcgCardRowData *row)
{
    struct TcgEnergyCostLayout layout;

    if (row->isPower)
    {
        gWindows[winId].window.width = 5;
        FillWindowPixelBuffer(winId, PIXEL_FILL(1));
        TcgAbilityIcon_DrawToWindow(winId, 6, 5);
    }
    else if (row->cost != NULL
          && TcgEnergyCost_BuildLayoutWithSize(row->cost, FONT_SMALL, 32, FALSE, &layout))
    {
        gWindows[winId].window.width = TcgCardView_CardCostWindowTiles(&layout);
        FillWindowPixelBuffer(winId, PIXEL_FILL(1));
        TcgEnergyCost_DrawToWindow(winId, &layout, 6, 2, sTcgCardCostTextColors);
    }
    else
    {
        ClearWindowTilemap(winId);
        return;
    }
    // Restore the card's left border columns (the window starts at x=64,
    // where the panel has its white outer edge at x=0 and dark ring at x=1).
    FillWindowPixelRect(winId, PIXEL_FILL(3), 0, 0, 1, 16);
    FillWindowPixelRect(winId, PIXEL_FILL(4), 1, 0, 1, 16);
    PutWindowTilemap(winId);
    CopyWindowToVram(winId, COPYWIN_GFX);
}

void TcgCardView_DrawSmallCostWindow(u32 winId, u8 energyType, u8 count, s16 x,
                                     bool8 showPlus20, bool8 isRetreat)
{
    struct TcgAttackCost cost;
    struct TcgEnergyCostLayout layout;

    if (energyType >= NUM_ENERGY_TYPES || count == 0)
    {
        ClearWindowTilemap(winId);
        return;
    }
    memset(&cost, 0, sizeof(cost));
    cost.energyCount[energyType] = count;
    FillWindowPixelBuffer(winId, PIXEL_FILL(1));
    if (isRetreat)
    {
        // Normal right border for rows 0..12, then the rounded bottom-right
        // corner of the card on rows 13..15.
        FillWindowPixelRect(winId, PIXEL_FILL(3), 23, 0, 1, 13);
        FillWindowPixelRect(winId, PIXEL_FILL(4), 22, 0, 1, 13);
        FillWindowPixelRect(winId, PIXEL_FILL(4), 21, 13, 2, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(3), 23, 13, 1, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(4), 0, 14, 22, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(3), 22, 14, 2, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(3), 0, 15, 23, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(0), 23, 15, 1, 1);
    }
    else
    {
        // Normal left border for rows 0..12, then the rounded bottom-left
        // corner of the card on rows 13..15.
        FillWindowPixelRect(winId, PIXEL_FILL(3), 0, 0, 1, 13);
        FillWindowPixelRect(winId, PIXEL_FILL(4), 1, 0, 1, 13);
        FillWindowPixelRect(winId, PIXEL_FILL(3), 0, 13, 1, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(4), 1, 13, 2, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(3), 0, 14, 2, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(4), 2, 14, 30, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(0), 0, 15, 1, 1);
        FillWindowPixelRect(winId, PIXEL_FILL(3), 1, 15, 31, 1);
    }
    if (count == 2)
    {
        // Retreat row shows both 8x8 symbols touching (no gap).
        cost.energyCount[energyType] = 1;
        if (TcgEnergyCost_BuildLayoutWithSize(&cost, FONT_SMALL, 32, TRUE, &layout))
        {
            TcgEnergyCost_DrawToWindow(winId, &layout, x, 0, sTcgCardCostTextColors);
            TcgEnergyCost_DrawToWindow(winId, &layout, x + 8, 0, sTcgCardCostTextColors);
        }
    }
    else if (TcgEnergyCost_BuildLayoutWithSize(&cost, FONT_SMALL, 32, TRUE, &layout))
        TcgEnergyCost_DrawToWindow(winId, &layout, x, 0, sTcgCardCostTextColors);
    if (showPlus20)
        AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW, 15, 0, 0, 0,
            sTcgCardCostTextColors, TEXT_SKIP_DRAW, sTextWeakPlus20);
    PutWindowTilemap(winId);
    CopyWindowToVram(winId, COPYWIN_GFX);
}
