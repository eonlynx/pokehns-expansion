#ifndef GUARD_TCG_ENERGY_ICONS_H
#define GUARD_TCG_ENERGY_ICONS_H

#include "global.h"
#include "tcg.h"

// BG palette banks reserved for the shared energy icon palette. Summary uses
// bank 9 (banks 0..8 are already owned by the summary screen/PP text), battle
// uses bank 8 (banks 0..6 hold textbox/environment/window text/cursor).
#define TCG_ENERGY_ICON_PALETTE_SUMMARY 9
#define TCG_ENERGY_ICON_PALETTE_BATTLE  8

#define TCG_ENERGY_COST_MAX_TOKENS (NUM_ENERGY_TYPES * 2)

#define TCG_ABILITY_ICON_WIDTH  32
#define TCG_ABILITY_ICON_HEIGHT 11

struct TcgEnergyCostToken
{
    u8 isCount;     // 0 = energy icon, 1 = xN count digit
    u8 energyType;  // enum TcgEnergyType for icon tokens
    u8 count;       // 1..9 for count tokens
};

struct TcgEnergyCostLayout
{
    struct TcgEnergyCostToken tokens[TCG_ENERGY_COST_MAX_TOKENS];
    u8 count;
    u8 small;
    u8 fontId;
    u16 width;
    u16 height;
};

void TcgEnergyIcons_LoadPalette(u8 paletteNum);
const u16 *TcgEnergyIcons_GetPalette(void);
const u8 *TcgEnergyIcons_GetGfx(void);
bool8 TcgEnergyCost_BuildLayout(const struct TcgAttackCost *cost, u8 fontId, u16 maxWidth,
                                struct TcgEnergyCostLayout *layout);
bool8 TcgEnergyCost_BuildLayoutWithSize(const struct TcgAttackCost *cost, u8 fontId, u16 maxWidth,
                                        bool8 forceSmall, struct TcgEnergyCostLayout *layout);
void TcgEnergyCost_DrawToWindow(u8 windowId, const struct TcgEnergyCostLayout *layout,
                                s16 x, s16 y, const u8 *textColors);
void TcgAbilityIcon_DrawToWindow(u8 windowId, s16 x, s16 y);

#endif // GUARD_TCG_ENERGY_ICONS_H
