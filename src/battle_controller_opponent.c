#include "global.h"
#include "battle.h"
#include "battle_ai_main.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "constants/battle.h"
#include "constants/battle_ai.h"
#include "battle_anim.h"
#include "battle_arena.h"
#include "battle_controllers.h"
#include "battle_message.h"
#include "battle_interface.h"
#include "battle_setup.h"
#include "battle_special.h"
#include "battle_tv.h"
#include "battle_z_move.h"
#include "bg.h"
#include "challenge_menu.h"
#include "data.h"
#include "frontier_util.h"
#include "item.h"
#include "link.h"
#include "main.h"
#include "m4a.h"
#include "palette.h"
#include "party_menu.h"
#include "pokeball.h"
#include "pokemon.h"
#include "random.h"
#include "reshow_battle_screen.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "util.h"
#include "window.h"
#include "constants/battle_anim.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/party_menu.h"
#include "constants/songs.h"
#include "constants/trainers.h"
#include "trainer_hill.h"
#include "trainer_tower.h"
#include "test_runner.h"
#include "test/battle.h"
#include "test/test_runner_battle.h"
#include "tcg.h"
#include "tcg_challenges.h"
#include "tcg_ai.h"
#include "tcg_field.h"
#include "tcg_hand.h"
#include "tcg_turn.h"
#include "tcg_message.h"
#include "tcg_battle_ui.h"
#include "tcg_trainer_rules.h"
#include "tcg_visual.h"
#include "battle_bg.h"
#include "battle_gfx_sfx_util.h"

static void OpponentHandleDrawTrainerPic(enum BattlerId battler);
static void OpponentHandleTrainerSlideBack(enum BattlerId battler);
static void OpponentHandleChooseAction(enum BattlerId battler);
static void OpponentHandleChooseMove(enum BattlerId battler);
static void OpponentHandleChooseItem(enum BattlerId battler);
static void OpponentHandleChoosePokemon(enum BattlerId battler);
static void OpponentHandleIntroTrainerBallThrow(enum BattlerId battler);
static void OpponentHandleDrawPartyStatusSummary(enum BattlerId battler);
static void OpponentHandleEndLinkBattle(enum BattlerId battler);
static void OpponentBufferRunCommand(enum BattlerId battler);
#define TCG_OPPONENT_STEP_WAIT_FRAMES 600
#define TCG_OPPONENT_HANG_FRAMES 120
#define TCG_OPPONENT_HANG_RECOVER_FRAMES 600

enum TcgOpponentStep
{
    STEP_DRAW,
    STEP_EVOLVE,
    STEP_BENCH,
    STEP_POWER,
    STEP_TRAINERS_PRE,
    STEP_ENERGY,
    STEP_RETREAT,
    STEP_TRAINERS_POST,
    STEP_ATTACK_OR_END,
    STEP_COUNT,
};

// Mirror the classic AI category in TCG so trainers/wilds that are weak in the
// vanilla battle system are also weak in the card duel, while smart and
// prediction-capable trainers use the full TCG heuristics.
static enum TcgAiTier TcgOpponent_GetAiTier(void)
{
    return TcgAI_GetTier(B_SIDE_OPPONENT);
}

static EWRAM_DATA u8 sTcgOpponentTurnTaskId;
static EWRAM_DATA bool8 sTcgOpponentActionFinished;
static EWRAM_DATA bool8 sTcgOpponentActionSubmitted;
static EWRAM_DATA bool8 sTcgOpponentForcePass;
static EWRAM_DATA bool8 sTcgOpponentRevealActive;
static EWRAM_DATA bool8 sTcgOpponentRevealIntroSlide;
static EWRAM_DATA u8 sTcgOpponentRetreatSentOut[64];

// Progress-aware supervisor. H3.13 added a turn watchdog and H3.17 removed it
// because it counted from turn start and fired during a valid message/animation
// wait. This replacement only counts frames in which nothing advanced: the
// driver signature is unchanged, no message has made progress, and no TCG
// animation owns the engine.
static EWRAM_DATA u32 sTcgOpponentSupervisorSignature;
static EWRAM_DATA u16 sTcgOpponentNoProgressFrames;
static EWRAM_DATA u16 sTcgOpponentSupervisorStalls;
static EWRAM_DATA u8 sTcgOpponentMonitorTaskId;

// See battle_controller_player.c: TCG cosmetic animations must not complete a
// pending CHOOSEACTION controller command. These helpers keep the animation in
// its own task and let the action-selection handshake stay untouched.
static bool32 TcgTableAnimationActive(enum BattlerId battler)
{
    (void)battler;
    if (gAnimScriptActive)
        return TRUE;
    if (gBattleSpritesDataPtr == NULL)
        return FALSE;
    // A table animation can target the rival Active (battler 1), so checking
    // only slot 0 could let the next AI step start while its task still owns
    // the animation.
    for (u8 b = 0; b < gBattlersCount && b < MAX_BATTLERS_COUNT; b++)
        if (gBattleSpritesDataPtr->healthBoxesData[b].animFromTableActive)
            return TRUE;
    return FALSE;
}

#if TCG_DEBUG_LOGS
static void TcgOpponent_LogState(u32 tag)
{
    u32 state = 0xFF, step = 0xFF;
    u32 taskFunc = 0;

    if (sTcgOpponentTurnTaskId < NUM_TASKS && gTasks[sTcgOpponentTurnTaskId].isActive)
    {
        state = gTasks[sTcgOpponentTurnTaskId].data[1];
        step = gTasks[sTcgOpponentTurnTaskId].data[2];
        taskFunc = (u32)gTasks[sTcgOpponentTurnTaskId].func;
    }

    TCG_LOG(
        "[TCG-OPP] tag=%d task=%d/%08X state=%d step=%d fin=%d sub=%d force=%d idle=%d msg=%d anim=%d age=%u exec=%08X main=%08X script=%08X",
        tag, sTcgOpponentTurnTaskId, taskFunc, state, step,
        sTcgOpponentActionFinished, sTcgOpponentActionSubmitted,
        sTcgOpponentForcePass,
        (u32)gBattlerControllerFuncs[0] == 0,
        TcgMessage_IsBusyRaw(), TcgTableAnimationActive(0), TcgMessage_GetProgressAge(),
        gBattleControllerExecFlags, (u32)gBattleMainFunc, (u32)gBattlescriptCurrInstr);

    TcgMessage_LogState(tag);
}
#else
#define TcgOpponent_LogState(tag) ((void)0)
#endif

static u8 Tcg_TrainerAnimationTarget(u16 cardId, enum BattlerId user, u8 exactSlot)
{
    u8 ownerSide = (user == B_BATTLER_0) ? B_SIDE_PLAYER : B_SIDE_OPPONENT;
    u8 slot = exactSlot;

    // The opponent heal helpers choose the best damaged slot, which can be a
    // Bench Pokémon even when the Active is also damaged.
    if (cardId == CARD_POTION || cardId == CARD_SUPER_POTION || cardId == CARD_FULL_HEAL)
        slot = TcgTrainerCards_GetOpponentHealTarget(cardId);

    return TcgTrainerRules_GetAnimationTargetBattler(cardId, ownerSide, slot);
}

static void TcgOpponent_FinishOpeningTurn(enum BattlerId battler);
static void TcgOpponent_ArmMonitor(enum BattlerId battler);
static void Task_TcgOpponentMonitor(u8 taskId);
static void Task_TcgOpponentTurn(u8 taskId);
static void Task_TcgOpponentFieldAction(u8 taskId);
static void Task_OpponentTrainerCard(u8 taskId);

static void TcgOpponent_HandleChooseAction(enum BattlerId battler);
static void TcgOpponent_HandleChooseMove(enum BattlerId battler);

static void (*const sOpponentBufferCommands[CONTROLLER_CMDS_COUNT])(enum BattlerId battler) =
{
    [CONTROLLER_GETMONDATA]               = BtlController_HandleGetMonData,
    [CONTROLLER_GETRAWMONDATA]            = BtlController_HandleGetRawMonData,
    [CONTROLLER_SETMONDATA]               = BtlController_HandleSetMonData,
    [CONTROLLER_SETRAWMONDATA]            = BtlController_HandleSetRawMonData,
    [CONTROLLER_LOADMONSPRITE]            = BtlController_HandleLoadMonSprite,
    [CONTROLLER_SWITCHINANIM]             = BtlController_HandleSwitchInAnim,
    [CONTROLLER_RETURNMONTOBALL]          = BtlController_HandleReturnMonToBall,
    [CONTROLLER_DRAWTRAINERPIC]           = OpponentHandleDrawTrainerPic,
    [CONTROLLER_TRAINERSLIDE]             = OpponentHandleTrainerSlide,
    [CONTROLLER_TRAINERSLIDEBACK]         = OpponentHandleTrainerSlideBack,
    [CONTROLLER_FAINTANIMATION]           = BtlController_HandleFaintAnimation,
    [CONTROLLER_PALETTEFADE]              = BtlController_Empty,
    [CONTROLLER_BALLTHROWANIM]            = BtlController_Empty,
    [CONTROLLER_PAUSE]                    = BtlController_Empty,
    [CONTROLLER_MOVEANIMATION]            = BtlController_HandleMoveAnimation,
    [CONTROLLER_PRINTSTRING]              = BtlController_HandlePrintString,
    [CONTROLLER_PRINTSTRINGPLAYERONLY]    = BtlController_Empty,
    [CONTROLLER_CHOOSEACTION]             = OpponentHandleChooseAction,
    [CONTROLLER_YESNOBOX]                 = BtlController_Empty,
    [CONTROLLER_CHOOSEMOVE]               = OpponentHandleChooseMove,
    [CONTROLLER_OPENBAG]                  = OpponentHandleChooseItem,
    [CONTROLLER_CHOOSEPOKEMON]            = OpponentHandleChoosePokemon,
    [CONTROLLER_23]                       = BtlController_Empty,
    [CONTROLLER_HEALTHBARUPDATE]          = BtlController_HandleHealthBarUpdate,
    [CONTROLLER_EXPUPDATE]                = BtlController_Empty,
    [CONTROLLER_STATUSICONUPDATE]         = BtlController_HandleStatusIconUpdate,
    [CONTROLLER_STATUSANIMATION]          = BtlController_HandleStatusAnimation,
    [CONTROLLER_STATUSXOR]                = BtlController_Empty,
    [CONTROLLER_DATATRANSFER]             = BtlController_Empty,
    [CONTROLLER_DMA3TRANSFER]             = BtlController_Empty,
    [CONTROLLER_PLAYBGM]                  = BtlController_Empty,
    [CONTROLLER_32]                       = BtlController_Empty,
    [CONTROLLER_TWORETURNVALUES]          = BtlController_Empty,
    [CONTROLLER_CHOSENMONRETURNVALUE]     = BtlController_Empty,
    [CONTROLLER_ONERETURNVALUE]           = BtlController_Empty,
    [CONTROLLER_ONERETURNVALUE_DUPLICATE] = BtlController_Empty,
    [CONTROLLER_HITANIMATION]             = BtlController_HandleHitAnimation,
    [CONTROLLER_CANTSWITCH]               = BtlController_Empty,
    [CONTROLLER_PLAYSE]                   = BtlController_HandlePlaySE,
    [CONTROLLER_PLAYFANFAREORBGM]         = BtlController_HandlePlayFanfareOrBGM,
    [CONTROLLER_FAINTINGCRY]              = BtlController_HandleFaintingCry,
    [CONTROLLER_INTROSLIDE]               = BtlController_HandleIntroSlide,
    [CONTROLLER_INTROTRAINERBALLTHROW]    = OpponentHandleIntroTrainerBallThrow,
    [CONTROLLER_DRAWPARTYSTATUSSUMMARY]   = OpponentHandleDrawPartyStatusSummary,
    [CONTROLLER_HIDEPARTYSTATUSSUMMARY]   = BtlController_HandleHidePartyStatusSummary,
    [CONTROLLER_ENDBOUNCE]                = BtlController_Empty,
    [CONTROLLER_SPRITEINVISIBILITY]       = BtlController_HandleSpriteInvisibility,
    [CONTROLLER_BATTLEANIMATION]          = BtlController_HandleBattleAnimation,
    [CONTROLLER_LINKSTANDBYMSG]           = BtlController_Empty,
    [CONTROLLER_RESETACTIONMOVESELECTION] = BtlController_Empty,
    [CONTROLLER_ENDLINKBATTLE]            = OpponentHandleEndLinkBattle,
    [CONTROLLER_DEBUGMENU]                = BtlController_Empty,
    [CONTROLLER_TERMINATOR_NOP]           = BtlController_TerminatorNop
};

void SetControllerToOpponent(enum BattlerId battler)
{
    gBattlerBattleController[battler] = BATTLE_CONTROLLER_OPPONENT;
    gBattlerControllerEndFuncs[battler] = OpponentBufferExecCompleted;
    gBattlerControllerFuncs[battler] = OpponentBufferRunCommand;
}

static void OpponentBufferRunCommand(enum BattlerId battler)
{
    if (IsBattleControllerActiveOnLocal(battler))
    {
        if (gBattleResources->bufferA[battler][0] < ARRAY_COUNT(sOpponentBufferCommands))
            sOpponentBufferCommands[gBattleResources->bufferA[battler][0]](battler);
        else
            BtlController_Complete(battler);
    }
}

static void TcgOpponent_RevealDelayAndEnd(enum BattlerId battler)
{
    if (--gBattleSpritesDataPtr->healthBoxesData[battler].introEndDelay == (u8)-1)
    {
        gBattleSpritesDataPtr->healthBoxesData[battler].introEndDelay = 0;
        gBattlerControllerFuncs[battler] = BattleControllerDummy;
    }
}

static void Intro_WaitForShinyAnimAndHealthbox(enum BattlerId battler)
{
    bool8 healthboxAnimDone = FALSE;
    bool8 twoMons;
    bool32 tcg = (gBattleTypeFlags & BATTLE_TYPE_TCG) != 0;
    enum BattlerId partner = tcg ? GetPartnerBattler(battler) : BATTLE_PARTNER(battler);

    twoMons = TwoOpponentIntroMons(battler);
    if (!twoMons || ((twoMons && (gBattleTypeFlags & BATTLE_TYPE_MULTI) && !BATTLE_TWO_VS_ONE_OPPONENT) || (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS)))
    {
        if (tcg)
        {
            u8 healthboxId = gHealthboxSpriteIds[battler];

            // H3.80: a missing/invalid healthbox must not leave the TCG intro
            // waiting forever; treat it as an animation that already finished.
            if (healthboxId >= MAX_SPRITES || !gSprites[healthboxId].inUse
             || gSprites[healthboxId].callback == SpriteCallbackDummy)
                healthboxAnimDone = TRUE;
        }
        else if (gSprites[gHealthboxSpriteIds[battler]].callback == SpriteCallbackDummy)
        {
            healthboxAnimDone = TRUE;
        }
        twoMons = FALSE;
    }
    else
    {
        if (tcg)
        {
            u8 healthboxId = gHealthboxSpriteIds[battler];
            u8 partnerBox = gHealthboxSpriteIds[partner];

            if ((healthboxId >= MAX_SPRITES || !gSprites[healthboxId].inUse
              || gSprites[healthboxId].callback == SpriteCallbackDummy)
             && (partnerBox >= MAX_SPRITES || !gSprites[partnerBox].inUse
              || gSprites[partnerBox].callback == SpriteCallbackDummy))
                healthboxAnimDone = TRUE;
        }
        else if (gSprites[gHealthboxSpriteIds[battler]].callback == SpriteCallbackDummy
              && gSprites[gHealthboxSpriteIds[BATTLE_PARTNER(battler)]].callback == SpriteCallbackDummy)
        {
            healthboxAnimDone = TRUE;
        }
        twoMons = TRUE;
    }

    if (healthboxAnimDone)
    {
        if (twoMons == TRUE)
        {
            if (gBattleSpritesDataPtr->healthBoxesData[battler].finishedShinyMonAnim
             && gBattleSpritesDataPtr->healthBoxesData[partner].finishedShinyMonAnim)
            {
                gBattleSpritesDataPtr->healthBoxesData[battler].triedShinyMonAnim = FALSE;
                gBattleSpritesDataPtr->healthBoxesData[battler].finishedShinyMonAnim = FALSE;
                gBattleSpritesDataPtr->healthBoxesData[partner].triedShinyMonAnim = FALSE;
                gBattleSpritesDataPtr->healthBoxesData[partner].finishedShinyMonAnim = FALSE;
                FreeShinyStars();
            }
            else
            {
                return;
            }
        }
        else if (gBattleSpritesDataPtr->healthBoxesData[battler].finishedShinyMonAnim)
        {
            if (GetBattlerPosition(battler) == B_POSITION_OPPONENT_RIGHT)
            {
                if (!gBattleSpritesDataPtr->healthBoxesData[partner].triedShinyMonAnim
                 && !gBattleSpritesDataPtr->healthBoxesData[partner].finishedShinyMonAnim)
                {
                    FreeShinyStars();
                }
                else
                {
                    return;
                }
            }
            gBattleSpritesDataPtr->healthBoxesData[battler].triedShinyMonAnim = FALSE;
            gBattleSpritesDataPtr->healthBoxesData[battler].finishedShinyMonAnim = FALSE;
        }
        else
        {
            return;
        }

        gBattleSpritesDataPtr->healthBoxesData[battler].introEndDelay = 3;
        if (tcg && sTcgOpponentRevealActive)
        {
            sTcgOpponentRevealActive = FALSE;
            gBattlerControllerFuncs[battler] = TcgOpponent_RevealDelayAndEnd;
        }
        else
        {
            gBattlerControllerFuncs[battler] = BtlController_Intro_DelayAndEnd;
        }
    }
}

static void Intro_TryShinyAnimShowHealthbox(enum BattlerId battler)
{
    bool32 bgmRestored = FALSE;
    bool32 battlerAnimsDone = FALSE;
    bool32 twoMons;

    if (!gBattleSpritesDataPtr->healthBoxesData[battler].triedShinyMonAnim
     && !gBattleSpritesDataPtr->healthBoxesData[battler].ballAnimActive
     && !gBattleSpritesDataPtr->healthBoxesData[battler].finishedShinyMonAnim)
        TryShinyAnimation(battler, GetBattlerMon(battler));

    twoMons = TwoOpponentIntroMons(battler);
    if (!(gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS)
     && (!(gBattleTypeFlags & BATTLE_TYPE_MULTI) || BATTLE_TWO_VS_ONE_OPPONENT)
     && twoMons
     && !gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].triedShinyMonAnim
     && !gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].ballAnimActive
     && !gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].finishedShinyMonAnim)
        TryShinyAnimation(BATTLE_PARTNER(battler), GetBattlerMon(BATTLE_PARTNER(battler)));

    if (!gBattleSpritesDataPtr->healthBoxesData[battler].ballAnimActive && !gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].ballAnimActive)
    {
        if (!gBattleSpritesDataPtr->healthBoxesData[battler].healthboxSlideInStarted)
        {
            if (twoMons && (!(gBattleTypeFlags & BATTLE_TYPE_MULTI) || BATTLE_TWO_VS_ONE_OPPONENT))
            {
                UpdateHealthboxAttribute(gHealthboxSpriteIds[BATTLE_PARTNER(battler)], GetBattlerMon(BATTLE_PARTNER(battler)), HEALTHBOX_ALL);
                StartHealthboxSlideIn(BATTLE_PARTNER(battler));
                SetHealthboxSpriteVisible(gHealthboxSpriteIds[BATTLE_PARTNER(battler)]);
            }
            UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_ALL);
            StartHealthboxSlideIn(battler);
            SetHealthboxSpriteVisible(gHealthboxSpriteIds[battler]);
        }
        gBattleSpritesDataPtr->healthBoxesData[battler].healthboxSlideInStarted = TRUE;
    }

    if (!gBattleSpritesDataPtr->healthBoxesData[battler].waitForCry
        && gBattleSpritesDataPtr->healthBoxesData[battler].healthboxSlideInStarted
        && !gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].waitForCry
        && !IsCryPlayingOrClearCrySongs())
    {
        if (!gBattleSpritesDataPtr->healthBoxesData[battler].bgmRestored)
        {
            if (gBattleTypeFlags & BATTLE_TYPE_MULTI && gBattleTypeFlags & BATTLE_TYPE_LINK)
            {
                if (GetBattlerPosition(battler) == B_POSITION_OPPONENT_LEFT)
                    m4aMPlayContinue(&gMPlayInfo_BGM);
            }
            else
            {
                m4aMPlayVolumeControl(&gMPlayInfo_BGM, TRACKS_ALL, 0x100);
            }
        }
        gBattleSpritesDataPtr->healthBoxesData[battler].bgmRestored = TRUE;
        bgmRestored = TRUE;
    }

    if (!twoMons || (twoMons && gBattleTypeFlags & BATTLE_TYPE_MULTI && !BATTLE_TWO_VS_ONE_OPPONENT))
    {
        if (gSprites[gBattleControllerData[battler]].callback == SpriteCallbackDummy)
        {
            TrySetBattlerShadowSpriteCallback(battler);
            if (gSprites[gBattlerSpriteIds[battler]].callback == SpriteCallbackDummy)
            {
                battlerAnimsDone = TRUE;
            }
        }
    }
    else
    {
        if (gSprites[gBattleControllerData[battler]].callback == SpriteCallbackDummy
            && gSprites[gBattleControllerData[BATTLE_PARTNER(battler)]].callback == SpriteCallbackDummy)
        {
            TrySetBattlerShadowSpriteCallback(battler);
            TrySetBattlerShadowSpriteCallback(BATTLE_PARTNER(battler));
            if (gSprites[gBattlerSpriteIds[battler]].callback == SpriteCallbackDummy
                && gSprites[gBattlerSpriteIds[BATTLE_PARTNER(battler)]].callback == SpriteCallbackDummy)
            {
                battlerAnimsDone = TRUE;
            }
        }
    }

    if (bgmRestored && battlerAnimsDone)
    {
        if (twoMons && (!(gBattleTypeFlags & BATTLE_TYPE_MULTI) || BATTLE_TWO_VS_ONE_OPPONENT))
            DestroySprite(&gSprites[gBattleControllerData[BATTLE_PARTNER(battler)]]);

        DestroySprite(&gSprites[gBattleControllerData[battler]]);
        gBattleSpritesDataPtr->animationData->introAnimActive = FALSE;
        gBattleSpritesDataPtr->healthBoxesData[battler].bgmRestored = FALSE;
        gBattleSpritesDataPtr->healthBoxesData[battler].healthboxSlideInStarted = FALSE;

        gBattlerControllerFuncs[battler] = Intro_WaitForShinyAnimAndHealthbox;
    }
}

void OpponentBufferExecCompleted(enum BattlerId battler)
{
    gBattlerControllerFuncs[battler] = OpponentBufferRunCommand;
    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
    {
        u8 playerId = GetMultiplayerId();

        PrepareBufferDataTransferLink(battler, B_COMM_CONTROLLER_IS_DONE, 4, &playerId);
        gBattleResources->bufferA[battler][0] = CONTROLLER_TERMINATOR_NOP;
    }
    else
    {
        MarkBattleControllerIdleOnLocal(battler);
    }
}

static u32 OpponentGetTrainerPicId(enum BattlerId battlerId)
{
    enum TrainerPicID trainerPicId;

    if (gBattleTypeFlags & BATTLE_TYPE_SECRET_BASE)
    {
        trainerPicId = GetSecretBaseTrainerPicIndex();
    }
    else if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_FRONTIER_BRAIN)
    {
        trainerPicId = GetFrontierBrainTrainerPicIndex();
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_TRAINER_TOWER && gMapHeader.regionMapSectionId == MAPSEC_TRAINER_TOWER_2)
    {
        trainerPicId = GetTrainerTowerTrainerFrontSpriteId();
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_TRAINER_HILL)
    {
        if (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS)
        {
            if (battlerId == 1)
                trainerPicId = GetTrainerHillTrainerFrontSpriteId(TRAINER_BATTLE_PARAM.opponentA);
            else
                trainerPicId = GetTrainerHillTrainerFrontSpriteId(TRAINER_BATTLE_PARAM.opponentB);
        }
        else
        {
            trainerPicId = GetTrainerHillTrainerFrontSpriteId(TRAINER_BATTLE_PARAM.opponentA);
        }
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_FRONTIER)
    {
        if (gBattleTypeFlags & (BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_TOWER_LINK_MULTI))
        {
            if (battlerId == 1)
                trainerPicId = GetFrontierTrainerFrontSpriteId(TRAINER_BATTLE_PARAM.opponentA);
            else
                trainerPicId = GetFrontierTrainerFrontSpriteId(TRAINER_BATTLE_PARAM.opponentB);
        }
        else
        {
            trainerPicId = GetFrontierTrainerFrontSpriteId(TRAINER_BATTLE_PARAM.opponentA);
        }
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_EREADER_TRAINER)
    {
        trainerPicId = GetEreaderTrainerFrontSpriteId();
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS)
    {
        if (battlerId != 1)
            trainerPicId = GetTrainerPicFromId(TRAINER_BATTLE_PARAM.opponentB);
        else
            trainerPicId = GetTrainerPicFromId(TRAINER_BATTLE_PARAM.opponentA);
    }
    else
    {
        trainerPicId = GetTrainerPicFromId(TRAINER_BATTLE_PARAM.opponentA);
    }

    return trainerPicId;
}

static void OpponentHandleDrawTrainerPic(enum BattlerId battler)
{
    s16 xPos;
    enum TrainerPicID trainerPicId;

    // Sets Multibattle test opponent sprites to not be Hiker
    if (IsMultibattleTest())
    {
        if (GetBattlerPosition(battler) == B_POSITION_OPPONENT_LEFT)
        {
            trainerPicId = TRAINER_PIC_FRONT_LEAF;
            if (!(gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS))
                xPos = 176;
            else
                xPos = 200;
        }
        else
        {
            trainerPicId = TRAINER_PIC_FRONT_RED;
            xPos = 152;
        }
    }
    else
    {
        trainerPicId = OpponentGetTrainerPicId(battler);

        if (gBattleTypeFlags & (BATTLE_TYPE_MULTI | BATTLE_TYPE_TWO_OPPONENTS) && !BATTLE_TWO_VS_ONE_OPPONENT)
        {
            if ((GetBattlerPosition(battler) & BIT_FLANK) != 0) // second mon
                xPos = 152;
           else // first mon
                xPos = 200;
        }
        else
        {
            xPos = 176;
        }
    }

    BtlController_HandleDrawTrainerPic(battler, trainerPicId, TRUE, xPos, 40, -1);
}

void OpponentHandleTrainerSlide(enum BattlerId battler)
{
    enum TrainerPicID trainerPicId = OpponentGetTrainerPicId(battler);
    BtlController_HandleTrainerSlide(battler, trainerPicId);
}

static void OpponentHandleTrainerSlideBack(enum BattlerId battler)
{
    BtlController_HandleTrainerSlideBack(battler, 35, FALSE);
}

void TcgOpponent_EngineActionConsumed(void)
{
    TcgOpponent_LogState(16);
    sTcgOpponentActionSubmitted = FALSE;
}

void TcgOpponent_CancelPendingTasks(void)
{
    for (u8 t = 0; t < NUM_TASKS; t++)
    {
        if (gTasks[t].isActive
         && (gTasks[t].func == Task_TcgOpponentTurn
          || gTasks[t].func == Task_TcgOpponentFieldAction
          || gTasks[t].func == Task_OpponentTrainerCard
          || gTasks[t].func == Task_TcgOpponentMonitor))
            DestroyTask(t);
    }
    sTcgOpponentTurnTaskId = TASK_NONE;
    sTcgOpponentMonitorTaskId = TASK_NONE;
    sTcgOpponentActionFinished = FALSE;
    sTcgOpponentActionSubmitted = FALSE;
    sTcgOpponentRevealIntroSlide = FALSE;
    sTcgOpponentSupervisorSignature = 0;
    sTcgOpponentNoProgressFrames = 0;
}

static void TcgOpponent_JoinAndFinish(enum BattlerId battler)
{
    TcgOpponent_LogState(15);
    // Join every owner before returning to the intro: the step task may have
    // died, an animation may still hold gAnimScriptActive, and the engine may
    // still have a controller command marked. None of them may survive this
    // boundary or the Basic prompt never becomes interactive.
    sTcgOpponentActionSubmitted = FALSE;
    sTcgOpponentActionFinished = FALSE;
    sTcgOpponentRevealActive = FALSE;
    sTcgOpponentRevealIntroSlide = FALSE;
    TcgMessage_Reset();
    TcgAnim_Reset();
    gAnimScriptActive = FALSE;
    gDoingBattleAnim = FALSE;

    if (gBattleSpritesDataPtr != NULL)
    {
        gBattleSpritesDataPtr->animationData->introAnimActive = FALSE;
        for (u8 b = 0; b < gBattlersCount; b++)
        {
            gBattleSpritesDataPtr->healthBoxesData[b].ballAnimActive = FALSE;
            gBattleSpritesDataPtr->healthBoxesData[b].animFromTableActive = FALSE;
            gBattleSpritesDataPtr->healthBoxesData[b].specialAnimActive = FALSE;
        }
    }

    gBattleControllerExecFlags = 0;
    if (battler < gBattlersCount)
        gBattlerControllerFuncs[battler] = OpponentBufferRunCommand;
    TcgPlayer_ResumeController(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT));
    TcgTurn_End();
}

static void TcgOpponent_FinishOpeningTurn(enum BattlerId battler)
{
    TCG_LOG("[TCG-BOOT] finish-opening-turn active=%d done=%d pIdx=%d oIdx=%d",
            gTcgBattleState.activeMonPlaced, gTcgBattleState.opponentOpeningTurnDone,
            gBattlerPartyIndexes[0], gBattlerPartyIndexes[1]);
    TcgOpponent_LogState(14);
    if (!gTcgBattleState.opponentOpeningTurnActive)
        return;

    gTcgBattleState.opponentOpeningTurnActive = FALSE;
    gTcgBattleState.opponentOpeningTurnDone = TRUE;
    TcgOpponent_JoinAndFinish(battler);

    if (!gTcgBattleState.activeMonPlaced)
    {
        // Do not reload the whole BG0 textbox here. mGBA H3.15 proved that
        // this reload is the rival-first black row: it rewrites the BG0
        // character/tilemap data, including B_WIN_MSG's VRAM tiles, and the
        // prompt's CopyWindowToVram() lands one frame later. The per-animation
        // TcgAnim_ChangesBackground() path already restores any background an
        // opening Trainer animation actually changed.
        gTcgBattleState.phase = TCG_PHASE_INTRO;
        UpdateTcgBenchHealthboxes();
    }
}

void TcgOpponent_StartOpeningTurn(enum BattlerId battler)
{
    u8 task;

    TCG_LOG("[TCG-BOOT] start-opening-turn battler=%d active=%d done=%d pIdx=%d oIdx=%d",
            battler, gTcgBattleState.activeMonPlaced, gTcgBattleState.opponentOpeningTurnDone,
            gBattlerPartyIndexes[0], gBattlerPartyIndexes[1]);
    if (gTcgBattleState.opponentOpeningTurnDone
     || gTcgBattleState.opponentOpeningTurnActive)
        return;

    gTcgBattleState.opponentOpeningTurnActive = TRUE;
    gTcgBattleState.opponentOpeningTurnDone = FALSE;
    gTcgBattleState.opponentActiveRevealed = TRUE;
    TcgOpponent_LogState(13);

    // The intro has already sent out the rival Active. Enable the battle
    // presentation (bench UI/animations) while the AI plays its first turn.
    gTcgBattleState.phase = TCG_PHASE_BATTLE;
    TcgTurn_SetBusy(TRUE);
    sTcgOpponentActionFinished = FALSE;
    sTcgOpponentActionSubmitted = FALSE;
    sTcgOpponentForcePass = FALSE;
    // The vanilla intro send-out text already announced the rival Active for
    // this opening turn (the shared string carries the H3.72 wording).
    gTcgBattleState.opponentSentOutAnnounced = TRUE;
    // H3.76/H3.77: the rival's opening send-out must also retire the player's
    // vanilla party-ball tray, because the player has not sent out an Active
    // yet. Both hide tasks then let TcgBench_IsVisible expose the Bench.
    BtlController_HideAllPartyStatusSummaries();
    gBattlerControllerFuncs[battler] = BattleControllerDummy;

    task = CreateTask(Task_TcgOpponentTurn, 1);
    if (task >= NUM_TASKS || !gTasks[task].isActive || gTasks[task].func != Task_TcgOpponentTurn)
    {
        gTcgBattleState.opponentOpeningTurnActive = FALSE;
        gTcgBattleState.opponentOpeningTurnDone = TRUE;
        gBattlerControllerFuncs[battler] = OpponentBufferRunCommand;
        TcgTurn_SetBusy(FALSE);
        TcgOpponent_EngineActionConsumed();
        if (!gTcgBattleState.activeMonPlaced)
            gTcgBattleState.phase = TCG_PHASE_INTRO;
        UpdateTcgBenchHealthboxes();
        return;
    }

    sTcgOpponentTurnTaskId = task;
    gTasks[task].data[0] = battler;
    gTasks[task].data[1] = 0;
    gTasks[task].data[2] = STEP_DRAW;
    gTasks[task].data[6] = 0;
    gTasks[task].data[7] = 0;
    gTasks[task].data[8] = 0xFF;
    gTasks[task].data[9] = 0xFF;
    gTasks[task].data[10] = 0;
    // The opening turn defers its sent-out line and banner to the task so the
    // intro frame never queues TCG messages itself.
    gTasks[task].data[11] = 0;
    // Arm after the driver exists so the monitor can never take the last task
    // slot and prevent the turn from starting.
    TcgOpponent_ArmMonitor(battler);
}

bool32 TcgOpponent_OpeningTurnDone(void)
{
    return gTcgBattleState.opponentOpeningTurnDone;
}

static void OpponentSkipTcgTurn(enum BattlerId battler)
{
    if (gTcgBattleState.opponentOpeningTurnActive)
    {
        TcgOpponent_FinishOpeningTurn(battler);
        return;
    }

    if (sTcgOpponentActionSubmitted
     && (gBattleControllerExecFlags & (1u << battler)))
        return;
    sTcgOpponentActionSubmitted = TRUE;
    TcgTurn_SetBusy(FALSE);
    TCG_LOG("[TCG-OPP] submit pass b=%d", battler);
    // A Trainer animation or target task may have left the player controller
    // on BattleControllerDummy. Restore it before the engine moves to the
    // player's next action, otherwise a valid pass still looks like a freeze.
    TcgPlayer_ResumeController(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT));
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_NOTHING_FAINTED, 0);
    BtlController_Complete(battler);
}

static struct Pokemon *OpponentParty(void)
{
    return gParties[B_TRAINER_OPPONENT_A];
}

static u8 TcgOpponent_ChooseRandomAffordableAttack(void)
{
    struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];
    const struct TcgCardInfo *info = GetTcgCardInfo(GetMonCardId(mon));
    u8 candidates[MAX_MON_MOVES];
    u8 count = 0;

    if (info == NULL)
        return 0xFF;
    for (u8 moveSlot = 0; moveSlot < MAX_MON_MOVES; moveSlot++)
    {
        const struct TcgAttackCost *cost = GetTcgMoveCost(info, moveSlot);

        if (cost == NULL
         || !TcgMove_CanUse(B_SIDE_OPPONENT, info, moveSlot)
         || !HasEnoughEnergyForAttack(B_SIDE_OPPONENT, 0, cost))
            continue;
        candidates[count++] = moveSlot;
    }
    if (count == 0)
        return 0xFF;
    return candidates[Random() % count];
}

static void Task_OpponentTrainerCard(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 cardId = data[3];
    u8 line[64];

    if (gTcgBattleState.currentTurnSide != B_SIDE_OPPONENT)
    {
        // The card left the rival's hand before this task started. If the
        // turn ended before state 2 executed the effect, return it so the
        // 20-card invariant survives the cancelled task.
        if (data[0] < 2 && cardId != 0)
        {
            if (!TcgOpponentHandAdd(cardId))
                RecordDiscardedCard(B_SIDE_OPPONENT, cardId);
        }
        DestroyTask(taskId);
        return;
    }

    if (data[11] != data[0])
    {
        data[11] = data[0];
        data[10] = 0;
        TCG_LOG(
            "[TCG-ACT] trainer-state card=%d state=%d", cardId, data[0]);
        TcgOpponent_LogState(32);
    }
    else if (++data[10] >= 60)
    {
        data[10] = 0;
        TcgOpponent_LogState(33);
    }

    switch (data[0])
    {
    case 0:
        {
            TcgMessage_BuildOpponentPlay(cardId, line);
            gBattle_BG0_X = 0;
            gBattle_BG0_Y = 0;
            TcgMessage_ShowWait(B_WIN_MSG, line);
            data[0]++;
        }
        break;
    case 1:
        if (TcgMessage_IsBusy())
        {
            if (TcgMessage_IsWaitingForInput())
            {
                data[6] = 0;
                return;
            }
            // Slow text speeds can spend several hundred frames printing a
            // single line. Active printing is progress, not a stalled owner.
            if (TcgMessage_IsPrinting(B_WIN_MSG))
            {
                data[6] = 0;
                return;
            }
            if (data[6] == TCG_OPPONENT_HANG_FRAMES)
            {
                TCG_LOG(
                    "[TCG-HANG] trainer-announce card=%d finished=%d submitted=%d msg=%d anim=%d exec=%08X main=%08X script=%08X",
                    cardId, sTcgOpponentActionFinished, sTcgOpponentActionSubmitted,
                    TcgMessage_IsBusyRaw(), TcgTableAnimationActive(0),
                    gBattleControllerExecFlags,
                    (u32)gBattleMainFunc, (u32)gBattlescriptCurrInstr);
            }
            if (++data[6] > TCG_OPPONENT_STEP_WAIT_FRAMES)
            {
                TCG_LOG(
                    "[TCG-HANG] trainer-announce-timeout card=%d", cardId);
                TcgMessage_Reset();
                data[6] = 0;
            }
            else
            {
                return;
            }
        }
        data[6] = 0;
        {
            u8 animTarget = Tcg_TrainerAnimationTarget(cardId, B_BATTLER_1, 0xFF);

            data[5] = animTarget;
            if (gTcgBattleState.opponentOpeningTurnActive)
            {
                // The player has no Active sprite yet during the rival's opening
                // turn. Skip the table animation that would target battler 0.
                data[0] = 2;
                break;
            }
            if (animTarget == 0xFF)
            {
                // Bench-only feedback; no Active animation.
                data[0] = 2;
                break;
            }
            gBattlerControllerFuncs[0] = BattleControllerDummy;
            TcgAnim_StartTablePair(B_BATTLER_1, animTarget,
                                       TcgTrainerRules_GetAnimation(cardId));
            data[4] = 0;
            data[0] = 5;
        }
        break;
    case 5:
        if (!TcgTableAnimationActive(0) || ++data[4] > 600)
        {
            u16 animId = TcgTrainerRules_GetAnimation(cardId);

            if (data[4] > 600)
                TcgAnim_AbortAndReset();
            TcgAnim_RestoreBattleLayerForAnimation(animId);
            TcgBattlerVisual_Settle(B_SIDE_PLAYER);
            TcgBattlerVisual_Settle(B_SIDE_OPPONENT);
            TcgMessage_PrepareWindow(B_WIN_MSG);
            gBattlerControllerFuncs[0] = Tcg_PlayerBufferRunCommand;
            data[0] = 2;
        }
        break;
    case 2:
        {
            bool8 success = TcgTrainerRules_ExecuteOpponent(cardId);
            TcgClampHandState();
            TcgSanitizeBattleSpecies();
            TcgHandleDirectFaints();
            TcgField_RefreshVisuals();

            if (data[5] == B_BATTLER_1)
            {
                if (!ChallengeMenu_IsAutoBattleActive())
                    DoBounceEffect(B_BATTLER_1, BOUNCE_MON, 7, 1);
            }
            else if (data[5] == B_BATTLER_0)
            {
                if (!ChallengeMenu_IsAutoBattleActive())
                    DoBounceEffect(B_BATTLER_0, BOUNCE_MON, 7, 1);
            }
            else
            {
                u8 targetType = TcgTrainerRules_TargetType(cardId);
                u8 benchSide = (targetType == TCG_TRAINER_TARGET_OPP_ANY
                             || targetType == TCG_TRAINER_TARGET_OPP_BENCH
                             || targetType == TCG_TRAINER_TARGET_OPP_ACTIVE)
                    ? B_SIDE_PLAYER : B_SIDE_OPPONENT;

                TcgBench_PlaySlotFeedback(benchSide, 0xFF);
            }

            if (success)
            {
                PlaySE(SE_USE_ITEM);
                TcgMessage_BuildOpponentTrainerResult(cardId, line);
            }
            else
            {
                PlaySE(SE_FAILURE);
                if (!TcgTrainerRules_ShouldConsume(cardId, FALSE))
                {
                    if (!TcgOpponentHandAdd(cardId))
                        RecordDiscardedCard(B_SIDE_OPPONENT, cardId);
                }
                StringCopy(line, TCG_TEXT_NO_EFFECT);
            }
            TcgUi_ShowMessageEx(B_WIN_MSG, line, 90);
            data[0]++;
        }
        break;
    case 3:
        if (TcgMessage_IsBusy())
        {
            if (TcgMessage_IsWaitingForInput())
            {
                data[6] = 0;
                return;
            }
            if (TcgMessage_IsPrinting(B_WIN_MSG))
            {
                data[6] = 0;
                return;
            }
            if (data[6] == TCG_OPPONENT_HANG_FRAMES)
            {
                TCG_LOG(
                    "[TCG-HANG] trainer-msg card=%d finished=%d submitted=%d msg=%d anim=%d exec=%08X main=%08X script=%08X",
                    cardId, sTcgOpponentActionFinished, sTcgOpponentActionSubmitted,
                    TcgMessage_IsBusyRaw(), TcgTableAnimationActive(0),
                    gBattleControllerExecFlags,
                    (u32)gBattleMainFunc, (u32)gBattlescriptCurrInstr);
            }
            if (++data[6] > TCG_OPPONENT_STEP_WAIT_FRAMES)
            {
                TcgMessage_Reset();
                TcgAnim_Reset();
                sTcgOpponentActionSubmitted = FALSE;
                data[6] = 0;
            }
            else
            {
                return;
            }
        }
        data[6] = 0;
        // The linear turn driver owns the next step and the engine handshake.
        // Computer Error ends the turn without an attack.
        if (cardId == CARD_COMPUTER_ERROR)
            sTcgOpponentForcePass = TRUE;
        sTcgOpponentActionFinished = TRUE;
        TCG_LOG(
            "[TCG-MSG] trainer-result-done card=%d finished=%d msg=%d",
            cardId, sTcgOpponentActionFinished, TcgMessage_IsBusyRaw());
        DestroyTask(taskId);
        break;
    }
}

enum OpponentFieldAction
{
    OPP_FIELD_PLAY_BASIC,
    OPP_FIELD_EVOLVE,
    OPP_FIELD_ATTACH_ENERGY,
    OPP_FIELD_RETREAT,
    OPP_FIELD_POWER,
};

static void TcgOpponent_BeginActiveReveal(enum BattlerId battler)
{
    u8 trainerId = gBattleStruct->trainerSlideSpriteIds[battler];

    // The actual send-out starts here; from this point restoring sprites or
    // healthboxes during the reveal animation is allowed to show this side.
    gTcgBattleState.opponentActiveRevealed = TRUE;
    gBattleResources->bufferA[battler][1] = gBattlerPartyIndexes[battler];

    // Reuse the exact intro send-out: slide the rival Trainer, throw the Ball
    // and let the normal callback create the Active. Hiding the Trainer and
    // calling StartSendOutAnim directly made it vanish with no slide.
    if (trainerId < MAX_SPRITES && gSprites[trainerId].inUse)
    {
        gSprites[trainerId].invisible = FALSE;
        if (gBattlerSpriteIds[battler] == trainerId)
            gBattlerSpriteIds[battler] = MAX_SPRITES;
        sTcgOpponentRevealActive = TRUE;
        // Intro_TryShinyAnimShowHealthbox already calls
        // StartHealthboxSlideIn(); remember that so FinishActiveReveal does
        // not start a second overlapping slide-in.
        sTcgOpponentRevealIntroSlide = TRUE;
        BtlController_HandleIntroTrainerBallThrow(battler, 0, NULL, 0,
                                                  Intro_TryShinyAnimShowHealthbox);
        return;
    }

    sTcgOpponentRevealActive = FALSE;
    sTcgOpponentRevealIntroSlide = FALSE;
    StartSendOutAnim(battler, FALSE, FALSE, FALSE);
}

static void TcgOpponent_FinishActiveReveal(enum BattlerId battler)
{
    gTcgBattleState.opponentActiveRevealed = TRUE;
    if (gHealthboxSpriteIds[battler] < MAX_SPRITES
     && gSprites[gHealthboxSpriteIds[battler]].inUse)
    {
        UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_ALL);
        if (!sTcgOpponentRevealIntroSlide)
            StartHealthboxSlideIn(battler);
        SetHealthboxSpriteVisible(gHealthboxSpriteIds[battler]);
        TrySetBattlerShadowSpriteCallback(battler);
    }
    sTcgOpponentRevealIntroSlide = FALSE;

    if (gBattleSpritesDataPtr != NULL)
        gBattleSpritesDataPtr->healthBoxesData[battler].ballAnimActive = FALSE;

    gTcgBattleState.opponentActiveRevealed = TRUE;
}

static void OpponentRemoveHandCard(u16 cardId)
{
    for (u8 i = 0; i < gTcgBattleState.opponentHandCount; i++)
    {
        if (gTcgBattleState.opponentHand[i] == cardId)
        {
            for (u8 j = i; j + 1 < gTcgBattleState.opponentHandCount; j++)
                gTcgBattleState.opponentHand[j] = gTcgBattleState.opponentHand[j + 1];
            gTcgBattleState.opponentHand[--gTcgBattleState.opponentHandCount] = 0;
            return;
        }
    }
}

static void Task_TcgOpponentFieldAction(u8 taskId)
{
    if (gTcgBattleState.currentTurnSide != B_SIDE_OPPONENT)
    {
        DestroyTask(taskId);
        return;
    }
    s16 *data = gTasks[taskId].data;
    enum BattlerId battler = data[2];
    u8 action = data[1];
    u16 cardId = data[3];
    u8 slot = data[4];
    u8 line[64];
    u8 line2[64];

    if (data[11] != data[0])
    {
        data[11] = data[0];
        data[10] = 0;
        TCG_LOG("[TCG-ACT] field-state action=%d state=%d card=%d slot=%d",
            action, data[0], cardId, slot);
        TcgOpponent_LogState(30);
    }
    else if (++data[10] >= 60)
    {
        data[10] = 0;
        TcgOpponent_LogState(31);
    }

    // Let any previous queued message (for example a Trainer result) finish
    // before executing and printing this field action; otherwise the field
    // message is immediately overwritten by the older queue entry. Attachment
    // has its own bounded wait below and must not be blocked by a lost message
    // owner.
    if (TcgMessage_IsBusy()
     && !(action == OPP_FIELD_ATTACH_ENERGY && data[0] != 0))
    {
        if (TcgMessage_IsWaitingForInput())
        {
            data[6] = 0;
            return;
        }
        if (TcgMessage_IsPrinting(B_WIN_MSG))
        {
            data[6] = 0;
            return;
        }
        if (++data[6] > 300)
        {
            TcgMessage_Reset();
            data[6] = 0;
        }
        else
        {
            return;
        }
    }
    data[6] = 0;

    switch (data[0])
    {
    case 0:
        {
            bool8 success = FALSE;
            const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

            switch (action)
            {
            case OPP_FIELD_PLAY_BASIC:
                success = TcgField_PlayBasic(B_SIDE_OPPONENT, cardId, slot);
                if (success)
                {
                    OpponentRemoveHandCard(cardId);
                    gTcgBattleState.opponentBasicsPlayedThisTurn++;
                    if (slot > 0)
                        PlaySE(SE_BALL_THROW);
                }
                break;
            case OPP_FIELD_EVOLVE:
                success = TcgField_Evolve(B_SIDE_OPPONENT, slot, cardId);
                if (success)
                    OpponentRemoveHandCard(cardId);
                break;
            case OPP_FIELD_ATTACH_ENERGY:
                AttachTurnEnergyToSlot(B_SIDE_OPPONENT, slot);
                TcgEnergy_PlayAttachAnimation(B_SIDE_OPPONENT, slot,
                    gTcgBattleState.lastAttachedEnergyType[B_SIDE_OPPONENT]);
                success = TRUE;
                break;
            case OPP_FIELD_RETREAT:
                {
                    u8 cost = GetTcgRetreatCost(B_SIDE_OPPONENT);
                    if (CanSideRetreatThisTurn(B_SIDE_OPPONENT)
                     && gTcgBattleState.slotEnergyCount[B_SIDE_OPPONENT][0] >= cost)
                    {
                        DiscardEnergyFromSlot(B_SIDE_OPPONENT, 0, cost);
                        // H3.83: same two-half retreat as the player. The swap
                        // runs on hold after the return-to-ball half; the
                        // sent-out line releases the incoming sprite/healthbox.
                        TcgBattlerVisual_HoldSwitchAfterReturn(B_SIDE_OPPONENT);
                        if (TcgForceSwitchSide(B_SIDE_OPPONENT, slot))
                        {
                            gTcgBattleState.retreatedThisTurn = TRUE;
                            TcgHandleManualRetreatTriggers(B_SIDE_OPPONENT, slot);
                            success = TRUE;
                        }
                        else
                        {
                            TcgBattlerVisual_ReleaseSwitch(B_SIDE_OPPONENT);
                        }
                    }
                }
                break;
            case OPP_FIELD_POWER:
                data[12] = 0;
                if (!gTcgBattleState.opponentOpeningTurnActive)
                {
                    if (slot == 0)
                    {
                        gBattlerControllerFuncs[0] = BattleControllerDummy;
                        TcgAnim_StartTablePair(B_BATTLER_1, B_BATTLER_1,
                                                   TcgPowerAnimation(info ? TcgChallenges_GetCardPowerId(info) : 0));
                        data[12] = 1;
                    }
                    else
                    {
                        TcgBench_PlaySlotFeedback(B_SIDE_OPPONENT, slot);
                    }
                }
                data[0] = 6;
                break;
            }

            if (action == OPP_FIELD_POWER)
                break;

            if (success)
            {
                switch (action)
                {
                case OPP_FIELD_PLAY_BASIC:
                    if (slot > 0)
                        TcgMessage_BuildOpponentPlace(cardId, line);
                    else
                        TcgMessage_BuildOpponentPlay(cardId, line);
                    break;
                case OPP_FIELD_EVOLVE:
                    TcgMessage_BuildOpponentEvolve(slot, line);
                    break;
                case OPP_FIELD_ATTACH_ENERGY:
                    {
                        u8 *ptr = line;
                        TcgMessage_GetSideName(B_SIDE_OPPONENT, line);
                        ptr = line + StringLength(line);
                        StringCopy(ptr, COMPOUND_STRING(" attached\nan Energy card!"));
                    }
                    break;
                case OPP_FIELD_RETREAT:
                    TcgMessage_BuildOpponentRetreat(slot, line, line2);
                    break;
                }
                if (action == OPP_FIELD_RETREAT)
                {
                    // H3.83: show only the withdrawal half first. State 7
                    // releases the hold and prints "sent out <new>!".
                    StringCopy(sTcgOpponentRetreatSentOut, line2);
                    TcgUi_ShowMessageEx(B_WIN_MSG, line, 60);
                    data[5] = 1;
                    data[0] = 7;
                }
                else
                {
                    if (action == OPP_FIELD_ATTACH_ENERGY)
                    {
                        gBattle_BG0_X = 0;
                        gBattle_BG0_Y = 0;
                        TcgMessage_ShowWait(B_WIN_MSG, line);
                    }
                    else
                    {
                        TcgUi_ShowMessage(B_WIN_MSG, line);
                    }
                    data[5] = 1;
                    data[0] = 1;
                }
            }
            else
            {
                data[5] = 0;
                data[0] = 2;
            }
        }
        break;
    case 6:
        if (TcgTableAnimationActive(0))
        {
            if (++data[7] < 600)
                return;
            TcgAnim_AbortAndReset();
            data[7] = 0;
        }
        {
            const struct TcgCardInfo *powerInfo = GetTcgCardInfo(cardId);
            bool8 powerSuccess;

            if (data[12] != 0)
                TcgAnim_RestoreBattleLayerForAnimation(
                    TcgPowerAnimation(powerInfo != NULL ? TcgChallenges_GetCardPowerId(powerInfo) : 0));
            gBattlerControllerFuncs[0] = Tcg_PlayerBufferRunCommand;
            TcgField_RefreshVisuals();

            // Announce before resolving so coin flips and results append after
            // the Power name in the message queue.
            {
                u8 *ptr = line;
                TcgMessage_GetSlotName(B_SIDE_OPPONENT, 0, line);
                ptr = line + StringLength(line);
                StringCopy(ptr, COMPOUND_STRING(" used\n"));
                if (powerInfo != NULL && TcgChallenges_GetCardPowerName(powerInfo) != NULL)
                    StringCopy(line + StringLength(line), TcgChallenges_GetCardPowerName(powerInfo));
                StringCopy(line + StringLength(line), COMPOUND_STRING("!"));
            }
            TcgUi_ShowMessage(B_WIN_MSG, line);

            powerSuccess = ExecutePokemonPower(cardId, slot, battler);

            if (powerSuccess)
            {
                TcgHandleDirectFaints();
                TcgField_RefreshVisuals();
                data[5] = 1;
                data[0] = 1;
            }
            else
            {
                data[5] = 0;
                data[0] = 2;
            }
        }
        break;
    case 7:
        // H3.83: the withdrawal line has finished. Release the second half of
        // the rival switch and show the sent-out line with the incoming
        // sprite, healthbox, HP and Energy already committed.
        if (TcgMessage_IsBusy())
            return;
        TcgBattlerVisual_ReleaseSwitch(B_SIDE_OPPONENT);
        TcgUi_ShowMessageEx(B_WIN_MSG, sTcgOpponentRetreatSentOut, 60);
        data[0] = 8;
        break;
    case 8:
        if (TcgMessage_IsBusy())
            return;
        data[0] = 1;
        break;
    case 1:
        if (action == OPP_FIELD_ATTACH_ENERGY)
        {
            // The announcement stays on screen until the next message
            // overwrites it; resetting drops only the message task state.
            if (TcgMessage_IsBusy())
                return;
            TcgMessage_Reset();
            data[0] = 2;
            break;
        }
        if (TcgMessage_IsBusy())
            return;
        data[0] = 2;
        break;
    case 2:
        // Never let the next AI step start while the previous themed
        // animation is still queued or owns the animation engine. Evolution
        // uses the TCG animation queue (TcgAnim_IsBusy), not only the table
        // task, so a queued Form Change must finish before the AI can submit
        // its attack.
        if (TcgTableAnimationActive(0) || TcgAnim_IsBusy() || !IsBattleAnimScriptIdle())
        {
            if (++data[9] < 600)
                return;
            TcgAnim_AbortAndReset();
            data[9] = 0;
        }
        TcgField_RefreshVisuals();
        sTcgOpponentActionFinished = TRUE;
        DestroyTask(taskId);
        break;
    }
}

static bool32 TcgOpponent_CanAttack(void);

static bool32 TcgOpponent_TryWildRoamerFlee(enum BattlerId battler)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG)
     || (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
     || !(gBattleTypeFlags & BATTLE_TYPE_ROAMER))
        return FALSE;

    // Roamers use the same vanilla flee conditions as OpponentHandleChooseMove
    // (Run Away, Smoke Ball, Shed Shell, Ghost free-escape, trapping moves and
    // abilities). Safari is excluded because Safari battles stay vanilla.
    if (!AI_RoamingCanFlee(battler, GetBattlerAtPosition(B_POSITION_PLAYER_LEFT)))
        return FALSE;

    sTcgOpponentActionSubmitted = TRUE;
    TcgTurn_SetBusy(FALSE);
    TCG_LOG("[TCG-OPP] submit wild roamer flee b=%d", battler);
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_RUN, 0);
    BtlController_Complete(battler);
    return TRUE;
}

static void TcgOpponent_SubmitAction(enum BattlerId battler)
{
    TcgOpponent_LogState(17);
    sTcgOpponentRevealActive = FALSE;
    if (gTcgBattleState.opponentOpeningTurnActive)
    {
        TcgOpponent_FinishOpeningTurn(battler);
        return;
    }

    // Never emit two actions for one turn if a previous submit path already
    // answered the engine and the engine still has the controller command
    // marked. If the bit is gone, the previous submit died before completion;
    // clear the stale handshake and submit now instead of deadlocking.
    if (sTcgOpponentActionSubmitted
     && (gBattleControllerExecFlags & (1u << battler)))
        return;
    sTcgOpponentActionSubmitted = FALSE;

    if (gBattleOutcome != 0 || sTcgOpponentForcePass)
    {
        sTcgOpponentForcePass = FALSE;
        OpponentSkipTcgTurn(battler);
        return;
    }

    if (TcgOpponent_TryWildRoamerFlee(battler))
        return;

    if (!TcgOpponent_CanAttack())
    {
        sTcgOpponentForcePass = FALSE;
        OpponentSkipTcgTurn(battler);
        return;
    }

    sTcgOpponentActionSubmitted = TRUE;
    TcgTurn_SetBusy(FALSE);
    TCG_LOG("[TCG-OPP] submit attack b=%d", battler);
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_MOVE, 0);
    BtlController_Complete(battler);
}

static bool8 TcgOpponent_ScheduleFieldAction(enum BattlerId battler, u8 action, u16 cardId, u8 slot)
{
    u8 task = CreateTask(Task_TcgOpponentFieldAction, 1);

    if (task >= NUM_TASKS || !gTasks[task].isActive || gTasks[task].func != Task_TcgOpponentFieldAction)
        return FALSE;
    gTasks[task].data[0] = 0;
    gTasks[task].data[1] = action;
    gTasks[task].data[2] = battler;
    gTasks[task].data[3] = cardId;
    gTasks[task].data[4] = slot;
    gTasks[task].data[6] = 0;
    gTasks[task].data[7] = 0;
    gTasks[task].data[8] = 0;
    gTasks[task].data[9] = 0;
    gTasks[task].data[10] = 0;
    gTasks[task].data[11] = 0xFF;
    return TRUE;
}

static bool32 TcgOpponent_CanAttack(void)
{
    enum BattlerId battler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
    bool8 canAttack = TcgAI_FindAttackSlot(B_SIDE_OPPONENT, NULL) != 0xFF;

    if (gTcgBattleState.phase != TCG_PHASE_BATTLE)
        canAttack = FALSE;
    if ((gBattleMons[battler].status1 | GetMonData(GetBattlerMon(battler), MON_DATA_STATUS))
        & (STATUS1_SLEEP | STATUS1_PARALYSIS))
        canAttack = FALSE;
    if (gBattleTurnCounter == 0 && !gTcgBattleState.firstTurnFirstPlayer)
        canAttack = FALSE;
    return canAttack;
}

static bool8 TcgOpponent_StartTrainerTask(enum BattlerId battler)
{
    s8 trainerIndex = TcgAI_FindTrainerCard(B_SIDE_OPPONENT);
    u16 cardId;
    u8 task;

    if (trainerIndex < 0)
        return FALSE;

    cardId = TcgAI_HandCard(B_SIDE_OPPONENT, trainerIndex);
    TcgAI_RemoveHandAt(B_SIDE_OPPONENT, trainerIndex);

    gBattlerControllerFuncs[battler] = BattleControllerDummy;
    task = CreateTask(Task_OpponentTrainerCard, 1);
    if (task >= NUM_TASKS || !gTasks[task].isActive || gTasks[task].func != Task_OpponentTrainerCard)
    {
        if (gTcgBattleState.opponentHandCount < 10)
            TcgOpponentHandAdd(cardId);
        return FALSE;
    }

    sTcgOpponentActionFinished = FALSE;
    gTasks[task].data[0] = 0;
    gTasks[task].data[1] = 0;
    gTasks[task].data[2] = battler;
    gTasks[task].data[3] = cardId;
    gTasks[task].data[6] = 0;
    gTasks[task].data[10] = 0;
    gTasks[task].data[11] = 0xFF;
    return TRUE;
}

static bool8 TcgOpponent_StartFieldStep(enum BattlerId battler, u8 action, u16 cardId, u8 slot)
{
    sTcgOpponentActionFinished = FALSE;
    return TcgOpponent_ScheduleFieldAction(battler, action, cardId, slot);
}

static void TcgOpponent_FinishTurnTask(u8 taskId)
{
    if (sTcgOpponentTurnTaskId == taskId)
        sTcgOpponentTurnTaskId = TASK_NONE;
    DestroyTask(taskId);
}

static void Task_TcgOpponentTurn(u8 taskId)
{
    if (gTcgBattleState.currentTurnSide != B_SIDE_OPPONENT)
    {
        TcgOpponent_CancelPendingTasks();
        return;
    }
    s16 *data = gTasks[taskId].data;
    enum BattlerId battler = data[0];
    u16 cardId;
    u8 slot;

    if (data[8] != data[1] || data[9] != data[2])
    {
        data[8] = data[1];
        data[9] = data[2];
        data[10] = 0;
        TCG_LOG("[TCG-AI] state=%d step=%d", data[1], data[2]);
        TcgOpponent_LogState(21);
    }
    else if (++data[10] >= 60)
    {
        data[10] = 0;
        TcgOpponent_LogState(22);
    }

    switch (data[1])
    {
    case 0:
        if (TcgMessage_IsBusy())
        {
            if (TcgMessage_IsWaitingForInput())
            {
                data[7] = 0;
                return;
            }
            if (TcgMessage_IsPrinting(B_WIN_MSG))
            {
                data[7] = 0;
                return;
            }
            if (++data[7] > 300)
            {
                TcgMessage_Reset();
                data[7] = 0;
            }
            else
            {
                return;
            }
        }
        data[7] = 0;
        if (!gTcgBattleState.opponentActiveRevealed)
        {
            TcgOpponent_BeginActiveReveal(battler);
            data[6] = 0;
            data[1] = 4;
            return;
        }
        // H3.72: announce the Active send-out once, then the turn banner, then
        // the draw. The intro's vanilla send-out text is suppressed for TCG so
        // this is the only copy of the line.
        if (!gTcgBattleState.opponentSentOutAnnounced)
        {
            gTcgBattleState.opponentSentOutAnnounced = TRUE;
            if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
            {
                u8 line[64];
                TcgMessage_BuildOpponentSentOut(line);
                TcgUi_ShowMessageEx(B_WIN_MSG, line, 70);
                return;
            }
        }
        if (data[11] == 0)
        {
            TcgTurn_ShowBanner(B_SIDE_OPPONENT);
            data[11] = 1;
            return;
        }
        TcgTurn_Begin(B_SIDE_OPPONENT);
        data[2] = STEP_DRAW;
        sTcgOpponentForcePass = FALSE;
        data[1] = 1;
        break;
    case 4:
        if (gBattleSpritesDataPtr != NULL
         && (gBattleSpritesDataPtr->animationData->introAnimActive
          || gBattleSpritesDataPtr->healthBoxesData[battler].ballAnimActive
          || (gBattlerSpriteIds[battler] < MAX_SPRITES
           && gSprites[gBattlerSpriteIds[battler]].callback != SpriteCallbackDummy))
         && ++data[6] < 600)
            return;
        TcgOpponent_FinishActiveReveal(battler);
        data[6] = 0;
        data[1] = 0;
        break;
    case 2:
        if (TcgMessage_IsWaitingForInput())
        {
            data[6] = 0;
            return;
        }
        if (sTcgOpponentActionFinished
         && !TcgMessage_IsBusy()
         && !TcgTableAnimationActive(0)
         && !TcgAnim_IsBusy()
         && IsBattleAnimScriptIdle())
        {
            sTcgOpponentActionFinished = FALSE;
            data[6] = 0;
            data[2]++;
            data[1] = 1;
            return;
        }
        if (data[6] == TCG_OPPONENT_HANG_FRAMES)
        {
            TCG_LOG(
                "[TCG-HANG] ai-step step=%d finished=%d submitted=%d msg=%d anim=%d exec=%08X main=%08X script=%08X",
                data[2], sTcgOpponentActionFinished, sTcgOpponentActionSubmitted,
                TcgMessage_IsBusyRaw(), TcgTableAnimationActive(0),
                gBattleControllerExecFlags,
                (u32)gBattleMainFunc, (u32)gBattlescriptCurrInstr);
        }
        if (++data[6] > TCG_OPPONENT_STEP_WAIT_FRAMES)
        {
            // A lost field-action task must not wake up later and set the
            // shared finished flag for a different step.
            for (u8 t = 0; t < NUM_TASKS; t++)
            {
                if (gTasks[t].isActive
                 && (gTasks[t].func == Task_TcgOpponentFieldAction
                  || gTasks[t].func == Task_OpponentTrainerCard))
                    DestroyTask(t);
            }
            TcgMessage_Reset();
            TcgAnim_Reset();
            sTcgOpponentActionFinished = FALSE;
            // If the lost task had already marked an action as submitted but
            // never completed the controller callback, every later SubmitAction
            // would return early. Clear the handshake so the turn can continue.
            sTcgOpponentActionSubmitted = FALSE;
            data[6] = 0;
            data[2]++;
            data[1] = 1;
        }
        return;
    case 1:
        if (TcgMessage_IsBusy())
        {
            if (TcgMessage_IsWaitingForInput())
            {
                data[7] = 0;
                return;
            }
            if (TcgMessage_IsPrinting(B_WIN_MSG))
            {
                data[7] = 0;
                return;
            }
            if (++data[7] > 300)
            {
                TcgMessage_Reset();
                data[7] = 0;
            }
            else
            {
                return;
            }
        }
        data[7] = 0;

        // A wild roamer flees as its action instead of starting its TCG
        // evolution/attachment/attack steps. The normal submission path still
        // checks this too so a lost step can never swallow the flee.
        if (data[2] == STEP_DRAW && TcgOpponent_TryWildRoamerFlee(battler))
        {
            TcgOpponent_FinishTurnTask(taskId);
            return;
        }

        if (gBattleOutcome != 0 || sTcgOpponentForcePass || data[2] >= STEP_COUNT)
        {
            TcgOpponent_SubmitAction(battler);
            TcgOpponent_FinishTurnTask(taskId);
            return;
        }

        switch (data[2])
        {
        case STEP_DRAW:
            data[2]++;
            // Announce the rival's Energy Zone roll after the draw line only
            // when a new Energy was actually generated this turn; an unattached
            // charge persists silently until it is used.
            if (gTcgBattleState.energyGeneratedThisTurn[B_SIDE_OPPONENT]
             && gTcgBattleState.lastGeneratedEnergyType[B_SIDE_OPPONENT] < NUM_ENERGY_TYPES)
            {
                u8 line[64];

                TcgMessage_BuildEnergyGenerated(B_SIDE_OPPONENT,
                    gTcgBattleState.lastGeneratedEnergyType[B_SIDE_OPPONENT], line);
                TcgBattleUi_RevealGeneratedEnergy(B_SIDE_OPPONENT);
                TcgUi_ShowMessageAuto(B_WIN_MSG, line);
                return;
            }
            break;
        case STEP_EVOLVE:
            if (TcgAI_FindEvolution(B_SIDE_OPPONENT, &cardId, &slot)
             && TcgOpponent_StartFieldStep(battler, OPP_FIELD_EVOLVE, cardId, slot))
            {
                data[6] = 0;
                data[1] = 2;
                return;
            }
            data[2]++;
            break;
        case STEP_BENCH:
            if (TcgAI_FindBasic(B_SIDE_OPPONENT, &cardId, &slot)
             && TcgOpponent_StartFieldStep(battler, OPP_FIELD_PLAY_BASIC, cardId, slot))
            {
                data[6] = 0;
                data[1] = 2;
                return;
            }
            data[2]++;
            break;
        case STEP_POWER:
            if (TcgAI_TryPower(B_SIDE_OPPONENT, &slot, &cardId)
             && TcgOpponent_StartFieldStep(battler, OPP_FIELD_POWER, cardId, slot))
            {
                data[6] = 0;
                data[1] = 2;
                return;
            }
            data[2]++;
            break;
        case STEP_TRAINERS_PRE:
            if (TcgOpponent_StartTrainerTask(battler))
            {
                data[6] = 0;
                data[1] = 2;
                return;
            }
            data[2]++;
            break;
        case STEP_ENERGY:
            if (gTcgBattleState.energyAvailable[B_SIDE_OPPONENT])
            {
                slot = TcgAI_ChooseEnergySlot(B_SIDE_OPPONENT);
                if (TcgOpponent_StartFieldStep(battler, OPP_FIELD_ATTACH_ENERGY, 0, slot))
                {
                    data[6] = 0;
                    data[1] = 2;
                    return;
                }
            }
            data[2]++;
            break;
        case STEP_RETREAT:
            {
                s8 retreatSlot = TcgAI_ChooseRetreatSlot(B_SIDE_OPPONENT);
                if (retreatSlot >= 0
                 && TcgOpponent_StartFieldStep(battler, OPP_FIELD_RETREAT, 0, retreatSlot))
                {
                    data[6] = 0;
                    data[1] = 2;
                    return;
                }
            }
            data[2]++;
            break;
        case STEP_TRAINERS_POST:
            if (TcgOpponent_StartTrainerTask(battler))
            {
                data[6] = 0;
                data[1] = 2;
                return;
            }
            data[2]++;
            break;
        case STEP_ATTACK_OR_END:
            TcgOpponent_SubmitAction(battler);
            TcgOpponent_FinishTurnTask(taskId);
            return;
        default:
            TcgOpponent_SubmitAction(battler);
            TcgOpponent_FinishTurnTask(taskId);
            return;
        }
        break;
    }
}

static u32 TcgOpponent_TurnSignature(void)
{
    u32 sig = 0x80000000;

    if (sTcgOpponentTurnTaskId < NUM_TASKS
     && gTasks[sTcgOpponentTurnTaskId].isActive
     && gTasks[sTcgOpponentTurnTaskId].func == Task_TcgOpponentTurn)
    {
        sig = ((u32)(u16)gTasks[sTcgOpponentTurnTaskId].data[1] << 8)
            | (u32)(u16)gTasks[sTcgOpponentTurnTaskId].data[2];
    }

    if (sTcgOpponentActionFinished)
        sig |= 0x01000000;
    if (sTcgOpponentActionSubmitted)
        sig |= 0x02000000;

    return sig;
}

static void TcgOpponent_ForceEndStalledTurn(enum BattlerId battler)
{
    TCG_LOG(
        "[TCG-HANG] supervisor-recover b=%d stalls=%d fin=%d sub=%d msg=%d anim=%d exec=%08X main=%08X script=%08X",
        battler, sTcgOpponentSupervisorStalls,
        sTcgOpponentActionFinished, sTcgOpponentActionSubmitted,
        TcgMessage_IsBusyRaw(), TcgTableAnimationActive(0),
        gBattleControllerExecFlags, (u32)gBattleMainFunc, (u32)gBattlescriptCurrInstr);
    TcgOpponent_LogState(42);

    for (u8 t = 0; t < NUM_TASKS; t++)
    {
        if (gTasks[t].isActive
         && (gTasks[t].func == Task_TcgOpponentTurn
          || gTasks[t].func == Task_TcgOpponentFieldAction
          || gTasks[t].func == Task_OpponentTrainerCard))
            DestroyTask(t);
    }

    sTcgOpponentTurnTaskId = TASK_NONE;
    sTcgOpponentActionFinished = FALSE;
    sTcgOpponentActionSubmitted = FALSE;
    TcgMessage_Reset();
    TcgAnim_Reset();
    gAnimScriptActive = FALSE;
    gDoingBattleAnim = FALSE;
    TcgPlayer_ResumeController(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT));

    sTcgOpponentSupervisorStalls++;
    if (gTcgBattleState.opponentOpeningTurnActive)
        TcgOpponent_FinishOpeningTurn(battler);
    else
        OpponentSkipTcgTurn(battler);

    sTcgOpponentNoProgressFrames = 0;
    sTcgOpponentSupervisorSignature = 0;
}

static void Task_TcgOpponentMonitor(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    enum BattlerId battler = data[0];
    u32 sig = TcgOpponent_TurnSignature();
    bool32 progressing;

    if (!TcgTurn_IsBusy() || gBattleOutcome != 0)
    {
        if (sTcgOpponentMonitorTaskId == taskId)
            sTcgOpponentMonitorTaskId = TASK_NONE;
        DestroyTask(taskId);
        return;
    }

    // Message and animation owners have their own bounded watches. While one
    // exists, the turn is still making progress; the monitor only counts frames
    // in which no owner and no driver transition exists at all.
    progressing = (sig != sTcgOpponentSupervisorSignature)
               || TcgMessage_IsBusyRaw()
               || TcgAnim_IsBusy()
               || TcgTableAnimationActive(0);

    if (progressing)
    {
        sTcgOpponentSupervisorSignature = sig;
        data[1] = 0;
        sTcgOpponentNoProgressFrames = 0;
        return;
    }

    data[1]++;
    sTcgOpponentNoProgressFrames = data[1];

    if (data[1] == TCG_OPPONENT_HANG_FRAMES)
    {
        TCG_LOG(
            "[TCG-HANG] monitor b=%d frames=%d fin=%d sub=%d msg=%d anim=%d exec=%08X main=%08X script=%08X",
            battler, data[1], sTcgOpponentActionFinished, sTcgOpponentActionSubmitted,
            TcgMessage_IsBusyRaw(), TcgTableAnimationActive(0),
            gBattleControllerExecFlags, (u32)gBattleMainFunc, (u32)gBattlescriptCurrInstr);
        TcgOpponent_LogState(41);
    }

    if (data[1] > TCG_OPPONENT_HANG_RECOVER_FRAMES)
    {
        TcgOpponent_ForceEndStalledTurn(battler);
        if (sTcgOpponentMonitorTaskId == taskId)
            sTcgOpponentMonitorTaskId = TASK_NONE;
        DestroyTask(taskId);
    }
}

static void TcgOpponent_ArmMonitor(enum BattlerId battler)
{
    u8 task;

    sTcgOpponentSupervisorSignature = 0;
    sTcgOpponentNoProgressFrames = 0;

    if (sTcgOpponentMonitorTaskId < NUM_TASKS
     && gTasks[sTcgOpponentMonitorTaskId].isActive
     && gTasks[sTcgOpponentMonitorTaskId].func == Task_TcgOpponentMonitor)
    {
        gTasks[sTcgOpponentMonitorTaskId].data[0] = battler;
        gTasks[sTcgOpponentMonitorTaskId].data[1] = 0;
        return;
    }

    task = CreateTask(Task_TcgOpponentMonitor, 1);
    if (task >= NUM_TASKS || !gTasks[task].isActive || gTasks[task].func != Task_TcgOpponentMonitor)
    {
        sTcgOpponentMonitorTaskId = TASK_NONE;
        return;
    }

    sTcgOpponentMonitorTaskId = task;
    gTasks[task].data[0] = battler;
    gTasks[task].data[1] = 0;
}

static void TcgOpponent_HandleChooseAction(enum BattlerId battler)
{
    u8 task;

    TcgOpponent_LogState(10);

    if (!TcgTurn_IsActiveSide(B_SIDE_OPPONENT))
    {
        OpponentSkipTcgTurn(battler);
        return;
    }

    if (TcgTurn_IsBusy())
    {
        // The linear task and its per-field/Trainer timeouts own the turn.
        // The progress-aware monitor owns recovery if every owner is lost.
        TcgOpponent_LogState(11);
        gBattlerControllerFuncs[battler] = TcgOpponent_HandleChooseAction;
        return;
    }

    TcgTurn_SetBusy(TRUE);
    sTcgOpponentActionFinished = FALSE;
    sTcgOpponentActionSubmitted = FALSE;
    sTcgOpponentForcePass = FALSE;
    // H3.72: if the rival Active is already on the field, the banner is queued
    // here as before. When it still has to be revealed, the task reveals it,
    // prints the sent-out line and then queues the banner.
    if (gTcgBattleState.opponentActiveRevealed)
        TcgTurn_ShowBanner(B_SIDE_OPPONENT);
    gBattlerControllerFuncs[battler] = BattleControllerDummy;
    task = CreateTask(Task_TcgOpponentTurn, 1);
    if (task >= NUM_TASKS || !gTasks[task].isActive || gTasks[task].func != Task_TcgOpponentTurn)
    {
        TcgMessage_Reset();
        TcgTurn_SetBusy(FALSE);
        OpponentSkipTcgTurn(battler);
        return;
    }
    sTcgOpponentTurnTaskId = task;
    gTasks[task].data[0] = battler;
    gTasks[task].data[1] = 0;
    gTasks[task].data[2] = STEP_DRAW;
    gTasks[task].data[6] = 0;
    gTasks[task].data[7] = 0;
    gTasks[task].data[8] = 0xFF;
    gTasks[task].data[9] = 0xFF;
    gTasks[task].data[10] = 0;
    gTasks[task].data[11] = gTcgBattleState.opponentActiveRevealed ? 1 : 0;
    // Arm after the driver exists so the monitor can never take the last task
    // slot and prevent the turn from starting.
    TcgOpponent_ArmMonitor(battler);
}

static void TcgOpponent_HandleChooseMove(enum BattlerId battler)
{
    u8 moveSlot;

    if (TcgOpponent_GetAiTier() == TCG_AI_BASIC)
        moveSlot = TcgOpponent_ChooseRandomAffordableAttack();
    else
        moveSlot = TcgAI_FindAttackSlot(B_SIDE_OPPONENT, NULL);

    // This command is only reached after FinishTurn() already committed to
    // B_ACTION_USE_MOVE. Answering with B_ACTION_NOTHING_FAINTED here would
    // desync the engine, so always return a valid move position.
    if (moveSlot == 0xFF)
    {
        for (u8 i = 0; i < MAX_MON_MOVES; i++)
        {
            if (gBattleMons[battler].moves[i] != MOVE_NONE)
            {
                moveSlot = i;
                break;
            }
        }
    }
    if (moveSlot == 0xFF)
        moveSlot = 0;

    enum BattlerId target = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, moveSlot | (target << 8));
    BtlController_Complete(battler);
}

static void OpponentHandleChooseAction(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        TcgOpponent_HandleChooseAction(battler);
        return;
    }

    AI_TrySwitchOrUseItem(battler);
    BtlController_Complete(battler);
}

static void OpponentHandleChooseMove(enum BattlerId battler)
{
    u32 chosenMoveIndex;
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);

    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        TcgOpponent_HandleChooseMove(battler);
        return;
    }

    if (gBattleTypeFlags & (BATTLE_TYPE_TRAINER | BATTLE_TYPE_FIRST_BATTLE | BATTLE_TYPE_SAFARI | BATTLE_TYPE_ROAMER)
     || IsWildMonSmart())
    {
        if (gBattleTypeFlags & BATTLE_TYPE_PALACE)
        {
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, ChooseMoveAndTargetInBattlePalace(battler));
        }
        else if (gAiBattleData->actionFlee)
        {
            gAiBattleData->actionFlee = FALSE;
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_RUN, 0);
        }
        else if (gAiBattleData->choiceWatch)
        {
            gAiBattleData->choiceWatch = FALSE;
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_SAFARI_WATCH_CAREFULLY, 0);
        }
        else
        {
            chosenMoveIndex = gAiBattleData->chosenMoveIndex[battler];
            gBattlerTarget = gAiBattleData->chosenTarget[battler];

            u32 chosenMove = moveInfo->moves[chosenMoveIndex];
            enum MoveTarget target = GetBattlerMoveTargetType(battler, chosenMove);

            if (target == TARGET_USER)
                gBattlerTarget = battler;

            if (target == TARGET_ALLY)
                gBattlerTarget = BATTLE_PARTNER(battler);

            if (target == TARGET_BOTH)
            {
                gBattlerTarget = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
                if (gAbsentBattlerFlags & (1u << gBattlerTarget))
                    gBattlerTarget = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
            }
            // If opponent can and should use a gimmick (considering trainer data), do it
            enum Gimmick usableGimmick = gBattleStruct->gimmick.usableGimmick[battler];
            if (usableGimmick != GIMMICK_NONE && IsAIUsingGimmick(battler) && !HasTrainerUsedGimmick(battler, usableGimmick))
            {
                gBattleStruct->gimmick.toActivate |= 1u << battler;
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, (chosenMoveIndex) | (RET_GIMMICK) | (gBattlerTarget << 8));
            }
            else
            {
                SetAIUsingGimmick(battler, NO_GIMMICK);
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, (chosenMoveIndex) | (gBattlerTarget << 8));
            }
        }
        BtlController_Complete(battler);
    }
    else // Wild pokemon - use random move
    {
        enum Move move;
        do
        {
            chosenMoveIndex = Random() & (MAX_MON_MOVES - 1);
            move = moveInfo->moves[chosenMoveIndex];
        } while (move == MOVE_NONE);

        enum MoveTarget moveTarget = GetBattlerMoveTargetType(battler, move);
        if (moveTarget == TARGET_USER || moveTarget == TARGET_USER_OR_ALLY)
        {
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, (chosenMoveIndex) | (battler << 8));
        }
        else if (moveTarget == TARGET_ALLY)
        {
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, (chosenMoveIndex) | (BATTLE_PARTNER(battler) << 8));
        }
        else if (IsDoubleBattle())
        {
            enum BattlerId targetBattler;
            do {
                enum BattlerPosition pos = RandomPercentage(RNG_WILD_MON_TARGET, 50) ? B_POSITION_PLAYER_LEFT : B_POSITION_PLAYER_RIGHT;
                targetBattler = GetBattlerAtPosition(pos);
            } while (!CanTargetBattler(battler, targetBattler, move));

            // Don't bother to check if they're enemies if the move can't attack ally
            if (B_WILD_NATURAL_ENEMIES == TRUE && GetBattlerMoveTargetType(battler, move) != TARGET_BOTH)
            {
                u32 speciesAttacker, speciesTarget;
                speciesAttacker = gBattleMons[battler].species;
                speciesTarget = gBattleMons[GetBattlerAtPosition(BATTLE_PARTNER(battler))].species;

                bool32 isPartnerEnemy = IsNaturalEnemy(speciesAttacker, speciesTarget);

                if (isPartnerEnemy && CanTargetBattler(battler, GetBattlerAtPosition(BATTLE_PARTNER(battler)), move))
                    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, (chosenMoveIndex) | (GetBattlerAtPosition(BATTLE_PARTNER(battler)) << 8));
                else
                    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, (chosenMoveIndex) | (targetBattler << 8));
            }
            else
            {
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, (chosenMoveIndex) | (targetBattler << 8));
            }
        }
        else
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, (chosenMoveIndex) | (GetBattlerAtPosition(B_POSITION_PLAYER_LEFT) << 8));

        BtlController_Complete(battler);
    }
}

static void OpponentHandleChooseItem(enum BattlerId battler)
{
    BtlController_EmitOneReturnValue(battler, B_COMM_TO_ENGINE, gBattleStruct->chosenItem[battler]);
    BtlController_Complete(battler);
}

static void OpponentHandleChoosePokemon(enum BattlerId battler)
{
    s32 chosenMonId;
    enum SwitchType switchType = SWITCH_AFTER_KO;

    // Choosing Revival Blessing target
    if (gBattleResources->bufferA[battler][1] == PARTY_ACTION_CHOOSE_FAINTED_MON)
    {
        chosenMonId = AI_SelectRevivalBlessingMon(battler);
        if (chosenMonId == PARTY_SIZE)
            chosenMonId = GetFirstFaintedPartyIndex(battler);
        gSelectedMonPartyId = chosenMonId;
    }
    // Switching out
    else if (gBattleStruct->AI_monToSwitchIntoId[battler] == PARTY_SIZE)
    {
        if (IsSwitchOutEffect(GetMoveEffect(gCurrentMove)) || gAiLogicData->ejectButtonSwitch || gAiLogicData->ejectPackSwitch)
            switchType = SWITCH_MID_BATTLE_FORCED;

        // reset the AI data to consider the correct on-field state at time of switch
        SetBattlerAiData(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT), gAiLogicData);
        if (IsDoubleBattle())
            SetBattlerAiData(GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT), gAiLogicData);

        chosenMonId = GetMostSuitableMonToSwitchInto(battler, switchType);
        if (chosenMonId == PARTY_SIZE) // Advanced logic failed so we pick the next available battler
        {
            enum BattlerId battler1, battler2;
            s32 firstId, lastId;

            if (!IsDoubleBattle())
            {
                battler2 = battler1 = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
            }
            else
            {
                battler1 = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
                battler2 = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
            }

            GetAIPartyIndexes(battler, &firstId, &lastId);
            for (chosenMonId = firstId; chosenMonId < lastId; chosenMonId++)
            {
                if (IsValidForBattle(&gEnemyParty[chosenMonId])
                 && chosenMonId != gBattlerPartyIndexes[battler1]
                 && chosenMonId != gBattlerPartyIndexes[battler2])
                    break;
            }
        }
        gBattleStruct->monToSwitchIntoId[battler] = chosenMonId;
    }
    else
    {
        chosenMonId = gBattleStruct->AI_monToSwitchIntoId[battler];
        gBattleStruct->AI_monToSwitchIntoId[battler] = PARTY_SIZE;
        gBattleStruct->monToSwitchIntoId[battler] = chosenMonId;
    }
    #if TESTING
    TestRunner_Battle_CheckSwitch(battler, chosenMonId);
    #endif // TESTING
    BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, chosenMonId, NULL);
    BtlController_Complete(battler);
}

static void OpponentHandleIntroTrainerBallThrow(enum BattlerId battler)
{
    BtlController_HandleIntroTrainerBallThrow(battler, 0, NULL, 0, Intro_TryShinyAnimShowHealthbox);
}

static void OpponentHandleDrawPartyStatusSummary(enum BattlerId battler)
{
    BtlController_HandleDrawPartyStatusSummary(battler, B_SIDE_OPPONENT, TRUE);
}

static void OpponentHandleEndLinkBattle(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_LINK && !(gBattleTypeFlags & BATTLE_TYPE_IS_MASTER))
    {
        gMain.inBattle = FALSE;
        gMain.callback1 = gPreBattleCallback1;
        SetMainCallback2(gMain.savedCallback);
    }
    BtlController_Complete(battler);
}
