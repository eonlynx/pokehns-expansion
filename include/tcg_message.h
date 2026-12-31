#ifndef GUARD_TCG_MESSAGE_H
#define GUARD_TCG_MESSAGE_H

#include "global.h"

// "The opposing " (13 chars) + the longest nickname (POKEMON_NAME_LENGTH)
// + EOS needs POKEMON_NAME_LENGTH + 14 bytes. Leave a little spare room so
// callers can append punctuation without ever overlapping adjacent buffers:
// an overflow here used to make StringCopy(ownNameMid, ownName) lose its EOS
// and copy the repeated name pattern across the stack return address.
// Every destination passed to TcgMessage_GetSlotName*()/GetBattlerName()
// must use this size.
#define TCG_SLOT_NAME_BUFFER_LEN (POKEMON_NAME_LENGTH + 16)

// Single source of truth for every TCG battle string and formatter.
// Player, rival-trainer and wild encounters use the HnS battle prefixes:
// the player is addressed by name, trainers by name, and opponent Pokémon as
// "The opposing <name>" / "The wild <name>" when a sentence needs a subject.
// Centralised TCG Pocket battle text.
//
// Every player-visible battle literal belongs in this file so translators and
// reviewers can audit the wording in one place. The text follows the GBC
// reference strings in poketcg/src/text/text1.asm where an equivalent exists,
// adapted to the battle windows used by this engine.
//
// Window conventions:
//   B_WIN_MSG            narration / result of an effect (2 lines)
//   B_WIN_ACTION_PROMPT  question or instruction (2 lines)
//   B_WIN_ACTION_MENU    4-way action menu (2 lines, 2 columns)

// --- Trainer card / Pokémon Power activation ---------------------------------
extern const u8 TCG_TEXT_POWER_POSSESSIVE[];
extern const u8 TCG_TEXT_POWER_SUFFIX[];
extern const u8 TCG_TEXT_EFFECT_RESOLVED[];
extern const u8 TCG_TEXT_NO_EFFECT[];

// --- Draw / search / discard results ----------------------------------------
extern const u8 TCG_TEXT_DREW_CARDS[];
extern const u8 TCG_TEXT_COMPUTER_ERROR_RESULT[];
extern const u8 TCG_TEXT_LASS_RESULT[];
extern const u8 TCG_TEXT_RECOVERED_CARD[];
extern const u8 TCG_TEXT_SHUFFLED_HAND[];

// --- Healing / status --------------------------------------------------------
extern const u8 TCG_TEXT_RESTORED[];
extern const u8 TCG_TEXT_HP_SUFFIX[];
extern const u8 TCG_TEXT_CURED[];
extern const u8 TCG_TEXT_CURED_SUFFIX[];
extern const u8 TCG_TEXT_CURED_SLEEP[];
extern const u8 TCG_TEXT_STILL_ASLEEP[];
extern const u8 TCG_TEXT_CURED_PARALYSIS[];
extern const u8 TCG_TEXT_BETWEEN_TURNS[];
extern const u8 TCG_TEXT_FAINTED[];
extern const u8 TCG_TEXT_CONFUSED[];
extern const u8 TCG_TEXT_ASLEEP[];
extern const u8 TCG_TEXT_PARALYZED[];
extern const u8 TCG_TEXT_POISONED[];
extern const u8 TCG_TEXT_BURNED[];
extern const u8 TCG_TEXT_CURED_BURN[];
extern const u8 TCG_TEXT_POWERS_BLOCKED[];
extern const u8 TCG_TEXT_PASSIVE_POWER[];

// --- Switching / retreating --------------------------------------------------
extern const u8 TCG_TEXT_RETURNED_TO_HAND[];
extern const u8 TCG_TEXT_SHUFFLED_INTO_DECK[];
extern const u8 TCG_TEXT_CANNOT_RETREAT[];
extern const u8 TCG_TEXT_NO_BENCH[];
extern const u8 TCG_TEXT_RETREAT_CHOOSE_BENCH[];
extern const u8 TCG_TEXT_NOT_ENOUGH_ENERGY[];
extern const u8 TCG_TEXT_MOVE_BLOCKED[];
extern const u8 TCG_TEXT_ATTACK_ASLEEP[];
extern const u8 TCG_TEXT_ATTACK_PARALYZED[];
extern const u8 TCG_TEXT_BENCH_CANNOT_ATTACK[];
extern const u8 TCG_TEXT_BENCH_CANNOT_RETREAT[];
extern const u8 TCG_TEXT_RETREAT_ALREADY[];
extern const u8 TCG_TEXT_END_TURN_CONFIRM[];
extern const u8 TCG_TEXT_WHERE_SHOULD_PREFIX[];
extern const u8 TCG_TEXT_WHERE_SHOULD_SUFFIX[];
extern const u8 TCG_TEXT_WHO_EVOLVE_PREFIX[];
extern const u8 TCG_TEXT_WHO_EVOLVE_SUFFIX[];
extern const u8 TCG_TEXT_NO_PKMN_EVOLVE[];
extern const u8 TCG_TEXT_CANNOT_EVOLVE_INTO_SUFFIX[];
extern const u8 TCG_TEXT_GOT_BASIC[];
extern const u8 TCG_TEXT_TRAINER_NO_SWITCH_BENCH[];
extern const u8 TCG_TEXT_CHOOSE_NEW_ACTIVE[];
extern const u8 TCG_TEXT_MUST_CHOOSE_ACTIVE[];
extern const u8 TCG_TEXT_PROMOTE_CONFIRM_PREFIX[];
extern const u8 TCG_TEXT_PROMOTE_CONFIRM_SUFFIX[];
extern const u8 TCG_TEXT_BENCH_SNIPER_PROMPT[];
extern const u8 TCG_TEXT_HEAL_TARGET_PROMPT[];
extern const u8 TCG_TEXT_POWER_TARGET_PROMPT[];
extern const u8 TCG_TEXT_POWER_TARGET_INVALID[];
extern const u8 TCG_TEXT_DRAGGED_OUT[];
extern const u8 TCG_TEXT_DEVOLVED[];
extern const u8 TCG_TEXT_EVOLVED[];
extern const u8 TCG_TEXT_EVOLVED_INTO[];

extern const u8 TCG_TEXT_ATTACK_ROSE[];
extern const u8 TCG_TEXT_DEFENSE_ROSE[];
extern const u8 TCG_TEXT_EXCLAMATION[];
extern const u8 TCG_TEXT_THE_CARD[];
extern const u8 TCG_TEXT_A_CARD[];


// --- Energy ------------------------------------------------------------------
extern const u8 TCG_TEXT_ATTACHED[];
extern const u8 TCG_TEXT_ENERGY_ALREADY[];
extern const u8 TCG_TEXT_TURN1_NO_ATTACK[];
extern const u8 TCG_TEXT_TURN1_NO_ENERGY[];
extern const u8 TCG_TEXT_ENERGY_REMOVED[];
extern const u8 TCG_TEXT_ENERGY_GENERATED[];
extern const u8 TCG_TEXT_ENERGY_GENERATED_SUFFIX[];
extern const u8 TCG_TEXT_TURN1_NO_ENERGY_MSG[];
extern const u8 TCG_TEXT_TURN1_NO_SUPPORTER[];
extern const u8 TCG_TEXT_SUPPORTER_ALREADY[];
extern const u8 TCG_TEXT_TRAINER_GENERIC[];
extern const u8 TCG_TEXT_TRAINER_HAY_FEVER[];
extern const u8 TCG_TEXT_TRAINER_NO_TARGET[];
extern const u8 TCG_TEXT_TRAINER_BENCH_FULL[];
extern const u8 TCG_TEXT_TRAINER_NO_DAMAGE[];
extern const u8 TCG_TEXT_TRAINER_NO_STATUS[];
extern const u8 TCG_TEXT_TRAINER_NO_ENERGY[];
extern const u8 TCG_TEXT_TRAINER_DECK_EMPTY[];
extern const u8 TCG_TEXT_TRAINER_NO_EVOLUTION[];
extern const u8 TCG_TEXT_NO_ACTIVE[];
extern const u8 TCG_TEXT_POWER_BLOCKED_STATUS[];
extern const u8 TCG_TEXT_POWER_ALREADY[];
extern const u8 TCG_TEXT_POWER_BLOCKED_GLOBAL[];
extern const u8 TCG_TEXT_POWER_NO_TARGET[];
extern const u8 TCG_TEXT_CARD_PLAY_FAILED[];
extern const u8 TCG_TEXT_FOE_FIELD[];
extern const u8 TCG_TEXT_FOE_MOVES[];
extern const u8 TCG_TEXT_HAND_MOVES[];
extern const u8 TCG_TEXT_DISABLED_PREFIX[];
extern const u8 TCG_TEXT_ABILITY_PREFIX[];
extern const u8 TCG_TEXT_ABILITY_DISABLED_PREFIX[];
extern const u8 TCG_TEXT_ENERGY_TO[];

// --- Main action menu --------------------------------------------------------
extern const u8 TCG_TEXT_WHAT_WILL[];
extern const u8 TCG_TEXT_DO[];
extern const u8 TCG_TEXT_FOE_IN_PLAY[];
extern const u8 TCG_TEXT_DO_WHAT_WITH[];
extern const u8 TCG_TEXT_SELECT_PKMN[];
extern const u8 TCG_TEXT_ACTION_MENU_MAIN[];
extern const u8 TCG_TEXT_BENCH_EMPTY[];
extern const u8 TCG_TEXT_BENCH_OCCUPIED[];
extern const u8 TCG_TEXT_BENCH_FULL[];
extern const u8 TCG_TEXT_ACTION_MENU_ACTIVE[];
extern const u8 TCG_TEXT_ACTION_MENU_BENCH[];
extern const u8 TCG_TEXT_ACTION_MENU_ACTIVE_GRAY[];
extern const u8 TCG_TEXT_ACTION_MENU_BENCH_GRAY[];
extern const u8 TCG_TEXT_ACTION_MENU_ACTIVE_FIGHT_GRAY[];
extern const u8 TCG_TEXT_ACTION_MENU_BENCH_FIGHT_GRAY[];
extern const u8 TCG_TEXT_ACTION_MENU_ACTIVE_BOTH_GRAY[];
extern const u8 TCG_TEXT_ACTION_MENU_BENCH_BOTH_GRAY[];
extern const u8 TCG_TEXT_ACTION_MENU_FOE[];
extern const u8 TCG_TEXT_RETREAT_LABEL[];
extern const u8 TCG_TEXT_RETREAT_DESCRIPTION[];
extern const u8 TCG_TEXT_COST_PREFIX[];
extern const u8 TCG_TEXT_DAMAGE_PREFIX[];
extern const u8 TCG_TEXT_PARTNER_PREFIX[];

// --- Trainer target selection ------------------------------------------------
extern const u8 TCG_TEXT_CHOOSE_PKMN[];
extern const u8 TCG_TEXT_CHOOSE_FOE_PKMN[];

// --- Coin flips --------------------------------------------------------------
extern const u8 TCG_TEXT_COIN_HEADS[];
extern const u8 TCG_TEXT_COIN_TAILS[];
extern const u8 TCG_TEXT_COIN_FLIP_PREFIX[];
extern const u8 TCG_TEXT_COIN_MULTI_SUFFIX[];

// --- Prizes / Bench Out ------------------------------------------------------
extern const u8 TCG_TEXT_SINKHOLE[];
extern const u8 TCG_TEXT_PLAYER_BENCH_OUT[];
extern const u8 TCG_TEXT_BATTLE_DRAW[];

// --- Post-battle win milestones ---------------------------------------------
extern const u8 TCG_TEXT_WIN_MILESTONE_REACHED[];
extern const u8 TCG_TEXT_WIN_MILESTONE_SUFFIX[];
extern const u8 TCG_TEXT_WIN_MILESTONE_SEVERAL[];

// --- Intro strings (expanded by PrepareStringBattle) -------------------------
extern const u8 TCG_TEXT_TURN_PLAYER_SUFFIX[];
extern const u8 TCG_TEXT_NO_ENERGY_AVAILABLE[];

extern const u8 TCG_TEXT_WILD_CONFIRM_PREFIX[];
extern const u8 TCG_TEXT_WILD_CONFIRM_SUFFIX[];
extern const u8 TCG_TEXT_INTRO_DRAW_TRAINER[];
extern const u8 TCG_TEXT_INTRO_DRAW_WILD[];
extern const u8 TCG_TEXT_INTRO_FIRST_PLAYER[];
extern const u8 TCG_TEXT_INTRO_FIRST_OPPONENT[];
extern const u8 TCG_TEXT_INTRO_FIRST_WILD[];
extern const u8 TCG_TEXT_INTRO_CHOOSE_BASIC[];
extern const u8 TCG_TEXT_MUST_PLACE_ACTIVE[];
extern const u8 TCG_TEXT_CANNOT_EVOLVE_TARGET[];
extern const u8 TCG_TEXT_EVOLVE_FIRST_TURN[];
extern const u8 TCG_TEXT_EVOLVE_SAME_TURN[];
extern const u8 TCG_TEXT_EVOLVE_ALREADY[];
extern const u8 TCG_TEXT_EVOLVE_POWER_BLOCKED[];
extern const u8 TCG_TEXT_EVOLVE_LIMIT_BLOCKED[];

// --- Shared formatters -------------------------------------------------------
// These are the single source for name/prefix formatting across the battle
// controllers, tcg.c and the TCG effect helpers.
void TcgMessage_GetSideName(u8 side, u8 *out);
void TcgMessage_GetSlotName(u8 side, u8 slot, u8 *out);
void TcgMessage_GetSlotNameMid(u8 side, u8 slot, u8 *out);
void TcgMessage_GetSlotNameEx(u8 side, u8 slot, u8 *out, bool8 capitalizePrefix);
void TcgMessage_LowercaseSidePrefix(u8 *name);
void TcgMessage_GetBattlerName(u8 battler, u8 *out);
void TcgMessage_BuildPlayerRetreat(u8 benchSlot, u8 *comeBack, u8 *go);
void TcgMessage_BuildOpponentRetreat(u8 benchSlot, u8 *withdrew, u8 *sentOut);
void TcgMessage_BuildPlayerTrainerResult(u16 cardId, u8 target, const u8 *targetNick, u8 *line);
void TcgMessage_BuildOpponentTrainerResult(u16 cardId, u8 *line);
void TcgMessage_BuildOpponentPlay(u16 cardId, u8 *line);
void TcgMessage_BuildOpponentSentOut(u8 *line);
void TcgMessage_BuildOpponentPlace(u16 cardId, u8 *line);
void TcgMessage_BuildOpponentEvolve(u8 slot, u8 *line);
void TcgMessage_BuildPlayerPlay(u16 cardId, u8 *line);
void TcgMessage_BuildPlayerPlace(u16 cardId, u8 slot, u8 *line);
void TcgMessage_BuildEnergyGenerated(u8 side, u8 energyType, u8 *line);

// --- Sequential message owner -----------------------------------------------
#define TCG_MSG_OWNER_SYSTEM 0
#define TCG_MSG_OWNER_EFFECT 1
#define TCG_MSG_OWNER_TURN   2
#define TCG_MSG_OWNER_PROMPT 3

void TcgMessage_Reset(void);
void TcgMessage_SuspendForFullScreenView(void);
void TcgMessage_ResetForBattleEnd(void);
void TcgMessage_BeginBattle(void);
bool32 TcgMessage_BattleIsEnding(void);
bool32 TcgMessage_Cancel(u8 owner);
void TcgMessage_Show(u8 windowId, const u8 *text);
void TcgMessage_ShowWait(u8 windowId, const u8 *text);
bool32 TcgMessage_Queue(u8 windowId, const u8 *text, u16 autoDelay);
bool32 TcgMessage_IsBusy(void);
bool32 TcgMessage_IsWaitingForInput(void);
// Engine automatic battle strings also respect the minimum reading hold,
// measured from the frame the text printer finishes.
void TcgMessage_ArmAutoPrintHold(const u8 *text);
bool32 TcgMessage_AutoPrintStillHolding(void);
bool32 TcgMessage_IsPrinting(u8 windowId);
void TcgUi_LoadBattleTextPalette(void);
void TcgUi_RestoreBattlePalettes(void);
void TcgMessage_PrepareWindow(u8 windowId);
void TcgMessage_Print(u8 windowId, const u8 *text);
void TcgMessage_PrintManual(u8 windowId, const u8 *text);
u32 TcgMessage_GetProgressAge(void);
#if TCG_DEBUG_LOGS
void TcgMessage_LogState(u32 tag);
#else
#define TcgMessage_LogState(tag) ((void)0)
#endif
bool32 TcgMessage_IsBusyRaw(void);

void TcgEffect_ResetMessages(void);
void TcgEffect_QueueMessage(const u8 *text);
void TcgEffect_QueueMessageAuto(const u8 *text);
void TcgEffect_FlushMessages(void);
u16 TcgMessage_GetPendingCount(void);
u16 TcgEffect_GetPendingCount(void);
u32 TcgMessage_GetDroppedCount(void);
u16 TcgEffect_GetDroppedCount(void);

void TcgUi_ShowMessage(u8 windowId, const u8 *text);
void TcgUi_ShowMessageEx(u8 windowId, const u8 *text, u16 autoDelay);
void TcgUi_ShowMessageAuto(u8 windowId, const u8 *text);
void TcgUi_ShowMessageAutoEx(u8 windowId, const u8 *text, u16 autoDelay);
void TcgUi_ShowMessageManual(u8 windowId, const u8 *text);
void TcgUi_ShowMessageManualEx(u8 windowId, const u8 *text, u16 autoDelay);
bool32 TcgUi_IsSuspended(void);
void TcgUi_ClearWindowWithBattleFill(u8 windowId);

#endif // GUARD_TCG_MESSAGE_H
