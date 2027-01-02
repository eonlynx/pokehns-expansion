// Compatibility stubs only compiled in MODE_CLASSIC_ONLY.
// TCG sources are excluded from the build; these symbols keep unreachable
// TCG hook references from breaking the classic-only link.
#include "global.h"

static volatile u8 sClassicStub0;
void AddCardToBag(void) { sClassicStub0 = 0; }
static volatile u8 sClassicStub1;
void AttachTurnEnergyToSlot(void) { sClassicStub1 = 0; }
static volatile u8 sClassicStub2;
void CanPlayerRetreatThisTurn(void) { sClassicStub2 = 0; }
static volatile u8 sClassicStub3;
void CanSideRetreatThisTurn(void) { sClassicStub3 = 0; }
static volatile u8 sClassicStub4;
void CreateTempMonFromCardId(void) { sClassicStub4 = 0; }
static volatile u8 sClassicStub5;
void DiscardEnergyFromSlot(void) { sClassicStub5 = 0; }
static volatile u8 sClassicStub6;
void DiscardEnergyTypeFromSlot(void) { sClassicStub6 = 0; }
static volatile u8 sClassicStub7;
void DrawCardForPlayer(void) { sClassicStub7 = 0; }
static volatile u8 sClassicStub8;
void ExecutePokemonPower(void) { sClassicStub8 = 0; }
static volatile u8 sClassicStub9;
void GetCardIdFromSpecies(void) { sClassicStub9 = 0; }
static volatile u8 sClassicStub10;
void GetCardQuantityInBag(void) { sClassicStub10 = 0; }
static volatile u8 sClassicStub11;
void GetDefaultDeckIndexForBox(void) { sClassicStub11 = 0; }
static volatile u8 sClassicStub12;
void GetMonCardId(void) { sClassicStub12 = 0; }
static volatile u8 sClassicStub13;
void GetTcgBestAffordableMove(void) { sClassicStub13 = 0; }
static volatile u8 sClassicStub14;
void GetTcgCardInfo(void) { sClassicStub14 = 0; }
static volatile u8 sClassicStub15;
void GetTcgEffectiveBattleCard(void) { sClassicStub15 = 0; }
static volatile u8 sClassicStub16;
void GetTcgMoveCost(void) { sClassicStub16 = 0; }
static volatile u8 sClassicStub17;
void GetTcgPlayerRetreatCost(void) { sClassicStub17 = 0; }
static volatile u8 sClassicStub18;
void GetTcgPuppetMasterHypnoSlot(void) { sClassicStub18 = 0; }
static volatile u8 sClassicStub19;
void GetTcgRetreatCost(void) { sClassicStub19 = 0; }
u8 gTcgBattleState[4] = {0};
u8 gTcgCardCount[4] = {0};
u8 gTcgCards[4] = {0};
u8 gTcgShopSourceId[4] = {0};
static volatile u8 sClassicStub20;
void HasEnoughEnergyForAttack(void) { sClassicStub20 = 0; }
static volatile u8 sClassicStub21;
void InitTcgBattleState(void) { sClassicStub21 = 0; }
static volatile u8 sClassicStub22;
void InitTcgSaveData(void) { sClassicStub22 = 0; }
static volatile u8 sClassicStub23;
void RecordDiscardedCard(void) { sClassicStub23 = 0; }
static volatile u8 sClassicStub24;
void RestorePlayerPartyAfterBattle(void) { sClassicStub24 = 0; }
static volatile u8 sClassicStub25;
void RunPokemonCheckup(void) { sClassicStub25 = 0; }
static volatile u8 sClassicStub26;
void SaveBoxesToCustomDecks(void) { sClassicStub26 = 0; }
static volatile u8 sClassicStub27;
void SwapSlotEnergies(void) { sClassicStub27 = 0; }
static volatile u8 sClassicStub28;
void SyncBattlerStructFromPartyMon(void) { sClassicStub28 = 0; }
static volatile u8 sClassicStub29;
void SyncTcgPokedexFlags(void) { sClassicStub29 = 0; }
static volatile u8 sClassicStub30;
void Tcg_CountCardInCustomDeckBox(void) { sClassicStub30 = 0; }
static volatile u8 sClassicStub31;
void Tcg_HandleFaintedMonActions(void) { sClassicStub31 = 0; }
static volatile u8 sClassicStub32;
void Tcg_IsWildBattle(void) { sClassicStub32 = 0; }
static volatile u8 sClassicStub33;
void Tcg_ShowBattlerText(void) { sClassicStub33 = 0; }
static volatile u8 sClassicStub34;
void Tcg_ShowWildVictory(void) { sClassicStub34 = 0; }
u8 TCG_TEXT_A_CARD[4] = {0};
u8 TCG_TEXT_ABILITY_DISABLED_PREFIX[4] = {0};
u8 TCG_TEXT_ABILITY_PREFIX[4] = {0};
u8 TCG_TEXT_ASLEEP[4] = {0};
u8 TCG_TEXT_ATTACHED[4] = {0};
u8 TCG_TEXT_ATTACK_ASLEEP[4] = {0};
u8 TCG_TEXT_ATTACK_PARALYZED[4] = {0};
u8 TCG_TEXT_BATTLE_DRAW[4] = {0};
u8 TCG_TEXT_BENCH_CANNOT_ATTACK[4] = {0};
u8 TCG_TEXT_BENCH_EMPTY[4] = {0};
u8 TCG_TEXT_BENCH_FULL[4] = {0};
u8 TCG_TEXT_BENCH_OCCUPIED[4] = {0};
u8 TCG_TEXT_BENCH_SNIPER_PROMPT[4] = {0};
u8 TCG_TEXT_CANNOT_EVOLVE_INTO_SUFFIX[4] = {0};
u8 TCG_TEXT_CANNOT_EVOLVE_TARGET[4] = {0};
u8 TCG_TEXT_CANNOT_RETREAT[4] = {0};
u8 TCG_TEXT_CARD_PLAY_FAILED[4] = {0};
u8 TCG_TEXT_CHOOSE_FOE_PKMN[4] = {0};
u8 TCG_TEXT_CHOOSE_NEW_ACTIVE[4] = {0};
u8 TCG_TEXT_CHOOSE_PKMN[4] = {0};
u8 TCG_TEXT_COIN_FLIP_PREFIX[4] = {0};
u8 TCG_TEXT_COIN_MULTI_SUFFIX[4] = {0};
u8 TCG_TEXT_CONFUSED[4] = {0};
u8 TCG_TEXT_CURED_BURN[4] = {0};
u8 TCG_TEXT_DAMAGE_PREFIX[4] = {0};
u8 TCG_TEXT_DISABLED_PREFIX[4] = {0};
u8 TCG_TEXT_DO[4] = {0};
u8 TCG_TEXT_END_TURN_CONFIRM[4] = {0};
u8 TCG_TEXT_ENERGY_ALREADY[4] = {0};
u8 TCG_TEXT_ENERGY_TO[4] = {0};
u8 TCG_TEXT_EVOLVE_ALREADY[4] = {0};
u8 TCG_TEXT_EVOLVE_FIRST_TURN[4] = {0};
u8 TCG_TEXT_EVOLVE_LIMIT_BLOCKED[4] = {0};
u8 TCG_TEXT_EVOLVE_POWER_BLOCKED[4] = {0};
u8 TCG_TEXT_EVOLVE_SAME_TURN[4] = {0};
u8 TCG_TEXT_FOE_MOVES[4] = {0};
u8 TCG_TEXT_HAND_MOVES[4] = {0};
u8 TCG_TEXT_HEAL_TARGET_PROMPT[4] = {0};
u8 TCG_TEXT_INTRO_CHOOSE_BASIC[4] = {0};
u8 TCG_TEXT_INTRO_DRAW_TRAINER[4] = {0};
u8 TCG_TEXT_INTRO_DRAW_WILD[4] = {0};
u8 TCG_TEXT_INTRO_FIRST_OPPONENT[4] = {0};
u8 TCG_TEXT_INTRO_FIRST_PLAYER[4] = {0};
u8 TCG_TEXT_INTRO_FIRST_WILD[4] = {0};
u8 TCG_TEXT_MOVE_BLOCKED[4] = {0};
u8 TCG_TEXT_MUST_CHOOSE_ACTIVE[4] = {0};
u8 TCG_TEXT_MUST_PLACE_ACTIVE[4] = {0};
u8 TCG_TEXT_NO_ACTIVE[4] = {0};
u8 TCG_TEXT_NO_BENCH[4] = {0};
u8 TCG_TEXT_NO_EFFECT[4] = {0};
u8 TCG_TEXT_NO_ENERGY_AVAILABLE[4] = {0};
u8 TCG_TEXT_NO_PKMN_EVOLVE[4] = {0};
u8 TCG_TEXT_NOT_ENOUGH_ENERGY[4] = {0};
u8 TCG_TEXT_PARALYZED[4] = {0};
u8 TCG_TEXT_PASSIVE_POWER[4] = {0};
u8 TCG_TEXT_POISONED[4] = {0};
u8 TCG_TEXT_POWER_ALREADY[4] = {0};
u8 TCG_TEXT_POWER_BLOCKED_GLOBAL[4] = {0};
u8 TCG_TEXT_POWER_BLOCKED_STATUS[4] = {0};
u8 TCG_TEXT_POWER_POSSESSIVE[4] = {0};
u8 TCG_TEXT_POWER_SUFFIX[4] = {0};
u8 TCG_TEXT_POWER_TARGET_INVALID[4] = {0};
u8 TCG_TEXT_POWER_TARGET_PROMPT[4] = {0};
u8 TCG_TEXT_PROMOTE_CONFIRM_PREFIX[4] = {0};
u8 TCG_TEXT_PROMOTE_CONFIRM_SUFFIX[4] = {0};
u8 TCG_TEXT_RETREAT_ALREADY[4] = {0};
u8 TCG_TEXT_RETREAT_CHOOSE_BENCH[4] = {0};
u8 TCG_TEXT_RETREAT_DESCRIPTION[4] = {0};
u8 TCG_TEXT_RETREAT_LABEL[4] = {0};
u8 TCG_TEXT_SELECT_PKMN[4] = {0};
u8 TCG_TEXT_TRAINER_GENERIC[4] = {0};
u8 TCG_TEXT_TURN1_NO_ATTACK[4] = {0};
u8 TCG_TEXT_TURN1_NO_ENERGY[4] = {0};
u8 TCG_TEXT_TURN1_NO_ENERGY_MSG[4] = {0};
u8 TCG_TEXT_WHAT_WILL[4] = {0};
u8 TCG_TEXT_WHERE_SHOULD_PREFIX[4] = {0};
u8 TCG_TEXT_WHERE_SHOULD_SUFFIX[4] = {0};
u8 TCG_TEXT_WHO_EVOLVE_PREFIX[4] = {0};
u8 TCG_TEXT_WHO_EVOLVE_SUFFIX[4] = {0};
u8 TCG_TEXT_WILD_CONFIRM_PREFIX[4] = {0};
u8 TCG_TEXT_WILD_CONFIRM_SUFFIX[4] = {0};
static volatile u8 sClassicStub35;
void TcgAbilityIcon_DrawToWindow(void) { sClassicStub35 = 0; }
static volatile u8 sClassicStub36;
void TcgAnim_AbortAndReset(void) { sClassicStub36 = 0; }
static volatile u8 sClassicStub37;
void TcgAnim_EnsureActiveVisible(void) { sClassicStub37 = 0; }
static volatile u8 sClassicStub38;
void TcgAnim_IsBusy(void) { sClassicStub38 = 0; }
static volatile u8 sClassicStub39;
void TcgAnim_RequestPairWithArg(void) { sClassicStub39 = 0; }
static volatile u8 sClassicStub40;
void TcgAnim_Reset(void) { sClassicStub40 = 0; }
static volatile u8 sClassicStub41;
void TcgAnim_RestoreBattleLayerForAnimation(void) { sClassicStub41 = 0; }
static volatile u8 sClassicStub42;
void TcgAnim_RestoreBattleVisuals(void) { sClassicStub42 = 0; }
static volatile u8 sClassicStub43;
void TcgAnim_StartTablePair(void) { sClassicStub43 = 0; }
static volatile u8 sClassicStub44;
void TcgApplyPendingSwitchDamage(void) { sClassicStub44 = 0; }
static volatile u8 sClassicStub45;
void TcgAttackRules_ApplyPost(void) { sClassicStub45 = 0; }
static volatile u8 sClassicStub46;
void TcgAttackRules_ModifyDamage(void) { sClassicStub46 = 0; }
static volatile u8 sClassicStub47;
void TcgBattle_NormalizeFormat(void) { sClassicStub47 = 0; }
static volatile u8 sClassicStub48;
void TcgBattlerVisual_HoldSwitchAfterReturn(void) { sClassicStub48 = 0; }
static volatile u8 sClassicStub49;
void TcgBattlerVisual_IsSwitchHeld(void) { sClassicStub49 = 0; }
static volatile u8 sClassicStub50;
void TcgBattlerVisual_ReleaseSwitch(void) { sClassicStub50 = 0; }
static volatile u8 sClassicStub51;
void TcgBattlerVisual_Settle(void) { sClassicStub51 = 0; }
static volatile u8 sClassicStub52;
void TcgBattleUi_ActivateBattleBackdrop(void) { sClassicStub52 = 0; }
static volatile u8 sClassicStub53;
void TcgBattleUi_ActivateBattleBackdropForIntro(void) { sClassicStub53 = 0; }
static volatile u8 sClassicStub54;
void TcgBattleUi_BeginClassicCaptureEpilogue(void) { sClassicStub54 = 0; }
static volatile u8 sClassicStub55;
void TcgBattleUi_BounceBallMenuIcon(void) { sClassicStub55 = 0; }
static volatile u8 sClassicStub56;
void TcgBattleUi_ClearYesNoWindow(void) { sClassicStub56 = 0; }
static volatile u8 sClassicStub57;
void TcgBattleUi_CloseBoard(void) { sClassicStub57 = 0; }
static volatile u8 sClassicStub58;
void TcgBattleUi_CloseCard(void) { sClassicStub58 = 0; }
static volatile u8 sClassicStub59;
void TcgBattleUi_CloseCardAnimated(void) { sClassicStub59 = 0; }
static volatile u8 sClassicStub60;
void TcgBattleUi_CloseCardMoveInfo(void) { sClassicStub60 = 0; }
static volatile u8 sClassicStub61;
void TcgBattleUi_DrawYesNoChoice(void) { sClassicStub61 = 0; }
static volatile u8 sClassicStub62;
void TcgBattleUi_FlushCardDraw(void) { sClassicStub62 = 0; }
static volatile u8 sClassicStub63;
void TcgBattleUi_FlushCardTilemap(void) { sClassicStub63 = 0; }
static volatile u8 sClassicStub64;
void TcgBattleUi_GetBenchPatternHofs(void) { sClassicStub64 = 0; }
static volatile u8 sClassicStub65;
void TcgBattleUi_GetBenchPatternVofs(void) { sClassicStub65 = 0; }
static volatile u8 sClassicStub66;
void TcgBattleUi_GetBenchSlotCenterX(void) { sClassicStub66 = 0; }
static volatile u8 sClassicStub67;
void TcgBattleUi_GetBenchSlotCenterY(void) { sClassicStub67 = 0; }
static volatile u8 sClassicStub68;
void TcgBattleUi_GetCardAction(void) { sClassicStub68 = 0; }
static volatile u8 sClassicStub69;
void TcgBattleUi_GetCardActionCount(void) { sClassicStub69 = 0; }
static volatile u8 sClassicStub70;
void TcgBattleUi_GetCardFocusKind(void) { sClassicStub70 = 0; }
static volatile u8 sClassicStub71;
void TcgBattleUi_GetCardMove(void) { sClassicStub71 = 0; }
static volatile u8 sClassicStub72;
void TcgBattleUi_GetCardMoveCount(void) { sClassicStub72 = 0; }
static volatile u8 sClassicStub73;
void TcgBattleUi_GetCardSlideVOFS(void) { sClassicStub73 = 0; }
static volatile u8 sClassicStub74;
void TcgBattleUi_GetCardViewSide(void) { sClassicStub74 = 0; }
static volatile u8 sClassicStub75;
void TcgBattleUi_GetCardViewSlot(void) { sClassicStub75 = 0; }
static volatile u8 sClassicStub76;
void TcgBattleUi_GetFocus(void) { sClassicStub76 = 0; }
static volatile u8 sClassicStub77;
void TcgBattleUi_GetMessageBoxRect(void) { sClassicStub77 = 0; }
static volatile u8 sClassicStub78;
void TcgBattleUi_GetMessageTextX(void) { sClassicStub78 = 0; }
static volatile u8 sClassicStub79;
void TcgBattleUi_HideSelectionCursor(void) { sClassicStub79 = 0; }
static volatile u8 sClassicStub80;
void TcgBattleUi_IsBattleBackdropActive(void) { sClassicStub80 = 0; }
static volatile u8 sClassicStub81;
void TcgBattleUi_IsBenchPatternActive(void) { sClassicStub81 = 0; }
static volatile u8 sClassicStub82;
void TcgBattleUi_IsBoardActive(void) { sClassicStub82 = 0; }
static volatile u8 sClassicStub83;
void TcgBattleUi_IsCardActionEnabled(void) { sClassicStub83 = 0; }
static volatile u8 sClassicStub84;
void TcgBattleUi_IsCardClosing(void) { sClassicStub84 = 0; }
static volatile u8 sClassicStub85;
void TcgBattleUi_IsCardMoveInfoOpen(void) { sClassicStub85 = 0; }
static volatile u8 sClassicStub86;
void TcgBattleUi_IsCardMoveMode(void) { sClassicStub86 = 0; }
static volatile u8 sClassicStub87;
void TcgBattleUi_IsCardOpen(void) { sClassicStub87 = 0; }
static volatile u8 sClassicStub88;
void TcgBattleUi_IsCardRaiseAnimating(void) { sClassicStub88 = 0; }
static volatile u8 sClassicStub89;
void TcgBattleUi_IsClassicCaptureEpilogue(void) { sClassicStub89 = 0; }
static volatile u8 sClassicStub90;
void TcgBattleUi_IsShiftedBattle(void) { sClassicStub90 = 0; }
static volatile u8 sClassicStub91;
void TcgBattleUi_LoadCardPalette(void) { sClassicStub91 = 0; }
static volatile u8 sClassicStub92;
void TcgBattleUi_MarkBagMenuOpened(void) { sClassicStub92 = 0; }
static volatile u8 sClassicStub93;
void TcgBattleUi_MessageUnderlayNeedsBottomClip(void) { sClassicStub93 = 0; }
static volatile u8 sClassicStub94;
void TcgBattleUi_MoveCardFocus(void) { sClassicStub94 = 0; }
static volatile u8 sClassicStub95;
void TcgBattleUi_MoveFocus(void) { sClassicStub95 = 0; }
static volatile u8 sClassicStub96;
void TcgBattleUi_MoveFocusToEndTurn(void) { sClassicStub96 = 0; }
static volatile u8 sClassicStub97;
void TcgBattleUi_OpenBoard(void) { sClassicStub97 = 0; }
static volatile u8 sClassicStub1004;
void TcgBattleUi_SetFocus(void) { sClassicStub1004 = 0; }
static volatile u8 sClassicStub98;
void TcgBattleUi_OpenCard(void) { sClassicStub98 = 0; }
static volatile u8 sClassicStub99;
void TcgBattleUi_OpenCardImmediate(void) { sClassicStub99 = 0; }
static volatile u8 sClassicStub100;
void TcgBattleUi_PreloadBattleStart(void) { sClassicStub100 = 0; }
static volatile u8 sClassicStub101;
void TcgBattleUi_PrepareCardViewAfterMenu(void) { sClassicStub101 = 0; }
static volatile u8 sClassicStub102;
void TcgBattleUi_ReapplyCardDimToPalette(void) { sClassicStub102 = 0; }
static volatile u8 sClassicStub103;
void TcgBattleUi_Refresh(void) { sClassicStub103 = 0; }
static volatile u8 sClassicStub104;
void TcgBattleUi_Reset(void) { sClassicStub104 = 0; }
static volatile u8 sClassicStub105;
void TcgBattleUi_ResetForMenu(void) { sClassicStub105 = 0; }
static volatile u8 sClassicStub106;
void TcgBattleUi_ResumeCardView(void) { sClassicStub106 = 0; }
static volatile u8 sClassicStub107;
void TcgBattleUi_RevealGeneratedEnergy(void) { sClassicStub107 = 0; }
static volatile u8 sClassicStub108;
void TcgBattleUi_SetBallMenuArrows(void) { sClassicStub108 = 0; }
static volatile u8 sClassicStub109;
void TcgBattleUi_SetCardActionEnabled(void) { sClassicStub109 = 0; }
static volatile u8 sClassicStub110;
void TcgBattleUi_SetCardActions(void) { sClassicStub110 = 0; }
static volatile u8 sClassicStub111;
void TcgBattleUi_SetCardMoveMode(void) { sClassicStub111 = 0; }
static volatile u8 sClassicStub112;
void TcgBattleUi_SetYesNoCursor(void) { sClassicStub112 = 0; }
static volatile u8 sClassicStub113;
void TcgBattleUi_ShouldShowBoardAfterMenu(void) { sClassicStub113 = 0; }
static volatile u8 sClassicStub114;
void TcgBattleUi_ShowSelectionCursor(void) { sClassicStub114 = 0; }
static volatile u8 sClassicStub115;
void TcgBattleUi_TickMessageWindow(void) { sClassicStub115 = 0; }
static volatile u8 sClassicStub116;
void TcgBattleUi_ToggleCardMoveInfo(void) { sClassicStub116 = 0; }
static volatile u8 sClassicStub117;
void TcgBattleUi_UpdateBlend(void) { sClassicStub117 = 0; }
static volatile u8 sClassicStub118;
void TcgBenchSniper_Apply(void) { sClassicStub118 = 0; }
static volatile u8 sClassicStub119;
void TcgBenchSniper_Begin(void) { sClassicStub119 = 0; }
static volatile u8 sClassicStub120;
void TcgBenchSniper_Clear(void) { sClassicStub120 = 0; }
static volatile u8 sClassicStub121;
void TcgBenchSniper_FindFirstTarget(void) { sClassicStub121 = 0; }
static volatile u8 sClassicStub122;
void TcgBenchSniper_GetTarget(void) { sClassicStub122 = 0; }
static volatile u8 sClassicStub123;
void TcgBenchSniper_HasLegalTarget(void) { sClassicStub123 = 0; }
static volatile u8 sClassicStub124;
void TcgBenchSniper_IsConfirmed(void) { sClassicStub124 = 0; }
static volatile u8 sClassicStub125;
void TcgBenchSniper_IsPending(void) { sClassicStub125 = 0; }
static volatile u8 sClassicStub126;
void TcgBenchSniper_IsValidTarget(void) { sClassicStub126 = 0; }
static volatile u8 sClassicStub127;
void TcgBenchSniper_SetTarget(void) { sClassicStub127 = 0; }
static volatile u8 sClassicStub128;
void TcgBenchUi_GetSlotLayout(void) { sClassicStub128 = 0; }
static volatile u8 sClassicStub129;
void TcgBenchUi_HideActionCursor(void) { sClassicStub129 = 0; }
static volatile u8 sClassicStub130;
void TcgBenchUi_HideSelection(void) { sClassicStub130 = 0; }
static volatile u8 sClassicStub131;
void TcgBenchUi_Reset(void) { sClassicStub131 = 0; }
static volatile u8 sClassicStub132;
void TcgBenchUi_SetPriority(void) { sClassicStub132 = 0; }
static volatile u8 sClassicStub133;
void TcgCard_BuildMemoText(void) { sClassicStub133 = 0; }
static volatile u8 sClassicStub134;
void TcgCard_GetDescriptionText(void) { sClassicStub134 = 0; }
static volatile u8 sClassicStub135;
void TcgCard_GetName(void) { sClassicStub135 = 0; }
static volatile u8 sClassicStub136;
void TcgCard_IsItemPokemon(void) { sClassicStub136 = 0; }
static volatile u8 sClassicStub137;
void TcgCard_IsTrainerLike(void) { sClassicStub137 = 0; }
static volatile u8 sClassicStub138;
void TcgCard_SetHp(void) { sClassicStub138 = 0; }
static volatile u8 sClassicStub139;
void TcgCardIcon_CreateCardArtSprite(void) { sClassicStub139 = 0; }
static volatile u8 sClassicStub140;
void TcgCardIcon_CreateHandSprite(void) { sClassicStub140 = 0; }
static volatile u8 sClassicStub141;
void TcgCardIcon_CreateSprite(void) { sClassicStub141 = 0; }
static volatile u8 sClassicStub142;
void TcgCardIcon_DestroyCardArtSprite(void) { sClassicStub142 = 0; }
static volatile u8 sClassicStub143;
void TcgCardIcon_DestroySprite(void) { sClassicStub143 = 0; }
static volatile u8 sClassicStub144;
void TcgCardIcon_FreeSharedItemPalette(void) { sClassicStub144 = 0; }
static volatile u8 sClassicStub145;
void TcgCardIcon_GetSharedItemPalette(void) { sClassicStub145 = 0; }
static volatile u8 sClassicStub146;
void TcgCardRaise_Begin(void) { sClassicStub146 = 0; }
static volatile u8 sClassicStub147;
void TcgCardRaise_FlushTilemap(void) { sClassicStub147 = 0; }
static volatile u8 sClassicStub148;
void TcgCardRaise_Reset(void) { sClassicStub148 = 0; }
static volatile u8 sClassicStub149;
void TcgCardRaise_ResolveVOFS(void) { sClassicStub149 = 0; }
static volatile u8 sClassicStub150;
void TcgCardRaise_Tick(void) { sClassicStub150 = 0; }
static volatile u8 sClassicStub151;
void TcgCardView_BuildMoveInfoLines(void) { sClassicStub151 = 0; }
static volatile u8 sClassicStub152;
void TcgCardView_BuildRows(void) { sClassicStub152 = 0; }
static volatile u8 sClassicStub153;
void TcgCardView_DrawCostWindow(void) { sClassicStub153 = 0; }
static volatile u8 sClassicStub154;
void TcgCardView_DrawSmallCostWindow(void) { sClassicStub154 = 0; }
static volatile u8 sClassicStub155;
void TcgCardView_LoadPalette(void) { sClassicStub155 = 0; }
static volatile u8 sClassicStub156;
void TcgCardView_SplitCardName(void) { sClassicStub156 = 0; }
static volatile u8 sClassicStub157;
void TcgChallenge_ApplyMirrorThief(void) { sClassicStub157 = 0; }
static volatile u8 sClassicStub158;
void TcgChallenge_ApplyNuzlockeLosses(void) { sClassicStub158 = 0; }
static volatile u8 sClassicStub159;
void TcgChallenges_CanEvolveCard(void) { sClassicStub159 = 0; }
static volatile u8 sClassicStub160;
void TcgChallenges_GetAttackCost(void) { sClassicStub160 = 0; }
static volatile u8 sClassicStub161;
void TcgChallenges_GetAttackDamage(void) { sClassicStub161 = 0; }
static volatile u8 sClassicStub162;
void TcgChallenges_GetAttackDescription(void) { sClassicStub162 = 0; }
static volatile u8 sClassicStub163;
void TcgChallenges_GetAttackMove(void) { sClassicStub163 = 0; }
static volatile u8 sClassicStub164;
void TcgChallenges_GetAttackName(void) { sClassicStub164 = 0; }
static volatile u8 sClassicStub165;
void TcgChallenges_GetAttackRule(void) { sClassicStub165 = 0; }
static volatile u8 sClassicStub166;
void TcgChallenges_GetCardEnergyType(void) { sClassicStub166 = 0; }
static volatile u8 sClassicStub167;
void TcgChallenges_GetCardPowerDescription(void) { sClassicStub167 = 0; }
static volatile u8 sClassicStub168;
void TcgChallenges_GetCardPowerId(void) { sClassicStub168 = 0; }
static volatile u8 sClassicStub169;
void TcgChallenges_GetCardPowerName(void) { sClassicStub169 = 0; }
static volatile u8 sClassicStub170;
void TcgChallenges_GetCardWeaknessType(void) { sClassicStub170 = 0; }
static volatile u8 sClassicStub171;
void TcgChallenges_IsAttackBenchOnly(void) { sClassicStub171 = 0; }
static volatile u8 sClassicStub172;
void TcgChallenges_IsEvolutionMatch(void) { sClassicStub172 = 0; }
static volatile u8 sClassicStub173;
void TcgClampHandState(void) { sClassicStub173 = 0; }
static volatile u8 sClassicStub174;
void TcgCoinFlip(void) { sClassicStub174 = 0; }
static volatile u8 sClassicStub175;
void TcgCoinFlipDeferred(void) { sClassicStub175 = 0; }
static volatile u8 sClassicStub176;
void TcgCopyDefaultDeckToCustomDeck(void) { sClassicStub176 = 0; }
static volatile u8 sClassicStub177;
void TcgCursor_GetPalette(void) { sClassicStub177 = 0; }
static volatile u8 sClassicStub178;
void TcgCursor_LoadPalette(void) { sClassicStub178 = 0; }
static volatile u8 sClassicStub179;
void TcgCustomDeck_GetCardCount(void) { sClassicStub179 = 0; }
static volatile u8 sClassicStub180;
void TcgDebug_SetCurrentDeckWins(void) { sClassicStub180 = 0; }
static volatile u8 sClassicStub181;
void TcgEffect_FlushMessages(void) { sClassicStub181 = 0; }
static volatile u8 sClassicStub182;
void TcgEffect_ResetMessages(void) { sClassicStub182 = 0; }
static volatile u8 sClassicStub183;
void TcgEffect_ShowBenchDamage(void) { sClassicStub183 = 0; }
static volatile u8 sClassicStub184;
void TcgEffect_ShowBlind(void) { sClassicStub184 = 0; }
static volatile u8 sClassicStub185;
void TcgEffect_ShowBoost(void) { sClassicStub185 = 0; }
static volatile u8 sClassicStub186;
void TcgEffect_ShowDisable(void) { sClassicStub186 = 0; }
static volatile u8 sClassicStub187;
void TcgEffect_ShowDrawAuto(void) { sClassicStub187 = 0; }
static volatile u8 sClassicStub188;
void TcgEffect_ShowEnergyDiscard(void) { sClassicStub188 = 0; }
static volatile u8 sClassicStub189;
void TcgEffect_ShowHeal(void) { sClassicStub189 = 0; }
static volatile u8 sClassicStub190;
void TcgEffect_ShowNoEffect(void) { sClassicStub190 = 0; }
static volatile u8 sClassicStub191;
void TcgEffect_ShowSelfDamage(void) { sClassicStub191 = 0; }
static volatile u8 sClassicStub192;
void TcgEffect_ShowStatus(void) { sClassicStub192 = 0; }
static volatile u8 sClassicStub193;
void TcgEffect_ShowText(void) { sClassicStub193 = 0; }
static volatile u8 sClassicStub194;
void TcgEffect_ShowTextAuto(void) { sClassicStub194 = 0; }
static volatile u8 sClassicStub195;
void TcgEnergy_GetAnimation(void) { sClassicStub195 = 0; }
static volatile u8 sClassicStub196;
void TcgEnergy_PlayAttachAnimation(void) { sClassicStub196 = 0; }
static volatile u8 sClassicStub197;
void TcgEnergy_PlayGenerateAnimation(void) { sClassicStub197 = 0; }
static volatile u8 sClassicStub198;
void TcgEnergyCost_BuildLayout(void) { sClassicStub198 = 0; }
static volatile u8 sClassicStub199;
void TcgEnergyCost_BuildLayoutWithSize(void) { sClassicStub199 = 0; }
static volatile u8 sClassicStub200;
void TcgEnergyCost_DrawToWindow(void) { sClassicStub200 = 0; }
static volatile u8 sClassicStub201;
void TcgEnergyIcons_GetPalette(void) { sClassicStub201 = 0; }
static volatile u8 sClassicStub202;
void TcgEnergyIcons_LoadPalette(void) { sClassicStub202 = 0; }
static volatile u8 sClassicStub203;
void TcgEvolutionReward_BuildPutAwayMessage(void) { sClassicStub203 = 0; }
static volatile u8 sClassicStub204;
void TcgEvolutionReward_Complete(void) { sClassicStub204 = 0; }
static volatile u8 sClassicStub205;
void TcgEvolutionReward_HasPending(void) { sClassicStub205 = 0; }
static volatile u8 sClassicStub206;
void TcgEvolutionReward_PrepareScene(void) { sClassicStub206 = 0; }
static volatile u8 sClassicStub207;
void TcgEvoRewards_GetDebugAllowAnyRewards(void) { sClassicStub207 = 0; }
static volatile u8 sClassicStub208;
void TcgEvoRewards_SetDebugAllowAnyRewards(void) { sClassicStub208 = 0; }
static volatile u8 sClassicStub209;
void TcgField_CanPlayBasic(void) { sClassicStub209 = 0; }
static volatile u8 sClassicStub210;
void TcgField_Evolve(void) { sClassicStub210 = 0; }
static volatile u8 sClassicStub211;
void TcgField_EvolveFailureReason(void) { sClassicStub211 = 0; }
static volatile u8 sClassicStub212;
void TcgField_FindBenchSlot(void) { sClassicStub212 = 0; }
static volatile u8 sClassicStub213;
void TcgField_FindEvolveSlot(void) { sClassicStub213 = 0; }
static volatile u8 sClassicStub214;
void TcgField_PlayBasic(void) { sClassicStub214 = 0; }
static volatile u8 sClassicStub215;
void TcgField_RefreshVisuals(void) { sClassicStub215 = 0; }
static volatile u8 sClassicStub216;
void TcgField_SyncAllFromParty(void) { sClassicStub216 = 0; }
static volatile u8 sClassicStub217;
void TcgFlowGuard_Arm(void) { sClassicStub217 = 0; }
static volatile u8 sClassicStub218;
void TcgFlowGuard_Disarm(void) { sClassicStub218 = 0; }
static volatile u8 sClassicStub219;
void TcgFlowGuard_GetNoProgressFrames(void) { sClassicStub219 = 0; }
static volatile u8 sClassicStub220;
void TcgFlowGuard_Reset(void) { sClassicStub220 = 0; }
static volatile u8 sClassicStub221;
void TcgFlowGuard_SetBudget(void) { sClassicStub221 = 0; }
static volatile u8 sClassicStub222;
void TcgFlowGuard_SetStage(void) { sClassicStub222 = 0; }
static volatile u8 sClassicStub223;
void TcgFlowGuard_Update(void) { sClassicStub223 = 0; }
static volatile u8 sClassicStub224;
void TcgForceSwitchSide(void) { sClassicStub224 = 0; }
static volatile u8 sClassicStub225;
void TcgFormatCardCode(void) { sClassicStub225 = 0; }
static volatile u8 sClassicStub226;
void TcgFormatCardCodeName(void) { sClassicStub226 = 0; }
static volatile u8 sClassicStub227;
void TcgFormatCardText(void) { sClassicStub227 = 0; }
static volatile u8 sClassicStub228;
void TcgHand_GetCard(void) { sClassicStub228 = 0; }
static volatile u8 sClassicStub229;
void TcgHand_GetCount(void) { sClassicStub229 = 0; }
static volatile u8 sClassicStub230;
void TcgHand_InsertCard(void) { sClassicStub230 = 0; }
static volatile u8 sClassicStub231;
void TcgHand_RemoveAt(void) { sClassicStub231 = 0; }
static volatile u8 sClassicStub232;
void TcgHand_RepairOpeningHand(void) { sClassicStub232 = 0; }
static volatile u8 sClassicStub233;
void TcgHandleDirectFaints(void) { sClassicStub233 = 0; }
static volatile u8 sClassicStub234;
void TcgHandleManualRetreatTriggers(void) { sClassicStub234 = 0; }
static volatile u8 sClassicStub235;
void TcgHns_Script_BuyPack(void) { sClassicStub235 = 0; }
static volatile u8 sClassicStub236;
void TcgHns_Script_ClaimStarterPack(void) { sClassicStub236 = 0; }
static volatile u8 sClassicStub238;
void TcgHns_Script_DescribePack(void) { sClassicStub238 = 0; }
static volatile u8 sClassicStub239;
void TcgHns_Script_IsModeActive(void) { sClassicStub239 = 0; }
static volatile u8 sClassicStub240;
void TcgHns_Script_IsPokecenterBlocked(void) { sClassicStub240 = 0; }
static volatile u8 sClassicStub241;
void TcgHns_Script_OnGymVictory(void) { sClassicStub241 = 0; }
static volatile u8 sClassicStub242;
void TcgHns_Script_OnRivalEncounter(void) { sClassicStub242 = 0; }
static volatile u8 sClassicStub243;
void TcgHns_Script_OpenDeckPc(void) { sClassicStub243 = 0; }
static volatile u8 sClassicStub244;
void TcgHns_Script_OpenNurseQuickSwapMenu(void) { sClassicStub244 = 0; }
static volatile u8 sClassicStub245;
void TcgHns_Script_ResolveTcgItemVar(void) { sClassicStub245 = 0; }
static volatile u8 sClassicStub246;
void TcgHns_Script_SetQuickSwapCurrent(void) { sClassicStub246 = 0; }
static volatile u8 sClassicStub247;
void TcgHns_Script_SetTcgShopSource(void) { sClassicStub247 = 0; }
static volatile u8 sClassicStub248;
void TcgHns_Script_StartAdventure(void) { sClassicStub248 = 0; }
static volatile u8 sClassicStub249;
void TcgHpAnim_IsAnimating(void) { sClassicStub249 = 0; }
static volatile u8 sClassicStub250;
void TcgHpAnim_Reset(void) { sClassicStub250 = 0; }
static volatile u8 sClassicStub251;
void TcgMessage_ArmAutoPrintHold(void) { sClassicStub251 = 0; }
static volatile u8 sClassicStub252;
void TcgMessage_AutoPrintStillHolding(void) { sClassicStub252 = 0; }
static volatile u8 sClassicStub253;
void TcgMessage_BuildEnergyGenerated(void) { sClassicStub253 = 0; }
static volatile u8 sClassicStub254;
void TcgMessage_BuildOpponentEvolve(void) { sClassicStub254 = 0; }
static volatile u8 sClassicStub255;
void TcgMessage_BuildOpponentPlace(void) { sClassicStub255 = 0; }
static volatile u8 sClassicStub256;
void TcgMessage_BuildOpponentPlay(void) { sClassicStub256 = 0; }
static volatile u8 sClassicStub257;
void TcgMessage_BuildOpponentRetreat(void) { sClassicStub257 = 0; }
static volatile u8 sClassicStub258;
void TcgMessage_BuildOpponentSentOut(void) { sClassicStub258 = 0; }
static volatile u8 sClassicStub259;
void TcgMessage_BuildOpponentTrainerResult(void) { sClassicStub259 = 0; }
static volatile u8 sClassicStub260;
void TcgMessage_BuildPlayerPlace(void) { sClassicStub260 = 0; }
static volatile u8 sClassicStub261;
void TcgMessage_BuildPlayerPlay(void) { sClassicStub261 = 0; }
static volatile u8 sClassicStub262;
void TcgMessage_BuildPlayerRetreat(void) { sClassicStub262 = 0; }
static volatile u8 sClassicStub263;
void TcgMessage_BuildPlayerTrainerResult(void) { sClassicStub263 = 0; }
static volatile u8 sClassicStub264;
void TcgMessage_GetSideName(void) { sClassicStub264 = 0; }
static volatile u8 sClassicStub265;
void TcgMessage_GetSlotName(void) { sClassicStub265 = 0; }
static volatile u8 sClassicStub266;
void TcgMessage_IsBusy(void) { sClassicStub266 = 0; }
static volatile u8 sClassicStub267;
void TcgMessage_IsBusyRaw(void) { sClassicStub267 = 0; }
static volatile u8 sClassicStub268;
void TcgMessage_IsPrinting(void) { sClassicStub268 = 0; }
static volatile u8 sClassicStub269;
void TcgMessage_IsWaitingForInput(void) { sClassicStub269 = 0; }
static volatile u8 sClassicStub270;
void TcgMessage_PrepareWindow(void) { sClassicStub270 = 0; }
static volatile u8 sClassicStub271;
void TcgMessage_Print(void) { sClassicStub271 = 0; }
static volatile u8 sClassicStub272;
void TcgMessage_PrintManual(void) { sClassicStub272 = 0; }
static volatile u8 sClassicStub273;
void TcgMessage_Reset(void) { sClassicStub273 = 0; }
static volatile u8 sClassicStub274;
void TcgMessage_ResetForBattleEnd(void) { sClassicStub274 = 0; }
static volatile u8 sClassicStub275;
void TcgMessage_Show(void) { sClassicStub275 = 0; }
static volatile u8 sClassicStub276;
void TcgMessage_ShowWait(void) { sClassicStub276 = 0; }
static volatile u8 sClassicStub277;
void TcgMessage_SuspendForFullScreenView(void) { sClassicStub277 = 0; }
static volatile u8 sClassicStub278;
void TcgMon_IsCardMon(void) { sClassicStub278 = 0; }
static volatile u8 sClassicStub279;
void TcgMove_CanUse(void) { sClassicStub279 = 0; }
static volatile u8 sClassicStub280;
void TcgMove_GetBattleScript(void) { sClassicStub280 = 0; }
static volatile u8 sClassicStub281;
void TcgMove_GetCardEffect(void) { sClassicStub281 = 0; }
static volatile u8 sClassicStub282;
void TcgMove_GetCardMoveName(void) { sClassicStub282 = 0; }
static volatile u8 sClassicStub283;
void TcgMove_GetCardMoveSlot(void) { sClassicStub283 = 0; }
static volatile u8 sClassicStub284;
void TcgMove_HasTcgEffect(void) { sClassicStub284 = 0; }
static volatile u8 sClassicStub285;
void TcgMove_IsCardMove(void) { sClassicStub285 = 0; }
static volatile u8 sClassicStub286;
void TcgMove_IsDamaging(void) { sClassicStub286 = 0; }
static volatile u8 sClassicStub287;
void TcgMove_UsesCardEffect(void) { sClassicStub287 = 0; }
static volatile u8 sClassicStub288;
void TcgOpponentHandAdd(void) { sClassicStub288 = 0; }
static volatile u8 sClassicStub289;
void TcgPokedex_MarkOwnedCard(void) { sClassicStub289 = 0; }
static volatile u8 sClassicStub290;
void TcgPower_BuildSelectionList(void) { sClassicStub290 = 0; }
static volatile u8 sClassicStub291;
void TcgPower_CanActivate(void) { sClassicStub291 = 0; }
static volatile u8 sClassicStub292;
void TcgPower_CancelPendingUse(void) { sClassicStub292 = 0; }
static volatile u8 sClassicStub293;
void TcgPower_GetBlockText(void) { sClassicStub293 = 0; }
static volatile u8 sClassicStub294;
void TcgPower_GetSelectionStageCount(void) { sClassicStub294 = 0; }
static volatile u8 sClassicStub295;
void TcgPower_IsValidTarget(void) { sClassicStub295 = 0; }
static volatile u8 sClassicStub296;
void TcgPower_NeedsFieldTarget(void) { sClassicStub296 = 0; }
static volatile u8 sClassicStub297;
void TcgPower_SelectionRequired(void) { sClassicStub297 = 0; }
static volatile u8 sClassicStub298;
void TcgPowerAnimation(void) { sClassicStub298 = 0; }
static volatile u8 sClassicStub299;
void TcgPowerIsManuallyActivatable(void) { sClassicStub299 = 0; }
static volatile u8 sClassicStub300;
void TcgPromotion_ContinueFaint(void) { sClassicStub300 = 0; }
static volatile u8 sClassicStub301;
void TcgPromotion_IsPending(void) { sClassicStub301 = 0; }
static volatile u8 sClassicStub302;
void TcgPromotion_SelectBenchSlot(void) { sClassicStub302 = 0; }
static volatile u8 sClassicStub303;
void TcgQuickSwap_AssignDeckRef(void) { sClassicStub303 = 0; }
static volatile u8 sClassicStub304;
void TcgQuickSwap_GetSlotDeck(void) { sClassicStub304 = 0; }
static volatile u8 sClassicStub305;
void TcgRefreshPuppetMasterMoves(void) { sClassicStub305 = 0; }
static volatile u8 sClassicStub306;
void TcgSanitizeBattleSpecies(void) { sClassicStub306 = 0; }
static volatile u8 sClassicStub307;
void TcgSave_Get(void) { sClassicStub307 = 0; }
static volatile u8 sClassicStub308;
void TcgSave_GetCardCount(void) { sClassicStub308 = 0; }
static volatile u8 sClassicStub309;
void TcgSave_SetCardCount(void) { sClassicStub309 = 0; }
static volatile u8 sClassicStub310;
void TcgShiny_InitForNewGame(void) { sClassicStub310 = 0; }
static volatile u8 sClassicStub311;
void TcgShiny_SyncFromChallengeSettings(void) { sClassicStub311 = 0; }
static volatile u8 sClassicStub312;
void TcgSideActiveHasPower(void) { sClassicStub312 = 0; }
static volatile u8 sClassicStub313;
void TcgSideCanReceiveStatus(void) { sClassicStub313 = 0; }
static volatile u8 sClassicStub314;
void TcgSideHasPowerOnField(void) { sClassicStub314 = 0; }
static volatile u8 sClassicStub315;
void TcgSlotEffectiveType(void) { sClassicStub315 = 0; }
static volatile u8 sClassicStub1005;
void TcgSlotEnergyCountOfType(void) { sClassicStub1005 = 0; }
static volatile u8 sClassicStub316;
void TcgSlotHasEnergyBurn(void) { sClassicStub316 = 0; }
static volatile u8 sClassicStub317;
void TcgStatus_Clear(void) { sClassicStub317 = 0; }
static volatile u8 sClassicStub318;
void TcgStatus_IsIconRefreshPending(void) { sClassicStub318 = 0; }
static volatile u8 sClassicStub319;
void TcgStatus_Set(void) { sClassicStub319 = 0; }
static volatile u8 sClassicStub320;
void TcgStatus_SetConfusion(void) { sClassicStub320 = 0; }
static volatile u8 sClassicStub321;
void TcgToxicGasActive(void) { sClassicStub321 = 0; }
static volatile u8 sClassicStub322;
void TcgTrainerCards_BuildSelectionList(void) { sClassicStub322 = 0; }
static volatile u8 sClassicStub323;
void TcgTrainerCards_CancelPendingUse(void) { sClassicStub323 = 0; }
static volatile u8 sClassicStub324;
void TcgTrainerCards_GetOpponentHealTarget(void) { sClassicStub324 = 0; }
static volatile u8 sClassicStub325;
void TcgTrainerCards_GetSelectionStageCount(void) { sClassicStub325 = 0; }
static volatile u8 sClassicStub326;
void TcgTrainerCards_SelectionRequired(void) { sClassicStub326 = 0; }
static volatile u8 sClassicStub327;
void TcgTrainerRules_CanUse(void) { sClassicStub327 = 0; }
static volatile u8 sClassicStub328;
void TcgTrainerRules_CanUseBreeder(void) { sClassicStub328 = 0; }
static volatile u8 sClassicStub329;
void TcgTrainerRules_ExecuteOpponent(void) { sClassicStub329 = 0; }
static volatile u8 sClassicStub330;
void TcgTrainerRules_ExecutePlayer(void) { sClassicStub330 = 0; }
static volatile u8 sClassicStub331;
void TcgTrainerRules_FindFirstSelectableTarget(void) { sClassicStub331 = 0; }
static volatile u8 sClassicStub332;
void TcgTrainerRules_FindFirstTarget(void) { sClassicStub332 = 0; }
static volatile u8 sClassicStub333;
void TcgTrainerRules_GetAnimation(void) { sClassicStub333 = 0; }
static volatile u8 sClassicStub334;
void TcgTrainerRules_GetAnimationTargetBattler(void) { sClassicStub334 = 0; }
static volatile u8 sClassicStub335;
void TcgTrainerRules_GetFailureText(void) { sClassicStub335 = 0; }
static volatile u8 sClassicStub336;
void TcgTrainerRules_GetTargetFailureText(void) { sClassicStub336 = 0; }
static volatile u8 sClassicStub337;
void TcgTrainerRules_IsValidTarget(void) { sClassicStub337 = 0; }
static volatile u8 sClassicStub338;
void TcgTrainerRules_ShouldConsume(void) { sClassicStub338 = 0; }
static volatile u8 sClassicStub339;
void TcgTrainerRules_TargetSide(void) { sClassicStub339 = 0; }
static volatile u8 sClassicStub340;
void TcgTrainerRules_TargetType(void) { sClassicStub340 = 0; }
static volatile u8 sClassicStub341;
void TcgTurn_Begin(void) { sClassicStub341 = 0; }
static volatile u8 sClassicStub342;
void TcgTurn_End(void) { sClassicStub342 = 0; }
static volatile u8 sClassicStub343;
void TcgTurn_IsActiveSide(void) { sClassicStub343 = 0; }
static volatile u8 sClassicStub344;
void TcgTurn_IsBusy(void) { sClassicStub344 = 0; }
static volatile u8 sClassicStub345;
void TcgTurn_SetBusy(void) { sClassicStub345 = 0; }
static volatile u8 sClassicStub346;
void TcgTurn_ShowBanner(void) { sClassicStub346 = 0; }
static volatile u8 sClassicStub347;
void TcgUi_IsSuspended(void) { sClassicStub347 = 0; }
static volatile u8 sClassicStub348;
void TcgUi_LoadBattleTextPalette(void) { sClassicStub348 = 0; }
static volatile u8 sClassicStub349;
void TcgUi_ShowMessage(void) { sClassicStub349 = 0; }
static volatile u8 sClassicStub350;
void TcgUi_ShowMessageAuto(void) { sClassicStub350 = 0; }
static volatile u8 sClassicStub351;
void TcgUi_ShowMessageEx(void) { sClassicStub351 = 0; }
static volatile u8 sClassicStub352;
void TcgWild_PrepareEnemyForBattle(void) { sClassicStub352 = 0; }
static volatile u8 sClassicStub353;
void TcgWinMilestone_BeginBattleEnd(void) { sClassicStub353 = 0; }
static volatile u8 sClassicStub354;
void TcgWinMilestone_BeginBattleWon(void) { sClassicStub354 = 0; }
static volatile u8 sClassicStub355;
void TcgWorld_GetCardPrice(void) { sClassicStub355 = 0; }
static volatile u8 sClassicStub356;
void UnlockGymLeaderDeck(void) { sClassicStub356 = 0; }
static volatile u8 sClassicStub1000;
void TcgCardView_GetRetreatCost(void) { sClassicStub1000 = 0; }
static volatile u8 sClassicStub1001;
void TcgCardView_GetRowSlot(void) { sClassicStub1001 = 0; }
static volatile u8 sClassicStub1002;
void TcgCardView_GetRowTextY(void) { sClassicStub1002 = 0; }
static volatile u8 sClassicStub1003;
void TcgCardView_HasWeakness(void) { sClassicStub1003 = 0; }
static volatile u8 sClassicStub1004;
void TcgAI_GetTier(void) { sClassicStub1004 = 0; }
static volatile u8 sClassicStub1005;
void TcgAI_HandCount(void) { sClassicStub1005 = 0; }
static volatile u8 sClassicStub1006;
void TcgAI_HandCard(void) { sClassicStub1006 = 0; }
static volatile u8 sClassicStub1007;
void TcgAI_RemoveHandAt(void) { sClassicStub1007 = 0; }
static volatile u8 sClassicStub1008;
void TcgAI_FindAttackSlot(void) { sClassicStub1008 = 0; }
static volatile u8 sClassicStub1009;
void TcgAI_FindEvolution(void) { sClassicStub1009 = 0; }
static volatile u8 sClassicStub1010;
void TcgAI_FindBasic(void) { sClassicStub1010 = 0; }
static volatile u8 sClassicStub1011;
void TcgAI_ChooseEnergySlot(void) { sClassicStub1011 = 0; }
static volatile u8 sClassicStub1012;
void TcgAI_ChooseRetreatSlot(void) { sClassicStub1012 = 0; }
static volatile u8 sClassicStub1013;
void TcgAI_TryPower(void) { sClassicStub1013 = 0; }
static volatile u8 sClassicStub1014;
void TcgAI_FindTrainerCard(void) { sClassicStub1014 = 0; }
