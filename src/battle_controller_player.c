#include "global.h"
#include "battle.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "battle_anim.h"
#include "battle_arena.h"
#include "battle_controllers.h"
#include "battle_dome.h"
#include "battle_interface.h"
#include "battle_message.h"
#include "battle_setup.h"
#include "battle_tv.h"
#include "battle_z_move.h"
#include "battle_gimmick.h"
#include "bg.h"
#include "data.h"
#include "item.h"
#include "item_menu.h"
#include "link.h"
#include "load_save.h"
#include "main.h"
#include "m4a.h"
#include "event_data.h"
#include "palette.h"
#include "party_menu.h"
#include "pokeball.h"
#include "pokemon.h"
#include "random.h"
#include "recorded_battle.h"
#include "reshow_battle_screen.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "test_runner.h"
#include "text.h"
#include "util.h"
#include "window.h"
#include "line_break.h"
#include "constants/battle_anim.h"
#include "constants/battle_move_effects.h"
#include "constants/battle_partner.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/party_menu.h"
#include "constants/songs.h"
#include "constants/trainers.h"
#include "constants/rgb.h"
#include "caps.h"
#include "menu.h"
#include "pokemon_summary_screen.h"
#include "type_icons.h"
#include "pokedex.h"
#include "test/battle.h"
#include "test/test_runner_battle.h"
#include "tcg.h"
#include "tcg_challenges.h"
#include "tcg_hand.h"
#include "tcg_field.h"
#include "tcg_turn.h"
#include "tcg_message.h"
#include "tcg_cursor.h"
#include "tcg_bench_ui.h"
#include "tcg_battle_ui.h"
#include "tcg_visual.h"
#include "tcg_trainer_rules.h"
#include "tcg_ai.h"
#include "tcg_attack_rules.h"
#include "tcg_energy_icons.h"
#include "tcg_flow.h"
#include "pokemon_storage_system.h"
#include "battle_bg.h"
#include "battle_gfx_sfx_util.h"
#include "battle_util2.h"
#include "challenge_menu.h"

/* ---- TCG battle player state/constants ---- */
static bool8 TcgPlayer_HasUsefulActions(enum BattlerId battler);
static void TcgPlayer_ShowEndTurnConfirm(enum BattlerId battler);
static void TcgPlayer_EndTurnConfirmInput(enum BattlerId battler);
static void TcgPlayer_EndTurn(enum BattlerId battler);
static void TcgPlayer_EndTurnWait(enum BattlerId battler);
static void TcgPlayer_RebuildActionSubMenuAfterMessage(enum BattlerId battler);
static void TcgPlayer_ShowFullScreenMessage(enum BattlerId battler, const u8 *text);
static void TcgPlayer_FullScreenMessageWait(enum BattlerId battler);
static void TcgPlayer_ShowMainPrompt(enum BattlerId battler);
static void TcgFieldSelection_ShowStaticPrompt(void);
static void TcgPlayer_ShowPromotionConfirm(enum BattlerId battler, u8 slot);
static void TcgPlayer_PromotionConfirmInput(enum BattlerId battler);
static void TcgPlayer_CommitPromotion(enum BattlerId battler);
static void TcgPlayer_ClearPendingMoveCommand(enum BattlerId battler);
static bool8 TcgPlayer_PowerUsableAtSlot(u8 slot);
static void Tcg_SetBattlerSpriteInvisible(enum BattlerId battler, bool8 invisible);
static void Tcg_SetTrainerSpriteInvisible(enum BattlerId battler, bool8 invisible);
static bool8 TcgPlayer_StartPowerResolution(enum BattlerId battler, u8 slot);
static bool8 TcgPlayer_ResolvePower(enum BattlerId battler, u8 slot);
static bool8 TcgPlayer_StartPowerTargetSelection(enum BattlerId battler, u8 slot, u16 powerId);
static bool8 TcgPlayer_CanAttachEnergyNow(void);
static void TcgPlayer_ShowEnergyFightPrompt(enum BattlerId battler);
static void TcgPlayer_EnergyFightPromptInput(enum BattlerId battler);
static void Task_TcgPlayerAttachEnergyThenFight(u8 taskId);
static void Task_TcgPlayerMonitor(u8 taskId);
static void Task_TcgPlayerPowerAnimation(u8 taskId);
static void Task_TcgPlayerRetreatPresentation(u8 taskId);
static void Task_TcgTurnStartMessage(u8 taskId);
static void Tcg_ReturnPendingCardToHand(void);
static void TcgPlayer_OpenFightMenu(enum BattlerId battler);
static void TcgPlayer_EmitSelectedMove(enum BattlerId battler);
static void TcgPlayer_AttachEnergyToActive(enum BattlerId battler);
static void Tcg_StartTrainerCardFlow(enum BattlerId battler);
static void Task_TcgTrainerActivate(u8 taskId);
static void Task_HandlePokemonActionSubMenu(enum BattlerId battler);
static void TcgFlow_ReturnToMainMenu(enum BattlerId battler);
static EWRAM_DATA bool8 sPlayerInitialFieldSelectionActive = FALSE;
static void TcgFieldSelection_StartPending(enum BattlerId battler);
static void TcgFieldSelection_RefreshCursor(u8 side, u8 slot);
static EWRAM_DATA bool8 sPlayerInitialHandOpening = FALSE;
void CB2_SetUpReshowBattleScreenAfterMenu2(void);
static EWRAM_DATA bool8 sTcgMainActionMenu = FALSE;
static EWRAM_DATA u8 sTcgAutoStep = TCG_AI_STEP_DRAW;
static EWRAM_DATA u8 sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
static EWRAM_DATA u16 sTcgFieldSelectCard;
static EWRAM_DATA u8 sTcgFieldBlinkTimer;
static EWRAM_DATA u8 sTcgBenchMoveSlot;
static EWRAM_DATA u8 sTcgMoveSelectionLock;
static EWRAM_DATA u16 sTcgActionMenuAnimWait;
static EWRAM_DATA u8 sTcgEndTurnMessage[64];
static EWRAM_DATA u8 sTcgRetreatSentOutText[64];
static EWRAM_DATA u8 sTcgFieldPrompt[96];
static EWRAM_DATA u8 sTcgFieldError[96];
static EWRAM_DATA bool8 sTcgFieldPromptNeedsRefresh;
static EWRAM_DATA struct TcgFlowGuard sTcgPlayerFlowGuard;
static EWRAM_DATA u8 sTcgPlayerMonitorTaskId;
static EWRAM_DATA u16 sTcgPlayerFlowStalls;
static EWRAM_DATA u8 sTcgPlayerFlowLastRecoveredKind;
static EWRAM_DATA u16 sTcgPlayerFlowBudgetOverride;
static EWRAM_DATA bool8 sTcgPowerAnimationRunning = FALSE;
static EWRAM_DATA bool8 sTcgPlayerUiCallbackSeen;
static EWRAM_DATA u32 sTcgPlayerUiCallback;
static bool8 TcgPowerSlotAllowed(u16 powerId, u8 slot);
static void TcgBenchMoveMenu_Open(enum BattlerId battler, u8 slot);
static void TcgBenchMoveMenu_HandleInput(enum BattlerId battler);
#define TCG_TRAINER_PICKER_MAX 20
static EWRAM_DATA u16 sTcgTrainerPickerCards[TCG_TRAINER_PICKER_MAX];
static const u8 sTcgEnergyNames[NUM_ENERGY_TYPES][12] = {
    [ENERGY_GRASS]     = _("Grass"),
    [ENERGY_FIRE]      = _("Fire"),
    [ENERGY_WATER]     = _("Water"),
    [ENERGY_LIGHTNING] = _("Lightning"),
    [ENERGY_PSYCHIC]   = _("Psychic"),
    [ENERGY_FIGHTING]  = _("Fighting"),
    [ENERGY_DARKNESS]  = _("Darkness"),
    [ENERGY_METAL]     = _("Metal"),
    [ENERGY_COLORLESS] = _("Colorless"),
};
static void Task_HandleFieldSelection(enum BattlerId battler);
static void Task_TcgPlayerRetreatPresentation(u8 taskId);
static bool8 TcgPlayer_TryUsePower(enum BattlerId battler, u8 slot);
static u8 TcgAutoBattle_PickPromotionSlot(void);
#define TCG_POWER_PICKER_MAX 20
static EWRAM_DATA u16 sTcgPowerPickerCards[TCG_POWER_PICKER_MAX];
static const u8 sText_Free[] = _("FREE");
static const u8 sText_Dash[] = _("-");
static const u8 sText_TwoDashes[] = _("--");

/* ---- TCG player dispatch wrappers ---- */
static void VanillaHandleInputChooseAction(enum BattlerId battler);
static void TcgHandleInputChooseAction(enum BattlerId battler);
static void HandleInputChooseAction(enum BattlerId battler);
static void HandleChooseActionAfterDma3(enum BattlerId battler);
static void TryShowAsTarget(enum BattlerId battler);
static bool32 CanSelectBattler(enum MoveTarget target);
static void VanillaHandleInputChooseMove(enum BattlerId battler);
static void TcgHandleInputChooseMove(enum BattlerId battler);
void HandleInputChooseMove(enum BattlerId battler);
static void VanillaPlayerHandleChooseAction(enum BattlerId battler);
static void TcgPlayerHandleChooseAction(enum BattlerId battler);
static void VanillaMoveSelectionDisplayMoveNames(enum BattlerId battler);
static void TcgMoveSelectionDisplayMoveNames(enum BattlerId battler);
static void VanillaMoveSelectionDisplayPpString(enum BattlerId battler);
static void TcgMoveSelectionDisplayPpString(enum BattlerId battler);
static void VanillaMoveSelectionDisplayPpNumber(enum BattlerId battler);
static void TcgMoveSelectionDisplayPpNumber(enum BattlerId battler);
static void VanillaMoveSelectionDisplayMoveType(enum BattlerId battler);
static void TcgMoveSelectionDisplayMoveType(enum BattlerId battler);
static void VanillaMoveSelectionDisplayMoveDescription(enum BattlerId battler);
static void TcgMoveSelectionDisplayMoveDescription(enum BattlerId battler);
static void PlayerHandleLoadMonSprite(enum BattlerId battler);
static void PlayerHandleDrawTrainerPic(enum BattlerId battler);
static void PlayerHandleTrainerSlide(enum BattlerId battler);
static void PlayerHandleTrainerSlideBack(enum BattlerId battler);
static void PlayerHandlePaletteFade(enum BattlerId battler);
static void PlayerHandlePause(enum BattlerId battler);
static void PlayerHandleChooseAction(enum BattlerId battler);
static void PlayerHandleYesNoBox(enum BattlerId battler);
static void PlayerHandleChooseItem(enum BattlerId battler);
static void PlayerHandleChoosePokemon(enum BattlerId battler);
static void PlayerHandleCmd23(enum BattlerId battler);
static void PlayerHandleStatusXor(enum BattlerId battler);
static void PlayerHandleDMA3Transfer(enum BattlerId battler);
static void PlayerHandlePlayBGM(enum BattlerId battler);
static void PlayerHandleTwoReturnValues(enum BattlerId battler);
static void PlayerHandleChosenMonReturnValue(enum BattlerId battler);
static void PlayerHandleOneReturnValue(enum BattlerId battler);
static void PlayerHandleOneReturnValue_Duplicate(enum BattlerId battler);
static void PlayerHandleIntroTrainerBallThrow(enum BattlerId battler);
static void PlayerHandleDrawPartyStatusSummary(enum BattlerId battler);
static void PlayerHandleEndBounceEffect(enum BattlerId battler);
static void PlayerHandleLinkStandbyMsg(enum BattlerId battler);
static void PlayerHandleResetActionMoveSelection(enum BattlerId battler);
static void PlayerHandleEndLinkBattle(enum BattlerId battler);
static void PlayerHandleBattleDebug(enum BattlerId battler);

static void PlayerBufferRunCommand(enum BattlerId battler);
static void MoveSelectionDisplayPpNumber(enum BattlerId battler);
static void MoveSelectionDisplayPpString(enum BattlerId battler);
static void MoveSelectionDisplayMoveType(enum BattlerId battler);
static void MoveSelectionDisplayMoveNames(enum BattlerId battler);
static void TryMoveSelectionDisplayMoveDescription(enum BattlerId battler);
static void MoveSelectionDisplayMoveDescription(enum BattlerId battler);
static void WaitForMonSelection(enum BattlerId battler);
static void CompleteWhenChoseItem(enum BattlerId battler);
static void Task_LaunchLvlUpAnim(u8);
static void Task_PrepareToGiveExpWithExpBar(u8);
static void Task_SetControllerToWaitForString(u8);
static void Task_GiveExpWithExpBar(u8);
static void Task_UpdateLvlInHealthbox(u8);
static void PrintLinkStandbyMsg(void);

static void ReloadMoveNames(enum BattlerId battler);
static u32 CheckTypeEffectiveness(enum BattlerId battlerAtk, enum BattlerId battlerDef);
static u32 CheckTargetTypeEffectiveness(enum BattlerId battler);
static void MoveSelectionDisplayMoveEffectiveness(u32 foeEffectiveness, enum BattlerId battler);
static const u8 *GetMoveEffectivenessIcon(u32 foeEffectiveness);

static void (*const sPlayerBufferCommands[CONTROLLER_CMDS_COUNT])(enum BattlerId battler) =
{
    [CONTROLLER_GETMONDATA]               = BtlController_HandleGetMonData,
    [CONTROLLER_GETRAWMONDATA]            = BtlController_HandleGetRawMonData,
    [CONTROLLER_SETMONDATA]               = BtlController_HandleSetMonData,
    [CONTROLLER_SETRAWMONDATA]            = BtlController_HandleSetRawMonData,
    [CONTROLLER_LOADMONSPRITE]            = PlayerHandleLoadMonSprite,
    [CONTROLLER_SWITCHINANIM]             = BtlController_HandleSwitchInAnim,
    [CONTROLLER_RETURNMONTOBALL]          = BtlController_HandleReturnMonToBall,
    [CONTROLLER_DRAWTRAINERPIC]           = PlayerHandleDrawTrainerPic,
    [CONTROLLER_TRAINERSLIDE]             = PlayerHandleTrainerSlide,
    [CONTROLLER_TRAINERSLIDEBACK]         = PlayerHandleTrainerSlideBack,
    [CONTROLLER_FAINTANIMATION]           = BtlController_HandleFaintAnimation,
    [CONTROLLER_PALETTEFADE]              = PlayerHandlePaletteFade,
    [CONTROLLER_BALLTHROWANIM]            = BtlController_HandleBallThrowAnim,
    [CONTROLLER_PAUSE]                    = PlayerHandlePause,
    [CONTROLLER_MOVEANIMATION]            = BtlController_HandleMoveAnimation,
    [CONTROLLER_PRINTSTRING]              = BtlController_HandlePrintString,
    [CONTROLLER_PRINTSTRINGPLAYERONLY]    = BtlController_HandlePrintStringPlayerOnly,
    [CONTROLLER_CHOOSEACTION]             = PlayerHandleChooseAction,
    [CONTROLLER_YESNOBOX]                 = PlayerHandleYesNoBox,
    [CONTROLLER_CHOOSEMOVE]               = PlayerHandleChooseMove,
    [CONTROLLER_OPENBAG]                  = PlayerHandleChooseItem,
    [CONTROLLER_CHOOSEPOKEMON]            = PlayerHandleChoosePokemon,
    [CONTROLLER_23]                       = PlayerHandleCmd23,
    [CONTROLLER_HEALTHBARUPDATE]          = BtlController_HandleHealthBarUpdate,
    [CONTROLLER_EXPUPDATE]                = PlayerHandleExpUpdate,
    [CONTROLLER_STATUSICONUPDATE]         = BtlController_HandleStatusIconUpdate,
    [CONTROLLER_STATUSANIMATION]          = BtlController_HandleStatusAnimation,
    [CONTROLLER_STATUSXOR]                = PlayerHandleStatusXor,
    [CONTROLLER_DATATRANSFER]             = BtlController_Empty,
    [CONTROLLER_DMA3TRANSFER]             = PlayerHandleDMA3Transfer,
    [CONTROLLER_PLAYBGM]                  = PlayerHandlePlayBGM,
    [CONTROLLER_32]                       = BtlController_Empty,
    [CONTROLLER_TWORETURNVALUES]          = PlayerHandleTwoReturnValues,
    [CONTROLLER_CHOSENMONRETURNVALUE]     = PlayerHandleChosenMonReturnValue,
    [CONTROLLER_ONERETURNVALUE]           = PlayerHandleOneReturnValue,
    [CONTROLLER_ONERETURNVALUE_DUPLICATE] = PlayerHandleOneReturnValue_Duplicate,
    [CONTROLLER_HITANIMATION]             = BtlController_HandleHitAnimation,
    [CONTROLLER_CANTSWITCH]               = BtlController_Empty,
    [CONTROLLER_PLAYSE]                   = BtlController_HandlePlaySE,
    [CONTROLLER_PLAYFANFAREORBGM]         = BtlController_HandlePlayFanfareOrBGM,
    [CONTROLLER_FAINTINGCRY]              = BtlController_HandleFaintingCry,
    [CONTROLLER_INTROSLIDE]               = BtlController_HandleIntroSlide,
    [CONTROLLER_INTROTRAINERBALLTHROW]    = PlayerHandleIntroTrainerBallThrow,
    [CONTROLLER_DRAWPARTYSTATUSSUMMARY]   = PlayerHandleDrawPartyStatusSummary,
    [CONTROLLER_HIDEPARTYSTATUSSUMMARY]   = BtlController_HandleHidePartyStatusSummary,
    [CONTROLLER_ENDBOUNCE]                = PlayerHandleEndBounceEffect,
    [CONTROLLER_SPRITEINVISIBILITY]       = BtlController_HandleSpriteInvisibility,
    [CONTROLLER_BATTLEANIMATION]          = BtlController_HandleBattleAnimation,
    [CONTROLLER_LINKSTANDBYMSG]           = PlayerHandleLinkStandbyMsg,
    [CONTROLLER_RESETACTIONMOVESELECTION] = PlayerHandleResetActionMoveSelection,
    [CONTROLLER_ENDLINKBATTLE]            = PlayerHandleEndLinkBattle,
    [CONTROLLER_DEBUGMENU]                = PlayerHandleBattleDebug,
    [CONTROLLER_TERMINATOR_NOP]           = BtlController_TerminatorNop
};

void SetControllerToPlayer(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgPlayerFlow_ResetWatchdog();
    gBattlerBattleController[battler] = BATTLE_CONTROLLER_PLAYER;
    gBattlerControllerEndFuncs[battler] = PlayerBufferExecCompleted;
    gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
    gDoingBattleAnim = FALSE;
    gPlayerDpadHoldFrames = 0;
}

void PlayerBufferExecCompleted(enum BattlerId battler)
{
    gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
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

static void PlayerBufferRunCommand(enum BattlerId battler)
{
    if (IsBattleControllerActiveOnLocal(battler))
    {
        if (gBattleResources->bufferA[battler][0] < ARRAY_COUNT(sPlayerBufferCommands))
            sPlayerBufferCommands[gBattleResources->bufferA[battler][0]](battler);
        else
            BtlController_Complete(battler);
    }
}

// Used by the opponent controller to route commands on the player's side
// without exposing the static dispatch table.
void Tcg_PlayerBufferRunCommand(enum BattlerId battler)
{
    PlayerBufferRunCommand(battler);
}

void TcgPlayer_ResumeController(enum BattlerId battler)
{
    if (battler < gBattlersCount)
        gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
}

static void CompleteOnBattlerSpritePosX_0(enum BattlerId battler)
{
    if (gSprites[gBattlerSpriteIds[battler]].x2 == 0)
        BtlController_Complete(battler);
}

static u16 GetPrevBall(u16 ballId)
{
    s32 i;
    s32 index = ItemIdToBallId(ballId);
    u32 newBall = 0;
     for (i = 0; i < POKEBALL_COUNT; i++)
    {
        index--;
        if (index == -1)
            index = POKEBALL_COUNT - 1;
        newBall = gPokeBalls[index].itemId;
        if (CheckBagHasItem(newBall, 1))
            return newBall;
    }
    return ballId;
}

static u32 GetNextBall(u32 ballId)
{
    s32 i;
    s32 index = ItemIdToBallId(ballId);
    u32 newBall = 0;
    for (i = 0; i < POKEBALL_COUNT; i++)
    {
        index++;
        if (index == POKEBALL_COUNT)
            index = 0;
        newBall = gPokeBalls[index].itemId;
        if (CheckBagHasItem(newBall, 1))
            return newBall;
    }
    return ballId;
}


/* ---- Added TCG player-controller implementation ---- */
static bool32 TcgTableAnimationActive(enum BattlerId battler)
{
    (void)battler;
    if (gAnimScriptActive)
        return TRUE;
    if (gBattleSpritesDataPtr == NULL)
        return FALSE;
    for (u8 b = 0; b < gBattlersCount && b < MAX_BATTLERS_COUNT; b++)
        if (gBattleSpritesDataPtr->healthBoxesData[b].animFromTableActive)
            return TRUE;
    return FALSE;
}

static void CompleteWhenViewedDeck(enum BattlerId battler)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        TcgFlow_ReturnToMainMenu(battler);
    }
}

static void CB2_ReturnToBattleFromDeckStorage(void)
{
    AllocateBattleGfxResources();
    AllocateMonSpritesGfx();
    CB2_SetUpReshowBattleScreenAfterMenu2();
}

static void Task_OpenDeckStorageAfterFade(enum BattlerId battler)
{
    if (!gPaletteFade.active)
    {
        gBattlerControllerFuncs[battler] = CompleteWhenViewedDeck;
        ReshowBattleScreenDummy();
        CloseMainBattleScreen();
        FreeMonSpritesGfx();
        ShowDeckStorageSystem(CB2_ReturnToBattleFromDeckStorage);
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_UI_OPEN);
    }
}

static void OpenDeckStorageFromBattle(enum BattlerId battler)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
    gBattlerControllerFuncs[battler] = Task_OpenDeckStorageAfterFade;
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_DECK, battler, TCG_FLOW_STAGE_FADE);
}

static void Tcg_ShowPendingPlacementMessage(void)
{
    u16 cardId = gTcgBattleState.pendingPlacedCard;
    u8 slot = gTcgBattleState.pendingPlacedSlot;
    u8 line[96];

    if (cardId == 0)
        return;

    TcgMessage_BuildPlayerPlace(cardId, slot, line);
    TcgUi_ShowMessageEx(B_WIN_MSG, line, 90);
    gTcgBattleState.pendingPlacedCard = 0;
    gTcgBattleState.pendingPlacedSlot = 0;
}

static void CompleteWhenUsedHand(enum BattlerId battler)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        TcgField_SyncAllFromParty();
        for (u8 b = 0; b < gBattlersCount; b++)
        {
            SyncBattlerStructFromPartyMon(b);
            if (GetBattlerSide(b) == B_SIDE_OPPONENT
             && !gTcgBattleState.opponentActiveRevealed)
                continue;
            if (gBattlerSpriteIds[b] < MAX_SPRITES && gSprites[gBattlerSpriteIds[b]].inUse)
            {
                BattleLoadMonSpriteGfx(GetBattlerMon(b), b);
                gSprites[gBattlerSpriteIds[b]].invisible = FALSE;
            }
            if (gHealthboxSpriteIds[b] < MAX_SPRITES && gSprites[gHealthboxSpriteIds[b]].inUse)
            {
                UpdateNickInHealthbox(gHealthboxSpriteIds[b], GetBattlerMon(b));
                UpdateHealthboxAttribute(gHealthboxSpriteIds[b], GetBattlerMon(b), HEALTHBOX_ALL);
            }
        }
        UpdateTcgBenchHealthboxes();

        if (gTcgBattleState.pendingFieldAction != TCG_FIELD_ACTION_NONE)
        {
            TcgFieldSelection_StartPending(battler);
            return;
        }

        if (gTcgBattleState.pendingTrainerCard != 0)
        {
            Tcg_StartTrainerCardFlow(battler);
            return;
        }

        if (gTcgBattleState.pendingPlacedCard != 0)
        {
            // Drop the hidden battle-screen printer left by the hand view
            // before queuing the placement message.
            TcgMessage_Reset();
            Tcg_ShowPendingPlacementMessage();
        }
        TcgFlow_ReturnToMainMenu(battler);
    }
}

static void Task_OpenTcgHandAfterFade(enum BattlerId battler)
{
    if (!gPaletteFade.active)
    {
        gBattlerControllerFuncs[battler] = CompleteWhenUsedHand;
        ReshowBattleScreenDummy();
        CloseMainBattleScreen();
        // Opening Active selection: enforce the 5-card invariant again at the
        // UI boundary. A malformed/short deck or a stale battle state from a
        // previous duel can never leave the visible hand at two cards.
        if (!gTcgBattleState.activeMonPlaced)
            TcgHand_RepairOpeningHand();
        // Free the battle mon graphics while the hand party menu is open.
        FreeMonSpritesGfx();
        OpenHandPartyMenuInBattle();
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_UI_OPEN);
    }
}

static void CompleteInitialActiveSelection(enum BattlerId battler)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        TcgField_SyncAllFromParty();
        for (u8 b = 0; b < gBattlersCount; b++)
            SyncBattlerStructFromPartyMon(b);

        if (gTcgBattleState.pendingFieldAction == TCG_FIELD_ACTION_SETUP_ACTIVE)
        {
            TcgFieldSelection_StartPending(battler);
            return;
        }
        gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
        TcgPlayerFlow_EndWatch();
    }
}

bool32 PlayerInitialHandIsOpening(void)
{
    // Setup now closes the hand before placing the Active. Keep the intro
    // failsafe from resetting CHOOSE_ACTIVE during the gap between the hand
    // closing and the field selector taking ownership.
    return sPlayerInitialHandOpening
        || sPlayerInitialFieldSelectionActive
        || (gTcgBattleState.pendingFieldAction == TCG_FIELD_ACTION_SETUP_ACTIVE
         && !gTcgBattleState.activeMonPlaced);
}

static void Task_OpenInitialHandAfterFade(enum BattlerId battler)
{
    if (!gPaletteFade.active)
    {
        if (TcgMessage_IsBusy())
            return;
        sPlayerInitialHandOpening = FALSE;
        gBattlerControllerFuncs[battler] = CompleteInitialActiveSelection;
        // The opening Active choice must always show the five cards drawn at
        // battle start. Repair before the menu opens so a malformed/short hand
        // cannot be filled from the deck only after the Active is placed.
        TcgHand_RepairOpeningHand();
        CloseMainBattleScreen();
        FreeMonSpritesGfx();
        OpenHandPartyMenuInBattle();
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_UI_OPEN);
    }
}

static u16 TcgAutoBattle_FindOpeningBasic(u8 *outIndex)
{
    u8 count = TcgHand_GetCount();
    u8 i;

    for (i = 0; i < count; i++)
    {
        u16 cardId = TcgHand_GetCard(i);
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

        if (info != NULL
         && info->cardType == CARD_TYPE_POKEMON_BASIC
         && info->species != SPECIES_NONE
         && cardId != CARD_MYSTERIOUS_FOSSIL
         && cardId != CARD_CLEFAIRY_DOLL)
        {
            *outIndex = i;
            return cardId;
        }
    }
    for (i = 0; i < count; i++)
    {
        u16 cardId = TcgHand_GetCard(i);
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

        if (info != NULL && info->cardType == CARD_TYPE_POKEMON_BASIC)
        {
            *outIndex = i;
            return cardId;
        }
    }
    return 0;
}

static bool8 TcgAutoBattle_OpenInitialActive(enum BattlerId battler)
{
    u16 cardId;
    u8 handIndex = 0xFF;

    if (gTcgBattleState.activeMonPlaced)
        return TRUE;
    if (!gTcgBattleState.openingTurnDrawDone)
    {
        gTcgBattleState.openingTurnDrawDone = TRUE;
        DrawCardForPlayer();
        TcgEffect_ShowDrawAuto(B_SIDE_PLAYER, 1, FALSE);
    }
    if (TcgMessage_IsBusy())
        return TRUE;
    cardId = TcgAutoBattle_FindOpeningBasic(&handIndex);
    if (cardId == 0)
        return FALSE;

    TcgHand_RemoveAt(handIndex);
    gTcgBattleState.pendingHandCardIndex = 0xFF;
    gTcgBattleState.pendingFieldCard = 0;
    gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
    gTcgBattleState.phase = TCG_PHASE_CHOOSE_ACTIVE;
    TcgField_PlayBasic(B_SIDE_PLAYER, cardId, 0);
    gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
    return TRUE;
}

void PlayerOpenInitialActiveHand(enum BattlerId battler)
{
    if (ChallengeMenu_IsAutoBattleActive()
     && TcgAutoBattle_OpenInitialActive(battler))
        return;

#if defined(TCG_DEBUG_ASSERTS)
    assertf((gTcgBattleState.phase == TCG_PHASE_INTRO
          || gTcgBattleState.phase == TCG_PHASE_CHOOSE_ACTIVE)
         && !gTcgBattleState.activeMonPlaced,
            "opening Active hand opened outside the intro/opening Active choice");
#endif
    // H3.73: never let a stale intro/phase drive the hand open. The previous
    // fatal assert turned a recoverable rival-first ordering race into a
    // visible reset. A stale CHOOSE_ACTIVE without an active hand opening is
    // allowed to restart the fade so the opening choice cannot dead-end.
    if (gTcgBattleState.activeMonPlaced)
        return;
    if (gTcgBattleState.phase != TCG_PHASE_INTRO
     && gTcgBattleState.phase != TCG_PHASE_CHOOSE_ACTIVE)
        return;
    if (gTcgBattleState.phase == TCG_PHASE_CHOOSE_ACTIVE
     && (gPaletteFade.active || sPlayerInitialHandOpening))
        return;

    sPlayerInitialHandOpening = TRUE;
    // Opening order: draw the five-card hand, draw the Turn 1 card (six
    // total), print "drew 1 card!", then choose the Active. The intro state
    // normally performs this draw before "Choose a Basic Pok�mon!"; this
    // branch is the fail-safe. Never start the fade while that line prints.
    if (!gTcgBattleState.openingTurnDrawDone)
    {
        gTcgBattleState.openingTurnDrawDone = TRUE;
        DrawCardForPlayer();
        TcgEffect_ShowDrawAuto(B_SIDE_PLAYER, 1, FALSE);
    }
    if (TcgMessage_IsBusy())
        return;

    gTcgBattleState.phase = TCG_PHASE_CHOOSE_ACTIVE;
    gBattlerInMenuId = battler;
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_INTRO_HAND, battler, TCG_FLOW_STAGE_FADE);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
    gBattlerControllerFuncs[battler] = Task_OpenInitialHandAfterFade;
}

static void OpenTcgHandFromBattle(enum BattlerId battler)
{
    // The mid-battle hand is its own party-menu screen (bench-style layout,
    // card viewer and summary). Fade out, tear down the battle screen and let
    // Task_OpenTcgHandAfterFade open the hand; CompleteWhenUsedHand resumes
    // the battle flow once the party menu closes.
    if (gPaletteFade.active)
        return;
    gBattlerInMenuId = battler;
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_HAND, battler, TCG_FLOW_STAGE_FADE);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
    gBattlerControllerFuncs[battler] = Task_OpenTcgHandAfterFade;
}

static bool32 TcgPlayerFlow_TaskIsOwned(void (*func)(u8))
{
    return func == Task_TcgTrainerActivate
        || func == Task_TcgPlayerRetreatPresentation
        || func == Task_TcgPlayerPowerAnimation
        || func == Task_TcgTurnStartMessage
        || func == Task_TcgPlayerAttachEnergyThenFight;
}

static u32 TcgPlayerFlow_Signature(enum BattlerId battler)
{
    u32 sig = 0x811C9DC5;
    u32 controller = (u32)gBattlerControllerFuncs[battler];
    u32 callback = (u32)gMain.callback2;

    sig = (sig ^ controller) * 0x01000193;
    sig = (sig ^ callback) * 0x01000193;
    sig = (sig ^ (u32)gBattleControllerExecFlags) * 0x01000193;
    sig = (sig ^ (u32)(gPaletteFade.active ? 1 : 0)) * 0x01000193;
    sig = (sig ^ (u32)((gTcgBattleState.phase << 24)
                     | (gTcgBattleState.currentTurnSide << 20)
                     | (gTcgBattleState.turnStarted << 19)
                     | (gTcgBattleState.busyOwner << 16)
                     | (gTcgBattleState.pendingFieldAction << 8)
                     | gTcgBattleState.pendingTrainerTarget)) * 0x01000193;
    sig = (sig ^ (u32)((gTcgBattleState.pendingTrainerCard << 16)
                     | (gTcgBattleState.pendingFieldCard & 0xFFFF))) * 0x01000193;
    sig = (sig ^ (u32)((gTcgBattleState.pendingPromotionSide << 24)
                     | (gTcgBattleState.pendingPowerTargetSlot << 16)
                     | (gTcgBattleState.pendingPowerId << 8)
                     | gTcgBattleState.energyAttachedSide)) * 0x01000193;
    sig = (sig ^ (u32)((gTcgBattleState.selectedFieldSide << 8)
                     | gTcgBattleState.selectedFieldSlot)) * 0x01000193;
    sig = (sig ^ (u32)gBattleOutcome) * 0x01000193;

    for (u8 t = 0; t < NUM_TASKS; t++)
    {
        if (!gTasks[t].isActive || !TcgPlayerFlow_TaskIsOwned(gTasks[t].func))
            continue;
        sig = (sig ^ (u32)gTasks[t].func) * 0x01000193;
        sig = (sig ^ (u32)t) * 0x01000193;
        for (u8 i = 0; i < 10; i++)
            sig = (sig ^ (u32)(u16)gTasks[t].data[i]) * 0x01000193;
    }
    return sig;
}

static bool32 TcgPlayerFlow_IsUiWaitKind(u8 kind)
{
    return kind == TCG_FLOW_WAIT_DECK
        || kind == TCG_FLOW_WAIT_HAND
        || kind == TCG_FLOW_WAIT_SUMMARY
        || kind == TCG_FLOW_WAIT_INTRO_HAND;
}

static void TcgPlayerFlow_Recover(enum BattlerId battler)
{
    u8 kind = sTcgPlayerFlowGuard.kind;
    u8 stage = sTcgPlayerFlowGuard.stage;
    u16 stallFrames = sTcgPlayerFlowGuard.noProgressFrames;
    bool32 uiTornDown;

    (void)stallFrames;
    TCG_LOG(
        "[TCG-HANG] player-recover b=%d kind=%d stage=%d frames=%d stalls=%d ctrl=%08X cb=%08X busy=%d msg=%d anim=%d",
        battler, kind, stage, stallFrames, sTcgPlayerFlowStalls,
        (u32)gBattlerControllerFuncs[battler], (u32)gMain.callback2,
        TcgTurn_IsBusy(), TcgMessage_IsBusyRaw(), TcgAnim_IsBusy());

    uiTornDown = TcgPlayerFlow_IsUiWaitKind(kind)
              && (stage == TCG_FLOW_STAGE_UI_OPEN || stage == TCG_FLOW_STAGE_RETURNING);

    for (u8 t = 0; t < NUM_TASKS; t++)
    {
        if (gTasks[t].isActive && TcgPlayerFlow_TaskIsOwned(gTasks[t].func))
            DestroyTask(t);
    }

    // A Trainer card removed from the hand is only discarded once its effect
    // actually executes. If the task died before that stage, put it back so
    // recovery never loses a card.
    if (gTcgBattleState.pendingTrainerCard != 0
     && (kind != TCG_FLOW_WAIT_TRAINER || stage < TCG_FLOW_STAGE_RESOLVING))
    {
        Tcg_ReturnPendingCardToHand();
    }
    else if (gTcgBattleState.pendingTrainerCard == 0
          && gTcgBattleState.pendingFieldCard != 0
          && (gTcgBattleState.pendingFieldAction == TCG_FIELD_ACTION_PLACE_BASIC
           || gTcgBattleState.pendingFieldAction == TCG_FIELD_ACTION_EVOLVE
           || gTcgBattleState.pendingFieldAction == TCG_FIELD_ACTION_SETUP_ACTIVE))
    {
        if (!TcgHand_InsertCard(gTcgBattleState.pendingFieldCard,
                                gTcgBattleState.pendingHandCardIndex))
            RecordDiscardedCard(B_SIDE_PLAYER, gTcgBattleState.pendingFieldCard);
    }
    gTcgBattleState.pendingTrainerCard = 0;
    gTcgBattleState.pendingTrainerTarget = 0;
    memset(gTcgBattleState.pendingTrainerSelections, 0,
           sizeof(gTcgBattleState.pendingTrainerSelections));
    gTcgBattleState.pendingTrainerSelectionCount = 0;
    gTcgBattleState.pendingFieldCard = 0;
    gTcgBattleState.pendingHandCardIndex = 0xFF;
    gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
    gTcgBattleState.pendingPowerId = 0;
    gTcgBattleState.pendingPowerSourceSlot = 0;
    gTcgBattleState.pendingPowerTargetSlot = 0xFF;
    memset(gTcgBattleState.pendingPowerSelections, 0,
           sizeof(gTcgBattleState.pendingPowerSelections));
    gTcgBattleState.pendingPowerSelectionCount = 0;
    TcgBenchSniper_Clear();

    TcgBattleUi_HideSelectionCursor();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
    sTcgFieldSelectCard = 0;
    sPlayerInitialFieldSelectionActive = FALSE;
    sTcgMainActionMenu = FALSE;
    sTcgFieldBlinkTimer = 0;
    sTcgBenchMoveSlot = 0xFF;
    sTcgActionMenuAnimWait = 0;
    sTcgPowerAnimationRunning = FALSE;
    sTcgFieldPromptNeedsRefresh = FALSE;

    if (TcgBattlerVisual_IsSwitchHeld(B_SIDE_PLAYER))
        TcgBattlerVisual_ReleaseSwitch(B_SIDE_PLAYER);

    TcgTurn_SetBusy(FALSE);
    TcgAnim_Reset();
    TcgMessage_Reset();
    TcgBenchUi_HideSelection();
    TcgBenchUi_HideActionCursor();
    if (gMain.callback2 == BattleMainCB2)
        TcgBench_RestoreGroupPriority();

    ResetPaletteFade();
    UnfadePlttBuffer(PALETTES_ALL);

    if (gMain.callback2 != BattleMainCB2)
    {
        // A UI/reshow callback died after tearing the battle screen down. Put
        // the battle callback back so the next frame can build the menu again.
        if (uiTornDown)
        {
            AllocateBattleGfxResources();
            AllocateMonSpritesGfx();
        }
        SetMainCallback2(BattleMainCB2);
    }

    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetTrainerSpriteInvisible(B_BATTLER_1, FALSE);
    if (gTcgBattleState.activeMonPlaced && gBattleOutcome == 0)
        UpdateTcgBenchHealthboxes();

    TcgFlowGuard_Disarm(&sTcgPlayerFlowGuard);
    sTcgPlayerUiCallbackSeen = FALSE;
    sTcgPlayerUiCallback = 0;
    sTcgPlayerFlowStalls++;
    sTcgPlayerFlowLastRecoveredKind = kind;

    if (!gTcgBattleState.activeMonPlaced
     || gTcgBattleState.phase == TCG_PHASE_CHOOSE_ACTIVE)
    {
        // Opening Active selection never placed: hand ownership back to the
        // intro state machine, which reopens the opening hand on its next pass.
        gTcgBattleState.phase = TCG_PHASE_INTRO;
        gTcgBattleState.pendingPromotionSide = 0xFF;
        sPlayerInitialHandOpening = FALSE;
        if (battler < gBattlersCount)
            gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
    }
    else if (gBattleOutcome != 0)
    {
        gTcgBattleState.pendingPromotionSide = 0xFF;
        if (battler < gBattlersCount)
            gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
    }
    else
    {
        // A pending KO promotion keeps its pending side: PlayerHandleChooseAction
        // rebuilds the selector instead of dropping the required replacement.
        if (battler < gBattlersCount)
            gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
    }
}

bool32 TcgPlayerFlow_TickWatchdog(enum BattlerId battler)
{
    u32 callback = (u32)gMain.callback2;
    bool32 uiCandidate;
    bool32 ownerProgressing;
    u32 sig;

    if (!sTcgPlayerFlowGuard.active)
        return FALSE;

    if (battler >= gBattlersCount)
        battler = sTcgPlayerFlowGuard.battler;

    uiCandidate = TcgPlayerFlow_IsUiWaitKind(sTcgPlayerFlowGuard.kind)
               && (sTcgPlayerFlowGuard.stage == TCG_FLOW_STAGE_UI_OPEN
                || sTcgPlayerFlowGuard.stage == TCG_FLOW_STAGE_RETURNING);
    ownerProgressing = TcgMessage_IsBusyRaw()
                    || TcgAnim_IsBusy()
                    || TcgTableAnimationActive(0);

    if (callback != (u32)BattleMainCB2)
    {
        if (uiCandidate && !gPaletteFade.active)
        {
            if (!sTcgPlayerUiCallbackSeen)
            {
                sTcgPlayerUiCallbackSeen = TRUE;
                sTcgPlayerUiCallback = callback;
            }
            if (callback == sTcgPlayerUiCallback)
                ownerProgressing = TRUE;
        }
    }
    else
    {
        sTcgPlayerUiCallbackSeen = FALSE;
        sTcgPlayerUiCallback = 0;
    }

    sig = TcgPlayerFlow_Signature(battler);
    if (TcgFlowGuard_Update(&sTcgPlayerFlowGuard, sig, ownerProgressing))
    {
        TcgPlayerFlow_Recover(battler);
        return TRUE;
    }

    if (sTcgPlayerFlowGuard.noProgressFrames == TCG_FLOW_PLAYER_HANG_FRAMES)
    {
        TCG_LOG(
            "[TCG-HANG] player-monitor b=%d kind=%d stage=%d frames=%d ctrl=%08X cb=%08X busy=%d msg=%d anim=%d",
            battler, sTcgPlayerFlowGuard.kind, sTcgPlayerFlowGuard.stage,
            sTcgPlayerFlowGuard.noProgressFrames,
            (u32)gBattlerControllerFuncs[battler], (u32)gMain.callback2,
            TcgTurn_IsBusy(), TcgMessage_IsBusyRaw(), TcgAnim_IsBusy());
    }
    return FALSE;
}

static void Task_TcgPlayerMonitor(u8 taskId)
{
    enum BattlerId battler = gTasks[taskId].data[0];

    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG)
     || gBattleOutcome != 0
     || !sTcgPlayerFlowGuard.active)
    {
        if (sTcgPlayerMonitorTaskId == taskId)
            sTcgPlayerMonitorTaskId = TASK_NONE;
        DestroyTask(taskId);
        return;
    }

    if (TcgPlayerFlow_TickWatchdog(battler))
    {
        if (sTcgPlayerMonitorTaskId == taskId)
            sTcgPlayerMonitorTaskId = TASK_NONE;
        DestroyTask(taskId);
    }
}

void TcgPlayerFlow_BeginWatch(u8 kind, u8 battler, u8 stage)
{
    u8 task;
    u16 budget;

    if (kind == TCG_FLOW_WAIT_NONE)
        return;

    if (sTcgPlayerFlowGuard.active
     && sTcgPlayerFlowGuard.kind == kind
     && sTcgPlayerFlowGuard.battler == battler)
    {
        TcgPlayerFlow_SetStage(stage);
    }
    else
    {
        budget = (sTcgPlayerFlowBudgetOverride != 0)
            ? sTcgPlayerFlowBudgetOverride : TCG_FLOW_PLAYER_RECOVER_FRAMES;
        TcgFlowGuard_Arm(&sTcgPlayerFlowGuard, kind, battler, stage, budget);
        sTcgPlayerUiCallbackSeen = FALSE;
        sTcgPlayerUiCallback = 0;
    }

    if (sTcgPlayerMonitorTaskId < NUM_TASKS
     && gTasks[sTcgPlayerMonitorTaskId].isActive
     && gTasks[sTcgPlayerMonitorTaskId].func == Task_TcgPlayerMonitor)
    {
        gTasks[sTcgPlayerMonitorTaskId].data[0] = battler;
        return;
    }

    task = CreateTask(Task_TcgPlayerMonitor, 1);
    if (task >= NUM_TASKS || !gTasks[task].isActive || gTasks[task].func != Task_TcgPlayerMonitor)
    {
        sTcgPlayerMonitorTaskId = TASK_NONE;
        TcgFlowGuard_Disarm(&sTcgPlayerFlowGuard);
        return;
    }
    sTcgPlayerMonitorTaskId = task;
    gTasks[task].data[0] = battler;
}

void TcgPlayerFlow_SetStage(u8 stage)
{
    bool32 wasUi = (sTcgPlayerFlowGuard.stage == TCG_FLOW_STAGE_UI_OPEN
                 || sTcgPlayerFlowGuard.stage == TCG_FLOW_STAGE_RETURNING);

    if (!sTcgPlayerFlowGuard.active || sTcgPlayerFlowGuard.stage == stage)
        return;
    TcgFlowGuard_SetStage(&sTcgPlayerFlowGuard, stage);
    if (stage == TCG_FLOW_STAGE_UI_OPEN || stage == TCG_FLOW_STAGE_RETURNING
     || wasUi)
    {
        sTcgPlayerUiCallbackSeen = FALSE;
        sTcgPlayerUiCallback = 0;
    }
}

void TcgPlayerFlow_EndWatch(void)
{
    TcgFlowGuard_Disarm(&sTcgPlayerFlowGuard);
    sTcgPlayerUiCallbackSeen = FALSE;
    sTcgPlayerUiCallback = 0;
    if (sTcgPlayerMonitorTaskId < NUM_TASKS
     && gTasks[sTcgPlayerMonitorTaskId].isActive
     && gTasks[sTcgPlayerMonitorTaskId].func == Task_TcgPlayerMonitor)
        DestroyTask(sTcgPlayerMonitorTaskId);
    sTcgPlayerMonitorTaskId = TASK_NONE;
}

void TcgPlayerFlow_ResetWatchdog(void)
{
    TcgPlayerFlow_EndWatch();
    TcgFlowGuard_Reset(&sTcgPlayerFlowGuard);
    sTcgPlayerFlowStalls = 0;
    sTcgPlayerFlowLastRecoveredKind = TCG_FLOW_WAIT_NONE;
    sTcgPlayerFlowBudgetOverride = 0;
    sTcgPlayerUiCallbackSeen = FALSE;
    sTcgPlayerUiCallback = 0;
}

bool32 TcgPlayerFlow_IsWatching(void)
{
    return sTcgPlayerFlowGuard.active;
}

bool32 TcgPlayerFlow_IsControllerRestored(enum BattlerId battler)
{
    if (battler >= gBattlersCount)
        return FALSE;
    return gBattlerControllerFuncs[battler] == PlayerHandleChooseAction
        || gBattlerControllerFuncs[battler] == PlayerBufferRunCommand;
}

u16 TcgPlayerFlow_GetStallFrames(void)
{
    return TcgFlowGuard_GetNoProgressFrames(&sTcgPlayerFlowGuard);
}

u16 TcgPlayerFlow_GetRecoveryCount(void)
{
    return sTcgPlayerFlowStalls;
}

u8 TcgPlayerFlow_GetLastRecoveredKind(void)
{
    return sTcgPlayerFlowLastRecoveredKind;
}

u16 TcgPlayerFlow_GetBudgetFrames(void)
{
    return (sTcgPlayerFlowGuard.budgetFrames != 0)
        ? sTcgPlayerFlowGuard.budgetFrames : TCG_FLOW_PLAYER_RECOVER_FRAMES;
}

void TcgPlayerFlow_SetBudgetFrames(u16 frames)
{
    if (frames == 0)
        return;
    sTcgPlayerFlowBudgetOverride = frames;
    TcgFlowGuard_SetBudget(&sTcgPlayerFlowGuard, frames);
}

static bool8 Tcg_TrainerNeedsTarget(u16 cardId)
{
    switch (TcgTrainerRules_TargetType(cardId))
    {
    case TCG_TRAINER_TARGET_OWN_BENCH:
    case TCG_TRAINER_TARGET_OWN_ANY:
    case TCG_TRAINER_TARGET_OPP_BENCH:
    case TCG_TRAINER_TARGET_OPP_ANY:
        return TRUE;
    default:
        return FALSE;
    }
}

static u8 Tcg_TrainerTargetSide(u16 cardId)
{
    return TcgTrainerRules_TargetSide(cardId);
}

static u8 Tcg_TrainerAnimationTarget(u16 cardId, enum BattlerId user, u8 exactSlot)
{
    u8 ownerSide = (user == B_BATTLER_0) ? B_SIDE_PLAYER : B_SIDE_OPPONENT;

    return TcgTrainerRules_GetAnimationTargetBattler(cardId, ownerSide, exactSlot);
}

static bool8 Tcg_TrainerTargetIsValid(u16 cardId, u8 slot)
{
    return TcgTrainerRules_IsValidTarget(cardId, slot);
}

static u8 Tcg_FindFirstTrainerTarget(u16 cardId)
{
    u8 slot = TcgTrainerRules_FindFirstTarget(cardId);

    if (slot != 0xFF)
        return slot;

    // Selector cards must open even when no target currently satisfies the
    // effect condition. Per-target validation runs when A is pressed.
    return TcgTrainerRules_FindFirstSelectableTarget(cardId, B_SIDE_PLAYER);
}

static void Tcg_ReturnPendingCardToHand(void)
{
    if (gTcgBattleState.pendingTrainerCard != 0)
    {
        if (!TcgHand_InsertCard(gTcgBattleState.pendingTrainerCard,
                                gTcgBattleState.pendingHandCardIndex))
            RecordDiscardedCard(B_SIDE_PLAYER, gTcgBattleState.pendingTrainerCard);
        gTcgBattleState.pendingHandCardIndex = 0xFF;
    }
    gTcgBattleState.pendingTrainerCard = 0;
    gTcgBattleState.pendingTrainerTarget = 0;
    memset(gTcgBattleState.pendingTrainerSelections, 0,
           sizeof(gTcgBattleState.pendingTrainerSelections));
    gTcgBattleState.pendingTrainerSelectionCount = 0;
}

static void Tcg_GetSlotNickname(u8 side, u8 slot, u8 *out)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];

    out[0] = EOS;
    if (slot >= PARTY_SIZE || GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE)
        return;

    GetMonData(&party[slot], MON_DATA_NICKNAME, out);
    StringGet_Nickname(out);
}

static void TcgPlayer_TrainerPickerPrint(u16 cardId, u8 count, u8 cursor)
{
    u16 optionCardId = cardId;
    const struct TcgCardInfo *info;
    const u8 *name;
    u8 line[96];
    u8 *ptr;

    (void)cardId;
    if (cursor < TCG_TRAINER_PICKER_MAX)
        optionCardId = sTcgTrainerPickerCards[cursor];
    info = GetTcgCardInfo(optionCardId);
    name = TcgCard_GetName(info);
    StringCopy(line, (name != NULL) ? name : COMPOUND_STRING("Card"));
    ptr = line + StringLength(line);
    *ptr++ = CHAR_SPACE;
    ptr = ConvertIntToDecimalStringN(ptr, cursor + 1, STR_CONV_MODE_LEFT_ALIGN, 2);
    *ptr++ = CHAR_SLASH;
    ConvertIntToDecimalStringN(ptr, count, STR_CONV_MODE_LEFT_ALIGN, 2);
    ptr = line + StringLength(line);
    *ptr++ = CHAR_NEWLINE;
    ptr = StringCopy(ptr, COMPOUND_STRING("A:OK  B:CANCEL"));
    *ptr = EOS;

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    TcgMessage_Print(B_WIN_MSG, line);
}

static void TcgPlayer_TrainerPickerLoad(u8 taskId, enum BattlerId battler)
{
    s16 *data = gTasks[taskId].data;
    u16 cardId = gTcgBattleState.pendingTrainerCard;
    u8 stage = (u8)data[4];
    u8 count;

    (void)battler;
    count = TcgTrainerCards_BuildSelectionList(cardId, B_SIDE_PLAYER, stage,
        gTcgBattleState.pendingTrainerSelections,
        gTcgBattleState.pendingTrainerSelectionCount,
        sTcgTrainerPickerCards, TCG_TRAINER_PICKER_MAX);
    if (count == 0)
    {
        data[0] = 2;
        return;
    }

    data[3] = count;
    data[5] = 0;
    data[6] = 4;
    data[0] = 6;
    // The picker waits for human input; do not treat an idle selection as a
    // stalled engine flow. The card remains pending in hand/limbo until A.
    TcgPlayerFlow_EndWatch();
    TcgPlayer_TrainerPickerPrint(cardId, count, 0);
}

static void TcgPlayer_CancelTrainerPicker(u8 taskId, enum BattlerId battler)
{
    PlaySE(SE_SELECT);
    TcgMessage_Reset();
    TcgTrainerCards_CancelPendingUse(B_SIDE_PLAYER);
    TcgPlayerFlow_EndWatch();
    TcgFlow_ReturnToMainMenu(battler);
    DestroyTask(taskId);
}

static void Task_TcgTrainerActivate(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    enum BattlerId battler = data[2];
    u16 cardId = gTcgBattleState.pendingTrainerCard;
    u8 target = gTcgBattleState.pendingTrainerTarget;

    switch (data[0])
    {
    case 0:
        {
            u8 line[64];
            TcgMessage_BuildPlayerPlay(cardId, line);
            gBattle_BG0_X = 0;
            gBattle_BG0_Y = 0;
            // Keep the play text visible through the animation instead of
            // letting TcgUi clear the window before the coin/result message.
            // The prompt makes the player confirm the card play before the
            // animation/effect starts.
            TcgMessage_ShowWait(B_WIN_MSG, line);
            data[0]++;
        }
        break;
    case 1:
        if (TcgMessage_IsBusy())
            return;
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RUNNING);
        data[7] = 0;
        {
            u8 targetBattler = Tcg_TrainerAnimationTarget(cardId, battler, target);

            if (targetBattler != 0xFF)
            {
                TcgAnim_StartTablePair(battler, targetBattler,
                                           TcgTrainerRules_GetAnimation(cardId));
                data[7] = 1;
            }
        }
        data[3] = 0;
        data[0] = 5;
        break;
    case 5:
        if (!TcgTableAnimationActive(0) || ++data[3] > 600)
        {
            u16 animId = TcgTrainerRules_GetAnimation(cardId);

            if (data[3] > 600)
                TcgAnim_AbortAndReset();
            // Only animations that actually change the background reload the
            // textbox. The helper also rebuilds B_WIN_MSG after a background
            // reload so its window tiles never become a black interior.
            // Bench-target Trainer cards skip the table animation entirely
            // (the target battler is 0xFF); restoring the battle layer here
            // without an animation corrupts the live textbox.
            if (data[7] != 0)
                TcgAnim_RestoreBattleLayerForAnimation(animId);
            TcgBattlerVisual_Settle(B_SIDE_PLAYER);
            TcgBattlerVisual_Settle(B_SIDE_OPPONENT);
            TcgMessage_PrepareWindow(B_WIN_MSG);
            if (TcgTrainerCards_SelectionRequired(cardId)
             && !ChallengeMenu_IsAutoBattleActive())
            {
                data[4] = 0; // selector stage
                data[5] = 0; // cursor
                data[6] = 0; // input lock
                memset(gTcgBattleState.pendingTrainerSelections, 0,
                       sizeof(gTcgBattleState.pendingTrainerSelections));
                gTcgBattleState.pendingTrainerSelectionCount = 0;
                TcgPlayer_TrainerPickerLoad(taskId, battler);
            }
            else
            {
                data[0] = 2;
            }
        }
        break;
    case 6:
        {
            u8 count = data[3];
            u8 cursor = data[5];
            u8 stage = data[4];

            if (data[6] > 0)
            {
                data[6]--;
                return;
            }
            if (JOY_NEW(DPAD_LEFT | DPAD_UP))
            {
                cursor = (cursor == 0) ? count - 1 : cursor - 1;
                PlaySE(SE_SELECT);
                data[5] = cursor;
                TcgPlayer_TrainerPickerPrint(cardId, count, cursor);
            }
            else if (JOY_NEW(DPAD_RIGHT | DPAD_DOWN))
            {
                cursor = (cursor + 1 >= count) ? 0 : cursor + 1;
                PlaySE(SE_SELECT);
                data[5] = cursor;
                TcgPlayer_TrainerPickerPrint(cardId, count, cursor);
            }
            else if (JOY_NEW(A_BUTTON))
            {
                PlaySE(SE_SELECT);
                if (gTcgBattleState.pendingTrainerSelectionCount < TCG_TRAINER_MAX_SELECTIONS)
                {
                    gTcgBattleState.pendingTrainerSelections[gTcgBattleState.pendingTrainerSelectionCount++] =
                        sTcgTrainerPickerCards[cursor];
                }
                stage++;
                data[4] = stage;
                if (stage >= TcgTrainerCards_GetSelectionStageCount(cardId))
                    data[0] = 2;
                else
                    TcgPlayer_TrainerPickerLoad(taskId, battler);
            }
            else if (JOY_NEW(B_BUTTON))
            {
                TcgPlayer_CancelTrainerPicker(taskId, battler);
            }
        }
        break;
    case 2:
        {
            u8 targetSide = Tcg_TrainerTargetSide(cardId);
            u8 targetNick[TCG_SLOT_NAME_BUFFER_LEN];
            TcgMessage_GetSlotName(targetSide, target, targetNick);
            // From this point the card may be in the discard pile; recovery
            // must never return it to hand after the effect executed.
            TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RESOLVING);
            bool8 success = TcgTrainerRules_ExecutePlayer(cardId, battler, target);
            TcgClampHandState();
            TcgSanitizeBattleSpecies();
            TcgHandleDirectFaints();
            TcgField_RefreshVisuals();
            CalculatePlayerPartyCount();

            enum BattlerId targetBattler = (targetSide == B_SIDE_PLAYER)
                ? (target == 0 ? B_BATTLER_0 : B_BATTLER_2)
                : (target == 0 ? B_BATTLER_1 : B_BATTLER_3);

            if (targetBattler == B_BATTLER_0 || targetBattler == B_BATTLER_1)
            {
                if (!ChallengeMenu_IsAutoBattleActive()
                 && gBattlerSpriteIds[targetBattler] < MAX_SPRITES && gSprites[gBattlerSpriteIds[targetBattler]].inUse)
                    DoBounceEffect(targetBattler, BOUNCE_MON, 7, 1);
            }
            else
            {
                TcgBench_PlaySlotFeedback(targetSide, target);
            }

            u8 line[64];
            if (!success)
            {
                PlaySE(SE_FAILURE);
                StringCopy(line, TCG_TEXT_NO_EFFECT);
                if (!TcgTrainerRules_ShouldConsume(cardId, FALSE))
                    Tcg_ReturnPendingCardToHand();
            }
            else
            {
                PlaySE(SE_USE_ITEM);
                TcgMessage_BuildPlayerTrainerResult(cardId, target, targetNick, line);
            }
            TcgUi_ShowMessageEx(B_WIN_MSG, line, 90);
            data[0]++;
        }
        break;
    case 3:
        if (TcgMessage_IsBusy())
            return;
        gTcgBattleState.pendingTrainerCard = 0;
        gTcgBattleState.pendingTrainerTarget = 0;
        memset(gTcgBattleState.pendingTrainerSelections, 0,
               sizeof(gTcgBattleState.pendingTrainerSelections));
        gTcgBattleState.pendingTrainerSelectionCount = 0;
        gTcgBattleState.pendingFieldCard = 0;
        gTcgBattleState.pendingHandCardIndex = 0xFF;
        gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
        gTcgBattleState.fieldTargetBlinkState = 0;
        TcgTurn_SetBusy(FALSE);
        UpdateTcgBenchHealthboxes();
        if (gBattleOutcome != 0)
        {
            TcgPlayerFlow_EndWatch();
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_NOTHING_FAINTED, 0);
            BtlController_Complete(battler);
        }
        else if (cardId == CARD_COMPUTER_ERROR)
        {
            // Computer Error ends the turn without an attack.
            TcgPlayerFlow_EndWatch();
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_NOTHING_FAINTED, 0);
            BtlController_Complete(battler);
        }
        else
        {
            TcgFlow_ReturnToMainMenu(battler);
        }
        DestroyTask(taskId);
        break;
    }
}

static void Tcg_TrainerCannotBeUsed(enum BattlerId battler)
{
    u16 cardId = gTcgBattleState.pendingTrainerCard;
    const u8 *failure = TcgTrainerRules_GetFailureText(cardId, B_SIDE_PLAYER);

    Tcg_ReturnPendingCardToHand();
    TcgTurn_SetBusy(FALSE);
    TcgUi_ShowMessageEx(B_WIN_MSG,
                        failure != NULL ? failure : TCG_TEXT_TRAINER_GENERIC, 90);
    TcgFlow_ReturnToMainMenu(battler);
}

static void Tcg_StartTrainerCardFlow(enum BattlerId battler)
{
    u16 cardId = gTcgBattleState.pendingTrainerCard;
    const struct TcgCardInfo *cardInfo = GetTcgCardInfo(cardId);

    if (cardInfo == NULL || !TcgTrainerRules_CanUse(cardId, B_SIDE_PLAYER))
    {
        Tcg_TrainerCannotBeUsed(battler);
        return;
    }

    TcgTurn_SetBusy(TRUE);
    gTcgBattleState.fieldTargetBlinkState = 0;
    memset(gTcgBattleState.pendingTrainerSelections, 0,
           sizeof(gTcgBattleState.pendingTrainerSelections));
    gTcgBattleState.pendingTrainerSelectionCount = 0;
    // The item is now being used: hide the board finger until the play
    // message, animation, optional picker and result finish and the main menu
    // reopens the board.
    TcgBattleUi_CloseBoard();

    if (Tcg_TrainerNeedsTarget(cardId))
    {
        u8 firstTarget = Tcg_FindFirstTrainerTarget(cardId);
        if (firstTarget == 0xFF)
        {
            Tcg_TrainerCannotBeUsed(battler);
            return;
        }
        if (!ChallengeMenu_IsAutoBattleActive())
        {
            gTcgBattleState.pendingFieldCard = cardId;
            gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_TRAINER_TARGET;
            TcgFieldSelection_StartPending(battler);
            return;
        }
        gTcgBattleState.pendingFieldCard = 0;
        gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
        gTcgBattleState.pendingTrainerTarget = firstTarget;
    }
    else
    {
        gTcgBattleState.pendingTrainerTarget = 0;
    }

    gBattlerControllerFuncs[battler] = BattleControllerDummy;
    {
        u8 task = CreateTask(Task_TcgTrainerActivate, 1);
        if (task >= NUM_TASKS || !gTasks[task].isActive || gTasks[task].func != Task_TcgTrainerActivate)
        {
            Tcg_TrainerCannotBeUsed(battler);
            return;
        }
        gTasks[task].data[0] = 0;
        gTasks[task].data[1] = 0;
        gTasks[task].data[2] = battler;
        TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_TRAINER, battler, TCG_FLOW_STAGE_MESSAGE);
    }
}

static void CompleteWhenViewedSummary(enum BattlerId battler)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        TcgFlow_ReturnToMainMenu(battler);
    }
}

static void Task_OpenSummaryAfterFade(enum BattlerId battler)
{
    if (!gPaletteFade.active)
    {
        gBattlerControllerFuncs[battler] = CompleteWhenViewedSummary;
        ReshowBattleScreenDummy();
        CloseMainBattleScreen();
        // Release the battle mon graphics while the summary owns its own
        // portrait manager; the heap then has room for the summary's dynamic
        // move/description windows. ReshowBattleScreenAfterMenu reloads them.
        FreeMonSpritesGfx();
        u8 side = gTcgBattleState.selectedFieldSide;
        u8 slot = gTcgBattleState.selectedFieldSlot;
        enum BattleTrainer trainer = (side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
        // TCG field slots are sparse: a Benched Pokémon can live in slot 3
        // while slot 2 is empty and gPartiesCount is lower than the selected
        // index. Never clamp the player's selected bench mon back to Active.
        u8 maxSlot = MAX_FIELD_POKEMON - 1;
        if (slot > maxSlot)
            slot = maxSlot;
        ShowPokemonSummaryScreen(SUMMARY_MODE_LOCK_MOVES, gParties[trainer], slot, maxSlot, CB2_SetUpReshowBattleScreenAfterMenu2);
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_UI_OPEN);
    }
}

static void OpenSummaryFromBattle(enum BattlerId battler)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
    gBattlerControllerFuncs[battler] = Task_OpenSummaryAfterFade;
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_SUMMARY, battler, TCG_FLOW_STAGE_FADE);
}

// Card-viewer summary: remember which controller owned the card so returning
// from the summary reopens the exact same card view instead of dropping back
// to the main action menu.
static EWRAM_DATA u8 sTcgCardSummaryReturnKind = 0;

static void CompleteWhenViewedCardSummary(enum BattlerId battler)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        u8 kind = sTcgCardSummaryReturnKind;

        sTcgCardSummaryReturnKind = 0;
        TcgPlayerFlow_EndWatch();
        if (kind == 1)
            gBattlerControllerFuncs[battler] = Task_HandlePokemonActionSubMenu;
        else if (kind == 2)
            gBattlerControllerFuncs[battler] = HandleInputChooseMove;
        else
            gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
    }
}

static void Task_OpenCardSummaryAfterFade(enum BattlerId battler)
{
    if (!gPaletteFade.active)
    {
        u8 side = TcgBattleUi_GetCardViewSide();
        u8 slot = TcgBattleUi_GetCardViewSlot();
        enum BattleTrainer trainer = (side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
        u8 maxSlot = MAX_FIELD_POKEMON - 1;

        gBattlerControllerFuncs[battler] = CompleteWhenViewedCardSummary;
        ReshowBattleScreenDummy();
        CloseMainBattleScreen();
        FreeMonSpritesGfx();
        if (slot > maxSlot)
            slot = maxSlot;
        ShowPokemonSummaryScreen(SUMMARY_MODE_LOCK_MOVES, gParties[trainer], slot, maxSlot, CB2_SetUpReshowBattleScreenAfterMenu2);
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_UI_OPEN);
    }
}

static bool8 TcgPlayer_OpenCardSummary(enum BattlerId battler)
{
    if (!TcgBattleUi_IsCardOpen() || TcgBattleUi_IsCardClosing())
        return FALSE;
    if (gBattlerControllerFuncs[battler] == Task_HandlePokemonActionSubMenu)
        sTcgCardSummaryReturnKind = 1;
    else if (gBattlerControllerFuncs[battler] == HandleInputChooseMove)
        sTcgCardSummaryReturnKind = 2;
    else
        return FALSE;

    PlaySE(SE_SELECT);
    TcgBattleUi_PrepareCardViewAfterMenu();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
    gBattlerControllerFuncs[battler] = Task_OpenCardSummaryAfterFade;
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_SUMMARY, battler, TCG_FLOW_STAGE_FADE);
    return TRUE;
}

static bool8 TcgPowerSlotAllowed(u16 powerId, u8 slot)
{
    if (slot == 0 && (powerId == 52 || powerId == 59))
        return FALSE; // Helping Hand / Step In are Bench-only.
    if (slot > 0 && powerId == 18)
        return FALSE; // Cowardice is Active-only.
    return TRUE;
}

static u16 TcgPlayer_TaskPowerId(u8 taskId)
{
    u8 slot = gTasks[taskId].data[2];
    const struct TcgCardInfo *info;

    if (slot >= PARTY_SIZE)
        return 0;
    info = GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][slot]));
    return (info != NULL) ? TcgChallenges_GetCardPowerId(info) : 0;
}

static void TcgPlayer_PowerPickerPrint(u16 powerId, u8 count, u8 cursor)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(sTcgPowerPickerCards[cursor]);
    const u8 *name = TcgCard_GetName(info);
    u8 line[96];
    u8 *ptr;

    (void)powerId;
    StringCopy(line, (name != NULL) ? name : COMPOUND_STRING("Card"));
    ptr = line + StringLength(line);
    *ptr++ = CHAR_SPACE;
    ptr = ConvertIntToDecimalStringN(ptr, cursor + 1, STR_CONV_MODE_LEFT_ALIGN, 2);
    *ptr++ = CHAR_SLASH;
    ConvertIntToDecimalStringN(ptr, count, STR_CONV_MODE_LEFT_ALIGN, 2);
    ptr = line + StringLength(line);
    *ptr++ = CHAR_NEWLINE;
    ptr = StringCopy(ptr, COMPOUND_STRING("A:OK  B:CANCEL"));
    *ptr = EOS;

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    TcgMessage_Print(B_WIN_MSG, line);
}

static bool8 TcgPlayer_PowerPickerLoad(u8 taskId, enum BattlerId battler)
{
    s16 *data = gTasks[taskId].data;
    u16 powerId = TcgPlayer_TaskPowerId(taskId);
    u8 stage = (u8)data[6];
    u8 count;

    (void)battler;
    count = TcgPower_BuildSelectionList(powerId, B_SIDE_PLAYER, stage,
        gTcgBattleState.pendingPowerSelections,
        gTcgBattleState.pendingPowerSelectionCount,
        sTcgPowerPickerCards, TCG_POWER_PICKER_MAX);
    if (count == 0)
        return FALSE;

    data[8] = count; // option count
    data[7] = 0;     // cursor
    data[9] = 4;     // input lock
    data[0] = 3;     // picker input state
    TcgPlayerFlow_EndWatch();
    TcgPlayer_PowerPickerPrint(powerId, count, 0);
    return TRUE;
}

static void Task_TcgPlayerPowerAnimation(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    enum BattlerId battler = data[1];
    u8 slot = data[2];

    switch (data[0])
    {
    case 0:
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RUNNING);
        gBattlerControllerFuncs[battler] = BattleControllerDummy;
        data[10] = 0;
        if (slot == 0)
        {
            // data[4] already holds the mapped Power animation id.
            TcgAnim_StartTablePair(battler, battler, data[4]);
            data[10] = 1;
        }
        else
        {
            // A Bench Power is represented only by its own bench-slot
            // feedback; do not animate the visible Active or the shared frame.
            TcgBench_PlaySlotFeedback(B_SIDE_PLAYER, slot);
        }
        data[0] = 1;
        break;
    case 1:
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RUNNING);
        if (TcgTableAnimationActive(0))
        {
            if (++data[5] < 600)
                return;
            TcgAnim_AbortAndReset();
            data[5] = 0;
        }
        if (data[10] != 0)
            TcgAnim_RestoreBattleLayerForAnimation(data[4]);
        TcgField_RefreshVisuals();
        if (TcgPower_SelectionRequired(TcgPlayer_TaskPowerId(taskId))
         && !ChallengeMenu_IsAutoBattleActive())
        {
            data[6] = 0; // stage
            data[7] = 0; // cursor
            data[8] = 0; // option count
            data[9] = 0; // input lock
            memset(gTcgBattleState.pendingPowerSelections, 0,
                   sizeof(gTcgBattleState.pendingPowerSelections));
            gTcgBattleState.pendingPowerSelectionCount = 0;
            if (TcgPlayer_PowerPickerLoad(taskId, battler))
                break;
        }
        data[0] = 2;
        break;
    case 3:
        {
            u16 powerId = TcgPlayer_TaskPowerId(taskId);
            u8 count = data[8];
            u8 cursor = data[7];
            u8 stage = data[6];

            if (data[9] > 0)
            {
                data[9]--;
                return;
            }
            if (JOY_NEW(DPAD_LEFT | DPAD_UP))
            {
                cursor = (cursor == 0) ? count - 1 : cursor - 1;
                PlaySE(SE_SELECT);
                data[7] = cursor;
                TcgPlayer_PowerPickerPrint(powerId, count, cursor);
            }
            else if (JOY_NEW(DPAD_RIGHT | DPAD_DOWN))
            {
                cursor = (cursor + 1 >= count) ? 0 : cursor + 1;
                PlaySE(SE_SELECT);
                data[7] = cursor;
                TcgPlayer_PowerPickerPrint(powerId, count, cursor);
            }
            else if (JOY_NEW(A_BUTTON))
            {
                PlaySE(SE_SELECT);
                if (gTcgBattleState.pendingPowerSelectionCount < TCG_TRAINER_MAX_SELECTIONS)
                {
                    gTcgBattleState.pendingPowerSelections[gTcgBattleState.pendingPowerSelectionCount++] =
                        sTcgPowerPickerCards[cursor];
                }
                stage++;
                data[6] = stage;
                if (stage >= TcgPower_GetSelectionStageCount(powerId)
                 || !TcgPlayer_PowerPickerLoad(taskId, battler))
                    data[0] = 2;
            }
            else if (JOY_NEW(B_BUTTON))
            {
                PlaySE(SE_SELECT);
                TcgMessage_Reset();
                TcgPower_CancelPendingUse(B_SIDE_PLAYER);
                TcgPlayerFlow_EndWatch();
                TcgFlow_ReturnToMainMenu(battler);
                DestroyTask(taskId);
            }
        }
        break;
    case 2:
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RESOLVING);
        sTcgPowerAnimationRunning = TRUE;
        TcgPlayer_ResolvePower(battler, slot);
        sTcgPowerAnimationRunning = FALSE;
        if (gBattleOutcome == 0)
        {
            TcgFlow_ReturnToMainMenu(battler);
        }
        else
        {
            TcgPlayerFlow_EndWatch();
        }
        DestroyTask(taskId);
        break;
    }
}

static bool8 TcgPlayer_TryUsePower(enum BattlerId battler, u8 slot)
{
    u16 cardId;
    const struct TcgCardInfo *info;
    enum BattlerId active = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);

    if (slot >= PARTY_SIZE)
        return FALSE;

    cardId = GetMonCardId(&gParties[B_TRAINER_PLAYER][slot]);
    info = GetTcgCardInfo(cardId);
    if (info == NULL || TcgChallenges_GetCardPowerId(info) == 0)
        return FALSE;

    if (!TcgPowerIsManuallyActivatable(TcgChallenges_GetCardPowerId(info))
     || !TcgPowerSlotAllowed(TcgChallenges_GetCardPowerId(info), slot))
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_PASSIVE_POWER);
        return FALSE;
    }

    if (slot == 0
     && ((gBattleMons[active].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
      || gBattleMons[active].volatiles.confusionTurns > 0))
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_POWER_BLOCKED_STATUS);
        return FALSE;
    }

    if (gTcgBattleState.goopGasActive[B_SIDE_PLAYER]
     || gTcgBattleState.goopGasActive[B_SIDE_OPPONENT])
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_POWER_BLOCKED_GLOBAL);
        return FALSE;
    }

    if (gTcgBattleState.powerUsedThisTurn[slot])
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_POWER_ALREADY);
        return FALSE;
    }

    if (!TcgPower_CanActivate(B_SIDE_PLAYER, slot, TcgChallenges_GetCardPowerId(info)))
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TcgPower_GetBlockText(TcgChallenges_GetCardPowerId(info)));
        return FALSE;
    }

    // H4.4: Shift falls back to any opponent non-Colorless Pok mon when the
    // own field has no valid type target.
    if (TcgChallenges_GetCardPowerId(info) == 10 && gTcgBattleState.pendingPowerTargetSlot == 0xFF)
    {
        bool8 hasOwnTarget = FALSE;
        gTcgBattleState.pendingPowerSourceSlot = slot;
        for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
        {
            if (TcgPower_IsValidTarget(B_SIDE_PLAYER, s, 10))
            {
                hasOwnTarget = TRUE;
                break;
            }
        }
        if (!hasOwnTarget)
            return TcgPlayer_StartPowerResolution(battler, slot);
    }

    // H3.85: a Power whose card text lets the player choose the field target
    // opens the selector before its animation/resolution. The selector stores
    // the slot and calls TcgPlayer_StartPowerResolution().
    if (TcgPower_NeedsFieldTarget(TcgChallenges_GetCardPowerId(info))
     && gTcgBattleState.pendingPowerTargetSlot == 0xFF)
    {
        if (ChallengeMenu_IsAutoBattleActive())
        {
            u16 powerId = TcgChallenges_GetCardPowerId(info);

            for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            {
                if (TcgPower_IsValidTarget(B_SIDE_PLAYER, s, powerId))
                {
                    gTcgBattleState.pendingPowerTargetSlot = s;
                    break;
                }
            }
        }
        else
        {
            return TcgPlayer_StartPowerTargetSelection(battler, slot, TcgChallenges_GetCardPowerId(info));
        }
    }

    return TcgPlayer_StartPowerResolution(battler, slot);
}

static bool8 TcgPlayer_StartPowerResolution(enum BattlerId battler, u8 slot)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][slot]));

    if (info == NULL)
        return FALSE;

    if (!sTcgPowerAnimationRunning)
    {
        u8 task = CreateTask(Task_TcgPlayerPowerAnimation, 1);
        if (task < NUM_TASKS && gTasks[task].isActive && gTasks[task].func == Task_TcgPlayerPowerAnimation)
        {
            gBattlerControllerFuncs[battler] = BattleControllerDummy;
            gTasks[task].data[0] = 0;
            gTasks[task].data[1] = battler;
            gTasks[task].data[2] = slot;
            gTasks[task].data[3] = info->cardId;
            gTasks[task].data[4] = TcgPowerAnimation(TcgChallenges_GetCardPowerId(info));
            TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_POWER, battler, TCG_FLOW_STAGE_RUNNING);
            return TRUE;
        }
    }

    return TcgPlayer_ResolvePower(battler, slot);
}

static bool8 TcgPlayer_ResolvePower(enum BattlerId battler, u8 slot)
{
    u16 cardId = GetMonCardId(&gParties[B_TRAINER_PLAYER][slot]);
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

    if (info == NULL)
        return FALSE;

    // Queue the Power announcement before resolving the effect. Coin flips and
    // the result message are appended after it, so the player reads
    // Power -> coin -> result in that order.
    PlaySE(SE_USE_ITEM);
    if (TcgChallenges_GetCardPowerName(info) != NULL && TcgChallenges_GetCardPowerName(info)[0] != EOS)
    {
        u8 line[48];
        u8 *ptr = line;

        GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_NICKNAME, ptr);
        StringGet_Nickname(ptr);
        ptr = StringCopy(ptr + StringLength(ptr), TCG_TEXT_POWER_POSSESSIVE);
        ptr = StringCopy(ptr, TcgChallenges_GetCardPowerName(info));
        ptr = StringCopy(ptr, TCG_TEXT_POWER_SUFFIX);
        *ptr = EOS;
        TcgUi_ShowMessage(B_WIN_MSG, line);
    }

    if (!ExecutePokemonPower(cardId, slot, battler))
    {
        PlaySE(SE_FAILURE);
        return FALSE;
    }

    TcgHandleDirectFaints();
    if (gBattleOutcome != 0)
    {
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_NOTHING_FAINTED, 0);
        BtlController_Complete(battler);
        return TRUE;
    }

    TcgField_RefreshVisuals();
    return TRUE;
}

static bool8 TcgPlayer_StartPowerTargetSelection(enum BattlerId battler, u8 slot, u16 powerId)
{
    u8 target = 0xFF;

    gTcgBattleState.pendingPowerSourceSlot = slot;
    for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
    {
        if (TcgPower_IsValidTarget(B_SIDE_PLAYER, s, powerId))
        {
            target = s;
            break;
        }
    }

    if (target == 0xFF)
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_POWER_TARGET_INVALID);
        return FALSE;
    }

    gTcgBattleState.pendingPowerId = powerId;
    gTcgBattleState.pendingPowerSourceSlot = slot;
    gTcgBattleState.pendingPowerTargetSlot = 0xFF;

    TryToHideMoveInfoWindow();
    PlaySE(SE_SELECT);
    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_POWER_TARGET;
    sTcgFieldSelectCard = GetMonCardId(&gParties[B_TRAINER_PLAYER][slot]);
    sTcgMainActionMenu = FALSE;
    sTcgFieldBlinkTimer = 0;
    gTcgBattleState.selectedFieldSide = B_SIDE_PLAYER;
    gTcgBattleState.selectedFieldSlot = target;
    gTcgBattleState.fieldTargetBlinkState = 0;
    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
    TcgBenchUi_HideActionCursor();
    TcgBenchUi_HideSelection();
    for (u32 i = 0; i < 4; i++)
        ActionSelectionDestroyCursorAt(i);

    StringCopy(sTcgFieldPrompt, (powerId == 8)
        ? TCG_TEXT_HEAL_TARGET_PROMPT : TCG_TEXT_POWER_TARGET_PROMPT);
    TcgFieldSelection_ShowStaticPrompt();
    TcgFieldSelection_RefreshCursor(B_SIDE_PLAYER, target);
    TcgPlayerFlow_EndWatch();
    gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;
    return TRUE;
}

static void TcgPlayer_AttachEnergyAction(enum BattlerId battler, u8 slot)
{
    if (gBattleTurnCounter == 0 && gTcgBattleState.firstTurnFirstPlayer)
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_TURN1_NO_ENERGY);
        return;
    }
    if (gTcgBattleState.energyAttachedSide == B_SIDE_PLAYER)
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_ENERGY_ALREADY);
        return;
    }
    if (!gTcgBattleState.energyAvailable[B_SIDE_PLAYER])
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_NO_ENERGY_AVAILABLE);
        return;
    }
    // Close the card and clear its shadow before starting the attach
    // animation/message so the animation never runs under a dimmed board.
    TcgBattleUi_CloseCard();
    AttachTurnEnergyToSlot(B_SIDE_PLAYER, slot);
    TcgEnergy_PlayAttachAnimation(B_SIDE_PLAYER, slot,
        gTcgBattleState.lastAttachedEnergyType[B_SIDE_PLAYER]);
    PlaySE(SE_M_STAT_INCREASE);
    if (slot == 0 && !ChallengeMenu_IsAutoBattleActive())
        DoBounceEffect(0, BOUNCE_MON, 7, 1);
    UpdateTcgBenchHealthboxes();
    {
        u8 eType = gTcgBattleState.lastGeneratedEnergyType[B_SIDE_PLAYER];
        u8 nick[POKEMON_NAME_LENGTH + 1];
        u8 lineBuf[48];
        u8 *ptr;

        if (eType >= NUM_ENERGY_TYPES)
            eType = ENERGY_COLORLESS;
        GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_NICKNAME, nick);
        StringGet_Nickname(nick);
        ptr = StringCopy(lineBuf, TCG_TEXT_ATTACHED);
        ptr = StringCopy(ptr, sTcgEnergyNames[eType]);
        ptr = StringCopy(ptr, TCG_TEXT_ENERGY_TO);
        ptr = StringCopy(ptr, nick);
        *ptr++ = CHAR_EXCL_MARK;
        *ptr = EOS;
        TcgUi_ShowMessageEx(B_WIN_MSG, lineBuf, 70);
    }
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_ACTION_MENU, battler, TCG_FLOW_STAGE_MESSAGE);
    gBattlerControllerFuncs[battler] = TcgPlayer_RebuildActionSubMenuAfterMessage;
}

static bool8 TcgPlayer_TryRetreatAction(enum BattlerId battler)
{
    u8 cost = GetTcgPlayerRetreatCost();
    bool8 hasBench = FALSE;

    for (u8 i = 1; i < MAX_FIELD_POKEMON; i++)
    {
        if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP) > 0)
        {
            hasBench = TRUE;
            break;
        }
    }
    if (gTcgBattleState.slotEnergyCount[B_SIDE_PLAYER][0] < cost)
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_NOT_ENOUGH_ENERGY);
        return TRUE;
    }
    if (!hasBench)
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_NO_BENCH);
        return TRUE;
    }
    if (!CanPlayerRetreatThisTurn())
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, gTcgBattleState.retreatedThisTurn
            ? TCG_TEXT_RETREAT_ALREADY : TCG_TEXT_CANNOT_RETREAT);
        return TRUE;
    }
    if (gBattleMons[battler].status1 & STATUS1_SLEEP)
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_ATTACK_ASLEEP);
        return TRUE;
    }
    if (gBattleMons[battler].status1 & STATUS1_PARALYSIS)
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_ATTACK_PARALYZED);
        return TRUE;
    }
    TcgBattleUi_CloseCard();
    if (!TcgPlayer_StartRetreatSelection(battler))
        return TRUE;
    TcgBattleUi_ShowSelectionCursor(gTcgBattleState.selectedFieldSide,
        gTcgBattleState.selectedFieldSlot);
    return TRUE;
}

static bool8 TcgPlayer_ActiveAttackAllowed(void)
{
    // TCG Pocket rule: only the player going first cannot attack on turn 1.
    // A usable Active Power still keeps the Play action available.
    return !(gBattleTurnCounter == 0
          && gTcgBattleState.firstTurnFirstPlayer
          && !TcgPlayer_PowerUsableAtSlot(0));
}

static void Task_HandlePokemonActionSubMenu(enum BattlerId battler)
{
    u8 side;
    u8 slot;

    TcgBattleUi_FlushCardDraw();
    if (TcgMessage_IsBusy())
        return;
    if (!TcgBattleUi_IsCardOpen())
        return;
    if (TcgBattleUi_IsCardRaiseAnimating())
        return;

    side = TcgBattleUi_GetCardViewSide();
    slot = TcgBattleUi_GetCardViewSlot();

    if (JOY_NEW(SELECT_BUTTON) && TcgPlayer_OpenCardSummary(battler))
        return;

    if (JOY_NEW(DPAD_ANY))
    {
        u8 direction = JOY_NEW(DPAD_UP) ? DPAD_UP
                     : JOY_NEW(DPAD_DOWN) ? DPAD_DOWN
                     : JOY_NEW(DPAD_LEFT) ? DPAD_LEFT : DPAD_RIGHT;
        TcgBattleUi_MoveCardFocus(direction);
        PlaySE(SE_SELECT);
        return;
    }

    if (JOY_NEW(START_BUTTON) && TcgBattleUi_GetCardFocusKind() == 1)
    {
        PlaySE(SE_SELECT);
        TcgBattleUi_ToggleCardMoveInfo();
        return;
    }

    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        if (TcgBattleUi_IsCardMoveInfoOpen())
        {
            TcgBattleUi_CloseCardMoveInfo();
            return;
        }
        if (TcgBattleUi_IsCardMoveMode()
         || (side == B_SIDE_OPPONENT && TcgBattleUi_GetCardFocusKind() == 1))
        {
            TcgBattleUi_SetCardMoveMode(FALSE);
            return;
        }
        TcgBattleUi_CloseCardAnimated();
        TcgFlow_ReturnToMainMenu(battler);
        return;
    }

    if (!JOY_NEW(A_BUTTON))
        return;

    if (TcgBattleUi_GetCardActionCount() == 0)
    {
        PlaySE(SE_SELECT);
        TcgBattleUi_CloseCardAnimated();
        TcgFlow_ReturnToMainMenu(battler);
        return;
    }

    if (side == B_SIDE_OPPONENT)
    {
        // Rival cards only expose View: entering their attack rows is a
        // read-only inspection, so confirming a move never executes it and
        // instead explains that the opposing side's moves cannot be used.
        if (TcgBattleUi_GetCardFocusKind() == 1)
        {
            PlaySE(SE_FAILURE);
            TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_FOE_MOVES);
            return;
        }
        if (TcgBattleUi_GetCardMoveCount() == 0)
            return;
        PlaySE(SE_SELECT);
        TcgBattleUi_SetCardMoveMode(TRUE);
        return;
    }

    if (TcgBattleUi_IsCardMoveMode())
    {
        if (slot == 0)
        {
            // Active move rows are handled by TcgHandleInputChooseMove.
            TcgBattleUi_SetCardMoveMode(FALSE);
            return;
        }
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][slot]));
            u8 moveIdx = TcgBattleUi_GetCardMove();

            if (moveIdx == 0 && info != NULL && TcgChallenges_GetCardPowerId(info) != 0)
            {
                if (TcgPlayer_TryUsePower(battler, slot))
                {
                    TcgBattleUi_CloseCard();
                    if (gBattlerControllerFuncs[battler] == Task_HandlePokemonActionSubMenu)
                        TcgFlow_ReturnToMainMenu(battler);
                }
                return;
            }
            PlaySE(SE_FAILURE);
            TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_BENCH_CANNOT_ATTACK);
            return;
        }
    }

    {
        u8 action = TcgBattleUi_GetCardAction();

        if (action == TCG_CARD_ACTION_PLAY)
        {
            if (slot != 0)
            {
                // Bench Play always moves the pointer into the move list. The
                // first row is the Ability when present; confirming an attack
                // there is what shows the "can't be used from the Bench" notice.
                PlaySE(SE_SELECT);
                sTcgBenchMoveSlot = slot;
                TcgBattleUi_SetCardMoveMode(TRUE);
                return;
            }

            if (!TcgPlayer_ActiveAttackAllowed())
            {
                PlaySE(SE_FAILURE);
                // Keep the card viewer open and show the notice in the bottom
                // strip, matching the move-selection turn-1 block message.
                TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_TURN1_NO_ATTACK);
                return;
            }
            if (gTcgBattleState.energyAvailable[B_SIDE_PLAYER]
             && gTcgBattleState.energyAttachedSide != B_SIDE_PLAYER)
            {
                PlaySE(SE_SELECT);
                TcgPlayer_ShowEnergyFightPrompt(battler);
                return;
            }
            PlaySE(SE_SELECT);
            TcgPlayer_OpenFightMenu(battler);
            return;
        }
        if (action == TCG_CARD_ACTION_ATTACH)
        {
            PlaySE(SE_SELECT);
            TcgPlayer_AttachEnergyAction(battler, slot);
            return;
        }
        if (action == TCG_CARD_ACTION_RETREAT)
        {
            if (slot != 0)
            {
                PlaySE(SE_FAILURE);
                return;
            }
            PlaySE(SE_SELECT);
            TcgPlayer_TryRetreatAction(battler);
            return;
        }
    }
}

static bool8 TcgPlayer_CanAttachEnergyNow(void)
{
    return gTcgBattleState.energyAvailable[B_SIDE_PLAYER]
        && gTcgBattleState.energyAttachedSide != B_SIDE_PLAYER;
}

static void InitPokemonActionSubMenu(enum BattlerId battler)
{
    u8 side = gTcgBattleState.selectedFieldSide;
    u8 slot = gTcgBattleState.selectedFieldSlot;
    bool8 canAttach = TcgPlayer_CanAttachEnergyNow();

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    TcgBattleUi_OpenCard(side, slot);
    if (side == B_SIDE_PLAYER)
    {
        if (slot == 0)
        {
            TcgBattleUi_SetCardActions(3, TRUE);
            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_PLAY, TcgPlayer_ActiveAttackAllowed());
            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_ATTACH, canAttach);
            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_RETREAT, TRUE);
        }
        else
        {
            TcgBattleUi_SetCardActions(2, FALSE);
            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_PLAY, TRUE);
            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_ATTACH, canAttach);
        }
    }
    else
    {
        // Rival cards cannot be played, attached or retreated; expose a single
        // View action that opens their attack list as read-only.
        TcgBattleUi_SetCardActions(1, FALSE);
    }
    TcgBattleUi_SetCardMoveMode(FALSE);
    sTcgMainActionMenu = FALSE;
    TcgBenchUi_HideActionCursor();
    TcgPlayerFlow_EndWatch();
    gBattlerControllerFuncs[battler] = Task_HandlePokemonActionSubMenu;
}

static void TcgPlayer_RebuildActionSubMenuAfterMessage(enum BattlerId battler)
{
    if (TcgMessage_IsBusy())
        return;

    // The Energy attach path queues a cosmetic animation. Do not re-open the
    // action menu while that animation still owns BG0/palettes and the table
    // animation task; doing so left the menu and the animation fighting and
    // produced an apparent softlock after Attach Energy. Wait for it, with a
    // bounded watchdog, then restore the battle presentation before input.
    if (TcgAnim_IsBusy() || !IsBattleAnimScriptIdle())
    {
        if (++sTcgActionMenuAnimWait < 600)
            return;
        TcgAnim_AbortAndReset();
        sTcgActionMenuAnimWait = 0;
    }
    else
    {
        sTcgActionMenuAnimWait = 0;
    }

    // Only rebuild BG0/textbox for Energy animations that actually change the
    // background (Gather Fire / Fire generation). The old unconditional
    // reload deadlocked the message owner after Attach Energy and Drew Cards.
    TcgAnim_RestoreBattleLayerForAnimation(TcgEnergy_GetAnimation(
        gTcgBattleState.lastAttachedEnergyType[B_SIDE_PLAYER]));
    // Attach consumed the action; return to the board instead of leaving the
    // player inside the card viewer.
    TcgFlow_ReturnToMainMenu(battler);
}

static void TcgPlayer_ShowFullScreenMessage(enum BattlerId battler, const u8 *text)
{
    sTcgMainActionMenu = FALSE;

    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();
    TcgBenchUi_HideActionCursor();
    TcgBenchUi_HideSelection();
    for (u32 i = 0; i < 4; i++)
        ActionSelectionDestroyCursorAt(i);

    // Informative/error notices own the whole message box; the side windows
    // live on the other BG0 row and stay off-screen while BG0_Y is zero.
    TcgUi_ShowMessage(B_WIN_MSG, text);
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_ACTION_MENU, battler, TCG_FLOW_STAGE_MESSAGE);
    gBattlerControllerFuncs[battler] = TcgPlayer_FullScreenMessageWait;
}

static void TcgPlayer_FullScreenMessageWait(enum BattlerId battler)
{
    if (TcgMessage_IsBusy())
        return;

    TcgPlayerFlow_EndWatch();
    PlayerHandleChooseAction(battler);
}

static void Task_TcgPlayerRetreatPresentation(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    enum BattlerId battler = data[0];
    u8 slot = data[1];

    switch (data[2])
    {
    case 0:
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_MESSAGE);
        if (TcgMessage_IsBusy())
            return;

        TcgBattlerVisual_ReleaseSwitch(B_SIDE_PLAYER);
        TcgUi_ShowMessageEx(B_WIN_MSG, sTcgRetreatSentOutText, 60);
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RUNNING);
        data[2] = 1;
        break;
    case 1:
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RUNNING);
        if (TcgMessage_IsBusy())
            return;

        // Retreat triggers keep their original order after both Retreat lines.
        TcgHandleManualRetreatTriggers(B_SIDE_PLAYER, slot);
        data[2] = 2;
        break;
    case 2:
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RETURNING);
        if (TcgMessage_IsBusy())
            return;

        TcgFlow_ReturnToMainMenu(battler);
        DestroyTask(taskId);
        break;
    }
}

static void Tcg_SetBattlerSpriteInvisible(enum BattlerId battler, bool8 invisible)
{
    if (battler < gBattlersCount
     && gBattlerSpriteIds[battler] < MAX_SPRITES
     && gSprites[gBattlerSpriteIds[battler]].inUse)
        gSprites[gBattlerSpriteIds[battler]].invisible = invisible;
}

static void Tcg_SetTrainerSpriteInvisible(enum BattlerId battler, bool8 invisible)
{
    u8 spriteId;

    if (battler >= MAX_BATTLERS_COUNT)
        return;

    spriteId = gBattleStruct->trainerSlideSpriteIds[battler];
    if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
        gSprites[spriteId].invisible = invisible;
}

static void TcgFieldSelection_ShowStaticPrompt(void)
{
    if (sTcgFieldPrompt[0] == EOS)
        return;

    // Field selection is not a side-button menu. Use the normal full-width
    // message box on the message row, hide the side windows and keep the prompt
    // until the player confirms or cancels.
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    TcgMessage_Print(B_WIN_MSG, sTcgFieldPrompt);
    sTcgFieldPromptNeedsRefresh = FALSE;
}

static void TcgFieldSelection_ShowMessage(u8 windowId, const u8 *text)
{
    // Full-screen error/informative notice. TcgUi saves the current BG0 scroll
    // (the prompt row), moves to the message row and restores it afterwards.
    TcgUi_ShowMessageEx(windowId, text, 70);
}

static void TcgFieldSelection_SetCardPrompt(u16 cardId, const u8 *prefix, const u8 *suffix)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *name = TcgCard_GetName(info);
    u8 *ptr;

    sTcgFieldPrompt[0] = EOS;
    ptr = StringCopy(sTcgFieldPrompt, prefix);
    ptr = StringCopy(ptr, (name != NULL) ? name : TCG_TEXT_A_CARD);
    ptr = StringCopy(ptr, suffix);
    *ptr = EOS;
}

static void TcgFieldSelection_ShowErrorAndPrompt(const u8 *text)
{
    // Show the error in the full-width box; Task_HandleFieldSelection will
    // redraw the static prompt once the message queue drains.
    sTcgFieldPromptNeedsRefresh = TRUE;
    TcgFieldSelection_ShowMessage(B_WIN_MSG, text);
}

static void TcgFieldSelection_ShowEvolveError(u8 slot, u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *name = TcgCard_GetName(info);
    u8 nick[POKEMON_NAME_LENGTH + 1];
    u8 *ptr;

    Tcg_GetSlotNickname(B_SIDE_PLAYER, slot, nick);
    if (nick[0] == EOS)
    {
        TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_NO_PKMN_EVOLVE);
        return;
    }

    ptr = StringCopy(sTcgFieldError, nick);
    ptr = StringCopy(ptr, TCG_TEXT_CANNOT_EVOLVE_INTO_SUFFIX);
    ptr = StringCopy(ptr, (name != NULL) ? name : TCG_TEXT_A_CARD);
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
    TcgFieldSelection_ShowErrorAndPrompt(sTcgFieldError);
}

static void TcgFieldSelection_RefreshCursor(u8 side, u8 slot)
{
    // Field selection uses the same finger cursor as the main board: no
    // bench arrow, no blinking sprites. The hand hovers over the focused
    // Active sprite (or bench slot) and glides between options.
    TcgBenchUi_HideSelection();
    TcgBenchUi_HideActionCursor();

    if (slot == 0)
    {
        u8 battler = (side == B_SIDE_PLAYER) ? B_BATTLER_0 : B_BATTLER_1;

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_SETUP_ACTIVE
         && side == B_SIDE_PLAYER
         && !gTcgBattleState.activeMonPlaced)
        {
            u8 trainerId = gBattleStruct->trainerSlideSpriteIds[B_BATTLER_0];

            if (trainerId < MAX_SPRITES && gSprites[trainerId].inUse)
                gSprites[trainerId].invisible = FALSE;
        }
        else
        {
            Tcg_SetBattlerSpriteInvisible(battler, FALSE);
        }
    }
    TcgBattleUi_ShowSelectionCursor(side, slot);
}

static bool8 TcgPlayer_BenchSlotAlive(u8 slot)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][slot];

    return slot >= 1 && slot < MAX_FIELD_POKEMON
        && GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE
        && GetMonData(mon, MON_DATA_HP) > 0;
}

static u8 TcgPlayer_FindFirstLivingBench(void)
{
    for (u8 slot = 1; slot < MAX_FIELD_POKEMON; slot++)
    {
        if (TcgPlayer_BenchSlotAlive(slot))
            return slot;
    }

    return 0xFF;
}

static bool32 TcgOpponentFieldIsSelectable(void)
{
    struct Pokemon *active = &gParties[B_TRAINER_OPPONENT_A][0];

    if (!gTcgBattleState.opponentActiveRevealed)
        return FALSE;
    return GetMonData(active, MON_DATA_SPECIES) != SPECIES_NONE
        && GetMonData(active, MON_DATA_HP) > 0;
}

static bool8 TcgFieldSelection_OwnBenchSlotAllowed(u8 action, u8 slot, u16 powerId)
{
    if (slot < 1 || slot >= MAX_FIELD_POKEMON)
        return FALSE;
    if (action == TCG_FIELD_ACTION_PROMOTE_ACTIVE
     || action == TCG_FIELD_ACTION_RETREAT)
        return TcgPlayer_BenchSlotAlive(slot);
    if (action == TCG_FIELD_ACTION_POWER_TARGET)
        return TcgPower_IsValidTarget(B_SIDE_PLAYER, slot, powerId);
    return TRUE;
}

static bool8 TcgFieldSelection_OwnActiveAllowed(u8 action, u16 powerId)
{
    if (action == TCG_FIELD_ACTION_POWER_TARGET)
        return TcgPower_IsValidTarget(B_SIDE_PLAYER, 0, powerId);
    return TRUE;
}

static u8 TcgFieldSelection_FindOwnBenchFromActive(u8 action, u16 powerId)
{
    for (u8 slot = 1; slot < MAX_FIELD_POKEMON; slot++)
        if (TcgFieldSelection_OwnBenchSlotAllowed(action, slot, powerId))
            return slot;
    return 0xFF;
}

static u8 TcgFieldSelection_FindOwnBenchAway(u8 current, s8 direction, u8 action, u16 powerId)
{
    s8 slot = (s8)current + direction;

    for (; slot >= 1 && slot < MAX_FIELD_POKEMON; slot += direction)
        if (TcgFieldSelection_OwnBenchSlotAllowed(action, (u8)slot, powerId))
            return (u8)slot;
    return current;
}

static u8 TcgPlayer_FindBenchSniperAway(u8 current, s8 direction, u8 side)
{
    u8 slot = current;

    for (u8 i = 0; i < MAX_FIELD_POKEMON - 1; i++)
    {
        if (direction > 0)
            slot = (slot >= MAX_FIELD_POKEMON - 1) ? 1 : slot + 1;
        else
            slot = (slot <= 1) ? MAX_FIELD_POKEMON - 1 : slot - 1;

        if (TcgBenchSniper_IsValidTarget(side, slot))
            return slot;
    }

    return current;
}

bool8 TcgPlayer_StartRetreatSelection(enum BattlerId battler)
{
    u8 slot = TcgPlayer_FindFirstLivingBench();

    if (slot == 0xFF)
    {
        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_NO_BENCH);
        return FALSE;
    }

    TryToHideMoveInfoWindow();
    PlaySE(SE_SELECT);
    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_RETREAT;
    sTcgFieldSelectCard = 0;
    sTcgMainActionMenu = FALSE;
    sTcgFieldBlinkTimer = 0;
    gTcgBattleState.selectedFieldSide = B_SIDE_PLAYER;
    gTcgBattleState.selectedFieldSlot = slot;
    gTcgBattleState.fieldTargetBlinkState = 0;
    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
    TcgBenchUi_HideActionCursor();
    TcgBenchUi_HideSelection();
    for (u32 i = 0; i < 4; i++)
        ActionSelectionDestroyCursorAt(i);

    StringCopy(sTcgFieldPrompt, TCG_TEXT_RETREAT_CHOOSE_BENCH);
    TcgFieldSelection_ShowStaticPrompt();
    TcgFieldSelection_RefreshCursor(B_SIDE_PLAYER, slot);
    TcgPlayerFlow_EndWatch();
    gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;
    return TRUE;
}

bool8 TcgPlayer_StartFaintPromotionSelection(void)
{
    enum BattlerId battler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
    u8 slot;

    if (gTcgBattleState.pendingPromotionSide != B_SIDE_PLAYER)
    {
        TCG_LOG("[TCG-PROMO] open-reject pending=%d", gTcgBattleState.pendingPromotionSide);
        return FALSE;
    }

    if (sTcgFieldSelectAction == TCG_FIELD_ACTION_PROMOTE_ACTIVE)
        return TRUE;

    if (ChallengeMenu_IsAutoBattleActive())
    {
        u8 autoSlot = TcgAutoBattle_PickPromotionSlot();

        if (autoSlot != 0xFF)
        {
            gTcgBattleState.selectedFieldSide = B_SIDE_PLAYER;
            gTcgBattleState.selectedFieldSlot = autoSlot;
            sTcgFieldSelectAction = TCG_FIELD_ACTION_PROMOTE_ACTIVE;
            TcgPlayer_CommitPromotion(battler);
            return TRUE;
        }
    }

    slot = TcgPlayer_FindFirstLivingBench();
    TCG_LOG("[TCG-PROMO] open pending=%d action=%d slot=%d outcome=%d",
            gTcgBattleState.pendingPromotionSide, sTcgFieldSelectAction, slot, gBattleOutcome);
    if (slot == 0xFF)
        return FALSE;

    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_PROMOTE_ACTIVE;
    sTcgFieldSelectCard = 0;
    sTcgMainActionMenu = FALSE;
    sTcgFieldBlinkTimer = 0;
    gTcgBattleState.selectedFieldSide = B_SIDE_PLAYER;
    gTcgBattleState.selectedFieldSlot = slot;
    gTcgBattleState.fieldTargetBlinkState = 0;

    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
    TcgBenchUi_HideActionCursor();
    TcgBenchUi_HideSelection();
    for (u32 i = 0; i < 4; i++)
        ActionSelectionDestroyCursorAt(i);

    StringCopy(sTcgFieldPrompt, TCG_TEXT_CHOOSE_NEW_ACTIVE);
    TcgFieldSelection_ShowStaticPrompt();
    TcgFieldSelection_RefreshCursor(B_SIDE_PLAYER, slot);
    TcgPlayerFlow_EndWatch();
    gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;

    return TRUE;
}

bool8 TcgPlayer_StartBenchSniperSelection(void)
{
    enum BattlerId battler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
    u8 side = gTcgBattleState.pendingBenchSniperSide ^ 1;
    u8 slot;

    if (!TcgBenchSniper_IsPending())
        return FALSE;
    if (sTcgFieldSelectAction == TCG_FIELD_ACTION_BENCH_SNIPER)
        return TRUE;

    slot = TcgBenchSniper_FindFirstTarget(side);
    if (slot == 0xFF)
        return FALSE;

    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_BENCH_SNIPER;
    sTcgFieldSelectCard = 0;
    sTcgMainActionMenu = FALSE;
    sTcgFieldBlinkTimer = 0;
    gTcgBattleState.selectedFieldSide = side;
    gTcgBattleState.selectedFieldSlot = slot;
    gTcgBattleState.fieldTargetBlinkState = 0;

    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
    TcgBenchUi_HideActionCursor();
    TcgBenchUi_HideSelection();
    for (u32 i = 0; i < 4; i++)
        ActionSelectionDestroyCursorAt(i);

    StringCopy(sTcgFieldPrompt, TCG_TEXT_BENCH_SNIPER_PROMPT);
    TcgFieldSelection_ShowStaticPrompt();
    TcgFieldSelection_RefreshCursor(side, slot);
    TcgPlayerFlow_EndWatch();
    gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;
    return TRUE;
}

static void TcgFieldSelection_StartPending(enum BattlerId battler)
{
    u8 action = gTcgBattleState.pendingFieldAction;
    u16 cardId = gTcgBattleState.pendingFieldCard;
    const struct TcgCardInfo *info;
    u8 slot = 0;
    u8 targetSide = B_SIDE_PLAYER;
    u32 i;

    if (action == TCG_FIELD_ACTION_NONE || cardId == 0)
        return;

    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();
    sTcgFieldSelectAction = action;
    sTcgFieldSelectCard = cardId;
    info = GetTcgCardInfo(cardId);
    sTcgFieldPrompt[0] = EOS;

    gTcgBattleState.selectedFieldSide = B_SIDE_PLAYER;
    switch (action)
    {
    case TCG_FIELD_ACTION_PLACE_BASIC:
        slot = TcgField_FindBenchSlot(B_SIDE_PLAYER);
        if (slot == 0xFF)
            slot = 1;
        TcgFieldSelection_SetCardPrompt(cardId, TCG_TEXT_WHERE_SHOULD_PREFIX,
                                        TCG_TEXT_WHERE_SHOULD_SUFFIX);
        break;
    case TCG_FIELD_ACTION_EVOLVE:
        slot = (info != NULL) ? TcgField_FindEvolveSlot(B_SIDE_PLAYER, info) : 0xFF;
        if (slot == 0xFF)
            slot = 0;
        TcgFieldSelection_SetCardPrompt(cardId, TCG_TEXT_WHO_EVOLVE_PREFIX,
                                        TCG_TEXT_WHO_EVOLVE_SUFFIX);
        break;
    case TCG_FIELD_ACTION_SETUP_ACTIVE:
        slot = 0;
        sPlayerInitialFieldSelectionActive = TRUE;
        TcgFieldSelection_SetCardPrompt(cardId, TCG_TEXT_WHERE_SHOULD_PREFIX,
                                        TCG_TEXT_WHERE_SHOULD_SUFFIX);
        break;
    case TCG_FIELD_ACTION_TRAINER_TARGET:
        targetSide = Tcg_TrainerTargetSide(cardId);
        slot = Tcg_FindFirstTrainerTarget(cardId);
        if (slot == 0xFF)
            return;
        {
            const u8 *name = TcgCard_GetName(info);
            u8 *ptr = StringCopy(sTcgFieldPrompt, (targetSide == B_SIDE_OPPONENT)
                ? TCG_TEXT_CHOOSE_FOE_PKMN
                : TCG_TEXT_CHOOSE_PKMN);
            ptr = StringCopy(ptr, (name != NULL) ? name : COMPOUND_STRING(""));
            *ptr = EOS;
        }
        break;
    default:
        return;
    }

    gTcgBattleState.selectedFieldSide = targetSide;
    gTcgBattleState.selectedFieldSlot = slot;
    sTcgMainActionMenu = FALSE;
    sTcgFieldBlinkTimer = 0;
    gTcgBattleState.fieldTargetBlinkState = 0;
    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
    TcgBenchUi_HideActionCursor();
    TcgBenchUi_HideSelection();
    for (i = 0; i < 4; i++)
        ActionSelectionDestroyCursorAt(i);
    // Field selection prompts stay in the left bottom prompt window; the
    // right-hand action menu is not meaningful while a target is chosen.
    TcgFieldSelection_ShowStaticPrompt();
    TcgFieldSelection_RefreshCursor(targetSide, slot);
    // The opening setup starts with no Active healthbox. The lower healthbox
    // and the bench frames must already be part of the visible group so the
    // player can inspect/select bench slots before placing the Active.
    UpdateTcgBenchHealthboxes();
    TcgPlayerFlow_EndWatch();
    gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;
}

static void TcgPlayer_UseWildShortcut(enum BattlerId battler, u8 slot)
{
    gTcgBattleState.fieldTargetBlinkState = 0;
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    TcgBenchUi_HideSelection();
    TcgBenchUi_HideActionCursor();
    TcgMessage_Reset();

    TcgBattleUi_HideSelectionCursor();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
    sTcgFieldSelectCard = 0;
    sPlayerInitialFieldSelectionActive = FALSE;
    gTcgBattleState.pendingFieldCard = 0;
    gTcgBattleState.pendingHandCardIndex = 0xFF;
    gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;

    PlaySE(SE_SELECT);
    TryHideLastUsedBall();
    if (slot == 1)
    {
        // Berry Pouch opens the Bag directly on the Poké Balls pocket.
        gBagPosition.pocket = POCKET_POKE_BALLS;
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_ITEM, 0);
    }
    else
    {
        // Escape Rope is a direct Run action.
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_RUN, 0);
    }
    BtlController_Complete(battler);
}

static void TcgPlayer_CancelPromotionConfirm(enum BattlerId battler)
{
    u8 slot = gTcgBattleState.selectedFieldSlot;

    TcgBench_RestoreGroupPriority();
    HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
    PlaySE(SE_SELECT);
    TcgMessage_Reset();

    sTcgFieldPromptNeedsRefresh = TRUE;
    sTcgFieldBlinkTimer = 0;
    gTcgBattleState.fieldTargetBlinkState = 0;
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    UpdateTcgBenchHealthboxes();
    TcgFieldSelection_RefreshCursor(B_SIDE_PLAYER, slot);
    gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;
}

static void TcgPlayer_ShowPromotionConfirm(enum BattlerId battler, u8 slot)
{
    u8 nick[TCG_SLOT_NAME_BUFFER_LEN];
    u8 line[128];
    u8 *ptr;

    Tcg_GetSlotNickname(B_SIDE_PLAYER, slot, nick);
    ptr = StringCopy(line, TCG_TEXT_PROMOTE_CONFIRM_PREFIX);
    ptr = StringCopy(ptr, (nick[0] != EOS) ? nick : TCG_TEXT_A_CARD);
    ptr = StringCopy(ptr, TCG_TEXT_PROMOTE_CONFIRM_SUFFIX);
    *ptr = EOS;

    TcgBenchUi_HideActionCursor();
    TcgBench_SetGroupPriority(1);
    sTcgFieldBlinkTimer = 0;
    gTcgBattleState.fieldTargetBlinkState = 0;
    UpdateTcgBenchHealthboxes();
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    TcgMessage_PrepareWindow(B_WIN_YESNO);
    TcgCursor_LoadPalette();
    TcgMessage_Show(B_WIN_MSG, line);

    HandleBattleWindow(YESNOBOX_X_Y, 0);
    BattlePutTextOnWindow(gText_BattleYesNoChoice, B_WIN_YESNO);
    // Default to No so a hurried second A press does not commit the change.
    gMultiUsePlayerCursor = 1;
    BattleCreateYesNoCursorAt(1);

    gBattlerControllerFuncs[battler] = TcgPlayer_PromotionConfirmInput;
}

static void TcgPlayer_PromotionConfirmInput(enum BattlerId battler)
{
    if (TcgMessage_IsBusy())
        return;

    if (JOY_NEW(DPAD_UP) && gMultiUsePlayerCursor != 0)
    {
        PlaySE(SE_SELECT);
        BattleDestroyYesNoCursorAt(gMultiUsePlayerCursor);
        gMultiUsePlayerCursor = 0;
        BattleCreateYesNoCursorAt(0);
    }
    if (JOY_NEW(DPAD_DOWN) && gMultiUsePlayerCursor == 0)
    {
        PlaySE(SE_SELECT);
        BattleDestroyYesNoCursorAt(gMultiUsePlayerCursor);
        gMultiUsePlayerCursor = 1;
        BattleCreateYesNoCursorAt(1);
    }
    if (JOY_NEW(A_BUTTON))
    {
        u8 choice = gMultiUsePlayerCursor;

        TcgBench_RestoreGroupPriority();
        HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
        PlaySE(SE_SELECT);
        TcgMessage_Reset();

        if (choice == 0)
            TcgPlayer_CommitPromotion(battler);
        else
            TcgPlayer_CancelPromotionConfirm(battler);
        return;
    }
    if (JOY_NEW(B_BUTTON))
        TcgPlayer_CancelPromotionConfirm(battler);
}

static void TcgPlayer_CommitPromotion(enum BattlerId battler)
{
    u8 side = gTcgBattleState.selectedFieldSide;
    u8 slot = gTcgBattleState.selectedFieldSlot;
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][slot];

    TCG_LOG("[TCG-PROMO] confirm side=%d slot=%d pending=%d action=%d outcome=%d species=%d hp=%d",
            side, slot, gTcgBattleState.pendingPromotionSide, sTcgFieldSelectAction,
            gBattleOutcome, GetMonData(mon, MON_DATA_SPECIES), GetMonData(mon, MON_DATA_HP));

    if (side != B_SIDE_PLAYER
     || slot < 1 || slot >= MAX_FIELD_POKEMON
     || GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(mon, MON_DATA_HP) == 0)
    {
        PlaySE(SE_FAILURE);
        TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_MUST_CHOOSE_ACTIVE);
        gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;
        return;
    }

    // H3.89: the selector only opens for the player's own KO promotion. If a
    // stale cleanup cleared the pending side, restore it before the confirm so
    // a valid Bench pick cannot bounce back into "Choose your new Active
    // Pokemon!" forever.
    if (gTcgBattleState.pendingPromotionSide == 0xFF && gBattleOutcome == 0)
        gTcgBattleState.pendingPromotionSide = B_SIDE_PLAYER;

    if (!TcgPromotion_SelectBenchSlot(slot))
    {
        // Never loop on a failed promotion: retry with the first legal Bench
        // slot before showing the error.
        u8 fallback = TcgPlayer_FindFirstLivingBench();

        TCG_LOG("[TCG-PROMO] select-failed slot=%d fallback=%d", slot, fallback);
        if (fallback == 0xFF || !TcgPromotion_SelectBenchSlot(fallback))
        {
            TCG_LOG("[TCG-PROMO] select-failed-all slot=%d fallback=%d", slot, fallback);
            PlaySE(SE_FAILURE);
            TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_MUST_CHOOSE_ACTIVE);
            gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;
            return;
        }
    }

    PlaySE(SE_SELECT);
    TcgBattleUi_HideSelectionCursor();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
    sTcgFieldSelectCard = 0;
    sPlayerInitialFieldSelectionActive = FALSE;
    gTcgBattleState.fieldTargetBlinkState = 0;
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
    Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
    Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
    TcgBenchUi_HideSelection();
    TcgBenchUi_HideActionCursor();
    UpdateTcgBenchHealthboxes();

    // Let BattleScript_TcgFaintedMon own the switch-in presentation. The
    // controller must be able to answer the getswitchedmondata / switchinanim
    // commands emitted by that script; BattleControllerDummy would drop them
    // and leave the battle waiting forever.
    TcgMessage_Reset();
    gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
    TcgPromotion_ContinueFaint();
}

static void Task_HandleFieldSelection(enum BattlerId battler)
{
    u8 side = gTcgBattleState.selectedFieldSide;
    u8 slot = gTcgBattleState.selectedFieldSlot;

    // Selection indicator is the finger cursor only; never blink the Active
    // sprite or bench icons.
    gTcgBattleState.fieldTargetBlinkState = 0;
    sTcgFieldBlinkTimer = 0;
    TcgBattleUi_Refresh();

    if (TcgMessage_IsBusy())
        return;

    // H3.72: before the rival's Active exists/is revealed, no rival slot may
    // be selected. Clamp a stale opponent-side Play cursor back to the
    // player's Active so field browsing never enters an empty rival field.
    if (sTcgFieldSelectAction == TCG_FIELD_ACTION_NONE
     && side == B_SIDE_OPPONENT
     && !TcgOpponentFieldIsSelectable())
    {
        side = B_SIDE_PLAYER;
        slot = 0;
        gTcgBattleState.selectedFieldSide = side;
        gTcgBattleState.selectedFieldSlot = slot;
        TcgFieldSelection_RefreshCursor(side, slot);
    }

    if (sTcgFieldPromptNeedsRefresh)
        TcgFieldSelection_ShowStaticPrompt();

    if (JOY_NEW(B_BUTTON))
    {
        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_PROMOTE_ACTIVE)
        {
            // A knocked-out Active must be replaced: Cancel is not allowed.
            PlaySE(SE_FAILURE);
            TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_MUST_CHOOSE_ACTIVE);
            TcgFieldSelection_RefreshCursor(B_SIDE_PLAYER, slot);
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_BENCH_SNIPER)
        {
            // H3.94: the Bench target is chosen before the attack, so B is a
            // clean cancel back to the FIGHT move list. The move, its cost and
            // the turn are not spent.
            PlaySE(SE_SELECT);
            TcgBenchSniper_Clear();
            TcgBattleUi_HideSelectionCursor();
            sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
            sTcgFieldSelectCard = 0;
            sTcgMainActionMenu = FALSE;
            gTcgBattleState.fieldTargetBlinkState = 0;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
            TcgBenchUi_HideSelection();
            TcgBenchUi_HideActionCursor();
            UpdateTcgBenchHealthboxes();
            TcgAnim_RestoreBattleVisuals();
            TcgMessage_Reset();
            TcgPlayerFlow_EndWatch();
            PlayerHandleChooseMove(battler);
            return;
        }

        gTcgBattleState.fieldTargetBlinkState = 0;
        Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
        Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
        Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
        TcgBenchUi_HideSelection();
        TcgBenchUi_HideActionCursor();
        UpdateTcgBenchHealthboxes();

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_SETUP_ACTIVE)
        {
            PlaySE(SE_FAILURE);
            TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_MUST_PLACE_ACTIVE);
            TcgFieldSelection_RefreshCursor(B_SIDE_PLAYER, slot);
            return;
        }

        PlaySE(SE_SELECT);

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_PLACE_BASIC
         || sTcgFieldSelectAction == TCG_FIELD_ACTION_EVOLVE)
        {
            if (!TcgHand_InsertCard(sTcgFieldSelectCard,
                                    gTcgBattleState.pendingHandCardIndex))
                RecordDiscardedCard(B_SIDE_PLAYER, sTcgFieldSelectCard);
            gTcgBattleState.pendingHandCardIndex = 0xFF;
        }
        else if (sTcgFieldSelectAction == TCG_FIELD_ACTION_TRAINER_TARGET)
        {
            Tcg_ReturnPendingCardToHand();
            TcgTurn_SetBusy(FALSE);
        }
        else if (sTcgFieldSelectAction == TCG_FIELD_ACTION_POWER_TARGET)
        {
            TcgPower_CancelPendingUse(B_SIDE_PLAYER);
        }

        // B cancels the location selection: clear the "Where should ... go?"
        // / target prompt before returning to the main menu, otherwise the
        // static field prompt stays on screen with no owner.
        TcgMessage_Reset();
        gTcgBattleState.pendingFieldCard = 0;
        gTcgBattleState.pendingHandCardIndex = 0xFF;
        gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
        TcgBattleUi_HideSelectionCursor();
        sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
        sTcgFieldSelectCard = 0;
        sPlayerInitialFieldSelectionActive = FALSE;
        TcgFlow_ReturnToMainMenu(battler);
        return;
    }

    if ((sTcgFieldSelectAction == TCG_FIELD_ACTION_PLACE_BASIC
      || sTcgFieldSelectAction == TCG_FIELD_ACTION_EVOLVE
      || sTcgFieldSelectAction == TCG_FIELD_ACTION_SETUP_ACTIVE
      || sTcgFieldSelectAction == TCG_FIELD_ACTION_PROMOTE_ACTIVE
      || sTcgFieldSelectAction == TCG_FIELD_ACTION_RETREAT
      || sTcgFieldSelectAction == TCG_FIELD_ACTION_POWER_TARGET)
     && JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
    {
        // Own-side placement/evolution/setup/retreat never leaves the
        // player's field: Active and Bench are one vertical pair, and
        // Left/Right only walks the Bench.
        u8 newSlot = slot;
        u16 powerId = gTcgBattleState.pendingPowerId;

        if (JOY_NEW(DPAD_UP))
        {
            if (slot > 0
             && TcgFieldSelection_OwnActiveAllowed(sTcgFieldSelectAction, powerId))
                newSlot = 0;
        }
        else if (JOY_NEW(DPAD_DOWN))
        {
            if (slot == 0)
            {
                u8 benchSlot = TcgFieldSelection_FindOwnBenchFromActive(
                    sTcgFieldSelectAction, powerId);

                if (benchSlot != 0xFF)
                    newSlot = benchSlot;
            }
        }
        else if (JOY_NEW(DPAD_RIGHT))
        {
            if (slot > 0)
                newSlot = TcgFieldSelection_FindOwnBenchAway(
                    slot, 1, sTcgFieldSelectAction, powerId);
        }
        else if (JOY_NEW(DPAD_LEFT))
        {
            if (slot > 0)
                newSlot = TcgFieldSelection_FindOwnBenchAway(
                    slot, -1, sTcgFieldSelectAction, powerId);
        }

        if (newSlot != slot)
        {
            gTcgBattleState.selectedFieldSlot = newSlot;
            sTcgFieldBlinkTimer = 0;
            gTcgBattleState.fieldTargetBlinkState = 0;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
            UpdateTcgBenchHealthboxes();
            TcgFieldSelection_RefreshCursor(B_SIDE_PLAYER, newSlot);
            PlaySE(SE_SELECT);
        }
    }
    else if (sTcgFieldSelectAction == TCG_FIELD_ACTION_TRAINER_TARGET
          && JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
    {
        // Trainer targets keep the cursor on the card's target side. Own
        // Active drops to Bench (Down) and Bench rises to Active (Up); the
        // rival field mirrors that vertically (Up to Bench, Down to Active)
        // and Left/Right only walks Bench slots 1..3.
        u8 newSlot = slot;

        if (side == B_SIDE_OPPONENT)
        {
            if (slot == 0)
            {
                if (JOY_NEW(DPAD_UP))
                    newSlot = 3;
            }
            else if (JOY_NEW(DPAD_DOWN))
            {
                newSlot = 0;
            }
            else if (JOY_NEW(DPAD_RIGHT) && slot < 3)
            {
                newSlot = slot + 1;
            }
            else if (JOY_NEW(DPAD_LEFT) && slot > 1)
            {
                newSlot = slot - 1;
            }
        }
        else
        {
            if (slot == 0)
            {
                if (JOY_NEW(DPAD_DOWN))
                    newSlot = 1;
            }
            else if (JOY_NEW(DPAD_UP))
            {
                newSlot = 0;
            }
            else if (JOY_NEW(DPAD_RIGHT) && slot < 3)
            {
                newSlot = slot + 1;
            }
            else if (JOY_NEW(DPAD_LEFT) && slot > 1)
            {
                newSlot = slot - 1;
            }
        }

        if (newSlot != slot)
        {
            gTcgBattleState.selectedFieldSlot = newSlot;
            sTcgFieldBlinkTimer = 0;
            gTcgBattleState.fieldTargetBlinkState = 0;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            UpdateTcgBenchHealthboxes();
            TcgFieldSelection_RefreshCursor(side, newSlot);
            PlaySE(SE_SELECT);
        }
    }
    else if (sTcgFieldSelectAction == TCG_FIELD_ACTION_BENCH_SNIPER
          && JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
    {
        s8 direction = (JOY_NEW(DPAD_LEFT) || JOY_NEW(DPAD_UP)) ? -1 : 1;
        u8 newSlot = TcgPlayer_FindBenchSniperAway(slot, direction, side);

        if (newSlot != slot)
        {
            gTcgBattleState.selectedFieldSlot = newSlot;
            sTcgFieldBlinkTimer = 0;
            gTcgBattleState.fieldTargetBlinkState = 0;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            UpdateTcgBenchHealthboxes();
            TcgFieldSelection_RefreshCursor(side, newSlot);
            PlaySE(SE_SELECT);
        }
    }
    else if (sTcgFieldSelectAction == TCG_FIELD_ACTION_NONE
          && Tcg_IsWildBattle()
          && side == B_SIDE_OPPONENT
          && JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
    {
        u8 newSide = side;
        u8 newSlot = slot;
        bool32 moved = FALSE;

        if (slot == 0)
        {
            if (JOY_NEW(DPAD_LEFT))
            {
                // The wild rival has no bench; Left moves onto its two
                // shortcut icons (Berry Pouch at slot 1, Escape Rope at 2).
                newSlot = 2;
                moved = TRUE;
            }
            else if (JOY_NEW(DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
            {
                newSide = B_SIDE_PLAYER;
                newSlot = 0;
                moved = TRUE;
            }
        }
        else if (JOY_NEW(DPAD_LEFT))
        {
            // Clamp at Berry Pouch: Left must not wrap back to the wild
            // Active. Right still walks back towards the wild Active.
            if (slot > 1)
            {
                newSlot = 1;
                moved = TRUE;
            }
        }
        else if (JOY_NEW(DPAD_RIGHT))
        {
            newSlot = (slot < 2) ? 2 : 0;
            moved = TRUE;
        }

        if (moved)
        {
            side = newSide;
            slot = newSlot;
            gTcgBattleState.selectedFieldSide = side;
            gTcgBattleState.selectedFieldSlot = slot;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            sTcgFieldBlinkTimer = 0;
            gTcgBattleState.fieldTargetBlinkState = 0;
            UpdateTcgBenchHealthboxes();
            TcgFieldSelection_RefreshCursor(side, slot);
            PlaySE(SE_SELECT);
        }
    }
    else if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
    {
        u8 newSide = side;
        u8 newSlot = slot;
        bool32 moved = FALSE;

        if (slot == 0)
        {
            if (side == B_SIDE_PLAYER)
            {
                if (JOY_NEW(DPAD_RIGHT))
                {
                    newSlot = 1;
                    moved = TRUE;
                }
                else if (JOY_NEW(DPAD_LEFT | DPAD_UP | DPAD_DOWN))
                {
                    // H3.72: do not enter the rival field until its Active is
                    // placed and revealed.
                    if (TcgOpponentFieldIsSelectable())
                    {
                        newSide = B_SIDE_OPPONENT;
                        newSlot = 0;
                        moved = TRUE;
                    }
                }
            }
            else
            {
                if (JOY_NEW(DPAD_LEFT))
                {
                    newSlot = 3;
                    moved = TRUE;
                }
                else if (JOY_NEW(DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
                {
                    newSide = B_SIDE_PLAYER;
                    newSlot = 0;
                    moved = TRUE;
                }
            }
        }
        else if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT))
        {
            // Up/Down do nothing on the bench. Player: right advances through
            // slots 1..3. Opponent: left advances (3, 2, 1).
            if (side == B_SIDE_PLAYER)
            {
                if (JOY_NEW(DPAD_RIGHT) && slot < 3)
                {
                    newSlot = slot + 1;
                    moved = TRUE;
                }
                else if (JOY_NEW(DPAD_LEFT))
                {
                    newSlot = slot - 1;
                    moved = TRUE;
                }
            }
            else
            {
                if (JOY_NEW(DPAD_LEFT) && slot > 1)
                {
                    newSlot = slot - 1;
                    moved = TRUE;
                }
                else if (JOY_NEW(DPAD_RIGHT))
                {
                    // Right walks back toward the opponent Active (slot 0).
                    newSlot = (slot < 3) ? slot + 1 : 0;
                    moved = TRUE;
                }
            }
        }

        if (moved)
        {
            side = newSide;
            slot = newSlot;
            gTcgBattleState.selectedFieldSide = side;
            gTcgBattleState.selectedFieldSlot = slot;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            sTcgFieldBlinkTimer = 0;
            gTcgBattleState.fieldTargetBlinkState = 0;
            UpdateTcgBenchHealthboxes();
            TcgFieldSelection_RefreshCursor(side, slot);
            PlaySE(SE_SELECT);
        }
    }
    else if (JOY_NEW(A_BUTTON))
    {
        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_BENCH_SNIPER)
        {
            if (side != (gTcgBattleState.pendingBenchSniperSide ^ 1)
             || !TcgBenchSniper_IsValidTarget(side, slot))
            {
                PlaySE(SE_FAILURE);
                return;
            }

            // H3.94: store the chosen slot, close the selector and only now
            // announce the attack. The post-animation step applies the Bench
            // damage to this exact slot.
            PlaySE(SE_SELECT);
            TcgBenchSniper_SetTarget(slot);
            TcgBattleUi_HideSelectionCursor();
            sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
            sTcgFieldSelectCard = 0;
            sTcgMainActionMenu = FALSE;
            gTcgBattleState.fieldTargetBlinkState = 0;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
            TcgBenchUi_HideSelection();
            TcgBenchUi_HideActionCursor();
            UpdateTcgBenchHealthboxes();
            TcgPlayer_EmitSelectedMove(battler);
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_NONE
         && Tcg_IsWildBattle()
         && side == B_SIDE_OPPONENT
         && (slot == 1 || slot == 2))
        {
            TcgPlayer_UseWildShortcut(battler, slot);
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_POWER_TARGET)
        {
            u8 sourceSlot = gTcgBattleState.pendingPowerSourceSlot;

            if (side != B_SIDE_PLAYER
             || !TcgPower_IsValidTarget(B_SIDE_PLAYER, slot, gTcgBattleState.pendingPowerId))
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_POWER_TARGET_INVALID);
                return;
            }

            PlaySE(SE_SELECT);
            gTcgBattleState.pendingPowerTargetSlot = slot;
            TcgBattleUi_HideSelectionCursor();
            sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
            sTcgFieldSelectCard = 0;
            sTcgMainActionMenu = FALSE;
            gTcgBattleState.fieldTargetBlinkState = 0;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
            TcgBenchUi_HideSelection();
            TcgBenchUi_HideActionCursor();
            UpdateTcgBenchHealthboxes();
            TcgPlayer_StartPowerResolution(battler, sourceSlot);
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_RETREAT)
        {
            u8 cost = GetTcgPlayerRetreatCost();

            if (side != B_SIDE_PLAYER || !TcgPlayer_BenchSlotAlive(slot))
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_NO_BENCH);
                return;
            }
            if (!CanPlayerRetreatThisTurn())
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(gTcgBattleState.retreatedThisTurn
                    ? TCG_TEXT_RETREAT_ALREADY : TCG_TEXT_CANNOT_RETREAT);
                return;
            }
            if (gTcgBattleState.slotEnergyCount[B_SIDE_PLAYER][0] < cost)
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_NOT_ENOUGH_ENERGY);
                return;
            }
            if (gBattleMons[B_BATTLER_0].status1 & STATUS1_SLEEP)
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_ATTACK_ASLEEP);
                return;
            }
            if (gBattleMons[B_BATTLER_0].status1 & STATUS1_PARALYSIS)
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_ATTACK_PARALYZED);
                return;
            }

            if (cost > 0)
                DiscardEnergyFromSlot(B_SIDE_PLAYER, 0, cost);

            {
                u8 comeBack[64];
                u8 go[64];

                // Names are read before the swap: party[0] is still the
                // outgoing Active and party[slot] the incoming one.
                TcgMessage_BuildPlayerRetreat(slot, comeBack, go);
                StringCopy(sTcgRetreatSentOutText, go);

                // H3.69: hold the switch after its return-to-ball half. Phase 1
                // runs during the "Come back!" line; the presentation task
                // releases the send-out when "Go! <new>!" starts.
                TcgBattlerVisual_HoldSwitchAfterReturn(B_SIDE_PLAYER);
                if (!TcgForceSwitchSide(B_SIDE_PLAYER, slot))
                {
                    TcgBattlerVisual_ReleaseSwitch(B_SIDE_PLAYER);
                    PlaySE(SE_FAILURE);
                    TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_CANNOT_RETREAT);
                    return;
                }
                TcgUi_ShowMessageEx(B_WIN_MSG, comeBack, 60);
            }

            gTcgBattleState.retreatedThisTurn = TRUE;
            PlaySE(SE_SELECT);
            TcgBattleUi_HideSelectionCursor();
            sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
            sTcgFieldSelectCard = 0;
            sPlayerInitialFieldSelectionActive = FALSE;
            gTcgBattleState.pendingFieldCard = 0;
            gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
            gTcgBattleState.fieldTargetBlinkState = 0;
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
            Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
            TcgBenchUi_HideSelection();
            TcgBenchUi_HideActionCursor();
            UpdateTcgBenchHealthboxes();

            {
                u8 taskId = CreateTask(Task_TcgPlayerRetreatPresentation, 1);

                if (taskId >= NUM_TASKS
                 || !gTasks[taskId].isActive
                 || gTasks[taskId].func != Task_TcgPlayerRetreatPresentation)
                {
                    // Never leave the switch held if the task table is full.
                    TcgBattlerVisual_ReleaseSwitch(B_SIDE_PLAYER);
                    TcgHandleManualRetreatTriggers(B_SIDE_PLAYER, slot);
                    TcgFlow_ReturnToMainMenu(battler);
                    return;
                }
                gTasks[taskId].data[0] = battler;
                gTasks[taskId].data[1] = slot;
                gTasks[taskId].data[2] = 0;
                gBattlerControllerFuncs[battler] = BattleControllerDummy;
                TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_RETREAT, battler, TCG_FLOW_STAGE_MESSAGE);
            }
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_PROMOTE_ACTIVE)
        {
            struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][slot];

            if (side != B_SIDE_PLAYER
             || slot < 1 || slot >= MAX_FIELD_POKEMON
             || GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE
             || GetMonData(mon, MON_DATA_HP) == 0)
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_MUST_CHOOSE_ACTIVE);
                return;
            }

            TcgPlayer_ShowPromotionConfirm(battler, slot);
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_PLACE_BASIC)
        {
            if (side != B_SIDE_PLAYER || slot == 0
             || !TcgField_CanPlayBasic(B_SIDE_PLAYER, slot))
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_BENCH_OCCUPIED);
                return;
            }

            if (!TcgField_PlayBasic(B_SIDE_PLAYER, sTcgFieldSelectCard, slot))
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_CARD_PLAY_FAILED);
                return;
            }

            PlaySE(SE_BALL_THROW);
            gTcgBattleState.pendingPlacedCard = sTcgFieldSelectCard;
            gTcgBattleState.pendingPlacedSlot = slot;
            gTcgBattleState.pendingFieldCard = 0;
            gTcgBattleState.pendingHandCardIndex = 0xFF;
            gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
            TcgBattleUi_HideSelectionCursor();
            sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
            sTcgFieldSelectCard = 0;
            TcgBenchUi_HideSelection();
            TcgBenchUi_HideActionCursor();
            UpdateTcgBenchHealthboxes();
            TcgMessage_Reset();
            Tcg_ShowPendingPlacementMessage();
            TcgFlow_ReturnToMainMenu(battler);
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_EVOLVE)
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(sTcgFieldSelectCard);
            u8 reason = TcgField_EvolveFailureReason(B_SIDE_PLAYER, slot, info);

            if (side != B_SIDE_PLAYER || reason != TCG_EVOLVE_OK)
            {
                PlaySE(SE_FAILURE);
                switch (reason)
                {
                case TCG_EVOLVE_FIRST_TURN:
                    TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_EVOLVE_FIRST_TURN);
                    break;
                case TCG_EVOLVE_SAME_TURN:
                    TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_EVOLVE_SAME_TURN);
                    break;
                case TCG_EVOLVE_ALREADY_EVOLVED:
                    TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_EVOLVE_ALREADY);
                    break;
                case TCG_EVOLVE_POWER_BLOCKED:
                    TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_EVOLVE_POWER_BLOCKED);
                    break;
                case TCG_EVOLVE_LIMIT_BLOCKED:
                    TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_EVOLVE_LIMIT_BLOCKED);
                    break;
                case TCG_EVOLVE_NO_TARGET:
                    if (slot > 0 && !TcgPlayer_BenchSlotAlive(slot))
                        TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_BENCH_EMPTY);
                    else
                        TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_CANNOT_EVOLVE_TARGET);
                    break;
                case TCG_EVOLVE_NO_MATCH:
                    TcgFieldSelection_ShowEvolveError(slot, sTcgFieldSelectCard);
                    break;
                default:
                    TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_CANNOT_EVOLVE_TARGET);
                    break;
                }
                return;
            }

            if (!TcgField_Evolve(B_SIDE_PLAYER, slot, sTcgFieldSelectCard))
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_CARD_PLAY_FAILED);
                return;
            }

            PlaySE(SE_SELECT);
            gTcgBattleState.pendingFieldCard = 0;
            gTcgBattleState.pendingHandCardIndex = 0xFF;
            gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
            TcgBattleUi_HideSelectionCursor();
            sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
            sTcgFieldSelectCard = 0;
            TcgBenchUi_HideSelection();
            TcgBenchUi_HideActionCursor();
            TcgFlow_ReturnToMainMenu(battler);
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_SETUP_ACTIVE)
        {
            if (side != B_SIDE_PLAYER || slot != 0)
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_MUST_PLACE_ACTIVE);
                return;
            }

            if (!TcgField_PlayBasic(B_SIDE_PLAYER, sTcgFieldSelectCard, 0))
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_CARD_PLAY_FAILED);
                return;
            }

            gTcgBattleState.pendingFieldCard = 0;
            gTcgBattleState.pendingHandCardIndex = 0xFF;
            gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
            TcgBattleUi_HideSelectionCursor();
            sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
            sTcgFieldSelectCard = 0;
            sPlayerInitialFieldSelectionActive = FALSE;
            sTcgFieldBlinkTimer = 0;
            gTcgBattleState.fieldTargetBlinkState = 0;
            Tcg_SetTrainerSpriteInvisible(B_BATTLER_0, FALSE);
            TcgBenchUi_HideSelection();
            TcgBenchUi_HideActionCursor();
            gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
            return;
        }

        if (sTcgFieldSelectAction == TCG_FIELD_ACTION_TRAINER_TARGET)
        {
            if (!Tcg_TrainerTargetIsValid(gTcgBattleState.pendingTrainerCard, slot))
            {
                const u8 *failure = TcgTrainerRules_GetTargetFailureText(
                    gTcgBattleState.pendingTrainerCard, B_SIDE_PLAYER, slot);

                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(failure != NULL
                    ? failure : TCG_TEXT_TRAINER_GENERIC);
                return;
            }

            gTcgBattleState.pendingTrainerTarget = slot;
            gTcgBattleState.pendingFieldCard = 0;
            gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
            TcgBattleUi_HideSelectionCursor();
            sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
            sTcgFieldSelectCard = 0;
            TcgBenchUi_HideSelection();
            TcgBenchUi_HideActionCursor();
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
            Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);

            {
                u8 newTask = CreateTask(Task_TcgTrainerActivate, 1);
                if (newTask >= NUM_TASKS || !gTasks[newTask].isActive || gTasks[newTask].func != Task_TcgTrainerActivate)
                {
                    Tcg_ReturnPendingCardToHand();
                    TcgTurn_SetBusy(FALSE);
                    gBattlerControllerFuncs[battler] = PlayerBufferRunCommand;
                    TcgFlow_ReturnToMainMenu(battler);
                    return;
                }
                gTasks[newTask].data[0] = 0;
                gTasks[newTask].data[1] = 0;
                gTasks[newTask].data[2] = battler;
                gBattlerControllerFuncs[battler] = BattleControllerDummy;
                TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_TRAINER, battler, TCG_FLOW_STAGE_MESSAGE);
            }
            return;
        }

        if (slot > 0)
        {
            enum BattleTrainer trainer = (side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
            struct Pokemon *mon = &gParties[trainer][slot];

            if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE
             || GetMonData(mon, MON_DATA_HP) == 0)
            {
                PlaySE(SE_FAILURE);
                TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_BENCH_EMPTY);
                return;
            }
        }

        PlaySE(SE_SELECT);
        gTcgBattleState.fieldTargetBlinkState = 0;
        Tcg_SetBattlerSpriteInvisible(B_BATTLER_0, FALSE);
        Tcg_SetBattlerSpriteInvisible(B_BATTLER_1, FALSE);
        UpdateTcgBenchHealthboxes();
        InitPokemonActionSubMenu(battler);
    }
}

static void InitFieldSelection(enum BattlerId battler)
{
    if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES) == SPECIES_NONE
     || gBattleMons[battler].hp == 0)
    {
        PlaySE(SE_FAILURE);
        TcgPlayer_ShowFullScreenMessage(battler, TCG_TEXT_NO_ACTIVE);
        return;
    }
    TcgPlayerFlow_EndWatch();

    PlaySE(SE_SELECT);
    ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();

    gTcgBattleState.selectedFieldSide = B_SIDE_PLAYER;
    gTcgBattleState.selectedFieldSlot = 0;
    gTcgBattleState.fieldTargetBlinkState = 0;
    TcgBenchUi_HideSelection();
    TcgBattleUi_HideSelectionCursor();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
    sTcgFieldSelectCard = 0;
    sTcgMainActionMenu = FALSE;
    StringCopy(sTcgFieldPrompt, TCG_TEXT_SELECT_PKMN);
    TcgFieldSelection_ShowStaticPrompt();
    TcgFieldSelection_RefreshCursor(B_SIDE_PLAYER, 0);
    gBattlerControllerFuncs[battler] = Task_HandleFieldSelection;
}

static void TcgPlayer_EndTurn(enum BattlerId battler)
{
    u8 *ptr;

    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();
    TcgBenchUi_HideActionCursor();
    ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
    TcgBenchUi_HideSelection();

    ptr = StringCopy(sTcgEndTurnMessage, gSaveBlock2Ptr->playerName);
    ptr = StringCopy(ptr, COMPOUND_STRING(" ended\nthe turn!"));
    *ptr = EOS;

    // Keep the message on screen until it is fully read; only then release the
    // engine action. This prevents the next battle print from overwriting the
    // player-name line mid-print.
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    TcgUi_ShowMessageEx(B_WIN_MSG, sTcgEndTurnMessage, 70);
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_ACTION_MENU, battler, TCG_FLOW_STAGE_MESSAGE);
    gBattlerControllerFuncs[battler] = TcgPlayer_EndTurnWait;
}

static void TcgPlayer_EndTurnWait(enum BattlerId battler)
{
    if (TcgMessage_IsBusy())
        return;

    TcgPlayerFlow_EndWatch();
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE,
                                      B_ACTION_NOTHING_FAINTED, 0);
    BtlController_Complete(battler);
}

static void TcgPlayer_ShowEndTurnConfirm(enum BattlerId battler)
{
    TcgBenchUi_HideActionCursor();
    ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
    TcgBenchUi_HideSelection();

    // BG0 is priority 0, but BG2/BG3 use 1/3. Priority 2 would push the
    // sprite behind the battlefield. Priority 1 is behind BG0 (the Yes/No
    // window) and still in front of the field background.
    TcgBench_SetGroupPriority(1);

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    TcgMessage_PrepareWindow(B_WIN_YESNO);
    TcgCursor_LoadPalette();
    TcgMessage_Show(B_WIN_MSG, TCG_TEXT_END_TURN_CONFIRM);

    HandleBattleWindow(YESNOBOX_X_Y, 0);
    BattlePutTextOnWindow(gText_BattleYesNoChoice, B_WIN_YESNO);
    gMultiUsePlayerCursor = 1;
    BattleCreateYesNoCursorAt(1);

    gBattlerControllerFuncs[battler] = TcgPlayer_EndTurnConfirmInput;
}

static void TcgPlayer_EndTurnConfirmInput(enum BattlerId battler)
{
    if (TcgMessage_IsBusy())
        return;

    if (JOY_NEW(DPAD_UP) && gMultiUsePlayerCursor != 0)
    {
        PlaySE(SE_SELECT);
        BattleDestroyYesNoCursorAt(gMultiUsePlayerCursor);
        gMultiUsePlayerCursor = 0;
        BattleCreateYesNoCursorAt(0);
    }
    if (JOY_NEW(DPAD_DOWN) && gMultiUsePlayerCursor == 0)
    {
        PlaySE(SE_SELECT);
        BattleDestroyYesNoCursorAt(gMultiUsePlayerCursor);
        gMultiUsePlayerCursor = 1;
        BattleCreateYesNoCursorAt(1);
    }
    if (JOY_NEW(A_BUTTON))
    {
        u8 choice = gMultiUsePlayerCursor;

        TcgBench_RestoreGroupPriority();
        HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
        PlaySE(SE_SELECT);
        TcgMessage_Reset();

        if (choice == 0)
        {
            TcgPlayer_EndTurn(battler);
        }
        else
        {
            TcgFlow_ReturnToMainMenu(battler);
        }
        return;
    }
    if (JOY_NEW(B_BUTTON))
    {
        TcgBench_RestoreGroupPriority();
        HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
        PlaySE(SE_SELECT);
        TcgMessage_Reset();
        TcgFlow_ReturnToMainMenu(battler);
    }
}

static void TcgPlayer_OpenFightMenu(enum BattlerId battler)
{
    PlaySE(SE_SELECT);
    ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
    TcgBenchUi_HideSelection();
    TcgPlayerFlow_EndWatch();
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_MOVE, 0);
    BtlController_Complete(battler);
}

static void TcgPlayer_AttachEnergyToActive(enum BattlerId battler)
{
    u8 energyType;
    u8 nick[POKEMON_NAME_LENGTH + 1];
    u8 line[48];
    u8 *ptr;

    AttachTurnEnergyToSlot(B_SIDE_PLAYER, 0);
    TcgEnergy_PlayAttachAnimation(B_SIDE_PLAYER, 0,
        gTcgBattleState.lastAttachedEnergyType[B_SIDE_PLAYER]);
    PlaySE(SE_M_STAT_INCREASE);
    if (!ChallengeMenu_IsAutoBattleActive())
        DoBounceEffect(0, BOUNCE_MON, 7, 1);
    UpdateTcgBenchHealthboxes();

    energyType = gTcgBattleState.lastGeneratedEnergyType[B_SIDE_PLAYER];
    if (energyType >= NUM_ENERGY_TYPES)
        energyType = ENERGY_COLORLESS;
    GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_NICKNAME, nick);
    StringGet_Nickname(nick);
    ptr = StringCopy(line, TCG_TEXT_ATTACHED);
    ptr = StringCopy(ptr, sTcgEnergyNames[energyType]);
    ptr = StringCopy(ptr, TCG_TEXT_ENERGY_TO);
    ptr = StringCopy(ptr, nick);
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
    TcgUi_ShowMessageEx(B_WIN_MSG, line, 70);
}

static void Task_TcgPlayerAttachEnergyThenFight(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (data[0])
    {
    case 0:
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_MESSAGE);
        TcgPlayer_AttachEnergyToActive(data[1]);
        data[0] = 1;
        break;
    case 1:
        if (TcgMessage_IsBusy())
            return;
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RUNNING);
        // H3.75: the Energy-attach animation can change the battle background
        // and BG palettes. Let it finish before the engine builds the move
        // windows, otherwise its late background restore paints the freshly
        // printed B_WIN_MOVE_NAME_* windows black.
        if (TcgAnim_IsBusy() || !IsBattleAnimScriptIdle())
        {
            if (++data[2] < 600)
                return;
            data[2] = 0;
            TcgAnim_AbortAndReset();
        }
        // H3.75/H3.79: rebuild the BG0 textbox/window layer only when the
        // attach animation actually changed the background. Reloading the
        // base textbox for Aqua Ring Heal etc. wiped the visible message
        // window and produced a black B_WIN_MSG interior.
        TcgAnim_RestoreBattleLayerForAnimation(TcgEnergy_GetAnimation(
            gTcgBattleState.lastAttachedEnergyType[B_SIDE_PLAYER]));
        TcgPlayer_OpenFightMenu(data[1]);
        DestroyTask(taskId);
        break;
    }
}

static void TcgPlayer_ShowEnergyFightPrompt(enum BattlerId battler)
{
    u8 nick[POKEMON_NAME_LENGTH + 1];
    u8 line[64];
    u8 *ptr;

    TcgBenchUi_HideActionCursor();
    ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
    TcgBenchUi_HideSelection();
    TcgBench_SetGroupPriority(1);

    GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_NICKNAME, nick);
    StringGet_Nickname(nick);
    ptr = StringCopy(line, COMPOUND_STRING("Energy unused! Attach\nto "));
    ptr = StringCopy(ptr, nick);
    ptr = StringCopy(ptr, COMPOUND_STRING(" first?"));
    *ptr = EOS;

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    TcgMessage_PrepareWindow(B_WIN_YESNO);
    TcgCursor_LoadPalette();
    TcgMessage_Show(B_WIN_MSG, line);

    HandleBattleWindow(YESNOBOX_X_Y, 0);
    BattlePutTextOnWindow(gText_BattleYesNoChoice, B_WIN_YESNO);
    // Default to YES: attaching the unused Energy before FIGHT is the common
    // intent, so A immediately attaches and continues to the move menu.
    gMultiUsePlayerCursor = 0;
    BattleCreateYesNoCursorAt(0);

    gBattlerControllerFuncs[battler] = TcgPlayer_EnergyFightPromptInput;
}

static void TcgPlayer_EnergyFightPromptInput(enum BattlerId battler)
{
    if (TcgMessage_IsBusy())
        return;

    if (JOY_NEW(DPAD_UP) && gMultiUsePlayerCursor != 0)
    {
        PlaySE(SE_SELECT);
        BattleDestroyYesNoCursorAt(gMultiUsePlayerCursor);
        gMultiUsePlayerCursor = 0;
        BattleCreateYesNoCursorAt(0);
    }
    if (JOY_NEW(DPAD_DOWN) && gMultiUsePlayerCursor == 0)
    {
        PlaySE(SE_SELECT);
        BattleDestroyYesNoCursorAt(gMultiUsePlayerCursor);
        gMultiUsePlayerCursor = 1;
        BattleCreateYesNoCursorAt(1);
    }
    if (JOY_NEW(A_BUTTON))
    {
        u8 choice = gMultiUsePlayerCursor;

        TcgBench_RestoreGroupPriority();
        PlaySE(SE_SELECT);
        TcgMessage_Reset();

        if (choice == 0)
        {
            u8 task;

            // Close the card before clearing the Yes/No window: clearing the
            // prompt while the card is still open redraws the whole card only
            // to tear it down immediately afterwards.
            TcgBattleUi_CloseCard();
            HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
            task = CreateTask(Task_TcgPlayerAttachEnergyThenFight, 1);

            if (task < NUM_TASKS && gTasks[task].isActive
             && gTasks[task].func == Task_TcgPlayerAttachEnergyThenFight)
            {
                gBattlerControllerFuncs[battler] = BattleControllerDummy;
                gTasks[task].data[0] = 0;
                gTasks[task].data[1] = battler;
                gTasks[task].data[2] = 0;
                TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_ATTACH, battler, TCG_FLOW_STAGE_MESSAGE);
            }
            else
            {
                TcgPlayer_AttachEnergyToActive(battler);
                // No task slot: finish the animation now and restore the BG
                // layer before the move menu is built.
                TcgAnim_Reset();
                TcgAnim_RestoreBattleLayerForAnimation(TcgEnergy_GetAnimation(
                    gTcgBattleState.lastAttachedEnergyType[B_SIDE_PLAYER]));
                TcgPlayer_OpenFightMenu(battler);
            }
        }
        else
        {
            // No: proceed to the attack list. Switch the card to its move
            // focus before clearing the prompt so the finger glides straight
            // from No to the move rows instead of stalling on the old action
            // column or vanishing for a frame.
            TcgBattleUi_SetCardMoveMode(TRUE);
            HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
            TcgPlayer_OpenFightMenu(battler);
        }
        return;
    }
    if (JOY_NEW(B_BUTTON))
    {
        TcgBench_RestoreGroupPriority();
        TcgBattleUi_SetCardMoveMode(TRUE);
        HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
        PlaySE(SE_SELECT);
        TcgMessage_Reset();
        TcgPlayer_OpenFightMenu(battler);
    }
}

static void TcgPlayer_EmitSelectedMove(enum BattlerId battler)
{
    u32 canSelectTarget = 0;
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);

    // Hide the move-select page immediately. Loading the animated battler
    // palette writes BG palette bank 8, which the cost window (B_WIN_PP)
    // shares for its energy icons; without hiding first, that window flashes
    // as a colored strip for one frame before the move animation starts.
    TcgBattleUi_CloseCard();
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;

    TryToHideMoveInfoWindow();
    PlaySE(SE_SELECT);

    enum MoveTarget moveTarget = GetBattlerMoveTargetType(battler, moveInfo->moves[gMoveSelectionCursor[battler]]);
    bool32 isUserOrAlly = moveTarget == TARGET_USER || moveTarget == TARGET_USER_OR_ALLY || moveTarget == TARGET_USER_AND_ALLY;

    if (gBattleStruct->zmove.viewing)
    {
        gBattleStruct->zmove.viewing = FALSE;
        if (GetMoveCategory(moveInfo->moves[gMoveSelectionCursor[battler]]) != DAMAGE_CATEGORY_STATUS)
            moveTarget = TARGET_SELECTED;  //damaging z moves always have selected target
    }

    // Status moves turn into Max Guard when Dynamaxed, targets user.
    if (GetActiveGimmick(battler) == GIMMICK_DYNAMAX || IsGimmickSelected(battler, GIMMICK_DYNAMAX))
        moveTarget = GetMoveTarget(GetMaxMove(battler, moveInfo->moves[gMoveSelectionCursor[battler]]));

    if (isUserOrAlly)
        gMultiUsePlayerCursor = battler;
    else if (moveTarget == TARGET_ALLY)
        gMultiUsePlayerCursor = BATTLE_PARTNER(battler);
    else
        gMultiUsePlayerCursor = GetOpposingSideBattler(battler);

    enum BattlerId partner = GetPartnerBattler(battler);

    if (gBattleResources->bufferA[battler][1]) // a double battle
    {
        if (!CanSelectBattler(moveTarget))
            canSelectTarget = 1; // either selected or user
        if (moveTarget == TARGET_USER_OR_ALLY && IsBattlerAlive(partner))
            canSelectTarget = 1;

        if (moveInfo->currentPp[gMoveSelectionCursor[battler]] == 0)
        {
            canSelectTarget = 0;
        }
        else if (isUserOrAlly && !IsBattlerAlive(partner))
        {
            gMultiUsePlayerCursor = battler;
            canSelectTarget = 0;
        }

        if (B_SHOW_TARGETS == TRUE)
        {
            // Show all available targets for multi-target moves
            if (moveTarget == TARGET_ALL_BATTLERS || moveTarget == TARGET_FIELD)
            {
                for (enum BattlerId i = 0; i < gBattlersCount; i++)
                    TryShowAsTarget(i);

                canSelectTarget = 3;
            }
            else if (IsSpreadMove(moveTarget) || moveTarget == TARGET_OPPONENTS_FIELD || moveTarget == TARGET_USER_AND_ALLY)
            {
                TryShowAsTarget(gMultiUsePlayerCursor);
                TryShowAsTarget(GetPartnerBattler(gMultiUsePlayerCursor));
                if (moveTarget == TARGET_FOES_AND_ALLY)
                    TryShowAsTarget(GetPartnerBattler(battler));
                canSelectTarget = 2;
            }
        }
    }

    switch (canSelectTarget)
    {
    case 0:
    default:
        if (gBattleStruct->gimmick.playerSelect)
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | RET_GIMMICK | (gMultiUsePlayerCursor << 8));
        else
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | (gMultiUsePlayerCursor << 8));
        HideGimmickTriggerSprite();
        TryHideLastUsedBall();
        BtlController_Complete(battler);
        break;
    case 1:
        gBattlerControllerFuncs[battler] = HandleInputChooseTarget;

        if (moveTarget == TARGET_USER || moveTarget == TARGET_USER_OR_ALLY)
            gMultiUsePlayerCursor = battler;
        else if (!IsBattlerAlive(GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT)))
            gMultiUsePlayerCursor = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
        else
            gMultiUsePlayerCursor = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        if (B_SHOW_EFFECTIVENESS)
            MoveSelectionDisplayMoveEffectiveness(CheckTypeEffectiveness(battler, gMultiUsePlayerCursor), battler);

        gSprites[gBattlerSpriteIds[gMultiUsePlayerCursor]].callback = SpriteCB_ShowAsMoveTarget;
        break;
    case 2:
        gBattlerControllerFuncs[battler] = HandleInputShowTargets;
        break;
    case 3: // Entire field
        gBattlerControllerFuncs[battler] = HandleInputShowEntireFieldTargets;
        break;
    }
}

void TcgPlayer_CancelPendingMoveSelection(enum BattlerId battler)
{
    void (*nextFunc)(enum BattlerId);

    if (battler >= MAX_BATTLERS_COUNT)
        return;

    nextFunc = gBattlerControllerFuncs[battler];
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, 0xFFFF);
    BtlController_Complete(battler);
    // Complete() resets the controller to PlayerBufferRunCommand. Keep the
    // owner installed by the Power (field selector, animation task, or the move
    // input itself for an immediate resolution).
    gBattlerControllerFuncs[battler] = nextFunc;
}

void TcgPlayer_HideMoveSelectionUi(void)
{
    TcgBattleUi_CloseCard();
    TryToHideMoveInfoWindow();
    if (gBattleStruct == NULL)
        return;

    gBattleStruct->descriptionSubmenu = FALSE;
    gBattleStruct->zmove.viewing = FALSE;
    gBattleStruct->gimmick.playerSelect = FALSE;

    if (gCategoryIconSpriteId != 0xFF
     && gCategoryIconSpriteId < MAX_SPRITES
     && gSprites[gCategoryIconSpriteId].inUse)
        DestroySprite(&gSprites[gCategoryIconSpriteId]);
    gCategoryIconSpriteId = 0xFF;

    if (IsGimmickTriggerSpriteActive())
        HideGimmickTriggerSprite();
}

static const struct TcgCardInfo *TcgPlayer_GetMoveInfo(u8 *costEnergySlot, bool8 *puppetMaster)
{
    u16 cardId = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_EXP);
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

    *costEnergySlot = 0;
    *puppetMaster = FALSE;

    if (info != NULL && info->cardId == CARD_CLEFAIRY_DOLL)
    {
        s8 hypnoSlot = GetTcgPuppetMasterHypnoSlot(B_SIDE_PLAYER);

        if (hypnoSlot >= 0)
        {
            const struct TcgCardInfo *hypno =
                GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][hypnoSlot]));

            if (hypno != NULL)
            {
                *costEnergySlot = hypnoSlot;
                *puppetMaster = TRUE;
                return hypno;
            }
        }
    }

    return info;
}

static bool8 TcgPlayer_PowerUsableAtSlot(u8 slot)
{
    u16 cardId;
    const struct TcgCardInfo *info;
    enum BattlerId active;

    if (slot >= PARTY_SIZE)
        return FALSE;

    cardId = GetMonCardId(&gParties[B_TRAINER_PLAYER][slot]);
    info = GetTcgCardInfo(cardId);
    if (info == NULL || TcgChallenges_GetCardPowerId(info) == 0)
        return FALSE;
    if (!TcgPowerIsManuallyActivatable(TcgChallenges_GetCardPowerId(info))
     || !TcgPowerSlotAllowed(TcgChallenges_GetCardPowerId(info), slot))
        return FALSE;

    if (gTcgBattleState.goopGasActive[B_SIDE_PLAYER]
     || gTcgBattleState.goopGasActive[B_SIDE_OPPONENT])
        return FALSE;

    if (TcgToxicGasActive())
        return FALSE;

    if (gTcgBattleState.powerUsedThisTurn[B_SIDE_PLAYER * PARTY_SIZE + slot])
        return FALSE;

    if (slot == 0)
    {
        active = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        if ((gBattleMons[active].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
         || gBattleMons[active].volatiles.confusionTurns > 0)
            return FALSE;
    }

    // Effect-level precondition (target/resource). This is the same predicate
    // the execution guard and the rival AI use, so gray state and behavior can
    // never disagree.
    return TcgPower_CanActivate(B_SIDE_PLAYER, slot, TcgChallenges_GetCardPowerId(info));
}

static bool8 TcgPlayer_RetreatUsable(enum BattlerId battler)
{
    if (!CanPlayerRetreatThisTurn())
        return FALSE;
    if (gBattleMons[battler].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
        return FALSE;
    if (gTcgBattleState.slotEnergyCount[B_SIDE_PLAYER][0] < GetTcgPlayerRetreatCost())
        return FALSE;

    for (u8 i = 1; i < MAX_FIELD_POKEMON; i++)
    {
        if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP) > 0)
            return TRUE;
    }

    return FALSE;
}

// Card catalog attacks keep their original move1/move2 layout even when the
// Gen 3 battle menu uses Select to reorder the visible move list. Resolve the
// selected move back to the catalog's attack slot before reading its cost,
// effect precondition or rule data.
static u8 TcgPlayer_GetCardMoveSlot(const struct TcgCardInfo *info, enum Move move)
{
    u16 move1, move2;
    u8 offset = 0;

    if (info == NULL || move == MOVE_NONE || move == MOVE_RETREAT || move == MOVE_HELPING_HAND)
        return 0xFF;
    move1 = TcgChallenges_GetAttackMove(info, 0);
    move2 = TcgChallenges_GetAttackMove(info, 1);
    if (TcgChallenges_GetCardPowerId(info) != 0)
        offset = 1;
    if (move == move1)
        return offset;
    if (move == move2)
        return offset + 1;
    return 0xFF;
}

static bool8 TcgPlayer_AttackUsable(enum BattlerId battler, enum Move move,
                                    const struct TcgCardInfo *info, u8 costEnergySlot)
{
    const struct TcgAttackCost *cost;
    u8 cardSlot = TcgPlayer_GetCardMoveSlot(info, move);

    (void)battler;
    if (info == NULL || cardSlot == 0xFF)
        return FALSE;
    if (gBattleTurnCounter == 0 && gTcgBattleState.firstTurnFirstPlayer)
        return FALSE;
    if (gBattleMons[battler].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
        return FALSE;

    cost = GetTcgMoveCost(info, cardSlot);
    if (cost == NULL)
        return FALSE;
    if (!TcgMove_CanUse(B_SIDE_PLAYER, info, cardSlot))
        return FALSE;

    return HasEnoughEnergyForAttack(B_SIDE_PLAYER, costEnergySlot, cost);
}

static bool8 TcgPlayer_HasUsableAttack(enum BattlerId battler)
{
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    u8 costEnergySlot = 0;
    bool8 puppetMaster = FALSE;
    const struct TcgCardInfo *info = TcgPlayer_GetMoveInfo(&costEnergySlot, &puppetMaster);

    (void)puppetMaster;

    if (info == NULL)
        return FALSE;

    for (u8 slot = 0; slot < MAX_MON_MOVES; slot++)
    {
        enum Move move = moveInfo->moves[slot];

        if (move == MOVE_NONE || move == MOVE_RETREAT || move == MOVE_HELPING_HAND)
            continue;
        if (TcgPlayer_AttackUsable(battler, move, info, costEnergySlot))
            return TRUE;
    }

    return FALSE;
}

static bool8 TcgPlayer_HasUsefulActions(enum BattlerId battler)
{
    if (TcgPlayer_CanAttachEnergyNow())
        return TRUE;

    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        if (TcgPlayer_PowerUsableAtSlot(slot))
            return TRUE;
    }

    return TcgPlayer_HasUsableAttack(battler);
}

static enum Move TcgBenchMoveAt(const struct TcgCardInfo *info, u8 slot)
{
    u16 move1, move2;

    if (info == NULL || TcgCard_IsItemPokemon(info))
        return MOVE_NONE;
    move1 = TcgChallenges_GetAttackMove(info, 0);
    move2 = TcgChallenges_GetAttackMove(info, 1);

    if (TcgChallenges_GetCardPowerId(info) != 0)
    {
        if (slot == 0)
            return MOVE_HELPING_HAND;
        if (slot == 1)
            return move1 != MOVE_NONE ? move1 : MOVE_TACKLE;
        if (slot == 2)
            return move2;
        return MOVE_RETREAT;
    }

    if (slot == 0)
        return move1 != MOVE_NONE ? move1 : MOVE_TACKLE;
    if (slot == 1)
        return move2;
    if (slot == 2)
        return MOVE_NONE;
    return MOVE_RETREAT;
}

static bool8 TcgBenchMoveVisible(u8 slot)
{
    const struct TcgCardInfo *info;
    enum Move move;

    if (sTcgBenchMoveSlot >= PARTY_SIZE || slot >= MAX_MON_MOVES)
        return FALSE;

    info = GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][sTcgBenchMoveSlot]));
    move = TcgBenchMoveAt(info, slot);
    return move != MOVE_NONE;
}

static void TcgBenchMoveMenu_CloseMoveInfo(enum BattlerId battler)
{
    if (!gBattleStruct->descriptionSubmenu)
        return;

    gBattleStruct->descriptionSubmenu = FALSE;
    if (gCategoryIconSpriteId != 0xFF)
    {
        DestroySprite(&gSprites[gCategoryIconSpriteId]);
        gCategoryIconSpriteId = 0xFF;
    }

    FillWindowPixelBuffer(B_WIN_MOVE_DESCRIPTION, BattleGetWindowFillValue(B_WIN_MOVE_DESCRIPTION));
    ClearStdWindowAndFrame(B_WIN_MOVE_DESCRIPTION, FALSE);
    CopyWindowToVram(B_WIN_MOVE_DESCRIPTION, COPYWIN_GFX);
    MoveSelectionDisplayPpNumber(battler);
    MoveSelectionDisplayMoveType(battler);
}

static void TcgBenchMoveMenu_Close(enum BattlerId battler)
{
    u8 i;

    TcgBenchMoveMenu_CloseMoveInfo(battler);
    for (i = 0; i < MAX_MON_MOVES; i++)
        MoveSelectionDestroyCursorAt(i);

    TcgPlayer_HideMoveSelectionUi();
    sTcgBenchMoveSlot = 0xFF;
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = DISPLAY_HEIGHT;
    InitPokemonActionSubMenu(battler);
}

static void TcgBenchMoveMenu_HandleInput(enum BattlerId battler)
{
    u8 cursor = gMoveSelectionCursor[battler];
    u8 next = cursor;
    const struct TcgCardInfo *info = NULL;

    if (TcgMessage_IsBusy())
        return;

    if (gBattleStruct->descriptionSubmenu)
    {
        if (JOY_NEW(B_MOVE_DESCRIPTION_BUTTON) || JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            TcgBenchMoveMenu_CloseMoveInfo(battler);
        }
        return;
    }

    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        TcgBenchMoveMenu_Close(battler);
        return;
    }

    if (JOY_NEW(B_MOVE_DESCRIPTION_BUTTON)
     && !(B_MOVE_DESCRIPTION_BUTTON == L_BUTTON && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A))
    {
        gBattleStruct->descriptionSubmenu = TRUE;
        TryMoveSelectionDisplayMoveDescription(battler);
        return;
    }

    if (JOY_NEW(DPAD_LEFT))
    {
        if (cursor == 3)
            next = 0;
        else if (cursor & 1)
            next = cursor ^ 1;
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if (!(cursor & 1))
            next = cursor ^ 1;
        else if (cursor == 3)
            next = 0;
    }
    else if (JOY_NEW(DPAD_UP | DPAD_DOWN))
    {
        next = cursor ^ 2;
    }

    if (next != cursor && !TcgBenchMoveVisible(next))
    {
        u8 fallback = next ^ 1;

        if (TcgBenchMoveVisible(fallback))
            next = fallback;
        else
            next = cursor;
    }

    if (next != cursor)
    {
        PlaySE(SE_SELECT);
        MoveSelectionDestroyCursorAt(cursor);
        gMoveSelectionCursor[battler] = next;
        MoveSelectionCreateCursorAt(next, 0);
        MoveSelectionDisplayPpNumber(battler);
        MoveSelectionDisplayMoveType(battler);
        TryMoveSelectionDisplayMoveDescription(battler);
        return;
    }

    if (JOY_NEW(A_BUTTON))
    {
        if (sTcgBenchMoveSlot < PARTY_SIZE)
            info = GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][sTcgBenchMoveSlot]));

        if (cursor == 0 && info != NULL && TcgChallenges_GetCardPowerId(info) != 0)
        {
            PlaySE(SE_SELECT);
            if (TcgPlayer_TryUsePower(battler, sTcgBenchMoveSlot))
            {
                // A successful Power owns its resolution (immediate or
                // animation task). Clear the bench selector state before the
                // normal action-menu return.
                TcgPlayer_HideMoveSelectionUi();
                sTcgBenchMoveSlot = 0xFF;
                if (gBattlerControllerFuncs[battler] == TcgBenchMoveMenu_HandleInput)
                    TcgFlow_ReturnToMainMenu(battler);
            }
            // A rejected Power has already shown its specific block message;
            // keep the four-slot selector open so the player can retry or back out.
            return;
        }

        PlaySE(SE_FAILURE);
        TcgUi_ShowMessage(B_WIN_MSG, (TcgBenchMoveAt(info, cursor) == MOVE_RETREAT)
            ? TCG_TEXT_BENCH_CANNOT_RETREAT : TCG_TEXT_BENCH_CANNOT_ATTACK);
    }
}

static void TcgBenchMoveMenu_Open(enum BattlerId battler, u8 slot)
{
    sTcgBenchMoveSlot = slot;
    gBattleStruct->descriptionSubmenu = FALSE;
    gMoveSelectionCursor[battler] = 0;
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = DISPLAY_HEIGHT * 2;

    MoveSelectionDisplayMoveNames(battler);
    MoveSelectionCreateCursorAt(0, 0);
    MoveSelectionDisplayPpNumber(battler);
    MoveSelectionDisplayMoveType(battler);
    TryToAddMoveInfoWindow();

    TcgPlayerFlow_EndWatch();
    gBattlerControllerFuncs[battler] = TcgBenchMoveMenu_HandleInput;
}

static u8 TcgActionCursorX(u8 cursorPosition)
{
    // The TCG main menu uses the old 7-tile column layout again; the original
    // BG tile arrow sits immediately left of each column.
    return 7 * (cursorPosition & 1) + 16;
}

static void Tcg_ClearPrizeCounters(void)
{
    gTcgBattleState.pendingPlayerPrizes = 0;
    gTcgBattleState.pendingOpponentPrizes = 0;
    gTcgBattleState.pendingPlayerAllPrizes = FALSE;
    gTcgBattleState.pendingOpponentAllPrizes = FALSE;
}

static u8 TcgAutoBattle_PickPromotionSlot(void)
{
    u8 bestSlot = 0xFF;
    s32 bestScore = -1;

    for (u8 slot = 1; slot < MAX_FIELD_POKEMON; slot++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][slot];

        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE
         || GetMonData(mon, MON_DATA_HP) == 0)
            continue;
        {
            u16 damage = 0;
            u8 moveSlot = GetTcgBestAffordableMove(B_SIDE_PLAYER, slot, &damage);
            s32 score = (moveSlot != 0xFF)
                ? 1000 + (s32)damage
                : (s32)GetMonData(mon, MON_DATA_HP);

            if (score > bestScore)
            {
                bestScore = score;
                bestSlot = slot;
            }
        }
    }
    return bestSlot;
}

static void TcgAutoBattle_ClearBounces(void)
{
    for (u8 b = 0; b < gBattlersCount; b++)
    {
        EndBounceEffect(b, BOUNCE_HEALTHBOX);
        EndBounceEffect(b, BOUNCE_MON);
    }
}

static void TcgAutoBattle_CloseTurnUi(enum BattlerId battler)
{
    TcgAutoBattle_ClearBounces();
    TcgBattleUi_CloseCard();
    TcgBattleUi_CloseBoard();
    TcgBenchUi_HideActionCursor();
    TcgBenchUi_HideSelection();
    ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
}

static bool8 TcgAutoBattle_FindHandIndex(u16 cardId, u8 *outIndex)
{
    for (u8 i = 0; i < TcgHand_GetCount(); i++)
    {
        if (TcgHand_GetCard(i) == cardId)
        {
            *outIndex = i;
            return TRUE;
        }
    }
    return FALSE;
}

static bool8 TcgAutoBattle_TryEvolutionStep(enum BattlerId battler)
{
    u16 cardId;
    u8 slot;
    u8 handIndex;

    if (!TcgAI_FindEvolution(B_SIDE_PLAYER, &cardId, &slot)
     || !TcgAutoBattle_FindHandIndex(cardId, &handIndex))
        return FALSE;

    TcgHand_RemoveAt(handIndex);
    if (!TcgField_Evolve(B_SIDE_PLAYER, slot, cardId))
    {
        TcgHand_InsertCard(cardId, handIndex);
        return FALSE;
    }
    gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
    return TRUE;
}

static bool8 TcgAutoBattle_TryBenchStep(enum BattlerId battler)
{
    u16 cardId;
    u8 slot;
    u8 handIndex;

    if (!TcgAI_FindBasic(B_SIDE_PLAYER, &cardId, &slot)
     || !TcgAutoBattle_FindHandIndex(cardId, &handIndex))
        return FALSE;

    TcgHand_RemoveAt(handIndex);
    if (!TcgField_PlayBasic(B_SIDE_PLAYER, cardId, slot))
    {
        TcgHand_InsertCard(cardId, handIndex);
        return FALSE;
    }
    if (slot > 0)
        PlaySE(SE_BALL_THROW);
    gTcgBattleState.pendingPlacedCard = cardId;
    gTcgBattleState.pendingPlacedSlot = slot;
    gTcgBattleState.pendingFieldCard = 0;
    gTcgBattleState.pendingHandCardIndex = 0xFF;
    gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
    Tcg_ShowPendingPlacementMessage();
    gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
    return TRUE;
}

static bool8 TcgAutoBattle_TryPowerStep(enum BattlerId battler)
{
    u8 slot;
    u16 cardId;

    if (!TcgAI_TryPower(B_SIDE_PLAYER, &slot, &cardId))
        return FALSE;

    memset(gTcgBattleState.pendingPowerSelections, 0,
           sizeof(gTcgBattleState.pendingPowerSelections));
    gTcgBattleState.pendingPowerSelectionCount = 0;
    gTcgBattleState.pendingPowerSourceSlot = slot;
    gTcgBattleState.pendingPowerId = TcgChallenges_GetCardPowerId(GetTcgCardInfo(cardId));
    gTcgBattleState.pendingPowerTargetSlot = 0xFF;
    TcgPlayer_TryUsePower(battler, slot);
    if (gBattlerControllerFuncs[battler] != BattleControllerDummy)
        gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
    return TRUE;
}

static bool8 TcgAutoBattle_TryTrainerStep(enum BattlerId battler)
{
    s8 trainerIndex = TcgAI_FindTrainerCard(B_SIDE_PLAYER);
    u16 cardId;

    if (trainerIndex < 0)
        return FALSE;

    cardId = TcgHand_GetCard(trainerIndex);
    TcgHand_RemoveAt(trainerIndex);
    gTcgBattleState.pendingTrainerCard = cardId;
    gTcgBattleState.pendingHandCardIndex = trainerIndex;
    gTcgBattleState.pendingTrainerTarget = 0;
    memset(gTcgBattleState.pendingTrainerSelections, 0,
           sizeof(gTcgBattleState.pendingTrainerSelections));
    gTcgBattleState.pendingTrainerSelectionCount = 0;
    gTcgBattleState.pendingFieldCard = 0;
    gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;

    if (!TcgTrainerRules_CanUse(cardId, B_SIDE_PLAYER))
    {
        Tcg_ReturnPendingCardToHand();
        TcgTurn_SetBusy(FALSE);
        return FALSE;
    }
    Tcg_StartTrainerCardFlow(battler);
    return TRUE;
}

static bool8 TcgAutoBattle_TryEnergyStep(enum BattlerId battler)
{
    u8 slot;

    if (!TcgPlayer_CanAttachEnergyNow()
     || !gTcgBattleState.energyAvailable[B_SIDE_PLAYER]
     || (gBattleTurnCounter == 0 && gTcgBattleState.firstTurnFirstPlayer))
        return FALSE;

    slot = TcgAI_ChooseEnergySlot(B_SIDE_PLAYER);
    TcgPlayer_AttachEnergyAction(battler, slot);
    return TRUE;
}

static void TcgAutoBattle_StartRetreat(enum BattlerId battler, u8 slot)
{
    u8 cost = GetTcgPlayerRetreatCost();
    u8 comeBack[64];
    u8 go[64];
    u8 taskId;

    if (!TcgPlayer_BenchSlotAlive(slot)
     || !CanPlayerRetreatThisTurn()
     || gTcgBattleState.slotEnergyCount[B_SIDE_PLAYER][0] < cost
     || (gBattleMons[B_BATTLER_0].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS)))
    {
        gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
        return;
    }

    if (cost > 0)
        DiscardEnergyFromSlot(B_SIDE_PLAYER, 0, cost);

    TcgMessage_BuildPlayerRetreat(slot, comeBack, go);
    StringCopy(sTcgRetreatSentOutText, go);
    TcgBattlerVisual_HoldSwitchAfterReturn(B_SIDE_PLAYER);
    if (!TcgForceSwitchSide(B_SIDE_PLAYER, slot))
    {
        TcgBattlerVisual_ReleaseSwitch(B_SIDE_PLAYER);
        gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
        return;
    }
    TcgUi_ShowMessageEx(B_WIN_MSG, comeBack, 60);
    gTcgBattleState.retreatedThisTurn = TRUE;
    PlaySE(SE_SELECT);
    TcgBattleUi_HideSelectionCursor();
    TcgBenchUi_HideSelection();
    TcgBenchUi_HideActionCursor();
    UpdateTcgBenchHealthboxes();
    sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;
    sTcgFieldSelectCard = 0;
    sPlayerInitialFieldSelectionActive = FALSE;
    gTcgBattleState.pendingFieldCard = 0;
    gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;
    gTcgBattleState.fieldTargetBlinkState = 0;

    taskId = CreateTask(Task_TcgPlayerRetreatPresentation, 1);
    if (taskId >= NUM_TASKS
     || !gTasks[taskId].isActive
     || gTasks[taskId].func != Task_TcgPlayerRetreatPresentation)
    {
        TcgBattlerVisual_ReleaseSwitch(B_SIDE_PLAYER);
        TcgHandleManualRetreatTriggers(B_SIDE_PLAYER, slot);
        TcgFlow_ReturnToMainMenu(battler);
        return;
    }
    gTasks[taskId].data[0] = battler;
    gTasks[taskId].data[1] = slot;
    gTasks[taskId].data[2] = 0;
    gBattlerControllerFuncs[battler] = BattleControllerDummy;
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_RETREAT, battler, TCG_FLOW_STAGE_MESSAGE);
}

static bool8 TcgAutoBattle_TryRetreatStep(enum BattlerId battler)
{
    s8 slot = TcgAI_ChooseRetreatSlot(B_SIDE_PLAYER);

    if (slot < 0)
        return FALSE;
    TcgAutoBattle_StartRetreat(battler, (u8)slot);
    return TRUE;
}

static void TcgAutoBattle_RunTurnStep(enum BattlerId battler)
{
    TcgPlayerFlow_EndWatch();
    // AUTO BATTLES has no interactive prompt: EndBounceEffect was only
    // reached from the manual menu path, so one-shot Trainer/Energy bounces
    // stayed active forever on the rival (and its Trainer portrait).
    TcgAutoBattle_ClearBounces();
    while (sTcgAutoStep < TCG_AI_STEP_COUNT)
    {
        u8 step = sTcgAutoStep;

        sTcgAutoStep++;
        switch (step)
        {
        case TCG_AI_STEP_DRAW:
            break;
        case TCG_AI_STEP_EVOLVE:
            if (TcgAutoBattle_TryEvolutionStep(battler))
                return;
            break;
        case TCG_AI_STEP_BENCH:
            if (TcgAutoBattle_TryBenchStep(battler))
                return;
            break;
        case TCG_AI_STEP_POWER:
            if (TcgAutoBattle_TryPowerStep(battler))
                return;
            break;
        case TCG_AI_STEP_TRAINERS_PRE:
            if (TcgAutoBattle_TryTrainerStep(battler))
                return;
            break;
        case TCG_AI_STEP_ENERGY:
            if (TcgAutoBattle_TryEnergyStep(battler))
                return;
            break;
        case TCG_AI_STEP_RETREAT:
            if (TcgAutoBattle_TryRetreatStep(battler))
                return;
            break;
        case TCG_AI_STEP_TRAINERS_POST:
            if (TcgAutoBattle_TryTrainerStep(battler))
                return;
            break;
        case TCG_AI_STEP_ATTACK_OR_END:
            TcgAutoBattle_CloseTurnUi(battler);
            if (TcgAI_FindAttackSlot(B_SIDE_PLAYER, NULL) != 0xFF)
            {
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_MOVE, 0);
                BtlController_Complete(battler);
            }
            else
            {
                TcgPlayer_EndTurn(battler);
            }
            return;
        default:
            break;
        }
    }
}

static void TcgAutoBattle_ChooseMove(enum BattlerId battler)
{
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    u16 damage = 0;
    u8 moveSlot = TcgAI_FindAttackSlot(B_SIDE_PLAYER, &damage);
    enum Move selectedMove;
    u16 activeCardId;
    const struct TcgCardInfo *activeCardInfo;
    const struct TcgCardInfo *cardInfo;
    u16 tcgEffect = 0;
    u16 tcgDamage = 0;

    if (moveSlot >= MAX_MON_MOVES || moveInfo->moves[moveSlot] == MOVE_NONE)
    {
        moveSlot = 0;
        for (u8 i = 0; i < MAX_MON_MOVES; i++)
        {
            if (moveInfo->moves[i] != MOVE_NONE)
            {
                moveSlot = i;
                break;
            }
        }
    }
    gMoveSelectionCursor[battler] = moveSlot;
    selectedMove = moveInfo->moves[moveSlot];

    activeCardId = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_EXP);
    activeCardInfo = GetTcgCardInfo(activeCardId);
    cardInfo = activeCardInfo;
    if (activeCardInfo != NULL && activeCardInfo->cardId == CARD_CLEFAIRY_DOLL)
    {
        s8 hypnoSlot = GetTcgPuppetMasterHypnoSlot(B_SIDE_PLAYER);

        if (hypnoSlot >= 0)
        {
            const struct TcgCardInfo *hypno = GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][hypnoSlot]));

            if (hypno != NULL)
                cardInfo = hypno;
        }
    }

    if (cardInfo != NULL
     && !TcgBenchSniper_IsConfirmed()
     && TcgMove_GetCardEffect(battler, selectedMove, &tcgEffect, &tcgDamage))
    {
        bool8 wantsBenchTarget = FALSE;
        u8 benchDamage = 10;

        if (tcgEffect == EFFECT_TCG_BENCH_SNIPER)
        {
            wantsBenchTarget = TRUE;
            benchDamage = 10;
        }
        else if (activeCardInfo != NULL)
        {
            u8 ruleSlot = TcgMove_GetCardMoveSlot(battler, selectedMove);

            if (ruleSlot != 0xFF)
            {
                const struct TcgAttackRule *benchRule = TcgChallenges_GetAttackRule(activeCardInfo, ruleSlot);

                if (benchRule != NULL && benchRule->postKind == TCG_POST_BENCH_CHOOSE)
                {
                    wantsBenchTarget = TRUE;
                    benchDamage = benchRule->pp[0];
                }
            }
        }
        if (wantsBenchTarget)
        {
            u8 targetSlot = TcgBenchSniper_FindFirstTarget(B_SIDE_OPPONENT);

            if (targetSlot != 0xFF)
            {
                TcgBenchSniper_Begin(B_SIDE_PLAYER, benchDamage);
                TcgBenchSniper_SetTarget(targetSlot);
            }
        }
    }

    TcgAutoBattle_CloseTurnUi(battler);
    TcgPlayer_EmitSelectedMove(battler);
}

static void Task_TcgTurnStartMessage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    enum BattlerId battler = data[2];
    u8 line[64];
    bool8 showGeneratedEnergy = FALSE;

    switch (data[0])
    {
    case 0:
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_MESSAGE);
        // The turn banner is queued by PlayerHandleChooseAction() before
        // TcgTurn_Begin() queues the draw line, so this wait covers both.
        if (TcgMessage_IsBusy())
            return;

        Tcg_ClearPrizeCounters();
        if (gBattleTurnCounter == 0 && gTcgBattleState.firstTurnFirstPlayer)
        {
            StringCopy(line, TCG_TEXT_TURN1_NO_ENERGY_MSG);
        }
        else if (gTcgBattleState.energyGeneratedThisTurn[B_SIDE_PLAYER]
              && gTcgBattleState.lastGeneratedEnergyType[B_SIDE_PLAYER] < NUM_ENERGY_TYPES)
        {
            TcgMessage_BuildEnergyGenerated(B_SIDE_PLAYER,
                gTcgBattleState.lastGeneratedEnergyType[B_SIDE_PLAYER], line);
            showGeneratedEnergy = TRUE;
        }
        else
        {
            data[0] = 2;
            break;
        }
        // The rival-first opening means the player's first turn already
        // generates Energy while gBattleTurnCounter is still 0. Drive the
        // animation from the message itself, not from the engine turn number,
        // so that first generated Energy is visible too.
        if (showGeneratedEnergy)
        {
            enum BattlerId playerBattler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);

            // The generated-Energy presentation must stay still: clear any
            // leftover turn bounce so neither the Active, its healthbox nor
            // the right-side Energy icon moves during the message/animation.
            EndBounceEffect(playerBattler, BOUNCE_HEALTHBOX);
            EndBounceEffect(playerBattler, BOUNCE_MON);
            PlaySE(SE_M_STAT_INCREASE);
            TcgBattleUi_RevealGeneratedEnergy(B_SIDE_PLAYER);
            TcgEnergy_PlayGenerateAnimation(B_SIDE_PLAYER,
                gTcgBattleState.lastGeneratedEnergyType[B_SIDE_PLAYER]);
        }
        TcgUi_ShowMessageAuto(B_WIN_MSG, line);
        data[8] = showGeneratedEnergy;
        data[0] = 1;
        break;
    case 1:
        if (TcgMessage_IsBusy())
            return;
        TcgPlayerFlow_SetStage(TCG_FLOW_STAGE_RUNNING);
        // The generated-Energy animation is queued before its message. Let it
        // actually play (and release the table owner) before opening the next
        // message/menu, otherwise the turn banner can hide it completely.
        if (TcgAnim_IsBusy() || !IsBattleAnimScriptIdle())
        {
            if (++data[7] < 600)
                return;
            data[7] = 0;
            TcgAnim_AbortAndReset();
        }
        if (data[8])
        {
            data[8] = 0;
            TcgAnim_RestoreBattleLayerForAnimation(TcgEnergy_GetAnimation(
                gTcgBattleState.lastGeneratedEnergyType[B_SIDE_PLAYER]));
        }
        // H3.71: the opponent's Energy attachment is announced during the
        // opponent's own turn. H3.72: no Prize text is emitted here either.
        data[0] = 4;
        break;
    case 4:
        TcgFlow_ReturnToMainMenu(battler);
        DestroyTask(taskId);
        break;
    }
}

static void TcgPlayer_BounceOwnActive(void)
{
    enum BattlerId playerBattler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);

    // Only the player's own Active should idle-bounce while the action prompt
    // is open. One-shot Trainer/switch feedback can leave the rival's bounce
    // sprite active after its side finishes, so clear every other battler.
    for (u8 b = 0; b < gBattlersCount; b++)
    {
        if (b == playerBattler)
            continue;
        EndBounceEffect(b, BOUNCE_HEALTHBOX);
        EndBounceEffect(b, BOUNCE_MON);
    }
    DoBounceEffect(playerBattler, BOUNCE_HEALTHBOX, 7, 1);
    DoBounceEffect(playerBattler, BOUNCE_MON, 7, 1);
}

static void TcgPlayer_ShowMainPrompt(enum BattlerId battler)
{
    TcgPlayer_BounceOwnActive();

    // (main prompt is rebuilt with the action menu; flow watch stays armed
    // until HandleChooseActionAfterDma3 releases it for user input.)
    enum BattlerId partner = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = DISPLAY_HEIGHT;

    if (B_SHOW_PARTNER_TARGET && gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER && IsBattlerAlive(partner))
    {
        StringCopy(gStringVar1, TCG_TEXT_PARTNER_PREFIX);
        enum Move move = GetBattlerChosenMove(partner);
        StringAppend(gStringVar1, GetMoveName(move));
        enum MoveTarget moveTarget = GetBattlerMoveTargetType(partner, move);
        if (moveTarget == TARGET_SELECTED || moveTarget == TARGET_SMART)
        {
            if (gAiBattleData->chosenTarget[partner] == B_POSITION_OPPONENT_LEFT)
                StringAppend(gStringVar1, COMPOUND_STRING(" -{UP_ARROW}"));
            else if (gAiBattleData->chosenTarget[partner] == B_POSITION_OPPONENT_RIGHT)
                StringAppend(gStringVar1, COMPOUND_STRING(" {UP_ARROW}-"));
            else if (gAiBattleData->chosenTarget[partner] == B_POSITION_PLAYER_LEFT)
                StringAppend(gStringVar1, COMPOUND_STRING(" {DOWN_ARROW}-"));
            else if (gAiBattleData->chosenTarget[partner] == B_POSITION_PLAYER_RIGHT)
                StringAppend(gStringVar1, COMPOUND_STRING(" -{DOWN_ARROW}"));
        }
        else if (moveTarget == TARGET_USER_AND_ALLY)
        {
            StringAppend(gStringVar1, COMPOUND_STRING(" {DOWN_ARROW}{DOWN_ARROW}"));
        }
        else if (moveTarget == TARGET_BOTH)
        {
            StringAppend(gStringVar1, COMPOUND_STRING(" {UP_ARROW}{UP_ARROW}"));
        }
        else if (moveTarget == TARGET_FOES_AND_ALLY)
        {
            StringAppend(gStringVar1, COMPOUND_STRING(" {V_D_ARROW}{UP_ARROW}"));
        }
        else if (moveTarget == TARGET_ALL_BATTLERS || moveTarget == TARGET_FIELD)
        {
            StringAppend(gStringVar1, COMPOUND_STRING(" {V_D_ARROW}{V_D_ARROW}"));
        }
        TcgMessage_Print(B_WIN_ACTION_PROMPT, gStringVar1);
        return;
    }

    StringCopy(gStringVar4, TCG_TEXT_WHAT_WILL);
    StringAppend(gStringVar4, gSaveBlock2Ptr->playerName);
    StringAppend(gStringVar4, TCG_TEXT_DO);
    TcgMessage_Print(B_WIN_ACTION_PROMPT, gStringVar4);
}

static void TcgPlayer_ClearPendingMoveCommand(enum BattlerId battler)
{
    if (battler >= MAX_BATTLERS_COUNT)
        return;

    gChosenMoveByBattler[battler] = MOVE_NONE;
    gCurrentMove = MOVE_NONE;
    gMoveSelectionCursor[battler] = 0;
    if (gBattleStruct != NULL)
        gBattleStruct->chosenMovePositions[battler] = 0;
    // H3.89b: do not rewrite bufferB here. The engine and the faint/switch-in
    // script still use the pending action handshake; clearing it in the common
    // menu-return path broke the post-KO promotion confirm.
}

static void TcgFlow_ReturnToMainMenu(enum BattlerId battler)
{
    // Single return point from every TCG submenu/target/Trainer task. The
    // caller owns and destroys its own task; this function only normalizes the
    // presentation and hands control back to the action-menu controller.
    TcgPlayer_HideMoveSelectionUi();
    TcgBattleUi_CloseCard();
    TcgBenchUi_HideSelection();
    TcgBenchUi_HideActionCursor();
    gTcgBattleState.fieldTargetBlinkState = 0;
    // Menus tear the battle screen down and leave the Active healthbox
    // invisible. Every return path (Hand/Bag/PC cancel included) must restore
    // it before the bench pairing can become visible again.
    for (u8 b = 0; b < gBattlersCount; b++)
    {
        if (gHealthboxSpriteIds[b] < MAX_SPRITES
         && gSprites[gHealthboxSpriteIds[b]].inUse
         && IsBattlerAlive(b)
         && (GetBattlerSide(b) == B_SIDE_PLAYER || gTcgBattleState.opponentActiveRevealed))
            SetHealthboxSpriteVisible(gHealthboxSpriteIds[b]);
    }
    UpdateTcgBenchHealthboxes();
    TcgPlayerFlow_EndWatch();
    PlayerHandleChooseAction(battler);
}

static void TcgPlayer_ThrowBallFromMenu(enum BattlerId battler)
{
    gBattleStruct->ackBallUseBtn = FALSE;
    gBattleStruct->ballSwapped = FALSE;
    TcgBattleUi_SetBallMenuArrows(FALSE);
    TcgBattleUi_CloseBoard();
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_THROW_BALL, 0);
    BtlController_Complete(battler);
}

static void TcgHandleInputChooseAction(enum BattlerId battler)
{
    if (TcgMessage_IsBusy())
        return;

    if (TcgPromotion_IsPending())
    {
        // Do not let a fainted Active open the normal action menu. The field
        // selector owns input until the player confirms a Bench replacement.
        TcgPlayer_StartFaintPromotionSelection();
        return;
    }

    // Clefairy Doll may use Hypno's attacks while Hypno is in play.
    TcgRefreshPuppetMasterMoves();

    enum Item itemId = gBattleResources->bufferA[battler][2] | (gBattleResources->bufferA[battler][3] << 8);

    TcgPlayer_BounceOwnActive();

    if (TcgBattleUi_IsBoardActive())
    {
        struct TcgBattleUiTarget target;

        TcgBattleUi_Refresh();
        if (TcgBattleUi_IsCardClosing())
            return;

        if (B_LAST_USED_BALL == TRUE && B_LAST_USED_BALL_CYCLE == TRUE
        && !(B_LAST_USED_BALL_BUTTON == L_BUTTON && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A))
        {
            if (!CanThrowLastUsedBall())
            {
                gBattleStruct->ackBallUseBtn = FALSE;
            }
            else if (JOY_NEW(B_LAST_USED_BALL_BUTTON))
            {
                gBattleStruct->ackBallUseBtn = TRUE;
                gBattleStruct->ballSwapped = FALSE;
                TcgBattleUi_SetBallMenuArrows(TRUE);
            }

            if (gBattleStruct->ackBallUseBtn)
            {
                if (JOY_HELD(B_LAST_USED_BALL_BUTTON)
                 && (JOY_NEW(DPAD_DOWN) || JOY_NEW(DPAD_RIGHT)))
                {
                    bool32 sameBall = FALSE;
                    u32 nextBall = GetNextBall(gBallToDisplay);

                    gBattleStruct->ballSwapped = TRUE;
                    if (gBallToDisplay == nextBall)
                        sameBall = TRUE;
                    else
                        gBallToDisplay = nextBall;
                    if (!sameBall)
                    {
                        TcgBattleUi_BounceBallMenuIcon();
                        TcgBattleUi_Refresh();
                    }
                    PlaySE(SE_SELECT);
                }
                else if (JOY_HELD(B_LAST_USED_BALL_BUTTON)
                      && (JOY_NEW(DPAD_UP) || JOY_NEW(DPAD_LEFT)))
                {
                    bool32 sameBall = FALSE;
                    u32 prevBall = GetPrevBall(gBallToDisplay);

                    gBattleStruct->ballSwapped = TRUE;
                    if (gBallToDisplay == prevBall)
                        sameBall = TRUE;
                    else
                        gBallToDisplay = prevBall;
                    if (!sameBall)
                    {
                        TcgBattleUi_BounceBallMenuIcon();
                        TcgBattleUi_Refresh();
                    }
                    PlaySE(SE_SELECT);
                }
                else if (JOY_NEW(B_BUTTON)
                      || (!JOY_HELD(B_LAST_USED_BALL_BUTTON) && gBattleStruct->ballSwapped))
                {
                    gBattleStruct->ackBallUseBtn = FALSE;
                    gBattleStruct->ballSwapped = FALSE;
                    TcgBattleUi_SetBallMenuArrows(FALSE);
                }
                else if (!JOY_HELD(B_LAST_USED_BALL_BUTTON) && CanThrowLastUsedBall())
                {
                    PlaySE(SE_SELECT);
                    TcgPlayer_ThrowBallFromMenu(battler);
                }
                return;
            }
        }

        if (JOY_NEW(B_BUTTON)
         && Tcg_IsWildBattle()
         && gSaveblock3.challengeSettings.runType == 2
         && !TcgBattleUi_IsCardOpen())
        {
            // Quick Run "B -> RUN cursor": move the board finger onto the
            // wild battle's RUN shortcut card instead of attacking.
            TcgBattleUi_SetFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 2);
            PlaySE(SE_SELECT);
            return;
        }
        if (JOY_NEW(START_BUTTON))
        {
            if (TcgBattleUi_MoveFocusToEndTurn())
                PlaySE(SE_SELECT);
            return;
        }
        if (JOY_NEW(DPAD_ANY))
        {
            u8 direction = JOY_NEW(DPAD_UP) ? DPAD_UP
                         : JOY_NEW(DPAD_DOWN) ? DPAD_DOWN
                         : JOY_NEW(DPAD_LEFT) ? DPAD_LEFT : DPAD_RIGHT;

            TcgBattleUi_MoveFocus(direction);
            PlaySE(SE_SELECT);
            return;
        }
        if (JOY_NEW(SELECT_BUTTON))
        {
            TcgBattleUi_CloseBoard();
            OpenDeckStorageFromBattle(battler);
            return;
        }
        if (!JOY_NEW(A_BUTTON))
            return;

        target = TcgBattleUi_GetFocus();
        switch (target.kind)
        {
        case TCG_UI_TARGET_BALL_MENU:
            if (CanThrowLastUsedBall())
            {
                PlaySE(SE_SELECT);
                TcgPlayer_ThrowBallFromMenu(battler);
            }
            else
            {
                PlaySE(SE_FAILURE);
            }
            return;
        case TCG_UI_TARGET_HAND:
            PlaySE(SE_SELECT);
            TcgBattleUi_CloseBoard();
            OpenTcgHandFromBattle(battler);
            return;
        case TCG_UI_TARGET_END_TURN:
            if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES) == SPECIES_NONE
             || gBattleMons[battler].hp == 0)
            {
                PlaySE(SE_FAILURE);
                TcgPlayer_ShowFullScreenMessage(battler, TCG_TEXT_NO_ACTIVE);
                return;
            }
            PlaySE(SE_SELECT);
            TcgBattleUi_CloseBoard();
            if (TcgPlayer_HasUsefulActions(battler))
                TcgPlayer_ShowEndTurnConfirm(battler);
            else
                TcgPlayer_EndTurn(battler);
            return;
        case TCG_UI_TARGET_FIELD:
            if (target.side == B_SIDE_OPPONENT && Tcg_IsWildBattle()
             && (target.slot == 1 || target.slot == 2))
            {
                TcgBattleUi_CloseBoard();
                TcgPlayer_UseWildShortcut(battler, target.slot);
                return;
            }
            {
                enum BattleTrainer trainer = (target.side == B_SIDE_PLAYER)
                    ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
                struct Pokemon *mon = (target.slot < PARTY_SIZE)
                    ? &gParties[trainer][target.slot] : NULL;

                // Empty/knocked-out bench slots stay focusable for the finger
                // cursor, but confirming them only plays the error beep.
                if (mon == NULL
                 || GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE
                 || GetMonData(mon, MON_DATA_HP) == 0)
                {
                    PlaySE(SE_FAILURE);
                    return;
                }
            }
            PlaySE(SE_SELECT);
            gTcgBattleState.selectedFieldSide = target.side;
            gTcgBattleState.selectedFieldSlot = target.slot;
            gTcgBattleState.fieldTargetBlinkState = 0;
            TcgBattleUi_CloseBoard();
            TcgBenchUi_HideSelection();
            InitPokemonActionSubMenu(battler);
            return;
        default:
            return;
        }
    }

    if (JOY_REPEAT(DPAD_ANY) && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A)
        gPlayerDpadHoldFrames++;
    else
        gPlayerDpadHoldFrames = 0;

    if (B_LAST_USED_BALL == TRUE && B_LAST_USED_BALL_CYCLE == TRUE
    && !(B_LAST_USED_BALL_BUTTON == L_BUTTON && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A))
    {
        if (!gLastUsedBallMenuPresent)
        {
            gBattleStruct->ackBallUseBtn = FALSE;
        }
        else if (JOY_NEW(B_LAST_USED_BALL_BUTTON))
        {
            gBattleStruct->ackBallUseBtn = TRUE;
            gBattleStruct->ballSwapped = FALSE;
            ArrowsChangeColorLastBallCycle(TRUE);
        }

        if (gBattleStruct->ackBallUseBtn)
        {
            if (JOY_HELD(B_LAST_USED_BALL_BUTTON) && (JOY_NEW(DPAD_DOWN) || JOY_NEW(DPAD_RIGHT)))
            {
                bool32 sameBall = FALSE;
                u32 nextBall = GetNextBall(gBallToDisplay);
                gBattleStruct->ballSwapped = TRUE;
                if (gBallToDisplay == nextBall)
                    sameBall = TRUE;
                else
                    gBallToDisplay = nextBall;
                SwapBallToDisplay(sameBall);
                PlaySE(SE_SELECT);
            }
            else if (JOY_HELD(B_LAST_USED_BALL_BUTTON) && (JOY_NEW(DPAD_UP) || JOY_NEW(DPAD_LEFT)))
            {
                bool32 sameBall = FALSE;
                u32 prevBall = GetPrevBall(gBallToDisplay);
                gBattleStruct->ballSwapped = TRUE;
                if (gBallToDisplay == prevBall)
                    sameBall = TRUE;
                else
                    gBallToDisplay = prevBall;
                SwapBallToDisplay(sameBall);
                PlaySE(SE_SELECT);
            }
            else if (JOY_NEW(B_BUTTON) || (!JOY_HELD(B_LAST_USED_BALL_BUTTON) && gBattleStruct->ballSwapped))
            {
                gBattleStruct->ackBallUseBtn = FALSE;
                gBattleStruct->ballSwapped = FALSE;
                ArrowsChangeColorLastBallCycle(FALSE);
            }
            else if (!JOY_HELD(B_LAST_USED_BALL_BUTTON) && CanThrowLastUsedBall())
            {
                gBattleStruct->ackBallUseBtn = FALSE;
                PlaySE(SE_SELECT);
                ArrowsChangeColorLastBallCycle(FALSE);
                TryHideLastUsedBall();
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_THROW_BALL, 0);
                BtlController_Complete(battler);
            }
            return;
        }
    }

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        TryHideLastUsedBall();

        switch (gActionSelectionCursor[battler])
        {
        case 0: // Top left - PLAY
            TcgBenchUi_HideActionCursor();
            InitFieldSelection(battler);
            return;
        case 1: // Top right - DECK
            TcgBenchUi_HideActionCursor();
            OpenDeckStorageFromBattle(battler);
            return;
        case 2: // Bottom left - HAND
            TcgBenchUi_HideActionCursor();
            OpenTcgHandFromBattle(battler);
            return;
        case 3: // Bottom right - END TURN
            if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES) == SPECIES_NONE || gBattleMons[battler].hp == 0)
            {
                PlaySE(SE_FAILURE);
                TcgPlayer_ShowFullScreenMessage(battler, TCG_TEXT_NO_ACTIVE);
                return;
            }
            if (TcgPlayer_HasUsefulActions(battler))
            {
                TcgPlayer_ShowEndTurnConfirm(battler);
                return;
            }
            TcgPlayer_EndTurn(battler);
            return;
        }
    }
    else if (JOY_NEW(DPAD_LEFT))
    {
        if (gActionSelectionCursor[battler] & 1) // if is B_ACTION_USE_ITEM or B_ACTION_RUN
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
            gActionSelectionCursor[battler] ^= 1;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
        }
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if (!(gActionSelectionCursor[battler] & 1)) // if is B_ACTION_USE_MOVE or B_ACTION_SWITCH
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
            gActionSelectionCursor[battler] ^= 1;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
        }
    }
    else if (JOY_NEW(DPAD_UP))
    {
        if (gActionSelectionCursor[battler] & 2) // if is B_ACTION_SWITCH or B_ACTION_RUN
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
            gActionSelectionCursor[battler] ^= 2;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
        }
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        if (!(gActionSelectionCursor[battler] & 2)) // if is B_ACTION_USE_MOVE or B_ACTION_USE_ITEM
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
            gActionSelectionCursor[battler] ^= 2;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
        }
    }
    else if (JOY_NEW(B_BUTTON) || gPlayerDpadHoldFrames > 59)
    {
        if (IsDoubleBattle()
         && GetBattlerPosition(battler) == B_POSITION_PLAYER_RIGHT
         && !(gAbsentBattlerFlags & (1u << GetBattlerAtPosition(B_POSITION_PLAYER_LEFT)))
         && !(gBattleTypeFlags & BATTLE_TYPE_MULTI))
        {
            // Return item to bag if partner had selected one (if consumable).
            if (gBattleResources->bufferA[battler][1] == B_ACTION_USE_ITEM && GetItemConsumability(itemId))
            {
                AddBagItem(itemId, 1);
            }
            PlaySE(SE_SELECT);
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_CANCEL_PARTNER, 0);
            BtlController_Complete(battler);
        }
        else if (B_QUICK_MOVE_CURSOR_TO_RUN)
        {
            if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER)) // If wild battle, pressing B moves cursor to "Run".
            {
                PlaySE(SE_SELECT);
                ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
                gActionSelectionCursor[battler] = 3;
                ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
            }
        }
    }
    else if (JOY_NEW(START_BUTTON))
    {
        SwapHpBarsWithHpText();
    }
    else if (DEBUG_BATTLE_MENU == TRUE && JOY_NEW(SELECT_BUTTON))
    {
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_DEBUG, 0);
        BtlController_Complete(battler);
    }
    else if (B_LAST_USED_BALL == TRUE && B_LAST_USED_BALL_CYCLE == FALSE
             && JOY_NEW(B_LAST_USED_BALL_BUTTON) && CanThrowLastUsedBall())
    {
        PlaySE(SE_SELECT);
        TryHideLastUsedBall();
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_THROW_BALL, 0);
        BtlController_Complete(battler);
    }
}

void TcgHandleInputChooseMove(enum BattlerId battler)
{
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);

    TcgBattleUi_FlushCardDraw();
    if (TcgUi_IsSuspended() || TcgMessage_IsBusy())
        return;
    if (TcgBattleUi_IsCardRaiseAnimating())
        return;
    if (JOY_NEW(SELECT_BUTTON) && TcgPlayer_OpenCardSummary(battler))
        return;

    // The action-menu A press can still be held/repeated on the first frame
    // this menu opens. Without this lock that stale edge immediately confirms
    // whatever cursor was left over, which is how a move that is not in the
    // card's move list (for example Giant Tail) could be executed.
    if (sTcgMoveSelectionLock != 0)
    {
        sTcgMoveSelectionLock--;
        return;
    }

    if (TcgBattleUi_IsCardOpen() && TcgBattleUi_GetCardFocusKind() == 0)
    {
        // Pointer is on the right-side action menu while the engine waits
        // for a move-selection answer.
        if (JOY_NEW(DPAD_ANY))
        {
            u8 direction = JOY_NEW(DPAD_UP) ? DPAD_UP
                         : JOY_NEW(DPAD_DOWN) ? DPAD_DOWN
                         : JOY_NEW(DPAD_LEFT) ? DPAD_LEFT : DPAD_RIGHT;
            TcgBattleUi_MoveCardFocus(direction);
            PlaySE(SE_SELECT);
            return;
        }
        if (JOY_NEW(B_BUTTON))
        {
            // Only B over the right-side action menu closes the card and
            // cancels the pending move-selection request.
            PlaySE(SE_SELECT);
            TcgBattleUi_SetCardMoveMode(FALSE);
            TcgBattleUi_CloseCardAnimated();
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, 0xFFFF);
            BtlController_Complete(battler);
            return;
        }
        if (JOY_NEW(A_BUTTON))
        {
            u8 action = TcgBattleUi_GetCardAction();

            if (action == TCG_CARD_ACTION_PLAY)
            {
                PlaySE(SE_SELECT);
                TcgBattleUi_SetCardMoveMode(TRUE);
                return;
            }
            if (action == TCG_CARD_ACTION_RETREAT)
            {
                u8 slot;
                u8 retreatSlot = 0xFF;

                for (slot = 0; slot < MAX_MON_MOVES; slot++)
                {
                    if (moveInfo->moves[slot] == MOVE_RETREAT)
                    {
                        retreatSlot = slot;
                        break;
                    }
                }
                if (retreatSlot != 0xFF)
                {
                    gMoveSelectionCursor[battler] = retreatSlot;
                    // Fall through to the shared A-button move handler.
                }
                else
                {
                    PlaySE(SE_FAILURE);
                    return;
                }
            }
            else
            {
                // Attach is not part of the move-selection request; cancel
                // cleanly back to the action menu instead of corrupting it.
                if (!TcgBattleUi_IsCardActionEnabled(TCG_CARD_ACTION_ATTACH))
                {
                    PlaySE(SE_FAILURE);
                    return;
                }
                PlaySE(SE_SELECT);
                TcgBattleUi_CloseCard();
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, 0xFFFF);
                BtlController_Complete(battler);
                return;
            }
        }
        else
        {
            return;
        }
    }
    else if (TcgBattleUi_IsCardOpen() && TcgBattleUi_IsCardMoveMode())
    {
        if (JOY_NEW(START_BUTTON))
        {
            PlaySE(SE_SELECT);
            TcgBattleUi_ToggleCardMoveInfo();
            return;
        }
        if (JOY_NEW(DPAD_ANY))
        {
            u8 direction = JOY_NEW(DPAD_UP) ? DPAD_UP
                         : JOY_NEW(DPAD_DOWN) ? DPAD_DOWN
                         : JOY_NEW(DPAD_LEFT) ? DPAD_LEFT : DPAD_RIGHT;
            TcgBattleUi_MoveCardFocus(direction);
            PlaySE(SE_SELECT);
            return;
        }
        if (JOY_NEW(B_BUTTON))
        {
            // B closes the Move Info description first; otherwise it returns
            // the pointer from the attack list to the right-side action menu
            // (only B there cancels/closes the card).
            PlaySE(SE_SELECT);
            if (TcgBattleUi_IsCardMoveInfoOpen())
                TcgBattleUi_CloseCardMoveInfo();
            else
                TcgBattleUi_SetCardMoveMode(FALSE);
            return;
        }
        if (!JOY_NEW(A_BUTTON))
            return;
        {
            const struct TcgCardInfo *moveCard;
            u8 uiMove = TcgBattleUi_GetCardMove();
            u8 engineSlot = 0xFF;
            u8 slot;
            u8 costEnergySlot = 0;
            bool8 puppetMaster = FALSE;

            moveCard = TcgPlayer_GetMoveInfo(&costEnergySlot, &puppetMaster);

            for (slot = 0; slot < MAX_MON_MOVES; slot++)
            {
                enum Move slotMove = moveInfo->moves[slot];
                u8 uiIndex = 0xFF;
                u8 attack;

                if (slotMove == MOVE_NONE || slotMove == MOVE_RETREAT)
                    continue;
                if (TcgChallenges_GetCardPowerId(moveCard) != 0)
                {
                    if (slotMove == MOVE_HELPING_HAND)
                        uiIndex = 0;
                    else
                    {
                        for (attack = 0; attack < 2; attack++)
                        {
                            if (TcgChallenges_GetAttackMove(moveCard, attack) == slotMove)
                            {
                                uiIndex = 1 + attack;
                                break;
                            }
                        }
                    }
                }
                else
                {
                    for (attack = 0; attack < 2; attack++)
                    {
                        if (TcgChallenges_GetAttackMove(moveCard, attack) == slotMove)
                        {
                            uiIndex = attack;
                            break;
                        }
                    }
                }
                if (uiIndex == uiMove)
                {
                    engineSlot = slot;
                    break;
                }
            }
            if (engineSlot == 0xFF)
                return;
            gMoveSelectionCursor[battler] = engineSlot;
        }
    }

    if (gMoveSelectionCursor[battler] >= MAX_MON_MOVES)
        gMoveSelectionCursor[battler] = 0;

    if (JOY_HELD(DPAD_ANY) && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A)
        gPlayerDpadHoldFrames++;
    else
        gPlayerDpadHoldFrames = 0;

    if (JOY_NEW(A_BUTTON) && !gBattleStruct->descriptionSubmenu)
    {
        u8 slot = gMoveSelectionCursor[battler];
        u16 activeCardId = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_EXP);
        const struct TcgCardInfo *activeCardInfo = GetTcgCardInfo(activeCardId);
        const struct TcgCardInfo *cardInfo = activeCardInfo;
        u8 costEnergySlot = 0;
        u16 tcgEffect = 0;
        u16 tcgDamage = 0;

        if (activeCardInfo != NULL && activeCardInfo->cardId == CARD_CLEFAIRY_DOLL)
        {
            s8 hypnoSlot = GetTcgPuppetMasterHypnoSlot(B_SIDE_PLAYER);
            if (hypnoSlot >= 0)
            {
                const struct TcgCardInfo *hypno = GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][hypnoSlot]));
                if (hypno != NULL)
                {
                    cardInfo = hypno;
                    costEnergySlot = hypnoSlot;
                }
            }
        }

        // TCG Pocket Rule: Pokémon Power in Slot 1 cannot be used while Asleep, Paralyzed, or Confused
        enum Move selectedMove = moveInfo->moves[slot];

        if (selectedMove == MOVE_HELPING_HAND && activeCardInfo && TcgChallenges_GetCardPowerId(activeCardInfo) != 0)
        {
            if (TcgPlayer_TryUsePower(battler, 0))
            {
                bool8 returnToMainMenu = (gBattlerControllerFuncs[battler] == HandleInputChooseMove);

                TcgPlayer_HideMoveSelectionUi();
                if (gBattleOutcome == 0)
                {
                    TcgPlayer_CancelPendingMoveSelection(battler);
                    if (returnToMainMenu)
                        TcgFlow_ReturnToMainMenu(battler);
                }
            }
            return;
        }
        else if (cardInfo != NULL)
        {
            enum Move move = selectedMove;

            if (move == MOVE_RETREAT)
            {
                u8 retreatCost = GetTcgPlayerRetreatCost();
                bool8 hasBench = FALSE;

                for (u8 i = 1; i < MAX_FIELD_POKEMON; i++)
                {
                    if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) != SPECIES_NONE
                     && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP) > 0)
                    {
                        hasBench = TRUE;
                        break;
                    }
                }

                // Energy has priority over the Bench check: a player without
                // enough Energy must see the real reason even when the Bench
                // is empty.
                if (gTcgBattleState.slotEnergyCount[B_SIDE_PLAYER][0] < retreatCost)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_NOT_ENOUGH_ENERGY);
                    return;
                }
                if (!hasBench)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_NO_BENCH);
                    return;
                }
                if (!CanPlayerRetreatThisTurn())
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, gTcgBattleState.retreatedThisTurn
                        ? TCG_TEXT_RETREAT_ALREADY : TCG_TEXT_CANNOT_RETREAT);
                    return;
                }
                if (gBattleMons[battler].status1 & STATUS1_SLEEP)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_ATTACK_ASLEEP);
                    return;
                }
                if (gBattleMons[battler].status1 & STATUS1_PARALYSIS)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_ATTACK_PARALYZED);
                    return;
                }

                // Retreat is a TCG field action. It must never emit
                // B_ACTION_SWITCH or open the vanilla party menu: the party
                // menu and Cmd_getswitchedmondata would swap the party and the
                // attached Energy a second time.
                // H4.5: Retreat is chosen from the engine-driven move list, so
                // its CONTROLLER_CHOSEMOVE reply must be cancelled before the
                // field selector takes over. Otherwise the next FIGHT reply is
                // parsed as this move selection and skips the Bench selector.
                if (TcgPlayer_StartRetreatSelection(battler))
                    TcgPlayer_CancelPendingMoveSelection(battler);
                return;
            }
            else if (move != MOVE_NONE)
            {
                const struct TcgAttackCost *cost = NULL;
                u8 cardSlot = TcgPlayer_GetCardMoveSlot(cardInfo, move);

                if (!TcgMove_CanUse(B_SIDE_PLAYER, cardInfo, cardSlot))
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_MOVE_BLOCKED);
                    return;
                }

                // TCG Pocket Rule: only the player going first cannot attack
                // on turn 1. Powers and Retreat remain available.
                if (gBattleTurnCounter == 0 && gTcgBattleState.firstTurnFirstPlayer)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_TURN1_NO_ATTACK);
                    return;
                }

                if (gBattleMons[battler].status1 & STATUS1_SLEEP)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_ATTACK_ASLEEP);
                    return;
                }

                if (gBattleMons[battler].status1 & STATUS1_PARALYSIS)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_ATTACK_PARALYZED);
                    return;
                }

                cost = GetTcgMoveCost(cardInfo, cardSlot);

                if (cost == NULL)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_MOVE_BLOCKED);
                    return;
                }

                if (!HasEnoughEnergyForAttack(B_SIDE_PLAYER, costEnergySlot, cost))
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_NOT_ENOUGH_ENERGY);
                    return;
                }
            }
        }

        // H3.94/H4.5 Rule 1: both the legacy single-target Bench sniper and the
        // rule-driven choose-Bench post effects pick their rival Bench slot
        // before the "used move" line and animation. B cancels cleanly back to
        // FIGHT without spending the attack or the turn.
        {
            bool8 wantsBenchTarget = FALSE;
            bool8 benchOnly = FALSE;
            u8 benchDamage = 10;
            u8 ruleSlot = 0xFF;
            const struct TcgAttackRule *benchRule = NULL;

            if (cardInfo != NULL
             && !TcgBenchSniper_IsConfirmed()
             && TcgMove_GetCardEffect(battler, moveInfo->moves[gMoveSelectionCursor[battler]],
                                      &tcgEffect, &tcgDamage))
            {
                if (tcgEffect == EFFECT_TCG_BENCH_SNIPER)
                {
                    wantsBenchTarget = TRUE;
                    benchDamage = 10;
                    benchOnly = (tcgDamage == 0);
                }
                else if (activeCardInfo != NULL)
                {
                    ruleSlot = TcgMove_GetCardMoveSlot(battler,
                        moveInfo->moves[gMoveSelectionCursor[battler]]);
                    if (ruleSlot != 0xFF)
                        benchRule = TcgChallenges_GetAttackRule(activeCardInfo, ruleSlot);
                    if (benchRule != NULL && benchRule->postKind == TCG_POST_BENCH_CHOOSE)
                    {
                        wantsBenchTarget = TRUE;
                        benchDamage = benchRule->pp[0];
                        benchOnly = TcgChallenges_IsAttackBenchOnly(activeCardInfo, ruleSlot);
                    }
                }
            }
            if (wantsBenchTarget && !TcgBenchSniper_HasLegalTarget(B_SIDE_OPPONENT))
            {
                // A Bench-only attack cannot resolve without a target and must
                // not play an Active-only animation. Group A still hits the
                // Active; its post-animation step prints "no effect".
                if (benchOnly)
                {
                    PlaySE(SE_FAILURE);
                    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_NO_EFFECT);
                    return;
                }
            }
            else if (wantsBenchTarget)
            {
                TcgBenchSniper_Begin(B_SIDE_PLAYER, benchDamage);
                if (TcgPlayer_StartBenchSniperSelection())
                    return;
                TcgBenchSniper_Clear();
            }
        }

        TcgPlayer_EmitSelectedMove(battler);

    }
    else if ((JOY_NEW(B_BUTTON) || gPlayerDpadHoldFrames > 59)  && !gBattleStruct->descriptionSubmenu)
    {
        PlaySE(SE_SELECT);
        gBattleStruct->gimmick.playerSelect = FALSE;
        if (gBattleStruct->zmove.viewing)
        {
            ReloadMoveNames(battler);
            ChangeGimmickTriggerSprite(gBattleStruct->gimmick.triggerSpriteId, gBattleStruct->gimmick.playerSelect);
        }
        else
        {
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, 0xFFFF);
            HideGimmickTriggerSprite();
            BtlController_Complete(battler);
            TcgPlayer_HideMoveSelectionUi();
        }
    }
    else if (JOY_NEW(DPAD_LEFT) && !gBattleStruct->zmove.viewing)
    {
        u8 newCursor = gMoveSelectionCursor[battler];
        if (gMoveSelectionCursor[battler] == 3)
            newCursor = 0;
        else if (gMoveSelectionCursor[battler] & 1)
            newCursor = gMoveSelectionCursor[battler] ^ 1;

        if (newCursor != gMoveSelectionCursor[battler] && moveInfo->moves[newCursor] != MOVE_NONE)
        {
            MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
            gMoveSelectionCursor[battler] = newCursor;
            PlaySE(SE_SELECT);
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
            TryMoveSelectionDisplayMoveDescription(battler);
            TryChangeZTrigger(battler, gMoveSelectionCursor[battler]);
        }
    }
    else if (JOY_NEW(DPAD_RIGHT) && !gBattleStruct->zmove.viewing)
    {
        u8 newCursor = gMoveSelectionCursor[battler];
        if (gMoveSelectionCursor[battler] == 0)
        {
            if (moveInfo->moves[1] != MOVE_NONE)
                newCursor = 1;
            else if (moveInfo->moves[3] != MOVE_NONE)
                newCursor = 3;
        }
        else if (gMoveSelectionCursor[battler] == 2 && moveInfo->moves[3] != MOVE_NONE)
        {
            newCursor = 3;
        }

        if (newCursor != gMoveSelectionCursor[battler] && moveInfo->moves[newCursor] != MOVE_NONE)
        {
            MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
            gMoveSelectionCursor[battler] = newCursor;
            PlaySE(SE_SELECT);
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
            TryMoveSelectionDisplayMoveDescription(battler);
            TryChangeZTrigger(battler, gMoveSelectionCursor[battler]);
        }
    }
    else if (JOY_NEW(DPAD_UP) && !gBattleStruct->zmove.viewing)
    {
        u8 newCursor = gMoveSelectionCursor[battler];
        if (gMoveSelectionCursor[battler] == 3)
        {
            if (moveInfo->moves[1] != MOVE_NONE)
                newCursor = 1;
            else
                newCursor = 0;
        }
        else if (gMoveSelectionCursor[battler] == 2)
        {
            newCursor = 0;
        }

        if (newCursor != gMoveSelectionCursor[battler] && moveInfo->moves[newCursor] != MOVE_NONE)
        {
            MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
            gMoveSelectionCursor[battler] = newCursor;
            PlaySE(SE_SELECT);
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
            TryMoveSelectionDisplayMoveDescription(battler);
            TryChangeZTrigger(battler, gMoveSelectionCursor[battler]);
        }
    }
    else if (JOY_NEW(DPAD_DOWN) && !gBattleStruct->zmove.viewing)
    {
        u8 newCursor = gMoveSelectionCursor[battler];
        if (moveInfo->moves[3] != MOVE_NONE)
            newCursor = 3;
        else if (moveInfo->moves[2] != MOVE_NONE)
            newCursor = 2;

        if (newCursor != gMoveSelectionCursor[battler] && moveInfo->moves[newCursor] != MOVE_NONE)
        {
            MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
            gMoveSelectionCursor[battler] = newCursor;
            PlaySE(SE_SELECT);
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
            TryMoveSelectionDisplayMoveDescription(battler);
            TryChangeZTrigger(battler, gMoveSelectionCursor[battler]);
        }
    }
    else if (B_MOVE_REARRANGEMENT_IN_BATTLE < GEN_4 && JOY_NEW(SELECT_BUTTON) && !gBattleStruct->zmove.viewing && !gBattleStruct->descriptionSubmenu)
    {
        if (gNumberOfMovesToChoose > 1 && !(gBattleTypeFlags & BATTLE_TYPE_LINK))
        {
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 29);

            if (gMoveSelectionCursor[battler] != 0)
                gMultiUsePlayerCursor = 0;
            else
                gMultiUsePlayerCursor = gMoveSelectionCursor[battler] + 1;

            MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 27);
            BattlePutTextOnWindow(gText_BattleSwitchWhich, B_WIN_SWITCH_PROMPT);
            gBattlerControllerFuncs[battler] = HandleMoveSwitching;
        }
    }
    else if (gBattleStruct->descriptionSubmenu)
    {
        if (JOY_NEW(B_MOVE_DESCRIPTION_BUTTON) || JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
        {
            gBattleStruct->descriptionSubmenu = FALSE;
            if (gCategoryIconSpriteId != 0xFF)
            {
                DestroySprite(&gSprites[gCategoryIconSpriteId]);
                gCategoryIconSpriteId = 0xFF;
            }

            FillWindowPixelBuffer(B_WIN_MOVE_DESCRIPTION, BattleGetWindowFillValue(B_WIN_MOVE_DESCRIPTION));
            ClearStdWindowAndFrame(B_WIN_MOVE_DESCRIPTION, FALSE);
            CopyWindowToVram(B_WIN_MOVE_DESCRIPTION, COPYWIN_GFX);
            PlaySE(SE_SELECT);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
        }
    }
    else if (JOY_NEW(B_MOVE_DESCRIPTION_BUTTON) &&
        !(B_MOVE_DESCRIPTION_BUTTON == L_BUTTON && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A))
    {
        gBattleStruct->descriptionSubmenu = TRUE;
        TryMoveSelectionDisplayMoveDescription(battler);
    }
    else if (JOY_NEW(START_BUTTON))
    {
        if (gBattleStruct->gimmick.usableGimmick[battler] != GIMMICK_NONE
            && !HasTrainerUsedGimmick(battler, gBattleStruct->gimmick.usableGimmick[battler])
            && !(gBattleStruct->gimmick.usableGimmick[battler] == GIMMICK_Z_MOVE
                 && GetUsableZMove(battler, moveInfo->moves[gMoveSelectionCursor[battler]]) == MOVE_NONE))
        {
            gBattleStruct->gimmick.playerSelect ^= 1;
            ReloadMoveNames(battler);
            ChangeGimmickTriggerSprite(gBattleStruct->gimmick.triggerSpriteId, gBattleStruct->gimmick.playerSelect);
            PlaySE(SE_SELECT);
        }
    }
}

static void TcgPlayerHandleChooseAction(enum BattlerId battler)
{
    s32 i;

    // The opening Active is placed by BATTLE_INTRO_STATE_TCG_CHOOSE_ACTIVE.
    // A stale CHOOSE_ACTIVE after placement is normalized; a live opening
    // choice restarts the hand fade instead of returning from a controller
    // callback without programming gBattlerControllerFuncs (H4.2).
#if defined(TCG_DEBUG_ASSERTS)
    assertf(gTcgBattleState.phase == TCG_PHASE_BATTLE
         || !gTcgBattleState.activeMonPlaced,
            "TCG action menu reached during the opening Active choice");
#endif
    if (gTcgBattleState.phase == TCG_PHASE_CHOOSE_ACTIVE
     || (gTcgBattleState.phase == TCG_PHASE_INTRO && !gTcgBattleState.activeMonPlaced))
    {
        if (gTcgBattleState.activeMonPlaced)
        {
            gTcgBattleState.phase = TCG_PHASE_BATTLE;
        }
        else
        {
            gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
            TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_INTRO_HAND, battler, TCG_FLOW_STAGE_MESSAGE);
            if (!sPlayerInitialHandOpening && !gPaletteFade.active)
                gTcgBattleState.phase = TCG_PHASE_INTRO;
            PlayerOpenInitialActiveHand(battler);
            return;
        }
    }

    if (TcgPromotion_IsPending())
    {
        if (ChallengeMenu_IsAutoBattleActive())
        {
            u8 slot = TcgAutoBattle_PickPromotionSlot();

            if (slot != 0xFF)
            {
                gTcgBattleState.selectedFieldSide = B_SIDE_PLAYER;
                gTcgBattleState.selectedFieldSlot = slot;
                sTcgFieldSelectAction = TCG_FIELD_ACTION_PROMOTE_ACTIVE;
                TcgPlayer_CommitPromotion(battler);
                return;
            }
        }
        // A pending KO promotion owns the player input. Build the Bench
        // selector instead of the normal action menu.
        if (TcgPlayer_StartFaintPromotionSelection())
            return;

        // Pending side gone stale or no legal Bench: resolve the faint state
        // deterministically instead of spinning on the same action command.
        gTcgBattleState.pendingPromotionSide = 0xFF;
        TcgHandleDirectFaints();
        if (gBattleOutcome != 0)
        {
            TcgPlayerFlow_EndWatch();
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_NOTHING_FAINTED, 0);
            BtlController_Complete(battler);
        }
        else
        {
            gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
        }
        return;
    }

    // H3.89b: clear stale move state only when the normal action menu is
    // actually built. Doing it in the shared menu-return path ran during the
    // KO promotion selector and broke the promotion confirm.
    TcgPlayer_ClearPendingMoveCommand(battler);

    // TCG Pocket alternates turns. The inactive side simply passes.
    if (!TcgTurn_IsActiveSide(B_SIDE_PLAYER))
    {
        TcgPlayerFlow_EndWatch();
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_NOTHING_FAINTED, 0);
        BtlController_Complete(battler);
        return;
    }

    // An opponent Trainer sequence or message must finish before the player
    // menu is built. Retry next frame instead of opening a concurrent menu.
    // The watchdog owns recovery if TcgTurn_IsBusy() is left set without a
    // live task/message/animation owner.
    if (TcgTurn_IsBusy() || TcgMessage_IsBusy())
    {
        gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
        TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_ACTION_MENU, battler,
            TcgMessage_IsBusy() ? TCG_FLOW_STAGE_MESSAGE : TCG_FLOW_STAGE_RUNNING);
        return;
    }

    // Show the turn banner and the Energy Zone / opponent attachment as their
    // own sequential messages before the action menu. H3.71: the banner must
    // be queued before TcgTurn_Begin() (which queues the draw line) so every
    // turn reads "<side>'s turn!" -> "<side> drew 1 card!".
    bool8 turnWillStart = !gTcgBattleState.turnStarted;
    bool8 turnJustStarted;

    if (turnWillStart)
    {
        sTcgAutoStep = TCG_AI_STEP_DRAW;
        TcgTurn_ShowBanner(B_SIDE_PLAYER);
    }
    turnJustStarted = TcgTurn_Begin(B_SIDE_PLAYER);
    if (turnJustStarted)
    {
        u8 task;

        task = CreateTask(Task_TcgTurnStartMessage, 1);
        if (task < NUM_TASKS && gTasks[task].isActive && gTasks[task].func == Task_TcgTurnStartMessage)
        {
            gBattlerControllerFuncs[battler] = BattleControllerDummy;
            gTasks[task].data[0] = 0;
            gTasks[task].data[1] = 0;
            gTasks[task].data[2] = battler;
            TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_TURN_START, battler, TCG_FLOW_STAGE_MESSAGE);
            return;
        }
        // Task table exhausted: drop the optional banner/messages so the duel
        // cannot softlock, then continue to the action menu.
        TcgMessage_Reset();
    }

    if (ChallengeMenu_IsAutoBattleActive())
    {
        gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;
        if (TcgAnim_IsBusy() || TcgTableAnimationActive(0) || !IsBattleAnimScriptIdle())
            return;
        TcgAutoBattle_RunTurnStep(battler);
        return;
    }

    gBattlerControllerFuncs[battler] = HandleChooseActionAfterDma3;
    TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_ACTION_MENU, battler, TCG_FLOW_STAGE_RUNNING);
    BattleTv_ClearExplosionFaintCause();
    TcgBenchUi_HideSelection();
    sTcgMainActionMenu = TRUE;

    TcgBattleUi_OpenBoard();
    TcgPlayerFlow_EndWatch();
    gBattlerControllerFuncs[battler] = TcgHandleInputChooseAction;
}

static void TcgMoveSelectionDisplayMoveNames(enum BattlerId battler)
{
    s32 i;
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    bool8 bench = (sTcgBenchMoveSlot < PARTY_SIZE);
    u8 benchSlot = sTcgBenchMoveSlot;
    u8 costEnergySlot = 0;
    bool8 puppetMaster = FALSE;
    const struct TcgCardInfo *info = bench
        ? GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][benchSlot]))
        : TcgPlayer_GetMoveInfo(&costEnergySlot, &puppetMaster);
    u8 name[64];
    gNumberOfMovesToChoose = 0;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        enum Move move = bench ? TcgBenchMoveAt(info, i) : moveInfo->moves[i];
        bool8 gray = FALSE;
        bool8 isAbility = (move == MOVE_HELPING_HAND && info != NULL && TcgChallenges_GetCardPowerId(info) != 0);
        const u8 *prefix = NULL;

        MoveSelectionDestroyCursorAt(i);

        if (move == MOVE_NONE)
            StringCopy(name, GetMoveName(MOVE_NONE));
        else if (move == MOVE_RETREAT)
            StringCopy(name, TCG_TEXT_RETREAT_LABEL);
        else if (info != NULL)
        {
            // Resolve by the actual move ID in this slot. Using the card's
            // Power flags to choose the name made cards without a Power read
            // move1Name for both attack slots.
            if (move == MOVE_HELPING_HAND && TcgChallenges_GetCardPowerName(info) != NULL && TcgChallenges_GetCardPowerName(info)[0] != EOS)
                StringCopy(name, TcgChallenges_GetCardPowerName(info));
            else
            {
                u8 nameSlot = TcgPlayer_GetCardMoveSlot(info, move);
                const u8 *explicitName = NULL;

                if (nameSlot != 0xFF)
                {
                    if (TcgChallenges_GetCardPowerId(info) != 0)
                        nameSlot--;
                    explicitName = TcgChallenges_GetAttackName(info, nameSlot);
                }
                if (explicitName != NULL && explicitName[0] != EOS)
                    StringCopy(name, explicitName);
                else
                    StringCopy(name, GetMoveName(move));
            }
        }
        else
        {
            StringCopy(name, GetMoveName(move));
        }

        if (bench)
        {
            // Bench Pokémon cannot use their normal attacks or Retreat. Only
            // a manually activatable Power in slot 0 stays selectable.
            if (i == 0 && info != NULL && TcgChallenges_GetCardPowerId(info) != 0)
                gray = !TcgPlayer_PowerUsableAtSlot(benchSlot);
            else if (move != MOVE_NONE)
                gray = TRUE;
        }
        else if (move == MOVE_RETREAT)
        {
            gray = !TcgPlayer_RetreatUsable(battler);
        }
        else if (!puppetMaster && move == MOVE_HELPING_HAND && info != NULL && TcgChallenges_GetCardPowerId(info) != 0)
        {
            gray = !TcgPlayer_PowerUsableAtSlot(0);
        }
        else if (move != MOVE_NONE && move != MOVE_HELPING_HAND)
        {
            gray = !TcgPlayer_AttackUsable(battler, move, info, costEnergySlot);
        }

        if (isAbility)
            prefix = gray ? TCG_TEXT_ABILITY_DISABLED_PREFIX : TCG_TEXT_ABILITY_PREFIX;
        else if (gray)
            prefix = TCG_TEXT_DISABLED_PREFIX;

        if (prefix != NULL)
        {
            u8 raw[64];
            u8 *ptr;

            StringCopy(raw, name);
            ptr = StringCopy(gDisplayedStringBattle, prefix);
            StringCopy(ptr, raw);
        }
        else
        {
            StringCopy(gDisplayedStringBattle, name);
        }

        // Prints on windows B_WIN_MOVE_NAME_1, B_WIN_MOVE_NAME_2, B_WIN_MOVE_NAME_3, B_WIN_MOVE_NAME_4
        BattlePutTextOnWindow(gDisplayedStringBattle, i + B_WIN_MOVE_NAME_1);
        if (move != MOVE_NONE)
            gNumberOfMovesToChoose++;
    }
}

static void TcgMoveSelectionDisplayPpString(enum BattlerId battler)
{
    // VS. palette battle window colors on the dedicated energy icon bank:
    // index 3 is white (window fill), 13 dark gray foreground, 15 light gray shadow.
    static const u8 sCostTextColors[3] = {3, 13, 15};
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    bool8 bench = (sTcgBenchMoveSlot < PARTY_SIZE);
    u8 slot = gMoveSelectionCursor[battler];
    u8 costEnergySlot = 0;
    bool8 puppetMaster = FALSE;
    const struct TcgCardInfo *info = bench
        ? GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][sTcgBenchMoveSlot]))
        : TcgPlayer_GetMoveInfo(&costEnergySlot, &puppetMaster);
    enum Move move = bench ? TcgBenchMoveAt(info, slot) : moveInfo->moves[slot];
    const struct TcgAttackCost *cost = NULL;
    struct TcgAttackCost retreatCost = {0};
    struct TcgEnergyCostLayout layout;
    const u8 *fallback = sText_Dash;
    bool8 showAbility = FALSE;
    u32 windowWidth;

    (void)puppetMaster;
    (void)costEnergySlot;

    if (move == MOVE_NONE)
    {
        fallback = sText_Dash;
    }
    else if (move == MOVE_RETREAT)
    {
        u8 rc = GetTcgPlayerRetreatCost();

        if (rc > 0)
        {
            retreatCost.energyCount[ENERGY_COLORLESS] = rc;
            cost = &retreatCost;
        }
        else
        {
            fallback = sText_Free;
        }
    }
    else if (move == MOVE_HELPING_HAND && info != NULL && TcgChallenges_GetCardPowerId(info) != 0)
    {
        showAbility = TRUE;
    }
    else if (info != NULL)
    {
        u8 moveSlot = TcgPlayer_GetCardMoveSlot(info, move);
        if (moveSlot != 0xFF)
        {
            if (TcgChallenges_GetCardPowerId(info) != 0)
                moveSlot--;
            cost = TcgChallenges_GetAttackCost(info, moveSlot);
        }
        fallback = sText_Free;
    }
    else
    {
        fallback = sText_Free;
    }

    // Battle animations (for example a Trainer card using B_ANIM_HELD_ITEM_EFFECT)
    // can repurpose BG palette 8 for the battler-on-BG layer, so always refresh
    // the energy icon palette before redrawing the cost window.
    TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);
    FillWindowPixelBuffer(B_WIN_PP, PIXEL_FILL(3));
    windowWidth = WindowWidthPx(B_WIN_PP);
    if (showAbility)
        TcgAbilityIcon_DrawToWindow(B_WIN_PP, 0, 3);
    else if (cost != NULL && TcgEnergyCost_BuildLayout(cost, FONT_NARROW, windowWidth, &layout))
        TcgEnergyCost_DrawToWindow(B_WIN_PP, &layout, 0, 1, sCostTextColors);
    else
        AddTextPrinterParameterized4(B_WIN_PP, FONT_NARROW, 0, 1, 0, 0,
                                     sCostTextColors, TEXT_SKIP_DRAW, fallback);
    PutWindowTilemap(B_WIN_PP);
    CopyWindowToVram(B_WIN_PP, COPYWIN_FULL);
}

static void TcgMoveSelectionDisplayPpNumber(enum BattlerId battler)
{
    MoveSelectionDisplayPpString(battler);
    // B_WIN_PP_REMAINING is disabled (0x0) for TCG; the damage/effectiveness
    // line lives in B_WIN_MOVE_TYPE. Do not issue a no-op full tilemap copy
    // on a disabled window that shares its base block with B_WIN_MOVE_TYPE.
}

static void TcgMoveSelectionDisplayMoveType(enum BattlerId battler)
{
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    bool8 bench = (sTcgBenchMoveSlot < PARTY_SIZE);
    u8 slot = gMoveSelectionCursor[battler];
    u8 costEnergySlot = 0;
    bool8 puppetMaster = FALSE;
    const struct TcgCardInfo *info = bench
        ? GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][sTcgBenchMoveSlot]))
        : TcgPlayer_GetMoveInfo(&costEnergySlot, &puppetMaster);
    enum Move move = bench ? TcgBenchMoveAt(info, slot) : moveInfo->moves[slot];
    u32 dmg = 0;

    (void)puppetMaster;
    (void)costEnergySlot;

    if (info != NULL && move != MOVE_RETREAT && move != MOVE_NONE)
    {
        u8 moveSlot = TcgPlayer_GetCardMoveSlot(info, move);
        if (moveSlot != 0xFF)
        {
            if (TcgChallenges_GetCardPowerId(info) != 0)
                moveSlot--;
            dmg = TcgChallenges_GetAttackDamage(info, moveSlot);
        }
    }

    if (dmg > 0)
    {
        u8 *ptr = StringCopy(gDisplayedStringBattle, TCG_TEXT_DAMAGE_PREFIX);
        ptr = ConvertIntToDecimalStringN(ptr, dmg, STR_CONV_MODE_LEFT_ALIGN, 3);
        if (B_SHOW_EFFECTIVENESS && !bench
         && gTcgBattleState.opponentActiveRevealed)
        {
            const u8 *icon = GetMoveEffectivenessIcon(CheckTargetTypeEffectiveness(battler));

            if (icon[0] != EOS)
            {
                *ptr++ = CHAR_SPACE;
                StringCopy(ptr, icon);
            }
            else
            {
                *ptr = EOS;
            }
        }
        else
        {
            *ptr = EOS;
        }
    }
    else
    {
        u8 *ptr = StringCopy(gDisplayedStringBattle, TCG_TEXT_DAMAGE_PREFIX);
        StringCopy(ptr, sText_TwoDashes);
    }

    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_MOVE_TYPE);
}

static void TcgMoveSelectionDisplayMoveDescription(enum BattlerId battler)
{
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct*)(&gBattleResources->bufferA[battler][4]);
    bool8 bench = (sTcgBenchMoveSlot < PARTY_SIZE);
    u8 slot = gMoveSelectionCursor[battler];
    u8 costEnergySlot = 0;
    bool8 puppetMaster = FALSE;
    const struct TcgCardInfo *info = bench
        ? GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][sTcgBenchMoveSlot]))
        : TcgPlayer_GetMoveInfo(&costEnergySlot, &puppetMaster);
    enum Move move = bench ? TcgBenchMoveAt(info, slot) : moveInfo->moves[slot];
    const u8 *desc = GetMoveDescription(move);
    u8 descBuf[TCG_CARD_DESC_BUFFER_SIZE];
    u8 *descEnd;

    (void)costEnergySlot;
    (void)puppetMaster;

    if (move == MOVE_RETREAT)
    {
        desc = TCG_TEXT_RETREAT_DESCRIPTION;
    }
    else if (info != NULL && move != MOVE_NONE)
    {
        bool8 hasPower = (TcgChallenges_GetCardPowerId(info) != 0);
        u8 move1Slot = hasPower ? 1 : 0;
        u8 move2Slot = hasPower ? 2 : 1;

        // Map the selected move ID back to the card's effective catalog slot.
        // Select can reorder the visible list, so the displayed slot number is
        // not authoritative for descriptions either.
        (void)move1Slot;
        (void)move2Slot;
        if (move == MOVE_HELPING_HAND && hasPower)
        {
            if (TcgChallenges_GetCardPowerDescription(info) != NULL && TcgChallenges_GetCardPowerDescription(info)[0] != EOS)
                desc = TcgChallenges_GetCardPowerDescription(info);
        }
        else
        {
            u8 moveSlot = TcgPlayer_GetCardMoveSlot(info, move);
            if (moveSlot != 0xFF)
            {
                if (hasPower)
                    moveSlot--;
                const u8 *attackDesc = TcgChallenges_GetAttackDescription(info, moveSlot);
                if (attackDesc != NULL && attackDesc[0] != EOS)
                    desc = attackDesc;
            }
        }
    }

    if (gCategoryIconSpriteId != 0xFF)
    {
        if (gCategoryIconSpriteId < MAX_SPRITES && gSprites[gCategoryIconSpriteId].inUse)
            DestroySprite(&gSprites[gCategoryIconSpriteId]);
        gCategoryIconSpriteId = 0xFF;
    }

    LoadMessageBoxAndBorderGfx();
    DrawStdWindowFrame(B_WIN_MOVE_DESCRIPTION, FALSE);
    TcgFormatCardText(desc, descBuf, sizeof(descBuf),
        FONT_NARROW, WindowWidthPx(B_WIN_MOVE_DESCRIPTION));
    descEnd = StringCopy(gDisplayedStringBattle, descBuf);
    WrapFontIdToFit(gDisplayedStringBattle, descEnd, FONT_NORMAL, WindowWidthPx(B_WIN_MOVE_DESCRIPTION));
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_MOVE_DESCRIPTION);
    CopyWindowToVram(B_WIN_MOVE_DESCRIPTION, COPYWIN_FULL);
}

static void HandleInputChooseAction(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgHandleInputChooseAction(battler);
    else
        VanillaHandleInputChooseAction(battler);
}

void HandleInputChooseMove(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgHandleInputChooseMove(battler);
    else
        VanillaHandleInputChooseMove(battler);
}

static void PlayerHandleChooseAction(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgPlayerHandleChooseAction(battler);
    else
        VanillaPlayerHandleChooseAction(battler);
}

static void MoveSelectionDisplayMoveNames(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgMoveSelectionDisplayMoveNames(battler);
    else
        VanillaMoveSelectionDisplayMoveNames(battler);
}

static void MoveSelectionDisplayPpString(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgMoveSelectionDisplayPpString(battler);
    else
        VanillaMoveSelectionDisplayPpString(battler);
}

static void MoveSelectionDisplayPpNumber(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgMoveSelectionDisplayPpNumber(battler);
    else
        VanillaMoveSelectionDisplayPpNumber(battler);
}

static void MoveSelectionDisplayMoveType(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgMoveSelectionDisplayMoveType(battler);
    else
        VanillaMoveSelectionDisplayMoveType(battler);
}

static void MoveSelectionDisplayMoveDescription(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgMoveSelectionDisplayMoveDescription(battler);
    else
        VanillaMoveSelectionDisplayMoveDescription(battler);
}

static void VanillaHandleInputChooseAction(enum BattlerId battler)
{
    enum Item itemId = gBattleResources->bufferA[battler][2] | (gBattleResources->bufferA[battler][3] << 8);

    DoBounceEffect(battler, BOUNCE_HEALTHBOX, 7, 1);
    DoBounceEffect(battler, BOUNCE_MON, 7, 1);

    if (JOY_REPEAT(DPAD_ANY) && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A)
        gPlayerDpadHoldFrames++;
    else
        gPlayerDpadHoldFrames = 0;

    if (B_LAST_USED_BALL == TRUE && B_LAST_USED_BALL_CYCLE == TRUE
    && !(B_LAST_USED_BALL_BUTTON == L_BUTTON && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A))
    {
        if (!gLastUsedBallMenuPresent)
        {
            gBattleStruct->ackBallUseBtn = FALSE;
        }
        else if (JOY_NEW(B_LAST_USED_BALL_BUTTON))
        {
            gBattleStruct->ackBallUseBtn = TRUE;
            gBattleStruct->ballSwapped = FALSE;
            ArrowsChangeColorLastBallCycle(TRUE);
        }

        if (gBattleStruct->ackBallUseBtn)
        {
            if (JOY_HELD(B_LAST_USED_BALL_BUTTON) && (JOY_NEW(DPAD_DOWN) || JOY_NEW(DPAD_RIGHT)))
            {
                bool32 sameBall = FALSE;
                u32 nextBall = GetNextBall(gBallToDisplay);
                gBattleStruct->ballSwapped = TRUE;
                if (gBallToDisplay == nextBall)
                    sameBall = TRUE;
                else
                    gBallToDisplay = nextBall;
                SwapBallToDisplay(sameBall);
                PlaySECursorMove(SE_SELECT);
            }
            else if (JOY_HELD(B_LAST_USED_BALL_BUTTON) && (JOY_NEW(DPAD_UP) || JOY_NEW(DPAD_LEFT)))
            {
                bool32 sameBall = FALSE;
                u32 prevBall = GetPrevBall(gBallToDisplay);
                gBattleStruct->ballSwapped = TRUE;
                if (gBallToDisplay == prevBall)
                    sameBall = TRUE;
                else
                    gBallToDisplay = prevBall;
                SwapBallToDisplay(sameBall);
                PlaySECursorMove(SE_SELECT);
            }
            else if (JOY_NEW(B_BUTTON) || (!JOY_HELD(B_LAST_USED_BALL_BUTTON) && gBattleStruct->ballSwapped))
            {
                gBattleStruct->ackBallUseBtn = FALSE;
                gBattleStruct->ballSwapped = FALSE;
                ArrowsChangeColorLastBallCycle(FALSE);
            }
            else if (!JOY_HELD(B_LAST_USED_BALL_BUTTON) && CanThrowLastUsedBall())
            {
                gBattleStruct->ackBallUseBtn = FALSE;
                PlaySE(SE_SELECT);
                ArrowsChangeColorLastBallCycle(FALSE);
                TryHideLastUsedBall();
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_THROW_BALL, 0);
                BtlController_Complete(battler);
            }
            return;
        }
    }

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        TryHideLastUsedBall();

        switch (gActionSelectionCursor[battler])
        {
        case 0: // Top left
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_MOVE, 0);
            break;
        case 1: // Top right
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_ITEM, 0);
            break;
        case 2: // Bottom left
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_SWITCH, 0);
            break;
        case 3: // Bottom right
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_RUN, 0);
            break;
        }
        BtlController_Complete(battler);
    }
    else if (JOY_NEW(DPAD_LEFT))
    {
        if (gActionSelectionCursor[battler] & 1) // if is B_ACTION_USE_ITEM or B_ACTION_RUN
        {
            PlaySECursorMove(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
            gActionSelectionCursor[battler] ^= 1;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
        }
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if (!(gActionSelectionCursor[battler] & 1)) // if is B_ACTION_USE_MOVE or B_ACTION_SWITCH
        {
            PlaySECursorMove(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
            gActionSelectionCursor[battler] ^= 1;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
        }
    }
    else if (JOY_NEW(DPAD_UP))
    {
        if (gActionSelectionCursor[battler] & 2) // if is B_ACTION_SWITCH or B_ACTION_RUN
        {
            PlaySECursorMove(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
            gActionSelectionCursor[battler] ^= 2;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
        }
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        if (!(gActionSelectionCursor[battler] & 2)) // if is B_ACTION_USE_MOVE or B_ACTION_USE_ITEM
        {
            PlaySECursorMove(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
            gActionSelectionCursor[battler] ^= 2;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
        }
    }
    else if (JOY_NEW(B_BUTTON) || gPlayerDpadHoldFrames > 59)
    {
        if (IsDoubleBattle()
         && GetBattlerPosition(battler) == B_POSITION_PLAYER_RIGHT
         && !(gAbsentBattlerFlags & (1u << GetBattlerAtPosition(B_POSITION_PLAYER_LEFT)))
         && !(gBattleTypeFlags & BATTLE_TYPE_MULTI))
        {
            // Return item to bag if partner had selected one (if consumable).
            if (gBattleResources->bufferA[battler][1] == B_ACTION_USE_ITEM && GetItemConsumability(itemId))
            {
                AddBagItem(itemId, 1);
            }
            PlaySE(SE_SELECT);
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_CANCEL_PARTNER, 0);
            BtlController_Complete(battler);
        }
        else if (B_QUICK_MOVE_CURSOR_TO_RUN || gSaveblock3.challengeSettings.runType == 2)
        {
            if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
            {
                PlaySE(SE_SELECT);
                ActionSelectionDestroyCursorAt(gActionSelectionCursor[battler]);
                gActionSelectionCursor[battler] = 3;
                ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
            }
        }
    }
    else if (JOY_NEW(START_BUTTON))
    {
        SwapHpBarsWithHpText();
    }
    else if (DEBUG_BATTLE_MENU == TRUE && JOY_NEW(SELECT_BUTTON))
    {
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_DEBUG, 0);
        BtlController_Complete(battler);
    }
    else if (B_LAST_USED_BALL == TRUE && B_LAST_USED_BALL_CYCLE == FALSE
             && JOY_NEW(B_LAST_USED_BALL_BUTTON) && CanThrowLastUsedBall())
    {
        PlaySE(SE_SELECT);
        TryHideLastUsedBall();
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_THROW_BALL, 0);
        BtlController_Complete(battler);
    }
}

void HandleInputChooseTarget(enum BattlerId battler)
{
    enum BattlerId i;
    static const enum BattlerPosition identities[MAX_BATTLERS_COUNT] =
    {
        B_POSITION_PLAYER_LEFT,
        B_POSITION_PLAYER_RIGHT,
        B_POSITION_OPPONENT_RIGHT,
        B_POSITION_OPPONENT_LEFT,
    };
    enum Move move = GetMonData(GetBattlerMon(battler), MON_DATA_MOVE1 + gMoveSelectionCursor[battler]);
    enum MoveTarget moveTarget = GetBattlerMoveTargetType(battler, move);

    DoBounceEffect(gMultiUsePlayerCursor, BOUNCE_HEALTHBOX, 15, 1);
    for (i = 0; i < gBattlersCount; i++)
    {
        if (i != gMultiUsePlayerCursor)
            EndBounceEffect(i, BOUNCE_HEALTHBOX);
    }

    if (JOY_HELD(DPAD_ANY) && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A)
        gPlayerDpadHoldFrames++;
    else
        gPlayerDpadHoldFrames = 0;

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        gSprites[gBattlerSpriteIds[gMultiUsePlayerCursor]].callback = SpriteCB_HideAsMoveTarget;
        if (gBattleStruct->gimmick.playerSelect)
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | RET_GIMMICK | (gMultiUsePlayerCursor << 8));
        else
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | (gMultiUsePlayerCursor << 8));
        EndBounceEffect(gMultiUsePlayerCursor, BOUNCE_HEALTHBOX);
        TryHideLastUsedBall();
        HideGimmickTriggerSprite();
        BtlController_Complete(battler);
    }
    else if (JOY_NEW(B_BUTTON) || gPlayerDpadHoldFrames > 59)
    {
        PlaySE(SE_SELECT);
        gSprites[gBattlerSpriteIds[gMultiUsePlayerCursor]].callback = SpriteCB_HideAsMoveTarget;
        gBattlerControllerFuncs[battler] = HandleInputChooseMove;
        if (gBattleStruct->gimmick.playerSelect == 1 && gBattleStruct->gimmick.usableGimmick[battler] == GIMMICK_Z_MOVE)
        {
            gBattleStruct->gimmick.playerSelect = 0;
            gBattleStruct->zmove.viewing = TRUE;
            ReloadMoveNames(battler);
        }
        TryToAddMoveInfoWindow();
        DoBounceEffect(battler, BOUNCE_HEALTHBOX, 7, 1);
        DoBounceEffect(battler, BOUNCE_MON, 7, 1);
        EndBounceEffect(gMultiUsePlayerCursor, BOUNCE_HEALTHBOX);
    }
    else if (JOY_NEW(DPAD_LEFT | DPAD_UP))
    {
        PlaySECursorMove(SE_SELECT);
        gSprites[gBattlerSpriteIds[gMultiUsePlayerCursor]].callback = SpriteCB_HideAsMoveTarget;

        if (moveTarget == TARGET_USER_OR_ALLY)
        {
            gMultiUsePlayerCursor ^= BIT_FLANK;
        }
        else
        {
            bool32 validTarget = FALSE;
            do
            {
                enum BattlerPosition currSelIdentity = GetBattlerPosition(gMultiUsePlayerCursor);

                for (i = 0; i < MAX_BATTLERS_COUNT; i++)
                {
                    if (currSelIdentity == identities[i])
                        break;
                }
                do
                {
                    if (i == 0)
                        i = MAX_BATTLERS_COUNT - 1;
                    else
                        i--;
                    gMultiUsePlayerCursor = GetBattlerAtPosition(identities[i]);
                } while (gMultiUsePlayerCursor >= gBattlersCount);

                switch (GetBattlerPosition(gMultiUsePlayerCursor))
                {
                case B_POSITION_PLAYER_LEFT:
                case B_POSITION_PLAYER_RIGHT:
                    if (battler != gMultiUsePlayerCursor)
                        validTarget = TRUE;
                    break;
                case B_POSITION_OPPONENT_LEFT:
                case B_POSITION_OPPONENT_RIGHT:
                    validTarget = TRUE;
                    break;
                default:
                    break;
                }

                if (gAbsentBattlerFlags & (1u << gMultiUsePlayerCursor)
                 || !CanTargetBattler(battler, gMultiUsePlayerCursor, move)
                 || (moveTarget == TARGET_OPPONENT && IsOnPlayerSide(gMultiUsePlayerCursor)))
                    validTarget = FALSE;
                
                if (B_SHOW_EFFECTIVENESS && validTarget)
                    MoveSelectionDisplayMoveEffectiveness(CheckTypeEffectiveness(battler, gMultiUsePlayerCursor), battler);

            } while (!validTarget);
        }
        gSprites[gBattlerSpriteIds[gMultiUsePlayerCursor]].callback = SpriteCB_ShowAsMoveTarget;
    }
    else if (JOY_NEW(DPAD_RIGHT | DPAD_DOWN))
    {
        PlaySECursorMove(SE_SELECT);
        gSprites[gBattlerSpriteIds[gMultiUsePlayerCursor]].callback = SpriteCB_HideAsMoveTarget;

        if (moveTarget == TARGET_USER_OR_ALLY)
        {
            gMultiUsePlayerCursor ^= BIT_FLANK;
        }
        else
        {
            do
            {
                enum BattlerPosition currSelIdentity = GetBattlerPosition(gMultiUsePlayerCursor);

                for (i = 0; i < MAX_BATTLERS_COUNT; i++)
                {
                    if (currSelIdentity == identities[i])
                        break;
                }
                do
                {
                    if (++i > 3)
                        i = 0;
                    gMultiUsePlayerCursor = GetBattlerAtPosition(identities[i]);
                } while (gMultiUsePlayerCursor == gBattlersCount);

                i = 0;
                switch (GetBattlerPosition(gMultiUsePlayerCursor))
                {
                case B_POSITION_PLAYER_LEFT:
                case B_POSITION_PLAYER_RIGHT:
                    if (battler != gMultiUsePlayerCursor)
                        i++;
                    break;
                case B_POSITION_OPPONENT_LEFT:
                case B_POSITION_OPPONENT_RIGHT:
                    i++;
                    break;
                default:
                    break;
                }
                if (B_SHOW_EFFECTIVENESS)
                    MoveSelectionDisplayMoveEffectiveness(CheckTypeEffectiveness(battler, gMultiUsePlayerCursor), battler);

                if (gAbsentBattlerFlags & (1u << gMultiUsePlayerCursor)
                 || !CanTargetBattler(battler, gMultiUsePlayerCursor, move)
                 || (moveTarget == TARGET_OPPONENT && IsOnPlayerSide(gMultiUsePlayerCursor)))
                    i = 0;
            } while (i == 0);
        }

        gSprites[gBattlerSpriteIds[gMultiUsePlayerCursor]].callback = SpriteCB_ShowAsMoveTarget;
    }
}

static void HideAllTargets(void)
{
    for (enum BattlerId i = 0; i < MAX_BATTLERS_COUNT; i++)
    {
        if (ShouldHideBattler(i))
        {
            gSprites[gBattlerSpriteIds[i]].callback = SpriteCB_HideAsMoveTarget;
            EndBounceEffect(i, BOUNCE_HEALTHBOX);
        }
    }
}

void HandleInputShowEntireFieldTargets(enum BattlerId battler)
{
    if (JOY_HELD(DPAD_ANY) && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A)
        gPlayerDpadHoldFrames++;
    else
        gPlayerDpadHoldFrames = 0;

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        HideAllTargets();
        if (gBattleStruct->gimmick.playerSelect)
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | RET_GIMMICK | (gMultiUsePlayerCursor << 8));
        else
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | (gMultiUsePlayerCursor << 8));
        HideGimmickTriggerSprite();
        BtlController_Complete(battler);
    }
    else if (JOY_NEW(B_BUTTON) || gPlayerDpadHoldFrames > 59)
    {
        PlaySE(SE_SELECT);
        HideAllTargets();
        gBattlerControllerFuncs[battler] = HandleInputChooseMove;
        DoBounceEffect(battler, BOUNCE_HEALTHBOX, 7, 1);
        DoBounceEffect(battler, BOUNCE_MON, 7, 1);
    }
}

void HandleInputShowTargets(enum BattlerId battler)
{
    if (JOY_HELD(DPAD_ANY) && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A)
        gPlayerDpadHoldFrames++;
    else
        gPlayerDpadHoldFrames = 0;

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        HideAllTargets();
        if (gBattleStruct->gimmick.playerSelect)
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | RET_GIMMICK | (gMultiUsePlayerCursor << 8));
        else
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | (gMultiUsePlayerCursor << 8));
        HideGimmickTriggerSprite();
        TryHideLastUsedBall();
        BtlController_Complete(battler);
    }
    else if (JOY_NEW(B_BUTTON) || gPlayerDpadHoldFrames > 59)
    {
        PlaySE(SE_SELECT);
        HideAllTargets();
        gBattlerControllerFuncs[battler] = HandleInputChooseMove;
        DoBounceEffect(battler, BOUNCE_HEALTHBOX, 7, 1);
        DoBounceEffect(battler, BOUNCE_MON, 7, 1);
    }
}

static void TryShowAsTarget(enum BattlerId battler)
{
    if (IsBattlerAlive(battler))
    {
        DoBounceEffect(battler, BOUNCE_HEALTHBOX, 15, 1);
        gSprites[gBattlerSpriteIds[battler]].callback = SpriteCB_ShowAsMoveTarget;
    }
}

static bool32 CanSelectBattler(enum MoveTarget target)
{
    switch (target)
    {
    case TARGET_RANDOM:
    case TARGET_BOTH:
    case TARGET_DEPENDS:
    case TARGET_FOES_AND_ALLY:
    case TARGET_OPPONENTS_FIELD:
    case TARGET_USER:
    case TARGET_ALLY:
    case TARGET_USER_OR_ALLY:
    case TARGET_USER_AND_ALLY:
        return TRUE;
    default:
        break;
    }

    return FALSE;
}

static void VanillaHandleInputChooseMove(enum BattlerId battler)
{
    u32 canSelectTarget = 0;
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);

    if (JOY_HELD(DPAD_ANY) && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A)
        gPlayerDpadHoldFrames++;
    else
        gPlayerDpadHoldFrames = 0;

    if (JOY_NEW(A_BUTTON) && !gBattleStruct->descriptionSubmenu)
    {
        TryToHideMoveInfoWindow();
        PlaySE(SE_SELECT);

        enum MoveTarget moveTarget = GetBattlerMoveTargetType(battler, moveInfo->moves[gMoveSelectionCursor[battler]]);
        bool32 isUserOrAlly = moveTarget == TARGET_USER || moveTarget == TARGET_USER_OR_ALLY || moveTarget == TARGET_USER_AND_ALLY;

        if (gBattleStruct->zmove.viewing)
        {
            gBattleStruct->zmove.viewing = FALSE;
            if (GetMoveCategory(moveInfo->moves[gMoveSelectionCursor[battler]]) != DAMAGE_CATEGORY_STATUS)
                moveTarget = TARGET_SELECTED;  //damaging z moves always have selected target
        }

        // Status moves turn into Max Guard when Dynamaxed, targets user.
        if (GetActiveGimmick(battler) == GIMMICK_DYNAMAX || IsGimmickSelected(battler, GIMMICK_DYNAMAX))
            moveTarget = GetMoveTarget(GetMaxMove(battler, moveInfo->moves[gMoveSelectionCursor[battler]]));

        if (isUserOrAlly)
            gMultiUsePlayerCursor = battler;
        else if (moveTarget == TARGET_ALLY)
            gMultiUsePlayerCursor = BATTLE_PARTNER(battler);
        else
            gMultiUsePlayerCursor = GetOpposingSideBattler(battler);

        if (gBattleResources->bufferA[battler][1]) // a double battle
        {
            if (!CanSelectBattler(moveTarget))
                canSelectTarget = 1; // either selected or user
            if (moveTarget == TARGET_USER_OR_ALLY && IsBattlerAlive(BATTLE_PARTNER(battler)))
                canSelectTarget = 1;

            if (moveInfo->currentPp[gMoveSelectionCursor[battler]] == 0)
            {
                canSelectTarget = 0;
            }
            else if (isUserOrAlly && CountAliveMonsInBattle(BATTLE_ALIVE_EXCEPT_BATTLER, battler) <= 1)
            {
                gMultiUsePlayerCursor = GetDefaultMoveTarget(battler);
                canSelectTarget = 0;
            }

            if (B_SHOW_TARGETS == TRUE)
            {
                // Show all available targets for multi-target moves
                if (moveTarget == TARGET_ALL_BATTLERS || moveTarget == TARGET_FIELD)
                {
                    for (enum BattlerId i = 0; i < gBattlersCount; i++)
                        TryShowAsTarget(i);

                    canSelectTarget = 3;
                }
                else if (IsSpreadMove(moveTarget) || moveTarget == TARGET_OPPONENTS_FIELD || moveTarget == TARGET_USER_AND_ALLY)
                {
                    TryShowAsTarget(gMultiUsePlayerCursor);
                    TryShowAsTarget(BATTLE_PARTNER(gMultiUsePlayerCursor));
                    if (moveTarget == TARGET_FOES_AND_ALLY)
                        TryShowAsTarget(BATTLE_PARTNER(battler));
                    canSelectTarget = 2;
                }
            }
        }

        switch (canSelectTarget)
        {
        case 0:
        default:
            if (gBattleStruct->gimmick.playerSelect)
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | RET_GIMMICK | (gMultiUsePlayerCursor << 8));
            else
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, gMoveSelectionCursor[battler] | (gMultiUsePlayerCursor << 8));
            HideGimmickTriggerSprite();
            TryHideLastUsedBall();
            BtlController_Complete(battler);
            break;
        case 1:
            gBattlerControllerFuncs[battler] = HandleInputChooseTarget;

            if (moveTarget == TARGET_USER || moveTarget == TARGET_USER_OR_ALLY)
                gMultiUsePlayerCursor = battler;
            else if (gAbsentBattlerFlags & (1u << GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT)))
                gMultiUsePlayerCursor = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
            else
                gMultiUsePlayerCursor = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
            if (B_SHOW_EFFECTIVENESS)
                MoveSelectionDisplayMoveEffectiveness(CheckTypeEffectiveness(battler, gMultiUsePlayerCursor), battler);

            gSprites[gBattlerSpriteIds[gMultiUsePlayerCursor]].callback = SpriteCB_ShowAsMoveTarget;
            break;
        case 2:
            gBattlerControllerFuncs[battler] = HandleInputShowTargets;
            break;
        case 3: // Entire field
            gBattlerControllerFuncs[battler] = HandleInputShowEntireFieldTargets;
            break;
        }
    }
    else if ((JOY_NEW(B_BUTTON) || gPlayerDpadHoldFrames > 59)  && !gBattleStruct->descriptionSubmenu)
    {
        PlaySE(SE_SELECT);
        gBattleStruct->gimmick.playerSelect = FALSE;
        if (gBattleStruct->zmove.viewing)
        {
            ReloadMoveNames(battler);
            ChangeGimmickTriggerSprite(gBattleStruct->gimmick.triggerSpriteId, gBattleStruct->gimmick.playerSelect);
        }
        else
        {
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, 0xFFFF);
            HideGimmickTriggerSprite();
            BtlController_Complete(battler);
            TryToHideMoveInfoWindow();
        }
    }
    else if (JOY_NEW(DPAD_LEFT) && !gBattleStruct->zmove.viewing)
    {
        if (gMoveSelectionCursor[battler] & 1)
        {
            MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
            gMoveSelectionCursor[battler] ^= 1;
            PlaySECursorMove(SE_SELECT);
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
            if (B_SHOW_EFFECTIVENESS)
                MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
            TryMoveSelectionDisplayMoveDescription(battler);
            TryChangeZTrigger(battler, gMoveSelectionCursor[battler]);
        }
    }
    else if (JOY_NEW(DPAD_RIGHT) && !gBattleStruct->zmove.viewing)
    {
        if (!(gMoveSelectionCursor[battler] & 1)
         && (gMoveSelectionCursor[battler] ^ 1) < gNumberOfMovesToChoose)
        {
            MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
            gMoveSelectionCursor[battler] ^= 1;
            PlaySECursorMove(SE_SELECT);
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
            if (B_SHOW_EFFECTIVENESS)
                MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
            TryMoveSelectionDisplayMoveDescription(battler);
            TryChangeZTrigger(battler, gMoveSelectionCursor[battler]);
        }
    }
    else if (JOY_NEW(DPAD_UP) && !gBattleStruct->zmove.viewing)
    {
        if (gMoveSelectionCursor[battler] & 2)
        {
            MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
            gMoveSelectionCursor[battler] ^= 2;
            PlaySECursorMove(SE_SELECT);
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
            if (B_SHOW_EFFECTIVENESS)
                MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
            TryMoveSelectionDisplayMoveDescription(battler);
            TryChangeZTrigger(battler, gMoveSelectionCursor[battler]);
        }
    }
    else if (JOY_NEW(DPAD_DOWN) && !gBattleStruct->zmove.viewing)
    {
        if (!(gMoveSelectionCursor[battler] & 2)
         && (gMoveSelectionCursor[battler] ^ 2) < gNumberOfMovesToChoose)
        {
            MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
            gMoveSelectionCursor[battler] ^= 2;
            PlaySECursorMove(SE_SELECT);
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
            if (B_SHOW_EFFECTIVENESS)
                MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
            TryMoveSelectionDisplayMoveDescription(battler);
            TryChangeZTrigger(battler, gMoveSelectionCursor[battler]);
        }
    }
    else if (B_MOVE_REARRANGEMENT_IN_BATTLE < GEN_4 && JOY_NEW(SELECT_BUTTON) && !gBattleStruct->zmove.viewing && !gBattleStruct->descriptionSubmenu)
    {
        if (gNumberOfMovesToChoose > 1 && !(gBattleTypeFlags & BATTLE_TYPE_LINK))
        {
            MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 29);

            if (gMoveSelectionCursor[battler] != 0)
                gMultiUsePlayerCursor = 0;
            else
                gMultiUsePlayerCursor = gMoveSelectionCursor[battler] + 1;

            MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 27);
            BattlePutTextOnWindow(gText_BattleSwitchWhich, B_WIN_SWITCH_PROMPT);
            gBattlerControllerFuncs[battler] = HandleMoveSwitching;
        }
    }
    else if (gBattleStruct->descriptionSubmenu)
    {
        if (JOY_NEW(B_MOVE_DESCRIPTION_BUTTON) || JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
        {
            gBattleStruct->descriptionSubmenu = FALSE;
            if (gCategoryIconSpriteId != 0xFF)
            {
                DestroySprite(&gSprites[gCategoryIconSpriteId]);
                gCategoryIconSpriteId = 0xFF;
            }

            FillWindowPixelBuffer(B_WIN_MOVE_DESCRIPTION, PIXEL_FILL(0));
            ClearStdWindowAndFrame(B_WIN_MOVE_DESCRIPTION, FALSE);
            CopyWindowToVram(B_WIN_MOVE_DESCRIPTION, COPYWIN_GFX);
            PlaySE(SE_SELECT);
            if (B_SHOW_EFFECTIVENESS)
                MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
            MoveSelectionDisplayPpNumber(battler);
            MoveSelectionDisplayMoveType(battler);
        }
    }
    else if (JOY_NEW(B_MOVE_DESCRIPTION_BUTTON) &&
        !(B_MOVE_DESCRIPTION_BUTTON == L_BUTTON && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A))
    {
        gBattleStruct->descriptionSubmenu = TRUE;
        TryMoveSelectionDisplayMoveDescription(battler);
    }
    else if (JOY_NEW(START_BUTTON))
    {
        if (gBattleStruct->gimmick.usableGimmick[battler] != GIMMICK_NONE
            && !HasTrainerUsedGimmick(battler, gBattleStruct->gimmick.usableGimmick[battler])
            && !(gBattleStruct->gimmick.usableGimmick[battler] == GIMMICK_Z_MOVE
                 && GetUsableZMove(battler, moveInfo->moves[gMoveSelectionCursor[battler]]) == MOVE_NONE))
        {
            gBattleStruct->gimmick.playerSelect ^= 1;
            ReloadMoveNames(battler);
            ChangeGimmickTriggerSprite(gBattleStruct->gimmick.triggerSpriteId, gBattleStruct->gimmick.playerSelect);
            PlaySE(SE_SELECT);
        }
    }
}

static void ReloadMoveNames(enum BattlerId battler)
{
    if (gBattleStruct->zmove.viable && !gBattleStruct->zmove.viewing)
    {
        struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
        MoveSelectionDisplayZMove(GetUsableZMove(battler, moveInfo->moves[gMoveSelectionCursor[battler]]), battler);
    }
    else
    {
        gBattleStruct->zmove.viewing = FALSE;
        MoveSelectionDestroyCursorAt(battler);
        MoveSelectionDisplayMoveNames(battler);
        MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
        if (B_SHOW_EFFECTIVENESS)
            MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
        MoveSelectionDisplayPpNumber(battler);
        MoveSelectionDisplayMoveType(battler);
    }
}

static u32 UNUSED HandleMoveInputUnused(enum BattlerId battler)
{
    u32 var = 0;

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        var = 1;
    }
    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        gBattle_BG0_X = 0;
        gBattle_BG0_Y = DISPLAY_HEIGHT * 2;
        var = 0xFF;
    }
    if (JOY_NEW(DPAD_LEFT) && gMoveSelectionCursor[battler] & 1)
    {
        MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
        gMoveSelectionCursor[battler] ^= 1;
        PlaySECursorMove(SE_SELECT);
        MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
    }
    if (JOY_NEW(DPAD_RIGHT) && !(gMoveSelectionCursor[battler] & 1)
        && (gMoveSelectionCursor[battler] ^ 1) < gNumberOfMovesToChoose)
    {
        MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
        gMoveSelectionCursor[battler] ^= 1;
        PlaySECursorMove(SE_SELECT);
        MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
    }
    if (JOY_NEW(DPAD_UP) && gMoveSelectionCursor[battler] & 2)
    {
        MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
        gMoveSelectionCursor[battler] ^= 2;
        PlaySECursorMove(SE_SELECT);
        MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
    }
    if (JOY_NEW(DPAD_DOWN) && !(gMoveSelectionCursor[battler] & 2)
        && (gMoveSelectionCursor[battler] ^ 2) < gNumberOfMovesToChoose)
    {
        MoveSelectionDestroyCursorAt(gMoveSelectionCursor[battler]);
        gMoveSelectionCursor[battler] ^= 2;
        PlaySECursorMove(SE_SELECT);
        MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
    }

    return var;
}

void HandleMoveSwitching(enum BattlerId battler)
{
    u8 perMovePPBonuses[MAX_MON_MOVES];
    struct ChooseMoveStruct moveStruct;
    u8 totalPPBonuses;

    if (JOY_NEW(A_BUTTON | SELECT_BUTTON))
    {
        struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
        PlaySE(SE_SELECT);

        if (gMoveSelectionCursor[battler] != gMultiUsePlayerCursor)
        {
            struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
            s32 i;

            // swap moves and pp
            i = moveInfo->moves[gMoveSelectionCursor[battler]];
            moveInfo->moves[gMoveSelectionCursor[battler]] = moveInfo->moves[gMultiUsePlayerCursor];
            moveInfo->moves[gMultiUsePlayerCursor] = i;

            i = moveInfo->currentPp[gMoveSelectionCursor[battler]];
            moveInfo->currentPp[gMoveSelectionCursor[battler]] = moveInfo->currentPp[gMultiUsePlayerCursor];
            moveInfo->currentPp[gMultiUsePlayerCursor] = i;

            i = moveInfo->maxPp[gMoveSelectionCursor[battler]];
            moveInfo->maxPp[gMoveSelectionCursor[battler]] = moveInfo->maxPp[gMultiUsePlayerCursor];
            moveInfo->maxPp[gMultiUsePlayerCursor] = i;

            if (gBattleMons[battler].volatiles.mimickedMoves & (1u << gMoveSelectionCursor[battler]))
            {
                gBattleMons[battler].volatiles.mimickedMoves &= ~(1u << gMoveSelectionCursor[battler]);
                gBattleMons[battler].volatiles.mimickedMoves |= 1u << gMultiUsePlayerCursor;
            }

            MoveSelectionDisplayMoveNames(battler);

            for (i = 0; i < MAX_MON_MOVES; i++)
                perMovePPBonuses[i] = (gBattleMons[battler].ppBonuses & (3 << (i * 2))) >> (i * 2);

            totalPPBonuses = perMovePPBonuses[gMoveSelectionCursor[battler]];
            perMovePPBonuses[gMoveSelectionCursor[battler]] = perMovePPBonuses[gMultiUsePlayerCursor];
            perMovePPBonuses[gMultiUsePlayerCursor] = totalPPBonuses;

            totalPPBonuses = 0;
            for (i = 0; i < MAX_MON_MOVES; i++)
                totalPPBonuses |= perMovePPBonuses[i] << (i * 2);

            gBattleMons[battler].ppBonuses = totalPPBonuses;

            for (i = 0; i < MAX_MON_MOVES; i++)
            {
                gBattleMons[battler].moves[i] = moveInfo->moves[i];
                gBattleMons[battler].pp[i] = moveInfo->currentPp[i];
            }

            if (!(gBattleMons[battler].volatiles.transformed))
            {
                for (i = 0; i < MAX_MON_MOVES; i++)
                {
                    moveStruct.moves[i] = GetMonData(GetBattlerMon(battler), MON_DATA_MOVE1 + i);
                    moveStruct.currentPp[i] = GetMonData(GetBattlerMon(battler), MON_DATA_PP1 + i);
                }

                totalPPBonuses = GetMonData(GetBattlerMon(battler), MON_DATA_PP_BONUSES);
                for (i = 0; i < MAX_MON_MOVES; i++)
                    perMovePPBonuses[i] = (totalPPBonuses & (3 << (i * 2))) >> (i * 2);

                i = moveStruct.moves[gMoveSelectionCursor[battler]];
                moveStruct.moves[gMoveSelectionCursor[battler]] = moveStruct.moves[gMultiUsePlayerCursor];
                moveStruct.moves[gMultiUsePlayerCursor] = i;

                i = moveStruct.currentPp[gMoveSelectionCursor[battler]];
                moveStruct.currentPp[gMoveSelectionCursor[battler]] = moveStruct.currentPp[gMultiUsePlayerCursor];
                moveStruct.currentPp[gMultiUsePlayerCursor] = i;

                totalPPBonuses = perMovePPBonuses[gMoveSelectionCursor[battler]];
                perMovePPBonuses[gMoveSelectionCursor[battler]] = perMovePPBonuses[gMultiUsePlayerCursor];
                perMovePPBonuses[gMultiUsePlayerCursor] = totalPPBonuses;

                totalPPBonuses = 0;
                for (i = 0; i < MAX_MON_MOVES; i++)
                    totalPPBonuses |= perMovePPBonuses[i] << (i * 2);

                for (i = 0; i < MAX_MON_MOVES; i++)
                {
                    SetMonData(GetBattlerMon(battler), MON_DATA_MOVE1 + i, &moveStruct.moves[i]);
                    SetMonData(GetBattlerMon(battler), MON_DATA_PP1 + i, &moveStruct.currentPp[i]);
                }

                SetMonData(GetBattlerMon(battler), MON_DATA_PP_BONUSES, &totalPPBonuses);
            }
        }

        if (gBattleTypeFlags & BATTLE_TYPE_FIRST_BATTLE)
            gBattlerControllerFuncs[battler] = OakOldManHandleInputChooseMove;
        else
            gBattlerControllerFuncs[battler] = HandleInputChooseMove;
        gMoveSelectionCursor[battler] = gMultiUsePlayerCursor;
        MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
        if (B_SHOW_EFFECTIVENESS)
            MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
        else
            MoveSelectionDisplayPpString(battler);
        MoveSelectionDisplayPpNumber(battler);
        MoveSelectionDisplayMoveType(battler);
        AssignUsableZMoves(battler, moveInfo->moves);
    }
    else if (JOY_NEW(B_BUTTON | SELECT_BUTTON))
    {
        PlaySE(SE_SELECT);
        MoveSelectionDestroyCursorAt(gMultiUsePlayerCursor);
        MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);

        if (gBattleTypeFlags & BATTLE_TYPE_FIRST_BATTLE)
            gBattlerControllerFuncs[battler] = OakOldManHandleInputChooseMove;
        else
            gBattlerControllerFuncs[battler] = HandleInputChooseMove;

        if (B_SHOW_EFFECTIVENESS)
            MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
        else
            MoveSelectionDisplayPpString(battler);
        MoveSelectionDisplayPpNumber(battler);
        MoveSelectionDisplayMoveType(battler);
    }
    else if (JOY_NEW(DPAD_LEFT))
    {
        if (gMultiUsePlayerCursor & 1)
        {
            if (gMultiUsePlayerCursor == gMoveSelectionCursor[battler])
                MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 29);
            else
                MoveSelectionDestroyCursorAt(gMultiUsePlayerCursor);

            gMultiUsePlayerCursor ^= 1;
            PlaySE(SE_SELECT);

            if (gMultiUsePlayerCursor == gMoveSelectionCursor[battler])
                MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 0);
            else
                MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 27);
        }
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if (!(gMultiUsePlayerCursor & 1) && (gMultiUsePlayerCursor ^ 1) < gNumberOfMovesToChoose)
        {
            if (gMultiUsePlayerCursor == gMoveSelectionCursor[battler])
                MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 29);
            else
                MoveSelectionDestroyCursorAt(gMultiUsePlayerCursor);

            gMultiUsePlayerCursor ^= 1;
            PlaySE(SE_SELECT);

            if (gMultiUsePlayerCursor == gMoveSelectionCursor[battler])
                MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 0);
            else
                MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 27);
        }
    }
    else if (JOY_NEW(DPAD_UP))
    {
        if (gMultiUsePlayerCursor & 2)
        {
            if (gMultiUsePlayerCursor == gMoveSelectionCursor[battler])
                MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 29);
            else
                MoveSelectionDestroyCursorAt(gMultiUsePlayerCursor);

            gMultiUsePlayerCursor ^= 2;
            PlaySE(SE_SELECT);

            if (gMultiUsePlayerCursor == gMoveSelectionCursor[battler])
                MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 0);
            else
                MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 27);
        }
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        if (!(gMultiUsePlayerCursor & 2) && (gMultiUsePlayerCursor ^ 2) < gNumberOfMovesToChoose)
        {
            if (gMultiUsePlayerCursor == gMoveSelectionCursor[battler])
                MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 29);
            else
                MoveSelectionDestroyCursorAt(gMultiUsePlayerCursor);

            gMultiUsePlayerCursor ^= 2;
            PlaySE(SE_SELECT);

            if (gMultiUsePlayerCursor == gMoveSelectionCursor[battler])
                MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 0);
            else
                MoveSelectionCreateCursorAt(gMultiUsePlayerCursor, 27);
        }
    }
}

static void SetLinkBattleEndCallbacks(enum BattlerId battler)
{
    if (gWirelessCommType == 0)
    {
        if (gReceivedRemoteLinkPlayers == 0)
        {
            m4aSongNumStop(SE_LOW_HEALTH, FlagGet(FLAG_SYS_GBS_ENABLED));
            gMain.inBattle = FALSE;
            gMain.callback1 = gPreBattleCallback1;
            SetMainCallback2(CB2_InitEndLinkBattle);
            if (gBattleOutcome == B_OUTCOME_WON)
                TryPutLinkBattleTvShowOnAir();
            FreeAllWindowBuffers();
        }
    }
    else
    {
        if (IsLinkTaskFinished())
        {
            m4aSongNumStop(SE_LOW_HEALTH, FlagGet(FLAG_SYS_GBS_ENABLED));
            gMain.inBattle = FALSE;
            gMain.callback1 = gPreBattleCallback1;
            SetMainCallback2(CB2_InitEndLinkBattle);
            if (gBattleOutcome == B_OUTCOME_WON)
                TryPutLinkBattleTvShowOnAir();
            FreeAllWindowBuffers();
        }
    }
}

// Despite handling link battles separately, this is only ever used by link battles
void SetBattleEndCallbacks(enum BattlerId battler)
{
    if (!gPaletteFade.active)
    {
        if (gBattleTypeFlags & BATTLE_TYPE_LINK)
        {
            if (IsLinkTaskFinished())
            {
                if (gWirelessCommType == 0)
                    SetCloseLinkCallback();
                else
                    SetLinkStandbyCallback();

                gBattlerControllerFuncs[battler] = SetLinkBattleEndCallbacks;
            }
        }
        else
        {
            m4aSongNumStop(SE_LOW_HEALTH, FlagGet(FLAG_SYS_GBS_ENABLED));
            gMain.inBattle = FALSE;
            gMain.callback1 = gPreBattleCallback1;
            SetMainCallback2(gMain.savedCallback);
        }
    }
}

static void Intro_WaitForShinyAnimAndHealthbox(enum BattlerId battler)
{
    bool8 healthboxAnimDone = FALSE;

    // Check if healthbox has finished sliding in
    if (TwoPlayerIntroMons(battler) && !(gBattleTypeFlags & BATTLE_TYPE_MULTI))
    {
        if (gSprites[gHealthboxSpriteIds[battler]].callback == SpriteCallbackDummy
         && gSprites[gHealthboxSpriteIds[BATTLE_PARTNER(battler)]].callback == SpriteCallbackDummy)
            healthboxAnimDone = TRUE;
    }
    else
    {
        if (gSprites[gHealthboxSpriteIds[battler]].callback == SpriteCallbackDummy)
            healthboxAnimDone = TRUE;
    }

    // If healthbox and shiny anim are done
    if (healthboxAnimDone && gBattleSpritesDataPtr->healthBoxesData[battler].finishedShinyMonAnim
        && gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].finishedShinyMonAnim)
    {
        // Reset shiny anim (even if it didn't occur)
        gBattleSpritesDataPtr->healthBoxesData[battler].triedShinyMonAnim = FALSE;
        gBattleSpritesDataPtr->healthBoxesData[battler].finishedShinyMonAnim = FALSE;
        gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].triedShinyMonAnim = FALSE;
        gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].finishedShinyMonAnim = FALSE;
        FreeShinyStars();

        HandleLowHpMusicChange(GetBattlerMon(battler), battler);

        if (TwoPlayerIntroMons(battler))
            HandleLowHpMusicChange(GetBattlerMon(BATTLE_PARTNER(battler)), BATTLE_PARTNER(battler));

        gBattleSpritesDataPtr->healthBoxesData[battler].introEndDelay = 3;
        gBattlerControllerFuncs[battler] = BtlController_Intro_DelayAndEnd;
    }
}

static void Intro_TryShinyAnimShowHealthbox(enum BattlerId battler)
{
    bool32 bgmRestored = FALSE;
    bool32 battlerAnimsDone = FALSE;

    // Start shiny animation if applicable for 1st Pokémon
    if (!gBattleSpritesDataPtr->healthBoxesData[battler].triedShinyMonAnim
     && !gBattleSpritesDataPtr->healthBoxesData[battler].ballAnimActive)
        TryShinyAnimation(battler, GetBattlerMon(battler));

    // Start shiny animation if applicable for 2nd Pokémon
    if (!gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].triedShinyMonAnim
     && !gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].ballAnimActive)
        TryShinyAnimation(BATTLE_PARTNER(battler), GetBattlerMon(BATTLE_PARTNER(battler)));

    // Show healthbox after ball anim
    if (!gBattleSpritesDataPtr->healthBoxesData[battler].ballAnimActive
     && !gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].ballAnimActive)
    {
        if (!gBattleSpritesDataPtr->healthBoxesData[battler].healthboxSlideInStarted)
        {
            if (TwoPlayerIntroMons(battler) && !(gBattleTypeFlags & BATTLE_TYPE_MULTI))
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

    // Restore bgm after cry has played and healthbox anim is started
    if (!gBattleSpritesDataPtr->healthBoxesData[battler].waitForCry
        && gBattleSpritesDataPtr->healthBoxesData[battler].healthboxSlideInStarted
        && !gBattleSpritesDataPtr->healthBoxesData[BATTLE_PARTNER(battler)].waitForCry
        && !IsCryPlayingOrClearCrySongs())
    {
        if (!gBattleSpritesDataPtr->healthBoxesData[battler].bgmRestored)
        {
            if (gBattleTypeFlags & BATTLE_TYPE_MULTI && gBattleTypeFlags & BATTLE_TYPE_LINK)
                m4aMPlayContinue(&gMPlayInfo_BGM);
            else
                m4aMPlayVolumeControl(&gMPlayInfo_BGM, TRACKS_ALL, 0x100);
        }
        gBattleSpritesDataPtr->healthBoxesData[battler].bgmRestored = TRUE;
        bgmRestored = TRUE;
    }

    // Wait for battler anims
    if (TwoPlayerIntroMons(battler) && !(gBattleTypeFlags & BATTLE_TYPE_MULTI))
    {
        if (gSprites[gBattleControllerData[battler]].callback == SpriteCallbackDummy
            && gSprites[gBattlerSpriteIds[battler]].callback == SpriteCallbackDummy
            && gSprites[gBattleControllerData[BATTLE_PARTNER(battler)]].callback == SpriteCallbackDummy
            && gSprites[gBattlerSpriteIds[BATTLE_PARTNER(battler)]].callback == SpriteCallbackDummy)
        {
            battlerAnimsDone = TRUE;
        }
    }
    else
    {
        if (gSprites[gBattleControllerData[battler]].callback == SpriteCallbackDummy
            && gSprites[gBattlerSpriteIds[battler]].callback == SpriteCallbackDummy)
        {
            battlerAnimsDone = TRUE;
        }
    }

    // Clean up
    if (bgmRestored && battlerAnimsDone)
    {
        if (TwoPlayerIntroMons(battler) && !(gBattleTypeFlags & BATTLE_TYPE_MULTI))
            DestroySprite(&gSprites[gBattleControllerData[BATTLE_PARTNER(battler)]]);
        DestroySprite(&gSprites[gBattleControllerData[battler]]);

        gBattleSpritesDataPtr->animationData->introAnimActive = FALSE;
        gBattleSpritesDataPtr->healthBoxesData[battler].bgmRestored = FALSE;
        gBattleSpritesDataPtr->healthBoxesData[battler].healthboxSlideInStarted = FALSE;

        gBattlerControllerFuncs[battler] = Intro_WaitForShinyAnimAndHealthbox;
    }
}

void Task_PlayerController_RestoreBgmAfterCry(u8 taskId)
{
    if (!IsCryPlayingOrClearCrySongs())
    {
        m4aMPlayVolumeControl(&gMPlayInfo_BGM, TRACKS_ALL, 0x100);
        DestroyTask(taskId);
    }
}

#define tExpTask_monId          data[0]
#define tExpTask_battler        data[2]
#define tExpTask_gainedExp_1    data[3]
#define tExpTask_gainedExp_2    data[4] // Stored as two half-words containing a word.
#define tExpTask_frames         data[10]

static void DynamaxModifyHPLevelUp(struct Pokemon *mon, enum BattlerId battler, u32 oldMaxHP)
{
    ApplyDynamaxHPMultiplier(mon);
    gBattleScripting.levelUpHP = GetMonData(mon, MON_DATA_MAX_HP) - oldMaxHP; // overwrite levelUpHP since it overflows
    gBattleMons[battler].hp += gBattleScripting.levelUpHP;
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgCard_SetHp(mon, gBattleMons[battler].hp);
    else
        SetMonData(mon, MON_DATA_HP, &gBattleMons[battler].hp);
}

static s32 GetTaskExpValue(u8 taskId)
{
    return (u16)(gTasks[taskId].tExpTask_gainedExp_1) | (gTasks[taskId].tExpTask_gainedExp_2 << 16);
}

static void Task_GiveExpToMon(u8 taskId)
{
    u32 monId = (u8)(gTasks[taskId].tExpTask_monId);
    enum BattlerId battler = gTasks[taskId].tExpTask_battler;
    s32 gainedExp = GetTaskExpValue(taskId);

    if (GetBattlerCoordsIndex(battler) == BATTLE_COORDS_DOUBLES || monId != gBattlerPartyIndexes[battler]) // Give exp without moving the expbar.
    {
        struct Pokemon *mon = &gPlayerParty[monId];
        u16 species = GetMonData(mon, MON_DATA_SPECIES);
        u8 level = GetMonData(mon, MON_DATA_LEVEL);
        u32 currExp = GetMonData(mon, MON_DATA_EXP);
        u32 nextLvlExp = gExperienceTables[gSpeciesInfo[species].growthRate][level + 1];
        u32 expAfterGain = currExp + gainedExp;
        u32 oldMaxHP = GetMonData(mon, MON_DATA_MAX_HP);

        if (expAfterGain >= nextLvlExp)
        {
            SetMonData(mon, MON_DATA_EXP, (B_LEVEL_UP_NOTIFICATION >= GEN_9) ? &expAfterGain : &nextLvlExp);

            CalculateMonStats(mon);

            // Reapply Dynamax HP multiplier after stats are recalculated.
            if (GetActiveGimmick(battler) == GIMMICK_DYNAMAX && monId == gBattlerPartyIndexes[battler])
                DynamaxModifyHPLevelUp(mon, battler, oldMaxHP);

            gainedExp -= nextLvlExp - currExp;
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, RET_VALUE_LEVELED_UP, (B_LEVEL_UP_NOTIFICATION >= GEN_9) ? 0 : gainedExp);

            if (IsDoubleBattle() == TRUE
             && (monId == gBattlerPartyIndexes[battler] || monId == gBattlerPartyIndexes[BATTLE_PARTNER(battler)]))
                gTasks[taskId].func = Task_LaunchLvlUpAnim;
            else
                gTasks[taskId].func = Task_SetControllerToWaitForString;
        }
        else
        {
            currExp += gainedExp;
            SetMonData(mon, MON_DATA_EXP, &currExp);
            gBattlerControllerFuncs[battler] = Controller_WaitForString;
            DestroyTask(taskId);
        }
    }
    else
    {
        gTasks[taskId].func = Task_PrepareToGiveExpWithExpBar;
    }
}

static void Task_PrepareToGiveExpWithExpBar(u8 taskId)
{
    u8 monIndex = gTasks[taskId].tExpTask_monId;
    s32 gainedExp = GetTaskExpValue(taskId);
    enum BattlerId battler = gTasks[taskId].tExpTask_battler;
    struct Pokemon *mon = &gPlayerParty[monIndex];
    u8 level = GetMonData(mon, MON_DATA_LEVEL);
    u16 species = GetMonData(mon, MON_DATA_SPECIES);
    u32 exp = GetMonData(mon, MON_DATA_EXP);
    u32 currLvlExp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
    u32 expToNextLvl;

    exp -= currLvlExp;
    expToNextLvl = gExperienceTables[gSpeciesInfo[species].growthRate][level + 1] - currLvlExp;
    SetBattleBarStruct(battler, gHealthboxSpriteIds[battler], expToNextLvl, exp, -gainedExp);
    TestRunner_Battle_RecordExp(battler, exp, -gainedExp);
    PlaySE(SE_EXP);
    gTasks[taskId].func = Task_GiveExpWithExpBar;
}

static void Task_GiveExpWithExpBar(u8 taskId)
{
    u32 level, expAfterGain;
    u16 species;
    u32 oldMaxHP;
    s32 currExp, expOnNextLvl, newExpPoints;

    if (gTasks[taskId].tExpTask_frames < 13)
    {
        gTasks[taskId].tExpTask_frames++;
    }
    else
    {
        u8 monId = gTasks[taskId].tExpTask_monId;
        s32 gainedExp = GetTaskExpValue(taskId);
        enum BattlerId battler = gTasks[taskId].tExpTask_battler;
        struct Pokemon *mon = &gPlayerParty[monId];

        newExpPoints = MoveBattleBar(battler, gHealthboxSpriteIds[battler], EXP_BAR, 0);
        SetHealthboxSpriteVisible(gHealthboxSpriteIds[battler]);
        if (newExpPoints == -1) // The bar has been filled with given exp points.
        {
            m4aSongNumStop(SE_EXP, FlagGet(FLAG_SYS_GBS_ENABLED));
            level = GetMonData(mon, MON_DATA_LEVEL);
            currExp = GetMonData(mon, MON_DATA_EXP);
            species = GetMonData(mon, MON_DATA_SPECIES);
            oldMaxHP = GetMonData(mon, MON_DATA_MAX_HP);
            expOnNextLvl = gExperienceTables[gSpeciesInfo[species].growthRate][level + 1];

            expAfterGain = currExp + gainedExp;
            if (expAfterGain >= expOnNextLvl)
            {
                if (B_LEVEL_UP_NOTIFICATION >= GEN_9)
                    SetMonData(mon, MON_DATA_EXP, &expAfterGain);
                else
                    SetMonData(mon, MON_DATA_EXP, &expOnNextLvl);

                CalculateMonStats(mon);

                // Reapply Dynamax HP multiplier after stats are recalculated.
                if (GetActiveGimmick(battler) == GIMMICK_DYNAMAX && monId == gBattlerPartyIndexes[battler])
                    DynamaxModifyHPLevelUp(mon, battler, oldMaxHP);

                gainedExp -= expOnNextLvl - currExp;
                BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, RET_VALUE_LEVELED_UP, (B_LEVEL_UP_NOTIFICATION >= GEN_9) ? 0 : gainedExp);
                gTasks[taskId].func = Task_LaunchLvlUpAnim;
            }
            else
            {
                currExp += gainedExp;
                SetMonData(mon, MON_DATA_EXP, &currExp);
                gBattlerControllerFuncs[battler] = Controller_WaitForString;
                DestroyTask(taskId);
            }
        }
    }
}

static void Task_LaunchLvlUpAnim(u8 taskId)
{
    enum BattlerId battler = gTasks[taskId].tExpTask_battler;
    u8 monIndex = gTasks[taskId].tExpTask_monId;

    if (IsDoubleBattle() == TRUE && monIndex == gBattlerPartyIndexes[BATTLE_PARTNER(battler)])
        battler ^= BIT_FLANK;

    InitAndLaunchSpecialAnimation(battler, battler, battler, B_ANIM_LVL_UP);
    gTasks[taskId].func = Task_UpdateLvlInHealthbox;
}

static void Task_UpdateLvlInHealthbox(u8 taskId)
{
    enum BattlerId battler = gTasks[taskId].tExpTask_battler;

    if (!gBattleSpritesDataPtr->healthBoxesData[battler].specialAnimActive)
    {
        u8 monIndex = gTasks[taskId].tExpTask_monId;

        if (IsDoubleBattle() == TRUE && monIndex == gBattlerPartyIndexes[BATTLE_PARTNER(battler)])
            UpdateHealthboxAttribute(gHealthboxSpriteIds[BATTLE_PARTNER(battler)], &gPlayerParty[monIndex], HEALTHBOX_ALL);
        else
            UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], &gPlayerParty[monIndex], HEALTHBOX_ALL);

        gTasks[taskId].func = Task_SetControllerToWaitForString;
    }
}

static void Task_SetControllerToWaitForString(u8 taskId)
{
    enum BattlerId battler = gTasks[taskId].tExpTask_battler;
    gBattlerControllerFuncs[battler] = Controller_WaitForString;
    DestroyTask(taskId);
}

static void OpenPartyMenuToChooseMon(enum BattlerId battler)
{
    if (!gPaletteFade.active)
    {
        u8 caseId;

        gBattlerControllerFuncs[battler] = WaitForMonSelection;
        caseId = gTasks[gBattleControllerData[battler]].data[0];
        DestroyTask(gBattleControllerData[battler]);
        FreeAllWindowBuffers();
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
            FreeMonSpritesGfx();
        OpenPartyMenuInBattle(caseId);
    }
}

static void WaitForMonSelection(enum BattlerId battler)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        if (gPartyMenuUseExitCallback == TRUE)
            BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, gSelectedMonPartyId, gBattlePartyCurrentOrder);
        else
            BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, PARTY_SIZE, NULL);

        if (gBattleResources->bufferA[battler][1] == PARTY_ACTION_SEND_OUT)
            PrintLinkStandbyMsg();

        BtlController_Complete(battler);
    }
}

static void OpenBagAndChooseItem(enum BattlerId battler)
{
    if (!gPaletteFade.active)
    {
        gBattlerControllerFuncs[battler] = CompleteWhenChoseItem;
        ReshowBattleScreenDummy();
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        {
            TcgBattleUi_MarkBagMenuOpened();
            CloseMainBattleScreen();
        }
        else
            FreeAllWindowBuffers();
        CB2_BagMenuFromBattle();
    }
}

static void CompleteWhenChoseItem(enum BattlerId battler)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        BtlController_EmitOneReturnValue(battler, B_COMM_TO_ENGINE, gSpecialVar_ItemId);
        BtlController_Complete(battler);
    }
}

static void PlayerHandleYesNoInput(enum BattlerId battler)
{
    if (JOY_NEW(DPAD_UP) && gMultiUsePlayerCursor != 0)
    {
        PlaySE(SE_SELECT);
        BattleDestroyYesNoCursorAt(gMultiUsePlayerCursor);
        gMultiUsePlayerCursor = 0;
        BattleCreateYesNoCursorAt(0);
    }
    if (JOY_NEW(DPAD_DOWN) && gMultiUsePlayerCursor == 0)
    {
        PlaySE(SE_SELECT);
        BattleDestroyYesNoCursorAt(gMultiUsePlayerCursor);
        gMultiUsePlayerCursor = 1;
        BattleCreateYesNoCursorAt(1);
    }
    if (JOY_NEW(A_BUTTON))
    {
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
            TcgBench_RestoreGroupPriority();
        HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
        PlaySE(SE_SELECT);

        if (gMultiUsePlayerCursor != 0)
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_UNK_14, 0);
        else
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_NOTHING_FAINTED, 0);

        BtlController_Complete(battler);
    }
    if (JOY_NEW(B_BUTTON))
    {
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
            TcgBench_RestoreGroupPriority();
        HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);
        PlaySE(SE_SELECT);
        BtlController_Complete(battler);
    }
}

static void VanillaMoveSelectionDisplayMoveNames(enum BattlerId battler)
{
    s32 i;
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    gNumberOfMovesToChoose = 0;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        MoveSelectionDestroyCursorAt(i);
        if (IsGimmickSelected(battler, GIMMICK_DYNAMAX) || GetActiveGimmick(battler) == GIMMICK_DYNAMAX)
            StringCopy(gDisplayedStringBattle, GetMoveName(GetMaxMove(battler, moveInfo->moves[i])));
        else
            StringCopy(gDisplayedStringBattle, GetMoveName(moveInfo->moves[i]));
        // Prints on windows B_WIN_MOVE_NAME_1, B_WIN_MOVE_NAME_2, B_WIN_MOVE_NAME_3, B_WIN_MOVE_NAME_4
        BattlePutTextOnWindow(gDisplayedStringBattle, i + B_WIN_MOVE_NAME_1);
        if (moveInfo->moves[i] != MOVE_NONE)
            gNumberOfMovesToChoose++;
    }
}

static void VanillaMoveSelectionDisplayPpString(enum BattlerId battler)
{
    StringCopy(gDisplayedStringBattle, gText_MoveInterfacePP);
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_PP);
}

static void VanillaMoveSelectionDisplayPpNumber(enum BattlerId battler)
{
    u8 *txtPtr;
    struct ChooseMoveStruct *moveInfo;

    if (gBattleResources->bufferA[battler][2] == TRUE) // check if we didn't want to display pp number
        return;

    SetPpNumbersPaletteInMoveSelection(battler);
    moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    txtPtr = ConvertIntToDecimalStringN(gDisplayedStringBattle, moveInfo->currentPp[gMoveSelectionCursor[battler]], STR_CONV_MODE_RIGHT_ALIGN, 2);
    *(txtPtr)++ = CHAR_SLASH;
    ConvertIntToDecimalStringN(txtPtr, moveInfo->maxPp[gMoveSelectionCursor[battler]], STR_CONV_MODE_RIGHT_ALIGN, 2);

    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_PP_REMAINING);
}

static void VanillaMoveSelectionDisplayMoveType(enum BattlerId battler)
{
    u8 *txtPtr, *end;
    u32 speciesId = gBattleMons[battler].species;
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    txtPtr = StringCopy(gDisplayedStringBattle, gText_MoveInterfaceType);
    enum Move move = moveInfo->moves[gMoveSelectionCursor[battler]];
    enum Type type = GetMoveType(move);
    enum BattleMoveEffects effect = GetMoveEffect(move);

    if (effect == EFFECT_TERA_BLAST)
    {
        if (IsGimmickSelected(battler, GIMMICK_TERA) || GetActiveGimmick(battler) == GIMMICK_TERA)
            type = GetBattlerTeraType(battler);
    }
    else if (effect == EFFECT_IVY_CUDGEL)
    {
        if (speciesId == SPECIES_OGERPON_WELLSPRING || speciesId == SPECIES_OGERPON_WELLSPRING_TERA
         || speciesId == SPECIES_OGERPON_HEARTHFLAME || speciesId == SPECIES_OGERPON_HEARTHFLAME_TERA
         || speciesId == SPECIES_OGERPON_CORNERSTONE || speciesId == SPECIES_OGERPON_CORNERSTONE_TERA)
            type = GetSpeciesType(speciesId, 1);
    }
    else if (GetMoveCategory(move) == DAMAGE_CATEGORY_STATUS
             && (GetActiveGimmick(battler) == GIMMICK_DYNAMAX || IsGimmickSelected(battler, GIMMICK_DYNAMAX)))
    {
        type = TYPE_NORMAL; // Max Guard is always a Normal-type move
    }
    else if (effect == EFFECT_TERA_STARSTORM)
    {
        if (speciesId == SPECIES_TERAPAGOS_STELLAR
        || (IsGimmickSelected(battler, GIMMICK_TERA) && speciesId == SPECIES_TERAPAGOS_TERASTAL))
            type = TYPE_STELLAR;
    }
    else if (P_SHOW_DYNAMIC_TYPES) // Non-vanilla changes to battle UI showing dynamic types
    {
        struct Pokemon *mon = GetBattlerMon(battler);
        type = CheckDynamicMoveType(mon, move, battler, MON_IN_BATTLE);
    }
    end = StringCopy(txtPtr, gTypesInfo[type].name);

    PrependFontIdToFit(txtPtr, end, FONT_NORMAL, WindowWidthPx(B_WIN_MOVE_TYPE) - 25);
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_MOVE_TYPE);
}

static void TryMoveSelectionDisplayMoveDescription(enum BattlerId battler)
{
    if (!B_SHOW_MOVE_DESCRIPTION)
        return;

    if (gBattleStruct->descriptionSubmenu)
        MoveSelectionDisplayMoveDescription(battler);
}

static void VanillaMoveSelectionDisplayMoveDescription(enum BattlerId battler)
{
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct*)(&gBattleResources->bufferA[battler][4]);
    enum Move move = moveInfo->moves[gMoveSelectionCursor[battler]];
    u16 pwr = GetMovePower(move);
    u16 acc = GetMoveAccuracy(move);
    enum DamageCategory cat = GetBattleMoveCategory(move);

    if (GetActiveGimmick(battler) == GIMMICK_DYNAMAX || IsGimmickSelected(battler, GIMMICK_DYNAMAX))
    {
        pwr = GetMaxMovePower(move);
        move = GetMaxMove(battler, move);
        acc = 0;
    }

    u8 pwr_num[3], acc_num[3];
    u8 cat_desc[7] = _("CAT: ");
    u8 pwr_desc[7] = _("PWR: ");
    u8 acc_desc[7] = _("ACC: ");
    u8 cat_start[] = _("{CLEAR_TO 0x03}");
    u8 pwr_start[] = _("{CLEAR_TO 0x38}");
    u8 acc_start[] = _("{CLEAR_TO 0x6C}");
    LoadMessageBoxAndBorderGfx();
    DrawStdWindowFrame(B_WIN_MOVE_DESCRIPTION, FALSE);
    if (pwr < 2)
        StringCopy(pwr_num, gText_BattleSwitchWhich5);
    else
        ConvertIntToDecimalStringN(pwr_num, pwr, STR_CONV_MODE_LEFT_ALIGN, 3);
    if (acc < 2)
        StringCopy(acc_num, gText_BattleSwitchWhich5);
    else
        ConvertIntToDecimalStringN(acc_num, acc, STR_CONV_MODE_LEFT_ALIGN, 3);
    StringCopy(gDisplayedStringBattle, cat_start);
    StringAppend(gDisplayedStringBattle, cat_desc);
    StringAppend(gDisplayedStringBattle, pwr_start);
    StringAppend(gDisplayedStringBattle, pwr_desc);
    StringAppend(gDisplayedStringBattle, pwr_num);
    StringAppend(gDisplayedStringBattle, acc_start);
    StringAppend(gDisplayedStringBattle, acc_desc);
    StringAppend(gDisplayedStringBattle, acc_num);
    StringAppend(gDisplayedStringBattle, gText_NewLine);
    StringAppend(gDisplayedStringBattle, GetMoveDescription(move));
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_MOVE_DESCRIPTION);

    if (gCategoryIconSpriteId == 0xFF)
        gCategoryIconSpriteId = CreateSprite(&gSpriteTemplate_CategoryIcons, 38, 64, 1);

    StartSpriteAnim(&gSprites[gCategoryIconSpriteId], cat);

    CopyWindowToVram(B_WIN_MOVE_DESCRIPTION, COPYWIN_FULL);
}

void MoveSelectionCreateCursorAt(u8 cursorPosition, u8 baseTileNum)
{
    u16 src[2];
    u8 palette = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? TcgCursor_GetPalette() : 0x11;
    src[0] = baseTileNum + 1;
    src[1] = baseTileNum + 2;

    CopyToBgTilemapBufferRect_ChangePalette(0, src, 9 * (cursorPosition & 1) + 1, 55 + (cursorPosition & 2), 1, 2, palette);
    CopyBgTilemapBufferToVram(0);
}

void MoveSelectionDestroyCursorAt(u8 cursorPosition)
{
    u16 src[2];
    u8 palette = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? TcgCursor_GetPalette() : 0x11;
    src[0] = 0x1016;
    src[1] = 0x1016;

    CopyToBgTilemapBufferRect_ChangePalette(0, src, 9 * (cursorPosition & 1) + 1, 55 + (cursorPosition & 2), 1, 2, palette);
    CopyBgTilemapBufferToVram(0);
}

void ActionSelectionCreateCursorAt(u8 cursorPosition, u8 baseTileNum)
{
    u16 src[2];
    u8 palette = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? TcgCursor_GetPalette() : 0x11;
    u8 x = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? TcgActionCursorX(cursorPosition) : 7 * (cursorPosition & 1) + 16;
    src[0] = 1;
    src[1] = 2;

    CopyToBgTilemapBufferRect_ChangePalette(0, src, x, 35 + (cursorPosition & 2), 1, 2, palette);
    CopyBgTilemapBufferToVram(0);
}

void ActionSelectionDestroyCursorAt(u8 cursorPosition)
{
    u16 src[2];
    u8 palette = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? TcgCursor_GetPalette() : 0x11;
    u8 x = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? TcgActionCursorX(cursorPosition) : 7 * (cursorPosition & 1) + 16;
    src[0] = 0x1016;
    src[1] = 0x1016;

    CopyToBgTilemapBufferRect_ChangePalette(0, src, x, 35 + (cursorPosition & 2), 1, 2, palette);
    CopyBgTilemapBufferToVram(0);
}

void CB2_SetUpReshowBattleScreenAfterMenu(void)
{
    SetMainCallback2(ReshowBattleScreenAfterMenu);
}

void CB2_SetUpReshowBattleScreenAfterMenu2(void)
{
    SetMainCallback2(ReshowBattleScreenAfterMenu);
}

static void PrintLinkStandbyMsg(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
    {
        gBattle_BG0_X = 0;
        gBattle_BG0_Y = 0;
        BattlePutTextOnWindow(gText_LinkStandby, B_WIN_MSG);
    }
}

static void PlayerHandleLoadMonSprite(enum BattlerId battler)
{
    BattleLoadMonSpriteGfx(GetBattlerMon(battler), battler);
    gSprites[gBattlerSpriteIds[battler]].oam.paletteNum = battler;
    gBattlerControllerFuncs[battler] = CompleteOnBattlerSpritePosX_0;
}

enum TrainerPicID LinkPlayerGetTrainerPicId(u32 multiplayerId)
{
    enum TrainerPicID trainerPicId;

    u8 gender = gLinkPlayers[multiplayerId].gender;

#if IS_HNS
    trainerPicId = gender + TRAINER_PIC_BACK_GOLD_HNS;
#else
    enum GameVersion version = gLinkPlayers[multiplayerId].version & 0xFF;

    if (version == VERSION_FIRE_RED || version == VERSION_LEAF_GREEN)
        trainerPicId = gender + TRAINER_PIC_BACK_RED;
    else if (version == VERSION_RUBY || version == VERSION_SAPPHIRE)
        trainerPicId = gender + TRAINER_PIC_BACK_RUBY_SAPPHIRE_BRENDAN;
    else
        trainerPicId = gender + TRAINER_PIC_BACK_BRENDAN;
#endif

    return trainerPicId;
}

static enum TrainerPicID PlayerGetTrainerBackPicId(void)
{
    enum TrainerPicID trainerPicId;

    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
        trainerPicId = LinkPlayerGetTrainerPicId(GetMultiplayerId());
    else
        trainerPicId = gSaveBlock2Ptr->playerGender == FEMALE ? TRAINER_BACK_PIC_PLAYER_FEMALE : TRAINER_BACK_PIC_PLAYER_MALE;

    return trainerPicId;
}

// In emerald it's possible to have a tag battle in the battle frontier facilities with AI
// which use the front sprite for both the player and the partner as opposed to any other battles (including the one with Steven)
// that use an animated back pic.
static void PlayerHandleDrawTrainerPic(enum BattlerId battler)
{
    bool32 isFrontPic;
    s16 xPos, yPos;
    enum TrainerPicID trainerPicId;

    if (IsMultibattleTest())
    {
        trainerPicId = TRAINER_BACK_PIC_PLAYER_MALE;
        if (gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER)
            xPos = 32;
        else
            xPos = 80;
        yPos = (8 - gTrainerBacksprites[trainerPicId].coordinates.size) * 4 + 80;
    }
    else
    {
        trainerPicId = PlayerGetTrainerBackPicId();

        if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
        {
            if ((GetBattlerPosition(battler) & BIT_FLANK) != B_FLANK_LEFT) // Second mon, on the right.
                xPos = 90;
            else // First mon, on the left.
                xPos = 32;

            if (gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER && gPartnerTrainerId < TRAINER_PARTNER(PARTNER_NONE))
            {
                xPos = 90;
                yPos = 80;
            }
            else
            {
                yPos = (8 - gTrainerBacksprites[trainerPicId].coordinates.size) * 4 + 80;
            }
        }
        else
        {
            xPos = 80;
            yPos = (8 - gTrainerBacksprites[trainerPicId].coordinates.size) * 4 + 80;
        }
    }

    // Use front pic table for any tag battles unless your partner is Steven or a custom partner.
    if (gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER && gPartnerTrainerId < TRAINER_PARTNER(PARTNER_NONE))
    {
        trainerPicId = PlayerGenderToFrontTrainerPicId(gSaveBlock2Ptr->playerGender);
        isFrontPic = TRUE;
    }
    else // Use back pic in all the other usual circumstances.
    {
        isFrontPic = FALSE;
    }

    BtlController_HandleDrawTrainerPic(battler, trainerPicId, isFrontPic, xPos, yPos, -1);
}

static void PlayerHandleTrainerSlide(enum BattlerId battler)
{
    enum TrainerPicID trainerPicId = PlayerGetTrainerBackPicId();
    BtlController_HandleTrainerSlide(battler, trainerPicId);
}

static void PlayerHandleTrainerSlideBack(enum BattlerId battler)
{
    BtlController_HandleTrainerSlideBack(battler, 50, TRUE);
}

static void PlayerHandlePaletteFade(enum BattlerId battler)
{
    BeginNormalPaletteFade(PALETTES_ALL, 2, 0, 16, RGB_BLACK);
    BtlController_Complete(battler);
}

static void PlayerHandlePause(enum BattlerId battler)
{
    u8 timer = gBattleResources->bufferA[battler][1];

    while (timer != 0)
        timer--;

    BtlController_Complete(battler);
}

static void HandleChooseActionAfterDma3(enum BattlerId battler)
{
    if (!IsDma3ManagerBusyWithBgCopy())
    {
        if (!((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgUi_IsSuspended()))
        {
            gBattle_BG0_X = 0;
            gBattle_BG0_Y = DISPLAY_HEIGHT;
        }
        if (gBattleStruct->aiDelayTimer != 0)
        {
            if (DEBUG_AI_DELAY_TIMER)
            {
                static const u8 sFramesText[] = _(" frames thinking\n");
                static const u8 sCyclesText[] = _(" cycles");
                ConvertIntToDecimalStringN(gDisplayedStringBattle, gBattleStruct->aiDelayFrames, STR_CONV_MODE_RIGHT_ALIGN, 3);
                u8* end = StringAppend(gDisplayedStringBattle, sFramesText);
                ConvertIntToDecimalStringN(end, gBattleStruct->aiDelayCycles, STR_CONV_MODE_RIGHT_ALIGN, 8);
                // Clear old result once read out
                gBattleStruct->aiDelayCycles = 0;
                StringAppend(gDisplayedStringBattle, sCyclesText);
                BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_ACTION_PROMPT);
            }
            gBattleStruct->aiDelayTimer = 0;
            gBattleStruct->aiDelayFrames = 0;
        }
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        {
            if (sTcgMainActionMenu)
                TcgPlayer_ShowMainPrompt(battler);
            TcgPlayerFlow_EndWatch();
        }
        gBattlerControllerFuncs[battler] = HandleInputChooseAction;
    }
}

static void AutoBattle_PlayerChooseAction(enum BattlerId battler)
{
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_MOVE, 0);
    BtlController_Complete(battler);
}

static void AutoBattle_PlayerChooseMove(enum BattlerId battler)
{
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    u32 chosenMoveIndex = gAiBattleData->chosenMoveIndex[battler];
    u32 i;

    if (chosenMoveIndex >= MAX_MON_MOVES
     || moveInfo->moves[chosenMoveIndex] == MOVE_NONE
     || moveInfo->currentPp[chosenMoveIndex] == 0)
    {
        chosenMoveIndex = 0;
        for (i = 0; i < MAX_MON_MOVES; i++)
        {
            if (moveInfo->moves[i] != MOVE_NONE && moveInfo->currentPp[i] != 0)
            {
                chosenMoveIndex = i;
                break;
            }
        }
    }

    gBattlerTarget = gAiBattleData->chosenTarget[battler];
    enum MoveTarget target = GetBattlerMoveTargetType(battler, moveInfo->moves[chosenMoveIndex]);

    if (target == TARGET_USER)
        gBattlerTarget = battler;
    else if (target == TARGET_ALLY)
        gBattlerTarget = BATTLE_PARTNER(battler);
    else if (target == TARGET_BOTH)
    {
        gBattlerTarget = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        if (gAbsentBattlerFlags & (1u << gBattlerTarget))
            gBattlerTarget = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
    }

    {
        enum Gimmick usableGimmick = gBattleStruct->gimmick.usableGimmick[battler];

        if (usableGimmick != GIMMICK_NONE && IsAIUsingGimmick(battler) && !HasTrainerUsedGimmick(battler, usableGimmick))
        {
            gBattleStruct->gimmick.toActivate |= 1u << battler;
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT,
                chosenMoveIndex | RET_GIMMICK | (gBattlerTarget << 8));
        }
        else
        {
            SetAIUsingGimmick(battler, NO_GIMMICK);
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT,
                chosenMoveIndex | (gBattlerTarget << 8));
        }
    }
    BtlController_Complete(battler);
}

static void AutoBattle_PlayerChoosePokemon(enum BattlerId battler)
{
    s32 chosenMonId = PARTY_SIZE;

    if (gBattleResources->bufferA[battler][1] == PARTY_ACTION_CHOOSE_FAINTED_MON)
    {
        chosenMonId = AI_SelectRevivalBlessingMon(battler);
        if (chosenMonId == PARTY_SIZE)
            chosenMonId = GetFirstFaintedPartyIndex(battler);
        gSelectedMonPartyId = chosenMonId;
    }
    else if (gBattleResources->bufferA[battler][1] == PARTY_ACTION_CANT_SWITCH
          || gBattleResources->bufferA[battler][1] == PARTY_ACTION_ABILITY_PREVENTS)
    {
        chosenMonId = PARTY_SIZE;
    }
    else
    {
        s32 firstId, lastId;
        enum BattlerId battler1 = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        enum BattlerId battler2 = IsDoubleBattle()
            ? GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT) : battler1;

        gBattleStruct->monToSwitchIntoId[battler] = PARTY_SIZE;
        chosenMonId = GetMostSuitableMonToSwitchInto(battler, SWITCH_AFTER_KO);
        if (chosenMonId >= PARTY_SIZE)
        {
            GetAIPartyIndexes(battler, &firstId, &lastId);
            for (chosenMonId = firstId; chosenMonId < lastId; chosenMonId++)
            {
                if (IsValidForBattle(&gPlayerParty[chosenMonId])
                 && chosenMonId != gBattlerPartyIndexes[battler1]
                 && chosenMonId != gBattlerPartyIndexes[battler2])
                    break;
            }
            if (chosenMonId >= lastId)
                chosenMonId = PARTY_SIZE;
        }
        gBattleStruct->monToSwitchIntoId[battler] = chosenMonId;
    }
    #if TESTING
    TestRunner_Battle_CheckSwitch(battler, chosenMonId);
    #endif
    BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, chosenMonId, NULL);
    BtlController_Complete(battler);
}

static void VanillaPlayerHandleChooseAction(enum BattlerId battler)
{
    s32 i;

    if (ChallengeMenu_IsAutoBattleActive())
    {
        AutoBattle_PlayerChooseAction(battler);
        return;
    }

    gBattlerControllerFuncs[battler] = HandleChooseActionAfterDma3;
    BattleTv_ClearExplosionFaintCause();
    BattlePutTextOnWindow(gText_BattleMenu, B_WIN_ACTION_MENU);

    for (i = 0; i < 4; i++)
        ActionSelectionDestroyCursorAt(i);

    TryRestoreLastUsedBall();
    ActionSelectionCreateCursorAt(gActionSelectionCursor[battler], 0);
    PREPARE_MON_NICK_BUFFER(gBattleTextBuff1, battler, gBattlerPartyIndexes[battler]);
    BattleStringExpandPlaceholdersToDisplayedString(gText_WhatWillPkmnDo);

    enum BattlerId partner = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
    if (B_SHOW_PARTNER_TARGET && gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER && IsBattlerAlive(partner))
    {
        StringCopy(gStringVar1, COMPOUND_STRING("Partner will use:\n"));
        enum Move move = GetBattlerChosenMove(partner);
        StringAppend(gStringVar1, GetMoveName(move));
        enum MoveTarget moveTarget = GetBattlerMoveTargetType(partner, move);
        if (moveTarget == TARGET_SELECTED || moveTarget == TARGET_SMART)
        {
            if (gAiBattleData->chosenTarget[partner] == B_POSITION_OPPONENT_LEFT)
                StringAppend(gStringVar1, COMPOUND_STRING(" -{UP_ARROW}"));
            else if (gAiBattleData->chosenTarget[partner] == B_POSITION_OPPONENT_RIGHT)
                StringAppend(gStringVar1, COMPOUND_STRING(" {UP_ARROW}-"));
            else if (gAiBattleData->chosenTarget[partner] == B_POSITION_PLAYER_LEFT)
                StringAppend(gStringVar1, COMPOUND_STRING(" {DOWN_ARROW}-"));
            else if (gAiBattleData->chosenTarget[partner] == B_POSITION_PLAYER_RIGHT)
                StringAppend(gStringVar1, COMPOUND_STRING(" -{DOWN_ARROW}"));
        }
        else if (moveTarget == TARGET_USER_AND_ALLY)
        {
            StringAppend(gStringVar1, COMPOUND_STRING(" {DOWN_ARROW}{DOWN_ARROW}"));
        }
        else if (moveTarget == TARGET_BOTH)
        {
            StringAppend(gStringVar1, COMPOUND_STRING(" {UP_ARROW}{UP_ARROW}"));
        }
        else if (moveTarget == TARGET_FOES_AND_ALLY)
        {
            StringAppend(gStringVar1, COMPOUND_STRING(" {V_D_ARROW}{UP_ARROW}"));
        }
        else if (moveTarget == TARGET_ALL_BATTLERS || moveTarget == TARGET_FIELD)
        {
            StringAppend(gStringVar1, COMPOUND_STRING(" {V_D_ARROW}{V_D_ARROW}"));
        }
        BattlePutTextOnWindow(gStringVar1, B_WIN_ACTION_PROMPT);
    }
    else
    {
        BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_ACTION_PROMPT);
    }
}

static void PlayerHandleYesNoBox(enum BattlerId battler)
{
    if (IsOnPlayerSide(battler))
    {
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
            TcgBench_SetGroupPriority(1);
        HandleBattleWindow(YESNOBOX_X_Y, 0);
        BattlePutTextOnWindow(gText_BattleYesNoChoice, B_WIN_YESNO);
        gMultiUsePlayerCursor = 1;
        BattleCreateYesNoCursorAt(1);
        gBattlerControllerFuncs[battler] = PlayerHandleYesNoInput;
    }
    else
    {
        BtlController_Complete(battler);
    }
}

void HandleChooseMoveAfterDma3(enum BattlerId battler)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgBattleUi_FlushCardDraw();
    if (!IsDma3ManagerBusyWithBgCopy())
    {
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        {
            gBattlerControllerFuncs[battler] = HandleInputChooseMove;
            return;
        }
        gBattle_BG0_X = 0;
        gBattle_BG0_Y = DISPLAY_HEIGHT * 2;
        gBattlerControllerFuncs[battler] = HandleInputChooseMove;
    }
}

// arenaMindPoints is used here as a placeholder for a timer.

static void PlayerChooseMoveInBattlePalace(enum BattlerId battler)
{
    if (--gBattleStruct->arenaMindPoints[battler] == 0)
    {
        gBattlePalaceMoveSelectionRngValue = gRngValue;
        BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, ChooseMoveAndTargetInBattlePalace(battler));
        BtlController_Complete(battler);
    }
}

void PlayerHandleChooseMove(enum BattlerId battler)
{
    if (ChallengeMenu_IsAutoBattleActive())
    {
        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        {
            TcgAutoBattle_ChooseMove(battler);
            return;
        }
        if (!(gBattleTypeFlags & BATTLE_TYPE_PALACE))
        {
            AutoBattle_PlayerChooseMove(battler);
            return;
        }
    }

    if (gBattleTypeFlags & BATTLE_TYPE_PALACE)
    {
        gBattleStruct->arenaMindPoints[battler] = 8;
        gBattlerControllerFuncs[battler] = PlayerChooseMoveInBattlePalace;
    }
    else
    {
        struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);

        if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        {
            sTcgBenchMoveSlot = 0xFF;
            sTcgMoveSelectionLock = 2;
            gMoveSelectionCursor[battler] = 0;
            gChosenMoveByBattler[battler] = MOVE_NONE;
            gCurrentMove = MOVE_NONE;
            gBattleStruct->descriptionSubmenu = FALSE;
            if (!TcgBattleUi_IsCardOpen())
                TcgBattleUi_OpenCardImmediate(B_SIDE_PLAYER, 0);
            TcgBattleUi_SetCardActions(3, TRUE);
            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_PLAY, TcgPlayer_ActiveAttackAllowed());
            // Keep the Attach button state consistent with the action menu:
            // once Energy is already attached this turn (or the turn-1 rule
            // blocks it), entering move selection must not re-enable it.
            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_ATTACH, TcgPlayer_CanAttachEnergyNow());
            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_RETREAT, TRUE);
            TcgBattleUi_SetCardMoveMode(TRUE);
            gBattlerControllerFuncs[battler] = HandleChooseMoveAfterDma3;
            return;
        }
        InitMoveSelectionsVarsAndStrings(battler);
        gBattleStruct->gimmick.playerSelect = FALSE;
        TryToAddMoveInfoWindow();

        AssignUsableZMoves(battler, moveInfo->moves);
        gBattleStruct->zmove.viable = (gBattleStruct->zmove.possibleZMoves[battler] & (1u << gMoveSelectionCursor[battler])) != 0;

        if (!IsGimmickTriggerSpriteActive())
            gBattleStruct->gimmick.triggerSpriteId = 0xFF;
        else if (!IsGimmickTriggerSpriteMatchingBattler(battler))
            DestroyGimmickTriggerSprite();
        if (!(gBattleStruct->gimmick.usableGimmick[battler] == GIMMICK_Z_MOVE && !gBattleStruct->zmove.viable))
            CreateGimmickTriggerSprite(battler);

        gBattlerControllerFuncs[battler] = HandleChooseMoveAfterDma3;
    }
}

void InitMoveSelectionsVarsAndStrings(enum BattlerId battler)
{
    LoadTypeIcons(battler);
    MoveSelectionDisplayMoveNames(battler);
    gMultiUsePlayerCursor = 0xFF;
    MoveSelectionCreateCursorAt(gMoveSelectionCursor[battler], 0);
    if (B_SHOW_EFFECTIVENESS)
        MoveSelectionDisplayMoveEffectiveness(CheckTargetTypeEffectiveness(battler), battler);
    else
        MoveSelectionDisplayPpString(battler);
    MoveSelectionDisplayPpNumber(battler);
    MoveSelectionDisplayMoveType(battler);
}

static void PlayerHandleChooseItem(enum BattlerId battler)
{
    s32 i;

    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
    gBattlerControllerFuncs[battler] = OpenBagAndChooseItem;
    gBattlerInMenuId = battler;

    for (i = 0; i < ARRAY_COUNT(gBattlePartyCurrentOrder); i++)
        gBattlePartyCurrentOrder[i] = gBattleResources->bufferA[battler][1 + i];
}

static void PlayerHandleChoosePokemon(enum BattlerId battler)
{
    s32 i;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) && ChallengeMenu_IsAutoBattleActive())
    {
        AutoBattle_PlayerChoosePokemon(battler);
        return;
    }

    for (i = 0; i < ARRAY_COUNT(gBattlePartyCurrentOrder); i++)
        gBattlePartyCurrentOrder[i] = gBattleResources->bufferA[battler][4 + i];

    if (gBattleTypeFlags & BATTLE_TYPE_ARENA && gBattleResources->bufferA[battler][1] != PARTY_ACTION_CANT_SWITCH
        && gBattleResources->bufferA[battler][1] != PARTY_ACTION_CHOOSE_FAINTED_MON
        && gBattleResources->bufferA[battler][1] != PARTY_ACTION_SEND_MON_TO_BOX)
    {
        BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, gBattlerPartyIndexes[battler] + 1, gBattlePartyCurrentOrder);
        BtlController_Complete(battler);
    }
    else
    {
        gBattleControllerData[battler] = CreateTask(TaskDummy, 0xFF);
        if ((gBattleTypeFlags & BATTLE_TYPE_TCG)
         && (gBattleControllerData[battler] >= NUM_TASKS
          || gTasks[gBattleControllerData[battler]].func != TaskDummy))
        {
            BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE,
                gBattlerPartyIndexes[battler] + 1, gBattlePartyCurrentOrder);
            BtlController_Complete(battler);
            return;
        }
        gTasks[gBattleControllerData[battler]].data[0] = gBattleResources->bufferA[battler][1];
        *(&gBattleStruct->battlerPreventingSwitchout) = gBattleResources->bufferA[battler][8];
        *(&gBattleStruct->prevSelectedPartySlot) = gBattleResources->bufferA[battler][2];
        *(&gBattleStruct->abilityPreventingSwitchout) = (gBattleResources->bufferA[battler][3] & 0xFF) | (gBattleResources->bufferA[battler][7] << 8);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
        gBattlerControllerFuncs[battler] = OpenPartyMenuToChooseMon;
        gBattlerInMenuId = battler;
    }
}

static void PlayerHandleCmd23(enum BattlerId battler)
{
    BattleStopLowHpSound();
    BeginNormalPaletteFade(PALETTES_ALL, 2, 0, 16, RGB_BLACK);
    BtlController_Complete(battler);
}

void PlayerHandleExpUpdate(enum BattlerId battler)
{
    u8 monId = gBattleResources->bufferA[battler][1];
    s32 taskId, expPointsToGive;

    if (GetMonData(&gPlayerParty[monId], MON_DATA_LEVEL) >= MAX_LEVEL)
    {
        BtlController_Complete(battler);
    }
    else
    {
        LoadBattleBarGfx(1);
        expPointsToGive = T1_READ_32(&gBattleResources->bufferA[battler][2]);
        taskId = CreateTask(Task_GiveExpToMon, 10);
        if ((gBattleTypeFlags & BATTLE_TYPE_TCG)
         && (taskId >= NUM_TASKS || gTasks[taskId].func != Task_GiveExpToMon))
        {
            BtlController_Complete(battler);
            return;
        }
        gTasks[taskId].tExpTask_monId = monId;
        gTasks[taskId].tExpTask_gainedExp_1 = expPointsToGive;
        gTasks[taskId].tExpTask_gainedExp_2 = expPointsToGive >> 16;
        gTasks[taskId].tExpTask_battler = battler;
        gBattlerControllerFuncs[battler] = BattleControllerDummy;
    }
}

#undef tExpTask_monId
#undef tExpTask_battler
#undef tExpTask_gainedExp_1
#undef tExpTask_gainedExp_2
#undef tExpTask_frames

static void PlayerHandleStatusXor(enum BattlerId battler)
{
    u32 val = GetMonData(GetBattlerMon(battler), MON_DATA_STATUS) ^ gBattleResources->bufferA[battler][1];

    SetMonData(GetBattlerMon(battler), MON_DATA_STATUS, &val);
    BtlController_Complete(battler);
}

static void PlayerHandleDMA3Transfer(enum BattlerId battler)
{
    u32 dstArg = gBattleResources->bufferA[battler][1]
            | (gBattleResources->bufferA[battler][2] << 8)
            | (gBattleResources->bufferA[battler][3] << 16)
            | (gBattleResources->bufferA[battler][4] << 24);
    u16 sizeArg = gBattleResources->bufferA[battler][5] | (gBattleResources->bufferA[battler][6] << 8);

    const u8 *src = &gBattleResources->bufferA[battler][7];
    u8 *dst = (u8 *)(dstArg);
    u32 size = sizeArg;

    while (1)
    {
        if (size <= 0x1000)
        {
            DmaCopy16(3, src, dst, size);
            break;
        }
        DmaCopy16(3, src, dst, 0x1000);
        src += 0x1000;
        dst += 0x1000;
        size -= 0x1000;
    }
    BtlController_Complete(battler);
}

static void PlayerHandlePlayBGM(enum BattlerId battler)
{
    PlayBGM(gBattleResources->bufferA[battler][1] | (gBattleResources->bufferA[battler][2] << 8));
    BtlController_Complete(battler);
}

static void PlayerHandleTwoReturnValues(enum BattlerId battler)
{
    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_MOVE, 0);
    BtlController_Complete(battler);
}

static void PlayerHandleChosenMonReturnValue(enum BattlerId battler)
{
    BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, 0, NULL);
    BtlController_Complete(battler);
}

static void PlayerHandleOneReturnValue(enum BattlerId battler)
{
    BtlController_EmitOneReturnValue(battler, B_COMM_TO_ENGINE, 0);
    BtlController_Complete(battler);
}

static void PlayerHandleOneReturnValue_Duplicate(enum BattlerId battler)
{
    BtlController_EmitOneReturnValue_Duplicate(battler, B_COMM_TO_ENGINE, 0);
    BtlController_Complete(battler);
}

static void PlayerHandleIntroTrainerBallThrow(enum BattlerId battler)
{
    const u32 paletteIndex = PlayerGetTrainerBackPicId() - TRAINER_PIC_FRONT_COUNT;
    const u16 *trainerPal = gTrainerBacksprites[paletteIndex].palette.data;
    BtlController_HandleIntroTrainerBallThrow(battler, 0xD6F8, trainerPal, 31, Intro_TryShinyAnimShowHealthbox);
}

static void PlayerHandleDrawPartyStatusSummary(enum BattlerId battler)
{
    BtlController_HandleDrawPartyStatusSummary(battler, B_SIDE_PLAYER, TRUE);
}

static void PlayerHandleEndBounceEffect(enum BattlerId battler)
{
    EndBounceEffect(battler, BOUNCE_HEALTHBOX);
    EndBounceEffect(battler, BOUNCE_MON);
    BtlController_Complete(battler);
}

static void PlayerHandleLinkStandbyMsg(enum BattlerId battler)
{
    RecordedBattle_RecordAllBattlerData(&gBattleResources->bufferA[battler][2]);
    switch (gBattleResources->bufferA[battler][1])
    {
    case LINK_STANDBY_MSG_STOP_BOUNCE:
        PrintLinkStandbyMsg();
        // fall through
    case LINK_STANDBY_STOP_BOUNCE_ONLY:
        EndBounceEffect(battler, BOUNCE_HEALTHBOX);
        EndBounceEffect(battler, BOUNCE_MON);
        break;
    case LINK_STANDBY_MSG_ONLY:
        PrintLinkStandbyMsg();
        break;
    }
    BtlController_Complete(battler);
}

static void PlayerHandleResetActionMoveSelection(enum BattlerId battler)
{
    switch (gBattleResources->bufferA[battler][1])
    {
    case RESET_ACTION_MOVE_SELECTION:
        gActionSelectionCursor[battler] = 0;
        gMoveSelectionCursor[battler] = 0;
        break;
    case RESET_ACTION_SELECTION:
        gActionSelectionCursor[battler] = 0;
        break;
    case RESET_MOVE_SELECTION:
        gMoveSelectionCursor[battler] = 0;
        break;
    }
    BtlController_Complete(battler);
}

static void PlayerHandleEndLinkBattle(enum BattlerId battler)
{
    RecordedBattle_RecordAllBattlerData(&gBattleResources->bufferA[battler][4]);
    gBattleOutcome = gBattleResources->bufferA[battler][1];
    gSaveBlock2Ptr->frontier.disableRecordBattle = gBattleResources->bufferA[battler][2];
    FadeOutMapMusic(5);
    BeginFastPaletteFade(3);
    BtlController_Complete(battler);
    gBattlerControllerFuncs[battler] = SetBattleEndCallbacks;
}

static void Controller_WaitForDebug(enum BattlerId battler)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        BtlController_Complete(battler);
    }
}

static void PlayerHandleBattleDebug(enum BattlerId battler)
{
    BeginNormalPaletteFade(-1, 0, 0, 0x10, 0);
    SetMainCallback2(CB2_BattleDebugMenu);
    gBattlerControllerFuncs[battler] = Controller_WaitForDebug;
}

// Order based numerically, with EFFECTIVENESS_CANNOT_VIEW at 0 to always prioritize any other effectiveness during comparison
enum
{
    EFFECTIVENESS_CANNOT_VIEW,
    EFFECTIVENESS_NO_EFFECT,
    EFFECTIVENESS_NOT_VERY_EFFECTIVE,
    EFFECTIVENESS_NORMAL,
    EFFECTIVENESS_SUPER_EFFECTIVE,
};

static bool32 ShouldShowTypeEffectiveness(u32 targetId)
{
    if (IsGhostBattleWithoutScope())
        return FALSE;

    if (B_SHOW_EFFECTIVENESS == SHOW_EFFECTIVENESS_CAUGHT)
        return GetSetPokedexFlag(SpeciesToNationalPokedexNum(gBattleMons[targetId].species), FLAG_GET_CAUGHT);

    if (B_SHOW_EFFECTIVENESS == SHOW_EFFECTIVENESS_SEEN)
        return GetSetPokedexFlag(SpeciesToNationalPokedexNum(gBattleMons[targetId].species), FLAG_GET_SEEN);

    return TRUE;
}

// TCG Pocket has no RPG type chart; instead a card's printed Weakness adds
// +20 flat damage when the attacker's effective type matches it. Mirror the
// exact eligibility checks from ApplyTcgModifiersAfterDmgRoll() so the move
// info indicator only marks moves that will actually receive the bonus.
static u32 CheckTcgWeaknessEffectiveness(enum BattlerId battlerAtk, enum BattlerId battlerDef)
{
    const struct TcgCardInfo *infoAtk;
    const struct TcgCardInfo *infoDef;
    u8 atkSide;
    u8 defSide;
    u8 atkType;

    if (!ShouldShowTypeEffectiveness(battlerDef))
        return EFFECTIVENESS_CANNOT_VIEW;

    // A damage shield prevents the attack (and therefore Weakness) entirely.
    if (gTcgBattleState.attackShield[battlerDef] != 0)
        return EFFECTIVENESS_NORMAL;

    infoAtk = GetTcgEffectiveBattleCard(battlerAtk);
    infoDef = GetTcgCardInfo(GetMonCardId(GetBattlerMon(battlerDef)));
    if (infoAtk == NULL || infoDef == NULL
     || TcgChallenges_GetCardWeaknessType(infoDef) == NUM_ENERGY_TYPES)
        return EFFECTIVENESS_NORMAL;

    // Mr. Mime: Dampening Shield disables Weakness on both sides.
    if (TcgSideHasPowerOnField(B_SIDE_PLAYER, 46)
     || TcgSideHasPowerOnField(B_SIDE_OPPONENT, 46))
        return EFFECTIVENESS_NORMAL;

    // Metapod: Green Shield ignores Weakness while it is Grass-typed.
    atkSide = GetBattlerSide(battlerAtk);
    defSide = GetBattlerSide(battlerDef);
    if (TcgSideHasPowerOnField(defSide, 4)
     && TcgSlotEffectiveType(defSide, 0) == ENERGY_GRASS)
        return EFFECTIVENESS_NORMAL;

    atkType = TcgSlotEffectiveType(atkSide, 0);
    return (atkType == TcgChallenges_GetCardWeaknessType(infoDef))
        ? EFFECTIVENESS_SUPER_EFFECTIVE : EFFECTIVENESS_NORMAL;
}

static u32 CheckTypeEffectiveness(enum BattlerId battlerAtk, enum BattlerId battlerDef)
{
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        return CheckTcgWeaknessEffectiveness(battlerAtk, battlerDef);

    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battlerAtk][4]);
    struct BattleContext ctx = {0};
    ctx.battlerAtk = battlerAtk;
    ctx.battlerDef = battlerDef;
    ctx.move = moveInfo->moves[gMoveSelectionCursor[battlerAtk]];
    ctx.moveType = CheckDynamicMoveType(GetBattlerMon(battlerAtk), ctx.move, battlerAtk, MON_IN_BATTLE);
    ctx.updateFlags = FALSE;
    ctx.abilityAtk = GetBattlerAbility(battlerAtk);
    ctx.abilityDef = GetBattlerAbility(battlerDef);
    ctx.holdEffectAtk = GetBattlerHoldEffect(battlerAtk);
    ctx.holdEffectDef = GetBattlerHoldEffect(battlerDef);

    uq4_12_t modifier = CalcTypeEffectivenessMultiplier(&ctx);

    if (!ShouldShowTypeEffectiveness(battlerDef))
        return EFFECTIVENESS_CANNOT_VIEW;

    if (modifier == UQ_4_12(0.0))
        return EFFECTIVENESS_NO_EFFECT; // No effect
    else if (modifier <= UQ_4_12(0.5))
        return EFFECTIVENESS_NOT_VERY_EFFECTIVE; // Not very effective
    else if (modifier >= UQ_4_12(2.0))
        return EFFECTIVENESS_SUPER_EFFECTIVE; // Super effective
    return EFFECTIVENESS_NORMAL; // Normal effectiveness
}

static u32 CheckTargetTypeEffectiveness(enum BattlerId battler)
{
    enum BattlerId battlerFoe = BATTLE_OPPOSITE(battler);
    u32 foeEffectiveness = CheckTypeEffectiveness(battler, battlerFoe);

    if (IsDoubleBattle())
    {
        enum BattlerId partnerFoe = BATTLE_PARTNER(battlerFoe);
        u32 partnerFoeEffectiveness = CheckTypeEffectiveness(battler, partnerFoe);
        if (!IsBattlerAlive(battlerFoe))
            return partnerFoeEffectiveness;
        if (IsBattlerAlive(battlerFoe) && IsBattlerAlive(partnerFoe)
         && partnerFoeEffectiveness > foeEffectiveness)
            return partnerFoeEffectiveness;
    }
    return foeEffectiveness; // fallthrough for any other circumstance
}

static const u8 *GetMoveEffectivenessIcon(u32 foeEffectiveness)
{
    static const u8 noIcon[] =  _("");
    static const u8 effectiveIcon[] =  _("{CIRCLE_HOLLOW}");
    static const u8 superEffectiveIcon[] =  _("{COLOR_HIGHLIGHT_SHADOW 6 14 0}{CIRCLE_DOT}");
    static const u8 notVeryEffectiveIcon[] =  _("{COLOR_HIGHLIGHT_SHADOW 3 14 4}{TRIANGLE}");
    static const u8 immuneIcon[] =  _("{COLOR_HIGHLIGHT_SHADOW 1 14 2}{BIG_MULT_X}");

    switch (foeEffectiveness)
    {
    case EFFECTIVENESS_SUPER_EFFECTIVE:
        return superEffectiveIcon;
    case EFFECTIVENESS_NOT_VERY_EFFECTIVE:
        return notVeryEffectiveIcon;
    case EFFECTIVENESS_NO_EFFECT:
        return immuneIcon;
    case EFFECTIVENESS_NORMAL:
        return effectiveIcon;
    default:
    case EFFECTIVENESS_CANNOT_VIEW:
        return noIcon;
    }
}

static void MoveSelectionDisplayMoveEffectiveness(u32 foeEffectiveness, enum BattlerId battler)
{
    struct ChooseMoveStruct *moveInfo;
    u8 *txtPtr;

    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        // TCG shows the indicator next to DAMAGE/ in the lower info line.
        MoveSelectionDisplayMoveType(battler);
        return;
    }

    moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    txtPtr = StringCopy(gDisplayedStringBattle, gText_MoveInterfacePP);

    if (!IsBattleMoveStatus(moveInfo->moves[gMoveSelectionCursor[battler]]))
        StringCopy(txtPtr, GetMoveEffectivenessIcon(foeEffectiveness));

    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_PP);
}
