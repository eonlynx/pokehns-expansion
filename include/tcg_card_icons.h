#ifndef GUARD_TCG_CARD_ICONS_H
#define GUARD_TCG_CARD_ICONS_H

#include "global.h"
#include "constants/items.h"

// Trainer item art is 24x24 and is copied into the top-left of a 32x32 icon
// slot. Shift it right/down when it has to line up with full 32x32 Pokémon
// icons in the same grid.
#define TCG_ITEM_ICON_OFFSET_X 4
#define TCG_ITEM_ICON_OFFSET_Y 4

// The party hand needs an extra vertical nudge to sit centered in its box.
#define TCG_HAND_ITEM_ICON_EXTRA_Y 2

// Two resident 15-color palettes cover the 50 TCG-mode Trainer/Supporter item
// icons in the deck PC without exhausting the 16 OBJ palette slots.
#define TCG_ITEM_ATLAS_COUNT 2

void TcgCardIcon_Reset(void);
void TcgCardIcon_FreeSharedItemPalette(void);
u8 TcgCardIcon_GetSharedItemPalette(void);
void TcgCardIcon_RemapItemIconToSharedPalette(enum Item itemId, u8 *tiles);
const u16 *TcgCardIcon_GetSharedItemPaletteColors(void);
void TcgCardIcon_FreeItemAtlasPalettes(void);
void TcgCardIcon_BuildDeckItemAtlases(const u16 *cardIds, u8 count);
u8 TcgCardIcon_GetItemAtlasIndex(u16 cardId);
u8 TcgCardIcon_GetItemAtlasPalette(u8 atlas);
const u16 *TcgCardIcon_GetItemAtlasPaletteColors(u8 atlas);
void TcgCardIcon_RemapItemIconToAtlasPalette(enum Item itemId, u8 *tiles, u8 atlas);
u8 TcgCardIcon_CreateSprite(u16 cardId, s16 x, s16 y, u8 priority);
u8 TcgCardIcon_CreateCardArtSprite(u16 cardId, s16 x, s16 y, u8 priority);
void TcgCardIcon_DestroyCardArtSprite(u8 spriteId, bool8 isFrontPic);
u8 TcgCardIcon_CreateHandSprite(u16 cardId, s16 x, s16 y, u8 priority);
void TcgCardIcon_FreeHandItemPalettes(void);
void TcgCardIcon_DestroySprite(u8 spriteId);

#endif // GUARD_TCG_CARD_ICONS_H
