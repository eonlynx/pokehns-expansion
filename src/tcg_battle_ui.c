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
#include "gpu_regs.h"
#include "gba/io_reg.h"
#include "gba/syscall.h"
#include "constants/songs.h"
#include "tcg_message.h"
#include "tcg_card_icons.h"
#include "tcg_challenges.h"
#include "pokemon_icon.h"
#include "text.h"
#include "menu.h"
#include "strings.h"
#include "constants/moves.h"

#define TAG_TCG_UI_SLOT          0xD8A0
#define TAG_TCG_UI_HAND          0xD8A1
#define TAG_TCG_UI_END_TURN      0xD8A2
#define TAG_TCG_UI_FINGER        0xD8A3
#define TAG_TCG_UI_PAL           0xD8A4
#define TAG_TCG_UI_FINGER_PAL    0xD8A5
#define TAG_TCG_UI_SLOT_BOTTOM   0xD8A6
#define TAG_TCG_UI_ENERGY_TILE(side) (0xD8B0 + (side))
#define TAG_TCG_UI_ENERGY_PAL    0xD8B2

#define TCG_UI_HAND_X            17
#define TCG_UI_HAND_Y            145
#define TCG_UI_END_TURN_X        224
#define TCG_UI_END_TURN_Y        15

#define TCG_UI_ENERGY_OPP_X      12
#define TCG_UI_ENERGY_OPP_Y      74
#define TCG_UI_ENERGY_PLAYER_X   228
#define TCG_UI_ENERGY_PLAYER_Y   124

static const u8 sTcgUiSlotGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_slot_top.4bpp");
static const u8 sTcgUiSlotBottomGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_slot_bottom.4bpp");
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
    [2] = RGB(4, 7, 0),
    [3] = RGB(7, 7, 7),
    [4] = RGB(28, 28, 28),
    [5] = RGB(28, 27, 31),
    [6] = RGB(26, 26, 26),
    [7] = RGB(31, 31, 31),
};

static const struct OamData sTcgUiSlotOam =
{
    .shape = SPRITE_SHAPE(64x32),
    .size = SPRITE_SIZE(64x32),
    .priority = 2,
};

static const struct OamData sTcgUiButtonOam =
{
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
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

static const struct SpriteTemplate sTcgUiSlotBottomTemplate =
{
    .tileTag = TAG_TCG_UI_SLOT_BOTTOM,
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
    u8 artSprite;
    u16 artCardId;
    u8 cardActionEnabledMask;
    u8 selectionCursorActive;
    u8 selectionCursorSide;
    u8 selectionCursorSlot;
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
    sTcgUi.artSprite = MAX_SPRITES;
    sTcgUi.artCardId = 0;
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
    if (!TcgUi_LoadSheet(TAG_TCG_UI_SLOT_BOTTOM, sTcgUiSlotBottomGfx, sizeof(sTcgUiSlotBottomGfx)))
        return FALSE;
    if (!TcgUi_LoadSheet(TAG_TCG_UI_HAND, sTcgUiHandGfx, sizeof(sTcgUiHandGfx)))
        return FALSE;
    if (!TcgUi_LoadSheet(TAG_TCG_UI_END_TURN, sTcgUiEndTurnGfx, sizeof(sTcgUiEndTurnGfx)))
        return FALSE;
    if (!TcgUi_LoadSheet(TAG_TCG_UI_FINGER, sTcgUiFingerGfx, sizeof(sTcgUiFingerGfx)))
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
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
    {
        if (gSprites[sTcgUi.artSprite].oam.affineMode & ST_OAM_AFFINE_ON_MASK)
            FreeOamMatrix(gSprites[sTcgUi.artSprite].oam.matrixNum);
        TcgCardIcon_DestroySprite(sTcgUi.artSprite);
    }
    sTcgUi.artSprite = MAX_SPRITES;
    sTcgUi.artCardId = 0;
    for (i = 0; i < 2; i++)
        TcgUi_DestroySprite(&sTcgUi.energySprites[i]);
    FreeSpriteTilesByTag(TAG_TCG_UI_SLOT);
    FreeSpriteTilesByTag(TAG_TCG_UI_SLOT_BOTTOM);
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
            const struct SpriteTemplate *slotTemplate = (i < 3) ? &sTcgUiSlotTemplate : &sTcgUiSlotBottomTemplate;
            u8 id = CreateSprite(slotTemplate, 0, 0, 2);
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
        static const s16 sBottom[3] = {64, 133, 202};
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
        static const s16 sTop[3] = {36, 105, 174};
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

static void TcgUi_UpdateCardFinger(bool8 snap);
static void TcgUi_DrawCard(void);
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
        if (sTcgUi.cardOpen)
            TcgUi_UpdateCardFinger(FALSE);
        else if (sTcgUi.boardActive)
        {
            gSprites[sTcgUi.fingerSprite].invisible = FALSE;
            TcgUi_UpdateFocusFinger(FALSE);
        }
        else if (sTcgUi.selectionCursorActive)
        {
            gSprites[sTcgUi.fingerSprite].invisible = FALSE;
            TcgUi_SetFingerTarget(
                TcgBattleUi_GetBenchSlotCenterX(sTcgUi.selectionCursorSide, sTcgUi.selectionCursorSlot),
                TcgBattleUi_GetBenchSlotCenterY(sTcgUi.selectionCursorSide), FALSE);
        }
        else
        {
            gSprites[sTcgUi.fingerSprite].invisible = TRUE;
        }
    }
}

// ---- Card viewer -----------------------------------------------------------

// Card viewer palette (BG palette bank 10). Entry 3 is replaced at runtime
// with the card body colour for the opened card's energy type.
static const u16 sTcgCardBgPalette[16] =
{
    [0] = RGB(0, 0, 0),
    [1] = RGB(31, 31, 31),
    [2] = RGB(6, 7, 6),
    [3] = RGB(22, 22, 22),
    [4] = RGB(28, 29, 29),
    [5] = RGB(26, 26, 26),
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
    [ENERGY_WATER]     = RGB(10, 11, 27),
    [ENERGY_LIGHTNING] = RGB(25, 21, 7),
    [ENERGY_PSYCHIC]   = RGB(18, 10, 25),
    [ENERGY_FIGHTING]  = RGB(22, 13, 7),
    [ENERGY_DARKNESS]  = RGB(9, 9, 15),
    [ENERGY_METAL]     = RGB(15, 17, 20),
    [ENERGY_COLORLESS] = RGB(22, 22, 22),
};

static const u8 sTcgCardTextColors[3] = {3, 1, 2};
static const u8 sTcgCardTextSelected[3] = {3, 10, 2};
static const u8 sTcgCardButtonText[3] = {5, 6, 5};
static const u8 sTcgCardButtonSelected[3] = {7, 6, 7};
static const u8 sTcgCardButtonDisabled[3] = {5, 9, 5};
static const u8 sTcgCardCostTextColors[3] = {1, 3, 4};

static const u8 sText_ActionPlay[] = _("Play");
static const u8 sText_ActionAttach[] = _("Attach");
static const u8 sText_ActionRetreat[] = _("Retreat");

void TcgBattleUi_LoadCardPalette(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        LoadPalette(sTcgCardBgPalette, BG_PLTT_ID(10), PLTT_SIZE_4BPP);
}

void TcgBattleUi_UpdateBlend(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    if (TcgMessage_BattleIsEnding() || sTcgUi.cardOpen)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        return;
    }
    // BG0 carries the translucent battle message overlay; target 1 must be
    // the top layer (BG0) and target 2 the background layers below it.
    SetGpuReg(REG_OFFSET_BLDCNT,
        BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(6, 10));
}

static struct Pokemon *TcgUi_CardMon(u8 side, u8 slot)
{
    enum BattleTrainer trainer;
    if (side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE)
        return NULL;
    trainer = (side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
    return &gParties[trainer][slot];
}

static const struct TcgCardInfo *TcgUi_CardInfo(void)
{
    struct Pokemon *mon = TcgUi_CardMon(sTcgUi.cardSide, sTcgUi.cardSlot);
    if (mon == NULL)
        return NULL;
    return GetTcgCardInfo(GetMonCardId(mon));
}

struct TcgCardRow
{
    enum Move move;
    const u8 *name;
    const struct TcgAttackCost *cost;
    u8 damage;
    bool8 isPower;
};

static u8 TcgUi_BuildCardRows(const struct TcgCardInfo *info, struct TcgCardRow *rows)
{
    u8 count = 0;
    u8 i;

    if (info == NULL)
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
        {
            const u8 *name = TcgChallenges_GetAttackName(info, i);
            rows[count].move = move;
            rows[count].name = (name != NULL && name[0] != EOS) ? name : GetMoveName(move);
            rows[count].cost = TcgChallenges_GetAttackCost(info, i);
            rows[count].damage = TcgChallenges_GetAttackDamage(info, i);
            rows[count].isPower = FALSE;
            count++;
        }
    }
    return count;
}

u8 TcgBattleUi_GetCardMoveCount(void)
{
    struct TcgCardRow rows[3];
    return TcgUi_BuildCardRows(TcgUi_CardInfo(), rows);
}

static u16 TcgUi_CardBodyColor(const struct TcgCardInfo *info)
{
    if (info != NULL && !TcgCard_IsTrainerLike(info) && info->energyType < NUM_ENERGY_TYPES)
        return sTcgCardBodyColors[info->energyType];
    return sTcgCardBodyColors[ENERGY_COLORLESS];
}

static void TcgUi_LoadCardViewerPalettes(const struct TcgCardInfo *info)
{
    u16 pal[16];
    u16 energyPal[16];
    u16 body = TcgUi_CardBodyColor(info);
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

static void TcgUi_DestroyArtSprite(void)
{
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
    {
        if (gSprites[sTcgUi.artSprite].oam.affineMode & ST_OAM_AFFINE_ON_MASK)
            FreeOamMatrix(gSprites[sTcgUi.artSprite].oam.matrixNum);
        TcgCardIcon_DestroySprite(sTcgUi.artSprite);
    }
    sTcgUi.artSprite = MAX_SPRITES;
    sTcgUi.artCardId = 0;
}

static void TcgUi_ScaleArtSprite(u8 spriteId)
{
    struct Sprite *sprite = &gSprites[spriteId];
    s16 matrixNum = AllocOamMatrix();

    if (matrixNum < 0)
        return;
    {
        struct ObjAffineSrcData srcData;
        struct OamMatrix matrix;

        srcData.xScale = 0x150;
        srcData.yScale = 0x150;
        srcData.rotation = 0;
        ObjAffineSet(&srcData, &matrix, 1, 2);
        gOamMatrices[matrixNum].a = matrix.a;
        gOamMatrices[matrixNum].b = matrix.b;
        gOamMatrices[matrixNum].c = matrix.c;
        gOamMatrices[matrixNum].d = matrix.d;
    }
    sprite->oam.matrixNum = matrixNum;
    sprite->oam.affineMode = ST_OAM_AFFINE_DOUBLE;
    CalcCenterToCornerVec(sprite, sprite->oam.shape, sprite->oam.size, sprite->oam.affineMode);
}

static u32 TcgUi_CardDimMask(void)
{
    u32 mask = 0xFFFF;
    u8 fingerSlot = IndexOfSpritePaletteTag(TAG_TCG_UI_FINGER_PAL);
    u8 artSlot = 0xFF;
    u8 i;

    mask &= ~(1u << TCG_ENERGY_ICON_PALETTE_BATTLE);
    mask &= ~(1u << 10);
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
        artSlot = gSprites[sTcgUi.artSprite].oam.paletteNum;
    for (i = 0; i < 16; i++)
    {
        if (i != fingerSlot && i != artSlot)
            mask |= 1u << (16 + i);
    }
    return mask;
}

static void TcgUi_FillRoundedWindow(u32 winId, u8 color, s16 x, s16 y, s16 w, s16 h, u8 r)
{
    s16 row;

    for (row = 0; row < h; row++)
    {
        s16 inset = 0;
        if (row < r)
            inset = r - row;
        else if (row >= h - r)
            inset = row - (h - r) + 1;
        if (w - 2 * inset > 0)
            FillWindowPixelRect(winId, PIXEL_FILL(color), x + inset, y + row, w - 2 * inset, 1);
    }
}

static void TcgUi_HideCardWindow(u32 windowId)
{
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    ClearWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void TcgUi_SetMessageWindowBottom(bool8 bottom)
{
    struct Window *win;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || B_WIN_MSG >= WINDOWS_MAX)
        return;
    win = &gWindows[B_WIN_MSG];
    if (bottom && win->window.tilemapTop == 16)
        return;
    if (!bottom && win->window.tilemapTop == 8)
        return;
    ClearWindowTilemap(B_WIN_MSG);
    win->window.tilemapLeft = 1;
    win->window.tilemapTop = bottom ? 16 : 8;
    win->window.width = 23;
    win->window.height = 4;
    CopyWindowToVram(B_WIN_MSG, COPYWIN_MAP);
}

static void TcgUi_ClearCardWindows(void)
{
    u8 i;
    TcgUi_HideCardWindow(TCG_WIN_CARD_PANEL);
    TcgUi_HideCardWindow(TCG_WIN_CARD_WEAK);
    TcgUi_HideCardWindow(TCG_WIN_CARD_RETREAT);
    for (i = 0; i < 3; i++)
    {
        TcgUi_HideCardWindow(TCG_WIN_CARD_COST_1 + i);
        TcgUi_HideCardWindow(TCG_WIN_CARD_ACTION_1 + i);
    }
}

static void TcgUi_UpdateCardFinger(bool8 snap)
{
    s16 x = 0, y = 0;
    bool8 show = FALSE;

    if (sTcgUi.fingerSprite >= MAX_SPRITES || !gSprites[sTcgUi.fingerSprite].inUse)
        return;
    if (!sTcgUi.cardOpen || sTcgUi.cardActionCount == 0)
    {
        gSprites[sTcgUi.fingerSprite].invisible = TRUE;
        return;
    }
    if (sTcgUi.cardFocusKind == 0)
    {
        x = 218;
        y = 56 + 16 * sTcgUi.cardAction;
        show = TRUE;
    }
    else
    {
        u8 moves = TcgBattleUi_GetCardMoveCount();
        if (moves == 0)
            sTcgUi.cardMove = 0;
        else if (sTcgUi.cardMove >= moves)
            sTcgUi.cardMove = moves - 1;
        x = 100;
        y = 82 + 16 * sTcgUi.cardMove;
        show = TRUE;
    }
    if (show)
        TcgUi_SetFingerTarget(x, y, snap);
}

static u8 TcgUi_CardActionString(u8 action, const u8 **out)
{
    if (action == TCG_CARD_ACTION_PLAY) { *out = sText_ActionPlay; return 1; }
    if (action == TCG_CARD_ACTION_ATTACH) { *out = sText_ActionAttach; return 1; }
    if (action == TCG_CARD_ACTION_RETREAT) { *out = sText_ActionRetreat; return 1; }
    *out = sText_ActionPlay;
    return 0;
}

static void TcgUi_DrawCardCostWindow(u32 winId, const struct TcgCardRow *row)
{
    FillWindowPixelBuffer(winId, PIXEL_FILL(1));
    if (row->isPower)
    {
        TcgAbilityIcon_DrawToWindow(winId, 0, 2);
    }
    else if (row->cost != NULL)
    {
        struct TcgEnergyCostLayout layout;
        if (TcgEnergyCost_BuildLayoutWithSize(row->cost, FONT_SMALL, 32, FALSE, &layout))
            TcgEnergyCost_DrawToWindow(winId, &layout, 0, 1, sTcgCardCostTextColors);
    }
    PutWindowTilemap(winId);
    CopyWindowToVram(winId, COPYWIN_FULL);
}

static void TcgUi_DrawCardSmallCostWindow(u32 winId, u8 energyType, u8 count)
{
    struct TcgAttackCost cost;
    struct TcgEnergyCostLayout layout;
    u8 i;

    if (energyType >= NUM_ENERGY_TYPES || count == 0)
    {
        TcgUi_HideCardWindow(winId);
        return;
    }
    for (i = 0; i < NUM_ENERGY_TYPES; i++)
        cost.energyCount[i] = 0;
    cost.energyCount[energyType] = count;
    FillWindowPixelBuffer(winId, PIXEL_FILL(1));
    if (TcgEnergyCost_BuildLayoutWithSize(&cost, FONT_SMALL, 32, TRUE, &layout))
        TcgEnergyCost_DrawToWindow(winId, &layout, 0, -4, sTcgCardCostTextColors);
    PutWindowTilemap(winId);
    CopyWindowToVram(winId, COPYWIN_FULL);
}

static void TcgUi_DrawCard(void)
{
    const struct TcgCardInfo *info = TcgUi_CardInfo();
    struct TcgCardRow rows[3];
    u8 rowCount = TcgUi_BuildCardRows(info, rows);
    u32 panel = TCG_WIN_CARD_PANEL;
    u8 i;

    if (!sTcgUi.cardOpen)
        return;

    TcgUi_LoadCardViewerPalettes(info);

    // Card body: outer white rounded border, 1px dark ring, card body fill.
    FillWindowPixelBuffer(panel, PIXEL_FILL(0));
    TcgUi_FillRoundedWindow(panel, 1, 0, 0, 112, 128, 2);
    TcgUi_FillRoundedWindow(panel, 2, 1, 1, 110, 126, 1);
    TcgUi_FillRoundedWindow(panel, 3, 2, 2, 108, 124, 1);

    // Art window: 46px pale grey interior inside a 1px dark frame with the
    // white/dark bevel along the bottom edge.
    TcgUi_FillRoundedWindow(panel, 2, 4, 11, 103, 50, 1);
    FillWindowPixelRect(panel, PIXEL_FILL(4), 5, 12, 101, 46);
    FillWindowPixelRect(panel, PIXEL_FILL(1), 5, 58, 101, 1);
    FillWindowPixelRect(panel, PIXEL_FILL(2), 5, 59, 101, 1);

    // Header: card name at the left, "HP <max>" at the right.
    if (info != NULL && TcgCard_GetName(info) != NULL)
    {
        u8 nameBuf[32];
        u8 *end = StringCopy(nameBuf, TcgCard_GetName(info));
        *end = EOS;
        WrapFontIdToFit(nameBuf, end, FONT_SMALL_NARROW, 60);
        AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW, 5, 2, 0, 0,
            sTcgCardTextColors, TEXT_SKIP_DRAW, nameBuf);
    }
    {
        u8 hpBuf[20];
        u8 *ptr = StringCopy(hpBuf, COMPOUND_STRING("HP "));
        if (info != NULL)
            ptr = ConvertIntToDecimalStringN(ptr, info->maxHp, STR_CONV_MODE_LEFT_ALIGN, 3);
        else
            ptr = StringCopy(ptr, COMPOUND_STRING("--"));
        *ptr = EOS;
        AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW,
            107 - GetStringWidth(FONT_SMALL_NARROW, hpBuf, 0), 2, 0, 0,
            sTcgCardTextColors, TEXT_SKIP_DRAW, hpBuf);
    }

    // Move / Ability rows: cost icons on the left, name in the middle and
    // damage right-aligned, matching the card mockup.
    for (i = 0; i < rowCount && i < 3; i++)
    {
        const u8 *colors = sTcgCardTextColors;
        u8 nameBuf[32];
        u8 *end;
        s16 textY = 68 + 16 * i;
        s16 nameX = 42;

        if (sTcgUi.cardMoveMode && sTcgUi.cardFocusKind == 1 && sTcgUi.cardMove == i)
            colors = sTcgCardTextSelected;
        end = StringCopy(nameBuf, rows[i].name != NULL ? rows[i].name : gText_OneDash);
        *end = EOS;
        WrapFontIdToFit(nameBuf, end, FONT_SMALL_NARROW, 52);
        AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW, nameX, textY, 0, 0,
            colors, TEXT_SKIP_DRAW, nameBuf);
        if (rows[i].damage > 0)
        {
            u8 damageBuf[8];
            u8 *dend = ConvertIntToDecimalStringN(damageBuf, rows[i].damage, STR_CONV_MODE_LEFT_ALIGN, 3);
            *dend = EOS;
            AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW,
                108 - GetStringWidth(FONT_SMALL_NARROW, damageBuf, 0), textY, 0, 0,
                colors, TEXT_SKIP_DRAW, damageBuf);
        }
    }

    // Bottom row: weakness icon + "+20" on the left, retreat cost on the right.
    if (info != NULL && !TcgCard_IsTrainerLike(info) && info->weaknessType < NUM_ENERGY_TYPES)
    {
        AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW, 20, 114, 0, 0,
            sTcgCardTextColors, TEXT_SKIP_DRAW, COMPOUND_STRING("+20"));
    }

    // Place the card panel before the overlapping cost/button windows so their
    // tilemap entries are written on top of the panel tiles.
    PutWindowTilemap(panel);
    CopyWindowToVram(panel, COPYWIN_FULL);

    for (i = 0; i < 3; i++)
    {
        if (i < rowCount)
            TcgUi_DrawCardCostWindow(TCG_WIN_CARD_COST_1 + i, &rows[i]);
        else
            TcgUi_HideCardWindow(TCG_WIN_CARD_COST_1 + i);
    }
    if (info != NULL && !TcgCard_IsTrainerLike(info)
     && info->weaknessType < NUM_ENERGY_TYPES)
        TcgUi_DrawCardSmallCostWindow(TCG_WIN_CARD_WEAK, info->weaknessType, 1);
    else
        TcgUi_HideCardWindow(TCG_WIN_CARD_WEAK);
    if (info != NULL && !TcgCard_IsTrainerLike(info) && info->retreatCost > 0)
    {
        u8 retreat = info->retreatCost > 2 ? 2 : info->retreatCost;
        TcgUi_DrawCardSmallCostWindow(TCG_WIN_CARD_RETREAT, ENERGY_COLORLESS, retreat);
    }
    else
        TcgUi_HideCardWindow(TCG_WIN_CARD_RETREAT);

    // Action buttons on the right of the card.
    for (i = 0; i < 3; i++)
    {
        u32 winId = TCG_WIN_CARD_ACTION_1 + i;
        if (i >= sTcgUi.cardActionCount)
        {
            TcgUi_HideCardWindow(winId);
            continue;
        }
        {
            const u8 *label;
            const u8 *colors = sTcgCardButtonText;
            u8 selected = (sTcgUi.cardFocusKind == 0 && sTcgUi.cardAction == i);
            u8 enabled = (sTcgUi.cardActionEnabledMask & (1u << i)) != 0;

            TcgUi_CardActionString(i, &label);
            if (!enabled)
                colors = sTcgCardButtonDisabled;
            else if (selected)
                colors = sTcgCardButtonSelected;
            FillWindowPixelBuffer(winId, PIXEL_FILL(0));
            TcgUi_FillRoundedWindow(winId, 6, 0, 0, 48, 16, 2);
            TcgUi_FillRoundedWindow(winId, selected && enabled ? 7 : 5, 1, 1, 46, 14, 1);
            AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW,
                (48 - GetStringWidth(FONT_SMALL_NARROW, label, 0)) / 2, 4, 0, 0,
                colors, TEXT_SKIP_DRAW, label);
            PutWindowTilemap(winId);
            CopyWindowToVram(winId, COPYWIN_FULL);
        }
    }

    // Art sprite: existing card icon scaled up to fill the art window.
    if (info != NULL)
    {
        if (sTcgUi.artCardId != info->cardId || sTcgUi.artSprite >= MAX_SPRITES
         || !gSprites[sTcgUi.artSprite].inUse)
        {
            TcgUi_DestroyArtSprite();
            sTcgUi.artSprite = TcgCardIcon_CreateSprite(info->cardId, 119, 51, 0);
            sTcgUi.artCardId = info->cardId;
            if (sTcgUi.artSprite < MAX_SPRITES)
            {
                gSprites[sTcgUi.artSprite].oam.priority = 0;
                TcgUi_ScaleArtSprite(sTcgUi.artSprite);
                gSprites[sTcgUi.artSprite].x = 119;
                gSprites[sTcgUi.artSprite].y = 51;
            }
        }
    }
    else
    {
        TcgUi_DestroyArtSprite();
    }
}

void TcgBattleUi_OpenCard(u8 side, u8 slot)
{
    sTcgUi.cardOpen = TRUE;
    sTcgUi.cardSide = side;
    sTcgUi.cardSlot = slot;
    sTcgUi.cardActionCount = 0;
    sTcgUi.cardActionEnabledMask = 0;
    sTcgUi.cardFocusKind = 0;
    sTcgUi.cardAction = 0;
    sTcgUi.cardMove = 0;
    sTcgUi.cardMoveMode = FALSE;
    // Messages shown while the card is open use the bottom textbox strip
    // instead of covering the card/board area.
    TcgUi_SetMessageWindowBottom(TRUE);
    TcgUi_DrawCard();
    // Dim the battle board behind the card while keeping the cursor and the
    // card artwork bright.
    BlendPalettes(TcgUi_CardDimMask(), 8, RGB_BLACK);
    TcgBattleUi_UpdateBlend();
    TcgUi_UpdateCardFinger(TRUE);
}

void TcgBattleUi_CloseCard(void)
{
    if (!sTcgUi.cardOpen)
        return;
    sTcgUi.cardOpen = FALSE;
    sTcgUi.cardMoveMode = FALSE;
    sTcgUi.cardActionCount = 0;
    TcgUi_DestroyArtSprite();
    TcgUi_ClearCardWindows();
    TcgUi_SetMessageWindowBottom(FALSE);
    // Restore the dimmed board palettes, then reload the shared palettes that
    // the card viewer temporarily changes.
    CpuCopy16(gPlttBufferUnfaded, gPlttBufferFaded, PLTT_SIZE);
    TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);
    TcgBattleUi_LoadCardPalette();
    TcgBattleUi_UpdateBlend();
    if (sTcgUi.boardActive)
        TcgUi_UpdateFocusFinger(FALSE);
    else if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
        gSprites[sTcgUi.fingerSprite].invisible = TRUE;
}

bool32 TcgBattleUi_IsCardOpen(void)
{
    return sTcgUi.cardOpen;
}

void TcgBattleUi_SetCardActions(u8 count, bool8 allowRetreat)
{
    if (count == 0)
        sTcgUi.cardActionCount = 0;
    else
        sTcgUi.cardActionCount = allowRetreat ? TCG_CARD_ACTION_COUNT : TCG_CARD_ACTION_ATTACH;
    sTcgUi.cardActionEnabledMask = (1u << sTcgUi.cardActionCount) - 1;
    if (sTcgUi.cardAction >= sTcgUi.cardActionCount)
        sTcgUi.cardAction = 0;
    if (sTcgUi.cardOpen)
    {
        TcgUi_DrawCard();
        TcgUi_UpdateCardFinger(FALSE);
    }
}

void TcgBattleUi_SetCardActionEnabled(u8 action, bool8 enabled)
{
    if (action >= TCG_CARD_ACTION_COUNT)
        return;
    if (enabled)
        sTcgUi.cardActionEnabledMask |= (1u << action);
    else
        sTcgUi.cardActionEnabledMask &= ~(1u << action);
    if (sTcgUi.cardOpen)
        TcgUi_DrawCard();
}

bool32 TcgBattleUi_IsCardActionEnabled(u8 action)
{
    if (action >= TCG_CARD_ACTION_COUNT)
        return FALSE;
    return (sTcgUi.cardActionEnabledMask & (1u << action)) != 0;
}

void TcgBattleUi_MoveCardFocus(u8 direction)
{
    u8 moves = TcgBattleUi_GetCardMoveCount();

    if (!sTcgUi.cardOpen)
        return;
    if (sTcgUi.cardFocusKind == 0)
    {
        if (direction == DPAD_DOWN && sTcgUi.cardAction + 1 < sTcgUi.cardActionCount)
            sTcgUi.cardAction++;
        else if (direction == DPAD_UP && sTcgUi.cardAction > 0)
            sTcgUi.cardAction--;
        else if (direction == DPAD_RIGHT && sTcgUi.cardAction == TCG_CARD_ACTION_PLAY && moves > 0)
        {
            sTcgUi.cardFocusKind = 1;
            sTcgUi.cardMove = 0;
        }
    }
    else
    {
        if (direction == DPAD_DOWN && sTcgUi.cardMove + 1 < moves)
            sTcgUi.cardMove++;
        else if (direction == DPAD_UP && sTcgUi.cardMove > 0)
            sTcgUi.cardMove--;
        else if (direction == DPAD_LEFT)
            sTcgUi.cardFocusKind = 0;
    }
    TcgUi_DrawCard();
    TcgUi_UpdateCardFinger(FALSE);
}

u8 TcgBattleUi_GetCardFocusKind(void)
{
    return sTcgUi.cardFocusKind;
}

u8 TcgBattleUi_GetCardAction(void)
{
    return sTcgUi.cardAction;
}

u8 TcgBattleUi_GetCardActionCount(void)
{
    return sTcgUi.cardActionCount;
}

u8 TcgBattleUi_GetCardMove(void)
{
    return sTcgUi.cardMove;
}

void TcgBattleUi_SetCardMoveMode(bool8 moveMode)
{
    sTcgUi.cardMoveMode = moveMode;
    sTcgUi.cardFocusKind = moveMode ? 1 : 0;
    if (moveMode)
        sTcgUi.cardMove = 0;
    if (sTcgUi.cardOpen)
    {
        TcgUi_DrawCard();
        TcgUi_UpdateCardFinger(FALSE);
    }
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

void TcgBattleUi_ShowSelectionCursor(u8 side, u8 slot)
{
    sTcgUi.selectionCursorActive = TRUE;
    sTcgUi.selectionCursorSide = side;
    sTcgUi.selectionCursorSlot = slot;
    if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse && !sTcgUi.cardOpen && !sTcgUi.boardActive)
    {
        s16 x = (slot == 0)
            ? ((side == B_SIDE_PLAYER) ? 176 : 64)
            : TcgBattleUi_GetBenchSlotCenterX(side, slot);
        s16 y = (slot == 0)
            ? ((side == B_SIDE_PLAYER) ? 110 : 52)
            : TcgBattleUi_GetBenchSlotCenterY(side);
        gSprites[sTcgUi.fingerSprite].invisible = FALSE;
        TcgUi_SetFingerTarget(x, y, FALSE);
    }
}

void TcgBattleUi_HideSelectionCursor(void)
{
    sTcgUi.selectionCursorActive = FALSE;
    if (!sTcgUi.cardOpen && !sTcgUi.boardActive && sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
        gSprites[sTcgUi.fingerSprite].invisible = TRUE;
}
