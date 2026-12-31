#include "global.h"
#include "tcg_battle_ui.h"
#include "tcg.h"
#include "item.h"
#include "item_menu.h"
#include "item_icon.h"
#include "tcg_energy_icons.h"
#include "battle.h"
#include "battle_interface.h"
#include "sprite.h"
#include "palette.h"
#include "util.h"
#include "window.h"
#include "text.h"
#include "bg.h"
#include "task.h"
#include "string_util.h"
#include "pokemon.h"
#include "constants/battle.h"
#include "constants/characters.h"
#include "constants/items.h"
#include "constants/rgb.h"
#include "gpu_regs.h"
#include "gba/io_reg.h"
#include "gba/syscall.h"
#include "constants/songs.h"
#include "tcg_message.h"
#include "tcg_card_icons.h"
#include "tcg_challenges.h"
#include "tcg_hand.h"
#include "comfy_anim.h"
#include "fpmath.h"
#include "pokemon_icon.h"
#include "text.h"
#include "menu.h"
#include "strings.h"
#include "constants/moves.h"
#include "constants/pokemon_icon.h"
#include "decompress.h"
#include "graphics.h"

#define TAG_TCG_UI_SLOT          0xD8A0
#define TAG_TCG_UI_HAND          0xD8A1
#define TAG_TCG_UI_END_TURN      0xD8A2
#define TAG_TCG_UI_FINGER        0xD8A3
#define TAG_TCG_UI_PAL           0xD8A4
#define TAG_TCG_UI_FINGER_PAL    0xD8A5
#define TAG_TCG_UI_SLOT_BOTTOM   0xD8A6
#define TAG_TCG_UI_ENERGY_TILE(side) (0xD8B0 + (side))
#define TAG_TCG_UI_ENERGY_PAL    0xD8B2
#define TAG_TCG_UI_BALL_WINDOW   0xD8A7
#define TAG_TCG_UI_BALL_ICON     0xD8B3
#define TAG_TCG_UI_ACTION_SNAP(i) (0xD8B4 + (i))
#define TAG_TCG_UI_ACTION_SNAP_PAL 0xD8B7
#define TAG_TCG_UI_BALL_LABEL    0xD8B8
#define TAG_TCG_UI_HAND_BALL     0xD8C9

// Hand view grid: 3-3-3-1, same 64x32 bench card frame and 69 px horizontal
// pitch as the player Bench, with 37 px row pitch (5 px gaps) and the single
// tenth slot centered on the last row.
#define TCG_HAND_GRID_COLS       3
#define TCG_HAND_GRID_ROWS       4
#define TCG_HAND_SLOT_X(col)     (51 + (col) * 69)
#define TCG_HAND_ROW_Y(row)      (25 + (row) * 37)
#define TCG_HAND_CANCEL_X        207
#define TCG_HAND_CANCEL_Y        143

// Backdrop darkening (BLDY) reaches full strength over a few frames so the
// benches and message box fade from light to dark instead of popping in.
#define TCG_UI_BACKDROP_DARK_MAX 6
#define TCG_UI_BACKDROP_FADE_START 2

#define TCG_UI_HAND_X            17
#define TCG_UI_HAND_Y            145
#define TCG_UI_END_TURN_X        224
#define TCG_UI_END_TURN_Y        15

#define TCG_UI_ENERGY_OPP_X      10
#define TCG_UI_ENERGY_OPP_Y      51
#define TCG_UI_ENERGY_PLAYER_X   235
#define TCG_UI_ENERGY_PLAYER_Y   110
#define TCG_UI_ENERGY_SLIDE_FRAMES 16
// Move Info raises the card, its art, the card viewer hints and the pointer
// by 8 px (one tile) so the two-line description fits in the bottom strip.
// The Play/Attach/Retreat action buttons stay at their fixed right-side rows.
#define TCG_UI_CARD_RAISE_PX     8
#define TCG_UI_CARD_RAISE_FRAMES 8
#define TCG_UI_CARD_HINT_TOP     13
#define TCG_UI_CARD_HINT_WIDTH   8
#define TCG_UI_CARD_HINT_HEIGHT  5
#define TCG_UI_CARD_HINT_RIGHT_X 62

// Wild quick-ball card (64x32 sprite anchored at x=32,y=15; card occupies
// x=0..50 inside the cell). The BALL label and ball icon are separate OAM
// sprites layered over the static card art.
#define TCG_UI_BALL_LABEL_X      20
#define TCG_UI_BALL_LABEL_Y      9
#define TCG_UI_BALL_ICON_X       40
#define TCG_UI_BALL_ICON_Y       19

static const u8 sTcgUiSlotGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_slot_top.4bpp");
static const u8 sTcgUiSlotBottomGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_slot_bottom.4bpp");
static const u8 sTcgUiHandGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_hand.4bpp");
static const u8 sTcgUiEndTurnGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_end_turn.4bpp");
static const u8 sTcgUiPillGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_action_pill.4bpp");
static const u8 sTcgUiFingerGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_finger.4bpp");
static const u16 sTcgUiFingerPal[] = INCBIN_U16("graphics/battle_interface/tcg/tcg_finger.gbapal");
// TCG wild quick-ball card (64x32 cell, 51x28 visible card flush left of the
// top band, aligned with the rival BAG/RUN slots). Uses the shared TCG UI
// palette: border 2, slot fill 4, white 1, R key 12, arrows 10/11.
static const u8 sTcgBallWindowGfx[] = INCBIN_U8("graphics/battle_interface/tcg/tcg_ball_menu.4bpp");
// Bench-shadow scrolling pattern derived from pokemon_storage/scrolling_bg:
// only black/dark tones over transparent pixels so it can overlay the live
// battlefield background without hiding it.
static const u32 sTcgBenchPatternGfx[] = INCBIN_U32("graphics/battle_interface/tcg/tcg_bench_pattern.4bpp");
static const u16 sTcgBenchPatternMap[] = INCBIN_U16("graphics/battle_interface/tcg/tcg_bench_pattern.bin");
static const u16 sTcgBenchPatternPal[] = INCBIN_U16("graphics/battle_interface/tcg/tcg_bench_pattern.gbapal");
#define TCG_BENCH_PATTERN_TILE_BASE 8
#define TCG_BENCH_PATTERN_PAL_BANK  13
#define TCG_BENCH_PATTERN_MAP_BLOCK 30
#define TCG_BENCH_PATTERN_MSG_MAP_BLOCK 28
// Dedicated BG1 tile pool for the pixel-exact message box shadow rectangle.
#define TCG_BENCH_SHADOW_TILE_POOL 24
#define TCG_BENCH_SHADOW_TILE_MAX 16
static u32 sTcgBenchShadowTiles[TCG_BENCH_SHADOW_TILE_MAX][8];

// Shared palette for the generated UI assets (must match the PNG palette order).
// Entries 8..15 mirror the HnS ability pop-up / last-ball palette: the ball
// menu body is 13, border 15, R key 7, arrow colours 10/11 and backing 12/14.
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
    [8] = RGB(13, 14, 14),
    [9] = RGB(9, 8, 10),
    [10] = RGB(13, 14, 14),
    [11] = RGB(9, 8, 10),
    [12] = RGB(13, 14, 14),
    [13] = RGB(26, 26, 25),
    [14] = RGB(16, 17, 17),
    [15] = RGB(9, 8, 10),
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

static const struct OamData sTcgUiActionSnapLeftOam =
{
    .shape = SPRITE_SHAPE(32x16),
    .size = SPRITE_SIZE(32x16),
    .priority = 0,
};

static const struct OamData sTcgUiActionSnapRightOam =
{
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = 0,
};

// Scratch buffer used while snapshotting one 48x16 action button to OBJ VRAM
// during the Move Info slide. Kept in IWRAM so EWRAM stays untouched.
static u8 sTcgActionSnapTiles[12 * 32];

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

static const struct OamData sTcgUiBallWindowOam =
{
    .shape = SPRITE_SHAPE(64x32),
    .size = SPRITE_SIZE(64x32),
    .priority = 1,
};

static const struct SpriteTemplate sTcgUiBallWindowTemplate =
{
    .tileTag = TAG_TCG_UI_BALL_WINDOW,
    .paletteTag = TAG_TCG_UI_PAL,
    .oam = &sTcgUiBallWindowOam,
    .anims = NULL,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

// Dynamic "BALL" label rendered like the wild BAG/RUN labels (same font,
// healthbox palette and text colors) instead of being baked into the card.
static const u8 sText_BallLabel[] = _("BALL");
static const union TextColor sTcgBallLabelColor =
{
    .background = 0,
    .foreground = 1,
    .shadow = 3,
    .accent = 0,
};
static const u8 sTcgUiBallLabelBlankGfx[8 * 32] = {0};
static const struct OamData sTcgUiBallLabelOam =
{
    .shape = SPRITE_SHAPE(32x16),
    .size = SPRITE_SIZE(32x16),
    .priority = 1,
};
static const struct SpriteTemplate sTcgUiBallLabelTemplate =
{
    .tileTag = TAG_TCG_UI_BALL_LABEL,
    .paletteTag = TAG_HEALTHBOX_PAL,
    .oam = &sTcgUiBallLabelOam,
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

// Hand view slot labels: one 32x16 dynamic tile sprite per card holds both the
// card code (top row) and its kind (bottom row). Kept as OAM so they slide
// with the hand background and can share the Bench healthbox text palette.
static const u8 sTcgHandSlotTextBlankGfx[16 * 32] = {0};
static const struct SpriteFrameImage sTcgHandSlotTextImages[] =
{
    { sTcgHandSlotTextBlankGfx, 0x200, FALSE },
};
static const struct OamData sTcgHandSlotTextOam =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x32),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(32x32),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};
static const struct SpriteTemplate sTcgHandSlotTextTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_HEALTHBOX_PAL,
    .oam = &sTcgHandSlotTextOam,
    .anims = NULL,
    .images = sTcgHandSlotTextImages,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};
static const u8 sTcgHandCancelTextBlankGfx[8 * 32] = {0};
static const struct SpriteFrameImage sTcgHandCancelTextImages[] =
{
    { sTcgHandCancelTextBlankGfx, 0x100, FALSE },
};
static const struct OamData sTcgHandCancelTextOam =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(32x16),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};
static const struct SpriteTemplate sTcgHandCancelTextTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_TCG_UI_PAL,
    .oam = &sTcgHandCancelTextOam,
    .anims = NULL,
    .images = sTcgHandCancelTextImages,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};
static const union TextColor sTcgHandTextColor =
{
    .background = 0,
    .foreground = 1,
    .shadow = 3,
    .accent = 0,
};
static const union TextColor sTcgHandCancelTextColor =
{
    .background = 0,
    .foreground = 1,
    .shadow = 6,
    .accent = 0,
};

static const union AnimCmd sTcgHandBallClosedAnim[] =
{
    ANIMCMD_FRAME(0, 0, FALSE, FALSE),
    ANIMCMD_END,
};
static const union AnimCmd sTcgHandBallOpenAnim[] =
{
    ANIMCMD_FRAME(16, 0, FALSE, FALSE),
    ANIMCMD_END,
};
static const union AnimCmd *const sTcgHandBallAnims[] =
{
    sTcgHandBallClosedAnim,
    sTcgHandBallOpenAnim,
};
static const struct OamData sTcgHandBallOam =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x32),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(32x32),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};
static const struct SpriteTemplate sTcgHandBallTemplate =
{
    .tileTag = TAG_TCG_UI_HAND_BALL,
    .paletteTag = TAG_TCG_UI_HAND_BALL,
    .oam = &sTcgHandBallOam,
    .anims = sTcgHandBallAnims,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static EWRAM_DATA struct
{
    u8 slotSprites[6];
    u8 handSprite;
    u8 endTurnSprite;
    u8 ballWindowSprite;
    u8 ballIconSprite;
    u8 ballLabelSprite;
    u16 ballIconItem;
    u8 ballBounce;
    u8 fingerSprite;
    u8 energySprites[2];
    u8 energyType[2];
    u8 energyRevealMask;
    u8 energySlideFrame[2];
    u8 focusKind;
    u8 focusSide;
    u8 focusSlot;
    bool8 initialized;
    bool8 boardActive;
    bool8 visible;
    bool8 cardOpen;
    bool8 cardMoveMode;
    bool8 cardMoveInfoOpen;
    bool8 cardDirty;
    u8 cardSlideAnim;
    s16 cardSlideVOFS;
    bool8 cardClosing;
    u8 cardDim;
    u8 cardDimTarget;
    u8 cardDimTimer;
    u8 cardDimApplied;
    bool8 cardDimActive;
    u8 cardSide;
    u8 cardSlot;
    bool8 cardHandMode;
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
    bool8 artFrontPic;
    u8 cardActionEnabledMask;
    bool8 cardRaiseUp;
    bool8 cardRaiseAnimating;
    s16 cardRaiseAnim;
    s16 cardRaiseFrom;
    s16 cardRaiseTo;
    u8 cardRaiseFrame;
    u8 cardSnapSprites[6];
    u8 cardSnapshotCount;
    u8 cardSnapshotSheets;
    bool8 cardScrollRaised;
    bool8 cardScrollCommit;
    bool8 cardTilemapPending;
    bool8 cardSnapshotDestroyPending;
    s16 cardScrollAnim;
    u8 selectionCursorActive;
    u8 selectionCursorSide;
    u8 selectionCursorSlot;
    bool8 msgUnderlayActive;
    bool8 msgUnderlayBottom;
    bool8 msgUnderlayMoveInfo;
    u8 msgTextX; // centered under-card notice x offset inside B_WIN_MSG
    u8 msgRectLeft;
    u8 msgRectTop;
    u8 msgRectRight;
    u8 msgRectBottom;
    bool8 msgClearPending;
    u8 msgClearDelay;
    bool8 backdropActive;
    u8 backdropFade;
    u8 yesNoCursor;
    bool8 yesNoActive;
    bool8 resumeBoardFocus;
    bool8 restoreCardFocusPending;
    bool8 resumeCardPending;
    bool8 resumeCardHandMode;
    bool8 resumeCardMoveMode;
    bool8 resumeCardMoveInfoOpen;
    u8 resumeCardSide;
    u8 resumeCardSlot;
    u8 resumeCardActionCount;
    u8 resumeCardActionEnabledMask;
    u8 resumeCardFocusKind;
    u8 resumeCardAction;
    u8 resumeCardMove;
} sTcgUi;

#define TCG_HAND_BG_TILE_BASE    0x20
#define TCG_HAND_BG_PAL_BANK     13
#define TCG_HAND_BG_MAP_ENTRIES  1024
#define TCG_HAND_BG_MAP_BYTES    0x1000

static EWRAM_DATA struct
{
    u8 anim;
    bool8 open;
    bool8 closing;
    bool8 interactive;
    bool8 mapLoaded;
    bool8 paletteSaved;
    bool8 bg1Configured;
    s16 slideOffset;
    u16 savedPal[3 * 16];
    u16 savedBg1Cnt;
} sTcgHandBg;

static EWRAM_DATA struct
{
    u8 slotSprite[TCG_HAND_MAX];
    u8 iconSprite[TCG_HAND_MAX];
    u8 textSprite[TCG_HAND_MAX];
    u8 cancelBallSprite;
    u8 cancelTextSprite;
    u8 focus;
    bool8 created;
} sTcgHandUi;

static EWRAM_DATA struct
{
    bool8 active;
    bool8 savedBg2Enabled;
    bool8 bg1Cleared;
    bool8 msgShadowActive;
    u8 msgShadowLeft;
    u8 msgShadowTop;
    u8 msgShadowRight;
    u8 msgShadowBottom;
    u16 scrollX;
    u16 scrollY;
    u16 savedBg2Cnt;
    u16 savedPal[16];
} sTcgBenchPattern;

static EWRAM_DATA bool8 sTcgUiStateReady;

static s16 TcgUi_CardRaisePx(void)
{
    return sTcgUi.cardRaiseAnim;
}

static u8 TcgUi_CardRaiseTiles(void)
{
    return sTcgUi.cardRaiseUp ? (TCG_UI_CARD_RAISE_PX / 8) : 0;
}

static void TcgUi_DestroyActionSnapshots(void);
static void TcgUi_CancelCardRaiseState(void);
static void TcgUi_FinishCardRaiseAnimation(void);
static void TcgUi_TickCardRaise(void);
static void TcgUi_ClearMoveInfoWindow(void);
static void TcgUi_HandBgCloseImmediate(void);
static void TcgUi_HandBgRestoreMapAndPalette(void);
static bool8 TcgUi_HandBgEnsureVisible(void);
static void TcgUi_HandUiDestroy(void);
static void TcgUi_HandUiCreate(void);
static void TcgUi_HandUiUpdatePositions(void);
static void TcgUi_HandUpdateCancelVisual(void);
static void TcgUi_HandUpdateFinger(bool8 snap);
static void TcgUi_OpenCardInternalEx(u8 side, u8 slot, bool8 animateSlide, bool8 handMode);
static void TcgUi_TickHandBackground(void);
static void TcgUi_TickBenchPattern(void);
static void TcgUi_BenchPatternStop(void);
static void TcgUi_BenchPatternUpdateMessageShadow(void);

static void TcgUi_ResetMessageWindowBottomGeometry(void)
{
    struct Window *win;

    if (B_WIN_MSG >= WINDOWS_MAX)
        return;
    win = &gWindows[B_WIN_MSG];
    win->window.tilemapLeft = 1;
    win->window.tilemapTop = 18;
    win->window.width = 23;
    win->window.height = 2;
}

static bool32 TcgUi_CanUseBallMenu(void);
static void TcgUi_SyncBallMenu(bool8 visible, s16 entranceOffset);
static void TcgUi_TickBallMenu(void);
// Full-screen capture Pokedex detour and the short epilogue after it use the
// classic non-TCG battle presentation. While set, VBlank and the battle text
// helpers must stop applying the TCG window/blend/shift overrides.
static EWRAM_DATA bool8 sTcgClassicCaptureEpilogue = FALSE;
// Set when the battle Bag is opened from a TCG battle. On return, a selected
// Poké Ball keeps the board/finger hidden during the throw/capture animation;
// cancelling the Bag or choosing another item restores the normal board.
static EWRAM_DATA bool8 sTcgBagMenuPending = FALSE;

static void TcgUi_EnsureState(void)
{
    u8 i;

    if (sTcgUiStateReady)
        return;
    for (i = 0; i < 6; i++)
        sTcgUi.slotSprites[i] = MAX_SPRITES;
    sTcgUi.handSprite = MAX_SPRITES;
    sTcgUi.endTurnSprite = MAX_SPRITES;
    sTcgUi.ballWindowSprite = MAX_SPRITES;
    sTcgUi.ballIconSprite = MAX_SPRITES;
    sTcgUi.ballLabelSprite = MAX_SPRITES;
    sTcgUi.ballIconItem = ITEM_NONE;
    sTcgUi.ballBounce = 0;
    sTcgUi.fingerSprite = MAX_SPRITES;
    sTcgUi.energySprites[0] = MAX_SPRITES;
    sTcgUi.energySprites[1] = MAX_SPRITES;
    sTcgUi.energyType[0] = 0xFF;
    sTcgUi.energyType[1] = 0xFF;
    sTcgUi.energyRevealMask = 0;
    sTcgUi.energySlideFrame[0] = TCG_UI_ENERGY_SLIDE_FRAMES;
    sTcgUi.energySlideFrame[1] = TCG_UI_ENERGY_SLIDE_FRAMES;
    sTcgUi.artSprite = MAX_SPRITES;
    sTcgUi.artCardId = 0;
    sTcgUi.artFrontPic = FALSE;
    sTcgUi.cardMoveInfoOpen = FALSE;
    sTcgUi.cardRaiseUp = FALSE;
    sTcgUi.cardRaiseAnimating = FALSE;
    sTcgUi.cardRaiseAnim = 0;
    sTcgUi.cardRaiseFrom = 0;
    sTcgUi.cardRaiseTo = 0;
    sTcgUi.cardRaiseFrame = 0;
    for (i = 0; i < 6; i++)
        sTcgUi.cardSnapSprites[i] = MAX_SPRITES;
    sTcgUi.cardSnapshotCount = 0;
    sTcgUi.cardSnapshotSheets = 0;
    sTcgUi.cardScrollRaised = FALSE;
    sTcgUi.cardScrollCommit = FALSE;
    sTcgUi.cardTilemapPending = FALSE;
    sTcgUi.cardSnapshotDestroyPending = FALSE;
    sTcgUi.cardScrollAnim = 0;
    sTcgUi.cardDirty = FALSE;
    sTcgUi.cardSlideAnim = INVALID_COMFY_ANIM;
    sTcgUi.cardSlideVOFS = 0;
    sTcgUi.cardClosing = FALSE;
    sTcgUi.cardDim = 0;
    sTcgUi.cardDimTarget = 0;
    sTcgUi.cardDimTimer = 0;
    sTcgUi.cardDimApplied = 0;
    sTcgUi.cardDimActive = FALSE;
    sTcgUi.resumeBoardFocus = FALSE;
    sTcgUi.restoreCardFocusPending = FALSE;
    sTcgHandBg.anim = INVALID_COMFY_ANIM;
    sTcgHandBg.open = FALSE;
    sTcgHandBg.closing = FALSE;
    sTcgHandBg.interactive = FALSE;
    sTcgHandBg.mapLoaded = FALSE;
    sTcgHandBg.paletteSaved = FALSE;
    sTcgHandBg.bg1Configured = FALSE;
    sTcgHandBg.slideOffset = 0;
    sTcgHandBg.savedBg1Cnt = 0;
    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        sTcgHandUi.slotSprite[i] = MAX_SPRITES;
        sTcgHandUi.iconSprite[i] = MAX_SPRITES;
        sTcgHandUi.textSprite[i] = MAX_SPRITES;
    }
    sTcgHandUi.cancelBallSprite = MAX_SPRITES;
    sTcgHandUi.cancelTextSprite = MAX_SPRITES;
    sTcgHandUi.focus = 0;
    sTcgHandUi.created = FALSE;
    sTcgUi.cardHandMode = FALSE;
    sTcgUi.resumeCardHandMode = FALSE;
    sTcgBenchPattern.active = FALSE;
    sTcgBenchPattern.savedBg2Enabled = FALSE;
    sTcgBenchPattern.bg1Cleared = FALSE;
    sTcgBenchPattern.msgShadowActive = FALSE;
    sTcgBenchPattern.scrollX = 0;
    sTcgBenchPattern.scrollY = 0;
    sTcgBenchPattern.savedBg2Cnt = 0;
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
    if (Tcg_IsWildBattle()
     && !TcgUi_LoadSheet(TAG_TCG_UI_BALL_WINDOW, sTcgBallWindowGfx, sizeof(sTcgBallWindowGfx)))
        return FALSE;
    if (Tcg_IsWildBattle()
     && !TcgUi_LoadSheet(TAG_TCG_UI_BALL_LABEL, sTcgUiBallLabelBlankGfx, sizeof(sTcgUiBallLabelBlankGfx)))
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

static void TcgUi_InitFingerComfyAnims(u8 spriteId)
{
    struct Sprite *sprite = &gSprites[spriteId];
    struct ComfyAnimSpringConfig cfg;

    // Same spring tuning as the reference TCG cursor: X uses the raw
    // mass/tension/friction values with the first-overshoot clamp, while Y
    // keeps the default Q_24_8 spring preset and settles softly.
    InitComfyAnimConfig_Spring(&cfg);
    cfg.from = Q_24_8(sprite->x);
    cfg.to = Q_24_8(sprite->x);
    cfg.mass = 100;
    cfg.tension = 80;
    cfg.friction = 1000;
    cfg.clampAfter = 1;
    sprite->data[0] = CreateComfyAnim_Spring(&cfg);

    InitComfyAnimConfig_Spring(&cfg);
    cfg.from = Q_24_8(sprite->y);
    cfg.to = Q_24_8(sprite->y);
    sprite->data[1] = CreateComfyAnim_Spring(&cfg);
}

static void TcgUi_FreeResources(void)
{
    u8 i;

    // Release both cursor springs even if ResetSpriteData already cleared the
    // sprite records (same teardown policy as the reference cursor).
    ReleaseComfyAnims();
    for (i = 0; i < 6; i++)
        TcgUi_DestroySprite(&sTcgUi.slotSprites[i]);
    TcgUi_DestroySprite(&sTcgUi.handSprite);
    TcgUi_DestroySprite(&sTcgUi.endTurnSprite);
    TcgUi_DestroySprite(&sTcgUi.ballWindowSprite);
    TcgUi_DestroySprite(&sTcgUi.ballIconSprite);
    TcgUi_DestroySprite(&sTcgUi.ballLabelSprite);
    TcgUi_DestroySprite(&sTcgUi.fingerSprite);
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
    {
        if (gSprites[sTcgUi.artSprite].oam.affineMode & ST_OAM_AFFINE_ON_MASK)
            FreeOamMatrix(gSprites[sTcgUi.artSprite].oam.matrixNum);
        TcgCardIcon_DestroyCardArtSprite(sTcgUi.artSprite, sTcgUi.artFrontPic);
    }
    sTcgUi.artSprite = MAX_SPRITES;
    sTcgUi.artCardId = 0;
    sTcgUi.artFrontPic = FALSE;
    for (i = 0; i < 2; i++)
        TcgUi_DestroySprite(&sTcgUi.energySprites[i]);
    FreeSpriteTilesByTag(TAG_TCG_UI_SLOT);
    FreeSpriteTilesByTag(TAG_TCG_UI_SLOT_BOTTOM);
    FreeSpriteTilesByTag(TAG_TCG_UI_HAND);
    FreeSpriteTilesByTag(TAG_TCG_UI_END_TURN);
    FreeSpriteTilesByTag(TAG_TCG_UI_BALL_WINDOW);
    FreeSpriteTilesByTag(TAG_TCG_UI_BALL_LABEL);
    FreeSpriteTilesByTag(TAG_TCG_UI_BALL_ICON);
    FreeSpritePaletteByTag(TAG_TCG_UI_BALL_ICON);
    sTcgUi.ballIconItem = ITEM_NONE;
    sTcgUi.ballBounce = 0;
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
    if (Tcg_IsWildBattle()
     && GetSpriteTileStartByTag(TAG_TCG_UI_BALL_WINDOW) != TAG_NONE
     && (sTcgUi.ballWindowSprite >= MAX_SPRITES || !gSprites[sTcgUi.ballWindowSprite].inUse))
    {
        sTcgUi.ballWindowSprite = CreateSprite(&sTcgUiBallWindowTemplate,
            TCG_UI_BALL_MENU_SPRITE_X, TCG_UI_TOP_SLOT_Y, 1);
        if (sTcgUi.ballWindowSprite < MAX_SPRITES)
        {
            gSprites[sTcgUi.ballWindowSprite].invisible = TRUE;
            gSprites[sTcgUi.ballWindowSprite].oam.priority = 1;
            gSprites[sTcgUi.ballWindowSprite].subpriority = 3;
            gSprites[sTcgUi.ballWindowSprite].x2 = 0;
            gSprites[sTcgUi.ballWindowSprite].y2 = 0;
            TcgBattleUi_SetBallMenuArrows(FALSE);
        }
    }
    if (Tcg_IsWildBattle()
     && GetSpriteTileStartByTag(TAG_TCG_UI_BALL_LABEL) != TAG_NONE
     && (sTcgUi.ballLabelSprite >= MAX_SPRITES || !gSprites[sTcgUi.ballLabelSprite].inUse))
    {
        sTcgUi.ballLabelSprite = CreateSprite(&sTcgUiBallLabelTemplate,
            TCG_UI_BALL_LABEL_X, TCG_UI_BALL_LABEL_Y, 1);
        if (sTcgUi.ballLabelSprite < MAX_SPRITES)
        {
            struct Sprite *label = &gSprites[sTcgUi.ballLabelSprite];

            label->invisible = TRUE;
            label->oam.priority = 1;
            label->subpriority = 1;
            label->x2 = 0;
            label->y2 = 0;
            CpuFill32(0, (void *)(OBJ_VRAM0 + label->oam.tileNum * TILE_SIZE_4BPP),
                8 * TILE_SIZE_4BPP);
            label->data[1] = SPRITE_NONE;
            label->data[2] = SPRITE_NONE;
            AddSpriteTextPrinterParameterized6(sTcgUi.ballLabelSprite,
                FONT_SMALL_NARROWER, 0, 1, 0, 0, sTcgBallLabelColor, 0,
                sText_BallLabel);
        }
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
            TcgUi_InitFingerComfyAnims(sTcgUi.fingerSprite);
        }
    }
    sTcgUi.initialized = TRUE;
}

static void TcgUi_SetFingerSpring(struct Sprite *sprite, u8 axis, s16 value, bool8 snap)
{
    u32 animId = sprite->data[axis];
    struct ComfyAnim *anim;

    if (animId >= NUM_COMFY_ANIMS)
        return;
    anim = &gComfyAnims[animId];
    if (snap)
    {
        anim->config.data.spring.from = Q_24_8(value);
        anim->config.data.spring.to = Q_24_8(value);
        anim->position = Q_24_8(value);
        anim->velocity = 0;
        anim->completed = FALSE;
        anim->state.springState.overshootCount = 0;
    }
    else
    {
        anim->config.data.spring.to = Q_24_8(value);
    }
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
        struct Sprite *sprite = &gSprites[sTcgUi.fingerSprite];

        TcgUi_SetFingerSpring(sprite, 0, x, snap);
        TcgUi_SetFingerSpring(sprite, 1, y, snap);
        // Top-strip targets (rival Bench slots and END TURN) use the same
        // reversed pose as the storage system's top buttons: the hand flips
        // vertically so it points down at the option from above.
        sprite->vFlip = (y <= TCG_UI_TOP_SLOT_Y + 5) ? TRUE : FALSE;
        if (snap || sprite->data[0] >= NUM_COMFY_ANIMS
         || sprite->data[1] >= NUM_COMFY_ANIMS)
        {
            sprite->x = x;
            sprite->y = y;
        }
        sprite->invisible = !sTcgUi.boardActive && !sTcgUi.cardOpen
            && !sTcgUi.yesNoActive && !sTcgUi.selectionCursorActive;
    }
}

static void SpriteCB_TcgUiFinger(struct Sprite *sprite)
{
    // The reference cursor is driven by two ComfyAnim springs advanced once
    // per frame by BattleMainCB1; ReadComfyAnimValueSmooth rounds the Q_24_8
    // position to the nearest pixel so long moves glide smoothly.
    if (sprite->data[0] < NUM_COMFY_ANIMS)
        sprite->x = ReadComfyAnimValueSmooth(&gComfyAnims[sprite->data[0]]);
    if (sprite->data[1] < NUM_COMFY_ANIMS)
        sprite->y = ReadComfyAnimValueSmooth(&gComfyAnims[sprite->data[1]]);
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
        // BAG and RUN stay 70 px apart (the original 6 px gap between their
        // 64 px slots). Centring them between the 51 px quick-ball card
        // (x=0..50) and the END TURN card (x=211..235) leaves equal 13 px
        // gaps on both outer sides: quick-ball -> BAG and RUN -> END TURN.
        static const s16 sWild[2] = {96, 166};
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
    if (kind == TCG_UI_TARGET_BALL_MENU)
        return TcgUi_CanUseBallMenu();
    if (kind != TCG_UI_TARGET_FIELD)
        return FALSE;
    if (side >= NUM_BATTLE_SIDES || slot > 3)
        return FALSE;
    if (side == B_SIDE_PLAYER)
    {
        // The active slot is always focusable even when empty/not placed yet so
        // the player can receive the existing "No Active" message. Empty bench
        // slots are focusable too so the finger can visit them; confirming an
        // empty slot just plays the failure beep.
        if (slot == 0)
            return (gTcgBattleState.phase != TCG_PHASE_INTRO)
                || gTcgBattleState.opponentActiveRevealed
                || gTcgBattleState.opponentOpeningTurnActive;
        return TRUE;
    }
    if (slot == 0)
        return TcgUi_SlotHasPokemon(side, 0);
    if (Tcg_IsWildBattle())
        return slot <= 2;
    return gTcgBattleState.opponentActiveRevealed;
}

static bool8 TcgUi_ActiveSpriteTarget(u8 side, s16 *x, s16 *y)
{
    // Fixed anchors over the two active battle-sprite positions. Using the
    // slot anchors (not the species-specific sprite centre) keeps the cursor
    // at the same height for the opening trainer backsprite, small sprites
    // and the largest 64x64 battler sprites.
    if (side == B_SIDE_PLAYER)
    {
        *x = 72;
        *y = 74;
    }
    else
    {
        *x = 176;
        *y = 38;
    }
    return TRUE;
}

static void TcgUi_FieldSlotPosition(u8 side, u8 slot, s16 *x, s16 *y)
{
    if (slot == 0)
    {
        if (TcgUi_ActiveSpriteTarget(side, x, y))
            return;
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
        // Board slots use the reference hover anchors: top strip targets sit
        // lower inside the card (flipped hand) and bottom strip targets sit
        // at the card's top edge.
        *x = TcgBattleUi_GetBenchSlotCenterX(side, slot);
        *y = TcgUi_SideIsPlayer(side)
            ? TCG_UI_BOTTOM_SLOT_Y - 16
            : TCG_UI_TOP_SLOT_Y + 5;
    }
}

static void TcgUi_TargetPosition(u8 kind, u8 side, u8 slot, s16 *x, s16 *y)
{
    if (kind == TCG_UI_TARGET_HAND)
    {
        *x = TCG_UI_HAND_X;
        *y = TCG_UI_BOTTOM_SLOT_Y - 16;
    }
    else if (kind == TCG_UI_TARGET_END_TURN)
    {
        *x = TCG_UI_END_TURN_X;
        *y = TCG_UI_TOP_SLOT_Y + 5;
    }
    else if (kind == TCG_UI_TARGET_BALL_MENU)
    {
        *x = TCG_UI_BALL_MENU_X;
        *y = TCG_UI_TOP_SLOT_Y + 5;
    }
    else
    {
        TcgUi_FieldSlotPosition(side, slot, x, y);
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
    TcgUi_HandBgCloseImmediate();
    TcgUi_BenchPatternStop();
    TcgUi_CancelCardRaiseState();
    sTcgClassicCaptureEpilogue = FALSE;
    sTcgBagMenuPending = FALSE;
    if (sTcgUi.initialized || sTcgUi.fingerSprite != MAX_SPRITES
     || sTcgUi.handSprite != MAX_SPRITES || sTcgUi.slotSprites[0] != MAX_SPRITES)
        TcgUi_FreeResources();
    sTcgUi.focusKind = TCG_UI_TARGET_NONE;
    sTcgUi.focusSide = 0;
    sTcgUi.focusSlot = 0;
    sTcgUi.fingerX = 0;
    sTcgUi.fingerY = 0;
    sTcgUi.fingerTargetX = 0;
    sTcgUi.fingerTargetY = 0;
    sTcgUi.resumeBoardFocus = FALSE;
    sTcgUi.selectionCursorActive = FALSE;
    sTcgUi.selectionCursorSide = 0;
    sTcgUi.selectionCursorSlot = 0;
    sTcgUi.cardOpen = FALSE;
    sTcgUi.cardHandMode = FALSE;
    sTcgUi.cardMoveMode = FALSE;
    sTcgUi.cardMoveInfoOpen = FALSE;
    sTcgUi.cardRaiseUp = FALSE;
    sTcgUi.cardRaiseAnimating = FALSE;
    sTcgUi.cardRaiseAnim = 0;
    sTcgUi.cardRaiseFrom = 0;
    sTcgUi.cardRaiseTo = 0;
    sTcgUi.cardRaiseFrame = 0;
    sTcgUi.cardSnapshotCount = 0;
    sTcgUi.cardSnapshotSheets = 0;
    sTcgUi.cardScrollRaised = FALSE;
    sTcgUi.cardScrollCommit = FALSE;
    sTcgUi.cardTilemapPending = FALSE;
    sTcgUi.cardSnapshotDestroyPending = FALSE;
    sTcgUi.cardScrollAnim = 0;
    sTcgUi.cardDirty = FALSE;
    sTcgUi.cardSlideAnim = INVALID_COMFY_ANIM;
    sTcgUi.cardSlideVOFS = 0;
    sTcgUi.cardClosing = FALSE;
    sTcgUi.cardDim = 0;
    sTcgUi.cardDimTarget = 0;
    sTcgUi.cardDimTimer = 0;
    sTcgUi.cardDimApplied = 0;
    sTcgUi.cardDimActive = FALSE;
    sTcgUi.msgUnderlayActive = FALSE;
    sTcgUi.msgUnderlayBottom = FALSE;
    sTcgUi.msgUnderlayMoveInfo = FALSE;
    sTcgUi.msgRectLeft = 0;
    sTcgUi.msgRectTop = 0;
    sTcgUi.msgRectRight = 0;
    sTcgUi.msgRectBottom = 0;
    sTcgUi.msgClearPending = FALSE;
    sTcgUi.msgClearDelay = 0;
    sTcgUi.backdropActive = FALSE;
    sTcgUi.backdropFade = 0;
    sTcgUi.restoreCardFocusPending = FALSE;
    sTcgUi.resumeCardPending = FALSE;
    sTcgUi.resumeCardHandMode = FALSE;
    sTcgUi.resumeCardMoveMode = FALSE;
    sTcgUi.resumeCardMoveInfoOpen = FALSE;
    sTcgUi.energyRevealMask = 0;
    sTcgUi.energySlideFrame[0] = TCG_UI_ENERGY_SLIDE_FRAMES;
    sTcgUi.energySlideFrame[1] = TCG_UI_ENERGY_SLIDE_FRAMES;
    sTcgUi.yesNoActive = FALSE;
    sTcgUi.yesNoCursor = 0;
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        // Battle teardown runs after the fading screen is black. Release the
        // backdrop blend now so no bench shadow lingers into the overworld.
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 0);
    }
}

void TcgBattleUi_ResetForMenu(void)
{
    TcgUi_EnsureState();
    TcgUi_HandBgCloseImmediate();
    TcgUi_BenchPatternStop();
    TcgUi_CancelCardRaiseState();
    if (sTcgUi.initialized || sTcgUi.fingerSprite != MAX_SPRITES
     || sTcgUi.handSprite != MAX_SPRITES || sTcgUi.slotSprites[0] != MAX_SPRITES)
        TcgUi_FreeResources();
    sTcgUi.boardActive = FALSE;
    sTcgUi.selectionCursorActive = FALSE;
    sTcgUi.selectionCursorSide = 0;
    sTcgUi.selectionCursorSlot = 0;
    sTcgUi.cardOpen = FALSE;
    sTcgUi.cardHandMode = FALSE;
    sTcgUi.cardMoveMode = FALSE;
    sTcgUi.cardMoveInfoOpen = FALSE;
    sTcgUi.cardRaiseUp = FALSE;
    sTcgUi.cardRaiseAnimating = FALSE;
    sTcgUi.cardRaiseAnim = 0;
    sTcgUi.cardRaiseFrom = 0;
    sTcgUi.cardRaiseTo = 0;
    sTcgUi.cardRaiseFrame = 0;
    sTcgUi.cardSnapshotCount = 0;
    sTcgUi.cardSnapshotSheets = 0;
    sTcgUi.cardScrollRaised = FALSE;
    sTcgUi.cardScrollCommit = FALSE;
    sTcgUi.cardTilemapPending = FALSE;
    sTcgUi.cardSnapshotDestroyPending = FALSE;
    sTcgUi.cardScrollAnim = 0;
    sTcgUi.cardDirty = FALSE;
    sTcgUi.cardSlideAnim = INVALID_COMFY_ANIM;
    sTcgUi.cardSlideVOFS = 0;
    sTcgUi.cardClosing = FALSE;
    sTcgUi.cardDim = 0;
    sTcgUi.cardDimTarget = 0;
    sTcgUi.cardDimTimer = 0;
    sTcgUi.cardDimApplied = 0;
    sTcgUi.cardDimActive = FALSE;
    sTcgUi.msgUnderlayActive = FALSE;
    sTcgUi.msgUnderlayBottom = FALSE;
    sTcgUi.msgUnderlayMoveInfo = FALSE;
    sTcgUi.msgRectLeft = 0;
    sTcgUi.msgRectTop = 0;
    sTcgUi.msgRectRight = 0;
    sTcgUi.msgRectBottom = 0;
    sTcgUi.msgClearPending = FALSE;
    sTcgUi.msgClearDelay = 0;
    sTcgUi.yesNoActive = FALSE;
    sTcgUi.yesNoCursor = 0;
    sTcgUi.restoreCardFocusPending = FALSE;
    // Keep backdropActive/backdropFade, focus and the finger anchors across
    // the Hand/Deck/Bag reshow. The battle screen is rebuilt from scratch, but
    // the bench darkening must stay at its current strength (no fade replay)
    // and OpenBoard must restore the finger on the same target without sliding
    // in from the freshly-created sprite anchor.
    sTcgUi.resumeBoardFocus = (sTcgUi.focusKind != TCG_UI_TARGET_NONE);
}

void TcgBattleUi_PreloadBattleStart(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    TcgUi_EnsureState();
    // Build the complete board overlay (slot cards, HAND/END TURN buttons,
    // finger and energy slots) and bench frames before the opening intro
    // animation starts, so the first reveal only toggles visibility and plays
    // the entrance animation instead of allocating sprites mid-reveal.
    TcgUi_EnsureSprites();
    TcgBench_PreloadBattleStart();
    TcgBattleUi_Refresh();
}

void TcgBattleUi_OpenBoard(void)
{
    bool8 resumeFocus;

    if (!TcgBattleUi_IsShiftedBattle())
        return;
    // Returning to the interactive board retires any held message immediately
    // so stale prompt text never sits over the fresh cursor.
    TcgBattleUi_FlushPendingMessageClear();
    TcgUi_EnsureSprites();
    if (sTcgUi.boardActive)
    {
        // The board was already restored during the reshow (so the cursor is
        // visible through the fade-in); keep its preserved focus untouched.
        TcgBattleUi_Refresh();
        return;
    }
    sTcgUi.boardActive = TRUE;
    sTcgUi.selectionCursorActive = FALSE;
    resumeFocus = sTcgUi.resumeBoardFocus;
    sTcgUi.resumeBoardFocus = FALSE;
    if (sTcgUi.restoreCardFocusPending)
    {
        sTcgUi.restoreCardFocusPending = FALSE;
        if (!TcgUi_IsTargetFocusable(sTcgUi.focusKind, sTcgUi.focusSide, sTcgUi.focusSlot))
            TcgUi_SetDefaultFocus();
        // Returning from the card viewer: glide from the card action button
        // back to the field slot that opened the card instead of snapping or
        // resetting to the Active.
        TcgUi_UpdateFocusFinger(FALSE);
    }
    else if (resumeFocus)
    {
        if (!TcgUi_IsTargetFocusable(sTcgUi.focusKind, sTcgUi.focusSide, sTcgUi.focusSlot))
            TcgUi_SetDefaultFocus();
        // Menu reshow: put the finger right back on the preserved target, with
        // no glide from the sprite creation anchor (120, 80).
        TcgUi_UpdateFocusFinger(TRUE);
    }
    else
    {
        TcgUi_SetDefaultFocus();
        // Glide to the board focus instead of snapping: when the card viewer just
        // closed, the finger must travel smoothly from the card button back to
        // the field slot rather than teleporting.
        TcgUi_UpdateFocusFinger(FALSE);
    }
    TcgBattleUi_Refresh();
}

void TcgBattleUi_CloseBoard(void)
{
    sTcgUi.boardActive = FALSE;
    TcgBattleUi_SetBallMenuArrows(FALSE);
    if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
        gSprites[sTcgUi.fingerSprite].invisible = TRUE;
}

void TcgBattleUi_MarkBagMenuOpened(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        sTcgBagMenuPending = TRUE;
}

bool32 TcgBattleUi_ShouldShowBoardAfterMenu(void)
{
    // A Trainer card being played from Hand keeps the board/finger hidden
    // through its play message, animation and effect; TcgFlow_ReturnToMainMenu
    // reopens the board once the card has resolved.
    if (gTcgBattleState.pendingTrainerCard != 0)
        return FALSE;
    if (!sTcgBagMenuPending)
        return TRUE;
    sTcgBagMenuPending = FALSE;
    // Any battle item selected from the Bag hides the finger while it is used
    // (balls, potions, etc.). Cancelling the Bag leaves ItemId as ITEM_NONE and
    // restores the board normally.
    if (gSpecialVar_ItemId != ITEM_NONE
     && GetItemBattleUsage(gSpecialVar_ItemId) != 0)
        return FALSE;
    return TRUE;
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

static bool8 TcgUi_TryMoveFocus(u8 kind, u8 side, u8 slot)
{
    if (!TcgUi_IsTargetFocusable(kind, side, slot))
        return FALSE;
    sTcgUi.focusKind = kind;
    sTcgUi.focusSide = side;
    sTcgUi.focusSlot = slot;
    TcgUi_UpdateFocusFinger(FALSE);
    return TRUE;
}

bool32 TcgBattleUi_MoveFocusToEndTurn(void)
{
    if (!sTcgUi.boardActive
     || sTcgUi.fingerSprite >= MAX_SPRITES
     || !gSprites[sTcgUi.fingerSprite].inUse
     || gSprites[sTcgUi.fingerSprite].invisible)
        return FALSE;
    sTcgUi.focusKind = TCG_UI_TARGET_END_TURN;
    sTcgUi.focusSide = 0;
    sTcgUi.focusSlot = 0;
    TcgUi_UpdateFocusFinger(FALSE);
    return TRUE;
}

void TcgBattleUi_MoveFocus(u8 direction)
{
    u8 kind = sTcgUi.focusKind;
    u8 side = sTcgUi.focusSide;
    u8 slot = sTcgUi.focusSlot;
    u8 oppBench = Tcg_IsWildBattle() ? 2 : 3;

    if (!sTcgUi.boardActive)
        return;

    if (kind == TCG_UI_TARGET_BALL_MENU)
    {
        if (direction == DPAD_RIGHT)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 1);
        else if (direction == DPAD_DOWN)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 0);
        return;
    }

    if (kind == TCG_UI_TARGET_HAND)
    {
        if (direction == DPAD_UP)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 0);
        else if (direction == DPAD_RIGHT)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 1);
        return;
    }

    if (kind == TCG_UI_TARGET_END_TURN)
    {
        if (direction == DPAD_DOWN)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 0);
        else if (direction == DPAD_LEFT)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, oppBench);
        return;
    }

    if (kind != TCG_UI_TARGET_FIELD)
        return;

    if (side == B_SIDE_PLAYER)
    {
        if (slot == 0)
        {
            if (direction == DPAD_UP)
                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 1);
            else if (direction == DPAD_DOWN)
                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 1);
            else if (direction == DPAD_LEFT)
                TcgUi_TryMoveFocus(TCG_UI_TARGET_HAND, 0, 0);
            else if (direction == DPAD_RIGHT)
                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 0);
        }
        else if (direction == DPAD_UP)
        {
            if (slot == 1)
                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 0);
            else
                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 0);
        }
        else if (direction == DPAD_LEFT)
        {
            if (slot == 1)
                TcgUi_TryMoveFocus(TCG_UI_TARGET_HAND, 0, 0);
            else
                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, slot - 1);
        }
        else if (direction == DPAD_RIGHT && slot < 3)
        {
            // The last player bench slot does not wrap to END TURN.
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, slot + 1);
        }
    }
    else if (slot == 0)
    {
        if (direction == DPAD_UP)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, oppBench);
        else if (direction == DPAD_DOWN)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 3);
        else if (direction == DPAD_LEFT)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 0);
        else if (direction == DPAD_RIGHT)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_END_TURN, 0, 0);
    }
    else if (direction == DPAD_DOWN)
    {
        if (Tcg_IsWildBattle())
        {
            // Wild shortcut cards: BAG (slot 1) drops to the player's Active,
            // RUN (slot 2) drops to the wild Pokémon's Active slot.
            if (slot == 2)
                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 0);
            else
                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 0);
        }
        else if (slot == oppBench)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 0);
        else
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 0);
    }
    else if (direction == DPAD_LEFT)
    {
        // The first rival slot does not wrap to HAND.
        // In a wild battle it sits left of BAG, where the ball menu is.
        if (slot == 1 && Tcg_IsWildBattle())
            TcgUi_TryMoveFocus(TCG_UI_TARGET_BALL_MENU, 0, 0);
        else if (slot > 1)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, slot - 1);
    }
    else if (direction == DPAD_RIGHT)
    {
        if (slot < oppBench)
            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, slot + 1);
        else
            TcgUi_TryMoveFocus(TCG_UI_TARGET_END_TURN, 0, 0);
    }
}

static bool8 TcgUi_EnergyIconAvailable(u8 side, u8 *outType)
{
    u8 type = gTcgBattleState.lastGeneratedEnergyType[side];

    if (outType != NULL)
        *outType = type;
    return TcgBattleUi_IsShiftedBattle()
        && gTcgBattleState.energyAvailable[side]
        && type < NUM_ENERGY_TYPES
        && gTcgBattleState.phase == TCG_PHASE_BATTLE;
}

static void TcgUi_EnergyIconPosition(u8 side, s16 *x, s16 *y)
{
    s16 targetX = (side == B_SIDE_PLAYER) ? TCG_UI_ENERGY_PLAYER_X : TCG_UI_ENERGY_OPP_X;
    u8 frame = sTcgUi.energySlideFrame[side];

    if (frame < TCG_UI_ENERGY_SLIDE_FRAMES)
    {
        // Slide in from the screen edge on the card's side: the player icon
        // enters from the right edge, the rival icon from the left edge.
        s32 startX = (side == B_SIDE_PLAYER) ? (DISPLAY_WIDTH + 8) : -8;
        s32 dist = startX - targetX;
        s32 remaining = TCG_UI_ENERGY_SLIDE_FRAMES - frame;
        targetX += (s16)(dist * remaining * remaining
            / (TCG_UI_ENERGY_SLIDE_FRAMES * TCG_UI_ENERGY_SLIDE_FRAMES));
    }
    *x = targetX;
    *y = (side == B_SIDE_PLAYER) ? TCG_UI_ENERGY_PLAYER_Y : TCG_UI_ENERGY_OPP_Y;
}

static void TcgUi_ShowEnergyIcon(u8 side)
{
    u8 spriteId = sTcgUi.energySprites[side];
    u8 type;
    bool8 available = TcgUi_EnergyIconAvailable(side, &type);
    bool8 revealed = available && (sTcgUi.energyRevealMask & (1u << side)) != 0;

    if (!available)
    {
        sTcgUi.energyRevealMask &= ~(1u << side);
        sTcgUi.energySlideFrame[side] = TCG_UI_ENERGY_SLIDE_FRAMES;
    }
    if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
        return;
    if (!revealed)
    {
        gSprites[spriteId].invisible = TRUE;
        gSprites[spriteId].y2 = 0;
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
    {
        s16 x, y;

        TcgUi_EnergyIconPosition(side, &x, &y);
        gSprites[spriteId].x = x;
        gSprites[spriteId].y = y;
    }
    gSprites[spriteId].x2 = 0;
    // Mirror the active's turn bounce on the player's generated Energy icon
    // (the right-side Energy Zone badge). Reading the healthbox/battler bounce
    // offset keeps the Energy icon perfectly in phase with the Active and its
    // healthbox and makes it stop as soon as their bounce ends.
    if (side == B_SIDE_PLAYER && gBattleSpritesDataPtr != NULL)
    {
        enum BattlerId playerBattler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        u8 healthboxId = gHealthboxSpriteIds[playerBattler];
        u8 battlerId = gBattlerSpriteIds[playerBattler];

        if (gBattleSpritesDataPtr->healthBoxesData[playerBattler].healthboxIsBouncing
         && healthboxId < MAX_SPRITES && gSprites[healthboxId].inUse)
            gSprites[spriteId].y2 = gSprites[healthboxId].y2;
        else if (gBattleSpritesDataPtr->healthBoxesData[playerBattler].battlerIsBouncing
              && battlerId < MAX_SPRITES && gSprites[battlerId].inUse)
            gSprites[spriteId].y2 = gSprites[battlerId].y2;
        else
            gSprites[spriteId].y2 = 0;
    }
    else
    {
        gSprites[spriteId].y2 = 0;
    }
    gSprites[spriteId].oam.priority = 1;
    gSprites[spriteId].subpriority = 0;
    gSprites[spriteId].invisible = FALSE;
}

void TcgBattleUi_RevealGeneratedEnergy(u8 side)
{
    if (side >= NUM_BATTLE_SIDES || !(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    TcgUi_EnsureState();
    TcgUi_EnsureSprites();
    sTcgUi.energyRevealMask |= (1u << side);
    sTcgUi.energySlideFrame[side] = 0;
    TcgUi_ShowEnergyIcon(side);
}

void TcgBattleUi_ResetGeneratedEnergyIcon(u8 side)
{
    if (side >= NUM_BATTLE_SIDES)
        return;
    TcgUi_EnsureState();
    sTcgUi.energyRevealMask &= ~(1u << side);
    sTcgUi.energySlideFrame[side] = TCG_UI_ENERGY_SLIDE_FRAMES;
    if (sTcgUi.energySprites[side] < MAX_SPRITES
     && gSprites[sTcgUi.energySprites[side]].inUse)
        gSprites[sTcgUi.energySprites[side]].invisible = TRUE;
    sTcgUi.energyType[side] = 0xFF;
}

static void TcgUi_TickEnergyIcons(void)
{
    u8 side;

    for (side = 0; side < NUM_BATTLE_SIDES; side++)
    {
        if (sTcgUi.energyRevealMask & (1u << side))
        {
            if (sTcgUi.energySlideFrame[side] < TCG_UI_ENERGY_SLIDE_FRAMES)
                sTcgUi.energySlideFrame[side]++;
        }
        TcgUi_ShowEnergyIcon(side);
    }
}

static void TcgUi_UpdateCardFinger(bool8 snap);
static void TcgUi_TickCardDim(void);
static void TcgUi_FinishCardCloseAnimation(void);
static void TcgUi_DrawCard(void);
static void TcgUi_UpdateCardFinger(bool8 snap);
static void TcgUi_ClearMoveInfoWindow(void);
static void TcgUi_PrepareMoveInfoWindow(void);
static void TcgUi_DrawCardMoveInfoWindow(void);
static void TcgUi_FinishCardRaiseLayout(bool8 up);

static void TcgUi_MarkCardDirty(void)
{
    if (sTcgUi.cardOpen)
        sTcgUi.cardDirty = TRUE;
}

void TcgBattleUi_FlushCardDraw(void)
{
    if (sTcgUi.cardOpen && sTcgUi.cardDirty)
    {
        TcgUi_DrawCard();
        TcgUi_UpdateCardFinger(FALSE);
    }
}

bool32 TcgBattleUi_IsBallMenuAvailable(void)
{
    return TcgUi_CanUseBallMenu();
}

static bool32 TcgUi_CanUseBallMenu(void)
{
    u16 firstBall;

    if (!Tcg_IsWildBattle())
        return FALSE;
    if (gBallToDisplay != ITEM_NONE && CheckBagHasItem(gBallToDisplay, 1))
        return CanThrowLastUsedBall();
    // The last thrown ball ran out: fall back to the first ball in the bag
    // exactly like the vanilla last-used-ball menu does.
    firstBall = GetBagItemId(POCKET_POKE_BALLS, 0);
    if (firstBall == ITEM_NONE)
    {
        gBallToDisplay = ITEM_NONE;
        return FALSE;
    }
    CompactItemsInBagPocket(POCKET_POKE_BALLS);
    firstBall = GetBagItemId(POCKET_POKE_BALLS, 0);
    if (firstBall != ITEM_NONE)
        gBallToDisplay = firstBall;
    return gBallToDisplay != ITEM_NONE && CanThrowLastUsedBall();
}

void TcgBattleUi_SetBallMenuArrows(bool8 show)
{
    u8 paletteNum;
    u32 base;
    // Hidden arrows blend into the new quick-ball panel fill (palette index 4,
    // the same background colour used by the rival BAG/RUN slots).
    u16 arrow = show ? sTcgUiPalette[10] : sTcgUiPalette[4];
    u16 outline = show ? sTcgUiPalette[11] : sTcgUiPalette[4];

    if (sTcgUi.ballWindowSprite >= MAX_SPRITES
     || !gSprites[sTcgUi.ballWindowSprite].inUse)
        return;
    paletteNum = gSprites[sTcgUi.ballWindowSprite].oam.paletteNum;
    if (paletteNum >= 16)
        return;
    base = (16 + paletteNum) * 16;
    gPlttBufferUnfaded[base + 10] = arrow;
    gPlttBufferFaded[base + 10] = arrow;
    gPlttBufferUnfaded[base + 11] = outline;
    gPlttBufferFaded[base + 11] = outline;
}

static void TcgUi_SyncBallLabel(bool32 show, s16 entranceOffset)
{
    struct Sprite *label;
    u8 healthPal;

    if (sTcgUi.ballLabelSprite >= MAX_SPRITES
     || !gSprites[sTcgUi.ballLabelSprite].inUse)
        return;
    label = &gSprites[sTcgUi.ballLabelSprite];
    healthPal = IndexOfSpritePaletteTag(TAG_HEALTHBOX_PAL);
    if (!show || healthPal == 0xFF)
    {
        label->invisible = TRUE;
        return;
    }
    label->x = TCG_UI_BALL_LABEL_X;
    label->y = TCG_UI_BALL_LABEL_Y + entranceOffset;
    label->x2 = 0;
    label->y2 = 0;
    label->oam.priority = 1;
    label->subpriority = 1;
    label->oam.paletteNum = healthPal;
    label->invisible = FALSE;
}

void TcgBattleUi_BounceBallMenuIcon(void)
{
    sTcgUi.ballBounce = 8;
}

static void TcgUi_SyncBallMenu(bool8 visible, s16 entranceOffset)
{
    bool32 show = visible && TcgUi_CanUseBallMenu();
    s16 bounce = (sTcgUi.ballBounce > 0) ? -2 : 0;

    if (sTcgUi.ballWindowSprite >= MAX_SPRITES
     || !gSprites[sTcgUi.ballWindowSprite].inUse)
        show = FALSE;
    if (!show)
    {
        if (sTcgUi.ballWindowSprite < MAX_SPRITES && gSprites[sTcgUi.ballWindowSprite].inUse)
            gSprites[sTcgUi.ballWindowSprite].invisible = TRUE;
        if (sTcgUi.ballIconSprite < MAX_SPRITES && gSprites[sTcgUi.ballIconSprite].inUse)
            gSprites[sTcgUi.ballIconSprite].invisible = TRUE;
        TcgUi_SyncBallLabel(FALSE, entranceOffset);
        return;
    }

    gSprites[sTcgUi.ballWindowSprite].x = TCG_UI_BALL_MENU_SPRITE_X;
    gSprites[sTcgUi.ballWindowSprite].y = TCG_UI_TOP_SLOT_Y + entranceOffset;
    gSprites[sTcgUi.ballWindowSprite].x2 = 0;
    gSprites[sTcgUi.ballWindowSprite].y2 = 0;
    gSprites[sTcgUi.ballWindowSprite].oam.priority = 1;
    gSprites[sTcgUi.ballWindowSprite].subpriority = 3;
    gSprites[sTcgUi.ballWindowSprite].invisible = FALSE;

    if (sTcgUi.ballIconItem != gBallToDisplay
     || sTcgUi.ballIconSprite >= MAX_SPRITES
     || !gSprites[sTcgUi.ballIconSprite].inUse)
    {
        if (sTcgUi.ballIconSprite < MAX_SPRITES && gSprites[sTcgUi.ballIconSprite].inUse)
            DestroySprite(&gSprites[sTcgUi.ballIconSprite]);
        FreeSpriteTilesByTag(TAG_TCG_UI_BALL_ICON);
        FreeSpritePaletteByTag(TAG_TCG_UI_BALL_ICON);
        sTcgUi.ballIconSprite = AddItemIconSprite(TAG_TCG_UI_BALL_ICON,
            TAG_TCG_UI_BALL_ICON, gBallToDisplay);
        sTcgUi.ballIconItem = (sTcgUi.ballIconSprite < MAX_SPRITES)
            ? gBallToDisplay : ITEM_NONE;
    }
    if (sTcgUi.ballIconSprite < MAX_SPRITES && gSprites[sTcgUi.ballIconSprite].inUse)
    {
        gSprites[sTcgUi.ballIconSprite].x = TCG_UI_BALL_ICON_X;
        gSprites[sTcgUi.ballIconSprite].y = TCG_UI_BALL_ICON_Y + entranceOffset + bounce;
        gSprites[sTcgUi.ballIconSprite].x2 = 0;
        gSprites[sTcgUi.ballIconSprite].y2 = 0;
        gSprites[sTcgUi.ballIconSprite].oam.priority = 1;
        gSprites[sTcgUi.ballIconSprite].subpriority = 2;
        gSprites[sTcgUi.ballIconSprite].invisible = FALSE;
    }
    TcgUi_SyncBallLabel(TRUE, entranceOffset);
}

static void TcgUi_TickBallMenu(void)
{
    s16 entrance;
    s16 bounce;

    if (sTcgUi.ballBounce > 0)
        sTcgUi.ballBounce--;
    if (!TcgBench_IsVisible(B_SIDE_PLAYER) || !Tcg_IsWildBattle())
        return;
    if (sTcgUi.ballWindowSprite >= MAX_SPRITES
     || !gSprites[sTcgUi.ballWindowSprite].inUse
     || gSprites[sTcgUi.ballWindowSprite].invisible)
        return;
    entrance = TcgBench_GetEntranceOffset(B_SIDE_OPPONENT);
    bounce = (sTcgUi.ballBounce > 0) ? -2 : 0;
    gSprites[sTcgUi.ballWindowSprite].y = TCG_UI_TOP_SLOT_Y + entrance;
    if (sTcgUi.ballIconSprite < MAX_SPRITES
     && gSprites[sTcgUi.ballIconSprite].inUse
     && !gSprites[sTcgUi.ballIconSprite].invisible)
        gSprites[sTcgUi.ballIconSprite].y = TCG_UI_BALL_ICON_Y + entrance + bounce;
    TcgUi_SyncBallLabel(TRUE, entrance);
}

void TcgBattleUi_Refresh(void)
{
    u8 side, slot, i;
    bool8 visible;

    if (!TcgBattleUi_IsShiftedBattle())
        return;
    TcgUi_EnsureState();
    TcgBattleUi_FlushCardDraw();

    if (sTcgHandBg.open && !sTcgHandBg.closing
     && !sTcgUi.cardOpen && !sTcgUi.cardClosing)
    {
        TcgUi_HandUpdateFinger(FALSE);
        return;
    }

    visible = TcgBench_IsVisible(B_SIDE_PLAYER);
    if (!sTcgUi.initialized || sTcgUi.slotSprites[0] >= MAX_SPRITES
     || !gSprites[sTcgUi.slotSprites[0]].inUse
     || sTcgUi.handSprite >= MAX_SPRITES || !gSprites[sTcgUi.handSprite].inUse
     || (Tcg_IsWildBattle() && (sTcgUi.ballWindowSprite >= MAX_SPRITES
         || !gSprites[sTcgUi.ballWindowSprite].inUse))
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
        gSprites[spriteId].y = TcgBattleUi_GetBenchSlotCenterY(side)
                             + TcgBench_GetEntranceOffset(side);
        gSprites[spriteId].x2 = 0;
        gSprites[spriteId].y2 = 0;
        gSprites[spriteId].invisible = FALSE;
    }
    if (sTcgUi.handSprite < MAX_SPRITES && gSprites[sTcgUi.handSprite].inUse)
        gSprites[sTcgUi.handSprite].invisible = !visible;
    if (sTcgUi.endTurnSprite < MAX_SPRITES && gSprites[sTcgUi.endTurnSprite].inUse)
        gSprites[sTcgUi.endTurnSprite].invisible = !visible;

    TcgUi_SyncBallMenu(visible && Tcg_IsWildBattle(),
        TcgBench_GetEntranceOffset(B_SIDE_OPPONENT));

    for (side = 0; side < NUM_BATTLE_SIDES; side++)
        TcgUi_ShowEnergyIcon(side);

    if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
    {
        if (sTcgUi.yesNoActive)
        {
            gSprites[sTcgUi.fingerSprite].invisible = FALSE;
            TcgUi_SetFingerTarget(218, sTcgUi.yesNoCursor ? 80 : 64, FALSE);
        }
        else if (sTcgUi.cardOpen)
            TcgUi_UpdateCardFinger(FALSE);
        else if (sTcgUi.boardActive)
        {
            gSprites[sTcgUi.fingerSprite].invisible = FALSE;
            TcgUi_UpdateFocusFinger(FALSE);
        }
        else if (sTcgUi.selectionCursorActive)
        {
            s16 x, y;

            TcgUi_FieldSlotPosition(sTcgUi.selectionCursorSide,
                sTcgUi.selectionCursorSlot, &x, &y);
            gSprites[sTcgUi.fingerSprite].invisible = FALSE;
            TcgUi_SetFingerTarget(x, y, FALSE);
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

static const u8 sTcgCardTextColors[3] = {0, 1, 2};
static const u8 sTcgCardTextSelected[3] = {0, 10, 2};
static const u8 sTcgCardButtonText[3] = {7, 6, 5};
static const u8 sTcgCardButtonSelected[3] = {7, 6, 5};
static const u8 sTcgCardButtonDisabled[3] = {5, 9, 5};
static const u8 sTcgCardCostTextColors[3] = {1, 3, 4};

static const u8 sText_ActionPlay[] = _("Play");
static const u8 sText_ActionAttach[] = _("Attach");
static const u8 sText_ActionRetreat[] = _("Retreat");
static const u8 sText_ActionView[] = _("View");
static const u8 sText_ActionSendOut[] = _("Send Out");
static const u8 sText_TcgHandCancel[] = _("CANCEL");
static const u8 sText_TcgKindBasic[] = _("BASIC");
static const u8 sText_TcgKindStage1[] = _("STAGE 1");
static const u8 sText_TcgKindStage2[] = _("STAGE 2");
static const u8 sText_TcgKindItem[] = _("ITEM");
static const u8 sText_TcgKindSupporter[] = _("SUPP.");
static const u8 sText_CardHintInfoA[] = _("USE {A_BUTTON}");
static const u8 sText_CardHintMoveInfoStart[] = _("INFO {START_BUTTON}");
static const u8 sText_CardHintExpandSelect[] = _("EXPAND {SELECT_BUTTON}");
// Palette 0 keeps the TCG battle textbox colors (white glyph, dark shadow)
// and the keypad icon indices 1/2 loaded for {A_BUTTON}/{START_BUTTON}.
static const u8 sTcgMoveInfoTextColors[3] = {0, 1, 6};

void TcgBattleUi_LoadCardPalette(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        LoadPalette(sTcgCardBgPalette, BG_PLTT_ID(10), PLTT_SIZE_4BPP);
}

void TcgBattleUi_ActivateBattleBackdrop(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    if (!sTcgUi.backdropActive)
    {
        sTcgUi.backdropActive = TRUE;
        // Start with a light but already-visible tint so the first printed
        // glyph never appears on a bare background.
        sTcgUi.backdropFade = TCG_UI_BACKDROP_FADE_START;
    }
}

void TcgBattleUi_ActivateBattleBackdropForIntro(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    // Start the bench shadow pattern on the very first frame of the opening
    // slide, not after the slide finishes.
    TcgUi_EnsureState();
    TcgBattleUi_ActivateBattleBackdrop();
    TcgUi_TickBenchPattern();
}

bool32 TcgBattleUi_IsBattleBackdropActive(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TCG)
        && !sTcgClassicCaptureEpilogue
        && sTcgUi.backdropActive;
}

bool32 TcgBattleUi_IsClassicCaptureEpilogue(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TCG) && sTcgClassicCaptureEpilogue;
}

void TcgBattleUi_BeginClassicCaptureEpilogue(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;

    sTcgClassicCaptureEpilogue = TRUE;
    sTcgUi.backdropActive = FALSE;
    TcgUi_BenchPatternStop();
    sTcgUi.msgUnderlayActive = FALSE;
    sTcgUi.msgClearPending = FALSE;
    sTcgUi.msgClearDelay = 0;
    // Hand the hardware registers back to the classic presentation: no TCG
    // brightness/window mask over the Pokedex page, and neutral windows so
    // the classic textbox/backdrop can be shown once the battle returns.
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_WININ,
        WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR
        | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR);
    SetGpuReg(REG_OFFSET_WINOUT,
        WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR
        | WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR);
    gBattle_WIN0H = 0;
    gBattle_WIN0V = 0;
    gBattle_WIN1H = 0;
    gBattle_WIN1V = 0;
}

void TcgBattleUi_UpdateBlend(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || sTcgClassicCaptureEpilogue)
        return;
    // Keep the backdrop darkening active during the end-of-battle fade too:
    // the bench shadows and message backdrop must fade together with the
    // palette fade instead of dropping out while the final text is still on
    // screen. Teardown clears the hardware blend registers once black.
    // VBlankCB_Battle owns the window layout, including the opening slide's
    // expanding viewport split between the bright arena and dark bench bands.
    if (!sTcgUi.backdropActive)
        return;
    if (TcgBattleUi_IsBenchPatternActive())
    {
        // Real semi-transparency: BG2 (pattern + shadow base) and, after the
        // opening slide, BG1 (message box shadow) are 50/50 alpha-blended over
        // the live BG3 battlefield inside the window effect regions.
        u32 target1 = BLDCNT_TGT1_BG2;

        if (!gTcgBattleState.introSlideActive)
            target1 |= BLDCNT_TGT1_BG1;
        SetGpuReg(REG_OFFSET_BLDCNT,
            target1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG3);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(8, 8));
        SetGpuReg(REG_OFFSET_BLDY, 0);
        return;
    }
    // Hardware brightness decrease darkens only BG3 (the battle artwork).
    // VBlank enables the effect outside the arena (the two Bench bands) and,
    // while a message box is open, inside the message box rectangle. BG0 text
    // and all sprites are never part of the effect, so they stay opaque.
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_DARKEN);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, sTcgUi.backdropFade);
}

bool32 TcgBattleUi_MessageUnderlayNeedsBottomClip(void)
{
    return sTcgUi.msgUnderlayActive && sTcgUi.msgUnderlayBottom;
}

u8 TcgBattleUi_GetMessageTextX(void)
{
    return sTcgUi.msgTextX;
}

s16 TcgBattleUi_GetCardSlideVOFS(void)
{
    s16 vofs = sTcgUi.cardSlideVOFS;

    // Commit a freshly queued BG0 layout in the same VBlank that applies its
    // tilemap DMA. DrawCard can overrun into VBlank; until its tilemap upload
    // is queued, keep using the previously committed raise state so the old
    // map is never shifted with the new layout's offset (which made the card
    // dip 8 px before rising and displaced the action buttons).
    if (sTcgUi.cardScrollCommit)
    {
        sTcgUi.cardScrollCommit = FALSE;
        sTcgUi.cardScrollRaised = sTcgUi.cardRaiseUp;
        sTcgUi.cardScrollAnim = sTcgUi.cardRaiseAnim;
    }
    else if (sTcgUi.cardScrollRaised && sTcgUi.cardRaiseUp
          && sTcgUi.cardRaiseAnimating)
    {
        sTcgUi.cardScrollAnim = sTcgUi.cardRaiseAnim;
    }
    if (sTcgUi.cardScrollRaised)
        vofs += sTcgUi.cardScrollAnim - TCG_UI_CARD_RAISE_PX;
    return vofs;
}

static void TcgUi_FinishCardSlide(void)
{
    if (sTcgUi.cardSlideAnim < NUM_COMFY_ANIMS
     && gComfyAnims[sTcgUi.cardSlideAnim].inUse)
        ReleaseComfyAnim(sTcgUi.cardSlideAnim);
    sTcgUi.cardSlideAnim = INVALID_COMFY_ANIM;
    sTcgUi.cardSlideVOFS = 0;
    sTcgUi.cardClosing = FALSE;
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
        gSprites[sTcgUi.artSprite].y = 56 - TcgUi_CardRaisePx();
}

static void TcgUi_TickCardSlide(void)
{
    if (sTcgUi.cardSlideAnim < NUM_COMFY_ANIMS
     && gComfyAnims[sTcgUi.cardSlideAnim].inUse
     && !gComfyAnims[sTcgUi.cardSlideAnim].completed)
        sTcgUi.cardSlideVOFS = ReadComfyAnimValueSmooth(&gComfyAnims[sTcgUi.cardSlideAnim]);
    else if (sTcgUi.cardSlideAnim < NUM_COMFY_ANIMS)
    {
        if (sTcgUi.cardClosing)
            TcgUi_FinishCardCloseAnimation();
        else
            TcgUi_FinishCardSlide();
    }

    if (sTcgUi.cardSlideAnim < NUM_COMFY_ANIMS
     && sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
        gSprites[sTcgUi.artSprite].y = 56 - sTcgUi.cardSlideVOFS - TcgUi_CardRaisePx();
}

static void TcgUi_BenchPatternFillMessageRect(u8 left, u8 top, u8 right, u8 bottom, u16 value)
{
    u16 *map = (u16 *)BG_SCREEN_ADDR(TCG_BENCH_PATTERN_MSG_MAP_BLOCK);
    u8 x, y;

    for (y = top; y <= bottom; y++)
        for (x = left; x <= right; x++)
            map[y * 32 + x] = value;
}

static void TcgUi_BenchPatternDrawMessageShadow(u16 x0, u16 y0, u16 x1, u16 y1)
{
    u16 *map = (u16 *)BG_SCREEN_ADDR(TCG_BENCH_PATTERN_MSG_MAP_BLOCK);
    u8 c0 = x0 >> 3;
    u8 r0 = y0 >> 3;
    u8 c1 = (x1 - 1) >> 3;
    u8 r1 = (y1 - 1) >> 3;
    u8 poolCount = 0;
    u8 c, r, row, col, t;

    for (r = r0; r <= r1; r++)
    {
        for (c = c0; c <= c1; c++)
        {
            u8 tile[32];
            u8 tileId = 0xFF;

            memset(tile, 0, sizeof(tile));
            for (row = 0; row < 8; row++)
            {
                u16 py = r * 8 + row;

                if (py < y0 || py >= y1)
                    continue;
                for (col = 0; col < 8; col += 2)
                {
                    u16 px = c * 8 + col;
                    u8 b = 0;

                    if (px >= x0 && px < x1)
                        b |= 1;
                    if (px + 1 >= x0 && px + 1 < x1)
                        b |= 0x10;
                    tile[row * 4 + (col >> 1)] = b;
                }
            }

            for (t = 0; t < poolCount; t++)
            {
                if (memcmp(sTcgBenchShadowTiles[t], tile, 32) == 0)
                {
                    tileId = t;
                    break;
                }
            }
            if (tileId == 0xFF)
            {
                if (poolCount < TCG_BENCH_SHADOW_TILE_MAX)
                {
                    tileId = poolCount;
                    memcpy(sTcgBenchShadowTiles[poolCount], tile, 32);
                    poolCount++;
                }
                else
                {
                    tileId = 0;
                }
            }
            map[r * 32 + c] = (TCG_BENCH_PATTERN_PAL_BANK << 12)
                | (TCG_BENCH_SHADOW_TILE_POOL + tileId);
        }
    }

    for (t = 0; t < poolCount; t++)
        CpuCopy32(sTcgBenchShadowTiles[t],
            (u8 *)BG_CHAR_ADDR(0) + (TCG_BENCH_SHADOW_TILE_POOL + t) * 32, 32);
}

static void TcgUi_BenchPatternUpdateMessageShadow(void)
{
    bool8 newActive = FALSE;
    u8 newLeft = 0, newTop = 0, newRight = 0, newBottom = 0;
    u16 x0 = 0, y0 = 0, x1 = 0, y1 = 0;

    if (sTcgBenchPattern.active && sTcgBenchPattern.bg1Cleared
     && sTcgUi.msgUnderlayActive)
    {
        x0 = sTcgUi.msgRectLeft;
        y0 = sTcgUi.msgRectTop;
        x1 = sTcgUi.msgRectRight;
        y1 = sTcgUi.msgRectBottom;
        if (x1 > DISPLAY_WIDTH)
            x1 = DISPLAY_WIDTH;
        if (y1 > DISPLAY_HEIGHT)
            y1 = DISPLAY_HEIGHT;
        if (x1 > x0 && y1 > y0)
        {
            newLeft = x0 >> 3;
            newTop = y0 >> 3;
            newRight = (x1 - 1) >> 3;
            newBottom = (y1 - 1) >> 3;
            newActive = TRUE;
        }
    }

    if (sTcgBenchPattern.msgShadowActive)
        TcgUi_BenchPatternFillMessageRect(sTcgBenchPattern.msgShadowLeft,
            sTcgBenchPattern.msgShadowTop, sTcgBenchPattern.msgShadowRight,
            sTcgBenchPattern.msgShadowBottom, 0);

    sTcgBenchPattern.msgShadowActive = newActive;
    if (newActive)
    {
        sTcgBenchPattern.msgShadowLeft = newLeft;
        sTcgBenchPattern.msgShadowTop = newTop;
        sTcgBenchPattern.msgShadowRight = newRight;
        sTcgBenchPattern.msgShadowBottom = newBottom;
        TcgUi_BenchPatternDrawMessageShadow(x0, y0, x1, y1);
    }
}

static void TcgUi_BenchPatternStart(void)
{
    u8 *tiles = (u8 *)BG_CHAR_ADDR(0) + TCG_BENCH_PATTERN_TILE_BASE * 32;
    u16 *map = (u16 *)BG_SCREEN_ADDR(TCG_BENCH_PATTERN_MAP_BLOCK);

    CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(TCG_BENCH_PATTERN_PAL_BANK)],
        sTcgBenchPattern.savedPal, PLTT_SIZE_4BPP);
    sTcgBenchPattern.savedBg2Cnt = GetGpuReg(REG_OFFSET_BG2CNT);
    sTcgBenchPattern.savedBg2Enabled =
        (GetGpuReg(REG_OFFSET_DISPCNT) & DISPCNT_BG2_ON) != 0;
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);
    CpuCopy32(sTcgBenchPatternGfx, tiles, sizeof(sTcgBenchPatternGfx));
    CpuCopy16(sTcgBenchPatternMap, map, sizeof(sTcgBenchPatternMap));
    LoadPalette(sTcgBenchPatternPal,
        BG_PLTT_ID(TCG_BENCH_PATTERN_PAL_BANK), PLTT_SIZE_4BPP);
    CpuCopy16(sTcgBenchPatternPal,
        &((u16 *)PLTT)[BG_PLTT_ID(TCG_BENCH_PATTERN_PAL_BANK)], PLTT_SIZE_4BPP);
    sTcgBenchPattern.scrollX = 0;
    sTcgBenchPattern.scrollY = 0;
    sTcgBenchPattern.bg1Cleared = FALSE;
    sTcgBenchPattern.msgShadowActive = FALSE;
    SetGpuReg(REG_OFFSET_BG2CNT,
        BGCNT_PRIORITY(2) | BGCNT_CHARBASE(0) | BGCNT_16COLOR
        | BGCNT_SCREENBASE(TCG_BENCH_PATTERN_MAP_BLOCK)
        | BGCNT_TXT256x256);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    if (gTcgBattleState.introSlideActive)
    {
        SetGpuReg(REG_OFFSET_WININ, GetGpuReg(REG_OFFSET_WININ)
            & ~WININ_WIN0_BG2);
    }
    else
    {
        SetGpuReg(REG_OFFSET_WININ, GetGpuReg(REG_OFFSET_WININ)
            & ~(WININ_WIN0_BG2 | WININ_WIN1_BG2));
        SetGpuReg(REG_OFFSET_WINOUT, GetGpuReg(REG_OFFSET_WINOUT)
            | WINOUT_WIN01_BG2);
    }
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);
    sTcgBenchPattern.active = TRUE;
    TcgBattleUi_UpdateBlend();
}

static void TcgUi_BenchPatternStop(void)
{
    if (!sTcgBenchPattern.active)
        return;
    sTcgBenchPattern.active = FALSE;
    TcgUi_BenchPatternUpdateMessageShadow();
    sTcgBenchPattern.bg1Cleared = FALSE;
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);
    CpuFill16(0, (void *)BG_SCREEN_ADDR(TCG_BENCH_PATTERN_MAP_BLOCK),
        0x1000);
    CpuFill16(0, (u8 *)BG_CHAR_ADDR(0) + TCG_BENCH_PATTERN_TILE_BASE * 32,
        sizeof(sTcgBenchPatternGfx));
    SetGpuReg(REG_OFFSET_BG2CNT, sTcgBenchPattern.savedBg2Cnt);
    LoadPalette(sTcgBenchPattern.savedPal,
        BG_PLTT_ID(TCG_BENCH_PATTERN_PAL_BANK), PLTT_SIZE_4BPP);
    CpuCopy16(sTcgBenchPattern.savedPal,
        &((u16 *)PLTT)[BG_PLTT_ID(TCG_BENCH_PATTERN_PAL_BANK)], PLTT_SIZE_4BPP);
    SetGpuReg(REG_OFFSET_BG2HOFS, gBattle_BG2_X);
    SetGpuReg(REG_OFFSET_BG2VOFS, gBattle_BG2_Y);
    if (sTcgBenchPattern.savedBg2Enabled)
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);
    if (TcgBattleUi_IsBattleBackdropActive())
        TcgBattleUi_UpdateBlend();
}

static void TcgUi_TickBenchPattern(void)
{
    bool32 show = (gBattleTypeFlags & BATTLE_TYPE_TCG)
        && !sTcgClassicCaptureEpilogue
        && !gTcgBattleState.firstTurnAnnounced
        && TcgBattleUi_IsBattleBackdropActive();

    if (show)
    {
        if (!sTcgBenchPattern.active)
            TcgUi_BenchPatternStart();
        if (gTcgBattleState.introSlideDone
         && !gTcgBattleState.introSlideActive
         && !sTcgBenchPattern.bg1Cleared)
        {
            // BG1 was used by the opening slide; once it is done, reuse its
            // tilemap as the static semi-transparent shadow behind messages.
            CpuFill16(0, (void *)BG_SCREEN_ADDR(TCG_BENCH_PATTERN_MSG_MAP_BLOCK),
                0x1000);
            sTcgBenchPattern.bg1Cleared = TRUE;
            TcgUi_BenchPatternUpdateMessageShadow();
        }
        // Same diagonal drift as pokemon_storage_system's ScrollBackground:
        // x += 0.5 px/frame, y -= 0.5 px/frame in Q8.8 fixed point.
        sTcgBenchPattern.scrollX += 0x80;
        sTcgBenchPattern.scrollY -= 0x80;
    }
    else
    {
        TcgUi_BenchPatternStop();
    }
}

bool32 TcgBattleUi_IsBenchPatternActive(void)
{
    return sTcgBenchPattern.active;
}

u16 TcgBattleUi_GetBenchPatternHofs(void)
{
    return sTcgBenchPattern.scrollX >> 8;
}

u16 TcgBattleUi_GetBenchPatternVofs(void)
{
    return sTcgBenchPattern.scrollY >> 8;
}

static const s16 sTcgHandSlotCenterX[TCG_HAND_MAX] =
{
    51, 120, 189,
    51, 120, 189,
    51, 120, 189,
    120,
};
static const s16 sTcgHandSlotCenterY[TCG_HAND_MAX] =
{
    25, 25, 25,
    62, 62, 62,
    99, 99, 99,
    136,
};
static const u8 sTcgHandRowCells[TCG_HAND_GRID_ROWS][TCG_HAND_GRID_COLS + 1] =
{
    { 0, 1, 2, 0xFF },
    { 3, 4, 5, 0xFF },
    { 6, 7, 8, 0xFF },
    { 9, TCG_HAND_CANCEL_SLOT, 0xFF, 0xFF },
};

static bool8 TcgUi_HandSlotHasCard(u8 cell)
{
    if (cell >= TCG_HAND_MAX)
        return FALSE;
    return cell < TcgHand_GetCount() && TcgHand_GetCard(cell) != 0;
}

bool32 TcgBattleUi_HandSlotHasCard(u8 handIndex)
{
    return TcgUi_HandSlotHasCard(handIndex);
}

static u8 TcgUi_HandFirstFocus(void)
{
    u8 i;

    for (i = 0; i < TCG_HAND_MAX; i++)
        if (TcgUi_HandSlotHasCard(i))
            return i;
    return 0;
}

static s16 TcgUi_HandCellX(u8 cell)
{
    if (cell == TCG_HAND_CANCEL_SLOT)
        return 207;
    if (cell >= TCG_HAND_MAX)
        return 120;
    return sTcgHandSlotCenterX[cell];
}

static void TcgUi_HandFocusPosition(u8 focus, s16 *x, s16 *y)
{
    if (focus == TCG_HAND_CANCEL_SLOT)
    {
        *x = 214;
        *y = 132;
        return;
    }
    if (focus >= TCG_HAND_MAX)
        focus = 0;
    *x = sTcgHandSlotCenterX[focus];
    *y = sTcgHandSlotCenterY[focus] - 16;
    if (*y < TCG_UI_TOP_SLOT_Y + 5)
        *y = TCG_UI_TOP_SLOT_Y + 5;
}

static void TcgUi_HandUpdateFinger(bool8 snap)
{
    s16 x, y;
    struct Sprite *finger;

    if (sTcgUi.fingerSprite >= MAX_SPRITES || !gSprites[sTcgUi.fingerSprite].inUse)
        return;
    finger = &gSprites[sTcgUi.fingerSprite];
    if (!sTcgHandUi.created || !sTcgHandBg.open
     || sTcgUi.cardOpen || sTcgUi.cardClosing)
    {
        finger->invisible = TRUE;
        return;
    }
    TcgUi_HandFocusPosition(sTcgHandUi.focus, &x, &y);
    y = (s16)(y - sTcgHandBg.slideOffset);
    if (y >= DISPLAY_HEIGHT + 16)
    {
        finger->invisible = TRUE;
        return;
    }
    TcgUi_SetFingerTarget(x, y, snap);
    // Hand slots always use the unflipped pointer, including the top row.
    finger->vFlip = FALSE;
    finger->invisible = FALSE;
}

static void TcgUi_HandProjectMons(void)
{
    u8 i;

    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        u16 cardId = (i < TcgHand_GetCount()) ? TcgHand_GetCard(i) : 0;

        if (cardId != 0)
            CreateTempMonFromCardId(&gParties[B_TRAINER_PARTNER][i], cardId);
        else
            ZeroMonData(&gParties[B_TRAINER_PARTNER][i]);
    }
}

static const u8 *TcgUi_HandCardKindText(const struct TcgCardInfo *info)
{
    if (TcgCard_IsTrainerLike(info))
        return (info != NULL && info->cardType == CARD_TYPE_TRAINER_SUPPORTER)
            ? sText_TcgKindSupporter : sText_TcgKindItem;
    if (info != NULL && info->cardType == CARD_TYPE_POKEMON_STAGE2)
        return sText_TcgKindStage2;
    if (info != NULL && info->cardType == CARD_TYPE_POKEMON_STAGE1)
        return sText_TcgKindStage1;
    return sText_TcgKindBasic;
}

static u8 TcgUi_HandCreateTextSprite(const struct SpriteTemplate *template,
                                     u16 size, s16 x, s16 y, u8 subpriority)
{
    u8 spriteId = CreateSpriteUnchecked(template, x, y, subpriority);
    struct Sprite *sprite;

    if (spriteId >= MAX_SPRITES)
        return MAX_SPRITES;
    sprite = &gSprites[spriteId];
    sprite->x = x;
    sprite->y = y;
    sprite->x2 = 0;
    sprite->y2 = 0;
    sprite->oam.priority = 0;
    sprite->subpriority = subpriority;
    sprite->data[1] = SPRITE_NONE;
    sprite->data[2] = SPRITE_NONE;
    CpuFill32(0, (void *)(OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP), size);
    return spriteId;
}

static void TcgUi_HandPrintSlotText(u8 spriteId, u16 cardId,
                                    const struct TcgCardInfo *info)
{
    u8 code[16];
    const u8 *kind = TcgUi_HandCardKindText(info);

    if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
        return;
    TcgFormatCardCode(cardId, code);
    AddSpriteTextPrinterParameterized6(spriteId, FONT_SMALL_NARROWER, 0, 0,
        0, 0, sTcgHandTextColor, 0, code);
    AddSpriteTextPrinterParameterized6(spriteId, FONT_SMALL_NARROWER, 0, 8,
        0, 0, sTcgHandTextColor, 0, kind);
}

static u8 TcgUi_HandCreateIcon(u8 slot, u16 cardId,
                               const struct TcgCardInfo *info)
{
    s16 x, y;
    u8 spriteId = MAX_SPRITES;
    u8 isTrainer = TcgCard_IsTrainerLike(info);

    if (isTrainer)
    {
        x = sTcgHandSlotCenterX[slot] - 13;
        y = sTcgHandSlotCenterY[slot] + 4;
        spriteId = TcgCardIcon_CreateHandSprite(cardId, x, y, 0);
    }
    else
    {
        u16 species = SanitizeSpeciesId(info->species);
        u32 personality = GetMonData(&gParties[B_TRAINER_PARTNER][slot],
            MON_DATA_PERSONALITY);
        u8 palIndex = gSpeciesInfo[species].iconPalIndex;

#if P_GENDER_DIFFERENCES
        if (gSpeciesInfo[species].iconSpriteFemale != NULL
         && IsPersonalityFemale(species, personality))
            palIndex = gSpeciesInfo[species].iconPalIndexFemale;
#endif
        x = sTcgHandSlotCenterX[slot] - 17;
        y = sTcgHandSlotCenterY[slot] - 4;
        LoadMonIconPalettePersonality(species, personality);
        if (IndexOfSpritePaletteTag(POKE_ICON_BASE_PAL_TAG + palIndex) != 0xFF)
            spriteId = CreateMonIcon(species, SpriteCallbackDummy, x, y, 1, personality);
    }
    if (spriteId < MAX_SPRITES)
    {
        gSprites[spriteId].x = x;
        gSprites[spriteId].y = y;
        gSprites[spriteId].x2 = 0;
        gSprites[spriteId].y2 = 0;
        gSprites[spriteId].oam.priority = 0;
        gSprites[spriteId].subpriority = 2;
        gSprites[spriteId].invisible = FALSE;
    }
    return spriteId;
}

static void TcgUi_HandDrawCancelText(void)
{
    u8 spriteId = sTcgHandUi.cancelTextSprite;
    s32 x;

    if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
        return;
    x = (32 - GetStringWidth(FONT_SMALL_NARROW, sText_TcgHandCancel, 0)) / 2;
    if (x < 0)
        x = 0;
    AddSpriteTextPrinterParameterized6(spriteId, FONT_SMALL_NARROW, x, 0,
        0, 0, sTcgHandCancelTextColor, 0, sText_TcgHandCancel);
}

static void TcgUi_HandUpdateCancelVisual(void)
{
    bool8 selected = (sTcgHandUi.focus == TCG_HAND_CANCEL_SLOT);
    u16 *map;
    u8 y, x;

    if (sTcgHandBg.mapLoaded)
    {
        // The hand background lives in BG1's lower screen block (map row 32
        // and beyond in the shared 256x512 map). Its CANCEL pill cells sit at
        // rows 17..18 of that 32-row sub-map.
        map = (u16 *)BG_SCREEN_ADDR(29);
        for (y = 0; y < 2; y++)
            for (x = 0; x < 7; x++)
            {
                u16 *cell = &map[(17 + y) * 32 + 23 + x];
                *cell = (*cell & 0x0FFF)
                      | ((TCG_HAND_BG_PAL_BANK + (selected ? 2 : 1)) << 12);
            }
    }
    if (sTcgHandUi.cancelBallSprite < MAX_SPRITES
     && gSprites[sTcgHandUi.cancelBallSprite].inUse)
        StartSpriteAnim(&gSprites[sTcgHandUi.cancelBallSprite], selected ? 1 : 0);
}

static bool8 TcgUi_HandPlaceSprite(u8 id, s16 x, s16 centerY, u8 halfHeight)
{
    s16 y;

    if (id >= MAX_SPRITES || !gSprites[id].inUse)
        return FALSE;
    y = (s16)(centerY - sTcgHandBg.slideOffset);
    gSprites[id].x = x;
    gSprites[id].y = y;
    if (y - halfHeight >= DISPLAY_HEIGHT || y + halfHeight <= 0)
    {
        gSprites[id].y = DISPLAY_HEIGHT + 32;
        gSprites[id].invisible = TRUE;
        return FALSE;
    }
    gSprites[id].invisible = FALSE;
    return TRUE;
}

static void TcgUi_HandUiUpdatePositions(void)
{
    u8 i;

    if (!sTcgHandUi.created)
        return;
    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        s16 cx = sTcgHandSlotCenterX[i];
        s16 cy = sTcgHandSlotCenterY[i];
        u8 id;

        TcgUi_HandPlaceSprite(sTcgHandUi.slotSprite[i], cx, cy, 16);
        id = sTcgHandUi.iconSprite[i];
        if (id < MAX_SPRITES && gSprites[id].inUse)
        {
            u16 cardId = TcgHand_GetCard(i);
            const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

            if (TcgCard_IsTrainerLike(info))
                TcgUi_HandPlaceSprite(id, cx - 13, cy + 4, 16);
            else
                TcgUi_HandPlaceSprite(id, cx - 17, cy - 4, 16);
        }
        TcgUi_HandPlaceSprite(sTcgHandUi.textSprite[i], cx + 16, cy + 4, 16);
    }
    TcgUi_HandPlaceSprite(sTcgHandUi.cancelTextSprite, 219, 144, 8);
    TcgUi_HandPlaceSprite(sTcgHandUi.cancelBallSprite, 198, 148, 16);
}

static void TcgUi_HandUiDestroy(void)
{
    u8 i;

    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        u8 id = sTcgHandUi.textSprite[i];
        if (id < MAX_SPRITES && gSprites[id].inUse)
            DestroySprite(&gSprites[id]);
        sTcgHandUi.textSprite[i] = MAX_SPRITES;
    }
    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        u8 id = sTcgHandUi.iconSprite[i];
        if (id < MAX_SPRITES && gSprites[id].inUse)
            TcgCardIcon_DestroySprite(id);
        sTcgHandUi.iconSprite[i] = MAX_SPRITES;
    }
    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        u8 id = sTcgHandUi.slotSprite[i];
        if (id < MAX_SPRITES && gSprites[id].inUse)
            DestroySprite(&gSprites[id]);
        sTcgHandUi.slotSprite[i] = MAX_SPRITES;
    }
    if (sTcgHandUi.cancelTextSprite < MAX_SPRITES
     && gSprites[sTcgHandUi.cancelTextSprite].inUse)
        DestroySprite(&gSprites[sTcgHandUi.cancelTextSprite]);
    sTcgHandUi.cancelTextSprite = MAX_SPRITES;
    if (sTcgHandUi.cancelBallSprite < MAX_SPRITES
     && gSprites[sTcgHandUi.cancelBallSprite].inUse)
        DestroySprite(&gSprites[sTcgHandUi.cancelBallSprite]);
    sTcgHandUi.cancelBallSprite = MAX_SPRITES;

    FreeSpriteTilesByTag(TAG_TCG_UI_HAND_BALL);
    FreeSpritePaletteByTag(TAG_TCG_UI_HAND_BALL);
    TcgCardIcon_FreeHandItemPalettes();
    TcgCardIcon_FreeSharedItemPalette();
    FreeMonIconPalettes();
    // The hand overlay temporarily borrowed the board's built-in Energy icon
    // palette slot to hold one of the hand card palettes. Restore it before
    // the board becomes visible again.
    if (IndexOfSpritePaletteTag(TAG_TCG_UI_ENERGY_PAL) == 0xFF)
    {
        struct SpritePalette energyPal;

        energyPal.data = TcgEnergyIcons_GetPalette();
        energyPal.tag = TAG_TCG_UI_ENERGY_PAL;
        if (LoadSpritePalette(&energyPal) != 0xFF)
        {
            for (i = 0; i < 2; i++)
            {
                u8 id = sTcgUi.energySprites[i];

                if (id < MAX_SPRITES && gSprites[id].inUse)
                {
                    gSprites[id].oam.paletteNum = IndexOfSpritePaletteTag(TAG_TCG_UI_ENERGY_PAL);
                    sTcgUi.energyType[i] = 0xFF;
                }
            }
        }
    }
    sTcgHandUi.created = FALSE;
}

static void TcgUi_HandUiCreate(void)
{
    struct CompressedSpriteSheet ballSheet;
    struct SpritePalette ballPal;
    u8 i;
    bool8 hasTrainer = FALSE;
    u8 handCount;

    TcgUi_EnsureState();
    TcgUi_EnsureSprites();
    TcgUi_HandUiDestroy();
    if (!sTcgHandBg.mapLoaded)
        return;

    // The hand overlay covers the live board completely. Release the Bench
    // icon/HP sprites and their OBJ tiles while the hand is shown so the ten
    // hand card icons and their labels always fit in OBJ VRAM. The hidden
    // Energy Zone icon palette slot is reused as extra hand icon palette room.
    ResetTcgBenchIcons();
    FreeSpritePaletteByTag(TAG_TCG_UI_ENERGY_PAL);
    for (i = 0; i < 2; i++)
    {
        u8 id = sTcgUi.energySprites[i];

        if (id < MAX_SPRITES && gSprites[id].inUse)
            gSprites[id].invisible = TRUE;
        sTcgUi.energyType[i] = 0xFF;
    }

    handCount = TcgHand_GetCount();
    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        u16 cardId = (i < handCount) ? TcgHand_GetCard(i) : 0;
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

        if (info == NULL)
            continue;
        if (TcgCard_IsTrainerLike(info))
            hasTrainer = TRUE;
        else
        {
            struct Pokemon *mon = &gParties[B_TRAINER_PARTNER][i];
            LoadMonIconPalettePersonality(info->species,
                GetMonData(mon, MON_DATA_PERSONALITY));
        }
    }
    if (hasTrainer)
        TcgCardIcon_GetSharedItemPalette();

    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        u8 spriteId = CreateSpriteUnchecked(&sTcgUiSlotBottomTemplate,
            sTcgHandSlotCenterX[i], sTcgHandSlotCenterY[i], 3);

        if (spriteId < MAX_SPRITES)
        {
            gSprites[spriteId].x2 = 0;
            gSprites[spriteId].y2 = 0;
            gSprites[spriteId].oam.priority = 0;
            gSprites[spriteId].subpriority = 3;
            gSprites[spriteId].invisible = FALSE;
        }
        sTcgHandUi.slotSprite[i] = spriteId;
    }

    sTcgHandUi.cancelTextSprite = TcgUi_HandCreateTextSprite(
        &sTcgHandCancelTextTemplate, 0x100, 219, 144, 1);
    TcgUi_HandDrawCancelText();

    // Pokeball button sprite (same compressed art as the party menu CANCEL).
    ballSheet.data = gPartyMenuPokeball_Gfx;
    ballSheet.size = 0x400;
    ballSheet.tag = TAG_TCG_UI_HAND_BALL;
    ballPal.data = gPartyMenuPokeball_Pal;
    ballPal.tag = TAG_TCG_UI_HAND_BALL;
    if (LoadCompressedSpriteSheet(&ballSheet) != TAG_NONE
     && LoadSpritePalette(&ballPal) != 0xFF)
    {
        u8 ball = CreateSpriteUnchecked(&sTcgHandBallTemplate, 198, 148, 2);
        if (ball < MAX_SPRITES)
        {
            gSprites[ball].x2 = 0;
            gSprites[ball].y2 = 0;
            gSprites[ball].oam.priority = 0;
            gSprites[ball].subpriority = 2;
            gSprites[ball].invisible = FALSE;
            StartSpriteAnim(&gSprites[ball], 0);
        }
        sTcgHandUi.cancelBallSprite = ball;
    }

    for (i = 0; i < TCG_HAND_MAX; i++)
    {
        u16 cardId = (i < handCount) ? TcgHand_GetCard(i) : 0;
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

        if (info == NULL)
        {
            sTcgHandUi.iconSprite[i] = MAX_SPRITES;
            sTcgHandUi.textSprite[i] = MAX_SPRITES;
            continue;
        }
        sTcgHandUi.iconSprite[i] = TcgUi_HandCreateIcon(i, cardId, info);
        sTcgHandUi.textSprite[i] = TcgUi_HandCreateTextSprite(
            &sTcgHandSlotTextTemplate, 0x200,
            sTcgHandSlotCenterX[i] + 16, sTcgHandSlotCenterY[i] + 4, 1);
        if (sTcgHandUi.textSprite[i] < MAX_SPRITES)
            TcgUi_HandPrintSlotText(sTcgHandUi.textSprite[i], cardId, info);
    }

    sTcgHandUi.created = TRUE;
    if (sTcgHandUi.focus > TCG_HAND_CANCEL_SLOT)
        sTcgHandUi.focus = TcgUi_HandFirstFocus();
    TcgUi_HandUiUpdatePositions();
    TcgUi_HandUpdateCancelVisual();
    TcgUi_HandUpdateFinger(TRUE);
}

static void TcgUi_HandBgRestoreMapAndPalette(void)
{
    u16 *map;

    if (sTcgHandBg.anim < NUM_COMFY_ANIMS
     && gComfyAnims[sTcgHandBg.anim].inUse)
        ReleaseComfyAnim(sTcgHandBg.anim);
    sTcgHandBg.anim = INVALID_COMFY_ANIM;
    sTcgHandBg.interactive = FALSE;
    sTcgHandBg.slideOffset = 0;

    if (sTcgHandBg.mapLoaded)
    {
        map = GetBgTilemapBuffer(0);
        if (map != NULL)
            CpuFill16(0, map, TCG_HAND_BG_MAP_BYTES);
        CpuFill16(0, (void *)BG_SCREEN_ADDR(24), TCG_HAND_BG_MAP_BYTES);
        CpuFill16(0, (void *)BG_SCREEN_ADDR(28), 0x1000);
        sTcgHandBg.mapLoaded = FALSE;
    }
    if (sTcgHandBg.bg1Configured)
    {
        SetGpuReg(REG_OFFSET_BG1CNT, sTcgHandBg.savedBg1Cnt);
        SetGpuReg(REG_OFFSET_BG1VOFS, gBattle_BG1_Y);
        sTcgHandBg.bg1Configured = FALSE;
    }
    if (sTcgHandBg.paletteSaved)
    {
        LoadPalette(sTcgHandBg.savedPal, BG_PLTT_ID(TCG_HAND_BG_PAL_BANK),
            3 * PLTT_SIZE_4BPP);
        sTcgHandBg.paletteSaved = FALSE;
    }
}

static bool8 TcgUi_HandBgEnsureVisible(void)
{
    u16 *map;
    u32 i;

    if (sTcgHandBg.mapLoaded)
        return TRUE;
    if (!sTcgHandBg.paletteSaved)
    {
        CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(TCG_HAND_BG_PAL_BANK)],
            sTcgHandBg.savedPal, 3 * PLTT_SIZE_4BPP);
        sTcgHandBg.paletteSaved = TRUE;
    }
    LoadPalette(gPartyMenuBg_Pal, BG_PLTT_ID(TCG_HAND_BG_PAL_BANK),
        3 * PLTT_SIZE_4BPP);
    DecompressDataWithHeaderVram(gPartyMenuBg_Gfx,
        (u8 *)BG_CHAR_ADDR(0) + TCG_HAND_BG_TILE_BASE * 32);
    // Tile 0 must stay fully transparent for the empty halves of the 256x512
    // overlay maps (BG0 card layer upper half, BG1 hand backdrop upper half).
    CpuFill16(0, (void *)BG_CHAR_ADDR(0), 32);

    map = GetBgTilemapBuffer(0);
    if (map == NULL)
    {
        if (sTcgHandBg.paletteSaved)
        {
            LoadPalette(sTcgHandBg.savedPal, BG_PLTT_ID(TCG_HAND_BG_PAL_BANK),
                3 * PLTT_SIZE_4BPP);
            sTcgHandBg.paletteSaved = FALSE;
        }
        return FALSE;
    }
    CpuFill16(0, map, TCG_HAND_BG_MAP_BYTES);
    DecompressDataWithHeaderWram(gPartyMenuBg_Tilemap, map);
    for (i = 0; i < TCG_HAND_BG_MAP_ENTRIES; i++)
    {
        u16 cell = map[i];
        u16 bank = (cell >> 12) & 0xF;
        u16 tile = (cell & 0x3FF) + TCG_HAND_BG_TILE_BASE;

        if (bank > 2)
            bank = 0;
        map[i] = (cell & 0x0C00) | (tile & 0x3FF)
               | ((TCG_HAND_BG_PAL_BANK + bank) << 12);
    }
    // Remove the vanilla "SEL ORDER" hint from the hand background.
    {
        u16 fill = map[15 * 32 + 2];
        u8 col;

        for (col = 2; col < 30; col++)
            map[15 * 32 + col] = fill;
    }

    // Hand backdrop: BG1, 256x512, char base 0 (shares the hand tile set),
    // lower screen block 29 (map rows 32..63) holds the 240x160 artwork.
    // Scrolling BG1VOFS from 96 to 256 slides it up from the bottom edge
    // without touching BG0's card-viewer scroll.
    CpuFill16(0, (void *)BG_SCREEN_ADDR(28), 0x800);
    CpuCopy16(map, (void *)BG_SCREEN_ADDR(29), 0x800);
    if (!sTcgHandBg.bg1Configured)
    {
        sTcgHandBg.savedBg1Cnt = GetGpuReg(REG_OFFSET_BG1CNT);
        sTcgHandBg.bg1Configured = TRUE;
    }
    SetGpuReg(REG_OFFSET_BG1CNT,
        BGCNT_PRIORITY(1) | BGCNT_CHARBASE(0) | BGCNT_16COLOR
        | BGCNT_SCREENBASE(28) | BGCNT_TXT256x512);
    SetGpuReg(REG_OFFSET_BG1VOFS, (u16)(256 + sTcgHandBg.slideOffset));

    // Keep BG0 completely transparent until the card viewer draws over BG1.
    CpuFill16(0, map, TCG_HAND_BG_MAP_BYTES);
    CpuFill16(0, (void *)BG_SCREEN_ADDR(24), TCG_HAND_BG_MAP_BYTES);
    sTcgHandBg.mapLoaded = TRUE;
    return TRUE;
}

static void TcgUi_HandBgHideForCard(void)
{
    TcgUi_HandUiDestroy();
    if (sTcgHandBg.anim < NUM_COMFY_ANIMS
     && gComfyAnims[sTcgHandBg.anim].inUse)
        ReleaseComfyAnim(sTcgHandBg.anim);
    sTcgHandBg.anim = INVALID_COMFY_ANIM;
    sTcgHandBg.interactive = FALSE;
    // The hand backdrop stays visible on BG1 behind the card viewer; only the
    // selectable hand widgets leave the screen.
    sTcgHandBg.slideOffset = 0;
    SetGpuReg(REG_OFFSET_BG1VOFS, 256);
}

static void TcgUi_HandBgCloseImmediate(void)
{
    TcgUi_HandUiDestroy();
    TcgUi_HandBgRestoreMapAndPalette();
    sTcgHandBg.open = FALSE;
    sTcgHandBg.closing = FALSE;
    sTcgHandBg.interactive = FALSE;
    sTcgHandBg.slideOffset = 0;
    sTcgUi.cardSlideVOFS = 0;
}

static void TcgUi_HandUiRepositionForSlide(void)
{
    TcgUi_HandUiUpdatePositions();
    TcgUi_HandUpdateFinger(TRUE);
}

static void TcgUi_HandBgFinishCloseSlide(void)
{
    TcgUi_HandUiDestroy();
    sTcgHandBg.open = FALSE;
    sTcgHandBg.closing = FALSE;
    sTcgHandBg.interactive = FALSE;
    sTcgHandBg.slideOffset = 0;
    TcgUi_HandBgRestoreMapAndPalette();
    if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
        gSprites[sTcgUi.fingerSprite].invisible = TRUE;
    UpdateTcgBenchHealthboxes();
}

static void TcgUi_TickHandBackground(void)
{
    if (sTcgHandBg.anim >= NUM_COMFY_ANIMS)
        return;
    if (!gComfyAnims[sTcgHandBg.anim].inUse)
    {
        sTcgHandBg.anim = INVALID_COMFY_ANIM;
        TcgUi_HandUiRepositionForSlide();
        return;
    }
    sTcgHandBg.slideOffset = ReadComfyAnimValueSmooth(&gComfyAnims[sTcgHandBg.anim]);
    TcgUi_HandUiRepositionForSlide();
    if (gComfyAnims[sTcgHandBg.anim].completed)
    {
        ReleaseComfyAnim(sTcgHandBg.anim);
        sTcgHandBg.anim = INVALID_COMFY_ANIM;
        if (sTcgHandBg.closing)
        {
            TcgUi_HandBgFinishCloseSlide();
        }
        else
        {
            sTcgHandBg.slideOffset = 0;
            sTcgHandBg.interactive = TRUE;
            if (sTcgHandUi.created)
            {
                TcgUi_HandUiUpdatePositions();
                TcgUi_HandUpdateFinger(FALSE);
            }
        }
    }
}

void TcgBattleUi_OpenHandBackground(void)
{
    struct ComfyAnimEasingConfig config;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || sTcgClassicCaptureEpilogue)
        return;
    TcgUi_EnsureState();
    if (sTcgHandBg.open || sTcgHandBg.closing)
        return;

    // The battle UI stays untouched on BG3/OBJ; the hand view overlays the
    // live board on BG1 and hides the Bench sprites only while it is shown.
    TcgUi_FinishCardSlide();
    TcgBattleUi_FlushPendingMessageClear();

    TcgUi_HandProjectMons();
    sTcgHandBg.open = TRUE;
    sTcgHandBg.closing = FALSE;
    sTcgHandBg.interactive = FALSE;
    sTcgHandBg.slideOffset = -DISPLAY_HEIGHT;
    sTcgHandUi.focus = TcgUi_HandFirstFocus();
    if (!TcgUi_HandBgEnsureVisible())
    {
        sTcgHandBg.open = FALSE;
        return;
    }
    TcgUi_HandUiCreate();
    TcgUi_HandUiRepositionForSlide();

    InitComfyAnimConfig_Easing(&config);
    config.from = Q_24_8(-DISPLAY_HEIGHT);
    config.to = Q_24_8(0);
    config.durationFrames = 60;
    config.easingFunc = ComfyAnimEasing_EaseInOutQuad;
    sTcgHandBg.anim = CreateComfyAnim_Easing(&config);
    sTcgHandBg.slideOffset = (sTcgHandBg.anim < NUM_COMFY_ANIMS)
        ? ReadComfyAnimValueSmooth(&gComfyAnims[sTcgHandBg.anim]) : 0;
    TcgUi_HandUiRepositionForSlide();
    if (sTcgHandBg.anim >= NUM_COMFY_ANIMS)
    {
        sTcgHandBg.slideOffset = 0;
        sTcgHandBg.interactive = TRUE;
        TcgUi_HandUiUpdatePositions();
        TcgUi_HandUpdateFinger(FALSE);
    }
}

void TcgBattleUi_CloseHandBackgroundAnimated(void)
{
    struct ComfyAnimEasingConfig config;
    s16 from;

    if (!sTcgHandBg.open || sTcgHandBg.closing)
        return;

    // Keep the hand cards/labels attached to the sliding background; the
    // Bench icons are rebuilt once the overlay has fully left the screen.
    if (!TcgUi_HandBgEnsureVisible())
    {
        TcgUi_HandBgCloseImmediate();
        return;
    }

    from = sTcgHandBg.slideOffset;
    if (sTcgHandBg.anim < NUM_COMFY_ANIMS
     && gComfyAnims[sTcgHandBg.anim].inUse)
        ReleaseComfyAnim(sTcgHandBg.anim);
    sTcgHandBg.closing = TRUE;
    sTcgHandBg.interactive = FALSE;
    sTcgHandBg.slideOffset = from;
    InitComfyAnimConfig_Easing(&config);
    config.from = Q_24_8(from);
    config.to = Q_24_8(-DISPLAY_HEIGHT);
    config.durationFrames = 60;
    config.easingFunc = ComfyAnimEasing_EaseInOutQuad;
    sTcgHandBg.anim = CreateComfyAnim_Easing(&config);
    if (sTcgHandBg.anim >= NUM_COMFY_ANIMS)
    {
        TcgUi_HandBgFinishCloseSlide();
    }
    else
    {
        sTcgHandBg.slideOffset = ReadComfyAnimValueSmooth(&gComfyAnims[sTcgHandBg.anim]);
        TcgUi_HandUiRepositionForSlide();
    }
}

bool32 TcgBattleUi_IsHandBackgroundOpen(void)
{
    return sTcgHandBg.open;
}

bool32 TcgBattleUi_IsHandBackgroundClosing(void)
{
    return sTcgHandBg.closing;
}

bool32 TcgBattleUi_IsHandBackgroundLayerActive(void)
{
    return sTcgHandBg.open && sTcgHandBg.mapLoaded && sTcgHandBg.bg1Configured;
}

u16 TcgBattleUi_GetHandBackgroundVOFS(void)
{
    return (u16)(256 + sTcgHandBg.slideOffset);
}

bool32 TcgBattleUi_IsHandViewInteractive(void)
{
    return sTcgHandBg.open && sTcgHandBg.interactive && !sTcgHandBg.closing
        && sTcgHandUi.created && !sTcgUi.cardOpen && !sTcgUi.cardClosing;
}

u8 TcgBattleUi_GetHandFocus(void)
{
    return sTcgHandUi.focus;
}

void TcgBattleUi_MoveHandFocus(u8 direction)
{
    u8 row, col, i;
    u8 current = sTcgHandUi.focus;
    u8 newFocus = current;

    if (!TcgBattleUi_IsHandViewInteractive())
        return;
    row = (current == TCG_HAND_CANCEL_SLOT) ? 3 : (current / 3);
    col = 0;
    for (i = 0; sTcgHandRowCells[row][i] != 0xFF; i++)
        if (sTcgHandRowCells[row][i] == current)
        {
            col = i;
            break;
        }

    if (direction == DPAD_LEFT || direction == DPAD_RIGHT)
    {
        s8 step = (direction == DPAD_RIGHT) ? 1 : -1;
        for (i = (u8)(col + step); i < TCG_HAND_GRID_COLS + 1; i = (u8)(i + step))
        {
            u8 cell = sTcgHandRowCells[row][i];

            if (cell == 0xFF)
                break;
            newFocus = cell;
            break;
        }
    }
    else if (direction == DPAD_UP || direction == DPAD_DOWN)
    {
        s8 step = (direction == DPAD_DOWN) ? 1 : -1;
        s8 targetRow = (s8)row + step;
        s16 currentX = TcgUi_HandCellX(current);

        if (targetRow >= 0 && targetRow < TCG_HAND_GRID_ROWS)
        {
            s16 bestDist = 0x7FFF;

            for (i = 0; sTcgHandRowCells[targetRow][i] != 0xFF; i++)
            {
                u8 cell = sTcgHandRowCells[targetRow][i];
                s16 dx = TcgUi_HandCellX(cell) - currentX;

                if (dx < 0)
                    dx = -dx;
                if (dx < bestDist)
                {
                    bestDist = dx;
                    newFocus = cell;
                }
            }
        }
    }

    if (newFocus != current)
    {
        sTcgHandUi.focus = newFocus;
        TcgUi_HandUpdateCancelVisual();
        TcgUi_HandUpdateFinger(FALSE);
    }
}

void TcgBattleUi_OpenHandCard(u8 handIndex)
{
    if (!sTcgHandBg.open || sTcgHandBg.closing || sTcgHandUi.created == FALSE)
        return;
    if (handIndex >= TcgHand_GetCount() || TcgHand_GetCard(handIndex) == 0)
        return;
    TcgUi_HandBgHideForCard();
    TcgUi_OpenCardInternalEx(B_SIDE_PLAYER, handIndex, TRUE, TRUE);
    sTcgUi.cardActionCount = 2;
    sTcgUi.cardActionEnabledMask = 0x3;
    sTcgUi.cardAction = 0;
    sTcgUi.cardFocusKind = 0;
    sTcgUi.cardMove = 0;
    sTcgUi.cardMoveMode = FALSE;
    sTcgUi.cardMoveInfoOpen = FALSE;
    TcgBattleUi_FlushCardDraw();
}

void TcgBattleUi_RestoreHandViewAfterCard(void)
{
    if (!sTcgHandBg.open || sTcgHandBg.closing)
        return;
    TcgUi_EnsureState();
    TcgUi_EnsureSprites();
    TcgUi_HandProjectMons();
    if (!TcgUi_HandBgEnsureVisible())
    {
        sTcgHandBg.open = FALSE;
        return;
    }
    if (sTcgHandUi.focus > TCG_HAND_CANCEL_SLOT)
        sTcgHandUi.focus = TcgUi_HandFirstFocus();
    TcgUi_HandUiCreate();
    sTcgHandBg.closing = FALSE;
    sTcgHandBg.interactive = TRUE;
    sTcgHandBg.slideOffset = 0;
    TcgUi_HandUiUpdatePositions();
    TcgUi_HandUpdateCancelVisual();
    TcgUi_HandUpdateFinger(TRUE);
}

bool32 TcgBattleUi_IsHandCardView(void)
{
    return sTcgUi.cardOpen && sTcgUi.cardHandMode;
}

static void TcgUi_SetCardDimTarget(u8 target)
{
    sTcgUi.cardDimTarget = target;
    sTcgUi.cardDimTimer = 0;
    sTcgUi.cardDimActive = (sTcgUi.cardDim != target);
}

// The compact font's first ink row lands 5 px below the text window top
// (printer y=1 plus the glyph cell's top padding). The dark BG3 backdrop hugs
// the text with a 2 px margin above, below and to the right instead of
// inheriting the old FONT_NORMAL textbox padding.
#define TCG_UI_MSG_INK_TOP 5
#define TCG_UI_MSG_UNDERLAY_PAD 2
// Keep a reset message box on screen briefly so the next message can replace
// it in the same frame instead of flashing an empty backdrop.
#define TCG_UI_MSG_CLEAR_GRACE_FRAMES 12

bool32 TcgBattleUi_GetMessageBoxRect(s16 *left, s16 *top, s16 *right, s16 *bottom)
{
    if (!sTcgUi.msgUnderlayActive)
        return FALSE;
    if (left != NULL)
        *left = sTcgUi.msgRectLeft;
    if (top != NULL)
        *top = sTcgUi.msgRectTop;
    if (right != NULL)
        *right = sTcgUi.msgRectRight;
    if (bottom != NULL)
        *bottom = sTcgUi.msgRectBottom;
    return TRUE;
}

static u8 TcgUi_MessageWidthTiles(const u8 *text, u8 fontId, u8 maxTiles,
                                  s32 *outTextWidth, u8 *outLines, bool8 *outHasPrompt)
{
    u8 clean[256];
    u32 i, len = 0;
    u8 lines = 1;
    bool8 hasPrompt = FALSE;
    s32 textWidth;
    s32 width;
    u32 tiles;

    if (text != NULL)
    {
        for (i = 0; i < sizeof(clean) - 1 && text[i] != EOS; i++)
        {
            u8 c = text[i];

            if (c == CHAR_PROMPT_CLEAR || c == CHAR_PROMPT_SCROLL)
            {
                hasPrompt = TRUE;
                continue;
            }
            if (c == CHAR_NEWLINE)
                lines++;
            clean[len++] = c;
        }
    }
    clean[len] = EOS;
    textWidth = GetStringWidth(fontId, clean, 0);
    if (outTextWidth != NULL)
        *outTextWidth = textWidth;
    if (outLines != NULL)
        *outLines = lines;
    if (outHasPrompt != NULL)
        *outHasPrompt = hasPrompt;
    width = textWidth;
    if (hasPrompt)
        width += 8;
    width += 12;
    tiles = (width + 7) / 8;
    if (tiles < 6)
        tiles = 6;
    if (tiles > maxTiles)
        tiles = maxTiles;
    return tiles;
}

void TcgBattleUi_ConfigureMessageWindow(const u8 *text)
{
    struct Window *win;
    u8 width;
    u8 tileLeft, tileTop;
    s32 textWidth;
    u8 lines;
    bool8 hasPrompt;
    s16 rectLeft, rectTop, rectRight, rectBottom;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || B_WIN_MSG >= WINDOWS_MAX)
        return;
    // The message window shares BG0 with the card viewer; never let a notice
    // print while the card is still sliding in/out.
    if (sTcgUi.cardClosing)
        TcgUi_FinishCardCloseAnimation();
    else
        TcgUi_FinishCardSlide();
    // The message window needs its darkened backdrop from the first printed
    // glyph, even if the intro slide is still finishing its reveal.
    TcgBattleUi_ActivateBattleBackdrop();
    // A new message replaces the held one directly; never let the deferred
    // clear erase it afterwards.
    sTcgUi.msgClearPending = FALSE;
    sTcgUi.msgClearDelay = 0;
    win = &gWindows[B_WIN_MSG];
    sTcgUi.msgUnderlayBottom = sTcgUi.cardOpen ? TRUE : FALSE;
    // TCG battle messages all use the compact small font, both the centered
    // message window and the single-line notice under the card viewer. The
    // card-view notice is flattened to one wide line (see
    // TcgMessage_PrintInternal) and may span up to 29 tiles.
    width = TcgUi_MessageWidthTiles(text,
        FONT_SMALL_NARROW,
        sTcgUi.msgUnderlayBottom ? 29 : 23,
        &textWidth, &lines, &hasPrompt);
    tileLeft = sTcgUi.msgUnderlayBottom ? 0 : 1;
    tileTop = sTcgUi.msgUnderlayBottom ? 18 : 7;
    if (sTcgUi.msgUnderlayBottom)
        width = 30; // full-width strip so the notice can be centered anywhere

    ClearWindowTilemap(B_WIN_MSG);
    win->window.tilemapLeft = tileLeft;
    win->window.tilemapTop = tileTop;
    win->window.width = width;
    win->window.height = sTcgUi.msgUnderlayBottom ? 2 : 4;

    // The central textbox stays at x=8 with the darkened backdrop reaching the
    // left edge; the under-card notice is centered in the bottom strip and its
    // backdrop hugs the centered line with a 2 px margin on both sides.
    rectLeft = 0;
    rectRight = tileLeft * 8 + textWidth + (hasPrompt ? 8 : 0) + TCG_UI_MSG_UNDERLAY_PAD;
    if (rectRight > tileLeft * 8 + width * 8)
        rectRight = tileLeft * 8 + width * 8;
    if (sTcgUi.msgUnderlayBottom)
    {
        s16 textWidthTotal = textWidth + (hasPrompt ? 8 : 0);
        s16 textX = (DISPLAY_WIDTH - textWidthTotal) / 2;

        if (textX < 0)
            textX = 0;
        sTcgUi.msgTextX = textX;
        rectLeft = textX - TCG_UI_MSG_UNDERLAY_PAD;
        if (rectLeft < 0)
            rectLeft = 0;
        rectRight = textX + textWidthTotal + TCG_UI_MSG_UNDERLAY_PAD;
        if (rectRight > DISPLAY_WIDTH)
            rectRight = DISPLAY_WIDTH;
        // The under-card notice fills the 16 px strip below the card.
        rectTop = tileTop * 8;
        rectBottom = rectTop + 16;
    }
    else
    {
        sTcgUi.msgTextX = 0;
        rectTop = tileTop * 8 + TCG_UI_MSG_INK_TOP - TCG_UI_MSG_UNDERLAY_PAD;
        rectBottom = tileTop * 8 + TCG_UI_MSG_INK_TOP + lines * 8 + TCG_UI_MSG_UNDERLAY_PAD;
        if (rectBottom > tileTop * 8 + 32)
            rectBottom = tileTop * 8 + 32;
    }
    sTcgUi.msgRectLeft = rectLeft;
    sTcgUi.msgRectTop = rectTop;
    sTcgUi.msgRectRight = rectRight;
    sTcgUi.msgRectBottom = rectBottom;
    sTcgUi.msgUnderlayActive = TRUE;
    TcgUi_BenchPatternUpdateMessageShadow();
    TcgBattleUi_UpdateBlend();
}

void TcgBattleUi_ClearMessageWindow(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || B_WIN_MSG >= WINDOWS_MAX)
        return;
    if (sTcgUi.msgUnderlayMoveInfo)
    {
        TcgUi_CancelCardRaiseState();
        sTcgUi.msgUnderlayMoveInfo = FALSE;
    }
    sTcgUi.msgClearPending = FALSE;
    sTcgUi.msgClearDelay = 0;
    DeactivateTextPrinterOnWindow(B_WIN_MSG);
    sTcgUi.msgUnderlayActive = FALSE;
    TcgUi_BenchPatternUpdateMessageShadow();
    ClearWindowTilemap(B_WIN_MSG);
    if (sTcgUi.cardOpen)
        TcgUi_ResetMessageWindowBottomGeometry();
    TcgBattleUi_UpdateBlend();
    // The under-card message strip sits below the card; clearing its tilemap
    // cells must not redraw the whole card while the finger is gliding.
    CopyBgTilemapBufferToVram(0);
}

void TcgBattleUi_HoldMessageWindow(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    if (!sTcgUi.msgUnderlayActive)
        return;
    // Latch the pending clear while leaving the window and darkened backdrop
    // untouched, so a message queued/printed by the next state replaces it
    // without any blank frame in between.
    sTcgUi.msgClearPending = TRUE;
    sTcgUi.msgClearDelay = TCG_UI_MSG_CLEAR_GRACE_FRAMES;
}

void TcgBattleUi_FlushPendingMessageClear(void)
{
    if (sTcgUi.msgClearPending)
        TcgBattleUi_ClearMessageWindow();
}

void TcgBattleUi_TickMessageWindow(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    TcgUi_TickEnergyIcons();
    TcgUi_TickBallMenu();
    TcgUi_TickHandBackground();
    TcgUi_TickBenchPattern();
    TcgUi_TickCardSlide();
    TcgUi_TickCardRaise();
    TcgUi_TickCardDim();
    if (sTcgUi.backdropActive && sTcgUi.backdropFade < TCG_UI_BACKDROP_DARK_MAX)
        sTcgUi.backdropFade++;
    if (!sTcgUi.msgClearPending)
        return;
    if (sTcgUi.msgClearDelay > 0)
        sTcgUi.msgClearDelay--;
    if (sTcgUi.msgClearDelay == 0)
        TcgBattleUi_ClearMessageWindow();
}

static struct Pokemon *TcgUi_CardMon(u8 side, u8 slot)
{
    enum BattleTrainer trainer;
    if (side >= NUM_BATTLE_SIDES || slot >= TCG_HAND_MAX)
        return NULL;
    if (slot >= PARTY_SIZE && slot >= TCG_HAND_MAX)
        return NULL;
    if (sTcgUi.cardHandMode && side == B_SIDE_PLAYER)
    {
        if (slot >= TCG_HAND_MAX)
            return NULL;
        return &gParties[B_TRAINER_PARTNER][slot];
    }
    if (slot >= PARTY_SIZE)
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

static void TcgUi_ClearMoveInfoWindow(void)
{
    if (!sTcgUi.msgUnderlayMoveInfo)
        return;
    DeactivateTextPrinterOnWindow(B_WIN_MSG);
    ClearWindowTilemap(B_WIN_MSG);
    TcgUi_ResetMessageWindowBottomGeometry();
    sTcgUi.msgUnderlayMoveInfo = FALSE;
    sTcgUi.msgUnderlayActive = FALSE;
    sTcgUi.msgUnderlayBottom = FALSE;
    sTcgUi.msgRectLeft = 0;
    sTcgUi.msgRectTop = 0;
    sTcgUi.msgRectRight = 0;
    sTcgUi.msgRectBottom = 0;
    TcgBattleUi_UpdateBlend();
}

static void TcgUi_PrepareMoveInfoWindow(void)
{
    DeactivateTextPrinterOnWindow(B_WIN_MSG);
    ClearWindowTilemap(B_WIN_MSG);
    TcgUi_ResetMessageWindowBottomGeometry();
    sTcgUi.msgUnderlayMoveInfo = FALSE;
    sTcgUi.msgUnderlayActive = FALSE;
    sTcgUi.msgUnderlayBottom = FALSE;
    sTcgUi.msgRectLeft = 0;
    sTcgUi.msgRectTop = 0;
    sTcgUi.msgRectRight = 0;
    sTcgUi.msgRectBottom = 0;
    sTcgUi.msgClearPending = FALSE;
    sTcgUi.msgClearDelay = 0;
}

static void TcgUi_DrawCardMoveInfoWindow(void)
{
    const struct TcgCardInfo *info = TcgUi_CardInfo();
    struct TcgCardRow rows[3];
    u8 rowCount = TcgUi_BuildCardRows(info, rows);
    const struct TcgCardRow *row;
    const u8 *desc = NULL;
    u8 formatted[TCG_CARD_DESC_BUFFER_SIZE];
    u8 lines[2][TCG_CARD_DESC_BUFFER_SIZE];
    u32 linePos[2] = {0, 0};
    s32 widths[2];
    s32 maxWidth;
    s16 rectLeft, rectRight;
    u8 rowIndex;
    u8 lineCount = 0;
    u32 i;
    struct Window *win;

    if (!sTcgUi.cardMoveInfoOpen || rowCount == 0)
        return;
    rowIndex = sTcgUi.cardMove;
    if (rowIndex >= rowCount)
        rowIndex = rowCount - 1;
    row = &rows[rowIndex];

    if (row->isPower
     || (row->move == MOVE_HELPING_HAND && info != NULL
         && TcgChallenges_GetCardPowerId(info) != 0))
        desc = (info != NULL) ? TcgChallenges_GetCardPowerDescription(info) : NULL;
    else if (row->move == MOVE_RETREAT)
        desc = TCG_TEXT_RETREAT_DESCRIPTION;
    else if (info != NULL)
    {
        u8 slot = rowIndex;

        if (TcgChallenges_GetCardPowerId(info) != 0 && slot > 0)
            slot--;
        desc = TcgChallenges_GetAttackDescription(info, slot);
    }
    if (desc == NULL || desc[0] == EOS)
        desc = GetMoveDescription(row->move);
    if (desc == NULL)
        desc = COMPOUND_STRING("");

    TcgFormatCardText(desc, formatted, sizeof(formatted), FONT_SMALL_NARROW, 232);

    lines[0][0] = EOS;
    lines[1][0] = EOS;
    for (i = 0; formatted[i] != EOS; i++)
    {
        u8 c = formatted[i];

        if (c == CHAR_NEWLINE)
        {
            if (lineCount == 0)
            {
                lineCount = 1;
                continue;
            }
            c = CHAR_SPACE;
        }
        if (linePos[lineCount] + 1 < sizeof(lines[0]))
        {
            lines[lineCount][linePos[lineCount]++] = c;
            lines[lineCount][linePos[lineCount]] = EOS;
        }
    }
    widths[0] = GetStringWidth(FONT_SMALL_NARROW, lines[0], 0);
    widths[1] = (lines[1][0] != EOS)
        ? GetStringWidth(FONT_SMALL_NARROW, lines[1], 0) : 0;
    maxWidth = (widths[0] > widths[1]) ? widths[0] : widths[1];
    if (maxWidth < 1)
        maxWidth = 1;

    win = &gWindows[B_WIN_MSG];
    DeactivateTextPrinterOnWindow(B_WIN_MSG);
    ClearWindowTilemap(B_WIN_MSG);
    win->window.tilemapLeft = 0;
    win->window.tilemapTop = 17;
    win->window.width = 30;
    win->window.height = 3;
    FillWindowPixelBuffer(B_WIN_MSG, PIXEL_FILL(0));
    if (lines[1][0] != EOS)
    {
        AddTextPrinterParameterized4(B_WIN_MSG, FONT_SMALL_NARROW,
            (DISPLAY_WIDTH - widths[0]) / 2, 1, 0, 0,
            sTcgMoveInfoTextColors, TEXT_SKIP_DRAW, lines[0]);
        AddTextPrinterParameterized4(B_WIN_MSG, FONT_SMALL_NARROW,
            (DISPLAY_WIDTH - widths[1]) / 2, 9, 0, 0,
            sTcgMoveInfoTextColors, TEXT_SKIP_DRAW, lines[1]);
    }
    else
    {
        AddTextPrinterParameterized4(B_WIN_MSG, FONT_SMALL_NARROW,
            (DISPLAY_WIDTH - widths[0]) / 2, 5, 0, 0,
            sTcgMoveInfoTextColors, TEXT_SKIP_DRAW, lines[0]);
    }
    PutWindowTilemap(B_WIN_MSG);
    CopyWindowToVram(B_WIN_MSG, COPYWIN_GFX);

    rectLeft = (DISPLAY_WIDTH - maxWidth) / 2 - TCG_UI_MSG_UNDERLAY_PAD;
    if (rectLeft < 0)
        rectLeft = 0;
    rectRight = (DISPLAY_WIDTH + maxWidth) / 2 + TCG_UI_MSG_UNDERLAY_PAD;
    if (rectRight > DISPLAY_WIDTH)
        rectRight = DISPLAY_WIDTH;
    sTcgUi.msgRectLeft = rectLeft;
    sTcgUi.msgRectRight = rectRight;
    sTcgUi.msgRectTop = 17 * 8;
    sTcgUi.msgRectBottom = 17 * 8 + 24;
    sTcgUi.msgTextX = 0;
    sTcgUi.msgUnderlayBottom = TRUE;
    sTcgUi.msgUnderlayMoveInfo = TRUE;
    sTcgUi.msgUnderlayActive = TRUE;
    TcgBattleUi_ActivateBattleBackdrop();
    TcgBattleUi_UpdateBlend();
}

static void TcgUi_DrawCardHints(void)
{
    s32 infoX, moveInfoX, expandX;

    if (!sTcgUi.cardOpen || sTcgUi.cardClosing)
        return;
    gWindows[TCG_WIN_CARD_HINT].window.tilemapTop =
        TCG_UI_CARD_HINT_TOP - TcgUi_CardRaiseTiles();
    FillWindowPixelBuffer(TCG_WIN_CARD_HINT, PIXEL_FILL(0));
    expandX = TCG_UI_CARD_HINT_RIGHT_X - GetStringWidth(FONT_SMALL_NARROW, sText_CardHintExpandSelect, 0);
    if (expandX < 0)
        expandX = 0;
    // EXPAND SELECT is always available while the card viewer is open, so it
    // is drawn with the card from the opening slide onward. USE A / INFO START
    // only appear when a move row is selected.
    AddTextPrinterParameterized4(TCG_WIN_CARD_HINT, FONT_SMALL_NARROW,
        expandX, 28, 0, 0, sTcgCardTextColors, TEXT_SKIP_DRAW, sText_CardHintExpandSelect);
    if (sTcgUi.cardFocusKind == 1 && TcgBattleUi_GetCardMoveCount() > 0)
    {
        infoX = TCG_UI_CARD_HINT_RIGHT_X - GetStringWidth(FONT_SMALL_NARROW, sText_CardHintInfoA, 0);
        moveInfoX = TCG_UI_CARD_HINT_RIGHT_X - GetStringWidth(FONT_SMALL_NARROW, sText_CardHintMoveInfoStart, 0);
        if (infoX < 0)
            infoX = 0;
        if (moveInfoX < 0)
            moveInfoX = 0;
        AddTextPrinterParameterized4(TCG_WIN_CARD_HINT, FONT_SMALL_NARROW,
            infoX, 4, 0, 0, sTcgCardTextColors, TEXT_SKIP_DRAW, sText_CardHintInfoA);
        AddTextPrinterParameterized4(TCG_WIN_CARD_HINT, FONT_SMALL_NARROW,
            moveInfoX, 16, 0, 0, sTcgCardTextColors, TEXT_SKIP_DRAW, sText_CardHintMoveInfoStart);
    }
    PutWindowTilemap(TCG_WIN_CARD_HINT);
    CopyWindowToVram(TCG_WIN_CARD_HINT, COPYWIN_GFX);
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

void TcgBattleUi_RestoreCardViewerPalettes(void)
{
    // The card stays visible during the closing slide, so its body/energy
    // palettes must be restored while cardClosing is still set as well. Other
    // palette restores (message cleanup, animation teardown) reload the default
    // battle card palette; without this the closing card flashed grey/white.
    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && (sTcgUi.cardOpen || sTcgUi.cardClosing))
        TcgUi_LoadCardViewerPalettes(TcgUi_CardInfo());
}

static void TcgUi_DestroyActionSnapshots(void)
{
    u8 i;

    sTcgUi.cardSnapshotDestroyPending = FALSE;
    for (i = 0; i < sTcgUi.cardSnapshotCount && i < 6; i++)
    {
        u8 id = sTcgUi.cardSnapSprites[i];

        if (id < MAX_SPRITES && gSprites[id].inUse)
            DestroySprite(&gSprites[id]);
        sTcgUi.cardSnapSprites[i] = MAX_SPRITES;
    }
    for (i = 0; i < sTcgUi.cardSnapshotSheets && i < 3; i++)
        FreeSpriteTilesByTag(TAG_TCG_UI_ACTION_SNAP(i));
    if (sTcgUi.cardSnapshotSheets != 0)
        FreeSpritePaletteByTag(TAG_TCG_UI_ACTION_SNAP_PAL);
    sTcgUi.cardSnapshotCount = 0;
    sTcgUi.cardSnapshotSheets = 0;
}

static bool8 TcgUi_CreateActionSnapshots(void)
{
    const struct TcgCardInfo *info = TcgUi_CardInfo();
    u16 pal[16];
    u8 i, t;

    for (i = 0; i < 6; i++)
        sTcgUi.cardSnapSprites[i] = MAX_SPRITES;
    sTcgUi.cardSnapshotCount = 0;
    sTcgUi.cardSnapshotSheets = 0;
    if (sTcgUi.cardActionCount == 0)
        return TRUE;

    for (i = 0; i < 16; i++)
        pal[i] = sTcgCardBgPalette[i];
    pal[3] = TcgUi_CardBodyColor(info);
    if (LoadSpritePaletteWithTag(pal, TAG_TCG_UI_ACTION_SNAP_PAL) == 0xFF)
        return FALSE;

    for (i = 0; i < sTcgUi.cardActionCount && i < 3; i++)
    {
        u32 winId = TCG_WIN_CARD_ACTION_1 + i;
        const u8 *src = gWindows[winId].tileData;
        u8 *dst = sTcgActionSnapTiles;
        struct SpriteSheet sheet;
        struct SpriteTemplate tpl;
        u8 leftId, rightId;

        // Window tileData is already tiled in row-major order (6x2 tiles for
        // the 48x16 button). Reorder it for a 32x16 sprite (4x2 tiles) plus a
        // 16x16 sprite (2x2 tiles).
        for (t = 0; t < 4; t++)
            CpuCopy32(src + t * 32, dst + t * 32, 32);
        for (t = 0; t < 4; t++)
            CpuCopy32(src + (6 + t) * 32, dst + (4 + t) * 32, 32);
        for (t = 0; t < 2; t++)
            CpuCopy32(src + (4 + t) * 32, dst + (8 + t) * 32, 32);
        for (t = 0; t < 2; t++)
            CpuCopy32(src + (10 + t) * 32, dst + (10 + t) * 32, 32);

        sheet.data = sTcgActionSnapTiles;
        sheet.size = sizeof(sTcgActionSnapTiles);
        sheet.tag = TAG_TCG_UI_ACTION_SNAP(i);
        if (LoadSpriteSheet(&sheet) == TAG_NONE)
            break;
        sTcgUi.cardSnapshotSheets++;

        tpl.tileTag = sheet.tag;
        tpl.paletteTag = TAG_TCG_UI_ACTION_SNAP_PAL;
        tpl.oam = &sTcgUiActionSnapLeftOam;
        tpl.anims = NULL;
        tpl.images = NULL;
        tpl.affineAnims = gDummySpriteAffineAnimTable;
        tpl.callback = SpriteCallbackDummy;
        leftId = CreateSprite(&tpl, 200, 64 + 16 * i, 1);
        if (leftId >= MAX_SPRITES)
            break;
        gSprites[leftId].oam.priority = 0;
        sTcgUi.cardSnapSprites[sTcgUi.cardSnapshotCount++] = leftId;

        tpl.oam = &sTcgUiActionSnapRightOam;
        rightId = CreateSprite(&tpl, 224, 64 + 16 * i, 1);
        if (rightId >= MAX_SPRITES)
            break;
        gSprites[rightId].oam.priority = 0;
        gSprites[rightId].oam.tileNum += 8;
        sTcgUi.cardSnapSprites[sTcgUi.cardSnapshotCount++] = rightId;
    }
    if (i < sTcgUi.cardActionCount)
    {
        TcgUi_DestroyActionSnapshots();
        FreeSpritePaletteByTag(TAG_TCG_UI_ACTION_SNAP_PAL);
        return FALSE;
    }
    return TRUE;
}

static void TcgUi_CancelCardRaiseState(void)
{
    TcgUi_DestroyActionSnapshots();
    sTcgUi.cardRaiseAnimating = FALSE;
    sTcgUi.cardRaiseUp = FALSE;
    sTcgUi.cardRaiseAnim = 0;
    sTcgUi.cardRaiseFrom = 0;
    sTcgUi.cardRaiseTo = 0;
    sTcgUi.cardRaiseFrame = 0;
    sTcgUi.cardMoveInfoOpen = FALSE;
}

static void TcgUi_FinishCardRaiseAnimation(void)
{
    bool8 up = (sTcgUi.cardRaiseTo > 0);

    // Keep the action snapshots alive for one more frame: the fixed BG0
    // buttons only return with the deferred tilemap upload, so removing the
    // OBJ copies before that upload lands would leave one empty frame.
    if (sTcgUi.cardSnapshotCount != 0 || sTcgUi.cardSnapshotSheets != 0)
        sTcgUi.cardSnapshotDestroyPending = TRUE;
    sTcgUi.cardRaiseAnimating = FALSE;
    sTcgUi.cardRaiseAnim = up ? TCG_UI_CARD_RAISE_PX : 0;
    sTcgUi.cardRaiseUp = up;
    sTcgUi.cardRaiseFrame = 0;
    if (sTcgUi.cardOpen)
    {
        TcgUi_FinishCardRaiseLayout(up);
        TcgUi_UpdateCardFinger(TRUE);
    }
}

static void TcgUi_TickCardRaise(void)
{
    if (!sTcgUi.cardRaiseAnimating)
    {
        if (sTcgUi.cardSnapshotDestroyPending)
            TcgUi_DestroyActionSnapshots();
        return;
    }
    sTcgUi.cardRaiseFrame++;
    if (sTcgUi.cardRaiseFrame >= TCG_UI_CARD_RAISE_FRAMES)
    {
        TcgUi_FinishCardRaiseAnimation();
        return;
    }
    sTcgUi.cardRaiseAnim = sTcgUi.cardRaiseFrom
        + ((sTcgUi.cardRaiseTo - sTcgUi.cardRaiseFrom) * sTcgUi.cardRaiseFrame)
          / TCG_UI_CARD_RAISE_FRAMES;
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
        gSprites[sTcgUi.artSprite].y = 56 - sTcgUi.cardSlideVOFS - TcgUi_CardRaisePx();
    TcgUi_UpdateCardFinger(TRUE);
}

static void TcgUi_DestroyArtSprite(void)
{
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
    {
        if (gSprites[sTcgUi.artSprite].oam.affineMode & ST_OAM_AFFINE_ON_MASK)
            FreeOamMatrix(gSprites[sTcgUi.artSprite].oam.matrixNum);
        TcgCardIcon_DestroyCardArtSprite(sTcgUi.artSprite, sTcgUi.artFrontPic);
    }
    sTcgUi.artSprite = MAX_SPRITES;
    sTcgUi.artCardId = 0;
    sTcgUi.artFrontPic = FALSE;
}

static u32 TcgUi_CardDimMask(void)
{
    u32 mask = 0xFFFF;
    u8 fingerSlot = IndexOfSpritePaletteTag(TAG_TCG_UI_FINGER_PAL);
    u8 artSlot = 0xFF;
    u8 i;

    mask &= ~(1u << TCG_ENERGY_ICON_PALETTE_BATTLE);
    mask &= ~(1u << 10);
    // BG palette 0 holds the textbox text palette (white message / Move Info
    // description text). Keep it un-dimmed so overlays over the dimmed board
    // stay crisp white instead of turning grey.
    mask &= ~(1u << 0);
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
        artSlot = gSprites[sTcgUi.artSprite].oam.paletteNum;
    for (i = 0; i < 16; i++)
    {
        if (i != fingerSlot && i != artSlot)
            mask |= 1u << (16 + i);
    }
    return mask;
}

// Gradual card-viewer board dim, matching the reference card screen: the
// background dims in coeff steps 0..8 every 5 frames while the card slides in,
// and undims back to 0 when the card closes.
static void TcgUi_TickCardDim(void)
{
    if (!sTcgUi.cardDimActive)
        return;
    if (++sTcgUi.cardDimTimer <= 4)
        return;
    sTcgUi.cardDimTimer = 0;
    BlendPalettes(TcgUi_CardDimMask(), sTcgUi.cardDim, RGB_BLACK);
    sTcgUi.cardDimApplied = sTcgUi.cardDim;
    if (sTcgUi.cardDim == sTcgUi.cardDimTarget)
        sTcgUi.cardDimActive = FALSE;
    else if (sTcgUi.cardDim < sTcgUi.cardDimTarget)
        sTcgUi.cardDim++;
    else
        sTcgUi.cardDim--;
}

void TcgBattleUi_ReapplyCardDimToPalette(u32 paletteOffset, u32 size)
{
    u32 firstPal, endPal, mask, i;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || sTcgClassicCaptureEpilogue)
        return;
    if (!sTcgUi.cardOpen && !sTcgUi.cardClosing)
        return;
    if (sTcgUi.cardDimApplied == 0)
        return;

    firstPal = paletteOffset / 16;
    endPal = (paletteOffset + size / 2 + 15) / 16;
    mask = TcgUi_CardDimMask();
    for (i = firstPal; i < endPal && i < 32; i++)
    {
        if (mask & (1u << i))
            BlendPalette(i * 16, 16, sTcgUi.cardDimApplied, RGB_BLACK);
    }
}

// Fast 4bpp window rectangle fill. The stock FillBitmapRect4Bit walks every
// pixel with a tiled-address calculation, which made a full card redraw take
// ~15 frames and froze the finger spring whenever the card was refreshed mid
// glide. Fill whole 8-pixel tile rows with one 32-bit store and only mask the
// two edge bytes.
static void TcgUi_FillWindowRect(u32 winId, u8 fillValue, s16 x, s16 y, s16 w, s16 h)
{
    struct Window *win = &gWindows[winId];
    s32 winW = win->window.width * 8;
    s32 winH = win->window.height * 8;
    s32 x0 = x, y0 = y;
    s32 x1 = x + w, y1 = y + h;
    u8 fillLo, fillHi;
    u8 *tiles;
    s32 widthTiles;
    s32 row;

    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > winW)
        x1 = winW;
    if (y1 > winH)
        y1 = winH;
    if (x0 >= x1 || y0 >= y1)
        return;

    fillLo = fillValue & 0x0F;
    fillHi = fillValue & 0xF0;
    tiles = win->tileData;
    widthTiles = win->window.width;

    for (row = y0; row < y1; row++)
    {
        u8 *rowBase = tiles + (((row >> 3) * widthTiles) << 5) + ((row & 7) << 2);
        s32 col = x0;

        while (col < x1)
        {
            s32 tileCol = col >> 3;
            s32 tileStart = tileCol << 3;
            s32 tileEnd = tileStart + 8;
            s32 segEnd = (x1 < tileEnd) ? x1 : tileEnd;
            u8 *tileRow = rowBase + (tileCol << 5);

            if (col == tileStart && segEnd == tileEnd)
            {
                *(u32 *)tileRow = fillValue * 0x01010101u;
            }
            else
            {
                s32 b0 = (col & 7) >> 1;
                s32 b1 = ((segEnd - 1) & 7) >> 1;
                s32 b;

                for (b = b0; b <= b1; b++)
                {
                    s32 pixel = tileStart + b * 2;
                    u8 v = tileRow[b];

                    if (col <= pixel)
                        v = (v & 0xF0) | fillLo;
                    if (segEnd >= pixel + 2)
                        v = (v & 0x0F) | fillHi;
                    tileRow[b] = v;
                }
            }
            col = segEnd;
        }
    }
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
            TcgUi_FillWindowRect(winId, PIXEL_FILL(color), x + inset, y + row, w - 2 * inset, 1);
    }
}

static void TcgUi_HideCardWindow(u32 windowId)
{
    // Only mark the window pixels as absent in the shared BG0 tilemap buffer.
    // The whole tilemap is uploaded once after the card draw batch: queueing a
    // per-window COPYWIN_FULL (tiles + 2 KiB BG0 tilemap) for every hidden
    // sub-window overflowed the VBlank DMA budget and exposed half-built card
    // frames (flickering transparent gaps) while the viewer was opening.
    ClearWindowTilemap(windowId);
}

static void TcgUi_QueueCardTilemapCommit(void)
{
    u16 ime = REG_IME;

    // Queue the BG0 tilemap and arm the matching raise-offset commit as one
    // atomic step so a VBlank cannot observe the new scroll offset with the
    // old map (or the new map with the old offset) while DrawCard is running.
    REG_IME = 0;
    CopyBgTilemapBufferToVram(0);
    sTcgUi.cardScrollCommit = TRUE;
    REG_IME = ime;
}

void TcgBattleUi_FlushCardTilemap(void)
{
    if (!sTcgUi.cardTilemapPending)
        return;
    sTcgUi.cardTilemapPending = FALSE;
    TcgUi_QueueCardTilemapCommit();
}

static void TcgUi_ResetCardCostWidths(void)
{
    // Cost windows shrink to their actual cost width each draw. Restore the
    // template width before clearing so a narrower previous card cannot leave
    // stale cost tiles mapped outside the cleared rectangle.
    gWindows[TCG_WIN_CARD_COST_1].window.width = 5;
    gWindows[TCG_WIN_CARD_COST_2].window.width = 5;
    gWindows[TCG_WIN_CARD_COST_3].window.width = 5;
}

static void TcgUi_SetCardCostRows(u8 rowCount)
{
    // Two-move cards are raised half a row (8 px): slots 0..1 with the window
    // top shifted from 10/12 to 11/13, between the three-row layout and the
    // single-move middle row.
    u8 offset = (rowCount == 2) ? 1 : 0;
    u8 raise = TcgUi_CardRaiseTiles();

    gWindows[TCG_WIN_CARD_COST_1].window.tilemapTop = 10 + offset - raise;
    gWindows[TCG_WIN_CARD_COST_2].window.tilemapTop = 12 + offset - raise;
    gWindows[TCG_WIN_CARD_COST_3].window.tilemapTop = 14 - raise;
}

static void TcgUi_SetMessageWindowBottom(bool8 bottom)
{
    struct Window *win;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || B_WIN_MSG >= WINDOWS_MAX)
        return;
    win = &gWindows[B_WIN_MSG];
    if (bottom && win->window.tilemapTop == 18)
        return;
    if (!bottom && win->window.tilemapTop == 7)
        return;
    ClearWindowTilemap(B_WIN_MSG);
    win->window.tilemapLeft = 1;
    win->window.tilemapTop = bottom ? 18 : 7;
    win->window.width = 23;
    win->window.height = bottom ? 2 : 4;
    CopyWindowToVram(B_WIN_MSG, COPYWIN_MAP);
}

static void TcgUi_ClearCardWindows(void)
{
    u8 i;
    TcgUi_ResetCardCostWidths();
    TcgUi_HideCardWindow(TCG_WIN_CARD_PANEL);
    TcgUi_HideCardWindow(TCG_WIN_CARD_WEAK);
    TcgUi_HideCardWindow(TCG_WIN_CARD_RETREAT);
    TcgUi_HideCardWindow(TCG_WIN_CARD_HINT);
    for (i = 0; i < 3; i++)
    {
        TcgUi_HideCardWindow(TCG_WIN_CARD_COST_1 + i);
        TcgUi_HideCardWindow(TCG_WIN_CARD_ACTION_1 + i);
    }
    sTcgUi.cardTilemapPending = TRUE;
}

static void TcgUi_FinishCardCloseAnimation(void)
{
    if (sTcgUi.cardSlideAnim < NUM_COMFY_ANIMS
     && gComfyAnims[sTcgUi.cardSlideAnim].inUse)
        ReleaseComfyAnim(sTcgUi.cardSlideAnim);
    sTcgUi.cardSlideAnim = INVALID_COMFY_ANIM;
    sTcgUi.cardSlideVOFS = 0;
    sTcgUi.cardClosing = FALSE;
    sTcgUi.cardHandMode = FALSE;
    TcgUi_DestroyArtSprite();
    TcgUi_ClearCardWindows();
    if (!sTcgUi.msgClearPending)
        TcgUi_SetMessageWindowBottom(FALSE);
    sTcgUi.cardDim = 0;
    TcgUi_SetCardDimTarget(0);
    CpuCopy16(gPlttBufferUnfaded, gPlttBufferFaded, PLTT_SIZE);
    sTcgUi.cardDimApplied = 0;
    TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);
    TcgBattleUi_LoadCardPalette();
    TcgBattleUi_UpdateBlend();
}

static void TcgUi_UpdateCardFinger(bool8 snap)
{
    s16 x = 0, y = 0;
    s16 raise = TcgUi_CardRaisePx();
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
        y = 56 + 16 * sTcgUi.cardAction - raise;
        show = TRUE;
    }
    else
    {
        u8 moves = TcgBattleUi_GetCardMoveCount();
        u8 slot;

        if (moves == 0)
            sTcgUi.cardMove = 0;
        else if (sTcgUi.cardMove >= moves)
            sTcgUi.cardMove = moves - 1;
        // Same row slots as TcgUi_DrawCard: one move sits in the middle row,
        // two moves use the top two rows (0..1) and three moves use rows 0..2.
        if (moves <= 1)
            slot = 1;
        else
            slot = sTcgUi.cardMove;
        // Match the action buttons' cursor anchor: there the target y is the
        // top edge of the 16 px row (56) and the 32x32 hand occupies screen
        // y=44..63, hovering slightly above the row. Move rows sit at cost
        // window tops 80/96/112 (slots 0/1/2), so anchor the hand at those
        // same top edges; its right edge stays just left of the damage
        // number (target x=153 -> palm x=144..157, digits start at x=158).
        x = 153;
        y = 80 + 16 * slot - raise;
        if (moves == 2)
            y += 8;
        show = TRUE;
    }
    if (show)
        TcgUi_SetFingerTarget(x, y, snap);
}

static u8 TcgUi_CardActionString(u8 action, const u8 **out)
{
    if (sTcgUi.cardHandMode)
    {
        if (action == TCG_CARD_ACTION_PLAY)
        {
            *out = sText_ActionSendOut;
            return 1;
        }
        *out = sText_ActionView;
        return 1;
    }
    if (action == TCG_CARD_ACTION_PLAY)
    {
        *out = (sTcgUi.cardSide == B_SIDE_PLAYER) ? sText_ActionPlay : sText_ActionView;
        return 1;
    }
    if (action == TCG_CARD_ACTION_ATTACH) { *out = sText_ActionAttach; return 1; }
    if (action == TCG_CARD_ACTION_RETREAT) { *out = sText_ActionRetreat; return 1; }
    *out = sText_ActionPlay;
    return 0;
}

static u8 TcgUi_CardCostWindowTiles(const struct TcgEnergyCostLayout *layout)
{
    u16 px = 6 + layout->width;
    u8 tiles = (px + 7) / 8;

    if (tiles < 2)
        tiles = 2;
    if (tiles > 5)
        tiles = 5;
    return tiles;
}

static void TcgUi_DrawCardCostWindow(u32 winId, const struct TcgCardRow *row)
{
    struct TcgEnergyCostLayout layout;
    bool8 hasLayout = FALSE;

    if (row->isPower)
    {
        gWindows[winId].window.width = 5;
        FillWindowPixelBuffer(winId, PIXEL_FILL(1));
        TcgAbilityIcon_DrawToWindow(winId, 6, 5);
    }
    else if (row->cost != NULL
          && TcgEnergyCost_BuildLayoutWithSize(row->cost, FONT_SMALL, 32, FALSE, &layout))
    {
        hasLayout = TRUE;
        gWindows[winId].window.width = TcgUi_CardCostWindowTiles(&layout);
        FillWindowPixelBuffer(winId, PIXEL_FILL(1));
        TcgEnergyCost_DrawToWindow(winId, &layout, 6, 2, sTcgCardCostTextColors);
    }
    else
    {
        TcgUi_HideCardWindow(winId);
        return;
    }
    // Restore the card's left border columns (the window starts at x=64,
    // where the panel has its white outer edge at x=0 and dark ring at x=1).
    TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 0, 0, 1, 16);
    TcgUi_FillWindowRect(winId, PIXEL_FILL(4), 1, 0, 1, 16);
    (void)hasLayout;
    PutWindowTilemap(winId);
    CopyWindowToVram(winId, COPYWIN_GFX);
}

static void TcgUi_DrawCardSmallCostWindow(u32 winId, u8 energyType, u8 count, s16 x, bool8 showPlus20)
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
    if (winId == TCG_WIN_CARD_RETREAT)
    {
        // Normal right border for rows 0..12, then the rounded bottom-right
        // corner of the card on rows 13..15.
        TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 23, 0, 1, 13);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(4), 22, 0, 1, 13);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(4), 21, 13, 2, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 23, 13, 1, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(4), 0, 14, 22, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 22, 14, 2, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 0, 15, 23, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(0), 23, 15, 1, 1);
    }
    else
    {
        // Normal left border for rows 0..12, then the rounded bottom-left
        // corner of the card on rows 13..15.
        TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 0, 0, 1, 13);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(4), 1, 0, 1, 13);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 0, 13, 1, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(4), 1, 13, 2, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 0, 14, 2, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(4), 2, 14, 30, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(0), 0, 15, 1, 1);
        TcgUi_FillWindowRect(winId, PIXEL_FILL(3), 1, 15, 31, 1);
    }
    if (count == 2)
    {
        // Reference retreat row shows both 8x8 symbols touching (no gap).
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
            sTcgCardCostTextColors, TEXT_SKIP_DRAW, COMPOUND_STRING("+20"));
    PutWindowTilemap(winId);
    CopyWindowToVram(winId, COPYWIN_GFX);
}

static void TcgUi_CopyCardNameRange(u8 *dst, const u8 *src, u32 start, u32 end)
{
    u32 i;

    for (i = start; i < end; i++)
        dst[i - start] = src[i];
    dst[end - start] = EOS;
}

// Split an overlong move/ability name into two FONT_SMALL_NARROW lines. Prefer
// a space boundary so words stay whole, then fall back to any glyph boundary.
static bool8 TcgUi_SplitCardName(const u8 *name, u8 *line1, u8 *line2, s16 maxWidth)
{
    u32 total = StringLength(name);
    u32 i, split = 0;
    s32 bestWorst = 0x7FFF;
    bool8 found = FALSE;
    bool8 skipSpace = FALSE;
    u8 pass;

    for (pass = 0; pass < 2 && !found; pass++)
    {
        for (i = 1; i < total; i++)
        {
            s32 width1, width2, worst;

            if (pass == 0 && name[i] != CHAR_SPACE)
                continue;
            if (pass == 1 && name[i] == CHAR_SPACE)
                continue;
            TcgUi_CopyCardNameRange(line1, name, 0, i);
            TcgUi_CopyCardNameRange(line2, name, i + (pass == 0 ? 1 : 0), total);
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
    TcgUi_CopyCardNameRange(line1, name, 0, split);
    TcgUi_CopyCardNameRange(line2, name, split + (skipSpace ? 1 : 0), total);
    return TRUE;
}

static void TcgUi_DrawCardArtWindow(u32 panel)
{
    // Rounded art window matching the reference card: 104x60 rounded frame
    // at panel (4,19), 102x56 pale interior, rounded corners and the white
    // bevel line at the bottom edge. (The card panel starts at screen y=8;
    // the +8 card origin offset puts the frame at screen y=27..86.)
    TcgUi_FillWindowRect(panel, PIXEL_FILL(2), 5, 19, 102, 1);
    TcgUi_FillWindowRect(panel, PIXEL_FILL(2), 4, 20, 104, 58);
    TcgUi_FillWindowRect(panel, PIXEL_FILL(2), 5, 78, 102, 1);

    TcgUi_FillWindowRect(panel, PIXEL_FILL(4), 6, 20, 100, 1);
    TcgUi_FillWindowRect(panel, PIXEL_FILL(4), 5, 21, 102, 54);
    TcgUi_FillWindowRect(panel, PIXEL_FILL(4), 6, 75, 100, 1);

    // Bevel: white corner pixels on the dark seam row and a white line below.
    TcgUi_FillWindowRect(panel, PIXEL_FILL(1), 5, 76, 1, 1);
    TcgUi_FillWindowRect(panel, PIXEL_FILL(1), 106, 76, 1, 1);
    TcgUi_FillWindowRect(panel, PIXEL_FILL(1), 6, 77, 100, 1);
}

static const u8 sText_TcgYes[] = _("Yes");
static const u8 sText_TcgNo[] = _("No");

static void TcgUi_DrawYesNoWindow(void)
{
    if (!sTcgUi.yesNoActive)
        return;
    FillWindowPixelBuffer(B_WIN_YESNO, PIXEL_FILL(0));
    // Match the 16 px Play/Attach/Retreat pitch and centre the two-button
    // group vertically on the action column (window top 64, midpoint 80).
    for (u8 i = 0; i < 2; i++)
    {
        s16 y = (i == 0) ? 0 : 16;
        const u8 *label = (i == 0) ? sText_TcgYes : sText_TcgNo;
        u8 selected = (sTcgUi.yesNoCursor == i);
        const u8 *colors = sTcgCardButtonText;

        (void)selected;
        TcgUi_FillRoundedWindow(B_WIN_YESNO, 6, 0, y, 48, 16, 2);
        TcgUi_FillRoundedWindow(B_WIN_YESNO, 7, 1, y + 1, 46, 14, 1);
        AddTextPrinterParameterized4(B_WIN_YESNO, FONT_SMALL_NARROW,
            (48 - GetStringWidth(FONT_SMALL_NARROW, label, 0)) / 2, y + 1, 0, 0,
            colors, TEXT_SKIP_DRAW, label);
    }
    PutWindowTilemap(B_WIN_YESNO);
    CopyWindowToVram(B_WIN_YESNO, COPYWIN_FULL);
    if (TcgBattleUi_IsShiftedBattle())
    {
        if (sTcgUi.fingerSprite >= MAX_SPRITES || !gSprites[sTcgUi.fingerSprite].inUse)
            TcgUi_EnsureSprites();
        if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
        {
            // No snap: the spring glides the hand between Yes and No (and
            // from the right edge on first open, set by DrawYesNoChoice).
            TcgUi_SetFingerTarget(218, sTcgUi.yesNoCursor ? 80 : 64, FALSE);
            gSprites[sTcgUi.fingerSprite].invisible = FALSE;
        }
    }
}

void TcgBattleUi_DrawYesNoChoice(void)
{
    bool8 firstShow = !sTcgUi.yesNoActive;
    bool8 fingerWasVisible = sTcgUi.fingerSprite < MAX_SPRITES
        && gSprites[sTcgUi.fingerSprite].inUse
        && !gSprites[sTcgUi.fingerSprite].invisible;

    sTcgUi.yesNoActive = TRUE;
    if (sTcgUi.cardOpen)
    {
        for (u8 i = 0; i < 3; i++)
            TcgUi_HideCardWindow(TCG_WIN_CARD_ACTION_1 + i);
    }
    if (firstShow)
    {
        if (sTcgUi.fingerSprite >= MAX_SPRITES || !gSprites[sTcgUi.fingerSprite].inUse)
            TcgUi_EnsureSprites();
        if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
        {
            if (!fingerWasVisible)
            {
                // A prompt with no on-screen cursor (the wild encounter
                // confirm) starts just off the right edge so the finger
                // slides in and lands on Yes instead of popping in.
                TcgUi_SetFingerTarget(DISPLAY_WIDTH + 8, 64, TRUE);
            }
            // When the finger was already on screen (Play/Attach/Retreat,
            // END TURN, field selection) leave it where it is: DrawYesNoWindow
            // retargets it to Yes so the spring glides from its current
            // position instead of vanishing and re-entering from the right.
        }
    }
    TcgUi_DrawYesNoWindow();
}

void TcgBattleUi_SetYesNoCursor(u8 cursorPosition)
{
    sTcgUi.yesNoCursor = cursorPosition ? 1 : 0;
    if (sTcgUi.yesNoActive)
        TcgUi_DrawYesNoWindow();
}

void TcgBattleUi_ClearYesNoWindow(void)
{
    sTcgUi.yesNoActive = FALSE;
    ClearWindowTilemap(B_WIN_YESNO);
    CopyWindowToVram(B_WIN_YESNO, COPYWIN_GFX);
    if (sTcgUi.cardOpen)
    {
        TcgUi_DrawCard();
        // Hand control straight back to the card focus so the cursor glides
        // out of the Yes/No column without blinking out for a frame.
        TcgUi_UpdateCardFinger(FALSE);
    }
    else
    {
        CopyBgTilemapBufferToVram(0);
        if (sTcgUi.boardActive)
            TcgUi_UpdateFocusFinger(FALSE);
        else if (sTcgUi.fingerSprite < MAX_SPRITES
              && gSprites[sTcgUi.fingerSprite].inUse)
            gSprites[sTcgUi.fingerSprite].invisible = TRUE;
    }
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
    sTcgUi.cardDirty = FALSE;

    TcgUi_LoadCardViewerPalettes(info);

    // Reset cost widths and clear the previous card footprint before moving
    // any window (Move Info raises every card element except the action
    // buttons). All clears only touch the shared BG0 tilemap buffer; the whole
    // tilemap is uploaded once at the end of this draw.
    TcgUi_ResetCardCostWidths();
    TcgUi_HideCardWindow(TCG_WIN_CARD_PANEL);
    TcgUi_HideCardWindow(TCG_WIN_CARD_WEAK);
    TcgUi_HideCardWindow(TCG_WIN_CARD_RETREAT);
    TcgUi_HideCardWindow(TCG_WIN_CARD_HINT);
    for (i = 0; i < 3; i++)
    {
        TcgUi_HideCardWindow(TCG_WIN_CARD_COST_1 + i);
        TcgUi_HideCardWindow(TCG_WIN_CARD_ACTION_1 + i);
    }
    gWindows[TCG_WIN_CARD_PANEL].window.tilemapTop = 1 - TcgUi_CardRaiseTiles();
    gWindows[TCG_WIN_CARD_WEAK].window.tilemapTop = 16 - TcgUi_CardRaiseTiles();
    gWindows[TCG_WIN_CARD_RETREAT].window.tilemapTop = 16 - TcgUi_CardRaiseTiles();
    TcgUi_SetCardCostRows(rowCount);

    // Card body: outer white rounded border, 1px dark ring, card body fill.
    // The panel window starts at screen y=8; y=8 here places the card at
    // screen y=16..143. Radius 1 on the outer shape gives the 1px rounded
    // corners of the reference card.
    FillWindowPixelBuffer(panel, PIXEL_FILL(0));
    TcgUi_FillRoundedWindow(panel, 1, 0, 8, 112, 128, 1);
    TcgUi_FillRoundedWindow(panel, 2, 1, 9, 110, 126, 1);
    TcgUi_FillRoundedWindow(panel, 3, 2, 10, 108, 124, 1);

    // Art window: rounded dark frame, pale interior and the white/dark
    // bevel along the bottom edge (matches the reference card mockup).
    TcgUi_DrawCardArtWindow(panel);

    // Header: card name at the left, "HP <max>" right-aligned to x=168.
    // y=7 (screen line 15) puts the glyph top at screen y=19 like the mockup.
    if (info != NULL && TcgCard_GetName(info) != NULL)
    {
        u8 nameBuf[32];
        u8 *end = StringCopy(nameBuf, TcgCard_GetName(info));
        *end = EOS;
        WrapFontIdToFit(nameBuf, end, FONT_SMALL_NARROW, 60);
        AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW, 5, 7, 0, 0,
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
            106 - GetStringWidth(FONT_SMALL_NARROW, hpBuf, 0), 7, 0, 0,
            sTcgCardTextColors, TEXT_SKIP_DRAW, hpBuf);
    }

    // Move / Ability rows: a single move sits in the middle (reference) row;
    // two moves use the top two rows (0..1) so they stay vertically centered,
    // and three rows use slots 0..2. Cost icons are drawn in the palette-8
    // windows, names directly after the costs and damage right-aligned to x=171.
    for (i = 0; i < rowCount && i < 3; i++)
    {
        const u8 *colors = sTcgCardTextColors;
        const u8 *rowName = rows[i].name != NULL ? rows[i].name : gText_OneDash;
        u8 nameBuf[40];
        u8 damageBuf[8];
        u8 *end;
        u8 slot = (rowCount == 1) ? 1 : i;
        // Glyph pixels start 2 px below the row origin; raising the row by
        // 1 px aligns the 10 px caps with the 11 px cost icons (ref: text
        // rows 101..110, icons 100..110 in the single-move slot).
        s16 textY = (slot == 0) ? 74 : (slot == 1) ? 90 : 106;
        struct TcgEnergyCostLayout costLayout;
        s16 nameScreen = 82;
        s16 nameX;
        s16 maxNameWidth;
        s16 damageWidth = 0;
        s16 nameRight;

        if (rowCount == 2)
            textY += 8;

        if (rows[i].isPower)
        {
            nameScreen = 70 + 32 + 3;
        }
        else if (rows[i].cost != NULL
              && TcgEnergyCost_BuildLayoutWithSize(rows[i].cost, FONT_SMALL, 32, FALSE, &costLayout))
        {
            s16 winEnd = 64 + TcgUi_CardCostWindowTiles(&costLayout) * 8;

            nameScreen = 70 + costLayout.width + 3;
            if (nameScreen < winEnd)
                nameScreen = winEnd;
        }
        nameX = nameScreen - 64;

        if (sTcgUi.cardFocusKind == 1 && sTcgUi.cardMove == i)
            colors = sTcgCardTextSelected;
        if (rows[i].damage > 0)
        {
            u8 *dend = ConvertIntToDecimalStringN(damageBuf, rows[i].damage, STR_CONV_MODE_LEFT_ALIGN, 3);

            *dend = EOS;
            damageWidth = GetStringWidth(FONT_NORMAL, damageBuf, 0);
        }
        nameRight = (rows[i].damage > 0) ? (107 - damageWidth - 1) : 94;
        maxNameWidth = nameRight - nameX;
        if (maxNameWidth < 24)
            maxNameWidth = 24;

        {
            u32 fittedFont = GetFontIdToFit(rowName, FONT_NORMAL, 0, maxNameWidth);
            bool8 fitsOneLine = GetStringWidth(fittedFont, rowName, 0) <= maxNameWidth;
            u8 line1[40];
            u8 line2[40];

            if (fitsOneLine)
            {
                end = StringCopy(nameBuf, rowName);
                *end = EOS;
                WrapFontIdToFit(nameBuf, end, FONT_NORMAL, maxNameWidth);
                AddTextPrinterParameterized4(panel, FONT_NORMAL, nameX, textY, 0, 0,
                    colors, TEXT_SKIP_DRAW, nameBuf);
            }
            else if (TcgUi_SplitCardName(rowName, line1, line2, maxNameWidth))
            {
                // Two small-font lines fit a 16 px row. On the lower row of a
                // two-row card there is free space below the compressed rows,
                // so nudge the wrapped name down to keep a visible gap from
                // the row above.
                s16 wrapShift = (rowCount == 2 && i == 1) ? 3 : 0;

                AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW, nameX, textY - 6 + wrapShift, 0, 0,
                    colors, TEXT_SKIP_DRAW, line1);
                AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW, nameX, textY + 2 + wrapShift, 0, 0,
                    colors, TEXT_SKIP_DRAW, line2);
            }
            else
            {
                AddTextPrinterParameterized4(panel, FONT_SMALL_NARROW, nameX, textY - 2, 0, 0,
                    colors, TEXT_SKIP_DRAW, rowName);
            }
        }
        if (rows[i].damage > 0)
        {
            AddTextPrinterParameterized4(panel, FONT_NORMAL,
                107 - damageWidth, textY, 0, 0,
                colors, TEXT_SKIP_DRAW, damageBuf);
        }
    }

    // With no move rows the reference-style bottom strip is empty; weakness
    // and retreat are drawn by their palette-8 windows below.

    // Place the card panel before the overlapping cost/button windows so their
    // tilemap entries are written on top of the panel tiles.
    PutWindowTilemap(panel);
    CopyWindowToVram(panel, COPYWIN_GFX);

    for (i = 0; i < 3; i++)
    {
        u8 rowIndex = 0xFF;

        if (rowCount == 1 && i == 1)
            rowIndex = 0;
        else if (rowCount >= 2 && i < rowCount)
            rowIndex = i;
        if (rowIndex != 0xFF)
            TcgUi_DrawCardCostWindow(TCG_WIN_CARD_COST_1 + i, &rows[rowIndex]);
    }
    if (info != NULL && !TcgCard_IsTrainerLike(info)
     && info->weaknessType < NUM_ENERGY_TYPES)
        TcgUi_DrawCardSmallCostWindow(TCG_WIN_CARD_WEAK, info->weaknessType, 1, 6, TRUE);
    if (info != NULL && !TcgCard_IsTrainerLike(info) && info->retreatCost > 0)
    {
        u8 retreat = info->retreatCost > 2 ? 2 : info->retreatCost;
        // Right-align the retreat cost against the card's right border: a
        // single icon sits in the right slot (x=12) so its edge matches the
        // right icon of a two-cost row (x=4 and x=12).
        TcgUi_DrawCardSmallCostWindow(TCG_WIN_CARD_RETREAT, ENERGY_COLORLESS, retreat,
            (retreat >= 2) ? 4 : 12, FALSE);
    }

    // Action buttons on the right of the card. During the Move Info slide
    // they are hidden from BG0 and shown as fixed-position snapshots instead
    // so only the card and hints slide.
    if (!sTcgUi.cardRaiseAnimating)
    {
        for (i = 0; i < 3; i++)
        {
            u32 winId = TCG_WIN_CARD_ACTION_1 + i;
            if (i >= sTcgUi.cardActionCount)
                continue;
            {
                const u8 *label;
                const u8 *colors = sTcgCardButtonText;
                u8 selected = (sTcgUi.cardFocusKind == 0 && sTcgUi.cardAction == i);
                u8 enabled = (sTcgUi.cardActionEnabledMask & (1u << i)) != 0;

                // The action buttons stay pinned on the right when Move Info
                // raises the card.
                gWindows[winId].window.tilemapTop = 7 + 2 * i;
                TcgUi_CardActionString(i, &label);
                if (!enabled)
                    colors = sTcgCardButtonDisabled;
                else if (selected)
                    colors = sTcgCardButtonSelected;
                FillWindowPixelBuffer(winId, PIXEL_FILL(0));
                TcgUi_FillRoundedWindow(winId, 6, 0, 0, 48, 16, 2);
                TcgUi_FillRoundedWindow(winId, enabled ? 7 : 5, 1, 1, 46, 14, 1);
                AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW,
                    (48 - GetStringWidth(FONT_SMALL_NARROW, label, 0)) / 2, 1, 0, 0,
                    colors, TEXT_SKIP_DRAW, label);
                PutWindowTilemap(winId);
                CopyWindowToVram(winId, COPYWIN_GFX);
            }
        }
    }

    // Art sprite: existing card icon scaled up to fill the art window.
    if (info != NULL)
    {
        if (sTcgUi.artCardId != info->cardId || sTcgUi.artSprite >= MAX_SPRITES
         || !gSprites[sTcgUi.artSprite].inUse)
        {
            bool8 isFront = !TcgCard_IsTrainerLike(info);

            TcgUi_DestroyArtSprite();
            sTcgUi.artFrontPic = isFront;
            sTcgUi.artSprite = TcgCardIcon_CreateCardArtSprite(info->cardId, 120, 56, 0);
            sTcgUi.artCardId = info->cardId;
            if (sTcgUi.artSprite < MAX_SPRITES)
            {
                // Show the card artwork at 1:1 like the deck viewer's CARD DATA
                // panel. Fractional affine scaling (e.g. 0xE0 for the 64x64
                // front pic) resamples the sprite unevenly and makes it look
                // deformed, so keep the native size: 64x64 front pic for
                // Pokémon, centered 32x32 item icon for Trainer cards.
                gSprites[sTcgUi.artSprite].oam.priority = 0;
                gSprites[sTcgUi.artSprite].x = 120;
                gSprites[sTcgUi.artSprite].y = 56 - sTcgUi.cardSlideVOFS - TcgUi_CardRaisePx();
            }
        }
        if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
            gSprites[sTcgUi.artSprite].y = 56 - sTcgUi.cardSlideVOFS - TcgUi_CardRaisePx();
    }
    else
    {
        TcgUi_DestroyArtSprite();
    }

    // Key hints sit outside the card in the bottom-left corner and move with
    // the card when Move Info raises it. The two-line description uses the
    // same bottom strip as the under-card notice.
    TcgUi_DrawCardHints();
    if (sTcgUi.cardMoveInfoOpen && !sTcgUi.cardRaiseAnimating)
        TcgUi_DrawCardMoveInfoWindow();

    // One tilemap upload per draw, queued after every window's tile graphics,
    // so all of the card's tiles and its tilemap land in the same VBlank.
    // The map queue itself is deferred until BuildOamBuffer has rebuilt the
    // OAM buffer for the same frame (see TcgBattleUi_FlushCardTilemap).
    sTcgUi.cardTilemapPending = TRUE;
}

static void TcgUi_FinishCardRaiseLayout(bool8 up)
{
    const struct TcgCardInfo *info = TcgUi_CardInfo();
    struct TcgCardRow rows[3];
    u8 rowCount = TcgUi_BuildCardRows(info, rows);
    u32 panel = TCG_WIN_CARD_PANEL;
    u8 i;

    sTcgUi.cardDirty = FALSE;
    if (up)
    {
        // Opening: the raised layout was already drawn when the slide began;
        // just re-seat the fixed BG0 action buttons and draw the Move Info
        // description. Redrawing the whole card here overran VBlank and made
        // the last rise step stutter.
        for (i = 0; i < sTcgUi.cardActionCount && i < 3; i++)
        {
            u32 winId = TCG_WIN_CARD_ACTION_1 + i;
            gWindows[winId].window.tilemapTop = 7 + 2 * i;
            PutWindowTilemap(winId);
        }
        TcgUi_DrawCardMoveInfoWindow();
    }
    else
    {
        // Closing: the card tile graphics are still valid; only move the
        // windows back down one tile and re-seat the BG0 action buttons.
        TcgUi_HideCardWindow(panel);
        TcgUi_HideCardWindow(TCG_WIN_CARD_WEAK);
        TcgUi_HideCardWindow(TCG_WIN_CARD_RETREAT);
        TcgUi_HideCardWindow(TCG_WIN_CARD_HINT);
        for (i = 0; i < 3; i++)
        {
            TcgUi_HideCardWindow(TCG_WIN_CARD_COST_1 + i);
            TcgUi_HideCardWindow(TCG_WIN_CARD_ACTION_1 + i);
        }
        gWindows[panel].window.tilemapTop = 1;
        gWindows[TCG_WIN_CARD_WEAK].window.tilemapTop = 16;
        gWindows[TCG_WIN_CARD_RETREAT].window.tilemapTop = 16;
        gWindows[TCG_WIN_CARD_HINT].window.tilemapTop = TCG_UI_CARD_HINT_TOP;
        TcgUi_SetCardCostRows(rowCount);
        PutWindowTilemap(panel);
        for (i = 0; i < 3; i++)
        {
            u8 rowIndex = 0xFF;

            if (rowCount == 1 && i == 1)
                rowIndex = 0;
            else if (rowCount >= 2 && i < rowCount)
                rowIndex = i;
            if (rowIndex != 0xFF)
                PutWindowTilemap(TCG_WIN_CARD_COST_1 + i);
        }
        if (info != NULL && !TcgCard_IsTrainerLike(info)
         && info->weaknessType < NUM_ENERGY_TYPES)
            PutWindowTilemap(TCG_WIN_CARD_WEAK);
        if (info != NULL && !TcgCard_IsTrainerLike(info) && info->retreatCost > 0)
            PutWindowTilemap(TCG_WIN_CARD_RETREAT);
        if (sTcgUi.cardOpen)
            PutWindowTilemap(TCG_WIN_CARD_HINT);
        // Focus can move to the action column (for example Right closes Move
        // Info), so refresh the small action-button tile data for the current
        // selection before re-seating them in the map.
        for (i = 0; i < sTcgUi.cardActionCount && i < 3; i++)
        {
            u32 winId = TCG_WIN_CARD_ACTION_1 + i;
            const u8 *label;
            const u8 *colors = sTcgCardButtonText;
            u8 selected = (sTcgUi.cardFocusKind == 0 && sTcgUi.cardAction == i);
            u8 enabled = (sTcgUi.cardActionEnabledMask & (1u << i)) != 0;

            gWindows[winId].window.tilemapTop = 7 + 2 * i;
            TcgUi_CardActionString(i, &label);
            if (!enabled)
                colors = sTcgCardButtonDisabled;
            else if (selected)
                colors = sTcgCardButtonSelected;
            FillWindowPixelBuffer(winId, PIXEL_FILL(0));
            TcgUi_FillRoundedWindow(winId, 6, 0, 0, 48, 16, 2);
            TcgUi_FillRoundedWindow(winId, enabled ? 7 : 5, 1, 1, 46, 14, 1);
            AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW,
                (48 - GetStringWidth(FONT_SMALL_NARROW, label, 0)) / 2, 1, 0, 0,
                colors, TEXT_SKIP_DRAW, label);
            PutWindowTilemap(winId);
            CopyWindowToVram(winId, COPYWIN_GFX);
        }
    }
    if (sTcgUi.artSprite < MAX_SPRITES && gSprites[sTcgUi.artSprite].inUse)
        gSprites[sTcgUi.artSprite].y = 56 - sTcgUi.cardSlideVOFS - TcgUi_CardRaisePx();
    sTcgUi.cardTilemapPending = TRUE;
}

static void TcgUi_OpenCardInternal(u8 side, u8 slot, bool8 animateSlide)
{
    TcgUi_OpenCardInternalEx(side, slot, animateSlide, FALSE);
}

static void TcgUi_OpenCardInternalEx(u8 side, u8 slot, bool8 animateSlide, bool8 handMode)
{
    if (sTcgUi.cardClosing)
        TcgUi_FinishCardCloseAnimation();
    else
        TcgUi_FinishCardSlide();
    // Opening a card is an interactive return too: drop any message still
    // being held for a next-message replacement.
    TcgBattleUi_FlushPendingMessageClear();
    TcgUi_CancelCardRaiseState();
    TcgUi_ClearMoveInfoWindow();
    sTcgUi.cardOpen = TRUE;
    sTcgUi.cardHandMode = handMode;
    sTcgUi.cardSide = side;
    sTcgUi.cardSlot = slot;
    sTcgUi.cardActionCount = 0;
    sTcgUi.cardActionEnabledMask = 0;
    sTcgUi.cardFocusKind = 0;
    sTcgUi.cardAction = 0;
    sTcgUi.cardMove = 0;
    sTcgUi.cardMoveMode = FALSE;
    sTcgUi.cardMoveInfoOpen = FALSE;
    if (animateSlide)
    {
        // Slide the card viewer up from the bottom edge like the reference card
        // screen (160 px over 60 frames with ease-in-out).
        struct ComfyAnimEasingConfig config;
        InitComfyAnimConfig_Easing(&config);
        config.from = Q_24_8(-160);
        config.to = Q_24_8(0);
        config.durationFrames = 60;
        config.easingFunc = ComfyAnimEasing_EaseInOutQuad;
        sTcgUi.cardSlideAnim = CreateComfyAnim_Easing(&config);
        sTcgUi.cardSlideVOFS = (sTcgUi.cardSlideAnim < NUM_COMFY_ANIMS)
            ? ReadComfyAnimValueSmooth(&gComfyAnims[sTcgUi.cardSlideAnim]) : 0;
    }
    else
    {
        // Reopening a card that was just closed for an attach/action flow:
        // place it directly at its resting position instead of sliding it in
        // from the bottom edge again.
        sTcgUi.cardSlideAnim = INVALID_COMFY_ANIM;
        sTcgUi.cardSlideVOFS = 0;
    }
    // Messages shown while the card is open use the bottom textbox strip
    // instead of covering the card/board area.
    TcgUi_SetMessageWindowBottom(TRUE);
    TcgUi_MarkCardDirty();
    // Dim the battle board behind the card while keeping the cursor and the
    // card artwork bright. The actual card tiles are drawn once by the
    // per-frame flush so all windows land in VRAM in the same VBlank.
    TcgUi_SetCardDimTarget(8);
    TcgBattleUi_UpdateBlend();
    // The player's board finger stays on screen and glides from its current
    // target to the first action button position (Play for the player, View
    // for inspect-only rival cards).
    if (side != B_SIDE_PLAYER)
        TcgUi_UpdateCardFinger(TRUE);
}

void TcgBattleUi_OpenCard(u8 side, u8 slot)
{
    TcgUi_OpenCardInternal(side, slot, TRUE);
}

void TcgBattleUi_OpenCardImmediate(u8 side, u8 slot)
{
    TcgUi_OpenCardInternal(side, slot, FALSE);
}

void TcgBattleUi_PrepareCardViewAfterMenu(void)
{
    if (!sTcgUi.cardOpen)
        return;
    sTcgUi.resumeCardPending = TRUE;
    sTcgUi.resumeCardHandMode = sTcgUi.cardHandMode;
    sTcgUi.resumeCardSide = sTcgUi.cardSide;
    sTcgUi.resumeCardSlot = sTcgUi.cardSlot;
    sTcgUi.resumeCardActionCount = sTcgUi.cardActionCount;
    sTcgUi.resumeCardActionEnabledMask = sTcgUi.cardActionEnabledMask;
    sTcgUi.resumeCardFocusKind = sTcgUi.cardFocusKind;
    sTcgUi.resumeCardAction = sTcgUi.cardAction;
    sTcgUi.resumeCardMove = sTcgUi.cardMove;
    sTcgUi.resumeCardMoveMode = sTcgUi.cardMoveMode;
    sTcgUi.resumeCardMoveInfoOpen = sTcgUi.cardMoveInfoOpen
        && sTcgUi.cardRaiseUp && !sTcgUi.cardRaiseAnimating;
}

bool32 TcgBattleUi_ResumeCardView(void)
{
    bool8 moveInfo;
    bool8 handMode;

    if (!sTcgUi.resumeCardPending)
        return FALSE;
    sTcgUi.resumeCardPending = FALSE;
    moveInfo = sTcgUi.resumeCardMoveInfoOpen;
    handMode = sTcgUi.resumeCardHandMode;
    sTcgUi.resumeCardMoveInfoOpen = FALSE;
    sTcgUi.resumeCardHandMode = FALSE;

    TcgUi_EnsureSprites();
    if (handMode)
    {
        // The card viewer was opened from the lightweight hand overlay and
        // went through the summary screen's full battle-screen rebuild. The
        // hand view is conceptually still behind the card, but it stays hidden
        // until B closes the card; its background/map are rebuilt on demand.
        sTcgHandBg.anim = INVALID_COMFY_ANIM;
        sTcgHandBg.open = TRUE;
        sTcgHandBg.closing = FALSE;
        sTcgHandBg.interactive = FALSE;
        sTcgHandBg.slideOffset = 0;
        sTcgHandBg.mapLoaded = FALSE;
        sTcgHandBg.paletteSaved = FALSE;
        sTcgUi.cardSlideVOFS = 0;
        TcgUi_HandProjectMons();
        if (!TcgUi_HandBgEnsureVisible())
            sTcgHandBg.open = FALSE;
    }
    TcgUi_OpenCardInternalEx(sTcgUi.resumeCardSide, sTcgUi.resumeCardSlot, FALSE, handMode);
    sTcgUi.cardActionCount = sTcgUi.resumeCardActionCount;
    sTcgUi.cardActionEnabledMask = sTcgUi.resumeCardActionEnabledMask;
    sTcgUi.cardFocusKind = sTcgUi.resumeCardFocusKind;
    sTcgUi.cardAction = sTcgUi.resumeCardAction;
    sTcgUi.cardMove = sTcgUi.resumeCardMove;
    sTcgUi.cardMoveMode = sTcgUi.resumeCardMoveMode;
    sTcgUi.cardMoveInfoOpen = FALSE;
    if (moveInfo && sTcgUi.cardFocusKind == 1)
    {
        TcgUi_PrepareMoveInfoWindow();
        sTcgUi.cardMoveInfoOpen = TRUE;
        sTcgUi.cardRaiseUp = TRUE;
        sTcgUi.cardRaiseAnimating = FALSE;
        sTcgUi.cardRaiseAnim = TCG_UI_CARD_RAISE_PX;
        sTcgUi.cardRaiseFrom = 0;
        sTcgUi.cardRaiseTo = TCG_UI_CARD_RAISE_PX;
        sTcgUi.cardRaiseFrame = 0;
        sTcgUi.cardScrollRaised = TRUE;
        sTcgUi.cardScrollAnim = TCG_UI_CARD_RAISE_PX;
        sTcgUi.cardScrollCommit = FALSE;
    }
    TcgUi_MarkCardDirty();
    TcgBattleUi_FlushCardDraw();
    TcgUi_UpdateCardFinger(TRUE);
    return TRUE;
}

void TcgBattleUi_CloseCard(void)
{
    if (!sTcgUi.cardOpen)
        return;
    TcgUi_FinishCardSlide();
    sTcgUi.cardOpen = FALSE;
    sTcgUi.cardHandMode = FALSE;
    sTcgUi.cardDirty = FALSE;
    sTcgUi.cardMoveMode = FALSE;
    TcgUi_CancelCardRaiseState();
    TcgUi_ClearMoveInfoWindow();
    sTcgUi.cardActionCount = 0;
    TcgUi_DestroyArtSprite();
    TcgUi_ClearCardWindows();
    // If a message reset is holding the previous prompt on screen, leave the
    // message window where it is until the follow-up message replaces it; the
    // next ConfigureMessageWindow() will clear and re-seat it in one batch.
    if (!sTcgUi.msgClearPending)
        TcgUi_SetMessageWindowBottom(FALSE);
    // Cancel the dim tween immediately with the card and restore the board
    // palettes in this same frame. Battle messages and attach/attack animations
    // start immediately after CloseCard, so a lingering shadow tween would be
    // applied on top of those palette changes and corrupt the animation.
    sTcgUi.cardDim = 0;
    TcgUi_SetCardDimTarget(0);
    CpuCopy16(gPlttBufferUnfaded, gPlttBufferFaded, PLTT_SIZE);
    sTcgUi.cardDimApplied = 0;
    TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);
    TcgBattleUi_LoadCardPalette();
    TcgBattleUi_UpdateBlend();
    if (sTcgUi.boardActive)
        TcgUi_UpdateFocusFinger(FALSE);
    else if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse)
        gSprites[sTcgUi.fingerSprite].invisible = TRUE;
}

void TcgBattleUi_CloseCardAnimated(void)
{
    s16 from;

    if (!sTcgUi.cardOpen)
        return;
    if (sTcgUi.cardMoveInfoOpen || sTcgUi.cardRaiseUp || sTcgUi.cardRaiseAnimating)
    {
        TcgUi_CancelCardRaiseState();
        TcgUi_ClearMoveInfoWindow();
        TcgUi_DrawCard();
    }
    from = sTcgUi.cardSlideVOFS;
    TcgUi_FinishCardSlide();
    sTcgUi.cardOpen = FALSE;
    sTcgUi.cardDirty = FALSE;
    sTcgUi.cardMoveMode = FALSE;
    sTcgUi.cardActionCount = 0;
    sTcgUi.cardClosing = TRUE;
    // B on the card viewer returns the finger/focus to the field Pokémon whose
    // card was being inspected (not the Active) once the board reopens.
    if (TcgUi_IsTargetFocusable(TCG_UI_TARGET_FIELD, sTcgUi.cardSide, sTcgUi.cardSlot))
    {
        sTcgUi.focusKind = TCG_UI_TARGET_FIELD;
        sTcgUi.focusSide = sTcgUi.cardSide;
        sTcgUi.focusSlot = sTcgUi.cardSlot;
        sTcgUi.restoreCardFocusPending = TRUE;
    }
    // Slide the card viewer back down off the bottom edge, reversing the
    // opening tween. Windows/art/palettes stay as they are until it ends.
    {
        struct ComfyAnimEasingConfig config;
        InitComfyAnimConfig_Easing(&config);
        config.from = Q_24_8(from);
        config.to = Q_24_8(-160);
        config.durationFrames = 60;
        config.easingFunc = ComfyAnimEasing_EaseInOutQuad;
        sTcgUi.cardSlideAnim = CreateComfyAnim_Easing(&config);
        sTcgUi.cardSlideVOFS = (sTcgUi.cardSlideAnim < NUM_COMFY_ANIMS)
            ? ReadComfyAnimValueSmooth(&gComfyAnims[sTcgUi.cardSlideAnim]) : from;
    }
    if (sTcgUi.cardSlideAnim >= NUM_COMFY_ANIMS)
    {
        TcgUi_FinishCardCloseAnimation();
        return;
    }
    // Let the board dim fade out while the card leaves; the card palettes,
    // art and finger are excluded from the dim mask.
    TcgUi_SetCardDimTarget(0);
}

bool32 TcgBattleUi_IsCardOpen(void)
{
    return sTcgUi.cardOpen;
}

bool32 TcgBattleUi_IsCardClosing(void)
{
    return sTcgUi.cardClosing;
}

void TcgBattleUi_SetCardActions(u8 count, bool8 allowRetreat)
{
    // count is the exact number of visible action buttons: 3 for the player's
    // Active (Play/Attach/Retreat), 2 for Bench (Play/Attach), 1 for the
    // inspect-only rival View action and 0 for none. allowRetreat is kept for
    // API compatibility.
    u8 newCount = (count > TCG_CARD_ACTION_COUNT) ? TCG_CARD_ACTION_COUNT : count;
    u8 newMask = (1u << newCount) - 1;
    bool8 changed = (sTcgUi.cardActionCount != newCount
                  || sTcgUi.cardActionEnabledMask != newMask);

    (void)allowRetreat;
    sTcgUi.cardActionCount = newCount;
    sTcgUi.cardActionEnabledMask = newMask;
    if (sTcgUi.cardAction >= sTcgUi.cardActionCount)
    {
        if (sTcgUi.cardAction != 0)
            changed = TRUE;
        sTcgUi.cardAction = 0;
    }
    if (sTcgUi.cardOpen && changed)
        TcgUi_MarkCardDirty();
}

void TcgBattleUi_SetCardActionEnabled(u8 action, bool8 enabled)
{
    u16 bit;

    if (action >= TCG_CARD_ACTION_COUNT)
        return;
    bit = 1u << action;
    if ((sTcgUi.cardActionEnabledMask & bit) == (enabled ? bit : 0))
        return;
    if (enabled)
        sTcgUi.cardActionEnabledMask |= bit;
    else
        sTcgUi.cardActionEnabledMask &= ~bit;
    if (sTcgUi.cardOpen)
        TcgUi_MarkCardDirty();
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
        else if (direction == DPAD_LEFT && moves > 0)
        {
            sTcgUi.cardFocusKind = 1;
            sTcgUi.cardMove = 0;
            sTcgUi.cardMoveMode = TRUE;
        }
    }
    else
    {
        if (direction == DPAD_DOWN && sTcgUi.cardMove + 1 < moves)
            sTcgUi.cardMove++;
        else if (direction == DPAD_UP && sTcgUi.cardMove > 0)
            sTcgUi.cardMove--;
        else if (direction == DPAD_RIGHT)
        {
            sTcgUi.cardFocusKind = 0;
            sTcgUi.cardMoveMode = FALSE;
            if (sTcgUi.cardMoveInfoOpen)
                TcgBattleUi_CloseCardMoveInfo();
        }
    }
    if (sTcgUi.cardOpen)
    {
        TcgUi_MarkCardDirty();
        TcgUi_UpdateCardFinger(FALSE);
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
    bool8 changed;

    changed = (sTcgUi.cardMoveMode != moveMode
            || sTcgUi.cardFocusKind != (moveMode ? 1 : 0)
            || (moveMode && sTcgUi.cardMove != 0));
    sTcgUi.cardMoveMode = moveMode;
    sTcgUi.cardFocusKind = moveMode ? 1 : 0;
    if (moveMode)
        sTcgUi.cardMove = 0;
    if (!moveMode && sTcgUi.cardMoveInfoOpen)
        TcgBattleUi_CloseCardMoveInfo();
    if (sTcgUi.cardOpen)
    {
        if (changed)
            TcgUi_MarkCardDirty();
        TcgUi_UpdateCardFinger(FALSE);
    }
}

bool32 TcgBattleUi_IsCardMoveMode(void)
{
    return sTcgUi.cardMoveMode;
}

bool32 TcgBattleUi_IsCardMoveInfoOpen(void)
{
    return sTcgUi.cardOpen && sTcgUi.cardMoveInfoOpen;
}

bool32 TcgBattleUi_IsCardRaiseAnimating(void)
{
    return sTcgUi.cardOpen && sTcgUi.cardRaiseAnimating;
}

void TcgBattleUi_CloseCardMoveInfoImmediate(void)
{
    if (!sTcgUi.cardMoveInfoOpen && !sTcgUi.cardRaiseUp && !sTcgUi.cardRaiseAnimating)
        return;
    sTcgUi.cardMoveInfoOpen = FALSE;
    TcgUi_ClearMoveInfoWindow();
    if (!sTcgUi.cardOpen || sTcgUi.cardClosing)
    {
        TcgUi_CancelCardRaiseState();
        return;
    }
    TcgUi_CancelCardRaiseState();
    TcgUi_MarkCardDirty();
    TcgBattleUi_FlushCardDraw();
}

void TcgBattleUi_CloseCardMoveInfo(void)
{
    if (!sTcgUi.cardMoveInfoOpen && !sTcgUi.cardRaiseUp && !sTcgUi.cardRaiseAnimating)
        return;
    if (!sTcgUi.cardOpen || sTcgUi.cardClosing)
    {
        TcgBattleUi_CloseCardMoveInfoImmediate();
        return;
    }
    if (!sTcgUi.cardMoveInfoOpen && sTcgUi.cardRaiseAnimating && sTcgUi.cardRaiseTo == 0)
        return;
    sTcgUi.cardMoveInfoOpen = FALSE;
    TcgUi_ClearMoveInfoWindow();
    if (sTcgUi.cardRaiseAnim <= 0 && !sTcgUi.cardRaiseAnimating)
    {
        TcgUi_CancelCardRaiseState();
        TcgUi_MarkCardDirty();
        TcgBattleUi_FlushCardDraw();
        return;
    }
    if (!sTcgUi.cardRaiseAnimating)
    {
        if (!TcgUi_CreateActionSnapshots())
        {
            TcgUi_CancelCardRaiseState();
            TcgUi_MarkCardDirty();
            TcgBattleUi_FlushCardDraw();
            return;
        }
        sTcgUi.cardRaiseAnimating = TRUE;
    }
    sTcgUi.cardRaiseUp = TRUE;
    sTcgUi.cardRaiseFrom = sTcgUi.cardRaiseAnim;
    sTcgUi.cardRaiseTo = 0;
    sTcgUi.cardRaiseFrame = 0;
    TcgUi_MarkCardDirty();
    TcgBattleUi_FlushCardDraw();
}

void TcgBattleUi_ToggleCardMoveInfo(void)
{
    if (!sTcgUi.cardOpen || sTcgUi.cardClosing
     || sTcgUi.cardSlideVOFS != 0
     || sTcgUi.cardRaiseAnimating
     || sTcgUi.cardFocusKind != 1 || TcgBattleUi_GetCardMoveCount() == 0)
        return;
    if (sTcgUi.cardMoveInfoOpen)
    {
        TcgBattleUi_CloseCardMoveInfo();
        return;
    }
    TcgUi_PrepareMoveInfoWindow();
    sTcgUi.cardMoveInfoOpen = TRUE;
    sTcgUi.cardRaiseUp = TRUE;
    sTcgUi.cardRaiseFrom = sTcgUi.cardRaiseAnim;
    sTcgUi.cardRaiseTo = TCG_UI_CARD_RAISE_PX;
    sTcgUi.cardRaiseFrame = 0;
    if (!TcgUi_CreateActionSnapshots())
    {
        sTcgUi.cardRaiseAnim = TCG_UI_CARD_RAISE_PX;
        sTcgUi.cardRaiseAnimating = FALSE;
        TcgUi_MarkCardDirty();
        TcgBattleUi_FlushCardDraw();
        return;
    }
    sTcgUi.cardRaiseAnimating = TRUE;
    TcgUi_MarkCardDirty();
    TcgBattleUi_FlushCardDraw();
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
    TcgBattleUi_FlushPendingMessageClear();
    sTcgUi.selectionCursorActive = TRUE;
    sTcgUi.selectionCursorSide = side;
    sTcgUi.selectionCursorSlot = slot;
    if (sTcgUi.fingerSprite >= MAX_SPRITES || !gSprites[sTcgUi.fingerSprite].inUse)
        TcgUi_EnsureSprites();
    if (sTcgUi.fingerSprite < MAX_SPRITES && gSprites[sTcgUi.fingerSprite].inUse && !sTcgUi.cardOpen && !sTcgUi.boardActive)
    {
        s16 x, y;

        TcgUi_FieldSlotPosition(side, slot, &x, &y);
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
