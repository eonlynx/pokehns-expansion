#include "global.h"
#include "mode_select.h"

#if GAME_MODE_BOTH_ACTIVE

#include "bg.h"
#include "dma3.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "tcg.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define GFXTAG_MODE_BALL 4801
#define PALTAG_MODE_BALL 4801

#define MODE_SELECT_OPTION_COUNT 2

enum
{
    MODE_SELECT_STATE_INIT,
    MODE_SELECT_STATE_FADE_IN,
    MODE_SELECT_STATE_INPUT,
    MODE_SELECT_STATE_CONFIRM,
    MODE_SELECT_STATE_CANCEL,
};

static const u16 sModeSelectBgPal[] = INCBIN_U16("graphics/mode_select/bg.gbapal");
static const u8 sModeSelectBgTiles[] = INCBIN_U8("graphics/mode_select/bg.8bpp");
static const u16 sModeSelectBgMap[] = INCBIN_U16("graphics/mode_select/bg.bin");
static const u8 sModeSelectBallGfx[] = INCBIN_U8("graphics/mode_select/ball.4bpp");
static const u16 sModeSelectBallPal[] = INCBIN_U16("graphics/mode_select/ball.gbapal");

static const struct BgTemplate sModeSelectBgTemplate = {
    .bg = 0,
    .charBaseIndex = 0,
    .mapBaseIndex = 30,
    .screenSize = 0,
    .paletteMode = 1, // 256-color 8bpp background
    .priority = 0,
    .baseTile = 0,
};

static const struct OamData sModeSelectBallOam = {
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .x = 0,
    .size = SPRITE_SIZE(16x16),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
};

static const union AnimCmd sAnim_ModeBallSpin[] = {
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(4, 4),
    ANIMCMD_FRAME(8, 4),
    ANIMCMD_FRAME(12, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(20, 4),
    ANIMCMD_FRAME(24, 4),
    ANIMCMD_FRAME(28, 4),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnimTable_ModeBallSpin[] = {
    sAnim_ModeBallSpin,
};

static const struct SpriteSheet sModeSelectBallSheet = {
    .data = sModeSelectBallGfx,
    .size = sizeof(sModeSelectBallGfx),
    .tag = GFXTAG_MODE_BALL,
};

static const struct SpritePalette sModeSelectBallPalette = {
    .data = sModeSelectBallPal,
    .tag = PALTAG_MODE_BALL,
};

static const struct SpriteTemplate sModeSelectBallTemplate = {
    .tileTag = GFXTAG_MODE_BALL,
    .paletteTag = PALTAG_MODE_BALL,
    .oam = &sModeSelectBallOam,
    .anims = sAnimTable_ModeBallSpin,
    .callback = SpriteCallbackDummy,
};

// Positions match the labels baked into bg.png.
static const u8 sOptionBallCenterY[MODE_SELECT_OPTION_COUNT] = {67, 91};
static const u8 sOptionLeftBallX[MODE_SELECT_OPTION_COUNT] = {75, 67};
static const u8 sOptionRightBallX[MODE_SELECT_OPTION_COUNT] = {148, 156};

static EWRAM_DATA u8 sPendingGameMode = MODE_SELECT_CLASSIC;
static EWRAM_DATA bool8 sPendingGameModeValid = FALSE;
static EWRAM_DATA bool8 sFadeFromBlack = FALSE;
static EWRAM_DATA u8 sSelection = 0;
static EWRAM_DATA MainCallback sConfirmCallback = NULL;
static EWRAM_DATA MainCallback sCancelCallback = NULL;
static EWRAM_DATA u8 sLeftBallSpriteId = 0;
static EWRAM_DATA u8 sRightBallSpriteId = 0;

static void CB2_ModeSelect(void);
static void VBlankCB_ModeSelect(void);
static void ModeSelect_InitGraphics(void);
static void ModeSelect_UpdateBallPositions(void);
static void ModeSelect_HandleInput(void);

bool8 ModeSelect_HasPendingMode(void)
{
    return sPendingGameModeValid;
}

void ModeSelect_ApplyPendingPreview(void)
{
    if (!sPendingGameModeValid || gSaveBlock3Ptr == NULL)
        return;
    gSaveBlock3Ptr->tcg.magic = TCG_SAVE_MAGIC;
    gSaveBlock3Ptr->tcg.modeEnabled = (sPendingGameMode == MODE_SELECT_TCG) ? TRUE : FALSE;
}

bool8 ModeSelect_TakePendingMode(u8 *mode)
{
    if (!sPendingGameModeValid || mode == NULL)
        return FALSE;
    *mode = sPendingGameMode;
    sPendingGameModeValid = FALSE;
    return TRUE;
}

void ModeSelect_Start(MainCallback onConfirm, MainCallback onCancel, bool8 fadeFromBlack)
{
    sConfirmCallback = onConfirm;
    sCancelCallback = onCancel;
    sFadeFromBlack = fadeFromBlack;
    sSelection = 0;
    sPendingGameModeValid = FALSE;
    sLeftBallSpriteId = MAX_SPRITES;
    sRightBallSpriteId = MAX_SPRITES;

    gMain.state = 0;
    SetMainCallback2(CB2_ModeSelect);
}

static void ModeSelect_InitGraphics(void)
{
    struct Sprite *sprite;

    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);

    DmaFill16(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill16(3, sFadeFromBlack ? RGB_BLACK : RGB_WHITE, PLTT, PLTT_SIZE);
    ResetPaletteFade();
    ScanlineEffect_Stop();

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, &sModeSelectBgTemplate, 1);
    LoadPalette(sModeSelectBgPal, BG_PLTT_ID(0), 16 * PLTT_SIZE_4BPP);
    LoadBgTiles(0, sModeSelectBgTiles, sizeof(sModeSelectBgTiles), 0);
    LoadBgTilemap(0, sModeSelectBgMap, sizeof(sModeSelectBgMap), 0);

    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    LoadSpriteSheet(&sModeSelectBallSheet);
    LoadSpritePalette(&sModeSelectBallPalette);

    sLeftBallSpriteId = CreateSprite(&sModeSelectBallTemplate, 0, 0, 0);
    sRightBallSpriteId = CreateSprite(&sModeSelectBallTemplate, 0, 0, 0);
    sprite = &gSprites[sLeftBallSpriteId];
    StartSpriteAnim(sprite, 0);
    sprite = &gSprites[sRightBallSpriteId];
    StartSpriteAnim(sprite, 0);
    ModeSelect_UpdateBallPositions();

    SetVBlankCallback(VBlankCB_ModeSelect);
}

static void ModeSelect_UpdateBallPositions(void)
{
    s16 centerY = sOptionBallCenterY[sSelection];

    if (sLeftBallSpriteId < MAX_SPRITES)
    {
        gSprites[sLeftBallSpriteId].x = sOptionLeftBallX[sSelection] + 8;
        gSprites[sLeftBallSpriteId].y = centerY;
    }
    if (sRightBallSpriteId < MAX_SPRITES)
    {
        gSprites[sRightBallSpriteId].x = sOptionRightBallX[sSelection] + 8;
        gSprites[sRightBallSpriteId].y = centerY;
    }
}

static void ModeSelect_HandleInput(void)
{
    if (JOY_NEW(DPAD_UP))
    {
        if (sSelection > 0)
        {
            sSelection--;
            ModeSelect_UpdateBallPositions();
            PlaySE(SE_SELECT);
        }
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        if (sSelection < MODE_SELECT_OPTION_COUNT - 1)
        {
            sSelection++;
            ModeSelect_UpdateBallPositions();
            PlaySE(SE_SELECT);
        }
    }

    if (JOY_NEW(A_BUTTON | START_BUTTON | SELECT_BUTTON))
    {
        sPendingGameMode = (sSelection == 0) ? MODE_SELECT_TCG : MODE_SELECT_CLASSIC;
        sPendingGameModeValid = TRUE;
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gMain.state = MODE_SELECT_STATE_CONFIRM;
    }
    else if (JOY_NEW(B_BUTTON) && sCancelCallback != NULL)
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gMain.state = MODE_SELECT_STATE_CANCEL;
    }
}

static void CB2_ModeSelect(void)
{
    switch (gMain.state)
    {
    case MODE_SELECT_STATE_INIT:
        ModeSelect_InitGraphics();
        if (sFadeFromBlack)
            BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        else
            BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_WHITEALPHA);
        ShowBg(0);
        SetGpuReg(REG_OFFSET_DISPCNT, GetGpuReg(REG_OFFSET_DISPCNT) | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        gMain.state = MODE_SELECT_STATE_FADE_IN;
        break;
    case MODE_SELECT_STATE_FADE_IN:
        if (!gPaletteFade.active)
            gMain.state = MODE_SELECT_STATE_INPUT;
        break;
    case MODE_SELECT_STATE_INPUT:
        ModeSelect_HandleInput();
        break;
    case MODE_SELECT_STATE_CONFIRM:
        if (!gPaletteFade.active)
        {
            MainCallback callback = sConfirmCallback;

            gMain.state = 0;
            if (callback != NULL)
                SetMainCallback2(callback);
        }
        break;
    case MODE_SELECT_STATE_CANCEL:
        if (!gPaletteFade.active)
        {
            MainCallback callback = sCancelCallback;

            sPendingGameModeValid = FALSE;
            gMain.state = 0;
            if (callback != NULL)
                SetMainCallback2(callback);
        }
        break;
    }

    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCB_ModeSelect(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

#else

bool8 ModeSelect_HasPendingMode(void)
{
    return FALSE;
}

void ModeSelect_ApplyPendingPreview(void)
{
}

bool8 ModeSelect_TakePendingMode(u8 *mode)
{
    if (mode != NULL)
        *mode = MODE_SELECT_CLASSIC;
    return FALSE;
}

void ModeSelect_Start(MainCallback onConfirm, MainCallback onCancel, bool8 fadeFromBlack)
{
    (void)onCancel;
    (void)fadeFromBlack;
    if (onConfirm != NULL)
        SetMainCallback2(onConfirm);
}

#endif
