#include "global.h"
#include "reshow_battle_screen.h"
#include "battle.h"
#include "battle_setup.h"
#include "palette.h"
#include "pokemon.h"
#include "main.h"
#include "overworld.h"
#include "scanline_effect.h"
#include "text.h"
#include "gpu_regs.h"
#include "bg.h"
#include "battle_controllers.h"
#include "link.h"
#include "sprite.h"
#include "constants/trainers.h"
#include "constants/rgb.h"
#include "battle_interface.h"
#include "battle_anim.h"
#include "battle_gfx_sfx_util.h"
#include "battle_util2.h"
#include "data.h"
#include "tcg.h"
#include "tcg_battle_ui.h"
#include "tcg_message.h"

// this file's functions
static void CB2_ReshowBattleScreenAfterMenu(void);
static void CB2_ReshowBlankBattleScreenAfterMenu(void);
static bool8 LoadBattlerSpriteGfx(enum BattlerId battler);
static void CreateHealthboxSprite(enum BattlerId battler);
static void ClearBattleBgCntBaseBlocks(void);
static void CreateCaughtMonSprite(void);

// Stores spriteId + 1; 0 means "no stand-in marked for this battler".
static EWRAM_DATA u8 sReshowBattlerSpriteIds[MAX_BATTLERS_COUNT];

void ReshowBattleScreen_ResetBattlerSpriteMarks(void)
{
    memset(sReshowBattlerSpriteIds, 0, sizeof(sReshowBattlerSpriteIds));
}

void ReshowBattleScreen_MarkBattlerSprite(enum BattlerId battler, u8 spriteId)
{
    if (battler < MAX_BATTLERS_COUNT)
        sReshowBattlerSpriteIds[battler] = spriteId + 1;
}

void ReshowBattleScreen_ClearBattlerSpriteMark(enum BattlerId battler)
{
    if (battler < MAX_BATTLERS_COUNT)
        sReshowBattlerSpriteIds[battler] = 0;
}

bool32 ReshowBattleScreen_IsMarkedBattlerSprite(enum BattlerId battler, u8 spriteId)
{
    return battler < MAX_BATTLERS_COUNT
        && sReshowBattlerSpriteIds[battler] != 0
        && sReshowBattlerSpriteIds[battler] - 1 == spriteId;
}

#define CATCH_TUTORIAL_TRAINER_PIC_BACK (IS_FRLG ? TRAINER_PIC_BACK_OLD_MAN : TRAINER_PIC_BACK_WALLY)

void ReshowBattleScreenDummy(void)
{

}

static bool8 ReshowTcgStateIsNoop(u16 state)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return FALSE;
    switch (state)
    {
    case 9:  return gBattlersCount <= 2;
    case 10: return gBattlersCount <= 3;
    case 13: return gBattlersCount <= 2;
    case 14: return gBattlersCount <= 3;
    case 17: return gBattlersCount <= 2;
    case 18: return gBattlersCount <= 3;
    default: return FALSE;
    }
}

void ReshowBattleScreenAfterMenu(void)
{
    ReshowBattleScreen_ResetBattlerSpriteMarks();

    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        // Release the ~7 KiB TCG message queue while the battle screen is
        // rebuilt. The environment tileset decompressor needs a temporary heap
        // buffer after the menu has been freed; keeping the message queue
        // allocated can starve that allocation and trip the malloc assert.
        // The queue is reallocated lazily on the next TCG message.
        TcgMessage_SuspendForFullScreenView();
        // The hand/party menu frees these to make room for item-icon sprites.
        if (!AllocateMonSpritesGfx())
        {
            // Heap exhausted: rebuilding the battle screen would dereference NULL
            // sprite buffers. Return to the field as a last-resort recovery.
            SetMainCallback2(CB2_ReturnToField);
            return;
        }
        for (u8 b = 0; b < gBattlersCount; b++)
            SyncBattlerStructFromPartyMon(b);
    }
    gPaletteFade.bufferTransferDisabled = 1;
    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    gBattleScripting.reshowMainState = 0;
    gBattleScripting.reshowHelperState = 0;
    SetMainCallback2(CB2_ReshowBattleScreenAfterMenu);
}

static void CB2_ReshowBattleScreenAfterMenu(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        while (ReshowTcgStateIsNoop(gBattleScripting.reshowMainState))
            gBattleScripting.reshowMainState++;
    }

    switch (gBattleScripting.reshowMainState)
    {
    case 0:
        ScanlineEffect_Clear();
        BattleInitBgsAndWindows();
        AllocateBattleGfxResources();
        SetBgAttribute(1, BG_ATTR_CHARBASEINDEX, 0);
        SetBgAttribute(2, BG_ATTR_CHARBASEINDEX, 0);
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        ResetPaletteFade();
        gBattle_BG0_X = 0;
        gBattle_BG0_Y = 0;
        gBattle_BG1_X = 0;
        gBattle_BG1_Y = 0;
        gBattle_BG2_X = 0;
        gBattle_BG2_Y = 0;
        gBattle_BG3_X = 0;
        gBattle_BG3_Y = 0;
        break;
    case 1:
        CpuFastFill(0, (void *)(VRAM), VRAM_SIZE);
        break;
    case 2:
        LoadBattleTextboxAndBackground();
        break;
    case 3:
        ResetSpriteData();
        if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || Tcg_IsModeEnabled())
            TcgBattle_ResetSpriteRuntimeState();
        // Returning from a menu rebuilds the TCG sprites while preserving the
        // backdrop fade and board focus; re-arm the window/blend registers.
        TcgBattleUi_ActivateBattleBackdrop();
        break;
    case 4:
        FreeAllSpritePalettes();
        gReservedSpritePaletteCount = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? 2 : MAX_BATTLERS_COUNT;
        break;
    case 5:
        ClearSpritesHealthboxAnimData();
        break;
    case 6:
        if (BattleLoadAllHealthBoxesGfx(gBattleScripting.reshowHelperState))
        {
            LoadIndicatorSpritesGfx();
            gBattleScripting.reshowHelperState = 0;
        }
        else
        {
            gBattleScripting.reshowHelperState++;
            if (gBattleTypeFlags & BATTLE_TYPE_TCG)
            {
                // TCG singles has no extra halves in healthbox states 4/5;
                // skip them without burning two empty frames.
                while (gBattleScripting.reshowHelperState == 4
                    || gBattleScripting.reshowHelperState == 5)
                    gBattleScripting.reshowHelperState++;
            }
            gBattleScripting.reshowMainState--;
        }
        break;
    case 7:
        if (!LoadBattlerSpriteGfx(0))
            gBattleScripting.reshowMainState--;
        break;
    case 8:
        if (!LoadBattlerSpriteGfx(1))
            gBattleScripting.reshowMainState--;
        break;
    case 9:
        if (!LoadBattlerSpriteGfx(2))
            gBattleScripting.reshowMainState--;
        break;
    case 10:
        if (!LoadBattlerSpriteGfx(3))
            gBattleScripting.reshowMainState--;
        break;
    case 11:
        CreateBattlerSprite(0);
        break;
    case 12:
        CreateBattlerSprite(1);
        break;
    case 13:
        CreateBattlerSprite(2);
        break;
    case 14:
        CreateBattlerSprite(3);
        break;
    case 15:
        CreateHealthboxSprite(0);
        break;
    case 16:
        CreateHealthboxSprite(1);
        break;
    case 17:
        CreateHealthboxSprite(2);
        break;
    case 18:
        CreateHealthboxSprite(3);
        break;
    case 19:
        {
            enum BattlerId opponentBattler;
            u16 species;

            LoadAndCreateEnemyShadowSprites();

            opponentBattler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
            species = GetMonData(GetBattlerMon(opponentBattler), MON_DATA_SPECIES);
            SetBattlerShadowSpriteCallback(opponentBattler, species);

            if (IsDoubleBattle())
            {
                opponentBattler = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
                species = GetMonData(GetBattlerMon(opponentBattler), MON_DATA_SPECIES);
                SetBattlerShadowSpriteCallback(opponentBattler, species);
            }

            ActionSelectionCreateCursorAt(gActionSelectionCursor[gBattlerInMenuId], 0);

            if (gWirelessCommType != 0 && gReceivedRemoteLinkPlayers)
            {
                LoadWirelessStatusIndicatorSpriteGfx();
                CreateWirelessStatusIndicatorSprite(0, 0);
            }
        }
        break;
    default:
        if ((gBattleTypeFlags & BATTLE_TYPE_TCG)
         && gTcgBattleState.phase == TCG_PHASE_BATTLE)
        {
            // Return from Hand/Deck/Bag/Summary: rebuild the bench and board
            // UI before fading in so the cursor and slot cards are already on
            // screen during the transition instead of popping after ~0.5 s.
            // An item picked from the Bag or a Trainer card being played keeps
            // the board/finger hidden while it resolves; cancelling restores it.
            UpdateTcgBenchHealthboxes();
            // Returning from the card viewer's summary screen restores the
            // same card view directly (the card was already prepared for this
            // reshow); otherwise fall back to the normal board restore.
            if (!TcgBattleUi_ResumeCardView() && TcgBattleUi_ShouldShowBoardAfterMenu())
                TcgBattleUi_OpenBoard();
        }
        SetVBlankCallback(VBlankCB_Battle);
        ClearBattleBgCntBaseBlocks();
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        {
            // Flush the freshly created/rebuilt sprites to OAM before the
            // software fade copies its palettes to PLTT. The old menu OAM
            // would otherwise be visible for one frame under the battle
            // palette (the garbled tiles when returning from Deck).
            AnimateSprites();
            BuildOamBuffer();
            LoadOam();
            // The hardware fade drives BLDCNT/BLDY, which belong to the TCG
            // backdrop; a software fade keeps the bench shadows active with no
            // one-frame blink when the fade finishes. Blend BG and OBJ
            // palettes in the same update so the first fade frame cannot show
            // bright sprites over a still-black background.
            PaletteFade_SetSynchronizedHalves(TRUE);
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_BLACK);
        }
        else
        {
            BeginHardwarePaletteFade(0xFF, 0, 0x10, 0, 1);
        }
        gPaletteFade.bufferTransferDisabled = 0;
        SetMainCallback2(BattleMainCB2);
        FillAroundBattleWindows();
        break;
    }

    gBattleScripting.reshowMainState++;
}

void ReshowBlankBattleScreenAfterMenu(void)
{
    ReshowBattleScreen_ResetBattlerSpriteMarks();
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgMessage_SuspendForFullScreenView();
    gPaletteFade.bufferTransferDisabled = 1;
    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    gBattleScripting.reshowMainState = 0;
    gBattleScripting.reshowHelperState = 0;
    SetMainCallback2(CB2_ReshowBlankBattleScreenAfterMenu);
}

static void CB2_ReshowBlankBattleScreenAfterMenu(void)
{
    switch (gBattleScripting.reshowMainState)
    {
    case 0:
        ScanlineEffect_Clear();
        BattleInitBgsAndWindows();
        SetBgAttribute(1, BG_ATTR_CHARBASEINDEX, 0);
        SetBgAttribute(2, BG_ATTR_CHARBASEINDEX, 0);
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        ResetPaletteFade();
        gBattle_BG0_X = 0;
        gBattle_BG0_Y = 0;
        gBattle_BG1_X = 0;
        gBattle_BG1_Y = 0;
        gBattle_BG2_X = 0;
        gBattle_BG2_Y = 0;
        gBattle_BG3_X = 255;
        gBattle_BG3_Y = 0;
        break;
    case 1:
        CpuFastFill(0, (void *)(VRAM), VRAM_SIZE);
        break;
    case 2:
        LoadBattleTextboxAndBackground();
        break;
    case 3:
        ResetSpriteData();
        if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || Tcg_IsModeEnabled())
            TcgBattle_ResetSpriteRuntimeState();
        // Returning from a menu rebuilds the TCG sprites while preserving the
        // backdrop fade and board focus; re-arm the window/blend registers.
        TcgBattleUi_ActivateBattleBackdrop();
        break;
    case 4:
        FreeAllSpritePalettes();
        gReservedSpritePaletteCount = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? 2 : MAX_BATTLERS_COUNT;
        break;
    case 5:
        ClearSpritesHealthboxAnimData();
        break;
    case 6:
        if (!LoadBattlerSpriteGfx(0))
            gBattleScripting.reshowMainState--;
        break;
    case 7:
        if (!LoadBattlerSpriteGfx(1))
            gBattleScripting.reshowMainState--;
        break;
    case 8:
        if (!LoadBattlerSpriteGfx(2))
            gBattleScripting.reshowMainState--;
        break;
    case 9:
        if (!LoadBattlerSpriteGfx(3))
            gBattleScripting.reshowMainState--;
        break;
    case 10:
        if (gBattleScripting.monCaught)
            CreateCaughtMonSprite(); // displays the caught mon for the switch into party feature
        break;
    default:
        SetVBlankCallback(VBlankCB_Battle);
        ClearBattleBgCntBaseBlocks();
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        {
            AnimateSprites();
            BuildOamBuffer();
            LoadOam();
            PaletteFade_SetSynchronizedHalves(TRUE);
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_BLACK);
        }
        else
            BeginHardwarePaletteFade(0xFF, 0, 0x10, 0, 1);
        gPaletteFade.bufferTransferDisabled = 0;
        SetMainCallback2(BattleMainCB2);
        FillAroundBattleWindows();
        break;
    }

    gBattleScripting.reshowMainState++;
}

static void ClearBattleBgCntBaseBlocks(void)
{
    vBgCnt *regBgcnt1, *regBgcnt2;

    regBgcnt1 = (vBgCnt *)(&REG_BG1CNT);
    regBgcnt1->charBaseBlock = 0;

    regBgcnt2 = (vBgCnt *)(&REG_BG2CNT);
    regBgcnt2->charBaseBlock = 0;
}

static bool8 LoadBattlerSpriteGfx(enum BattlerId battler)
{
    if (battler < gBattlersCount)
    {
        enum BattlerPosition position = GetBattlerPosition(battler);
        if (!IsOnPlayerSide(battler))
        {
            if (IsGhostBattleWithoutScope())
                DecompressGhostFrontPic(battler);
            else if (!gBattleSpritesDataPtr->battlerData[battler].behindSubstitute)
                BattleLoadMonSpriteGfx(GetBattlerMon(battler), battler);
            else
                BattleLoadSubstituteOrMonSpriteGfx(battler, FALSE);
        }
        else if (gBattleTypeFlags & BATTLE_TYPE_SAFARI && position == B_POSITION_PLAYER_LEFT)
            DecompressTrainerBackPic((gSaveBlock2Ptr->playerGender == FEMALE) ? TRAINER_BACK_PIC_PLAYER_FEMALE : TRAINER_BACK_PIC_PLAYER_MALE, battler);
        else if (gBattleTypeFlags & BATTLE_TYPE_CATCH_TUTORIAL && position == B_POSITION_PLAYER_LEFT)
            DecompressTrainerBackPic(CATCH_TUTORIAL_TRAINER_PIC_BACK, battler);
        else if (!gBattleSpritesDataPtr->battlerData[battler].behindSubstitute)
            BattleLoadMonSpriteGfx(GetBattlerMon(battler), battler);
        else
            BattleLoadSubstituteOrMonSpriteGfx(battler, FALSE);

        gBattleScripting.reshowHelperState = 0;
    }
    return TRUE;
}

// In the opening Active choice the player has already picked a card, but the
// Poké Ball has not been thrown yet. Rebuild the trainer backsprite instead of
// the monster so the chosen Pokémon stays hidden until StartSendOutAnim().
// The trainer sprite is kept in trainerSlideSpriteIds because
// BtlController_HandleIntroTrainerBallThrow() slides it off and then frees it.
static void CreateTcgOpeningPlayerTrainerSprite(enum BattlerId battler)
{
    enum BattlerPosition position = GetBattlerPosition(battler);
    enum TrainerPicID trainerPicId = (gSaveBlock2Ptr->playerGender == FEMALE)
        ? TRAINER_BACK_PIC_PLAYER_FEMALE : TRAINER_BACK_PIC_PLAYER_MALE;
    u8 spriteId;

    LoadSpritePaletteWithTag(gTrainerBacksprites[trainerPicId].palette.data,
                             gTrainerBacksprites[trainerPicId].palette.tag);
    SetMultiuseSpriteTemplateToTrainerBack(trainerPicId, position);
    spriteId = CreateSprite(&gMultiuseSpriteTemplate, 0x50,
                            (8 - gTrainerBacksprites[trainerPicId].coordinates.size) * 4 + 80
                            + TCG_BATTLE_UI_SHIFT_Y,
                            30);

    gBattlerSpriteIds[battler] = MAX_SPRITES;
    gBattleStruct->trainerSlideSpriteIds[battler] = MAX_SPRITES;
    if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
        return;

    gSprites[spriteId].oam.priority = 1;
    gSprites[spriteId].oam.paletteNum = IndexOfSpritePaletteTag(gTrainerBacksprites[trainerPicId].palette.tag);
    gSprites[spriteId].callback = SpriteCallbackDummy;
    gSprites[spriteId].invisible = FALSE;
    gBattleStruct->trainerSlideSpriteIds[battler] = spriteId;
}

static void CreateTcgOpeningOpponentTrainerSprite(enum BattlerId battler)
{
    enum BattlerPosition position = GetBattlerPosition(battler);
    enum TrainerPicID trainerPicId = GetTrainerPicFromId(TRAINER_BATTLE_PARAM.opponentA);
    u8 spriteId;

    DecompressTrainerFrontPic(trainerPicId, battler);
    SetMultiuseSpriteTemplateToTrainerFront(trainerPicId, position);
    // Match the in-battle rival trainer slide anchor: the TCG arena is shifted
    // down by TCG_BATTLE_UI_SHIFT_Y, so the opening rival trainer must be too.
    spriteId = CreateSprite(&gMultiuseSpriteTemplate, 176,
                            40 + TCG_BATTLE_UI_SHIFT_Y,
                            GetBattlerSpriteSubpriority(battler));

    gBattlerSpriteIds[battler] = MAX_SPRITES;
    gBattleStruct->trainerSlideSpriteIds[battler] = MAX_SPRITES;
    if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
        return;

    gSprites[spriteId].oam.priority = 1;
    gSprites[spriteId].oam.paletteNum = IndexOfSpritePaletteTag(gTrainerSprites[trainerPicId].palette.tag);
    gSprites[spriteId].oam.affineParam = trainerPicId;
    gSprites[spriteId].callback = SpriteCallbackDummy;
    gSprites[spriteId].invisible = FALSE;
    gBattleStruct->trainerSlideSpriteIds[battler] = spriteId;
}

void CreateBattlerSprite(enum BattlerId battler)
{
    if (battler < gBattlersCount)
    {
        u8 posY;
        enum BattlerPosition position = GetBattlerPosition(battler);

        if (IsGhostBattleWithoutScope())
            posY = GetGhostSpriteDefault_Y(battler);
        else if (gBattleSpritesDataPtr->battlerData[battler].behindSubstitute)
            posY = GetSubstituteSpriteDefault_Y(battler);
        else
            posY = GetBattlerSpriteDefault_Y(battler);

        if (!IsOnPlayerSide(battler))
        {
            struct Pokemon *mon = GetBattlerMon(battler);
            if (GetMonData(mon, MON_DATA_HP) == 0)
                return;

            if ((gBattleTypeFlags & BATTLE_TYPE_TCG)
             && !gTcgBattleState.opponentActiveRevealed)
            {
                // Player-first setup: rebuild the rival trainer, not the Active
                // that is still hidden in its Poké Ball.
                CreateTcgOpeningOpponentTrainerSprite(battler);
                return;
            }

            if (gBattleScripting.monCaught) // Don't create opponent sprite if it has been caught.
                return;
            u32 species = GetMonData(mon, MON_DATA_SPECIES);

            SetMultiuseSpriteTemplateToPokemon(species, position);
            gBattlerSpriteIds[battler] = CreateSprite(&gMultiuseSpriteTemplate, GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2), posY, GetBattlerSpriteSubpriority(battler));
            gSprites[gBattlerSpriteIds[battler]].oam.paletteNum = battler;
            gSprites[gBattlerSpriteIds[battler]].callback = SpriteCallbackDummy;
            gSprites[gBattlerSpriteIds[battler]].data[0] = battler;
            gSprites[gBattlerSpriteIds[battler]].data[2] = species;
            ReshowBattleScreen_MarkBattlerSprite(battler, gBattlerSpriteIds[battler]);

            StartSpriteAnim(&gSprites[gBattlerSpriteIds[battler]], 0);
        }
        else if ((gBattleTypeFlags & BATTLE_TYPE_TCG)
              && gTcgBattleState.phase == TCG_PHASE_CHOOSE_ACTIVE)
        {
            // Opening Active: show the trainer, not the already-chosen Basic.
            CreateTcgOpeningPlayerTrainerSprite(battler);
            return;
        }
        else if (gBattleTypeFlags & BATTLE_TYPE_SAFARI && position == B_POSITION_PLAYER_LEFT)
        {
            enum TrainerPicID trainerPicId = (gSaveBlock2Ptr->playerGender == FEMALE) ? TRAINER_BACK_PIC_PLAYER_FEMALE : TRAINER_BACK_PIC_PLAYER_MALE;
            SetMultiuseSpriteTemplateToTrainerBack(trainerPicId, position);
            gBattlerSpriteIds[battler] = CreateSprite(&gMultiuseSpriteTemplate, 0x50,
                                                (8 - gTrainerBacksprites[trainerPicId].coordinates.size) * 4 + 80,
                                                 GetBattlerSpriteSubpriority(0));
            gSprites[gBattlerSpriteIds[battler]].oam.paletteNum = IndexOfSpritePaletteTag(gTrainerBacksprites[trainerPicId].palette.tag);
            gSprites[gBattlerSpriteIds[battler]].callback = SpriteCallbackDummy;
            gSprites[gBattlerSpriteIds[battler]].data[0] = battler;
        }
        else if (gBattleTypeFlags & BATTLE_TYPE_CATCH_TUTORIAL && position == B_POSITION_PLAYER_LEFT)
        {
            SetMultiuseSpriteTemplateToTrainerBack(CATCH_TUTORIAL_TRAINER_PIC_BACK, position);
            gBattlerSpriteIds[battler] = CreateSprite(&gMultiuseSpriteTemplate, 0x50,
                                                (8 - gTrainerBacksprites[CATCH_TUTORIAL_TRAINER_PIC_BACK].coordinates.size) * 4 + 80,
                                                 GetBattlerSpriteSubpriority(0));
            gSprites[gBattlerSpriteIds[battler]].oam.paletteNum = IndexOfSpritePaletteTag(gTrainerBacksprites[CATCH_TUTORIAL_TRAINER_PIC_BACK].palette.tag);
            gSprites[gBattlerSpriteIds[battler]].callback = SpriteCallbackDummy;
            gSprites[gBattlerSpriteIds[battler]].data[0] = battler;
        }
        else
        {
            struct Pokemon *mon = GetBattlerMon(battler);
            if (!IsValidForBattle(mon))
                return;
            u32 species = GetMonData(mon, MON_DATA_SPECIES);

            SetMultiuseSpriteTemplateToPokemon(species, position);
            gBattlerSpriteIds[battler] = CreateSprite(&gMultiuseSpriteTemplate, GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2), posY, GetBattlerSpriteSubpriority(battler));
            gSprites[gBattlerSpriteIds[battler]].oam.paletteNum = battler;
            gSprites[gBattlerSpriteIds[battler]].callback = SpriteCallbackDummy;
            gSprites[gBattlerSpriteIds[battler]].data[0] = battler;
            gSprites[gBattlerSpriteIds[battler]].data[2] = species;
            ReshowBattleScreen_MarkBattlerSprite(battler, gBattlerSpriteIds[battler]);

            StartSpriteAnim(&gSprites[gBattlerSpriteIds[battler]], 0);
        }

        gSprites[gBattlerSpriteIds[battler]].invisible = gBattleSpritesDataPtr->battlerData[battler].invisible;
    }
}

static void CreateHealthboxSprite(enum BattlerId battler)
{
    if (battler < gBattlersCount)
    {
        u8 healthboxSpriteId;
        bool32 tcgOpeningPlayerHidden = (gBattleTypeFlags & BATTLE_TYPE_TCG)
                                      && !gTcgBattleState.activeMonPlaced
                                      && IsOnPlayerSide(battler);
        bool32 tcgOpeningOpponentHidden = (gBattleTypeFlags & BATTLE_TYPE_TCG)
                                        && !gTcgBattleState.opponentActiveRevealed
                                        && !IsOnPlayerSide(battler);

        enum BattlerPosition position = GetBattlerPosition(battler);
        if (gBattleTypeFlags & BATTLE_TYPE_SAFARI && position == B_POSITION_PLAYER_LEFT)
            healthboxSpriteId = CreateSafariPlayerHealthboxSprites();
        else if (gBattleTypeFlags & BATTLE_TYPE_CATCH_TUTORIAL && position == B_POSITION_PLAYER_LEFT)
            return;
        else
            healthboxSpriteId = CreateBattlerHealthboxSprites(battler);

        gHealthboxSpriteIds[battler] = healthboxSpriteId;
        InitBattlerHealthboxCoords(battler);
        SetHealthboxSpriteVisible(healthboxSpriteId);

        if (!IsOnPlayerSide(battler))
            UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_ALL);
        else if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
            UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_SAFARI_ALL_TEXT);
        else
            UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_ALL);

        if (GetBattlerPosition(battler) == B_POSITION_OPPONENT_RIGHT || GetBattlerPosition(battler) == B_POSITION_PLAYER_RIGHT)
            DummyBattleInterfaceFunc(gHealthboxSpriteIds[battler], TRUE);
        else
            DummyBattleInterfaceFunc(gHealthboxSpriteIds[battler], FALSE);

        if (tcgOpeningPlayerHidden || tcgOpeningOpponentHidden)
        {
            // Hide HP boxes to stop the player from seeing the 1 HP hack and for cinematic purposes.
            // The opening TCG player healthbox and the still-hidden rival Active
            // must stay hidden until their Poké Ball opens.
            SetHealthboxSpriteInvisible(healthboxSpriteId);
        }
        else if (!IsOnPlayerSide(battler))
        {
            if (GetMonData(GetBattlerMon(battler), MON_DATA_HP) == 0)
                SetHealthboxSpriteInvisible(healthboxSpriteId);
        }
        else if (!(gBattleTypeFlags & BATTLE_TYPE_SAFARI))
        {
            if (!IsValidForBattle(GetBattlerMon(battler)))
                SetHealthboxSpriteInvisible(healthboxSpriteId);
        }
    }
}

static void CreateCaughtMonSprite(void)
{
    SetMultiuseSpriteTemplateToPokemon(GetMonData(GetBattlerMon(gBattlerTarget), MON_DATA_SPECIES), GetBattlerPosition(gBattlerTarget));
    gBattlerSpriteIds[gBattlerTarget] = CreateSprite(&gMultiuseSpriteTemplate, DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2, GetBattlerSpriteSubpriority(gBattlerTarget));
    gSprites[gBattlerSpriteIds[gBattlerTarget]].oam.paletteNum = gBattlerTarget;
    gSprites[gBattlerSpriteIds[gBattlerTarget]].callback = SpriteCallbackDummy;
    gSprites[gBattlerSpriteIds[gBattlerTarget]].data[0] = gBattlerTarget;
    gSprites[gBattlerSpriteIds[gBattlerTarget]].data[2] = GetMonData(GetBattlerMon(gBattlerTarget), MON_DATA_SPECIES);

    StartSpriteAnim(&gSprites[gBattlerSpriteIds[gBattlerTarget]], 0);

    gSprites[gBattlerSpriteIds[gBattlerTarget]].invisible = FALSE;
}
