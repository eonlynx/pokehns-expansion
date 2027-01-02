#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_bg.h"
#include "battle_main.h"
#include "battle_message.h"
#include "battle_setup.h"
#include "battle_environment.h"
#include "bg.h"
#include "data.h"
#include "decompress.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "link.h"
#include "load_save.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "test_runner.h"
#include "text_window.h"
#include "trig.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/trainers.h"
#include "constants/battle_anim.h"
#include "rtc.h"
#include "constants/battle_partner.h"
#include "rtc.h"
#include "data/battle_environment.h"
#include "tcg_energy_icons.h"
#include "tcg_message.h"
#include "tcg_battle_ui.h"

// .rodata

static const struct OamData sVsLetter_V_OamData =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_DOUBLE,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x64),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(64x64),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct OamData sVsLetter_S_OamData =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_DOUBLE,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x64),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(64x64),
    .tileNum = 64,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};

static const union AffineAnimCmd sVsLetterAffineAnimCmds0[] =
{
    AFFINEANIMCMD_FRAME(0x0080, 0x0080, 0x00, 0x00),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sVsLetterAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x0080, 0x0080, 0x00, 0x00),
    AFFINEANIMCMD_FRAME(0x0018, 0x0018, 0x00, 0x80),
    AFFINEANIMCMD_FRAME(0x0018, 0x0018, 0x00, 0x80),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sVsLetterAffineAnimTable[] =
{
    sVsLetterAffineAnimCmds0,
    sVsLetterAffineAnimCmds1,
};

#define TAG_VS_LETTERS 10000

static const struct SpriteTemplate sVsLetter_V_SpriteTemplate =
{
    .tileTag = TAG_VS_LETTERS,
    .paletteTag = TAG_VS_LETTERS,
    .oam = &sVsLetter_V_OamData,
    .affineAnims = sVsLetterAffineAnimTable,
    .callback = SpriteCB_VsLetterDummy
};

static const struct SpriteTemplate sVsLetter_S_SpriteTemplate =
{
    .tileTag = TAG_VS_LETTERS,
    .paletteTag = TAG_VS_LETTERS,
    .oam = &sVsLetter_S_OamData,
    .affineAnims = sVsLetterAffineAnimTable,
    .callback = SpriteCB_VsLetterDummy
};

static const struct CompressedSpriteSheet sVsLettersSpriteSheet =
{
    gVsLettersGfx, 0x1000, TAG_VS_LETTERS
};

const struct BgTemplate gBattleBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 24,
        .screenSize = 2,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0
    },
    {
        .bg = 1,
        .charBaseIndex = 1,
        .mapBaseIndex = 28,
        .screenSize = 2,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0
    },
    {
        .bg = 2,
        .charBaseIndex = 1,
        .mapBaseIndex = 30,
        .screenSize = 1,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0
    },
   {
        .bg = 3,
        .charBaseIndex = 2,
        .mapBaseIndex = 26,
        .screenSize = 1,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0
    },
};

static const struct WindowTemplate sStandardBattleWindowTemplates[] =
{
    [B_WIN_MSG] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 26,
        .height = 4,
        .paletteNum = 0,
        .baseBlock = 0x0090,
    },
    [B_WIN_ACTION_PROMPT] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 35,
        .width = 14,
        .height = 4,
        .paletteNum = 0,
        .baseBlock = 0x01c0,
    },
    [B_WIN_ACTION_MENU] = {
        .bg = 0,
        .tilemapLeft = 17,
        .tilemapTop = 35,
        .width = 12,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x0190,
    },
    [B_WIN_MOVE_NAME_1] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 55,
        .width = 16,    //for z move names
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0300,
    },
    [B_WIN_MOVE_NAME_2] = {
        .bg = 0,
        .tilemapLeft = 11,
        .tilemapTop = 55,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0318,
    },
    [B_WIN_MOVE_NAME_3] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 57,
        .width = 16,    //for z effect descriptions
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0328,
    },
    [B_WIN_MOVE_NAME_4] = {
        .bg = 0,
        .tilemapLeft = 11,
        .tilemapTop = 57,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0340,
    },
    [B_WIN_PP] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 55,
        .width = 4,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0290,
    },
    [B_WIN_DUMMY] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 57,
        .width = 0,
        .height = 0,
        .paletteNum = 5,
        .baseBlock = 0x0298,
    },
    [B_WIN_PP_REMAINING] = {
        .bg = 0,
        .tilemapLeft = 25,
        .tilemapTop = 55,
        .width = 4,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0298,
    },
    [B_WIN_MOVE_TYPE] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 57,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x02a0,
    },
    [B_WIN_SWITCH_PROMPT] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 55,
        .width = 8,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x02b0,
    },
    [B_WIN_YESNO] = {
        .bg = 0,
        .tilemapLeft = 26,
        .tilemapTop = 9,
        .width = 3,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x0100,
    },
    [B_WIN_LEVEL_UP_BOX] = {
        .bg = 1,
        .tilemapLeft = 19,
        .tilemapTop = 8,
        .width = 10,
        .height = 11,
        .paletteNum = 5,
        .baseBlock = 0x0100,
    },
    [B_WIN_LEVEL_UP_BANNER] = {
        .bg = 2,
        .tilemapLeft = 18,
        .tilemapTop = 0,
        .width = 12,
        .height = 3,
        .paletteNum = 6,
        .baseBlock = 0x016e,
    },
    [B_WIN_VS_PLAYER] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 3,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0020,
    },
    [B_WIN_VS_OPPONENT] = {
        .bg = 2,
        .tilemapLeft = 2,
        .tilemapTop = 3,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0040,
    },
    [B_WIN_VS_MULTI_PLAYER_1] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 2,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0020,
    },
    [B_WIN_VS_MULTI_PLAYER_2] = {
        .bg = 2,
        .tilemapLeft = 2,
        .tilemapTop = 2,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0040,
    },
    [B_WIN_VS_MULTI_PLAYER_3] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 6,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0060,
    },
    [B_WIN_VS_MULTI_PLAYER_4] = {
        .bg = 2,
        .tilemapLeft = 2,
        .tilemapTop = 6,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0080,
    },
    [B_WIN_VS_OUTCOME_DRAW] = {
        .bg = 0,
        .tilemapLeft = 12,
        .tilemapTop = 2,
        .width = 6,
        .height = 2,
        .paletteNum = 0,
        .baseBlock = 0x00a0,
    },
    [B_WIN_VS_OUTCOME_LEFT] = {
        .bg = 0,
        .tilemapLeft = 4,
        .tilemapTop = 2,
        .width = 7,
        .height = 2,
        .paletteNum = 0,
        .baseBlock = 0x00a0,
    },
    [B_WIN_VS_OUTCOME_RIGHT] = {
        .bg = 0,
        .tilemapLeft = 19,
        .tilemapTop = 2,
        .width = 7,
        .height = 2,
        .paletteNum = 0,
        .baseBlock = 0x00b0,
    },
    [B_WIN_MOVE_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 47,
        .width = 18,
        .height = 6,
        .paletteNum = 5,
        .baseBlock = 0x0350,
    },
    DUMMY_WIN_TEMPLATE
};

static const struct WindowTemplate sKantoTutorialBattleWindowTemplates[] =
{
    [B_WIN_MSG] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 26,
        .height = 4,
        .paletteNum = 0,
        .baseBlock = 0x0090,
    },
    [B_WIN_ACTION_PROMPT] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 35,
        .width = 14,
        .height = 4,
        .paletteNum = 0,
        .baseBlock = 0x01c0,
    },
    [B_WIN_ACTION_MENU] = {
        .bg = 0,
        .tilemapLeft = 17,
        .tilemapTop = 35,
        .width = 12,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x0190,
    },
    [B_WIN_MOVE_NAME_1] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 55,
        .width = 16,    //for z move names
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0300,
    },
    [B_WIN_MOVE_NAME_2] = {
        .bg = 0,
        .tilemapLeft = 11,
        .tilemapTop = 55,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0318,
    },
    [B_WIN_MOVE_NAME_3] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 57,
        .width = 16,    //for z effect descriptions
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0328,
    },
    [B_WIN_MOVE_NAME_4] = {
        .bg = 0,
        .tilemapLeft = 11,
        .tilemapTop = 57,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0340,
    },
    [B_WIN_PP] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 55,
        .width = 4,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0290,
    },
    [B_WIN_DUMMY] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 57,
        .width = 0,
        .height = 0,
        .paletteNum = 5,
        .baseBlock = 0x0298,
    },
    [B_WIN_PP_REMAINING] = {
        .bg = 0,
        .tilemapLeft = 25,
        .tilemapTop = 55,
        .width = 4,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0298,
    },
    [B_WIN_MOVE_TYPE] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 57,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x02a0,
    },
    [B_WIN_SWITCH_PROMPT] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 55,
        .width = 8,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x02b0,
    },
    [B_WIN_YESNO] = {
        .bg = 0,
        .tilemapLeft = 26,
        .tilemapTop = 9,
        .width = 3,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x0100,
    },
    [B_WIN_LEVEL_UP_BOX] = {
        .bg = 1,
        .tilemapLeft = 19,
        .tilemapTop = 8,
        .width = 10,
        .height = 11,
        .paletteNum = 5,
        .baseBlock = 0x0100,
    },
    [B_WIN_LEVEL_UP_BANNER] = {
        .bg = 2,
        .tilemapLeft = 18,
        .tilemapTop = 0,
        .width = 12,
        .height = 3,
        .paletteNum = 6,
        .baseBlock = 0x016e,
    },
    [B_WIN_VS_PLAYER] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 3,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0020,
    },
    [B_WIN_VS_OPPONENT] = {
        .bg = 2,
        .tilemapLeft = 2,
        .tilemapTop = 3,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0040,
    },
    [B_WIN_VS_MULTI_PLAYER_1] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 2,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0020,
    },
    [B_WIN_VS_MULTI_PLAYER_2] = {
        .bg = 2,
        .tilemapLeft = 2,
        .tilemapTop = 2,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0040,
    },
    [B_WIN_VS_MULTI_PLAYER_3] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 6,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0060,
    },
    [B_WIN_VS_MULTI_PLAYER_4] = {
        .bg = 2,
        .tilemapLeft = 2,
        .tilemapTop = 6,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0080,
    },
    [B_WIN_VS_OUTCOME_DRAW] = {
        .bg = 0,
        .tilemapLeft = 12,
        .tilemapTop = 2,
        .width = 6,
        .height = 2,
        .paletteNum = 0,
        .baseBlock = 0x00a0,
    },
    [B_WIN_VS_OUTCOME_LEFT] = {
        .bg = 0,
        .tilemapLeft = 4,
        .tilemapTop = 2,
        .width = 7,
        .height = 2,
        .paletteNum = 0,
        .baseBlock = 0x00a0,
    },
    [B_WIN_VS_OUTCOME_RIGHT] = {
        .bg = 0,
        .tilemapLeft = 19,
        .tilemapTop = 2,
        .width = 7,
        .height = 2,
        .paletteNum = 0,
        .baseBlock = 0x00b0,
    },
    [B_WIN_MOVE_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 47,
        .width = 18,
        .height = 6,
        .paletteNum = 5,
        .baseBlock = 0x0350,
    },
    [B_WIN_OAK_OLD_MAN] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 26,
        .height = 4,
        .paletteNum = 7,
        .baseBlock = 0x090
    },
    DUMMY_WIN_TEMPLATE
};

static const struct WindowTemplate sBattleArenaWindowTemplates[] =
{
    [B_WIN_MSG] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 26,
        .height = 4,
        .paletteNum = 0,
        .baseBlock = 0x0090,
    },
    [B_WIN_ACTION_PROMPT] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 35,
        .width = 14,
        .height = 4,
        .paletteNum = 0,
        .baseBlock = 0x01c0,
    },
    [B_WIN_ACTION_MENU] = {
        .bg = 0,
        .tilemapLeft = 17,
        .tilemapTop = 35,
        .width = 12,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x0190,
    },
    [B_WIN_MOVE_NAME_1] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 55,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0300,
    },
    [B_WIN_MOVE_NAME_2] = {
        .bg = 0,
        .tilemapLeft = 11,
        .tilemapTop = 55,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0310,
    },
    [B_WIN_MOVE_NAME_3] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 57,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0320,
    },
    [B_WIN_MOVE_NAME_4] = {
        .bg = 0,
        .tilemapLeft = 11,
        .tilemapTop = 57,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0330,
    },
    [B_WIN_PP] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 55,
        .width = 4,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0290,
    },
    [B_WIN_DUMMY] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 57,
        .width = 0,
        .height = 0,
        .paletteNum = 5,
        .baseBlock = 0x0298,
    },
    [B_WIN_PP_REMAINING] = {
        .bg = 0,
        .tilemapLeft = 25,
        .tilemapTop = 55,
        .width = 4,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0298,
    },
    [B_WIN_MOVE_TYPE] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 57,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x02a0,
    },
    [B_WIN_SWITCH_PROMPT] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 55,
        .width = 8,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x02b0,
    },
    [B_WIN_YESNO] = {
        .bg = 0,
        .tilemapLeft = 26,
        .tilemapTop = 9,
        .width = 3,
        .height = 4,
        .paletteNum = 5,
        .baseBlock = 0x0100,
    },
    [B_WIN_LEVEL_UP_BOX] = {
        .bg = 1,
        .tilemapLeft = 19,
        .tilemapTop = 8,
        .width = 10,
        .height = 11,
        .paletteNum = 5,
        .baseBlock = 0x0100,
    },
    [B_WIN_LEVEL_UP_BANNER] = {
        .bg = 2,
        .tilemapLeft = 18,
        .tilemapTop = 0,
        .width = 12,
        .height = 3,
        .paletteNum = 6,
        .baseBlock = 0x016e,
    },
    [ARENA_WIN_PLAYER_NAME] = {
        .bg = 0,
        .tilemapLeft = 6,
        .tilemapTop = 1,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0100,
    },
    [ARENA_WIN_VS] = {
        .bg = 0,
        .tilemapLeft = 14,
        .tilemapTop = 1,
        .width = 2,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0110,
    },
    [ARENA_WIN_OPPONENT_NAME] = {
        .bg = 0,
        .tilemapLeft = 16,
        .tilemapTop = 1,
        .width = 8,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0114,
    },
    [ARENA_WIN_MIND] = {
        .bg = 0,
        .tilemapLeft = 12,
        .tilemapTop = 4,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0124,
    },
    [ARENA_WIN_SKILL] = {
        .bg = 0,
        .tilemapLeft = 12,
        .tilemapTop = 6,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0130,
    },
    [ARENA_WIN_BODY] = {
        .bg = 0,
        .tilemapLeft = 12,
        .tilemapTop = 8,
        .width = 6,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x013c,
    },
    [ARENA_WIN_JUDGMENT_TITLE] = {
        .bg = 0,
        .tilemapLeft = 8,
        .tilemapTop = 11,
        .width = 14,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x0148,
    },
    [ARENA_WIN_JUDGMENT_TEXT] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 26,
        .height = 4,
        .paletteNum = 7,
        .baseBlock = 0x0090,
    },
    [B_WIN_MOVE_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 47,
        .width = 18,
        .height = 6,
        .paletteNum = 5,
        .baseBlock = 0x0350,
    },
    DUMMY_WIN_TEMPLATE
};

const struct WindowTemplate *const gBattleWindowTemplates[] =
{
    [B_WIN_TYPE_NORMAL] = sStandardBattleWindowTemplates,
    [B_WIN_TYPE_ARENA]  = sBattleArenaWindowTemplates,
    [B_WIN_TYPE_KANTO_TUTORIAL] = sKantoTutorialBattleWindowTemplates,
};

// Runtime-only copy used by TCG battles so the const vanilla/HnS templates
// above are never modified. Kept on the stack by BattleInitBgsAndWindows so it
// does not reserve permanent EWRAM.

// If current map scene equals any of the values in sMapBattleSceneMapping,
// use its battle environment value. Otherwise, use the default.
static u8 GetBattleEnvironmentByMapScene(u8 mapBattleScene)
{
    int i;
    for (i = 0; i < NELEMS(sMapBattleSceneMapping); i++)
    {
        if (mapBattleScene == sMapBattleSceneMapping[i].mapScene)
            return sMapBattleSceneMapping[i].battleEnvironment;
    }
    return BATTLE_ENVIRONMENT_PLAIN;
}

static bool32 UseModernBattleEnvironment(void)
{
    return gSaveblock3.challengeSettings.newBackgrounds;
}

enum
{
    BATTLE_TERRAIN_TIME_DAY,
    BATTLE_TERRAIN_TIME_TWILIGHT,
    BATTLE_TERRAIN_TIME_NIGHT,
};

static u32 GetBattleTerrainTimeOfDay(void)
{
    switch (GetTimeOfDay())
    {
    case TIME_DAY:
        return BATTLE_TERRAIN_TIME_DAY;
    case TIME_MORNING:
    case TIME_EVENING:
        return BATTLE_TERRAIN_TIME_TWILIGHT;
    default:
        // The first hour of night is still fading down from evening in the
        // overworld, so keep the sunset backgrounds through it.
        if (IsBetweenHours(GetTimeOfDayHours(), NIGHT_HOUR_BEGIN, NIGHT_HOUR_BEGIN + 1))
            return BATTLE_TERRAIN_TIME_TWILIGHT;
        return BATTLE_TERRAIN_TIME_NIGHT;
    }
}

static void GetBattleEnvironmentGfx(u16 environment, const void **tileset, const void **tilemap, const void **palette)
{
    if (environment >= NELEMS(gBattleEnvironmentInfo))
        environment = BATTLE_ENVIRONMENT_PLAIN;

    *tileset = gBattleEnvironmentInfo[environment].background.tileset;
    *tilemap = gBattleEnvironmentInfo[environment].background.tilemap;
    *palette = gBattleEnvironmentInfo[environment].palette;

    if (UseModernBattleEnvironment())
    {
        const struct ModernBattleGfx *modern = &sModernBattleGfx[environment];
        if (modern->background.tileset)
            *tileset = modern->background.tileset;
        if (modern->background.tilemap)
            *tilemap = modern->background.tilemap;
        if (modern->palette)
        {
            u32 terrainTime = GetBattleTerrainTimeOfDay();
            *palette = modern->palette;
            if (terrainTime == BATTLE_TERRAIN_TIME_NIGHT && modern->paletteNight)
                *palette = modern->paletteNight;
            else if (terrainTime == BATTLE_TERRAIN_TIME_TWILIGHT && modern->paletteTwilight)
                *palette = modern->paletteTwilight;
        }
    }
}

static void LoadBattleEnvironmentGfx(u16 environment)
{
    const void *tileset, *tilemap, *palette;

    GetBattleEnvironmentGfx(environment, &tileset, &tilemap, &palette);

    DecompressDataWithHeaderVram(tileset, (void *)(BG_CHAR_ADDR(2)));
    DecompressDataWithHeaderVram(tilemap, (void *)(BG_SCREEN_ADDR(26)));
    LoadPalette(palette, BG_PLTT_ID(2), 3 * PLTT_SIZE_4BPP);
    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !TcgBattleUi_IsClassicCaptureEpilogue())
        TcgBattleBg_ApplyLayout();
}

static void LoadBattleEnvironmentEntryGfx(u16 environment)
{
    const void *tileset, *tilemap;

    if (environment >= NELEMS(gBattleEnvironmentInfo))
        environment = BATTLE_ENVIRONMENT_PLAIN;

    tileset = gBattleEnvironmentInfo[environment].entry.tileset;
    tilemap = gBattleEnvironmentInfo[environment].entry.tilemap;

    if (UseModernBattleEnvironment())
    {
        const struct ModernBattleGfx *modern = &sModernBattleGfx[environment];
        if (modern->entry.tileset)
            tileset = modern->entry.tileset;
        if (modern->entry.tilemap)
            tilemap = modern->entry.tilemap;
    }

    DecompressDataWithHeaderVram(tileset, (void *)BG_CHAR_ADDR(1));
    DecompressDataWithHeaderVram(tilemap, (void *)BG_SCREEN_ADDR(28));
}

static u8 GetBattleEnvironmentOverride(void)
{
    u8 battleScene = GetCurrentMapBattleScene();

    if (TestRunner_Battle_GetForcedEnvironment()
     && gBattleEnvironmentInfo[gBattleEnvironment].background.tilemap
     && gBattleEnvironmentInfo[gBattleEnvironment].background.tileset)
    {
        return gBattleEnvironment;
    }
    else if (gBattleTypeFlags & (BATTLE_TYPE_FRONTIER | BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_EREADER_TRAINER))
        return BATTLE_ENVIRONMENT_FRONTIER;
    else if (gBattleTypeFlags & BATTLE_TYPE_LEGENDARY)
    {
        switch (GetMonData(&gEnemyParty[0], MON_DATA_SPECIES))
        {
    #if !IS_HNS
        case SPECIES_GROUDON:
            return BATTLE_ENVIRONMENT_GROUDON;
        case SPECIES_KYOGRE:
            return BATTLE_ENVIRONMENT_KYOGRE;
        case SPECIES_RAYQUAZA:
            return BATTLE_ENVIRONMENT_RAYQUAZA;
    #endif
        default:
            return gBattleEnvironment;
        }
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
    {
        u32 trainerClass = GetTrainerClassFromId(TRAINER_BATTLE_PARAM.opponentA);
    #if IS_HNS
        // Clair's first battle and Blaine use the volcano cave background instead of the usual stadium.
        if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_CLAIR_1_HNS
         || TRAINER_BATTLE_PARAM.opponentA == TRAINER_BLAINE_HNS)
            return BATTLE_ENVIRONMENT_VOLCANO_CAVE;
    #endif
        if (trainerClass == TRAINER_CLASS_LEADER || trainerClass == TRAINER_CLASS_LEADER_FRLG || trainerClass == TRAINER_CLASS_LEADER_HNS || trainerClass == TRAINER_CLASS_LEADER_KANTO_HNS)
            return BATTLE_ENVIRONMENT_LEADER;
        else if (trainerClass == TRAINER_CLASS_CHAMPION || trainerClass == TRAINER_CLASS_CHAMPION_FRLG || trainerClass == TRAINER_CLASS_CHAMPION_HNS)
            return BATTLE_ENVIRONMENT_CHAMPION;
    }

    if (battleScene == MAP_BATTLE_SCENE_NORMAL)
        return gBattleEnvironment;

    return GetBattleEnvironmentByMapScene(battleScene);
}

// TCG battle background layout. The battle scene is shifted down by 18 px to
// match the active sprites/healthboxes; the top 18 px and the 30 px bottom
// bench band are filled by extending the edge rows of the environment art.
// Band rows use darkened copies of the environment palettes (loaded in the
// free banks 11..12) so the full-width strips darken without extra layers.
// Banks 0..10 are reserved in TCG battles (textbox, frame, environment,
// text, cursor, energy icons and card viewer), so 11..12 are used instead.
#define TCG_BG_DARK_PAL_BANK 11
#define TCG_BG_PAL_BACKUP_BASE 2
#define TCG_BG_TOP_BAND_ROWS_LAST 1
#define TCG_BG_BOTTOM_BAND_FIRST_ROW 14
#define TCG_BG_BOTTOM_BAND_LAST_ROW 18

static EWRAM_DATA bool8 sTcgAnimBackdropActive;

void TcgBattleBg_SetAnimBackdrop(bool8 active)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    sTcgAnimBackdropActive = active;
}

bool8 TcgBattleBg_IsAnimBackdropActive(void)
{
    return sTcgAnimBackdropActive;
}

static u16 TcgBattleBg_DarkenColor(u16 color)
{
    u16 r = color & 0x1F;
    u16 g = (color >> 5) & 0x1F;
    u16 b = (color >> 10) & 0x1F;

    // Match the target mockup's darker bench bands (~62% brightness).
    r = (r * 10) >> 4;
    g = (g * 10) >> 4;
    b = (b * 10) >> 4;
    return r | (g << 5) | (b << 10);
}

static void TcgBattleBg_DarkenCell(u16 *cell)
{
    u16 value = *cell;
    u16 bank = (value >> 12) & 0xF;

    if ((value & 0x3FF) == 0)
        return;
    if (bank == 2)
    {
        *cell = (value & 0x0FFF) | (TCG_BG_DARK_PAL_BANK << 12);
    }
    else if (bank == 3)
    {
        *cell = (value & 0x0FFF) | ((TCG_BG_DARK_PAL_BANK + 1) << 12);
    }
}

// Modern environment maps use palette bank 0 for the rows that the vanilla
// textbox used to cover (the solid floor band). In TCG those rows are visible
// and must use the environment palette bank 2, not the BG0 textbox palette.
static void TcgBattleBg_NormalizeCell(u16 *cell)
{
    u16 value = *cell;

    if ((value & 0x3FF) != 0 && ((value >> 12) & 0xF) == 0)
        *cell = (value & 0x0FFF) | (2 << 12);
}

static bool8 TcgBattleBg_RowHasArt(const u16 *base, u8 row)
{
    u8 col;

    for (col = 0; col < 32; col++)
    {
        if ((base[row * 32 + col] & 0x3FF) != 0)
            return TRUE;
    }
    return FALSE;
}

void TcgBattleBg_ApplyLayout(void)
{
    const void *tileset, *tilemap, *palette;
    u16 darkPal[48];
    u16 *map;
    u8 block, row, col, i;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return;
    sTcgAnimBackdropActive = FALSE;

    GetBattleEnvironmentGfx(GetBattleEnvironmentOverride(), &tileset, &tilemap, &palette);
    for (i = 0; i < 32; i++)
        darkPal[i] = TcgBattleBg_DarkenColor(((const u16 *)palette)[i]);
    LoadPalette(darkPal, BG_PLTT_ID(TCG_BG_DARK_PAL_BANK), 2 * PLTT_SIZE_4BPP);

    map = (u16 *)BG_SCREEN_ADDR(26);
    for (block = 0; block < 2; block++)
    {
        u16 *base = map + block * 1024;
        s16 firstRow = -1;
        s16 artRow;

        for (row = 0; row < DISPLAY_HEIGHT / 8; row++)
        {
            for (col = 0; col < 32; col++)
                TcgBattleBg_NormalizeCell(&base[row * 32 + col]);
            if (TcgBattleBg_RowHasArt(base, row) && firstRow < 0)
                firstRow = row;
        }
        if (firstRow < 0)
            firstRow = 0;

        // Fill every blank row in the visible area with the nearest art row:
        // modern maps leave row 0 blank (stadium/building) while legacy maps
        // stop at row 13 where the classic textbox covered the bottom band.
        artRow = -1;
        for (row = 0; row < DISPLAY_HEIGHT / 8; row++)
        {
            if (TcgBattleBg_RowHasArt(base, row))
                artRow = row;
            else if (artRow >= 0)
                for (col = 0; col < 32; col++)
                    base[row * 32 + col] = base[artRow * 32 + col];
        }
        // Any leading blank rows borrow the first art row instead.
        if (!TcgBattleBg_RowHasArt(base, 0))
            for (row = 0; row <= firstRow; row++)
                for (col = 0; col < 32; col++)
                    base[row * 32 + col] = base[firstRow * 32 + col];

        // Top extension: BG3 is shifted down 18 pixels, so the last 18 pixels
        // of this 256-px-tall map wrap onto the top of the screen. Mirror the
        // first three tile rows vertically into rows 29..31 so the wrapped
        // strip continues the artwork (rows 0..17 mirrored) instead of
        // repeating the first art row as a visible pattern.
        for (row = 0; row < 3; row++)
            for (col = 0; col < 32; col++)
                base[(31 - row) * 32 + col] = base[row * 32 + col] ^ 0x0800;

        // Bottom bench band: mirror the 30 px above the band into the bottom
        // 30 px. Four tile rows are copied with vertical flip (rows 13..10
        // into rows 14..17); after the 18 px shift the visible part of that
        // 32 px block is exactly the 30 mirrored rows below the bench seam.
        for (row = 0; row < 4; row++)
            for (col = 0; col < 32; col++)
                base[(14 + row) * 32 + col] = base[(13 - row) * 32 + col] ^ 0x0800;
    }
}

void BattleInitBgsAndWindows(void)
{
    const struct WindowTemplate *windowTemplates;
    struct WindowTemplate tcgTemplates[B_WIN_OAK_OLD_MAN + 2];
    u32 i;

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, gBattleBgTemplates, ARRAY_COUNT(gBattleBgTemplates));

    if (gBattleTypeFlags & BATTLE_TYPE_ARENA)
    {
        gBattleScripting.windowsType = B_WIN_TYPE_ARENA;
        SetBgTilemapBuffer(1, gBattleAnimBgTilemapBuffer);
        SetBgTilemapBuffer(2, gBattleAnimBgTilemapBuffer);
    }
    else if (IS_FRLG && (gBattleTypeFlags & (BATTLE_TYPE_FIRST_BATTLE | BATTLE_TYPE_CATCH_TUTORIAL)))
    {
        gBattleScripting.windowsType = B_WIN_TYPE_KANTO_TUTORIAL;
    }
    else
    {
        gBattleScripting.windowsType = B_WIN_TYPE_NORMAL;
    }

    windowTemplates = gBattleWindowTemplates[gBattleScripting.windowsType];
    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !TcgBattleUi_IsClassicCaptureEpilogue())
    {
        // TCG uses the PP window as a wider card-info panel. Patch a private
        // copy at runtime so the vanilla/HnS window templates stay untouched.
        for (i = 0; i < ARRAY_COUNT(tcgTemplates); i++)
        {
            tcgTemplates[i] = windowTemplates[i];
            if (windowTemplates[i].bg == 0xFF)
                break;
        }
        tcgTemplates[B_WIN_PP].width = 8;
        tcgTemplates[B_WIN_PP].paletteNum = TCG_ENERGY_ICON_PALETTE_BATTLE;
        tcgTemplates[B_WIN_DUMMY].baseBlock = 0x02a0;
        tcgTemplates[B_WIN_PP_REMAINING].baseBlock = 0x02a0;
        tcgTemplates[B_WIN_PP_REMAINING].width = 0;
        tcgTemplates[B_WIN_PP_REMAINING].height = 0;
        // TCG Move Info shows only the two-line description. Keep the window
        // four tiles tall (two 16px text lines) and move it down so its bottom
        // frame (row 53) sits flush against the move/cost panels' top frame
        // (row 54, from B_WIN_MOVE_NAME_* at tilemapTop 55).
        tcgTemplates[B_WIN_MOVE_DESCRIPTION].tilemapTop = 49;
        tcgTemplates[B_WIN_MOVE_DESCRIPTION].height = 4;

        // TCG battle card viewer: reuse unused battle windows, each with its
        // own non-overlapping base block so card text never corrupts the live
        // message/yes-no windows.
        // Overlay message box under the rival healthbox, on the left side.
        // Height 4 tiles (32 px) matches the legacy FONT_NORMAL two-line
        // textbox; width 23 tiles fits full single-line battle messages such
        // as the wild encounter intro without clipping on the right.
        tcgTemplates[B_WIN_MSG].tilemapLeft = 1;
        tcgTemplates[B_WIN_MSG].tilemapTop = 7;
        tcgTemplates[B_WIN_MSG].width = 23;
        tcgTemplates[B_WIN_MSG].height = 4;
        tcgTemplates[B_WIN_MSG].paletteNum = 0;
        tcgTemplates[B_WIN_MSG].baseBlock = 0x0090;

        tcgTemplates[B_WIN_ACTION_PROMPT].baseBlock = 0x0300;
        tcgTemplates[B_WIN_ACTION_MENU].baseBlock = 0x0340;
        tcgTemplates[B_WIN_YESNO].bg = 0;
        tcgTemplates[B_WIN_YESNO].tilemapLeft = 23;
        tcgTemplates[B_WIN_YESNO].tilemapTop = 8;
        tcgTemplates[B_WIN_YESNO].width = 6;
        tcgTemplates[B_WIN_YESNO].height = 6;
        tcgTemplates[B_WIN_YESNO].paletteNum = 10;
        tcgTemplates[B_WIN_YESNO].baseBlock = 0x0380;

        // Card viewer panel: 112x128 px card at (64, 16), matching the
        // reference card mockup layout.
        tcgTemplates[B_WIN_LEVEL_UP_BOX].bg = 0;
        tcgTemplates[B_WIN_LEVEL_UP_BOX].tilemapLeft = 8;
        tcgTemplates[B_WIN_LEVEL_UP_BOX].tilemapTop = 1;
        tcgTemplates[B_WIN_LEVEL_UP_BOX].width = 14;
        tcgTemplates[B_WIN_LEVEL_UP_BOX].height = 17;
        tcgTemplates[B_WIN_LEVEL_UP_BOX].paletteNum = 10;
        tcgTemplates[B_WIN_LEVEL_UP_BOX].baseBlock = 0x0100;

        // Row cost windows (energy palette bank 8, tile-aligned on the card).
        // Their 5-tile width starts at x=64 so cost icons can be placed at
        // screen x=70 inside the left edge of the card.
        tcgTemplates[B_WIN_PP].bg = 0;
        tcgTemplates[B_WIN_PP].tilemapLeft = 8;
        tcgTemplates[B_WIN_PP].tilemapTop = 10;
        tcgTemplates[B_WIN_PP].width = 5;
        tcgTemplates[B_WIN_PP].height = 2;
        tcgTemplates[B_WIN_PP].paletteNum = TCG_ENERGY_ICON_PALETTE_BATTLE;
        tcgTemplates[B_WIN_PP].baseBlock = 0x0260;

        tcgTemplates[B_WIN_DUMMY].bg = 0;
        tcgTemplates[B_WIN_DUMMY].tilemapLeft = 8;
        tcgTemplates[B_WIN_DUMMY].tilemapTop = 12;
        tcgTemplates[B_WIN_DUMMY].width = 5;
        tcgTemplates[B_WIN_DUMMY].height = 2;
        tcgTemplates[B_WIN_DUMMY].paletteNum = TCG_ENERGY_ICON_PALETTE_BATTLE;
        tcgTemplates[B_WIN_DUMMY].baseBlock = 0x0270;

        tcgTemplates[B_WIN_PP_REMAINING].bg = 0;
        tcgTemplates[B_WIN_PP_REMAINING].tilemapLeft = 8;
        tcgTemplates[B_WIN_PP_REMAINING].tilemapTop = 14;
        tcgTemplates[B_WIN_PP_REMAINING].width = 5;
        tcgTemplates[B_WIN_PP_REMAINING].height = 2;
        tcgTemplates[B_WIN_PP_REMAINING].paletteNum = TCG_ENERGY_ICON_PALETTE_BATTLE;
        tcgTemplates[B_WIN_PP_REMAINING].baseBlock = 0x0280;

        // Weakness and Retreat small-icon windows on the bottom row.
        tcgTemplates[B_WIN_MOVE_TYPE].bg = 0;
        tcgTemplates[B_WIN_MOVE_TYPE].tilemapLeft = 8;
        tcgTemplates[B_WIN_MOVE_TYPE].tilemapTop = 16;
        tcgTemplates[B_WIN_MOVE_TYPE].width = 4;
        tcgTemplates[B_WIN_MOVE_TYPE].height = 2;
        tcgTemplates[B_WIN_MOVE_TYPE].paletteNum = TCG_ENERGY_ICON_PALETTE_BATTLE;
        tcgTemplates[B_WIN_MOVE_TYPE].baseBlock = 0x0290;

        tcgTemplates[B_WIN_VS_OPPONENT].bg = 0;
        tcgTemplates[B_WIN_VS_OPPONENT].tilemapLeft = 16;
        tcgTemplates[B_WIN_VS_OPPONENT].tilemapTop = 16;
        tcgTemplates[B_WIN_VS_OPPONENT].width = 6;
        tcgTemplates[B_WIN_VS_OPPONENT].height = 2;
        tcgTemplates[B_WIN_VS_OPPONENT].paletteNum = TCG_ENERGY_ICON_PALETTE_BATTLE;
        tcgTemplates[B_WIN_VS_OPPONENT].baseBlock = 0x02a0;

        // Action buttons on the right of the card: 48x16 px, stacked.
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_1].bg = 0;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_1].tilemapLeft = 23;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_1].tilemapTop = 7;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_1].width = 6;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_1].height = 2;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_1].paletteNum = 10;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_1].baseBlock = 0x02b0;

        tcgTemplates[B_WIN_VS_MULTI_PLAYER_2].bg = 0;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_2].tilemapLeft = 23;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_2].tilemapTop = 9;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_2].width = 6;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_2].height = 2;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_2].paletteNum = 10;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_2].baseBlock = 0x02c0;

        tcgTemplates[B_WIN_VS_MULTI_PLAYER_3].bg = 0;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_3].tilemapLeft = 23;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_3].tilemapTop = 11;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_3].width = 6;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_3].height = 2;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_3].paletteNum = 10;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_3].baseBlock = 0x02d0;

        // Bottom-left key hints outside the card (USE {A} / INFO {START} /
        // EXPAND {SELECT}), drawn with the card palette so keypad icon indices
        // resolve like the naming-screen button icons. Five tile rows high so
        // the three 12 px hint lines also move with the card's raise.
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].bg = 0;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].tilemapLeft = 0;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].tilemapTop = 13;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].width = 8;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].height = 5;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].paletteNum = 10;
        tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].baseBlock = 0x03b0;

        windowTemplates = tcgTemplates;
    }

    InitWindows(windowTemplates);
    DeactivateAllTextPrinters();
}

void InitBattleBgsVideo(void)
{
    DisableInterrupts(INTR_FLAG_HBLANK);
    EnableInterrupts(INTR_FLAG_VBLANK | INTR_FLAG_VCOUNT | INTR_FLAG_TIMER3 | INTR_FLAG_SERIAL);
    BattleInitBgsAndWindows();
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJWIN_ON | DISPCNT_WIN0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP
        | (((gBattleTypeFlags & BATTLE_TYPE_TCG) && !TcgBattleUi_IsClassicCaptureEpilogue()) ? DISPCNT_WIN1_ON : 0));
}

void LoadBattleMenuWindowGfx(void)
{
    LoadUserWindowBorderGfx(2, 0x12, BG_PLTT_ID(1));
    LoadUserWindowBorderGfx(2, 0x22, BG_PLTT_ID(1));
    LoadPalette(gBattleWindowTextPalette, BG_PLTT_ID(5), PLTT_SIZE_4BPP);
    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !TcgBattleUi_IsClassicCaptureEpilogue())
    {
        TcgUi_LoadBattleTextPalette();
        TcgBattleUi_LoadCardPalette();
    }
    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !TcgBattleUi_IsClassicCaptureEpilogue())
        TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);

    if ((gBattleTypeFlags & (BATTLE_TYPE_ARENA | BATTLE_TYPE_POKEDUDE))
    || (IS_FRLG && (gBattleTypeFlags & BATTLE_TYPE_FIRST_BATTLE)))
    {
        // Load graphics for the Battle Arena referee's mid-battle messages.
        Menu_LoadStdPalAt(BG_PLTT_ID(7));
        LoadMessageBoxGfx(0, 0x30, BG_PLTT_ID(7));
        gPlttBufferUnfaded[BG_PLTT_ID(7) + 6] = 0;
        CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(7) + 6], &gPlttBufferFaded[BG_PLTT_ID(7) + 6], PLTT_SIZEOF(1));
    }
}

void DrawMainBattleBackground(void)
{
    LoadBattleEnvironmentGfx(GetBattleEnvironmentOverride());
}

void LoadBattleTextboxAndBackground(void)
{
    bool32 tcgBattleUi = (gBattleTypeFlags & BATTLE_TYPE_TCG)
        && !TcgBattleUi_IsClassicCaptureEpilogue();

    if (tcgBattleUi)
    {
        // TCG does not use the classic full-screen battle textbox on BG0.
        // Clear the whole map so only TCG's own overlay/card windows draw on it.
        FillBgTilemapBufferRect(0, 0, 0, 0, 32, 32, 0);
        CopyBgTilemapBufferToVram(0);
    }
    else
    {
        DecompressDataWithHeaderVram(gBattleTextboxTiles, (void *)(BG_CHAR_ADDR(0)));
        CopyToBgTilemapBuffer(0, gBattleTextboxTilemap, 0, 0);
        CopyBgTilemapBufferToVram(0);
    }
    LoadPalette(gBattleTextboxPalette, BG_PLTT_ID(0), 2 * PLTT_SIZE_4BPP);
    LoadBattleMenuWindowGfx();
    if (B_TERRAIN_BG_CHANGE == TRUE)
        DrawTerrainTypeBattleBackground();
    else
        DrawMainBattleBackground();
    if (tcgBattleUi)
        TcgBattleUi_UpdateBlend();
}

static void DrawLinkBattleParticipantPokeballs(u8 taskId, u8 multiplayerId, u8 bgId, u8 destX, u8 destY)
{
    s32 i;
    u16 pokeballStatuses = 0;
    u16 tiles[6];

    if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
    {
        if (gTasks[taskId].data[5] != 0)
        {
            switch (multiplayerId)
            {
            case 0:
                pokeballStatuses = 0x3F & gTasks[taskId].data[3];
                break;
            case 1:
                pokeballStatuses = (0xFC0 & gTasks[taskId].data[4]) >> 6;
                break;
            case 2:
                pokeballStatuses = (0xFC0 & gTasks[taskId].data[3]) >> 6;
                break;
            case 3:
                pokeballStatuses = 0x3F & gTasks[taskId].data[4];
                break;
            }
        }
        else
        {
            switch (multiplayerId)
            {
            case 0:
                pokeballStatuses = 0x3F & gTasks[taskId].data[3];
                break;
            case 1:
                pokeballStatuses = 0x3F & gTasks[taskId].data[4];
                break;
            case 2:
                pokeballStatuses = (0xFC0 & gTasks[taskId].data[3]) >> 6;
                break;
            case 3:
                pokeballStatuses = (0xFC0 & gTasks[taskId].data[4]) >> 6;
                break;
            }
        }

        for (i = 0; i < 3; i++)
            tiles[i] = ((pokeballStatuses & (3 << (i * 2))) >> (i * 2)) + 0x6001;

        CopyToBgTilemapBufferRect_ChangePalette(bgId, tiles, destX, destY, 3, 1, 0x11);
        CopyBgTilemapBufferToVram(bgId);
    }
    else
    {
        if (multiplayerId == gBattleScripting.multiplayerId)
            pokeballStatuses = gTasks[taskId].data[3];
        else
            pokeballStatuses = gTasks[taskId].data[4];

        for (i = 0; i < 6; i++)
            tiles[i] = ((pokeballStatuses & (3 << (i * 2))) >> (i * 2)) + 0x6001;

        CopyToBgTilemapBufferRect_ChangePalette(bgId, tiles, destX, destY, 6, 1, 0x11);
        CopyBgTilemapBufferToVram(bgId);
    }
}

static void DrawLinkBattleVsScreenOutcomeText(void)
{
    if (gBattleOutcome == B_OUTCOME_DREW)
    {
        BattlePutTextOnWindow(gText_Draw, B_WIN_VS_OUTCOME_DRAW);
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
    {
        if (gBattleOutcome == B_OUTCOME_WON)
        {
            switch (gLinkPlayers[gBattleScripting.multiplayerId].id)
            {
            case 0:
                BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_LEFT);
                BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_RIGHT);
                break;
            case 1:
                BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_RIGHT);
                BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_LEFT);
                break;
            case 2:
                BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_LEFT);
                BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_RIGHT);
                break;
            case 3:
                BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_RIGHT);
                BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_LEFT);
                break;
            }
        }
        else
        {
            switch (gLinkPlayers[gBattleScripting.multiplayerId].id)
            {
            case 0:
                BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_RIGHT);
                BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_LEFT);
                break;
            case 1:
                BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_LEFT);
                BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_RIGHT);
                break;
            case 2:
                BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_RIGHT);
                BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_LEFT);
                break;
            case 3:
                BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_LEFT);
                BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_RIGHT);
                break;
            }
        }
    }
    else if (gBattleOutcome == B_OUTCOME_WON)
    {
        if (gLinkPlayers[gBattleScripting.multiplayerId].id != 0)
        {
            BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_RIGHT);
            BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_LEFT);
        }
        else
        {
            BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_LEFT);
            BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_RIGHT);
        }
    }
    else
    {
        if (gLinkPlayers[gBattleScripting.multiplayerId].id != 0)
        {
            BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_LEFT);
            BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_RIGHT);
        }
        else
        {
            BattlePutTextOnWindow(gText_Win, B_WIN_VS_OUTCOME_RIGHT);
            BattlePutTextOnWindow(gText_Loss, B_WIN_VS_OUTCOME_LEFT);
        }
    }
}

void InitLinkBattleVsScreen(u8 taskId)
{
    struct LinkPlayer *linkPlayer;
    u8 *name;
    s32 i, palId;

    switch (gTasks[taskId].data[0])
    {
    case 0:
        if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
        {
            for (i = 0; i < MAX_LINK_PLAYERS; i++)
            {
                name = gLinkPlayers[i].name;
                linkPlayer = &gLinkPlayers[i];

                switch (linkPlayer->id)
                {
                case 0:
                    BattlePutTextOnWindow(name, B_WIN_VS_MULTI_PLAYER_1);
                    DrawLinkBattleParticipantPokeballs(taskId, linkPlayer->id, 1, 2, 4);
                    break;
                case 1:
                    BattlePutTextOnWindow(name, B_WIN_VS_MULTI_PLAYER_2);
                    DrawLinkBattleParticipantPokeballs(taskId, linkPlayer->id, 2, 2, 4);
                    break;
                case 2:
                    BattlePutTextOnWindow(name, B_WIN_VS_MULTI_PLAYER_3);
                    DrawLinkBattleParticipantPokeballs(taskId, linkPlayer->id, 1, 2, 8);
                    break;
                case 3:
                    BattlePutTextOnWindow(name, B_WIN_VS_MULTI_PLAYER_4);
                    DrawLinkBattleParticipantPokeballs(taskId, linkPlayer->id, 2, 2, 8);
                    break;
                }
            }
        }
        else
        {
            u8 playerId = gBattleScripting.multiplayerId;
            u8 opponentId = playerId ^ BIT_SIDE;
            u8 opponentId_copy = opponentId;

            if (gLinkPlayers[playerId].id != 0)
                opponentId = playerId, playerId = opponentId_copy;

            name = gLinkPlayers[playerId].name;
            BattlePutTextOnWindow(name, B_WIN_VS_PLAYER);

            name = gLinkPlayers[opponentId].name;
            BattlePutTextOnWindow(name, B_WIN_VS_OPPONENT);

            DrawLinkBattleParticipantPokeballs(taskId, playerId, 1, 2, 7);
            DrawLinkBattleParticipantPokeballs(taskId, opponentId, 2, 2, 7);
        }
        gTasks[taskId].data[0]++;
        break;
    case 1:
        palId = AllocSpritePalette(TAG_VS_LETTERS);
        gPlttBufferUnfaded[OBJ_PLTT_ID(palId) + 15] = gPlttBufferFaded[OBJ_PLTT_ID(palId) + 15] = RGB_WHITE;
        gBattleStruct->linkBattleVsSpriteId_V = CreateSprite(&sVsLetter_V_SpriteTemplate, 111, 80, 0);
        gBattleStruct->linkBattleVsSpriteId_S = CreateSprite(&sVsLetter_S_SpriteTemplate, 129, 80, 0);
        gSprites[gBattleStruct->linkBattleVsSpriteId_V].invisible = TRUE;
        gSprites[gBattleStruct->linkBattleVsSpriteId_S].invisible = TRUE;
        gTasks[taskId].data[0]++;
        break;
    case 2:
        if (gTasks[taskId].data[5] != 0)
        {
            gBattle_BG1_X = -(20) - (Sin2(gTasks[taskId].data[1]) / 32);
            gBattle_BG2_X = -(140) - (Sin2(gTasks[taskId].data[2]) / 32);
            gBattle_BG1_Y = -36;
            gBattle_BG2_Y = -36;
        }
        else
        {
            gBattle_BG1_X = -(20) - (Sin2(gTasks[taskId].data[1]) / 32);
            gBattle_BG1_Y = (Cos2(gTasks[taskId].data[1]) / 32) - 164;
            gBattle_BG2_X = -(140) - (Sin2(gTasks[taskId].data[2]) / 32);
            gBattle_BG2_Y = (Cos2(gTasks[taskId].data[2]) / 32) - 164;
        }

        if (gTasks[taskId].data[2] != 0)
        {
            gTasks[taskId].data[2] -= 2;
            gTasks[taskId].data[1] += 2;
        }
        else
        {
            if (gTasks[taskId].data[5] != 0)
                DrawLinkBattleVsScreenOutcomeText();

            PlaySE(SE_M_HARDEN);
            DestroyTask(taskId);
            gSprites[gBattleStruct->linkBattleVsSpriteId_V].invisible = FALSE;
            gSprites[gBattleStruct->linkBattleVsSpriteId_S].invisible = FALSE;
            gSprites[gBattleStruct->linkBattleVsSpriteId_S].oam.tileNum += 0x40;
            gSprites[gBattleStruct->linkBattleVsSpriteId_V].data[0] = 0;
            gSprites[gBattleStruct->linkBattleVsSpriteId_S].data[0] = 1;
            gSprites[gBattleStruct->linkBattleVsSpriteId_V].data[1] = gSprites[gBattleStruct->linkBattleVsSpriteId_V].x;
            gSprites[gBattleStruct->linkBattleVsSpriteId_S].data[1] = gSprites[gBattleStruct->linkBattleVsSpriteId_S].x;
            gSprites[gBattleStruct->linkBattleVsSpriteId_V].data[2] = 0;
            gSprites[gBattleStruct->linkBattleVsSpriteId_S].data[2] = 0;
        }
        break;
    }
}

void DrawBattleEntryBackground(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
    {
        DecompressDataWithHeaderVram(gBattleVSFrame_Gfx, (void *)(BG_CHAR_ADDR(1)));
        DecompressDataWithHeaderVram(gVsLettersGfx, (void *)OBJ_VRAM0);
        LoadPalette(gBattleVSFrame_Pal, BG_PLTT_ID(6), PLTT_SIZE_4BPP);
        SetBgAttribute(1, BG_ATTR_SCREENSIZE, 1);
        SetGpuReg(REG_OFFSET_BG1CNT, 0x5C04);
        CopyToBgTilemapBuffer(1, gBattleVSFrame_Tilemap, 0, 0);
        CopyToBgTilemapBuffer(2, gBattleVSFrame_Tilemap, 0, 0);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(2);
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG1 | WININ_WIN0_BG2 | WININ_WIN0_OBJ | WININ_WIN0_CLR);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
        gBattle_BG1_Y = 0xFF5C;
        gBattle_BG2_Y = 0xFF5C;
        LoadCompressedSpriteSheetUsingHeap(&sVsLettersSpriteSheet);
    }
    else if (gBattleTypeFlags & (BATTLE_TYPE_FRONTIER | BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_EREADER_TRAINER))
    {
        if (TestRunner_Battle_GetForcedEnvironment()
         && gBattleEnvironmentInfo[gBattleEnvironment].background.tilemap
         && gBattleEnvironmentInfo[gBattleEnvironment].background.tileset)
        {
            LoadBattleEnvironmentEntryGfx(gBattleEnvironment);
        }
        else if (!(gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER) || gPartnerTrainerId > TRAINER_PARTNER(PARTNER_NONE))
        {
            LoadBattleEnvironmentEntryGfx(BATTLE_ENVIRONMENT_BUILDING);
        }
        else
        {
            // Set up bg for the multi battle intro where both teams slide in facing the screen.
            // Note Steven's multi battle (which has a dedicated back pic) is excluded above.
            SetBgAttribute(1, BG_ATTR_CHARBASEINDEX, 2);
            SetBgAttribute(2, BG_ATTR_CHARBASEINDEX, 2);
            CopyToBgTilemapBuffer(1, gMultiBattleIntroBg_Opponent_Tilemap, 0, 0);
            CopyToBgTilemapBuffer(2, gMultiBattleIntroBg_Player_Tilemap, 0, 0);
            CopyBgTilemapBufferToVram(1);
            CopyBgTilemapBufferToVram(2);
        }
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_LEGENDARY)
    {
        LoadBattleEnvironmentEntryGfx(GetBattleEnvironmentOverride());
    }
    else
    {
        if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
        {
            enum TrainerClassID trainerClass = GetTrainerClassFromId(TRAINER_BATTLE_PARAM.opponentA);
            if (trainerClass == TRAINER_CLASS_LEADER || trainerClass == TRAINER_CLASS_CHAMPION)
            {
                LoadBattleEnvironmentEntryGfx(GetBattleEnvironmentOverride());
                return;
            }
        }

        LoadBattleEnvironmentEntryGfx(gBattleEnvironment);
    }
}

bool8 LoadChosenBattleElement(u8 caseId)
{
    bool8 ret = FALSE;

    switch (caseId)
    {
    case 0:
        if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
            DecompressDataWithHeaderVram(gBattleTextboxTiles, (void *)(BG_CHAR_ADDR(0)));
        break;
    case 1:
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        {
            FillBgTilemapBufferRect(0, 0, 0, 0, 32, 32, 0);
            CopyBgTilemapBufferToVram(0);
        }
        else
        {
            CopyToBgTilemapBuffer(0, gBattleTextboxTilemap, 0, 0);
            CopyBgTilemapBufferToVram(0);
        }
        break;
    case 2:
        LoadPalette(gBattleTextboxPalette, BG_PLTT_ID(0), 2 * PLTT_SIZE_4BPP);
        break;
    case 3:
        DecompressDataWithHeaderVram(gBattleEnvironmentInfo[GetBattleEnvironmentOverride()].background.tileset, (void *)(BG_CHAR_ADDR(2)));
        break;
    case 4:
        DecompressDataWithHeaderVram(gBattleEnvironmentInfo[GetBattleEnvironmentOverride()].background.tilemap, (void *)(BG_SCREEN_ADDR(26)));
        break;
    case 5:
        LoadPalette(gBattleEnvironmentInfo[GetBattleEnvironmentOverride()].palette, BG_PLTT_ID(2), 3 * PLTT_SIZE_4BPP);
        break;
    case 6:
        LoadBattleMenuWindowGfx();
        break;
    default:
        ret = TRUE;
        break;
    }

    return ret;
}

void DrawTerrainTypeBattleBackground(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        DrawMainBattleBackground();
        return;
    }

    switch (gFieldStatuses & STATUS_FIELD_TERRAIN_ANY)
    {
    case STATUS_FIELD_GRASSY_TERRAIN:
        LoadMoveBg(BG_GRASSY_TERRAIN);
        break;
    case STATUS_FIELD_MISTY_TERRAIN:
        LoadMoveBg(BG_MISTY_TERRAIN);
        break;
    case STATUS_FIELD_ELECTRIC_TERRAIN:
        LoadMoveBg(BG_ELECTRIC_TERRAIN);
        break;
    case STATUS_FIELD_PSYCHIC_TERRAIN:
        LoadMoveBg(BG_PSYCHIC_TERRAIN);
        break;
    default:
        DrawMainBattleBackground();
        break;
    }
}

