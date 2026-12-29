#include "global.h"
#include "tcg_battle_ui.h"
#include "tcg.h"
#include "tcg_energy_icons.h"
#include "battle.h"
#include "battle_interface.h"
#include "sprite.h"
#include "palette.h"
#include "window.h"
#include "text.h"
#include "task.h"
#include "string_util.h"
#include "pokemon.h"
#include "constants/battle.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define TAG_TCG_UI_SLOT          0xD8A0
#define TAG_TCG_UI_HAND          0xD8A1
#define TAG_TCG_UI_END_TURN      0xD8A2
#define TAG_TCG_UI_FINGER        0xD8A3
#define TAG_TCG_UI_PAL           0xD8A4
#define TAG_TCG_UI_FINGER_PAL    0xD8A5
#define TAG_TCG_UI_ENERGY_TILE(side) (0xD8B0 + (side))
#define TAG_TCG_UI_ENERGY_PAL    0xD8B2

#define TCG_UI_HAND_X            15
#define TCG_UI_HAND_Y            145
#define TCG_UI_END_TURN_X        222
#define TCG_UI_END_TURN_Y        15

#define TCG_UI_ENERGY_OPP_X      12
#define TCG_UI_ENERGY_OPP_Y      74
#define TCG_UI_ENERGY_PLAYER_X   228
#define TCG_UI_ENERGY_PLAYER_Y   124

static const u8 sTcgUiSlotGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_slot_top.4bpp");
static const u8 sTcgUiHandGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_hand.4bpp");
static const u8 sTcgUiEndTurnGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_end_turn.4bpp");
static const u8 sTcgUiPillGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_action_pill.4bpp");
static const u8 sTcgUiFingerGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_finger.4bpp");
static const u16 sTcgUiFingerPal[] = INCBIN_U16("graphics/battle_interface/tcg/tcg_finger.gbapal");

// Shared palette for the generated UI assets (must match the PNG palette order).
static const u16 sTcgUiPalette[16] =
{
    [0] = RGB(0, 0, 0),
    [1] = RGB(31, 31, 31),
    [2] = RGB(3, 3, 5),
    [3] = RGB(7, 8, 11),
    [4] = RGB(28, 28, 29),
    [5] = RGB(31, 31, 29),
};

static const struct OamData sTcgUiSlotOam =
{
    .shape = SPRITE_SHAPE(64x32),
    .size = SPRITE_SIZE(64x32),
    .priority = 2,
};

static const struct OamData sTcgUiButtonOam =
{
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = 1,
};

static const struct OamData sTcgUiFingerOam =
{
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 0,
};

static const struct OamData sTcgUiEnergyOam =
{
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = 1,
};

static const struct SpriteTemplate sTcgUiSlotTemplate =
{
    .tileTag = TAG_TCG_UI_SLOT,
    .paletteTag = TAG_TCG_UI_PAL,
    .oam = &sTcgUiSlotOam,
    .anims = NULL,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sTcgUiHandTemplate =
{
    .tileTag = TAG_TCG_UI_HAND,
    .paletteTag = TAG_TCG_UI_PAL,
    .oam = &sTcgUiButtonOam,
    .anims = NULL,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sTcgUiEndTurnTemplate =
{
    .tileTag = TAG_TCG_UI_END_TURN,
    .paletteTag = TAG_TCG_UI_PAL,
    .oam = &sTcgUiButtonOam,
    .anims = NULL,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const union AnimCmd sTcgUiFingerAnim[] =
{
    ANIMCMD_FRAME(0, 30, FALSE, FALSE),
    ANIMCMD_FRAME(16, 30, FALSE, FALSE),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sTcgUiFingerAnims[] =
{
    sTcgUiFingerAnim,
};

static void SpriteCB_TcgUiFinger(struct Sprite *sprite);
static const struct SpriteTemplate sTcgUiFingerTemplate =
{
    .tileTag = TAG_TCG_UI_FINGER,
    .paletteTag = TAG_TCG_UI_FINGER_PAL,
    .oam = &sTcgUiFingerOam,
    .anims = sTcgUiFingerAnims,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_TcgUiFinger,
};

static const u8 sTcgUiEnergyBlankGfx[4 * 32] = {0};

static EWRAM_DATA struct
{
    u8 slotSprites[6];
    u8 handSprite;
    u8 endTurnSprite;
    u8 fingerSprite;
    u8 energySprites[2];
    u8 energyType[2];
    u8 focusKind;
    u8 focusSide;
    u8 focusSlot;
    bool8 initialized;
    bool8 boardActive;
    bool8 visible;
    bool8 cardOpen;
    bool8 cardMoveMode;
    u8 cardSide;
    u8 cardSlot;
    u8 cardActionCount;
    u8 cardFocusKind; // 0 action, 1 move
    u8 cardAction;
    u8 cardMove;
    s16 fingerX;
    s16 fingerY;
    s16 fingerTargetX;
    s16 fingerTargetY;
} sTcgUi;

static EWRAM_DATA bool8 sTcgUiStateReady;

static void TcgUi_EnsureState(void)
{
    u8 i;

    if (sTcgUiStateReady)
        return;
    for (i = 0; i < 6; i++)
        sTcgUi.slotSprites[i] = MAX_SPRITES;
    sTcgUi.handSprite = MAX_SPRITES;
    sTcgUi.endTurnSprite = MAX_SPRITES;
    sTcgUi.fingerSprite = MAX_SPRITES;
    sTcgUi.energySprites[0] = MAX_SPRITES;
    sTcgUi.energySprites[1] = MAX_SPRITES;
    sTcgUi.energyType[0] = 0xFF;
    sTcgUi.energyType[1] = 0xFF;
    sTcgUiStateReady = TRUE;
}

static bool32 TcgUi_LoadSheet(u16 tag, const void *data, u16 size)
{
    struct SpriteSheet sheet;

    if (GetSpriteTileStartByTag(tag) != TAG_NONE)
        return TRUE;
    sheet.data = data;
    sheet.size = size;
    sheet.tag = tag;
    LoadSpriteSheet(&sheet);
    return GetSpriteTileStartByTag(tag) != TAG_NONE;
}

static bool32 TcgUi_LoadSharedResources(void)
{
    struct SpritePalette palette;

    if (IndexOfSpritePaletteTag(TAG_TCG_UI_PAL) == 0xFF)
    {
        palette.data = sTcgUiPalette;
        palette.tag = TAG_TCG_UI_PAL;
        if (LoadSpritePalette(&palette) == 0xFF)
            return FALSE;
    }
    if (!TcgUi_LoadSheet(TAG_TCG_UI_SLOT, sTcgUiSlotGfx, sizeof(sTcgUiSlotGfx)))
        return FALSE;
    if (!TcgUi_LoadSheet(TAG_TCG_UI_HAND, sTcgUiHandGfx, sizeof(sTcgUiHandGfx)))
        return FALSE;
    if (!TcgUi_LoadSheet(TAG_TCG_UI_END_TURN, sTcgUiEndTurnGfx, sizeof(sTcgUiEndTurnGfx)))
        return FALSE;
    if (IndexOfSpritePaletteTag(TAG_TCG_UI_FINGER_PAL) == 0xFF)
    {
        palette.data = sTcgUiFingerPal;
        palette.tag = TAG_TCG_UI_FINGER_PAL;
        if (LoadSpritePalette(&palette) == 0xFF)
            return FALSE;
    }
    if (IndexOfSpritePaletteTag(TAG_TCG_UI_ENERGY_PAL) == 0xFF)
    {
        palette.data = TcgEnergyIcons_GetPalette();
        palette.tag = TAG_TCG_UI_ENERGY_PAL;
        if (LoadSpritePalette(&palette) == 0xFF)
            return FALSE;
    }
    return TRUE;
}

static void TcgUi_DestroySprite(u8 *spriteId)
{
    if (*spriteId < MAX_SPRITES && gSprites[*spriteId].inUse)
        DestroySprite(&gSprites[*spriteId]);
    *spriteId = MAX_SPRITES;
}

static void TcgUi_FreeResources(void)
{
    u8 i;

    for (i = 0; i < 6; i++)
        TcgUi_DestroySprite(&sTcgUi.slotSprites[i]);
    TcgUi_DestroySprite(&sTcgUi.handSprite);
    TcgUi_DestroySprite(&sTcgUi.endTurnSprite);
    TcgUi_DestroySprite(&sTcgUi.fingerSprite);
    for (i = 0; i < 2; i++)
        TcgUi_DestroySprite(&sTcgUi.energySprites[i]);
    FreeSpriteTilesByTag(TAG_TCG_UI_SLOT);
    FreeSpriteTilesByTag(TAG_TCG_UI_HAND);
    FreeSpriteTilesByTag(TAG_TCG_UI_END_TURN);
    FreeSpriteTilesByTag(TAG_TCG_UI_FINGER);
    FreeSpriteTilesByTag(TAG_TCG_UI_ENERGY_TILE(0));
    FreeSpriteTilesByTag(TAG_TCG_UI_ENERGY_TILE(1));
    FreeSpritePaletteByTag(TAG_TCG_UI_PAL);
    FreeSpritePaletteByTag(TAG_TCG_UI_FINGER_PAL);
    FreeSpritePaletteByTag(TAG_TCG_UI_ENERGY_PAL);
    sTcgUi.initialized = FALSE;
    sTcgUi.visible = FALSE;
    sTcgUi.boardActive = FALSE;
}

static void TcgUi_EnsureSprites(void)
{
    u8 i;

    TcgUi_EnsureState();
    if (!TcgUi_LoadSharedResources())
        return;

    for (i = 0; i < 6; i++)
    {
        if (sTcgUi.slotSprites[i] >= MAX_SPRITES || !gSprites[sTcgUi.slotSprites[i]].inUse)
        {
            u8 id = CreateSprite(&sTcgUiSlotTemplate, 0, 0, 2);
            if (id < MAX_SPRITES)
            {
                gSprites[id].invisible = TRUE;
                gSprites[id].oam.priority = 2;
                gSprites[id].subpriority = 3;
            }
            sTcgUi.slotSprites[i] = id;
        }
    }
    if (sTcgUi.handSprite >= MAX_SPRITES || !gSprites[sTcgUi.handSprite].inUse)
    {
        sTcgUi.handSprite = CreateSprite(&sTcgUiHandTemplate, TCG_UI_HAND_X, TCG_UI_HAND_Y, 1);
        if (sTcgUi.handSprite < MAX_SPRITES)
            gSprites[sTcgUi.handSprite].invisible = TRUE;
    }
    if (sTcgUi.endTurnSprite >= MAX_SPRITES || !gSprites[sTcgUi.endTurnSprite].inUse)
    {
        sTcgUi.endTurnSprite = CreateSprite(&sTcgUiEndTurnTemplate, TCG_UI_END_TURN_X, TCG_UI_END_TURN_Y, 1);
        if (sTcgUi.endTurnSprite < MAX_SPRITES)
            gSprites[sTcgUi.endTurnSprite].invisible = TRUE;
    }
    for (i = 0; i < 2; i++)
    {
        u16 tag = TAG_TCG_UI_ENERGY_TILE(i);
        if (sTcgUi.energySprites[i] >= MAX_SPRITES || !gSprites[sTcgUi.energySprites[i]].inUse)
        {
            struct SpriteTemplate tpl;

            if (!TcgUi_LoadSheet(tag, sTcgUiEnergyBlankGfx, sizeof(sTcgUiEnergyBlankGfx)))
                continue;
            tpl.tileTag = tag;
            tpl.paletteTag = TAG_TCG_UI_ENERGY_PAL;
            tpl.oam = &sTcgUiEnergyOam;
            tpl.anims = NULL;
            tpl.images = NULL;
            tpl.affineAnims = gDummySpriteAffineAnimTable;
            tpl.callback = SpriteCallbackDummy;
            sTcgUi.energySprites[i] = CreateSprite(&tpl, 0, 0, 1);
            if (sTcgUi.energySprites[i] < MAX_SPRITES)
                gSprites[sTcgUi.energySprites[i]].invisible = TRUE;
            sTcgUi.energyType[i] = 0xFF;
        }
    }
    if (sTcgUi.fingerSprite >= MAX_SPRITES || !gSprites[sTcgUi.fingerSprite].inUse)
    {
        sTcgUi.fingerSprite = CreateSprite(&sTcgUiFingerTemplate, 120, 80, 0);
        if (sTcgUi.fingerSprite < MAX_SPRITES)
        {
            gSprites[sTcgUi.fingerSprite].invisible = TRUE;
            StartSpriteAnim(&gSprites[sTcgUi.fingerSprite], 0);
            gSprites[sTcgUi.fingerSprite].oam.priority = 0;
        }
    }
    sTcgUi.initialized = TRUE;
}

static void TcgUi_SetFingerTarget(s16 x, s16 y, bool8 snap)
{
    sTcgUi.fingerTargetX = x;
    sTcgUi.fingerTargetY = y;
    if (snap)
    {
        sTcgUi.fingerX = x;
        sTcgUi.fingerY = y;
    }
    if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
    {
        gSprites[sTcgUi.fingerSprite].x = sTcgUi.fingerX;
        gSprites[sTcgUi.fingerSprite].y = sTcgUi.fingerY;
        gSprites[sTcgUi.fingerSprite].invisible = !sTcgUi.boardActive && !sTcgUi.cardOpen;
    }
}

static void SpriteCB_TcgUiFinger(struct Sprite *sprite)
{
    if (sTcgUi.fingerX < sTcgUi.fingerTargetX)
        sTcgUi.fingerX = (sTcgUi.fingerX + sTcgUi.fingerTargetX + 2) / 2;
    else if (sTcgUi.fingerX > sTcgUi.fingerTargetX)
        sTcgUi.fingerX = (sTcgUi.fingerX + sTcgUi.fingerTargetX) / 2;
    if (sTcgUi.fingerY < sTcgUi.fingerTargetY)
        sTcgUi.fingerY = (sTcgUi.fingerY + sTcgUi.fingerTargetY + 2) / 2;
    else if (sTcgUi.fingerY > sTcgUi.fingerTargetY)
        sTcgUi.fingerY = (sTcgUi.fingerY + sTcgUi.fingerTargetY) / 2;
    sprite->x = sTcgUi.fingerX;
    sprite->y = sTcgUi.fingerY;
}

bool32 TcgBattleUi_IsShiftedBattle(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TCG) != 0;
}

static bool8 TcgUi_SideIsPlayer(u8 side)
{
    return side == B_SIDE_PLAYER;
}

s16 TcgBattleUi_GetBenchSlotCenterY(u8 side)
{
    return TcgUi_SideIsPlayer(side) ? TCG_UI_BOTTOM_SLOT_Y : TCG_UI_TOP_SLOT_Y;
}

s16 TcgBattleUi_GetBenchSlotCenterX(u8 side, u8 slot)
{
    if (slot < 1 || slot > 3)
        return 120;
    if (TcgUi_SideIsPlayer(side))
    {
        static const s16 sBottom[3] = {65, 134, 203};
        return sBottom[slot - 1];
    }
    if (Tcg_IsWildBattle())
    {
        static const s16 sWild[2] = {70, 140};
        if (slot <= 2)
            return sWild[slot - 1];
        return 205;
    }
    else
    {
        static const s16 sTop[3] = {38, 105, 172};
        return sTop[slot - 1];
    }
}

static bool8 TcgUi_SlotHasPokemon(u8 side, u8 slot)
{
    enum BattleTrainer trainer = (side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
    struct Pokemon *mon;

    if (slot >= PARTY_SIZE)
        return FALSE;
    if (side == B_SIDE_OPPONENT && !gTcgBattleState.opponentActiveRevealed)
        return FALSE;
    if (side == B_SIDE_OPPONENT && Tcg_IsWildBattle() && slot >= 1)
        return TRUE; // Berry Pouch / Escape Rope shortcuts
    mon = &gParties[trainer][slot];
    return GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE
        && GetMonData(mon, MON_DATA_HP) > 0;
}

static bool8 TcgUi_IsTargetFocusable(u8 kind, u8 side, u8 slot)
{
    if (kind == TCG_UI_TARGET_HAND || kind == TCG_UI_TARGET_END_TURN)
        return TRUE;
    if (kind != TCG_UI_TARGET_FIELD)
        return FALSE;
    if (side >= NUM_BATTLE_SIDES || slot > 3)
        return FALSE;
    if (side == B_SIDE_PLAYER)
    {
        // The active slot is always focusable even when empty/not placed yet so
        // the player can receive the existing "No Active" message.
        if (slot == 0)
            return (gTcgBattleState.phase != TCG_PHASE_INTRO)
                || gTcgBattleState.opponentActiveRevealed
                || gTcgBattleState.opponentOpeningTurnActive;
        return TcgUi_SlotHasPokemon(side, slot);
    }
    if (slot == 0)
        return TcgUi_SlotHasPokemon(side, 0);
    if (Tcg_IsWildBattle())
        return slot <= 2 && TcgUi_SlotHasPokemon(side, slot);
    return TcgUi_SlotHasPokemon(side, slot);
}

static void TcgUi_TargetPosition(u8 kind, u8 side, u8 slot, s16 *x, s16 *y)
{
    if (kind == TCG_UI_TARGET_HAND)
    {
        *x = TCG_UI_HAND_X;
        *y = TCG_UI_HAND_Y;
    }
    else if (kind == TCG_UI_TARGET_END_TURN)
    {
        *x = TCG_UI_END_TURN_X;
        *y = TCG_UI_END_TURN_Y;
    }
    else if (slot == 0)
    {
        if (side == B_SIDE_PLAYER)
        {
            *x = 176;
            *y = 110;
        }
        else
        {
            *x = 64;
            *y = 52;
        }
    }
    else
    {
        *x = TcgBattleUi_GetBenchSlotCenterX(side, slot);
        *y = TcgBattleUi_GetBenchSlotCenterY(side);
    }
}

static void TcgUi_UpdateFocusFinger(bool8 snap)
{
    s16 x, y;

    if (!sTcgUi.boardActive)
        return;
    TcgUi_TargetPosition(sTcgUi.focusKind, sTcgUi.focusSide, sTcgUi.focusSlot, &x, &y);
    TcgUi_SetFingerTarget(x, y, snap);
}

static void TcgUi_SetDefaultFocus(void)
{
    u8 slot;

    sTcgUi.focusKind = TCG_UI_TARGET_FIELD;
    sTcgUi.focusSide = B_SIDE_PLAYER;
    sTcgUi.focusSlot = 0;
    for (slot = 1; slot <= 3; slot++)
    {
        if (TcgUi_SlotHasPokemon(B_SIDE_PLAYER, slot))
            break;
    }
    if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP) == 0)
    {
        if (slot <= 3)
            sTcgUi.focusSlot = slot;
        else
        {
            sTcgUi.focusKind = TCG_UI_TARGET_HAND;
            sTcgUi.focusSide = 0;
            sTcgUi.focusSlot = 0;
        }
    }
}

void TcgBattleUi_Reset(void)
{
    TcgUi_EnsureState();
    if (!sTcgUi.initialized && sTcgUi.fingerSprite == MAX_SPRITES
     && sTcgUi.handSprite == MAX_SPRITES && sTcgUi.slotSprites[0] == MAX_SPRITES)
        return;
    TcgUi_FreeResources();
    sTcgUi.focusKind = TCG_UI_TARGET_NONE;
    sTcgUi.focusSide = 0;
    sTcgUi.focusSlot = 0;
    sTcgUi.cardOpen = FALSE;
    sTcgUi.cardMoveMode = FALSE;
}

void TcgBattleUi_OpenBoard(void)
{
    if (!TcgBattleUi_IsShiftedBattle())
        return;
    TcgUi_EnsureSprites();
    sTcgUi.boardActive = TRUE;
    TcgUi_SetDefaultFocus();
    TcgUi_UpdateFocusFinger(TRUE);
    TcgBattleUi_Refresh();
}

void TcgBattleUi_CloseBoard(void)
{
    sTcgUi.boardActive = FALSE;
    if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
        gSprites[sTcgUi.fingerSprite].invisible = TRUE;
}

bool32 TcgBattleUi_IsBoardActive(void)
{
    return sTcgUi.boardActive;
}

void TcgBattleUi_SetFocus(u8 kind, u8 side, u8 slot)
{
    if (!TcgUi_IsTargetFocusable(kind, side, slot))
        return;
    sTcgUi.focusKind = kind;
    sTcgUi.focusSide = side;
    sTcgUi.focusSlot = slot;
    TcgUi_UpdateFocusFinger(FALSE);
}

struct TcgBattleUiTarget TcgBattleUi_GetFocus(void)
{
    struct TcgBattleUiTarget target;

    target.kind = sTcgUi.focusKind;
    target.side = sTcgUi.focusSide;
    target.slot = sTcgUi.focusSlot;
    return target;
}

void TcgBattleUi_MoveFocus(u8 direction)
{
    s16 curX, curY, bestX = 0, bestY = 0;
    s32 bestScore = 0x7FFFFFFF;
    u8 bestKind = sTcgUi.focusKind;
    u8 bestSide = sTcgUi.focusSide;
    u8 bestSlot = sTcgUi.focusSlot;
    u8 side, slot, kind;

    if (!sTcgUi.boardActive)
        return;
    TcgUi_TargetPosition(sTcgUi.focusKind, sTcgUi.focusSide, sTcgUi.focusSlot, &curX, &curY);

    for (kind = TCG_UI_TARGET_FIELD; kind <= TCG_UI_TARGET_END_TURN; kind++)
    {
        u8 maxSide = (kind == TCG_UI_TARGET_FIELD) ? NUM_BATTLE_SIDES : 1;
        for (side = 0; side < maxSide; side++)
        {
            u8 maxSlot = (kind == TCG_UI_TARGET_FIELD) ? 3 : 0;
            for (slot = 0; slot <= maxSlot; slot++)
            {
                s16 tx, ty;
                s32 dx, dy, primary, perp, score;

                if (side == sTcgUi.focusSide && slot == sTcgUi.focusSlot && kind == sTcgUi.focusKind)
                    continue;
                if (!TcgUi_IsTargetFocusable(kind, side, slot))
                    continue;
                TcgUi_TargetPosition(kind, side, slot, &tx, &ty);
                dx = tx - curX;
                dy = ty - curY;
                if (direction == DPAD_LEFT)
                {
                    if (dx >= -6) continue;
                    primary = -dx; perp = (dy < 0) ? -dy : dy;
                }
                else if (direction == DPAD_RIGHT)
                {
                    if (dx <= 6) continue;
                    primary = dx; perp = (dy < 0) ? -dy : dy;
                }
                else if (direction == DPAD_UP)
                {
                    if (dy >= -6) continue;
                    primary = -dy; perp = (dx < 0) ? -dx : dx;
                }
                else if (direction == DPAD_DOWN)
                {
                    if (dy <= 6) continue;
                    primary = dy; perp = (dx < 0) ? -dx : dx;
                }
                else
                {
                    continue;
                }
                score = primary + perp * 2;
                if (score < bestScore)
                {
                    bestScore = score;
                    bestKind = kind;
                    bestSide = side;
                    bestSlot = slot;
                    bestX = tx;
                    bestY = ty;
                }
            }
        }
    }
    if (bestScore != 0x7FFFFFFF)
    {
        sTcgUi.focusKind = bestKind;
        sTcgUi.focusSide = bestSide;
        sTcgUi.focusSlot = bestSlot;
        TcgUi_SetFingerTarget(bestX, bestY, FALSE);
    }
}

static void TcgUi_ShowEnergyIcon(u8 side)
{
    u8 spriteId = sTcgUi.energySprites[side];
    u8 type = gTcgBattleState.lastGeneratedEnergyType[side];
    bool8 show = TcgBattleUi_IsShiftedBattle()
        && gTcgBattleState.energyAvailable[side]
        && type < NUM_ENERGY_TYPES
        && gTcgBattleState.phase == TCG_PHASE_BATTLE;

    if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
        return;
    if (!show)
    {
        gSprites[spriteId].invisible = TRUE;
        sTcgUi.energyType[side] = 0xFF;
        return;
    }
    if (sTcgUi.energyType[side] != type)
    {
        u16 tileStart = GetSpriteTileStartByTag(TAG_TCG_UI_ENERGY_TILE(side));
        if (tileStart == TAG_NONE)
        {
            gSprites[spriteId].invisible = TRUE;
            return;
        }
        CpuCopy32(TcgEnergyIcons_GetGfx() + type * 0x80,
                  (void *)(OBJ_VRAM0 + tileStart * TILE_SIZE_4BPP), 0x80);
        sTcgUi.energyType[side] = type;
    }
    gSprites[spriteId].x = (side == B_SIDE_PLAYER) ? TCG_UI_ENERGY_PLAYER_X : TCG_UI_ENERGY_OPP_X;
    gSprites[spriteId].y = (side == B_SIDE_PLAYER) ? TCG_UI_ENERGY_PLAYER_Y : TCG_UI_ENERGY_OPP_Y;
    gSprites[spriteId].oam.priority = 1;
    gSprites[spriteId].subpriority = 0;
    gSprites[spriteId].invisible = FALSE;
}

void TcgBattleUi_Refresh(void)
{
    u8 side, slot, i;
    bool8 visible;

    if (!TcgBattleUi_IsShiftedBattle())
        return;
    TcgUi_EnsureState();

    visible = TcgBench_IsVisible(B_SIDE_PLAYER) || TcgBench_IsVisible(B_SIDE_OPPONENT)
        || gTcgBattleState.phase == TCG_PHASE_BATTLE;
    if (!sTcgUi.initialized || sTcgUi.slotSprites[0] >= MAX_SPRITES
     || !gSprites[sTcgUi.slotSprites[0]].inUse
     || sTcgUi.handSprite >= MAX_SPRITES || !gSprites[sTcgUi.handSprite].inUse
     || sTcgUi.fingerSprite >= MAX_SPRITES || !gSprites[sTcgUi.fingerSprite].inUse)
        TcgUi_EnsureSprites();
    sTcgUi.visible = visible;

    for (i = 0; i < 6; i++)
    {
        u8 spriteId = sTcgUi.slotSprites[i];
        if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
            continue;
        side = (i < 3) ? B_SIDE_OPPONENT : B_SIDE_PLAYER;
        slot = (i % 3) + 1;
        if (!visible || (side == B_SIDE_OPPONENT && Tcg_IsWildBattle() && slot > 2))
        {
            gSprites[spriteId].invisible = TRUE;
            continue;
        }
        gSprites[spriteId].x = TcgBattleUi_GetBenchSlotCenterX(side, slot);
        gSprites[spriteId].y = TcgBattleUi_GetBenchSlotCenterY(side);
        gSprites[spriteId].x2 = 0;
        gSprites[spriteId].y2 = 0;
        gSprites[spriteId].invisible = FALSE;
    }
    if (sTcgUi.handSprite < MAX_SPRITES && gSprites[sTcgUi.handSprite].inUse)
        gSprites[sTcgUi.handSprite].invisible = !visible;
    if (sTcgUi.endTurnSprite < MAX_SPRITES && gSprites[sTcgUi.endTurnSprite].inUse)
        gSprites[sTcgUi.endTurnSprite].invisible = !visible;

    for (side = 0; side < NUM_BATTLE_SIDES; side++)
        TcgUi_ShowEnergyIcon(side);

    if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
    {
        if (sTcgUi.boardActive)
        {
            gSprites[sTcgUi.fingerSprite].invisible = sTcgUi.cardOpen;
            if (!sTcgUi.cardOpen)
                TcgUi_UpdateFocusFinger(FALSE);
        }
        else
        {
            gSprites[sTcgUi.fingerSprite].invisible = TRUE;
        }
    }
}

// ---- Card viewer API (drawing is added in the next phase) -------------------

void TcgBattleUi_OpenCard(u8 side, u8 slot)
{
    (void)side;
    (void)slot;
    sTcgUi.cardOpen = TRUE;
    sTcgUi.cardSide = side;
    sTcgUi.cardSlot = slot;
    sTcgUi.cardActionCount = 0;
    sTcgUi.cardFocusKind = 0;
    sTcgUi.cardAction = 0;
    sTcgUi.cardMove = 0;
    sTcgUi.cardMoveMode = FALSE;
}

void TcgBattleUi_CloseCard(void)
{
    sTcgUi.cardOpen = FALSE;
    sTcgUi.cardMoveMode = FALSE;
    if (sTcgUi.boardActive)
        TcgUi_UpdateFocusFinger(FALSE);
}

bool32 TcgBattleUi_IsCardOpen(void)
{
    return sTcgUi.cardOpen;
}

void TcgBattleUi_SetCardActions(u8 count, bool8 allowRetreat)
{
    sTcgUi.cardActionCount = count;
    if (allowRetreat)
        sTcgUi.cardActionCount = TCG_CARD_ACTION_COUNT;
    else if (sTcgUi.cardActionCount > TCG_CARD_ACTION_ATTACH)
        sTcgUi.cardActionCount = TCG_CARD_ACTION_ATTACH;
}

void TcgBattleUi_MoveCardFocus(u8 direction)
{
    if (direction == DPAD_DOWN && sTcgUi.cardFocusKind == 0)
    {
        if (sTcgUi.cardAction + 1 < sTcgUi.cardActionCount)
            sTcgUi.cardAction++;
    }
    else if (direction == DPAD_UP && sTcgUi.cardFocusKind == 0)
    {
        if (sTcgUi.cardAction > 0)
            sTcgUi.cardAction--;
    }
    else if (direction == DPAD_RIGHT && sTcgUi.cardFocusKind == 0 && sTcgUi.cardAction == TCG_CARD_ACTION_PLAY)
    {
        sTcgUi.cardFocusKind = 1;
    }
    else if (direction == DPAD_LEFT && sTcgUi.cardFocusKind == 1)
    {
        sTcgUi.cardFocusKind = 0;
    }
    else if (direction == DPAD_DOWN && sTcgUi.cardFocusKind == 1)
    {
        if (sTcgUi.cardMove < 3)
            sTcgUi.cardMove++;
    }
    else if (direction == DPAD_UP && sTcgUi.cardFocusKind == 1)
    {
        if (sTcgUi.cardMove > 0)
            sTcgUi.cardMove--;
    }
}

u8 TcgBattleUi_GetCardFocusKind(void)
{
    return sTcgUi.cardFocusKind;
}

u8 TcgBattleUi_GetCardAction(void)
{
    return sTcgUi.cardAction;
}

u8 TcgBattleUi_GetCardMove(void)
{
    return sTcgUi.cardMove;
}

void TcgBattleUi_SetCardMoveMode(bool8 moveMode)
{
    sTcgUi.cardMoveMode = moveMode;
    sTcgUi.cardFocusKind = moveMode ? 1 : 0;
}

bool32 TcgBattleUi_IsCardMoveMode(void)
{
    return sTcgUi.cardMoveMode;
}

u8 TcgBattleUi_GetCardViewSide(void)
{
    return sTcgUi.cardSide;
}

u8 TcgBattleUi_GetCardViewSlot(void)
{
    return sTcgUi.cardSlot;
}
