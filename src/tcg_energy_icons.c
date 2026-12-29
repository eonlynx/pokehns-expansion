#include "global.h"
#include "tcg_energy_icons.h"
#include "tcg.h"
#include "menu.h"
#include "palette.h"
#include "string_util.h"
#include "text.h"
#include "window.h"
#include "constants/characters.h"

// Combined energy icon sheet: 16px-wide vertical strip.
// - Frames 0..8: normal 10x11 icons padded into 16x16 tile frames (128 bytes
//   each, 1152 bytes total).
// - Frames 9..17: small 8x8 icons, one 8x8 tile at the start of each 16px-wide
//   row (64 bytes stride, 32 bytes of actual icon tile data).
// Frame order follows enum TcgEnergyType:
// GRASS, FIRE, WATER, LIGHTNING, PSYCHIC, FIGHTING, DARKNESS, METAL, COLORLESS.
#define TCG_ENERGY_ICON_NORMAL_FRAME_BYTES  0x80
#define TCG_ENERGY_ICON_NORMAL_SECTION_SIZE (NUM_ENERGY_TYPES * TCG_ENERGY_ICON_NORMAL_FRAME_BYTES)
#define TCG_ENERGY_ICON_SMALL_FRAME_STRIDE  0x40
#define TCG_ENERGY_ICON_NORMAL_SRC_WIDTH    16
#define TCG_ENERGY_ICON_NORMAL_SRC_HEIGHT   16
#define TCG_ENERGY_ICON_NORMAL_WIDTH        10
#define TCG_ENERGY_ICON_NORMAL_HEIGHT       11
#define TCG_ENERGY_ICON_SMALL_SRC_SIZE      8
#define TCG_ENERGY_ICON_SMALL_WIDTH         8
#define TCG_ENERGY_ICON_SMALL_HEIGHT        8
#define TCG_ENERGY_ICON_SPACING             1

// Wider special pseudo-energy badge used for Ability/Pokemon Power moves.
// Source PNG is 32x16 (4x2 tiles); only the top 32x11 rows hold the badge.
#define TCG_ABILITY_ICON_SRC_WIDTH          32
#define TCG_ABILITY_ICON_SRC_HEIGHT         16

static const u8 sTcgEnergyIconsGfx[] = INCBIN_U8("graphics/types/energy_icons.4bpp");
static const u16 sTcgEnergyIconsPal[] = INCBIN_U16("graphics/types/energy_icons.gbapal");
static const u8 sTcgAbilityIconGfx[] = INCBIN_U8("graphics/types/ability.4bpp");

void TcgEnergyIcons_LoadPalette(u8 paletteNum)
{
    LoadPalette(sTcgEnergyIconsPal, BG_PLTT_ID(paletteNum), PLTT_SIZE_4BPP);
}

const u16 *TcgEnergyIcons_GetPalette(void)
{
    return sTcgEnergyIconsPal;
}

const u8 *TcgEnergyIcons_GetGfx(void)
{
    return sTcgEnergyIconsGfx;
}

static u32 TcgEnergyCost_TokenWidth(const struct TcgEnergyCostToken *token, u8 fontId, bool8 small)
{
    if (token->isCount)
    {
        u8 digit[2];

        digit[0] = CHAR_0 + token->count;
        digit[1] = EOS;
        return GetStringWidth(fontId, digit, 0);
    }

    return small ? TCG_ENERGY_ICON_SMALL_WIDTH : TCG_ENERGY_ICON_NORMAL_WIDTH;
}

static bool8 BuildTcgEnergyCostLayoutInternal(const struct TcgAttackCost *cost, u8 fontId, bool8 small,
                                              struct TcgEnergyCostLayout *layout)
{
    u32 total = 0;
    u32 t;
    u32 width = 0;
    bool8 compact;

    layout->count = 0;
    layout->small = small;
    layout->fontId = fontId;
    layout->width = 0;
    layout->height = small ? TCG_ENERGY_ICON_SMALL_HEIGHT : TCG_ENERGY_ICON_NORMAL_HEIGHT;

    if (cost == NULL)
        return FALSE;

    for (t = 0; t < NUM_ENERGY_TYPES; t++)
        total += cost->energyCount[t];
    if (total == 0)
        return FALSE;

    // Up to two energy symbols are shown individually (2F -> two Fire icons).
    // Once three or more symbols would be needed, repeated types collapse into
    // a digit plus one icon (3F -> 3 + Fire; 1F+2C -> Fire + 2 + Colorless).
    compact = (total > 2);
    for (t = 0; t < NUM_ENERGY_TYPES && layout->count < TCG_ENERGY_COST_MAX_TOKENS; t++)
    {
        u32 n = cost->energyCount[t];
        u32 i;

        if (n == 0)
            continue;

        if (compact && n > 1)
        {
            if (n > 9)
                n = 9;
            layout->tokens[layout->count].isCount = TRUE;
            layout->tokens[layout->count].energyType = t;
            layout->tokens[layout->count].count = n;
            layout->count++;
            layout->tokens[layout->count].isCount = FALSE;
            layout->tokens[layout->count].energyType = t;
            layout->tokens[layout->count].count = 1;
            layout->count++;
        }
        else
        {
            if (n > TCG_ENERGY_COST_MAX_TOKENS - layout->count)
                n = TCG_ENERGY_COST_MAX_TOKENS - layout->count;
            for (i = 0; i < n; i++)
            {
                layout->tokens[layout->count].isCount = FALSE;
                layout->tokens[layout->count].energyType = t;
                layout->tokens[layout->count].count = 1;
                layout->count++;
            }
        }
    }

    for (t = 0; t < layout->count; t++)
    {
        width += TcgEnergyCost_TokenWidth(&layout->tokens[t], fontId, small);
        if (t + 1 < layout->count)
            width += TCG_ENERGY_ICON_SPACING;
    }
    layout->width = width;
    return TRUE;
}

bool8 TcgEnergyCost_BuildLayoutWithSize(const struct TcgAttackCost *cost, u8 fontId, u16 maxWidth,
                                        bool8 forceSmall, struct TcgEnergyCostLayout *layout)
{
    if (layout == NULL)
        return FALSE;
    if (BuildTcgEnergyCostLayoutInternal(cost, fontId, forceSmall, layout))
        return TRUE;
    return FALSE;
}

bool8 TcgEnergyCost_BuildLayout(const struct TcgAttackCost *cost, u8 fontId, u16 maxWidth,
                                struct TcgEnergyCostLayout *layout)
{
    if (layout == NULL)
        return FALSE;

    if (!BuildTcgEnergyCostLayoutInternal(cost, fontId, FALSE, layout))
        return FALSE;

    // Normal icons are the default; when a caller's available width is too
    // tight, rebuild the same cost with the small 8x8 icon set.
    if (maxWidth != 0 && layout->width > maxWidth)
        BuildTcgEnergyCostLayoutInternal(cost, fontId, TRUE, layout);
    return TRUE;
}

void TcgEnergyCost_DrawToWindow(u8 windowId, const struct TcgEnergyCostLayout *layout,
                                s16 x, s16 y, const u8 *textColors)
{
    s32 cursorX = x;
    s32 iconY = y + (layout->small ? 4 : 2);
    u32 i;

    for (i = 0; i < layout->count; i++)
    {
        const struct TcgEnergyCostToken *token = &layout->tokens[i];

        if (token->isCount)
        {
            u8 digit[2];

            digit[0] = CHAR_0 + token->count;
            digit[1] = EOS;
            AddTextPrinterParameterized4(windowId, layout->fontId, cursorX, y, 0, 0,
                                         textColors, TEXT_SKIP_DRAW, digit);
            cursorX += TcgEnergyCost_TokenWidth(token, layout->fontId, layout->small);
        }
        else
        {
            const u8 *frame = sTcgEnergyIconsGfx + (layout->small
                ? TCG_ENERGY_ICON_NORMAL_SECTION_SIZE + token->energyType * TCG_ENERGY_ICON_SMALL_FRAME_STRIDE
                : token->energyType * TCG_ENERGY_ICON_NORMAL_FRAME_BYTES);

            if (layout->small)
                BlitBitmapRectToWindow(windowId, frame, 0, 0,
                    TCG_ENERGY_ICON_SMALL_SRC_SIZE, TCG_ENERGY_ICON_SMALL_SRC_SIZE,
                    cursorX, iconY, TCG_ENERGY_ICON_SMALL_WIDTH, TCG_ENERGY_ICON_SMALL_HEIGHT);
            else
                BlitBitmapRectToWindow(windowId, frame, 0, 0,
                    TCG_ENERGY_ICON_NORMAL_SRC_WIDTH, TCG_ENERGY_ICON_NORMAL_SRC_HEIGHT,
                    cursorX, iconY, TCG_ENERGY_ICON_NORMAL_WIDTH, TCG_ENERGY_ICON_NORMAL_HEIGHT);

            cursorX += TcgEnergyCost_TokenWidth(token, layout->fontId, layout->small);
        }

        if (i + 1 < layout->count)
            cursorX += TCG_ENERGY_ICON_SPACING;
    }
}

void TcgAbilityIcon_DrawToWindow(u8 windowId, s16 x, s16 y)
{
    BlitBitmapRectToWindow(windowId, sTcgAbilityIconGfx, 0, 0,
        TCG_ABILITY_ICON_SRC_WIDTH, TCG_ABILITY_ICON_SRC_HEIGHT,
        x, y, TCG_ABILITY_ICON_WIDTH, TCG_ABILITY_ICON_HEIGHT);
}
