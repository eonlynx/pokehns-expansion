#ifndef MON_MARKINGS_H
#define MON_MARKINGS_H

#define NUM_MON_MARKINGS 4

enum {
    QUICK_SWAP_SLOT_AVAILABLE = 0,
    QUICK_SWAP_SLOT_OCCUPIED,
    QUICK_SWAP_SLOT_CURRENT,
};

enum {
    QUICK_SWAP_INPUT_NONE = 0,
    QUICK_SWAP_INPUT_CANCEL,
    QUICK_SWAP_INPUT_OCCUPIED,
    QUICK_SWAP_INPUT_CURRENT,
    QUICK_SWAP_INPUT_AVAILABLE,
    QUICK_SWAP_INPUT_EMPTY,
    QUICK_SWAP_INPUT_SELECTED,
};

struct MonMarkingsMenu
{
    u16 baseTileTag;
    u16 basePaletteTag;
    u8 markings; // bit flags
    s8 cursorPos;
    bool8 markingsArray[NUM_MON_MARKINGS];
    u8 cursorBaseY;
    bool8 spriteSheetLoadRequired;
    struct Sprite *windowSprites[2]; // upper and lower halves of menu window
    struct Sprite *markingSprites[NUM_MON_MARKINGS];
    struct Sprite *cursorSprite;
    struct Sprite *textSprite;
    const u8 *frameTiles;
    const u16 *framePalette;
    u8 ALIGNED(2) windowSpriteTiles[0x1000];
    u8 unused[0x80];
    u8 tileLoadState;
    u8 quickSwapMode;
    u8 quickSwapStates[NUM_MON_MARKINGS];
    u8 quickSwapSelected;
    bool8 quickSwapAltPaletteLoaded;
    bool8 quickSwapUseGreenPalette;
    u8 quickSwapNormalPaletteSlot;
    u8 quickSwapAltPaletteSlot;
    u16 quickSwapAltPaletteTag;
};

void InitMonMarkingsMenu(struct MonMarkingsMenu *ptr);
void BufferMonMarkingsMenuTiles(void);
void CompactMonMarkingsMenuWindow(void);
void OpenMonMarkingsMenu(u8 markings, s16 x, s16 y);
void OpenTcgQuickSwapMenu(const u8 *states, u16 altPaletteTag, bool8 useGreenPalette, s16 x, s16 y);
void FreeMonMarkingsMenu(void);
bool8 HandleMonMarkingsMenuInput(void);
u8 HandleTcgQuickSwapMenuInput(u8 *selectedSlot, bool8 chooserMode);
struct Sprite *CreateMonMarkingAllCombosSprite(u16 tileTag, u16 paletteTag, const u16 *palette);
struct Sprite *CreateMonMarkingComboSprite(u16 tileTag, u16 paletteTag, const u16 *palette);
void UpdateMonMarkingTiles(u8 markings, void *dest);

#endif //MON_MARKINGS_H
