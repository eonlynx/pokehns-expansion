#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "battle.h"
#include "tcg.h"
#include "tcg_challenges.h"
#include "tcg_wins.h"
#include "tcg_evolution_rewards.h"
#include "tcg_bench_ui.h"
#include "tcg_hand.h"
#include "tcg_field.h"
#include "tcg_trainer_rules.h"
#include "tcg_visual.h"
#include "tcg_message.h"
#include "tcg_flow.h"
#include "tcg_attack_rules.h"
#include "tcg_turn.h"
#include "tcg_world.h"
#include "tcg_shiny.h"
#include "pokemon.h"
#include "item.h"
#include "random.h"
#include "string_util.h"
#include "sound.h"
#include "constants/battle.h"
#include "constants/tcg_cards.h"
#include "constants/songs.h"
#include "constants/species.h"
#include "constants/characters.h"
#include "constants/pokedex.h"
#include "pokedex.h"

// Phase 5 host compile of the HnS-only generated trainer -> deck table.
// The production header is guarded by #if IS_HNS; the native stub global.h
// does not define IS_HNS, so define it only around this include to verify the
// real generated table compiles and has complete/legal contents.
#ifndef IS_HNS
#define IS_HNS 1
#define HOST_DEFINED_IS_HNS 1
#endif
#include "constants/opponents_hns.h"
#include "../../src/data/trainer_tcg_decks_hns.h"
#ifdef HOST_DEFINED_IS_HNS
#undef IS_HNS
#undef HOST_DEFINED_IS_HNS
#endif

/* ------------------------------------------------------------------------- */
/* Host stubs for the real TCG modules.                                      */
/* ------------------------------------------------------------------------- */

static int sFailures;
static int sChecks;

static void Check(bool condition, const char *message)
{
    sChecks++;
    if (!condition)
    {
        printf("  FAIL: %s\n", message);
        sFailures++;
    }
}

#define RUN_TEST(fn) \
    do \
    { \
        int before = sFailures; \
        printf("[ RUN  ] %s\n", #fn); \
        fn(); \
        printf("%s %s\n", (sFailures == before) ? "[ PASS ]" : "[ FAIL ]", #fn); \
    } while (0)

static struct TcgBattleState sStateStorage;
static struct SaveBlock3 sSaveBlock3;
struct SaveBlock3 *gSaveBlock3Ptr = &sSaveBlock3;
u32 TcgChallenges_GetRandomizerSeed(void) { return 0x54434731u; }
const u16 gTcgCardCount = NUM_TCG_CARDS;
struct TcgBattleState gTcgBattleState;
struct Pokemon gParties[4][PARTY_SIZE];
u8 gPartiesCount[4];
u8 gBattlersCount;
u32 gBattleTypeFlags;
u32 gBattleTurnCounter;
struct BattlePokemon gBattleMons[MAX_BATTLERS_COUNT];

// Minimal GetStringWidth for tcg_text.c on the host: enough of the GBA text
// glyph widths to exercise width-aware Pokémon/PKMN compaction offline.
s32 GetStringWidth(u8 fontId, const u8 *str, s16 letterSpacing)
{
    s32 width = 0;
    s32 glyphWidth = (fontId == 7) ? 5 : 6; // FONT_NARROW == 7, FONT_NORMAL == 1

    (void)letterSpacing;
    if (str == NULL)
        return 0;
    while (*str != EOS)
    {
        u8 ch = *str++;

        if (ch == CHAR_SPACE)
            width += 3;
        else if (ch == CHAR_NEWLINE)
            break;
        else if (ch == CHAR_PK || ch == CHAR_MN)
            width += glyphWidth * 2;
        else if ((ch >= CHAR_A && ch <= CHAR_Z)
              || (ch >= CHAR_a && ch <= CHAR_Z + (CHAR_a - CHAR_A))
              || (ch >= CHAR_0 && ch <= CHAR_9)
              || ch == CHAR_e_ACUTE)
            width += glyphWidth;
        else if (ch == CHAR_PERIOD || ch == CHAR_COMMA || ch == CHAR_SGL_QUOTE_RIGHT)
            width += 3;
        else
            width += glyphWidth;
    }
    return width;
}

static bool sCoinFlip = TRUE;
static bool sCanReceiveStatus = TRUE;
static int sStatusSetCalls;
static int sConfusionSetCalls;
static int sCoinFlipCalls;

#define TEST_CAPTURED_MESSAGES 8
static char sCapturedMessages[TEST_CAPTURED_MESSAGES][96];
static int sCapturedMessageCount;
static int sCoinFlipDeferredCalls;
static int sNoEffectCalls;
static u8 sNoEffectSlot;

static void ResetCapturedMessages(void)
{
    memset(sCapturedMessages, 0, sizeof(sCapturedMessages));
    sCapturedMessageCount = 0;
    sCoinFlipDeferredCalls = 0;
    sNoEffectCalls = 0;
    sNoEffectSlot = 0;
}

static void CaptureTestMessage(const u8 *text)
{
    int index = sCapturedMessageCount;

    if (text == NULL || index >= TEST_CAPTURED_MESSAGES)
    {
        sCapturedMessageCount++;
        return;
    }
    snprintf(sCapturedMessages[index], sizeof(sCapturedMessages[index]), "%s", (const char *)text);
    sCapturedMessageCount++;
}

// Minimal host Pokedex flag storage used by TCG evolution-reward tests.
#define HOST_DEX_FLAG_SLOTS 2048
static u8 sHostDexSeen[HOST_DEX_FLAG_SLOTS];
static u8 sHostDexCaught[HOST_DEX_FLAG_SLOTS];

enum NationalDexOrder SpeciesToNationalPokedexNum(u16 species)
{
    return (enum NationalDexOrder)species;
}

s8 GetSetPokedexFlag(enum NationalDexOrder nationalDexNo, u8 caseID)
{
    u32 index = (u32)nationalDexNo;

    if (index == 0 || index >= HOST_DEX_FLAG_SLOTS)
        return 0;
    switch (caseID)
    {
    case FLAG_GET_SEEN:
        return sHostDexSeen[index];
    case FLAG_GET_CAUGHT:
        return sHostDexCaught[index];
    case FLAG_SET_SEEN:
        sHostDexSeen[index] = 1;
        break;
    case FLAG_SET_CAUGHT:
        sHostDexCaught[index] = 1;
        break;
    }
    return 0;
}

static struct TcgCardInfo sCardInfoStorage;
static struct TcgCardInfo sRewardTestCardTable[NUM_TCG_CARDS + 1];
static u8 sRewardTestCardValid[NUM_TCG_CARDS + 1];
static bool8 sRewardTestCardsActive = FALSE;
static struct TcgCardInfo sRewardTestDummyCard;
const struct TcgCardInfo gTcgCards[NUM_TCG_CARDS + 1] = {{0}};

static void BeginRewardTestCards(void)
{
    u16 cardId;

    memset(sRewardTestCardTable, 0, sizeof(sRewardTestCardTable));
    memset(sRewardTestCardValid, 0, sizeof(sRewardTestCardValid));
    memset(&sRewardTestDummyCard, 0, sizeof(sRewardTestDummyCard));
    for (cardId = 0; cardId <= NUM_TCG_CARDS; cardId++)
    {
        sRewardTestCardTable[cardId].cardId = cardId;
        sRewardTestCardTable[cardId].cardType = CARD_TYPE_TRAINER_ITEM;
        sRewardTestCardTable[cardId].species = SPECIES_NONE;
        sRewardTestCardTable[cardId].energyType = ENERGY_COLORLESS;
        sRewardTestCardTable[cardId].name = (const u8 *)"Stub";
    }
    sRewardTestDummyCard.cardType = CARD_TYPE_TRAINER_ITEM;
    sRewardTestDummyCard.species = SPECIES_NONE;
    sRewardTestDummyCard.energyType = ENERGY_COLORLESS;
    sRewardTestDummyCard.name = (const u8 *)"Stub";
    sRewardTestCardsActive = TRUE;
}

static void AddRewardTestCard(u16 cardId, const char *name, u16 species,
                              u16 preEvoSpecies, u8 cardType, u8 energyType,
                              u8 encounterWeight)
{
    struct TcgCardInfo *info;

    if (cardId == 0 || cardId > NUM_TCG_CARDS)
        return;
    info = &sRewardTestCardTable[cardId];
    memset(info, 0, sizeof(*info));
    info->cardId = cardId;
    info->setCode = 'T';
    info->setNumber = (u8)cardId;
    info->name = (const u8 *)name;
    info->species = species;
    info->preEvoSpecies = preEvoSpecies;
    info->cardType = cardType;
    info->energyType = energyType;
    info->encounterWeight = encounterWeight;
    sRewardTestCardValid[cardId] = TRUE;
}

static void EndRewardTestCards(void)
{
    sRewardTestCardsActive = FALSE;
}

void UpdateTcgBenchHealthboxes(void) {}
const struct TcgCardInfo *GetTcgCardInfo(u16 cardId)
{
    struct TcgCardInfo *info = &sCardInfoStorage;

    if (sRewardTestCardsActive)
    {
        if (cardId > 0 && cardId <= NUM_TCG_CARDS && sRewardTestCardValid[cardId])
            return &sRewardTestCardTable[cardId];
        return &sRewardTestDummyCard;
    }

    memset(info, 0, sizeof(*info));
    info->cardId = cardId;
    info->cardType = CARD_TYPE_TRAINER_ITEM;
    info->species = SPECIES_NONE;
    info->energyType = ENERGY_COLORLESS;
    info->name = (const u8 *)"Stub";

    switch (cardId)
    {
    case CARD_BILLS_TELEPORTER:
        info->cardType = CARD_TYPE_TRAINER_SUPPORTER;
        break;
    case CARD_SLEEP:
        info->cardType = CARD_TYPE_TRAINER_ITEM;
        break;
    case CARD_IMAKUNI_CARD:
        info->cardType = CARD_TYPE_TRAINER_SUPPORTER;
        break;
    case CARD_SNORLAX_LV20:
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_SNORLAX;
        info->energyType = ENERGY_COLORLESS;
        break;
    case CARD_BULBASAUR_LV12:
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_BULBASAUR;
        info->energyType = ENERGY_GRASS;
        break;
    case CARD_MYSTERIOUS_FOSSIL:
    case CARD_CLEFAIRY_DOLL:
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_NONE;
        break;
    case CARD_ODDISH_LV8:
    case CARD_ODDISH_LV21:
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_ODDISH;
        info->energyType = ENERGY_GRASS;
        break;
    case CARD_IVYSAUR_LV20:
        info->cardType = CARD_TYPE_POKEMON_STAGE1;
        info->species = SPECIES_IVYSAUR;
        info->preEvoSpecies = SPECIES_BULBASAUR;
        info->energyType = ENERGY_GRASS;
        info->pokemonPowerId = 1;
        info->powerName = (const u8 *)"Stub Ability A";
        info->powerDescription = (const u8 *)"Stub.";
        break;
    case CARD_DARK_GOLBAT:
        info->cardType = CARD_TYPE_POKEMON_STAGE1;
        info->species = SPECIES_GOLBAT;
        info->energyType = ENERGY_GRASS;
        info->pokemonPowerId = 6;
        info->powerName = (const u8 *)"Stub Ability B";
        info->powerDescription = (const u8 *)"Stub.";
        break;
    case CARD_NIDORAN_F_LV12:
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_NIDORAN_F;
        break;
    case CARD_NIDORAN_M_LV20:
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_NIDORAN_M;
        break;
    case CARD_NIDOKING:
        info->cardType = CARD_TYPE_POKEMON_STAGE2;
        info->species = SPECIES_NIDOKING;
        break;
    case CARD_VOLTORB_LV8:
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_VOLTORB;
        info->energyType = ENERGY_LIGHTNING;
        break;
    case CARD_DUGTRIO_LV36:
        info->cardType = CARD_TYPE_POKEMON_STAGE1;
        info->species = SPECIES_DUGTRIO;
        info->energyType = ENERGY_FIGHTING;
        break;
    case CARD_DARK_ARBOK:
        info->cardType = CARD_TYPE_POKEMON_STAGE1;
        info->species = SPECIES_ARBOK;
        info->energyType = ENERGY_GRASS;
        break;
    case CARD_DARK_WEEZING:
        info->cardType = CARD_TYPE_POKEMON_STAGE1;
        info->species = SPECIES_WEEZING;
        info->energyType = ENERGY_GRASS;
        break;
    case CARD_WEEZING_LV26:
        info->cardType = CARD_TYPE_POKEMON_STAGE1;
        info->species = SPECIES_WEEZING;
        info->energyType = ENERGY_GRASS;
        break;
    case CARD_KOFFING_LV13:
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_KOFFING;
        info->energyType = ENERGY_GRASS;
        break;
    case CARD_SENTRET:
        // Surrogate/fallback card: Pokemon type, but not part of the
        // obtainable encounter pool.
        info->cardType = CARD_TYPE_POKEMON_BASIC;
        info->species = SPECIES_SENTRET;
        info->energyType = ENERGY_COLORLESS;
        break;
    default:
        break;
    }
    if (cardId != CARD_SENTRET
     && (info->cardType == CARD_TYPE_POKEMON_BASIC
      || info->cardType == CARD_TYPE_POKEMON_STAGE1
      || info->cardType == CARD_TYPE_POKEMON_STAGE2))
        info->encounterWeight = 50;
    return info;
}

bool8 Tcg_IsWildBattle(void) { return FALSE; }
void CreateTempMonFromCardId(struct Pokemon *mon, u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

    if (mon != NULL)
    {
        memset(mon, 0, sizeof(*mon));
        mon->cardId = cardId;
        mon->species = info->species;
        mon->hp = 50;
        mon->maxHp = 50;
    }
}
void CreateTempMonFromCardIdWild(struct Pokemon *mon, u16 cardId) { CreateTempMonFromCardId(mon, cardId); }
void CreateTempMonFromCardIdNoShiny(struct Pokemon *mon, u16 cardId) { CreateTempMonFromCardId(mon, cardId); }
u16 GetMonCardId(const struct Pokemon *mon) { return mon != NULL ? mon->cardId : 0; }
void SetMonCardId(struct Pokemon *mon, u16 cardId) { if (mon != NULL) mon->cardId = cardId; }
void TcgCard_SetHp(struct Pokemon *mon, u16 hp) { if (mon != NULL) mon->hp = hp; }
void TcgCard_Heal(struct Pokemon *mon, u16 amount) { (void)mon; (void)amount; }
void TcgCard_Damage(struct Pokemon *mon, u16 amount) { (void)mon; (void)amount; }
u16 GetCardIdFromSpecies(u16 species) { (void)species; return 0; }
u16 GetRandomCardIdFromSpecies(u16 species) { (void)species; return 0; }
u16 GetCardIdFromItemId(u16 itemId) { (void)itemId; return 0; }
u8 *TcgFormatCardNumber(u16 cardId, u8 *dest) { (void)cardId; return dest; }
u16 GetCardQuantityInBag(u16 cardId) { (void)cardId; return 0; }
u16 CountCardIdInDeck(const struct TcgDeck *deck, u16 cardId) { (void)deck; (void)cardId; return 0; }
bool8 ValidateDeck(const struct TcgDeck *deck) { (void)deck; return FALSE; }
bool8 ValidateDefaultDeck(const struct TcgDefaultDeck *deck) { (void)deck; return FALSE; }
u16 GetTcgFollowerSpecies(void) { return 0; }
void SetTcgFollowerSpecies(u16 species) { (void)species; }
bool8 GetTcgFollowerMon(struct Pokemon *mon) { (void)mon; return FALSE; }
void TcgPokedex_MarkSeenCard(u16 cardId) { (void)cardId; }
void TcgPokedex_MarkOwnedCard(u16 cardId) { (void)cardId; }
void SyncTcgPokedexFlags(void) {}
void TcgBattle_NormalizeFormat(void) {}
void InitTcgBattleState(void) { memset(&gTcgBattleState, 0, sizeof(gTcgBattleState)); }
void BeginTcgTurn(u8 side) { if (side < NUM_BATTLE_SIDES) gTcgBattleState.turnStarted = TRUE; }
void GenerateTurnEnergy(u8 side) { (void)side; }
void RunPokemonCheckup(void) {}
bool8 CanMonEvolveThisTurn(u8 side, u8 slot) { (void)side; (void)slot; return TRUE; }
void MarkMonEvolved(u8 side, u8 slot) { (void)side; (void)slot; }
void MarkMonPlaced(u8 side, u8 slot) { (void)side; (void)slot; }
bool8 CanSideRetreatThisTurn(u8 side) { (void)side; return TRUE; }
bool8 CanPlayerRetreatThisTurn(void) { return TRUE; }
u8 GetTcgRetreatCost(u8 side) { (void)side; return 0; }
bool8 TcgSideHasPowerOnField(u8 side, u16 powerId) { (void)side; (void)powerId; return FALSE; }
bool8 TcgToxicGasActive(void) { return FALSE; }
bool8 TcgSideCanReceiveStatus(u8 side, u8 slot) { (void)side; (void)slot; return sCanReceiveStatus; }
bool32 TcgCoinFlip(void)
{
    sCoinFlipCalls++;
    return sCoinFlip;
}
void BuildTemporaryTrainerDeck(u16 trainerId, struct TcgDeck *destDeck) { (void)trainerId; (void)destDeck; }
void UnlockGymLeaderDeck(u16 trainerId) { (void)trainerId; }
void GiveStarterDeck(u8 starterNum) { (void)starterNum; }
void Script_GiveStarterDeck(void) {}
bool8 ExecuteTrainerCardEffect(u16 cardId, u8 battler, u8 targetSlot);
bool8 ExecuteOpponentTrainerCardEffect(u16 cardId);
bool8 ExecutePokemonPower(u16 cardId, u8 slot, u8 battler) { (void)cardId; (void)slot; (void)battler; return FALSE; }
bool8 TcgPower_CanActivate(u8 side, u8 slot, u16 powerId) { (void)side; (void)slot; (void)powerId; return FALSE; }
const u8 *TcgPower_GetBlockText(u16 powerId) { (void)powerId; return NULL; }
u8 TcgPowerAnimation(u16 powerId) { (void)powerId; return 0; }
void TcgTriggerOnPlayPower(u8 side, u8 slot, u16 cardId) { (void)side; (void)slot; (void)cardId; }
bool8 TcgPowerIsManuallyActivatable(u16 powerId) { (void)powerId; return FALSE; }
bool8 TcgPower_NeedsFieldTarget(u16 powerId) { (void)powerId; return FALSE; }
bool8 TcgPower_IsValidTarget(u8 side, u8 slot, u16 powerId) { (void)side; (void)slot; (void)powerId; return FALSE; }
bool8 TcgSideActiveHasPower(u8 side, u16 powerId) { (void)side; (void)powerId; return FALSE; }
const struct TcgAttackCost *GetTcgMoveCost(const struct TcgCardInfo *info, u8 moveSlot) { (void)info; (void)moveSlot; return NULL; }
bool8 TcgMove_CanUse(u8 side, const struct TcgCardInfo *info, u8 moveSlot) { (void)side; (void)info; (void)moveSlot; return FALSE; }
u8 GetTcgBestAffordableMove(u8 side, u8 slot, u16 *outDamage) { (void)side; (void)slot; (void)outDamage; return 0; }
void AttachTurnEnergyToSlot(u8 side, u8 slot) { (void)side; (void)slot; }
void DiscardEnergyFromSlot(u8 side, u8 slot, u8 count) { (void)side; (void)slot; (void)count; }
void SwapSlotEnergies(u8 side, u8 slotA, u8 slotB) { (void)side; (void)slotA; (void)slotB; }
void RecordDiscardedCard(u8 side, u16 cardId)
{
    if (side == B_SIDE_PLAYER)
    {
        if (gTcgBattleState.playerDiscardCount < DECK_SIZE)
            gTcgBattleState.playerDiscardPile[gTcgBattleState.playerDiscardCount++] = cardId;
    }
    else
    {
        if (gTcgBattleState.opponentDiscardCount < DECK_SIZE)
            gTcgBattleState.opponentDiscardPile[gTcgBattleState.opponentDiscardCount++] = cardId;
    }
}
void TcgHandleDirectFaints(void) {}
bool8 Tcg_ResolveFaints(bool8 queueAnimation) { (void)queueAnimation; return FALSE; }
bool32 Tcg_HandleFaintedMonActions(void) { return FALSE; }
bool8 TcgPromotion_IsPending(void) { return FALSE; }
bool8 TcgPromotion_SelectBenchSlot(u8 slot) { (void)slot; return FALSE; }
bool8 TcgPromotion_ContinueFaint(void) { return FALSE; }
bool8 TcgPlayer_StartFaintPromotionSelection(void) { return FALSE; }
void TcgApplyPendingSwitchDamage(void) {}
void TcgHandleManualRetreatTriggers(u8 side, u8 retreatedSlot) { (void)side; (void)retreatedSlot; }
bool8 TcgForceSwitchSide(u8 side, u8 benchSlot) { (void)side; (void)benchSlot; return FALSE; }
void TcgPlayer_ResumeController(enum BattlerId battler) { (void)battler; }
void TcgOpponent_StartOpeningTurn(enum BattlerId battler) { (void)battler; }
bool32 TcgOpponent_OpeningTurnDone(void) { return FALSE; }
void TcgOpponent_CancelPendingTasks(void) {}
void TcgOpponent_EngineActionConsumed(void) {}
bool8 TcgReturnSlotToHand(u8 side, u8 slot) { (void)side; (void)slot; return FALSE; }
void TcgField_CompleteSwitch(u8 side) { (void)side; }
s8 GetTcgPuppetMasterHypnoSlot(u8 side) { (void)side; return -1; }
const struct TcgCardInfo *GetTcgEffectiveBattleCard(u8 battler) { (void)battler; return NULL; }
bool8 TcgMove_IsDamaging(enum BattlerId battler, enum Move move) { (void)battler; (void)move; return FALSE; }
bool8 TcgMove_HasTcgEffect(enum BattlerId battler, enum Move move) { (void)battler; (void)move; return FALSE; }
bool8 TcgMove_IsCardMove(enum BattlerId battler, enum Move move) { (void)battler; (void)move; return FALSE; }
bool8 TcgMove_UsesCardEffect(enum BattlerId battler, enum Move move) { (void)battler; (void)move; return FALSE; }
u8 TcgMove_GetCardMoveSlot(enum BattlerId battler, enum Move move) { (void)battler; (void)move; return 0; }
const u8 *TcgMove_GetCardMoveName(enum BattlerId battler, enum Move move) { (void)battler; (void)move; return NULL; }
bool8 TcgMove_GetCardEffect(enum BattlerId battler, enum Move move, u16 *effect, u16 *damage) { (void)battler; (void)move; (void)effect; (void)damage; return FALSE; }
u8 TcgSlotEnergyCountOfType(u8 side, u8 slot, u8 energyType) { (void)side; (void)slot; (void)energyType; return 0; }
bool8 TcgSlotHasEnergyBurn(u8 side, u8 slot) { (void)side; (void)slot; return FALSE; }
u8 TcgSlotEffectiveType(u8 side, u8 slot)
{
    u8 trainer = (side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
    u16 cardId;

    if (slot >= MAX_FIELD_POKEMON)
        return ENERGY_COLORLESS;
    cardId = GetMonCardId(&gParties[trainer][slot]);
    if (cardId == 0)
        return ENERGY_COLORLESS;
    return GetTcgCardInfo(cardId)->energyType;
}
bool8 TcgBenchSniper_IsPending(void) { return FALSE; }
void TcgBenchSniper_Begin(u8 attackerSide, u8 damage) { (void)attackerSide; (void)damage; }
void TcgBenchSniper_SetTarget(u8 slot) { (void)slot; }
bool8 TcgBenchSniper_IsConfirmed(void) { return FALSE; }
u8 TcgBenchSniper_GetTarget(void) { return 0xFF; }
bool8 TcgBenchSniper_HasLegalTarget(u8 side) { (void)side; return FALSE; }
u8 TcgBenchSniper_FindFirstTarget(u8 side) { (void)side; return 0xFF; }
bool8 TcgBenchSniper_IsValidTarget(u8 side, u8 slot) { (void)side; (void)slot; return FALSE; }
void TcgBenchSniper_Apply(u8 side, u8 slot) { (void)side; (void)slot; }
void TcgBenchSniper_Clear(void) {}
bool8 TcgPlayer_StartBenchSniperSelection(void) { return FALSE; }
void TcgAnim_EnsureActiveVisible(void) {}
bool8 DiscardEnergyTypeFromSlot(u8 side, u8 slot, u8 energyType, u8 count) { (void)side; (void)slot; (void)energyType; (void)count; return FALSE; }
const u8 *TcgMove_GetBattleScript(enum BattlerId battler, enum Move move) { (void)battler; (void)move; return NULL; }
void TcgStatus_Reset(void) {}
void TcgStatus_Set(enum BattlerId battler, u32 status)
{
    sStatusSetCalls++;
    if (battler < gBattlersCount)
        gBattleMons[battler].status1 = status;
}
void TcgStatus_Clear(enum BattlerId battler, u32 status) { if (battler < gBattlersCount) gBattleMons[battler].status1 &= ~status; }
void TcgStatus_ClearAll(enum BattlerId battler) { if (battler < gBattlersCount) { gBattleMons[battler].status1 = 0; gBattleMons[battler].volatiles.confusionTurns = 0; } }
void TcgStatus_SyncFromParty(enum BattlerId battler) { (void)battler; }
void TcgStatus_SetConfusion(enum BattlerId battler, u8 turns)
{
    sConfusionSetCalls++;
    if (battler < gBattlersCount)
        gBattleMons[battler].volatiles.confusionTurns = turns;
}
void TcgClearBattlerEffects(enum BattlerId battler) { (void)battler; }
void Tcg_ShowBattlerText(enum BattlerId battler, const u8 *suffix) { (void)battler; (void)suffix; }
bool32 TcgCoinFlipDeferred(void)
{
    sCoinFlipDeferredCalls++;
    CaptureTestMessage(sCoinFlip ? TCG_TEXT_COIN_HEADS : TCG_TEXT_COIN_TAILS);
    return sCoinFlip;
}
void TcgEffect_ShowText(const u8 *text, bool8 deferred) { (void)deferred; CaptureTestMessage(text); }
void TcgEffect_ShowTextAuto(const u8 *text, bool8 deferred) { (void)deferred; CaptureTestMessage(text); }
void TcgEffect_ShowDraw(u8 side, u8 count, bool8 deferred) { (void)side; (void)count; (void)deferred; }
void TcgEffect_ShowDrawAuto(u8 side, u8 count, bool8 deferred) { (void)side; (void)count; (void)deferred; }
void TcgEffect_ShowHeal(u8 side, u8 slot, u16 amount, bool8 deferred) { (void)side; (void)slot; (void)amount; (void)deferred; }
void TcgEffect_ShowEnergyDiscard(u8 side, u8 slot, u8 count, bool8 deferred) { (void)side; (void)slot; (void)count; (void)deferred; }
void TcgEffect_ShowEnergyAttach(u8 side, u8 slot, u8 count, bool8 deferred) { (void)side; (void)slot; (void)count; (void)deferred; }
void TcgEffect_ShowBenchDamage(u8 side, u8 slot, u16 amount, bool8 deferred) { (void)side; (void)slot; (void)amount; (void)deferred; }
void TcgEffect_ShowSwitch(u8 side, u8 slot, bool8 deferred) { (void)side; (void)slot; (void)deferred; }
void TcgEffect_ShowProtection(u8 side, u8 slot, bool8 deferred) { (void)side; (void)slot; (void)deferred; }
void TcgEffect_ShowDisable(u8 side, u8 slot, bool8 deferred) { (void)side; (void)slot; (void)deferred; }
void TcgEffect_ShowBlind(u8 side, u8 slot, bool8 deferred) { (void)side; (void)slot; (void)deferred; }
void TcgEffect_ShowSelfDamage(u8 side, u8 slot, u16 amount, bool8 deferred) { (void)side; (void)slot; (void)amount; (void)deferred; }
void TcgEffect_ShowBoost(u8 side, u8 slot, u16 amount, bool8 deferred) { (void)side; (void)slot; (void)amount; (void)deferred; }
void TcgEffect_ShowStatus(u8 side, u8 slot, const u8 *suffix, bool8 deferred) { (void)side; (void)slot; (void)suffix; (void)deferred; }
void TcgEffect_ShowNoEffect(u8 side, u8 slot, bool8 deferred)
{
    (void)side;
    (void)deferred;
    sNoEffectCalls++;
    sNoEffectSlot = slot;
    CaptureTestMessage(slot == 0xFF ? TCG_TEXT_NO_EFFECT
                                    : COMPOUND_STRING("It had no effect on <slot>!"));
}
void TcgRefreshPuppetMasterMoves(void) {}
void TcgSetFieldCardStack(u8 side, u8 slot, u16 cardId) { gTcgBattleState.fieldCardStack[side][slot][0] = cardId; gTcgBattleState.fieldCardDepth[side][slot] = 1; }
void TcgPushFieldCard(u8 side, u8 slot, u16 cardId) { gTcgBattleState.fieldCardStack[side][slot][gTcgBattleState.fieldCardDepth[side][slot]++] = cardId; }
u16 TcgPopFieldCard(u8 side, u8 slot) { if (gTcgBattleState.fieldCardDepth[side][slot] > 1) return gTcgBattleState.fieldCardStack[side][slot][--gTcgBattleState.fieldCardDepth[side][slot]]; return 0; }
u16 TcgPeekFieldUnderCard(u8 side, u8 slot) { u8 d = gTcgBattleState.fieldCardDepth[side][slot]; return d > 1 ? gTcgBattleState.fieldCardStack[side][slot][d - 2] : 0; }
void TcgClearFieldCardStack(u8 side, u8 slot) { memset(gTcgBattleState.fieldCardStack[side][slot], 0, sizeof(gTcgBattleState.fieldCardStack[side][slot])); gTcgBattleState.fieldCardDepth[side][slot] = 0; }
bool8 DrawCardForPlayer(void) { return FALSE; }
bool8 DrawCardForOpponent(void) { return FALSE; }
bool8 TcgOpponentHandAdd(u16 cardId) { (void)cardId; return FALSE; }
void TcgClampHandState(void) {}
void TcgSanitizeBattleSpecies(void) {}
void SyncBattlerStructFromPartyMon(u8 battler) { (void)battler; }
void SyncCurrentDeckToBox0(void) {}
void SyncDefaultDecksToBoxes(void) {}
void SyncCustomDecksToBoxes(void) {}
void TcgBattlerVisual_Refresh(u8 side, u8 mode) { (void)side; (void)mode; }
void TcgBattlerVisual_SwitchChange(u8 side) { (void)side; }
void TcgBattlerVisual_PlaySwitchTransition(u8 side) { (void)side; }
void TcgBattlerVisual_HoldSwitchAfterReturn(u8 side) { (void)side; }
void TcgBattlerVisual_ReleaseSwitch(u8 side) { (void)side; }
bool32 TcgBattlerVisual_IsSwitchHeld(u8 side) { (void)side; return FALSE; }
void TcgBattlerVisual_Settle(u8 side) { (void)side; }
u8 TcgEnergy_GetAnimation(u8 energyType) { (void)energyType; return 0; }
void TcgEnergy_PlayAttachAnimation(u8 side, u8 slot, u8 energyType) { (void)side; (void)slot; (void)energyType; }
void TcgEnergy_PlayGenerateAnimation(u8 side, u8 energyType) { (void)side; (void)energyType; }
void TcgField_RefreshVisuals(void) {}
bool32 TcgAnim_IsBusy(void) { return FALSE; }
bool32 TcgAnim_Acquire(void) { return TRUE; }
void TcgAnim_Release(void) {}
bool32 TcgAnim_Request(enum BattlerId battler, u16 animId) { (void)battler; (void)animId; return FALSE; }
bool32 TcgAnim_RequestPairWithArg(enum BattlerId attacker, enum BattlerId target, u16 animId, u16 argument) { (void)attacker; (void)target; (void)animId; (void)argument; return FALSE; }
void TcgAnim_StartTablePair(enum BattlerId attacker, enum BattlerId target, u16 animationId) { (void)attacker; (void)target; (void)animationId; }
bool32 TcgAnim_ChangesBackground(u16 animId) { (void)animId; return FALSE; }
void TcgAnim_Reset(void) {}
void TcgAnim_RestoreBattleVisuals(void) {}
void TcgAnim_RestoreBattleLayer(void) {}
void TcgBenchUi_GetSlotLayout(u8 side, u8 slot, s16 boxX, s16 boxY, struct TcgBenchSlotLayout *layout) { (void)side; (void)slot; (void)boxX; (void)boxY; (void)layout; }
void TcgBenchUi_Reset(void) {}
void TcgBenchUi_SetSelection(u8 side, u8 slot) { (void)side; (void)slot; }
void TcgBenchUi_HideSelection(void) {}
void TcgBenchUi_HideActionCursor(void) {}
void TcgUi_ShowMessage(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
void TcgUi_ShowMessageEx(u8 windowId, const u8 *text, u16 autoDelay) { (void)windowId; (void)text; (void)autoDelay; }
void TcgUi_ShowMessageAuto(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
void TcgUi_ShowMessageAutoEx(u8 windowId, const u8 *text, u16 autoDelay) { (void)windowId; (void)text; (void)autoDelay; }
void TcgUi_ShowMessageManual(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
void TcgUi_ShowMessageManualEx(u8 windowId, const u8 *text, u16 autoDelay) { (void)windowId; (void)text; (void)autoDelay; }
bool32 TcgUi_IsSuspended(void) { return FALSE; }
void TcgUi_ClearWindowWithBattleFill(u8 windowId) { (void)windowId; }
void TcgMessage_GetSideName(u8 side, u8 *out) { (void)side; out[0] = 0; }
void TcgMessage_GetSlotName(u8 side, u8 slot, u8 *out) { (void)side; (void)slot; out[0] = 0; }
void TcgMessage_GetSlotNameMid(u8 side, u8 slot, u8 *out) { (void)side; (void)slot; out[0] = 0; }
void TcgMessage_GetSlotNameEx(u8 side, u8 slot, u8 *out, bool8 capitalizePrefix) { (void)side; (void)slot; (void)capitalizePrefix; out[0] = 0; }
void TcgMessage_LowercaseSidePrefix(u8 *name) { (void)name; }
void TcgMessage_GetBattlerName(u8 battler, u8 *out) { (void)battler; out[0] = 0; }
void TcgMessage_BuildPlayerRetreat(u8 benchSlot, u8 *comeBack, u8 *go) { (void)benchSlot; comeBack[0] = 0; go[0] = 0; }
void TcgMessage_BuildOpponentRetreat(u8 benchSlot, u8 *withdrew, u8 *sentOut) { (void)benchSlot; withdrew[0] = 0; sentOut[0] = 0; }
void TcgMessage_BuildPlayerTrainerResult(u16 cardId, u8 target, const u8 *targetNick, u8 *line) { (void)cardId; (void)target; (void)targetNick; line[0] = 0; }
void TcgMessage_BuildOpponentTrainerResult(u16 cardId, u8 *line) { (void)cardId; line[0] = 0; }
void TcgMessage_BuildOpponentPlay(u16 cardId, u8 *line) { (void)cardId; line[0] = 0; }
void TcgMessage_BuildOpponentSentOut(u8 *line) { line[0] = 0; }
void TcgMessage_BuildOpponentPlace(u16 cardId, u8 *line) { (void)cardId; line[0] = 0; }
void TcgMessage_BuildPlayerPlay(u16 cardId, u8 *line) { (void)cardId; line[0] = 0; }
void TcgMessage_BuildPlayerPlace(u16 cardId, u8 slot, u8 *line) { (void)cardId; (void)slot; line[0] = 0; }
void TcgMessage_Reset(void) {}
bool32 TcgMessage_Cancel(u8 owner) { (void)owner; return FALSE; }
void TcgMessage_Show(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
void TcgMessage_ShowWait(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
bool32 TcgMessage_Queue(u8 windowId, const u8 *text, u16 autoDelay) { (void)windowId; (void)text; (void)autoDelay; return TRUE; }
bool32 TcgMessage_IsBusy(void) { return FALSE; }
bool32 TcgMessage_IsWaitingForInput(void) { return FALSE; }
bool32 TcgMessage_AutoPrintStillHolding(void) { return FALSE; }
bool32 TcgMessage_IsPrinting(u8 windowId) { (void)windowId; return FALSE; }
void TcgMessage_PrepareWindow(u8 windowId) { (void)windowId; }
void TcgMessage_Print(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
void TcgMessage_PrintManual(u8 windowId, const u8 *text) { (void)windowId; (void)text; }
u32 TcgMessage_GetProgressAge(void) { return 0; }
bool32 TcgMessage_IsBusyRaw(void) { return FALSE; }
void TcgEffect_ResetMessages(void) { ResetCapturedMessages(); }
void TcgEffect_QueueMessage(const u8 *text) { CaptureTestMessage(text); }
void TcgEffect_QueueMessageAuto(const u8 *text) { CaptureTestMessage(text); }
void TcgEffect_FlushMessages(void) {}
void PlaySE(u16 songId) { (void)songId; }
u16 Random(void) { return 0; }
u32 Random32(void) { return 0; }
u32 RandomUniform(u32 tag, u32 lo, u32 hi) { (void)tag; return lo; }
u8 *StringCopy(u8 *dst, const u8 *src) { while (*src) *dst++ = *src++; *dst = 0; return dst; }
u8 *StringAppend(u8 *dst, const u8 *src) { return StringCopy(dst + strlen((const char *)dst), src); }
u8 *StringCopyN(u8 *dest, const u8 *src, u8 n) { memmove(dest, src, n); return dest + n; }
u32 StringLength(const u8 *str) { return (u32)strlen((const char *)str); }
u8 *ConvertIntToDecimalStringN(u8 *dest, s32 value, enum StringConvertMode mode, u8 n)
{
    char tmp[16];
    size_t len;
    (void)mode;
    snprintf(tmp, sizeof(tmp), "%d", (int)value);
    len = strlen(tmp);
    if (n != 0 && len > n)
        len = n;
    memcpy(dest, tmp, len);
    dest[len] = 0;
    return dest + len;
}
void StringGet_Nickname(u8 *str) { (void)str; }

const u8 *GetSpeciesName(u16 species)
{
    static const u8 sBulbasaur[] = {
        CHAR_B, CHAR_U, CHAR_L, CHAR_B, CHAR_A, CHAR_S, CHAR_A, CHAR_U, CHAR_R, EOS
    };
    static const u8 sMetapod[] = {
        CHAR_M, CHAR_E, CHAR_T, CHAR_A, CHAR_P, CHAR_O, CHAR_D, EOS
    };
    static const u8 sNidoranF[] = {
        CHAR_N, CHAR_I, CHAR_D, CHAR_O, CHAR_R, CHAR_A, CHAR_N, CHAR_FEMALE, EOS
    };
    static const u8 sNidoranM[] = {
        CHAR_N, CHAR_I, CHAR_D, CHAR_O, CHAR_R, CHAR_A, CHAR_N, CHAR_MALE, EOS
    };
    static const u8 sUnknown[] = { CHAR_QUESTION_MARK, CHAR_QUESTION_MARK, EOS };

    switch (species)
    {
    case SPECIES_BULBASAUR: return sBulbasaur;
    case SPECIES_METAPOD: return sMetapod;
    case SPECIES_NIDORAN_F: return sNidoranF;
    case SPECIES_NIDORAN_M: return sNidoranM;
    default: return sUnknown;
    }
}

static const u8 sStubItemName[] = "POTION";
static const u8 sStubItemDescription[] = "Heals 20 HP.";
const u8 *GetItemName(enum Item itemId)
{
    return (itemId == ITEM_POTION) ? sStubItemName : NULL;
}
const u8 *GetItemDescription(enum Item itemId)
{
    return (itemId == ITEM_POTION) ? sStubItemDescription : NULL;
}
void *memset_stub_unused;
struct Pokemon *GetBattlerMon(int battler) { return &gParties[battler == B_BATTLER_0 ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A][0]; }
enum BattlerId GetBattlerAtPosition(enum BattlerPosition position)
{
    switch (position)
    {
    case B_POSITION_PLAYER_LEFT: return B_BATTLER_0;
    case B_POSITION_OPPONENT_LEFT: return B_BATTLER_1;
    case B_POSITION_PLAYER_RIGHT: return B_BATTLER_2;
    default: return B_BATTLER_3;
    }
}
u32 GetMonData(const struct Pokemon *mon, u8 field, ...)
{
    if (mon == NULL)
        return 0;
    switch (field)
    {
    case MON_DATA_SPECIES: return mon->species;
    case MON_DATA_HP: return mon->hp;
    case MON_DATA_MAX_HP: return mon->maxHp;
    case MON_DATA_STATUS: return mon->status;
    case MON_DATA_PERSONALITY: return mon->personality;
    default: return 0;
    }
}
void SetMonData(struct Pokemon *mon, u8 field, const void *value)
{
    if (mon == NULL || value == NULL)
        return;
    switch (field)
    {
    case MON_DATA_STATUS: mon->status = *(const u32 *)value; break;
    case MON_DATA_HP: mon->hp = *(const u16 *)value; break;
    case MON_DATA_NICKNAME: memcpy(mon->personality ? (void *)mon : (void *)mon, value, 0); break;
    default: break;
    }
}
void ZeroMonData(struct Pokemon *mon) { if (mon != NULL) memset(mon, 0, sizeof(*mon)); }

/* ------------------------------------------------------------------------- */
/* Baseline tests                                                            */
/* ------------------------------------------------------------------------- */

static void ResetTestState(void)
{
    memset(&gTcgBattleState, 0, sizeof(gTcgBattleState));
    gTcgBattleState.pendingHandCardIndex = 0xFF;
    memset(&gTcgHand, 0, sizeof(gTcgHand));
    memset(gParties, 0, sizeof(gParties));
    memset(gPartiesCount, 0, sizeof(gPartiesCount));
    memset(gBattleMons, 0, sizeof(gBattleMons));
    gBattlersCount = 2;
    gBattleTypeFlags = 0;
    gBattleTurnCounter = 1;
    sCoinFlip = TRUE;
    sCanReceiveStatus = TRUE;
    sStatusSetCalls = 0;
    sConfusionSetCalls = 0;
    sCoinFlipCalls = 0;
    ResetCapturedMessages();
}

static void TestHandBounds(void)
{
    ResetTestState();
    TcgHand_Reset();
    for (u8 i = 0; i < TCG_HAND_MAX; i++)
        Check(TcgHand_AddCard(CARD_BULBASAUR_LV12 + i), "hand accepts up to TCG_HAND_MAX cards");
    Check(!TcgHand_AddCard(CARD_BULBASAUR_LV12), "hand rejects the 11th card");
    Check(TcgHand_RemoveAt(4), "middle card can be removed");
    Check(TcgHand_GetCount() == TCG_HAND_MAX - 1, "remove shifts count by one");
    Check(TcgHand_GetCard(4) == CARD_BULBASAUR_LV12 + 5, "remove shifts following cards left");

    TcgHand_Reset();
    TcgHand_AddCard(CARD_POTION);
    TcgHand_AddCard(CARD_BILL);
    TcgHand_AddCard(CARD_BULBASAUR_LV12);
    Check(TcgHand_RemoveAt(0), "first card can be removed before restoring it");
    Check(TcgHand_InsertCard(CARD_POTION, 0), "removed card reinserts at its original slot");
    Check(TcgHand_GetCount() == 3
       && TcgHand_GetCard(0) == CARD_POTION
       && TcgHand_GetCard(1) == CARD_BILL
       && TcgHand_GetCard(2) == CARD_BULBASAUR_LV12,
          "reinserting a removed hand card restores its exact order instead of appending to the tail");
}

static void TestHandCardConservationAtLimit(void)
{
    ResetTestState();
    TcgHand_Reset();
    for (u8 i = 0; i < TCG_HAND_MAX; i++)
        Check(TcgHand_AddCard(CARD_BULBASAUR_LV12 + i), "hand fills to TCG_HAND_MAX");
    Check(!TcgHand_ReturnCard(CARD_POTION), "full hand rejects a returned card");
    Check(TcgHand_GetCount() == TCG_HAND_MAX, "rejected return leaves the hand count unchanged");
    Check(TcgHand_RemoveAt(9), "edge slot can be removed");
    Check(TcgHand_ReturnCard(CARD_POTION), "return succeeds after freeing a slot");
    Check(TcgHand_GetCount() == TCG_HAND_MAX, "returned card restores the hand count");
    Check(TcgHand_GetCard(TCG_HAND_MAX - 1) == CARD_POTION, "returned card stays at the tail");
}

static void TestOpeningHandBasicExcludesFossilAndDoll(void)
{
    bool8 hasBasic = FALSE;
    bool8 fossilStillInHand = FALSE;

    ResetTestState();
    TcgHand_Reset();
    gTcgBattleState.playerDeckRemaining[0] = CARD_MYSTERIOUS_FOSSIL;
    gTcgBattleState.playerDeckRemaining[1] = CARD_CLEFAIRY_DOLL;
    gTcgBattleState.playerDeckRemaining[2] = CARD_SNORLAX_LV20;
    gTcgBattleState.playerDeckRemainingCount = 3;
    TcgHand_AddCard(CARD_MYSTERIOUS_FOSSIL);
    TcgHand_AddCard(CARD_CLEFAIRY_DOLL);
    TcgHand_AddCard(CARD_POTION);
    TcgHand_AddCard(CARD_BILL);
    TcgHand_AddCard(CARD_SLEEP);
    TcgHand_RepairOpeningHand();
    for (u8 i = 0; i < TcgHand_GetCount(); i++)
    {
        if (TcgHand_GetCard(i) == CARD_SNORLAX_LV20)
            hasBasic = TRUE;
        if (TcgHand_GetCard(i) == CARD_MYSTERIOUS_FOSSIL)
            fossilStillInHand = TRUE;
    }
    Check(hasBasic,
          "opening hand repair brings in a real Basic when only Mysterious Fossil/Clefairy Doll are present");
    Check(fossilStillInHand && TcgHand_GetCount() == 5
       && gTcgBattleState.playerDeckRemainingCount == 3,
          "opening hand repair keeps item-Pokemon in hand and conserves the deck");
}

static void TestTurnOwnershipContract(void)
{
    ResetTestState();
    TcgTurn_Reset();
    Check(TcgTurn_Begin(B_SIDE_PLAYER), "turn starts for the active side");
    Check(gTcgBattleState.currentTurnSide == B_SIDE_PLAYER, "turn side records the player");
    Check(!TcgTurn_Begin(B_SIDE_OPPONENT), "duplicate turn start is rejected");
    Check(TcgTurn_IsActiveSide(B_SIDE_PLAYER), "active side predicate is true");
    Check(!TcgTurn_IsActiveSide(B_SIDE_OPPONENT), "inactive side predicate is false");
    TcgTurn_SetBusyOwner(TCG_BUSY_MESSAGE, TRUE);
    Check(TcgTurn_IsBusy(), "busy owner marks the turn busy");
    Check(gTcgBattleState.busyOwner == TCG_BUSY_MESSAGE, "busy owner is recorded");
    TcgTurn_End();
    Check(!TcgTurn_IsBusy(), "turn end clears the busy lock");
    TcgTurn_Supervise();
    Check(gTcgBattleState.busyOwner == TCG_BUSY_NONE, "turn supervision clears the stale busy owner");
    Check(gTcgBattleState.currentTurnSide == B_SIDE_OPPONENT, "turn end hands control to the rival");
    Check(TcgTurn_Begin(B_SIDE_OPPONENT), "the next side can start after turn end");
    Check(TcgTurn_IsActiveSide(B_SIDE_OPPONENT), "the next side owns the new turn");
}

static void TestFlowGuardDeadlineAndProgress(void)
{
    struct TcgFlowGuard guard;

    TcgFlowGuard_Reset(&guard);
    Check(!guard.active, "fresh flow guard is inactive");
    TcgFlowGuard_Arm(&guard, TCG_FLOW_WAIT_POWER, B_BATTLER_0, TCG_FLOW_STAGE_RUNNING, 4);
    Check(guard.active && guard.kind == TCG_FLOW_WAIT_POWER, "flow guard records its wait kind");
    Check(!TcgFlowGuard_Update(&guard, 0x100, FALSE), "first no-progress frame is accepted");
    Check(!TcgFlowGuard_Update(&guard, 0x100, FALSE), "second no-progress frame is accepted");
    Check(TcgFlowGuard_Update(&guard, 0x100, FALSE) == FALSE, "third no-progress frame is accepted");
    Check(TcgFlowGuard_Update(&guard, 0x100, FALSE), "flow guard expires at the frame budget");
    Check(TcgFlowGuard_IsStalled(&guard), "stalled predicate mirrors the budget");

    TcgFlowGuard_Arm(&guard, TCG_FLOW_WAIT_TRAINER, B_BATTLER_0, TCG_FLOW_STAGE_MESSAGE, 3);
    Check(!TcgFlowGuard_Update(&guard, 0x100, FALSE), "new wait restarts the deadline");
    Check(!TcgFlowGuard_Update(&guard, 0x200, FALSE), "signature progress resets the deadline");
    Check(!TcgFlowGuard_Update(&guard, 0x200, TRUE), "message/animation ownership resets the deadline");
    Check(!TcgFlowGuard_Update(&guard, 0x200, FALSE), "stall count restarts after owner progress");
    Check(!TcgFlowGuard_Update(&guard, 0x200, FALSE), "second frame after restart stays within budget");
    Check(TcgFlowGuard_Update(&guard, 0x200, FALSE), "third frame after restart reaches budget");
    TcgFlowGuard_Disarm(&guard);
    Check(!guard.active && !TcgFlowGuard_Update(&guard, 0x200, FALSE), "disarmed guard never expires");
}

static void TestRivalFirstIntroTurnContract(void)
{
    ResetTestState();
    TcgTurn_Reset();
    Check(TcgTurn_Begin(B_SIDE_OPPONENT), "rival-first opening starts with no player Active");
    Check(TcgTurn_IsActiveSide(B_SIDE_OPPONENT), "rival owns the opening turn");
    TcgTurn_SetBusy(TRUE);
    Check(TcgTurn_IsBusy(), "opening rival turn marks busy");
    TcgTurn_End();
    Check(!TcgTurn_IsBusy(), "turn end clears busy during rival-first opening");
    Check(!TcgTurn_IsActiveSide(B_SIDE_OPPONENT), "rival-first opening hands over to the player");
    Check(TcgTurn_Begin(B_SIDE_PLAYER), "player turn starts after the rival opening");
    Check(TcgTurn_IsActiveSide(B_SIDE_PLAYER), "player owns the next turn");
    TcgTurn_End();
    Check(!TcgTurn_IsBusy() && gTcgBattleState.busyOwner == TCG_BUSY_NONE,
          "turn end clears both busy flags");
    Check(gTcgBattleState.currentTurnSide == B_SIDE_OPPONENT, "turn end alternates back to the rival");
}

static void TestDiggerIsBoundedAndDeterministic(void)
{
    ResetTestState();
    TcgHand_Reset();
    CreateTempMonFromCardId(&gParties[B_TRAINER_PLAYER][0], CARD_BULBASAUR_LV12);
    CreateTempMonFromCardId(&gParties[B_TRAINER_OPPONENT_A][0], CARD_SNORLAX_LV20);
    gBattleMons[B_BATTLER_0].hp = 50;
    gBattleMons[B_BATTLER_1].hp = 50;
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    gPartiesCount[B_TRAINER_OPPONENT_A] = 1;
    sCoinFlip = FALSE;
    TcgHand_AddCard(CARD_DIGGER);
    gTcgBattleState.pendingTrainerCard = CARD_DIGGER;
    TcgHand_RemoveAt(0);
    ExecuteTrainerCardEffect(CARD_DIGGER, B_BATTLER_0, 0);
    Check(sCoinFlipCalls == TCG_FLOW_DIGGER_MAX_FLIPS,
          "Digger coin loop stops at the configured flip cap");
    Check(gParties[B_TRAINER_PLAYER][0].hp == 40,
          "Digger fallback deterministically damages the first flipper");
    gTcgBattleState.pendingTrainerCard = 0;

    ResetTestState();
    TcgHand_Reset();
    CreateTempMonFromCardId(&gParties[B_TRAINER_PLAYER][0], CARD_BULBASAUR_LV12);
    CreateTempMonFromCardId(&gParties[B_TRAINER_OPPONENT_A][0], CARD_SNORLAX_LV20);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    gPartiesCount[B_TRAINER_OPPONENT_A] = 1;
    sCoinFlip = TRUE;
    TcgHand_AddCard(CARD_DIGGER);
    gTcgBattleState.pendingTrainerCard = CARD_DIGGER;
    TcgHand_RemoveAt(0);
    ExecuteTrainerCardEffect(CARD_DIGGER, B_BATTLER_0, 0);
    Check(sCoinFlipCalls == 1, "Digger resolves on the first heads without extra flips");
    Check(gParties[B_TRAINER_PLAYER][0].hp == 40,
          "Digger heads damages the current flipper once");
    gTcgBattleState.pendingTrainerCard = 0;
}

static void TestFieldActionIdsAreUnique(void)
{
    static const u8 actions[] = {
        TCG_FIELD_ACTION_PLACE_BASIC,
        TCG_FIELD_ACTION_EVOLVE,
        TCG_FIELD_ACTION_SETUP_ACTIVE,
        TCG_FIELD_ACTION_TRAINER_TARGET,
        TCG_FIELD_ACTION_PROMOTE_ACTIVE,
        TCG_FIELD_ACTION_RETREAT,
        TCG_FIELD_ACTION_POWER_TARGET,
        TCG_FIELD_ACTION_BENCH_SNIPER,
    };
    for (u32 i = 0; i < ARRAY_COUNT(actions); i++)
        for (u32 j = i + 1; j < ARRAY_COUNT(actions); j++)
            Check(actions[i] != actions[j], "every field-action id is unique");
}

static bool CardInPlayerZones(u16 cardId)
{
    for (u8 i = 0; i < TcgHand_GetCount(); i++)
        if (TcgHand_GetCard(i) == cardId)
            return TRUE;
    for (u8 i = 0; i < gTcgBattleState.playerDiscardCount; i++)
        if (gTcgBattleState.playerDiscardPile[i] == cardId)
            return TRUE;
    return FALSE;
}

static void TestTrainerCardConservationOnFailure(void)
{
    static const u16 cards[] = { CARD_BILLS_TELEPORTER, CARD_SLEEP };
    for (u32 c = 0; c < ARRAY_COUNT(cards); c++)
    {
        u16 cardId = cards[c];
        ResetTestState();
        TcgHand_Reset();
        TcgHand_AddCard(cardId);
        gTcgBattleState.pendingTrainerCard = cardId;
        TcgHand_RemoveAt(0);
        sCoinFlip = FALSE; /* deterministic Tails: effect returns FALSE */
        bool8 success = ExecuteTrainerCardEffect(cardId, B_BATTLER_0, 0);
        if (!TcgTrainerRules_ShouldConsume(cardId, success))
            TcgHand_ReturnCard(cardId);
        gTcgBattleState.pendingTrainerCard = 0;
        Check(CardInPlayerZones(cardId),
              "failed consumed Trainer card must remain in hand or discard (baseline H4.3)");
    }
}

static void TestTrainerSelectionListsAndCancel(void)
{
    u16 options[20];
    u16 chosen;
    u8 count;

    ResetTestState();
    TcgHand_Reset();
    TcgHand_AddCard(CARD_POTION);
    TcgHand_AddCard(CARD_BULBASAUR_LV12);
    TcgHand_AddCard(CARD_BILL);
    gTcgBattleState.playerDeckRemaining[0] = CARD_BULBASAUR_LV12;
    gTcgBattleState.playerDeckRemaining[1] = CARD_POTION;
    gTcgBattleState.playerDeckRemainingCount = 2;
    gTcgBattleState.playerDiscardPile[0] = CARD_POTION;
    gTcgBattleState.playerDiscardPile[1] = CARD_BULBASAUR_LV12;
    gTcgBattleState.playerDiscardPile[2] = CARD_POTION;
    gTcgBattleState.playerDiscardCount = 3;

    Check(TcgTrainerRules_GetCount() == 48, "48 Trainer rules are indexed");
    Check(TcgTrainerRules_GetByIndex(0) != NULL && TcgTrainerRules_GetByIndex(48) == NULL,
          "rule iteration stops at the table end");
    Check(TcgTrainerRules_IsDarkEvolution(CARD_DARK_GOLBAT),
          "dark evolution lookup uses the card ID table");
    Check(!TcgTrainerRules_IsDarkEvolution(CARD_BULBASAUR_LV12),
          "non-evolution card is not a dark evolution");
    Check(!TcgTrainerCards_SelectionRequired(CARD_BILL),
          "ordinary draw Trainer has no selector");
    Check(!TcgTrainerCards_SelectionRequired(CARD_POKE_RECEIVER),
          "Poke Receiver flips its coin before any card choice");
    Check(!TcgTrainerCards_SelectionRequired(CARD_RECYCLE),
          "Recycle flips its coin before any discard choice");
    Check(TcgTrainerCards_SelectionRequired(CARD_ITEM_FINDER),
          "Item Finder has an interactive selector");
    Check(TcgTrainerCards_GetSelectionStageCount(CARD_POKEMON_TRADER) == 2,
          "Pokemon Trader has two selector stages");
    Check(TcgTrainerCards_GetSelectionStageCount(CARD_NIGHTLY_GARBAGE_RUN) == 3,
          "Nightly Garbage Run has up to three selector picks");
    {
        static const u16 selectorFamily[] = {
            CARD_ITEM_FINDER, CARD_COMPUTER_SEARCH, CARD_POKEMON_TRADER,
            CARD_MASTER_BALL, CARD_RECYCLE, CARD_POKEMON_RECALL, CARD_BILLS_PC,
            CARD_MOON_STONE, CARD_THE_BOSSS_WAY, CARD_POKE_RECEIVER,
            CARD_FOSSIL_EXCAVATION, CARD_REVIVE, CARD_MAX_REVIVE,
            CARD_POKEMON_FLUTE, CARD_NIGHTLY_GARBAGE_RUN,
        };
        u32 interactive = 0;

        for (u32 i = 0; i < ARRAY_COUNT(selectorFamily); i++)
        {
            u16 cardId = selectorFamily[i];
            u8 stages = TcgTrainerCards_GetSelectionStageCount(cardId);
            bool8 expectedInteractive = cardId != CARD_POKE_RECEIVER
                                     && cardId != CARD_RECYCLE;

            if (expectedInteractive)
                interactive++;
            Check((stages > 0) == expectedInteractive,
                  "Trainer selector stage count distinguishes interactive pickers from coin-first cards");
            Check(TcgTrainerCards_SelectionRequired(cardId) == expectedInteractive,
                  "Trainer selector requirement follows its stage count");
        }
        Check(ARRAY_COUNT(selectorFamily) == 15,
              "15 search/recovery Trainer cards form the selector family");
        Check(interactive == 13,
              "13 Trainer pickers stay interactive; Poke Receiver and Recycle remain deterministic");
    }

    count = TcgTrainerCards_BuildSelectionList(CARD_RECYCLE, B_SIDE_PLAYER, 0,
                                               NULL, 0, options, ARRAY_COUNT(options));
    Check(count == 3, "Recycle lists every discard card");
    chosen = CARD_POTION;
    count = TcgTrainerCards_BuildSelectionList(CARD_RECYCLE, B_SIDE_PLAYER, 0,
                                               &chosen, 1, options, ARRAY_COUNT(options));
    Check(count == 2, "Recycle excludes only one chosen occurrence");

    count = TcgTrainerCards_BuildSelectionList(CARD_ITEM_FINDER, B_SIDE_PLAYER, 0,
                                               NULL, 0, options, ARRAY_COUNT(options));
    Check(count == 2, "Item Finder lists only Item cards from discard");
    count = TcgTrainerCards_BuildSelectionList(CARD_REVIVE, B_SIDE_PLAYER, 0,
                                               NULL, 0, options, ARRAY_COUNT(options));
    Check(count == 1 && options[0] == CARD_BULBASAUR_LV12,
          "Revive lists only non-special Basic Pokemon from discard");
    count = TcgTrainerCards_BuildSelectionList(CARD_POKEMON_TRADER, B_SIDE_PLAYER, 0,
                                               NULL, 0, options, ARRAY_COUNT(options));
    Check(count == 1 && options[0] == CARD_BULBASAUR_LV12,
          "Pokemon Trader stage 0 lists hand Pokemon");
    count = TcgTrainerCards_BuildSelectionList(CARD_POKEMON_TRADER, B_SIDE_PLAYER, 1,
                                               NULL, 0, options, ARRAY_COUNT(options));
    Check(count == 1 && options[0] == CARD_BULBASAUR_LV12,
          "Pokemon Trader stage 1 lists deck Pokemon");
    count = TcgTrainerCards_BuildSelectionList(CARD_MASTER_BALL, B_SIDE_PLAYER, 0,
                                               NULL, 0, options, ARRAY_COUNT(options));
    Check(count == 1 && options[0] == CARD_BULBASAUR_LV12,
          "Master Ball lists Pokemon in the top seven cards");
    count = TcgTrainerCards_BuildSelectionList(CARD_MOON_STONE, B_SIDE_PLAYER, 0,
                                               NULL, 0, options, ARRAY_COUNT(options));
    Check(count == 0, "Moon Stone skips cards that are not Colorless evolutions");

    ResetTestState();
    TcgHand_Reset();
    TcgHand_AddCard(CARD_POTION);
    TcgHand_AddCard(CARD_BILL);
    TcgHand_RemoveAt(0);
    gTcgBattleState.pendingTrainerCard = CARD_POTION;
    gTcgBattleState.pendingHandCardIndex = 0;
    gTcgBattleState.pendingTrainerTarget = 2;
    gTcgBattleState.pendingFieldCard = CARD_POTION;
    gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_TRAINER_TARGET;
    gTcgBattleState.pendingTrainerSelections[0] = CARD_POTION;
    gTcgBattleState.pendingTrainerSelectionCount = 1;
    TcgTurn_SetBusy(TRUE);
    TcgTrainerCards_CancelPendingUse(B_SIDE_PLAYER);
    Check(TcgHand_GetCount() == 2
       && TcgHand_GetCard(0) == CARD_POTION
       && TcgHand_GetCard(1) == CARD_BILL,
          "cancelling a pending Trainer restores it to its original hand slot");
    Check(gTcgBattleState.pendingTrainerCard == 0
       && gTcgBattleState.pendingHandCardIndex == 0xFF
       && gTcgBattleState.pendingTrainerTarget == 0
       && gTcgBattleState.pendingFieldCard == 0
       && gTcgBattleState.pendingFieldAction == TCG_FIELD_ACTION_NONE
       && gTcgBattleState.pendingTrainerSelectionCount == 0
       && gTcgBattleState.pendingTrainerSelections[0] == 0,
          "cancelling clears pending Trainer and field state");
    Check(!TcgTurn_IsBusy(), "cancelling releases the busy flag");

    gTcgBattleState.pendingTrainerTarget = 2;
    gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_TRAINER_TARGET;
    gTcgBattleState.pendingTrainerSelectionCount = 1;
    TcgTurn_SetBusy(TRUE);
    TcgTrainerCards_CancelPendingUse(B_SIDE_OPPONENT);
    Check(gTcgBattleState.pendingTrainerCard == 0
       && gTcgBattleState.pendingTrainerTarget == 0
       && gTcgBattleState.pendingFieldAction == TCG_FIELD_ACTION_NONE
       && gTcgBattleState.pendingTrainerSelectionCount == 0
       && !TcgTurn_IsBusy(),
          "rival cancellation clears pending state and busy flag");
}

static void TestSleepRespectsStatusImmunity(void)
{
    ResetTestState();
    gParties[B_TRAINER_PLAYER][0].cardId = CARD_BULBASAUR_LV12;
    gParties[B_TRAINER_PLAYER][0].species = SPECIES_BULBASAUR;
    gParties[B_TRAINER_PLAYER][0].hp = 50;
    gParties[B_TRAINER_PLAYER][0].maxHp = 50;
    gParties[B_TRAINER_OPPONENT_A][0].cardId = CARD_SNORLAX_LV20;
    gParties[B_TRAINER_OPPONENT_A][0].species = SPECIES_SNORLAX;
    gParties[B_TRAINER_OPPONENT_A][0].hp = 50;
    gParties[B_TRAINER_OPPONENT_A][0].maxHp = 50;
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    gPartiesCount[B_TRAINER_OPPONENT_A] = 1;
    gBattleMons[B_BATTLER_0].species = SPECIES_BULBASAUR;
    gBattleMons[B_BATTLER_0].hp = 50;
    gBattleMons[B_BATTLER_0].maxHP = 50;
    gBattleMons[B_BATTLER_1].species = SPECIES_SNORLAX;
    gBattleMons[B_BATTLER_1].hp = 50;
    gBattleMons[B_BATTLER_1].maxHP = 50;
    sCanReceiveStatus = FALSE;
    sCoinFlip = TRUE;
    ExecuteTrainerCardEffect(CARD_SLEEP, B_BATTLER_0, 0);
    Check(sStatusSetCalls == 0, "Sleep must not ignore status immunity (baseline H4.4)");
}

static void TestImakuniRespectsStatusImmunity(void)
{
    ResetTestState();
    gParties[B_TRAINER_PLAYER][0].cardId = CARD_SNORLAX_LV20;
    gParties[B_TRAINER_PLAYER][0].species = SPECIES_SNORLAX;
    gParties[B_TRAINER_PLAYER][0].hp = 50;
    gParties[B_TRAINER_PLAYER][0].maxHp = 50;
    gBattleMons[B_BATTLER_0].species = SPECIES_SNORLAX;
    gBattleMons[B_BATTLER_0].hp = 50;
    gBattleMons[B_BATTLER_0].maxHP = 50;
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    sCanReceiveStatus = FALSE;
    ExecuteTrainerCardEffect(CARD_IMAKUNI_CARD, B_BATTLER_0, 0);
    Check(sConfusionSetCalls == 0, "Imakuni? must not ignore status immunity (baseline H4.4)");
}

static void TestTrainerRulesSleepPrecondition(void)
{
    ResetTestState();
    gParties[B_TRAINER_OPPONENT_A][0].cardId = CARD_SNORLAX_LV20;
    gParties[B_TRAINER_OPPONENT_A][0].species = SPECIES_SNORLAX;
    gParties[B_TRAINER_OPPONENT_A][0].hp = 50;
    gParties[B_TRAINER_OPPONENT_A][0].maxHp = 50;
    gBattleMons[B_BATTLER_1].species = SPECIES_SNORLAX;
    gBattleMons[B_BATTLER_1].hp = 50;
    gBattleMons[B_BATTLER_1].maxHP = 50;
    gPartiesCount[B_TRAINER_OPPONENT_A] = 1;
    sCanReceiveStatus = FALSE;
    Check(!TcgTrainerRules_CanUse(CARD_SLEEP, B_SIDE_PLAYER),
          "Sleep precondition must reject a status-immune Active (baseline H4.4)");
}

static void SetHostSlot(u8 side, u8 slot, u16 cardId)
{
    u8 trainer = (side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;

    CreateTempMonFromCardId(&gParties[trainer][slot], cardId);
    gParties[trainer][slot].hp = 50;
    gParties[trainer][slot].maxHp = 50;
}

static s32 ModifyHostRule(u16 cardId, u8 slot, s32 base)
{
    const struct TcgAttackRule *rule = TcgAttackRules_Get(cardId, slot);

    return TcgAttackRules_ModifyDamage(rule, B_BATTLER_0, B_BATTLER_1, base, FALSE);
}

static void TestAttackRuleTableMetadata(void)
{
    static const u16 benchCards[] = {
        CARD_BUTTERFREE, CARD_ARBOK_LV27, CARD_DARK_ARBOK, CARD_VENOMOTH_LV22,
        CARD_RAPIDASH_LV30, CARD_DARK_STARMIE, CARD_ARTICUNO_LV35, CARD_RAICHU_LV45,
        CARD_DARK_RAICHU, CARD_ELECTRODE_LV42, CARD_DUGTRIO_LV36, CARD_DUGTRIO_LV40,
        CARD_DARK_MACHOKE, CARD_MACHAMP_LV54, CARD_GRAVELER_LV27, CARD_GRAVELER_LV28,
        CARD_DARK_MAROWAK, CARD_PIDGEY_LV8, CARD_PIDGEOTTO_LV36, CARD_PIDGEOT_LV38,
        CARD_DARK_CLEFABLE,
    };
    static const u8 benchSlots[] = {
        0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0, 0, 1, 0,
    };

    ResetTestState();
    Check(TcgAttackRules_Count() == 210, "attack rule table holds 210 slots (H4.4 + H4.5 redesigns + coin fixes)");
    for (u16 i = 0; i < TcgAttackRules_Count(); i++)
    {
        const struct TcgAttackRule *rule = TcgAttackRules_GetByIndex(i);

        Check(rule != NULL, "rule index resolves inside the table");
        if (rule == NULL)
            continue;
        Check(TcgAttackRules_Get(rule->cardId, rule->moveSlot) == rule,
              "cardId/moveSlot lookup finds the indexed rule");
        Check((rule->damageKind != TCG_DMG_NONE) || (rule->postKind != TCG_POST_NONE),
              "every rule has a damage or post phase");
    }
    Check(TcgAttackRules_GetByIndex(TcgAttackRules_Count()) == NULL,
          "rule iteration stops at the table end");
    Check(TcgAttackRules_Get(CARD_BULBASAUR_LV12, 0) == NULL,
          "plain attacks have no custom rule");

    Check(ARRAY_COUNT(benchCards) == 21, "21 frozen Bench/switch families are covered");
    for (u32 i = 0; i < ARRAY_COUNT(benchCards); i++)
    {
        const struct TcgAttackRule *rule = TcgAttackRules_Get(benchCards[i], benchSlots[i]);

        Check(rule != NULL, "21 Bench/switch families each have a rule entry");
        if (rule != NULL)
            Check(rule->postKind != TCG_POST_NONE, "Bench/switch rule resolves in the post phase");
    }

    // Representative discrepancy phases.
    Check(TcgAttackRules_Get(CARD_BEEDRILL, 0)->damageKind == TCG_DMG_MULTI_COIN, "Twineedle uses 2-coin scaling");
    Check(TcgAttackRules_Get(CARD_ARBOK_LV30, 1)->damageKind == TCG_DMG_POISON_BONUS, "Deadly Poison adds poison bonus");
    Check(TcgAttackRules_Get(CARD_MAGIKARP_LV10, 1)->damageKind == TCG_DMG_ALL_OR_NOTHING, "Dragon Rage is all-or-nothing");
    Check(TcgAttackRules_Get(CARD_SANDSLASH_LV35, 0)->postKind == TCG_POST_SAND_VEIL, "Sand Veil is a damage shield");
    Check(TcgAttackRules_Get(CARD_MEWTWO_LV53, 1)->postKind == TCG_POST_BARRIER, "Barrier is a full effect shield");
    Check(TcgAttackRules_Get(CARD_DARK_WEEZING, 0)->damageKind == TCG_DMG_MASS_EXPLOSION, "Mass Explosion counts Koffing/Weezing");
    Check(TcgAttackRules_Get(CARD_HAUNTER_LV26, 0)->damageKind == TCG_DMG_POLTERGEIST, "Poltergeist counts foe Trainer cards");
    Check(TcgAttackRules_IsBenchOnly(CARD_DARK_STARMIE, 0), "Spinning Shower resolves as a Bench-only attack");
    Check(!TcgAttackRules_IsBenchOnly(CARD_BULBASAUR_LV12, 0), "plain attacks are not Bench-only");
    Check(TcgAttackRules_Get(CARD_GYARADOS, 0) == NULL,
          "Gyarados Dragon Rage uses plain 50 damage without a coin flip");
    Check(TcgAttackRules_Get(CARD_TYRANITAR, 0) != NULL, "Tyranitar surrogate inherits Mountain Breaker");
    Check(TcgAttackRules_Get(CARD_JIGGLYPUFF_LV12, 1) != NULL, "Jigglypuff surrogate owns Double-edge");
    Check(TcgAttackRules_Get(CARD_BUTTERFREE, 0)->postKind == TCG_POST_SWITCH_OPP, "Whirlwind still forces a switch");
    Check(TcgAttackRules_Get(CARD_MEWTWO_LV53, 1)->postKind == TCG_POST_BARRIER, "Barrier shield is preserved");
    Check(TcgAttackRules_Get(CARD_DARK_IVYSAUR, 0) != NULL
       && TcgAttackRules_Get(CARD_DARK_IVYSAUR, 0)->postKind == TCG_POST_SNIPE_RANDOM
       && TcgAttackRules_Get(CARD_DARK_IVYSAUR, 0)->pp[0] == 10
       && TcgAttackRules_Get(CARD_DARK_IVYSAUR, 0)->pp[1] == 3,
          "Dark Ivysaur Fury Strikes keeps its 3-target random 10-damage rule");
    Check(TcgAttackRules_Get(CARD_IVYSAUR_LV20, 0) == NULL
       && TcgAttackRules_Get(CARD_IVYSAUR_LV26, 0) == NULL,
          "starter Ivysaur attacks use the generic card-effect pipeline");

    // Preconditions enforced by TcgAttackRules_CanUse.
    ResetTestState();
    Check(!TcgAttackRules_CanUse(TcgAttackRules_Get(CARD_MEWTWO_LV53, 1), B_SIDE_PLAYER, 0),
          "Barrier requires a Psychic Energy");
    gTcgBattleState.slotEnergyByType[B_SIDE_PLAYER][0][ENERGY_PSYCHIC] = 1;
    Check(TcgAttackRules_CanUse(TcgAttackRules_Get(CARD_MEWTWO_LV53, 1), B_SIDE_PLAYER, 0),
          "Barrier is usable with Psychic Energy");
    Check(!TcgAttackRules_CanUse(TcgAttackRules_Get(CARD_ARCANINE_LV34, 1), B_SIDE_PLAYER, 0),
          "Flames of Rage requires 2 Fire Energy");
    gTcgBattleState.slotEnergyByType[B_SIDE_PLAYER][0][ENERGY_FIRE] = 2;
    Check(TcgAttackRules_CanUse(TcgAttackRules_Get(CARD_ARCANINE_LV34, 1), B_SIDE_PLAYER, 0),
          "Flames of Rage is usable with 2 Fire Energy");
}

static void TestAttackRuleDamageScalingInHost(void)
{
    ResetTestState();
    gBattleMons[B_BATTLER_0].maxHP = 100;
    gBattleMons[B_BATTLER_0].hp = 100;

    // Twineedle: 2 coins, 30 damage per head, no base damage.
    sCoinFlip = TRUE;
    Check(ModifyHostRule(CARD_BEEDRILL, 0, 30) == 60, "Twineedle heads/heads deals 60");
    Check(TcgAttackRules_GetSavedHeads() == 2 && TcgAttackRules_GetSavedTails() == 0,
          "Twineedle saves both heads");
    sCoinFlip = FALSE;
    Check(ModifyHostRule(CARD_BEEDRILL, 0, 30) == 0, "Twineedle tails deals 0");
    Check(TcgAttackRules_GetSavedHeads() == 0 && TcgAttackRules_GetSavedTails() == 2,
          "Twineedle saves both tails");
    TcgAttackRules_ResetSaved();
    Check(TcgAttackRules_GetSavedHeads() == 0 && TcgAttackRules_GetSavedTails() == 0,
          "ResetSaved clears coin results");

    // Deadly Poison: +10 only when the defender is already Poisoned.
    gBattleMons[B_BATTLER_1].status1 = 0;
    Check(ModifyHostRule(CARD_ARBOK_LV30, 1, 30) == 30, "Deadly Poison base 30 without poison");
    gBattleMons[B_BATTLER_1].status1 = STATUS1_POISON;
    Check(ModifyHostRule(CARD_ARBOK_LV30, 1, 30) == 40, "Deadly Poison adds 10 when already poisoned");

    // All-or-nothing flips.
    gBattleMons[B_BATTLER_1].status1 = 0;
    sCoinFlip = TRUE;
    Check(ModifyHostRule(CARD_MAGIKARP_LV10, 1, 50) == 50, "Dragon Rage keeps 50 on two heads");
    Check(ModifyHostRule(CARD_KANGASKHAN_LV36, 1, 80) == 80, "Tail Drop keeps 80 on two heads");
    sCoinFlip = FALSE;
    Check(ModifyHostRule(CARD_MAGIKARP_LV10, 1, 50) == 0, "Dragon Rage is 0 on any tails");
    Check(ModifyHostRule(CARD_KANGASKHAN_LV36, 1, 80) == 0, "Tail Drop is 0 on any tails");

    // +N per head attacks.
    sCoinFlip = TRUE;
    Check(ModifyHostRule(CARD_LUGIA, 0, 20) == 60, "Aeroblast adds 20 per head");
    Check(ModifyHostRule(CARD_DARK_FLAREON, 1, 30) == 50, "Playing with Fire adds 20 on heads");
    Check(ModifyHostRule(CARD_GRIMER_LV10, 1, 10) == 30, "Sticky Hands adds 20 on heads");
    Check(ModifyHostRule(CARD_TAUROS_LV35, 0, 20) == 30, "Kicking and Stamping adds 10 on heads");
    sCoinFlip = FALSE;
    Check(ModifyHostRule(CARD_DARK_FLAREON, 1, 30) == 30, "Playing with Fire keeps 30 on tails");
    Check(ModifyHostRule(CARD_GRIMER_LV10, 1, 10) == 10, "Sticky Hands keeps 10 on tails");
    Check(ModifyHostRule(CARD_TAUROS_LV35, 0, 20) == 20, "Kicking and Stamping keeps 20 on tails");

    // Big Eggsplosion flips once per attached Energy.
    ResetTestState();
    gTcgBattleState.slotEnergyCount[B_SIDE_PLAYER][0] = 3;
    sCoinFlip = TRUE;
    Check(ModifyHostRule(CARD_EXEGGUTOR, 1, 20) == 60, "Big Eggsplosion flips 3 coins for 60");

    // Rolling Needle flips 3 coins and adds 10 per head; saves heads for self-damage.
    ResetTestState();
    gBattleMons[B_BATTLER_0].maxHP = 100;
    gBattleMons[B_BATTLER_0].hp = 100;
    sCoinFlip = TRUE;
    Check(ModifyHostRule(CARD_SANDSLASH_LV35, 1, 40) == 70, "Rolling Needle adds 10 per head");
    Check(TcgAttackRules_GetSavedHeads() == 3, "Rolling Needle records heads for self-damage");

    // Seething Anger flips once per damage counter on Machamp.
    ResetTestState();
    gBattleMons[B_BATTLER_0].maxHP = 100;
    gBattleMons[B_BATTLER_0].hp = 70;
    sCoinFlip = TRUE;
    Check(ModifyHostRule(CARD_MACHAMP_LV54, 0, 20) == 50, "Seething Anger flips one coin per damage counter");

    // Dark Amplification flips once per Dark Pokemon on the attacker's Bench.
    ResetTestState();
    SetHostSlot(B_SIDE_PLAYER, 1, CARD_DARK_ARBOK);
    SetHostSlot(B_SIDE_PLAYER, 2, CARD_DARK_GOLBAT);
    sCoinFlip = TRUE;
    Check(ModifyHostRule(CARD_G_RS_MEWTWO, 0, 20) == 60, "Dark Amplification flips for each Dark Bench Pokemon");

    // Poltergeist counts Trainer cards in the opponent's hand.
    ResetTestState();
    gTcgBattleState.opponentHand[0] = CARD_BILLS_TELEPORTER;
    gTcgBattleState.opponentHand[1] = CARD_SLEEP;
    gTcgBattleState.opponentHand[2] = CARD_BULBASAUR_LV12;
    gTcgBattleState.opponentHandCount = 3;
    Check(ModifyHostRule(CARD_HAUNTER_LV26, 0, 10) == 20, "Poltergeist deals 10 per Trainer in the foe hand");

    // Mass Explosion counts every Koffing/Weezing/Dark Weezing in play.
    ResetTestState();
    SetHostSlot(B_SIDE_PLAYER, 0, CARD_DARK_WEEZING);
    SetHostSlot(B_SIDE_PLAYER, 1, CARD_KOFFING_LV13);
    SetHostSlot(B_SIDE_OPPONENT, 1, CARD_KOFFING_LV13);
    Check(ModifyHostRule(CARD_DARK_WEEZING, 0, 20) == 60, "Mass Explosion scales with Koffing/Weezing in play");
}

static void TestReferenceCoinFixesInHost(void)
{
    const struct TcgAttackRule *rule;

    ResetTestState();
    rule = TcgAttackRules_Get(CARD_DARK_NINETALES, 0);
    Check(rule != NULL && rule->postKind == TCG_POST_SKIP_DRAW && rule->pp[0] == TCG_COND_TAILS,
          "Perplex checks Tails for the skipped draw");
    sCoinFlip = TRUE;
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gTcgBattleState.skipDrawSide[B_SIDE_OPPONENT] == 0,
          "Perplex Heads leaves the opponent's next draw intact");
    ResetTestState();
    sCoinFlip = FALSE;
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gTcgBattleState.skipDrawSide[B_SIDE_OPPONENT] == 1,
          "Perplex Tails skips the opponent's next draw");

    ResetTestState();
    rule = TcgAttackRules_Get(CARD_SHELLDER_LV8, 1);
    Check(rule != NULL && rule->postKind == TCG_POST_GUARD
       && rule->pp[0] == 1 && rule->pp[2] == TCG_COND_HEADS,
          "Hide in Shell flips for its damage shield");
    sCoinFlip = TRUE;
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gTcgBattleState.attackShield[B_BATTLER_0] == 1,
          "Hide in Shell Heads sets the full damage shield");
    ResetTestState();
    sCoinFlip = FALSE;
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gTcgBattleState.attackShield[B_BATTLER_0] == 0 && sNoEffectCalls == 1,
          "Hide in Shell Tails leaves no shield and reports no effect");

    ResetTestState();
    rule = TcgAttackRules_Get(CARD_DARK_WARTORTLE, 1);
    Check(rule != NULL && rule->postKind == TCG_POST_MIRROR_SHELL,
          "Mirror Shell uses the reflection handler instead of a coin shield");
    ResetTestState();
    rule = TcgAttackRules_Get(CARD_CHANSEY_LV55, 0);
    Check(rule != NULL && rule->postKind == TCG_POST_GUARD
       && rule->pp[0] == 1 && rule->pp[2] == TCG_COND_HEADS,
          "Scrunch flips for its damage shield");

    ResetTestState();
    rule = TcgAttackRules_Get(CARD_DARK_CHARMELEON, 1);
    Check(rule != NULL && rule->damageKind == TCG_DMG_ALL_OR_NOTHING
       && rule->dp[0] == 1 && rule->pp[1] == TCG_COND_SAVED_HEADS,
          "Fireball flips one coin and saves Heads for the Fire discard");
    sCoinFlip = TRUE;
    Check(ModifyHostRule(CARD_DARK_CHARMELEON, 1, 20) == 20, "Fireball Heads keeps its damage");
    sCoinFlip = FALSE;
    Check(ModifyHostRule(CARD_DARK_CHARMELEON, 1, 20) == 0, "Fireball Tails does no damage");

    ResetTestState();
    rule = TcgAttackRules_Get(CARD_PONYTA_LV8, 1);
    Check(rule != NULL && rule->postKind == TCG_POST_DISCARD_OWN_ENERGY
       && rule->pp[0] == TCG_COND_TAILS && rule->pp[1] == 1,
          "Fireworks discards 1 own Energy only on Tails");

    ResetTestState();
    gBattleMons[B_BATTLER_0].hp = 50;
    gBattleMons[B_BATTLER_0].maxHP = 50;
    rule = TcgAttackRules_Get(CARD_TAUROS_LV32, 1);
    Check(rule != NULL && rule->damageKind == TCG_DMG_DAMAGE_COUNTERS
       && rule->postKind == TCG_POST_SELF_CONFUSION && rule->pp[0] == TCG_COND_TAILS,
          "Rampage adds damage per damage counter and self-confuses on Tails");
    sCoinFlip = TRUE;
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gBattleMons[B_BATTLER_0].volatiles.confusionTurns == 0,
          "Rampage Heads does not self-confuse");
    gBattleMons[B_BATTLER_0].volatiles.confusionTurns = 0;
    sCoinFlip = FALSE;
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gBattleMons[B_BATTLER_0].volatiles.confusionTurns != 0,
          "Rampage Tails self-confuses");

    ResetTestState();
    rule = TcgAttackRules_Get(CARD_HUNGRY_SNORLAX, 0);
    Check(rule != NULL && rule->postKind == TCG_POST_EAT,
          "Hungry Snorlax Eat places Food counters");
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gTcgBattleState.slotFoodCounters[B_SIDE_PLAYER][0] == 2,
          "Eat caps at 2 Food counters");
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gTcgBattleState.slotFoodCounters[B_SIDE_PLAYER][0] == 2 && sNoEffectCalls == 1,
          "Eat at 2 counters reports no effect without adding another");
    Check(ModifyHostRule(CARD_HUNGRY_SNORLAX, 1, 20) == 80
       && gTcgBattleState.slotFoodCounters[B_SIDE_PLAYER][0] == 0,
          "Rollout adds 30 per Food counter and consumes all counters");
    Check(ModifyHostRule(CARD_HUNGRY_SNORLAX, 1, 20) == 20,
          "Rollout without Food counters stays at its printed 20 damage");

    ResetTestState();
    Check(ModifyHostRule(CARD_NIDORINA_LV22, 0, 10) == 10,
          "Strength in Numbers starts at 10 with no Nido family on the Bench");
    SetHostSlot(B_SIDE_PLAYER, 1, CARD_NIDORAN_F_LV12);
    SetHostSlot(B_SIDE_PLAYER, 2, CARD_NIDORAN_M_LV20);
    Check(ModifyHostRule(CARD_NIDORINA_LV22, 0, 10) == 30,
          "Strength in Numbers adds 10 per Nido family on the Bench");
    ResetTestState();
    Check(ModifyHostRule(CARD_NIDOQUEEN, 0, 20) == 20,
          "Boyfriends starts at 20 with no Nidoking in play");
    SetHostSlot(B_SIDE_PLAYER, 0, CARD_NIDOKING);
    SetHostSlot(B_SIDE_PLAYER, 1, CARD_NIDOKING);
    Check(ModifyHostRule(CARD_NIDOQUEEN, 0, 20) == 60,
          "Boyfriends adds 20 per Nidoking in play");
    ResetTestState();
    Check(ModifyHostRule(CARD_HAUNTER_LV25, 1, 20) == 20,
          "Grudge adds nothing while the opponent has taken no Prizes");
    gTcgBattleState.opponentPrizePoints = 2;
    Check(ModifyHostRule(CARD_HAUNTER_LV25, 1, 20) == 40,
          "Grudge adds 10 per Prize card the opponent has taken");
    ResetTestState();
    gTcgBattleState.slotEnergyByType[B_SIDE_OPPONENT][0][ENERGY_FIRE] = 3;
    gTcgBattleState.slotEnergyCount[B_SIDE_OPPONENT][0] = 3;
    Check(ModifyHostRule(CARD_MEW_LV23, 0, 10) == 30,
          "Psywave deals 10 per Energy attached to the Defending Pokemon");
    ResetTestState();
    gTcgBattleState.slotEnergyByType[B_SIDE_OPPONENT][0][ENERGY_FIRE] = 1;
    gTcgBattleState.slotEnergyByType[B_SIDE_OPPONENT][0][ENERGY_WATER] = 1;
    gTcgBattleState.slotEnergyCount[B_SIDE_OPPONENT][0] = 2;
    Check(ModifyHostRule(CARD_MEW_LV23, 0, 10) == 20,
          "Psywave counts every Energy type attached to the Defending Pokemon");
    ResetTestState();
    SetHostSlot(B_SIDE_PLAYER, 0, CARD_VOLTORB_LV8);
    SetHostSlot(B_SIDE_PLAYER, 1, CARD_VOLTORB_LV8);
    SetHostSlot(B_SIDE_OPPONENT, 0, CARD_VOLTORB_LV8);
    Check(ModifyHostRule(CARD_VOLTORB_LV8, 1, 20) == 50,
          "Group Spark adds 10 per Voltorb in either play area");
}

static char *ReadSourceFile(const char *path);

static bool MoveInfoBlockHasTarget(const char *moves, const char *moveId, const char *target)
{
    char needle[48];
    char targetNeedle[48];
    const char *start;
    const char *open;
    const char *p;
    int depth = 0;

    if (moves == NULL)
        return FALSE;
    snprintf(needle, sizeof(needle), "[%s] =", moveId);
    start = strstr(moves, needle);
    if (start == NULL)
        return FALSE;
    open = strchr(start, '{');
    if (open == NULL)
        return FALSE;
    snprintf(targetNeedle, sizeof(targetNeedle), ".target = %s,", target);
    for (p = open; *p != '\0'; p++)
    {
        if (*p == '{')
        {
            depth++;
        }
        else if (*p == '}')
        {
            depth--;
            if (depth == 0)
                break;
        }
        else if (depth == 1 && strncmp(p, targetNeedle, strlen(targetNeedle)) == 0)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static void TestTcgOpponentTargetingAndSelfDamageText(void)
{
    static const char *const sFixedMoves[] = {
        "MOVE_AGILITY", "MOVE_ALLY_SWITCH", "MOVE_AMNESIA", "MOVE_AQUA_RING",
        "MOVE_AROMATHERAPY", "MOVE_BATON_PASS", "MOVE_BELLY_DRUM", "MOVE_BIDE",
        "MOVE_BULK_UP", "MOVE_CALM_MIND", "MOVE_CONVERSION", "MOVE_DEFENSE_CURL",
        "MOVE_DESTINY_BOND", "MOVE_DETECT", "MOVE_ELECTRIC_TERRAIN", "MOVE_ENDURE",
        "MOVE_FOLLOW_ME", "MOVE_GRASSY_TERRAIN", "MOVE_GRAVITY", "MOVE_GRUDGE",
        "MOVE_HEAL_BELL", "MOVE_HELPING_HAND", "MOVE_IMPRISON", "MOVE_INGRAIN",
        "MOVE_ION_DELUGE", "MOVE_JUNGLE_HEALING", "MOVE_LIFE_DEW", "MOVE_LUNAR_DANCE",
        "MOVE_MAGIC_ROOM", "MOVE_MAGNETIC_FLUX", "MOVE_MAGNET_RISE", "MOVE_MEDITATE",
        "MOVE_MILK_DRINK", "MOVE_MORNING_SUN", "MOVE_POWER_TRICK", "MOVE_PROTECT",
        "MOVE_QUICK_GUARD", "MOVE_SAFEGUARD", "MOVE_SPIKY_SHIELD", "MOVE_STOCKPILE",
        "MOVE_SUBSTITUTE", "MOVE_SUNNY_DAY", "MOVE_SYNTHESIS", "MOVE_TRICK_ROOM",
        "MOVE_WATER_SPORT", "MOVE_WISH",
    };
    static const char *const sSelfTargetMoves[] = {
        "MOVE_REST", "MOVE_RECOVER", "MOVE_BARRIER", "MOVE_HARDEN",
        "MOVE_SWORDS_DANCE", "MOVE_SPLASH",
    };
    char *moves = ReadSourceFile("src/data/moves_info.h");
    char *cards = ReadSourceFile("src/data/tcg_cards.h");
    const struct TcgAttackRule *rule;
    bool allOpponent = TRUE;
    bool allSelf = TRUE;
    u16 oppLost;
    u8 i;

    Check(moves != NULL && cards != NULL,
          "TCG move/card sources are readable for the opponent-target audit");
    if (moves != NULL && cards != NULL)
    {
        for (i = 0; i < ARRAY_COUNT(sFixedMoves); i++)
        {
            if (!MoveInfoBlockHasTarget(moves, sFixedMoves[i], "TARGET_SELECTED"))
                allOpponent = FALSE;
        }
        Check(allOpponent,
              "TCG attacks and opposing effects target the Defending side instead of the user");
        Check(MoveInfoBlockHasTarget(moves, "MOVE_INGRAIN", "TARGET_SELECTED"),
              "Mysterious Powder targets the Defending Pokemon, matching poketcg2-en");
        for (i = 0; i < ARRAY_COUNT(sSelfTargetMoves); i++)
        {
            if (!MoveInfoBlockHasTarget(moves, sSelfTargetMoves[i], "TARGET_USER"))
                allSelf = FALSE;
        }
        Check(allSelf,
              "genuinely self-targeting TCG moves keep TARGET_USER");
        Check(strstr(cards, "Deal 40 HP to 1 random\\nfoe Pok") != NULL
           && strstr(cards, "of your own Pok") == NULL,
              "Ice Breath now describes the reference behavior: a random foe Pokemon");
        Check(strstr(cards, "foe Active type (yours too).") != NULL,
              "Chain Lightning description warns that own Bench Pokemon can be hit");
        Check(strstr(cards, "to foe Bench; tails: own Bench.") != NULL,
              "Blizzard description names your own Bench for Tails");
        Check(strstr(cards, "other than Zapdos.") != NULL,
              "Big Thunder description names its any-other-Pokemon target");
        Check(strstr(cards, "in play; 20 each (yours too).") != NULL,
              "Mass Explosion description warns that own Koffing/Weezing are hit too");
        Check(strstr(cards, "next hit; deal 10 to foe.") != NULL,
              "Destiny Bond description states its 10 damage hits the foe");
    }

    rule = TcgAttackRules_Get(CARD_ARTICUNO_LV37, 0);
    Check(rule != NULL && rule->postKind == TCG_POST_SNIPE_RANDOM && rule->pp[2] == 0,
          "Ice Breath selects its 40 HP target from the opponent's Active and Bench");
    rule = TcgAttackRules_Get(CARD_ZAPDOS_LV68, 0);
    Check(rule != NULL && rule->postKind == TCG_POST_SNIPE_RANDOM && rule->pp[2] == 2,
          "Big Thunder still targets any Pokemon other than Zapdos");

    ResetTestState();
    SetHostSlot(B_SIDE_PLAYER, 0, CARD_ARTICUNO_LV37);
    SetHostSlot(B_SIDE_PLAYER, 1, CARD_BULBASAUR_LV12);
    SetHostSlot(B_SIDE_OPPONENT, 0, CARD_BULBASAUR_LV12);
    SetHostSlot(B_SIDE_OPPONENT, 1, CARD_BULBASAUR_LV12);
    gBattleMons[B_BATTLER_0].species = SPECIES_ARTICUNO;
    gBattleMons[B_BATTLER_0].hp = 50;
    gBattleMons[B_BATTLER_0].maxHP = 50;
    gBattleMons[B_BATTLER_1].species = SPECIES_BULBASAUR;
    gBattleMons[B_BATTLER_1].hp = 50;
    gBattleMons[B_BATTLER_1].maxHP = 50;
    rule = TcgAttackRules_Get(CARD_ARTICUNO_LV37, 0);
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(gBattleMons[B_BATTLER_0].hp == 50
       && GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HP) == 50,
          "Ice Breath never damages the user's Active or Benched Pokemon");
    oppLost = (50 - gBattleMons[B_BATTLER_1].hp)
            + (50 - GetMonData(&gParties[B_TRAINER_OPPONENT_A][1], MON_DATA_HP));
    Check(oppLost == 40,
          "Ice Breath deals its 40 HP damage to the opponent's side");

    free(moves);
    free(cards);
}

static void TestSproutSearchNarrationInHost(void)
{
    const struct TcgAttackRule *rule = TcgAttackRules_Get(CARD_ODDISH_LV8, 1);
    const struct TcgAttackRule *surrogateRule = TcgAttackRules_Get(440, 1);

    Check(rule != NULL
       && rule->postKind == TCG_POST_SEARCH_DECK
       && rule->pp[0] == 6
       && rule->pp[2] == TCG_COND_ALWAYS,
          "Sprout card 41 searches the deck for a matching Basic without a coin flip");
    Check(surrogateRule != NULL
       && surrogateRule->postKind == TCG_POST_SEARCH_DECK
       && surrogateRule->pp[0] == 6
       && surrogateRule->pp[2] == TCG_COND_ALWAYS,
          "Sprout surrogate card 440 shares the unconditional matching-Basic search rule");

    // The reference GB games have no coin flip on Sprout: a matching Basic
    // always goes to the Bench, even when the RNG coin would be Tails.
    ResetTestState();
    TcgHand_Reset();
    CreateTempMonFromCardId(&gParties[B_TRAINER_PLAYER][0], CARD_ODDISH_LV8);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    gTcgBattleState.playerDeckRemaining[0] = CARD_ODDISH_LV8;
    gTcgBattleState.playerDeckRemainingCount = 1;
    sCoinFlip = FALSE;
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(sCoinFlipDeferredCalls == 0,
          "Sprout does not flip a coin");
    Check(sCapturedMessageCount == 1
       && strstr(sCapturedMessages[0], "Basic") != NULL,
          "Sprout queues only the placement line for a matching Basic");
    Check(gTcgBattleState.playerDeckRemainingCount == 0
       && gParties[B_TRAINER_PLAYER][1].cardId == CARD_ODDISH_LV8,
          "Sprout always benches the matching Basic from the deck");

    // No matching Basic: generic failure, never "on Oddish", and no coin flip.
    ResetTestState();
    TcgHand_Reset();
    CreateTempMonFromCardId(&gParties[B_TRAINER_PLAYER][0], CARD_ODDISH_LV8);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    gTcgBattleState.playerDeckRemaining[0] = CARD_BULBASAUR_LV12;
    gTcgBattleState.playerDeckRemainingCount = 1;
    sCoinFlip = FALSE;
    TcgAttackRules_ApplyPost(rule, B_BATTLER_0, B_BATTLER_1);
    Check(sCoinFlipDeferredCalls == 0,
          "Sprout without a matching Basic never asks for a coin flip");
    Check(sCapturedMessageCount == 1
       && strcmp(sCapturedMessages[0], (const char *)TCG_TEXT_NO_EFFECT) == 0,
          "Sprout with no matching Basic queues only the generic no-effect line");
    Check(sNoEffectCalls == 1 && sNoEffectSlot == 0xFF,
          "Sprout unmatched search has no field target name");
    Check(gTcgBattleState.playerDeckRemainingCount == 1
       && gTcgBattleState.playerDeckRemaining[0] == CARD_BULBASAUR_LV12,
          "Sprout unmatched search leaves the deck unchanged");
}

static char *ReadSourceFile(const char *path)
{
    FILE *handle = NULL;
    char candidate[1024];
    static const char *const prefixes[] = { "", "../", "../../" };
    long size;
    char *buffer;

    for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]) && handle == NULL; i++)
    {
        snprintf(candidate, sizeof(candidate), "%s%s", prefixes[i], path);
        handle = fopen(candidate, "rb");
    }
    if (handle == NULL)
        return NULL;
    fseek(handle, 0, SEEK_END);
    size = ftell(handle);
    fseek(handle, 0, SEEK_SET);
    buffer = (char *)malloc((size_t)size + 1);
    if (buffer == NULL)
    {
        fclose(handle);
        return NULL;
    }
    if (fread(buffer, 1, (size_t)size, handle) != (size_t)size)
    {
        free(buffer);
        fclose(handle);
        return NULL;
    }
    buffer[size] = '\0';
    fclose(handle);
    return buffer;
}

static int CountSubstring(const char *text, const char *needle)
{
    int count = 0;
    size_t length = strlen(needle);
    const char *cursor = text;

    while ((cursor = strstr(cursor, needle)) != NULL)
    {
        count++;
        cursor += length;
    }
    return count;
}

static bool SongTableHasMapping(const char *table, const char *constant, const char *header, const char *player)
{
    char needle[256];

    snprintf(needle, sizeof(needle), "song_gbs %s, %s, %s, ", constant, header, player);
    return strstr(table, needle) != NULL;
}

static bool DocRowHasMapping(const char *doc, const char *constant, const char *header, const char *player)
{
    char needle[160];
    const char *cursor = doc;

    snprintf(needle, sizeof(needle), "| `%s` |", constant);
    while ((cursor = strstr(cursor, needle)) != NULL)
    {
        const char *lineStart = cursor;
        const char *lineEnd = strchr(cursor, '\n');
        char row[1024];
        size_t length;

        while (lineStart > doc && lineStart[-1] != '\n')
            lineStart--;
        if (lineEnd == NULL)
            lineEnd = cursor + strlen(cursor);
        length = (size_t)(lineEnd - lineStart);
        if (length >= sizeof(row))
            length = sizeof(row) - 1;
        memcpy(row, lineStart, length);
        row[length] = '\0';
        if (strstr(row, header) != NULL && strstr(row, player) != NULL)
            return TRUE;
        cursor += strlen(needle);
    }
    return FALSE;
}

static int CountDocMusicRows(const char *doc)
{
    int count = 0;
    const char *cursor = doc;

    while ((cursor = strchr(cursor, '\n')) != NULL)
    {
        cursor++;
        if (strncmp(cursor, "| `", 3) == 0)
            count++;
    }
    return count;
}

static int CountCardField(const char *text, const char *field, int value, bool seen[61])
{
    int count = 0;
    const char *cursor = text;
    char needle[64];

    snprintf(needle, sizeof(needle), ".%s = ", field);
    while ((cursor = strstr(cursor, needle)) != NULL)
    {
        int parsed = -1;

        if (sscanf(cursor + strlen(needle), "%d", &parsed) == 1)
        {
            if (parsed == value)
                count++;
            if (seen != NULL && parsed >= 0 && parsed <= 60 && parsed != value)
                seen[parsed] = TRUE;
            if (seen != NULL && parsed >= 0 && parsed <= 60 && parsed == value)
                seen[parsed] = TRUE;
        }
        cursor += strlen(needle);
    }
    return count;
}

static int CountEffectSlots(const char *text, const char *effect)
{
    int count = 0;
    char needle1[96], needle2[96];

    snprintf(needle1, sizeof(needle1), ".move1Effect = %s,", effect);
    snprintf(needle2, sizeof(needle2), ".move2Effect = %s,", effect);
    count += CountSubstring(text, needle1);
    count += CountSubstring(text, needle2);
    return count;
}

static int FunctionCaseCount(const char *text, const char *signature, bool seen[61])
{
    const char *start = strstr(text, signature);
    const char *cursor;
    int depth = 0;
    int count = 0;
    bool entered = FALSE;

    if (start == NULL)
        return -1;
    cursor = strchr(start, '{');
    if (cursor == NULL)
        return -1;
    for (; *cursor != '\0'; cursor++)
    {
        if (*cursor == '{')
        {
            depth++;
            entered = TRUE;
        }
        else if (*cursor == '}')
        {
            depth--;
            if (entered && depth == 0)
            {
                char *body = (char *)malloc((size_t)(cursor - start) + 1);
                char *scan;
                bool localSeen[61] = {0};
                if (body == NULL)
                    return -1;
                memcpy(body, start, (size_t)(cursor - start));
                body[cursor - start] = '\0';
                scan = body;
                while ((scan = strstr(scan, "case ")) != NULL)
                {
                    int value = -1;
                    if (sscanf(scan + 5, "%d", &value) == 1 && value >= 1 && value <= 60)
                    {
                        if (!localSeen[value])
                        {
                            localSeen[value] = TRUE;
                            count++;
                        }
                        if (seen != NULL)
                            seen[value] = TRUE;
                    }
                    scan += 5;
                }
                free(body);
                break;
            }
        }
    }
    return count;
}

static void TestTcgSaveModeAndCollection(void)
{
    memset(&sSaveBlock3, 0, sizeof(sSaveBlock3));
    Check(!Tcg_IsModeEnabled(), "TCG mode is disabled before the save section is initialized");
    InitTcgSaveData();
    Check(TcgSave_Get() != NULL && TcgSave_Get()->magic == TCG_SAVE_MAGIC,
          "TCG save section initializes with a stable magic");
    {
        u32 i;
        bool boxCycleWallpapers = TRUE;

        for (i = 0; i < MAX_CUSTOM_DECKS; i++)
            if (TcgSave_Get()->customDecks[i].wallpaper != i % TCG_BOX_DEFAULT_WALLPAPER_COUNT)
                boxCycleWallpapers = FALSE;
        Check(boxCycleWallpapers && TCG_BOX_DEFAULT_WALLPAPER_COUNT == 4,
              "custom decks mirror the vanilla four-wallpaper non-TCG box cycle");
    }
    Check(TCG_SAVE_CARD_CAPACITY == NUM_TCG_CARDS + 1
       && sizeof(sSaveBlock3.tcg.cardCounts) == TCG_SAVE_CARD_COUNT_BYTES
       && TCG_SAVE_CARD_COUNT_BYTES == (NUM_TCG_CARDS + 2) / 2
       && sizeof(sSaveBlock3.tcg.battleStats) == TCG_SAVE_BATTLE_STATS_BYTES
       && TCG_SAVE_BATTLE_STATS_BYTES == ((TCG_SAVE_BATTLE_STATS_CAP * TCG_SAVE_BATTLE_STAT_BITS + 7) / 8)
       && TCG_SAVE_BATTLE_STATS_CAP * TCG_SAVE_BATTLE_STAT_BITS <= TCG_SAVE_BATTLE_STATS_BYTES * 8
       && TCG_SAVE_MAX_BATTLE_WINS == 9999,
          "packed collection counters and 31-bit battle stats fit SaveBlock3 while storing 4-digit win totals");
    Check(!Tcg_IsModeEnabled(), "fresh TCG save data keeps the mode disabled for vanilla battles");
    TcgMode_SetEnabled(TRUE);
    Check(Tcg_IsModeEnabled(), "TCG mode can be enabled explicitly");
    TcgMode_SetEnabled(FALSE);
    Check(!Tcg_IsModeEnabled(), "TCG mode can be disabled again without touching vanilla state");

    Check(TcgSave_AddCard(CARD_BULBASAUR_LV12, 1), "card collection accepts a valid card");
    Check(TcgSave_AddCard(CARD_BULBASAUR_LV12, 1), "card collection accumulates copies");
    Check(TcgSave_GetCardCount(CARD_BULBASAUR_LV12) == 2, "card count stores two copies");
    Check(TcgSave_SetCardCount(CARD_BULBASAUR_LV12, 1), "card count can be set directly");
    Check(TcgSave_GetCardCount(CARD_BULBASAUR_LV12) == 1, "set card count updates the same slot");
    Check(!TcgSave_AddCard(0, 1), "card zero is rejected");
    Check(!TcgSave_AddCard(NUM_TCG_CARDS + 1, 1), "unknown card IDs are rejected by the collection");
    Check(TcgSave_AddCard(CARD_SENTRET, 1),
          "surrogate card IDs near the end of the catalog are accepted");
    Check(TcgSave_GetCardCount(CARD_SENTRET) == 1,
          "the single card collection array stores surrogate copies");
    Check(TcgSave_SetCardCount(NUM_TCG_CARDS, 5) && TcgSave_GetCardCount(NUM_TCG_CARDS) == 5,
          "last surrogate card ID round-trips through the collection array");
    Check(TcgSave_SetCardCount(CARD_ZIGZAGOON, 300) && TcgSave_GetCardCount(CARD_ZIGZAGOON) == TCG_SAVE_MAX_CARD_COUNT,
          "4-bit collection counters saturate at 15 copies for every card");
    Check(!TcgSave_AddCard(CARD_ZIGZAGOON, 1),
          "adding beyond the 4-bit copy cap is rejected instead of corrupting the adjacent nibble");
    Check(TcgSave_AddCard(CARD_HOOTHOOT, 2) && TcgSave_GetCardCount(CARD_HOOTHOOT) == 2,
          "packed counters accumulate independently without corrupting neighbours");
    {
        u32 i;
        bool ok = TRUE;

        TcgSave_ClearCardCounts();
        for (i = 1; i <= TCG_SAVE_MAX_OWNED_DISTINCT; i++)
            if (!TcgSave_AddCard((u16)i, 1))
                ok = FALSE;
        Check(ok && TcgSave_GetCardCount(1) == 1
           && TcgSave_GetCardCount(TCG_SAVE_MAX_OWNED_DISTINCT) == 1
           && !TcgSave_AddCard(TCG_SAVE_MAX_OWNED_DISTINCT + 1, 1),
              "collection accepts the default+custom deck distinct-card budget and rejects overflow");
    }
    {
        struct TcgCustomDeck deck;
        u32 i;
        bool ok = TRUE;

        memset(&deck, 0, sizeof(deck));
        TcgCustomDeck_SetCard(&deck, 0, 1);
        TcgCustomDeck_SetCard(&deck, 1, 513);
        TcgCustomDeck_SetCard(&deck, 19, 723);
        for (i = 2; i < 19; i++)
            TcgCustomDeck_SetCard(&deck, i, (u16)(i * 37));
        for (i = 0; i < DECK_SIZE; i++)
        {
            u16 expected = (i == 0) ? 1 : (i == 1) ? 513 : (i == 19) ? 723 : (u16)(i * 37);
            if (TcgCustomDeck_GetCard(&deck, i) != expected)
                ok = FALSE;
        }
        Check(ok && sizeof(deck.cardBytes) == 25,
              "custom decks pack twenty 10-bit card IDs into 25 bytes and unpack exactly");
    }
    TcgSave_ClearCardCounts();
    TcgSave_AddBattleStat(CARD_BULBASAUR_LV12, FALSE);
    TcgSave_AddBattleStat(CARD_BULBASAUR_LV12, FALSE);
    TcgSave_AddBattleStat(CARD_BULBASAUR_LV12, TRUE);
    Check(TcgSave_GetCardUsedCount(CARD_BULBASAUR_LV12) == 3
       && TcgSave_GetCardWonCount(CARD_BULBASAUR_LV12) == 1
       && TcgSave_GetCardUsedCount(CARD_SENTRET) == 0,
          "sparse battle stats track only used cards and increment used/won independently");
    {
        u32 i;
        for (i = 0; i < 140; i++)
            TcgSave_AddBattleStat(CARD_SENTRET, TRUE);
        Check(TcgSave_GetCardUsedCount(CARD_SENTRET) == TCG_SAVE_MAX_BATTLE_COUNT
           && TcgSave_GetCardWonCount(CARD_SENTRET) == 140,
              "sparse battle stats keep counting wins past the legacy 7-bit cap while used stays capped");
        for (i = 0; i < 10000; i++)
            TcgSave_AddBattleStat(CARD_SENTRET, TRUE);
        Check(TcgSave_GetCardUsedCount(CARD_SENTRET) == TCG_SAVE_MAX_BATTLE_COUNT
           && TcgSave_GetCardWonCount(CARD_SENTRET) == TCG_SAVE_MAX_BATTLE_WINS,
              "sparse battle stat wins saturate cleanly at 9999 and remain readable in the summary");
    }
    Check(TcgSave_GetCardCount(CARD_BULBASAUR_LV12) == 0 && TcgSave_GetCardCount(CARD_ZIGZAGOON) == 0,
          "clearing the collection resets the full card counter array");
}

static void TestCatalogAndPowerSourceInvariants(void)
{
    char *cards = ReadSourceFile("src/data/tcg_cards.h");
    char *moves = ReadSourceFile("src/data/moves_info.h");
    char *tcg = ReadSourceFile("src/tcg.c");
    int cardBlocks = 0;
    int surrogateBlocks = 0;
    bool powerIds[61] = {0};
    bool manualSeen[61] = {0};
    bool onPlaySeen[61] = {0};
    int manualCount = 0, onPlayCount = 0, passiveCount = 0;

    Check(cards != NULL, "catalog source is readable by the host harness");
    Check(moves != NULL, "move info source is readable by the host harness");
    Check(tcg != NULL, "Power source is readable by the host harness");
    if (cards == NULL || moves == NULL || tcg == NULL)
    {
        free(cards); free(moves); free(tcg);
        return;
    }

    for (u16 cardId = 1; cardId <= NUM_TCG_CARDS; cardId++)
    {
        char needle[32];
        snprintf(needle, sizeof(needle), "\n    [%u] = {\n", (unsigned)cardId);
        if (strstr(cards, needle) != NULL)
        {
            cardBlocks++;
            if (cardId > 431)
                surrogateBlocks++;
        }
    }
    Check(cardBlocks == NUM_TCG_CARDS, "catalog defines NUM_TCG_CARDS card rows");
    Check(surrogateBlocks == NUM_TCG_CARDS - 431, "species surrogate rows follow the 431 base cards");
    Check(CountSubstring(cards, ".cardType = CARD_TYPE_TRAINER_ITEM,") == 34,
          "catalog contains 34 Trainer Item cards");
    Check(CountSubstring(cards, ".cardType = CARD_TYPE_TRAINER_SUPPORTER,") == 14,
          "catalog contains 14 Trainer Supporter cards");

    CountCardField(cards, "pokemonPowerId", 0, powerIds);
    for (u8 pid = 1; pid <= 60; pid++)
        Check(powerIds[pid], "Power id 1..60 appears in the catalog");
    Check(CountSubstring(cards, ".pokemonPowerId = ") >= 63,
          "surrogate cards inherit reprinted Powers");

    // Effect slot counts in the v2 baseline cover only the 431 base cards.
    {
        char *surrogateStart = strstr(cards, "\n    [432] = {\n");
        Check(surrogateStart != NULL, "surrogate block starts at card 432");
        if (surrogateStart != NULL)
            *surrogateStart = '\0';
    }

    Check(CountEffectSlots(cards, "EFFECT_TCG_RULE_POST") == 162, "catalog has 162 RULE_POST attack slots");
    Check(CountEffectSlots(cards, "EFFECT_TCG_RULE_DAMAGE") == 31, "catalog has 31 RULE_DAMAGE attack slots");
    Check(CountEffectSlots(cards, "EFFECT_TCG_BENCH_SNIPER") == 3, "catalog keeps 3 single-target Bench sniper slots");
    Check(CountSubstring(cards, "EFFECT_TCG_SHIELD_NEXT_TURN") == 0, "legacy shield approximation was removed");
    Check(CountSubstring(cards, "EFFECT_TCG_DRAW_CARD") == 0, "legacy draw-1 approximation was removed");
    Check(CountEffectSlots(cards, "EFFECT_HIT")
        - CountSubstring(cards, ".move1 = MOVE_NONE,")
        - CountSubstring(cards, ".move2 = MOVE_NONE,") == 154,
          "catalog has 154 active plain hit slots");

    // TCG2 data differences. Short attack names come from the move table;
    // names longer than the move-table's 12-byte entries stay on the card.
    Check(strstr(moves, ".name = COMPOUND_STRING(\"DRY UP\"),") != NULL
       && strstr(moves, ".name = COMPOUND_STRING(\"FIRE WING\"),") != NULL
       && strstr(moves, ".name = COMPOUND_STRING(\"CLEAR PROFIT\"),") != NULL
       && strstr(cards, "sCardM1Name_111[]") == NULL
       && strstr(cards, "sCardM2Name_340[]") == NULL,
          "Moltres Lv37 and Meowth Lv14 reuse canonical move-table attack names");
    Check(strstr(cards, "sCardM1Name_194[] = _(\"SUPERCONDUCTIVITY\")") != NULL,
          "long Magnemite Lv15 attack name remains an explicit card override");

    // Animation remaps are present in the catalog and move table.
    Check(CountSubstring(cards, ".move1 = MOVE_TEARFUL_LOOK,") == 3, "Sonicboom cards use Tearful Look's animation move");
    Check(CountSubstring(cards, ".move1 = MOVE_MEMENTO,") == 1, "Sharp Sickle uses the repurposed Memento move row");
    Check(CountSubstring(cards, ".move2 = MOVE_NIGHT_SLASH,") == 1, "Dark Machamp Fling uses Night Slash");
    Check(CountSubstring(cards, ".move1 = MOVE_THUNDEROUS_KICK,") == 3, "Nidorino/Jolteon/Hitmonlee use Low Sweep animation move");
    Check(CountSubstring(cards, ".move2 = MOVE_THUNDEROUS_KICK,") == 1, "Nidorina uses Low Sweep animation move");
    Check(strstr(moves, ".battleAnimScript = gBattleAnimMove_TearfulLook,") != NULL,
          "Tearful Look script is wired in moves_info");
    Check(strstr(moves, ".battleAnimScript = gBattleAnimMove_LowSweep,") != NULL,
          "Low Sweep script is wired for Double Kick");
    Check(strstr(moves, ".name = COMPOUND_STRING(\"SONICBOOM\"),") != NULL, "Sonicboom move row is named");
    Check(strstr(moves, ".name = COMPOUND_STRING(\"SHARP SICKLE\"),") != NULL, "Sharp Sickle move row is named");
    Check(strstr(moves, ".name = COMPOUND_STRING(\"FLING\"),") != NULL, "Fling move row is named");

    // 60 Powers: 26 manual, 8 on-play and 26 passive.
    manualCount = FunctionCaseCount(tcg, "bool8 TcgPowerIsManuallyActivatable(", manualSeen);
    onPlayCount = FunctionCaseCount(tcg, "void TcgTriggerOnPlayPower(", onPlaySeen);
    Check(manualCount == 26, "26 Powers are manually activatable");
    Check(onPlayCount == 8, "8 Powers trigger on play");
    Check(manualSeen[10], "Shift (10) is manually activatable");
    Check(manualSeen[30], "Peek (30) is manually activatable");
    Check(manualSeen[36] && manualSeen[50] && manualSeen[58],
          "Matter Exchange, Trickery and Special Delivery are manual");
    Check(onPlaySeen[39], "Reel In is an on-play Power");
    Check(onPlaySeen[6] && onPlaySeen[16] && onPlaySeen[25] && onPlaySeen[27]
       && onPlaySeen[42] && onPlaySeen[57] && onPlaySeen[60],
          "all 8 on-play Powers are classified");
    for (u8 pid = 1; pid <= 60; pid++)
    {
        int roles = (manualSeen[pid] ? 1 : 0) + (onPlaySeen[pid] ? 1 : 0);

        Check(roles <= 1, "a Power has exactly one active behaviour class");
        if (roles == 0)
            passiveCount++;
    }
    Check(passiveCount == 26, "26 Powers remain passive/continuous");
    Check(FunctionCaseCount(tcg, "bool8 TcgPower_NeedsFieldTarget(", NULL) == 2,
          "Heal and Rain Dance open the field target selector");
    Check(strstr(tcg, "bool8 TcgPower_NeedsFieldTarget") != NULL
       && strstr(tcg, "if (powerId == 10)") != NULL,
          "Shift opens the same field target selector");
    Check(strstr(tcg, "bool8 TcgPower_SelectionRequired(") != NULL,
          "Matter Exchange/Reel In/Special Delivery expose selection metadata");
    Check(strstr(tcg, "u8 TcgPower_BuildSelectionList(") != NULL,
          "Power selection list builder exists");

    free(cards);
    free(moves);
    free(tcg);
}

static void TestTcgBattleResolutionHooksInHost(void)
{
    char *util = ReadSourceFile("src/battle_util.c");
    char *resolution = ReadSourceFile("src/battle_move_resolution.c");
    char *commands = ReadSourceFile("src/battle_script_commands.c");
    char *mainSrc = ReadSourceFile("src/battle_main.c");
    char *mainHeader = ReadSourceFile("include/battle_main.h");

    Check(util != NULL && resolution != NULL && commands != NULL
       && mainSrc != NULL && mainHeader != NULL,
          "TCG battle sources are readable by the host harness");

    if (util != NULL)
    {
        Check(strstr(util, "static s32 ApplyTcgModifiersAfterDmgRoll(struct BattleContext *ctx, s32 dmg)") != NULL,
              "TCG damage modifiers use the BattleContext hook");
        Check(strstr(util, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        return ApplyTcgModifiersAfterDmgRoll(ctx, dmg);") != NULL,
              "ApplyModifiersAfterDmgRoll only diverts in TCG battles");
        Check(strstr(util, "GetSameTypeAttackBonusModifier(ctx)") != NULL
           && strstr(util, "GetOtherModifiers(ctx)") != NULL,
              "vanilla damage modifiers remain in ApplyModifiersAfterDmgRoll");
        Check(strstr(util, "void TcgMove_ApplyPostAnimationEffect(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move)") != NULL,
              "TCG post-animation effect entry point exists");
        Check(strstr(util, "TcgApplyBenchSniper(battlerAtk, battlerDef)") != NULL,
              "Bench Sniper resolves in the post-animation phase");
        Check(strstr(util, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        return ABILITY_NONE;") != NULL,
              "passive abilities are disabled only for TCG battles");
        Check(strstr(util, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        return HOLD_EFFECT_NONE;") != NULL,
              "held battle items are disabled only for TCG battles");
        Check(strstr(util, "return Tcg_HandleFaintedMonActions();") != NULL,
              "TCG faint actions are routed to the TCG engine");
        Check(strstr(util, "volatiles.confusionTurns") != NULL
           && strstr(util, "volatiles.confusionTimer") == NULL,
              "TCG hooks use the destination confusion volatile field");
    }

    if (resolution != NULL)
    {
        Check(strstr(resolution, "static bool32 TcgMoveBypassesStatusPath(enum BattlerId battler, enum Move move)") != NULL,
              "move resolution has the guarded TCG status-path bypass");
        Check(strstr(resolution, "return (gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgMove_UsesCardEffect(battler, move);") != NULL,
              "status-path bypass is inert outside TCG battles");
        Check(CountSubstring(resolution, "if (TcgMoveBypassesStatusPath(ctx->battlerAtk, ctx->move))") >= 2,
              "TCG card failures bypass vanilla move-failure checks");
        Check(strstr(resolution, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n     && gBattleMons[ctx->battlerAtk].volatiles.confusionTurns)") != NULL,
              "TCG confusion coin flip is isolated from vanilla confusion");
        Check(strstr(resolution, "TcgCoinFlip()") != NULL,
              "TCG confusion uses the card coin flip");
        Check(strstr(resolution, "GetMoveBattleScriptForBattler(gBattlerAttacker, gCurrentMove)") != NULL,
              "move resolution selects the TCG battle script per battler");
    }

    if (commands != NULL)
    {
        Check(strstr(commands, "TcgMove_ApplyPostAnimationEffect(gBattlerAttacker, gBattlerTarget, gCurrentMove);") != NULL,
              "battle commands apply the TCG post-animation effect");
        Check(strstr(commands, "TcgChallenges_IsAttackBenchOnly(attackInfo, cardSlot)") != NULL,
              "bench-only TCG attacks skip the Active animation");
        Check(strstr(commands, "TcgEffect_ResetMessages();") != NULL,
              "TCG effect messages reset at damage calc");
        Check(strstr(commands, "gBattleStruct->moveDamage[battler] == 0") != NULL,
              "zero-damage TCG moves skip the HP damage update path");
    }

    if (mainSrc != NULL)
    {
        Check(strstr(mainSrc, "case BATTLE_INTRO_STATE_TCG_WILD_CONFIRM:") != NULL,
              "battle main handles the TCG wild confirmation intro");
        Check(strstr(mainSrc, "case BATTLE_INTRO_STATE_TCG_CHOOSE_ACTIVE:") != NULL,
              "battle main handles the TCG opening Active intro");
        Check(strstr(mainSrc, "case BATTLE_INTRO_STATE_PRINT_PLAYER_SEND_OUT_TEXT:") != NULL
           && strstr(mainSrc, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n         && !(gBattleTypeFlags & BATTLE_TYPE_SAFARI)\n         && !gTcgBattleState.activeMonPlaced\n         && gBattleControllerExecFlags)") != NULL
           && strstr(mainSrc, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n         && !(gBattleTypeFlags & BATTLE_TYPE_SAFARI)\n         && !gTcgBattleState.activeMonPlaced)") != NULL
           && strstr(mainSrc, "case BATTLE_INTRO_STATE_TCG_CHOOSE_ACTIVE:\n        if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))") != NULL,
              "vanilla battle intro never enters the TCG opening-hand states without BATTLE_TYPE_TCG");
        Check(strstr(mainSrc, "bool32 waitForHealthbox = (gBattleTypeFlags & BATTLE_TYPE_TCG)\n                    ? gSprites[gHealthboxSpriteIds[battler ^ BIT_SIDE]].callback != SpriteCallbackDummy\n                    : gSprites[gHealthboxSpriteIds[battler ^ BIT_SIDE]].callback == SpriteCallbackDummy;") != NULL
           && strstr(mainSrc, "PrepareStringBattle(STRINGID_INTROSENDOUT, battler);") != NULL,
              "trainer opening send-out keeps the vanilla healthbox wait outside TCG and the inverted TCG wait inside TCG");
        Check(strstr(mainSrc, "TcgTurn_IsActiveSide(GetBattlerSide(battler))") != NULL,
              "battle main gates inactive TCG sides from action selection");
        Check(strstr(mainSrc, "TcgMessage_ResetForBattleEnd();") != NULL,
              "battle main closes the TCG message owner at battle end");
        Check(strstr(mainSrc, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgMessage_IsBusy())\n            return;") != NULL
           && strstr(mainSrc, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgMessage_IsBusy())\n            return;") < strstr(mainSrc, "TcgMessage_ResetForBattleEnd();"),
              "battle end waits for bounded TCG narration before resetting the message owner and fading");
        Check(strstr(mainSrc, "case FIRST_TURN_EVENTS_END:\n        // TCG turn-start/placement narration owns the message window until it\n        // drains; clearing here would deactivate the printer under the message\n        // task and make the queue jump to its next line early.\n        if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgMessage_IsBusy())\n            return;") != NULL,
              "first-turn setup waits for TCG narration before clearing B_WIN_MSG");
        Check(strstr(mainSrc, "void BattleTurnPassed(void)\n{\n    s32 i;\n\n    // The TCG message queue owns B_WIN_MSG across turns. Clearing/deactivating\n    // the window here while a queued effect line is still printing made the\n    // task see the printer disappear and advance to the next line mid-message\n    // (for example Sprout's coin flip being replaced before it finished).\n    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgMessage_IsBusy())\n        return;") != NULL,
              "BattleTurnPassed waits for TCG narration before clearing B_WIN_MSG");
        Check(strstr(mainSrc, "RestorePlayerPartyAfterBattle();") != NULL,
              "battle main restores the TCG party on return to the overworld");
        Check(strstr(mainSrc, "TcgBattle_ResetAllRuntimeState();") != NULL,
              "battle main resets TCG runtime state at battle boundaries");
    }

    if (mainHeader != NULL)
    {
        Check(strstr(mainHeader, "BATTLE_INTRO_STATE_TCG_WILD_CONFIRM") != NULL
           && strstr(mainHeader, "BATTLE_INTRO_STATE_TCG_CHOOSE_ACTIVE") != NULL,
              "TCG intro states are declared in battle_main.h");
    }

    free(util);
    free(resolution);
    free(commands);
    free(mainSrc);
    free(mainHeader);
}

static void TestTcgOpponentControllersInHost(void)
{
    char *opponent = ReadSourceFile("src/battle_controller_opponent.c");
    char *controllers = ReadSourceFile("src/battle_controllers.c");
    char *player = ReadSourceFile("src/battle_controller_player.c");
    char *message = ReadSourceFile("src/tcg_message.c");
    char *visual = ReadSourceFile("src/tcg_visual.c");
    char *battleInterface = ReadSourceFile("src/battle_interface.c");
    char *text = ReadSourceFile("src/text.c");

    Check(opponent != NULL && controllers != NULL && player != NULL
       && message != NULL && visual != NULL && battleInterface != NULL && text != NULL,
          "TCG controller sources are readable by the host harness");

    if (opponent != NULL)
    {
        Check(strstr(opponent, "static void TcgOpponent_HandleChooseAction(enum BattlerId battler)\n{") != NULL
           && strstr(opponent, "static void TcgOpponent_HandleChooseMove(enum BattlerId battler)\n{") != NULL,
              "opponent TCG handlers are isolated from vanilla handlers and have real definitions");
        Check(strstr(opponent, "OpponentSkipTcgTurn(battler);") != NULL
           && strstr(opponent, "task = CreateTask(Task_TcgOpponentTurn, 1);") != NULL
           && strstr(opponent, "TcgOpponent_ArmMonitor(battler);") != NULL
           && strstr(opponent, "if (TcgOpponent_GetAiTier() == TCG_AI_BASIC)\n        moveSlot = TcgOpponent_ChooseRandomAffordableAttack();\n    else\n        moveSlot = TcgAI_FindAttackSlot(B_SIDE_OPPONENT, NULL);") != NULL,
              "opponent TCG choose-action/choose-move bodies drive turn tasks and submit valid moves");
        Check(strstr(opponent, "static void OpponentHandleChooseAction(enum BattlerId battler)\n{\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL,
              "OpponentHandleChooseAction enters TCG only behind the battle flag");
        Check(strstr(opponent, "static void OpponentHandleChooseMove(enum BattlerId battler)\n{\n    u32 chosenMoveIndex;") != NULL
           && strstr(opponent, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n    {\n        TcgOpponent_HandleChooseMove(battler);") != NULL,
              "OpponentHandleChooseMove preserves the vanilla path outside TCG");
        Check(strstr(opponent, "static void Task_TcgOpponentTurn(u8 taskId)") != NULL,
              "rival TCG turn driver is present");
        Check(strstr(opponent, "static void Task_TcgOpponentFieldAction(u8 taskId)") != NULL,
              "rival TCG field action driver is present");
        Check(strstr(opponent, "static void Task_OpponentTrainerCard(u8 taskId)") != NULL,
              "rival Trainer card task is present");
        Check(strstr(opponent, "static void Task_TcgOpponentMonitor(u8 taskId)") != NULL
           && strstr(opponent, "TCG_OPPONENT_HANG_RECOVER_FRAMES") != NULL,
              "rival progress-aware monitor watchdog is present");
        Check(strstr(opponent, "void TcgOpponent_StartOpeningTurn(enum BattlerId battler)") != NULL
           && strstr(opponent, "bool32 TcgOpponent_OpeningTurnDone(void)") != NULL,
              "rival-first opening turn hooks are present");
        Check(strstr(opponent, "TcgAI_FindEvolution(B_SIDE_OPPONENT") != NULL
           && strstr(opponent, "TcgAI_FindBasic(B_SIDE_OPPONENT") != NULL
           && strstr(opponent, "TcgAI_TryPower(B_SIDE_OPPONENT") != NULL
           && strstr(opponent, "static bool8 TcgOpponent_StartTrainerTask(") != NULL,
              "rival evolution, Bench, Power and Trainer AI actions are present");
        Check(strstr(opponent, "bool32 tcg = (gBattleTypeFlags & BATTLE_TYPE_TCG) != 0;\n    enum BattlerId partner = tcg ? GetPartnerBattler(battler) : BATTLE_PARTNER(battler);") != NULL
           && strstr(opponent, "else if (gSprites[gHealthboxSpriteIds[battler]].callback == SpriteCallbackDummy)\n        {\n            healthboxAnimDone = TRUE;\n        }") != NULL
           && strstr(opponent, "else if (gSprites[gHealthboxSpriteIds[battler]].callback == SpriteCallbackDummy\n              && gSprites[gHealthboxSpriteIds[BATTLE_PARTNER(battler)]].callback == SpriteCallbackDummy)") != NULL
           && strstr(opponent, "if (tcg && sTcgOpponentRevealActive)\n        {\n            sTcgOpponentRevealActive = FALSE;\n            gBattlerControllerFuncs[battler] = TcgOpponent_RevealDelayAndEnd;") != NULL,
              "opponent intro keeps master partner selection, doubles healthbox waits and end-delay outside TCG while preserving the TCG-only reveal path");
        Check(strstr(opponent, "TcgAI_ChooseRetreatSlot(B_SIDE_OPPONENT)") != NULL
           && strstr(opponent, "TcgAI_ChooseEnergySlot(B_SIDE_OPPONENT)") != NULL,
              "rival retreat and Energy attachment selectors are present");
    }

    if (controllers != NULL)
    {
        Check(strstr(controllers, "#define TCG_MOVE_ANIM_TIMEOUT_FRAMES") != NULL
           && strstr(controllers, "#define TCG_STRING_WAIT_TIMEOUT_FRAMES") != NULL,
              "controller watchdogs define bounded TCG timeouts");
        Check(strstr(controllers, "ReshowBattleScreen_IsMarkedBattlerSprite") != NULL,
              "send-out cleans only the marked reshow stand-in");
        Check(strstr(controllers, "SetBattlerSpriteAffineMode(ST_OAM_AFFINE_NORMAL);\n            BattleAnim_AbortAll();") != NULL,
              "move timeout restores the battler affine binding before aborting the animation");
        Check(strstr(controllers, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !TcgBattleUi_IsClassicCaptureEpilogue())\n    {\n        // The TCG faint resolver uses this bit") != NULL
           && strstr(controllers, "TcgMessage_PrintManual(B_WIN_MSG, gDisplayedStringBattle);\n        }\n        else\n        {\n            TcgMessage_Print(B_WIN_MSG, gDisplayedStringBattle);\n            TcgMessage_ArmAutoPrintHold(gDisplayedStringBattle);\n        }\n    }\n    else\n        BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_MSG);") != NULL,
              "battle print string keeps vanilla text output outside TCG and in the capture Pokedex epilogue");
        Check(strstr(controllers, "void BtlController_HideAllPartyStatusSummaries(void)") != NULL
           && strstr(controllers, "void BtlController_HidePartyStatusSummarySprite(enum BattlerId battler)") != NULL,
              "party status summary cleanup helpers are present for the rival opening turn");
    }

    if (player != NULL)
    {
        Check(strstr(player, "void Tcg_PlayerBufferRunCommand(enum BattlerId battler)") != NULL
           && strstr(player, "void TcgPlayer_ResumeController(enum BattlerId battler)") != NULL,
              "player controller exposes the TCG resume hook for the rival controller");
    }

    if (message != NULL)
    {
        Check(strstr(message, "void TcgMessage_Print(u8 windowId, const u8 *text)") != NULL
           && strstr(message, "bool32 TcgMessage_IsBusy(void)") != NULL
           && strstr(message, "bool32 TcgUi_IsSuspended(void)") != NULL
           && strstr(message, "Phase 3C transition layer") == NULL,
              "real TCG message module replaces the Phase 3C transition stubs");
        Check(strstr(message, "void TcgMessage_BuildOpponentEvolve(u8 slot, u8 *line)") != NULL
           && strstr(message, "TcgMessage_GetSlotName(B_SIDE_OPPONENT, slot, name)") != NULL
           && strstr(message, "COMPOUND_STRING(\" evolved!\")") != NULL
           && strstr(message, "COMPOUND_STRING(\" on\\nthe Bench evolved!\")") != NULL,
              "opponent evolve line is built once with a single Foe/Wild prefix");
        Check(strstr(message, "void TcgMessage_BuildOpponentSentOut(u8 *line)") != NULL
           && strstr(message, "COMPOUND_STRING(\" sent out\\n\"));") != NULL
           && strstr(message, "ptr = StringCopy(ptr, nick);") != NULL,
              "opponent sent-out line keeps the monster nickname bare");
    }

    if (visual != NULL)
    {
        Check(strstr(visual, "void TcgAnim_Reset(void)") != NULL
           && strstr(visual, "BattleAnim_ResetAll();") != NULL
           && strstr(visual, "TcgRestoreAllActiveSprites();") != NULL
           && strstr(visual, "UpdateTcgBenchHealthboxes();") != NULL
           && strstr(visual, "TcgBattle_EnsureHealthboxPriority();") != NULL,
              "TcgAnim_Reset restores Active sprites, bench boxes and priorities");
        Check(strstr(visual, "void TcgAnim_RestoreBattleVisuals(void)") != NULL
           && strstr(visual, "BattleAnim_AbortAll();") != NULL
           && strstr(visual, "TcgAnim_ResetForTimeout") != NULL,
              "full battle visual restoration and timeout abort path are present");
    }

    if (battleInterface != NULL)
    {
        Check(strstr(battleInterface, "void TcgBattle_ResetAllRuntimeState(void)") != NULL
           && strstr(battleInterface, "void TcgBattle_EnsureHealthboxPriority(void)") != NULL
           && strstr(battleInterface, "void UpdateTcgBenchHealthboxes(void)") != NULL,
              "battle interface implements TCG runtime reset, bench refresh and priority hooks");
    }

    if (text != NULL)
    {
        Check(strstr(text, "void DeactivateTextPrinterOnWindow(u32 windowId)") != NULL,
              "controller string timeout can deactivate one window printer");
    }

    free(opponent);
    free(controllers);
    free(player);
    free(message);
    free(visual);
    free(battleInterface);
    free(text);
}

static void TestTcgFieldEvolutionPreservesEnergy(void)
{
    ResetTestState();
    TcgField_Reset();
    gBattleTypeFlags = BATTLE_TYPE_TCG;
    gTcgBattleState.phase = TCG_PHASE_BATTLE;
    gTcgBattleState.activeMonPlaced = TRUE;
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    CreateTempMonFromCardId(&gParties[B_TRAINER_PLAYER][0], CARD_BULBASAUR_LV12);
    TcgSetFieldCardStack(B_SIDE_PLAYER, 0, CARD_BULBASAUR_LV12);
    TcgField_SyncAllFromParty();
    gTcgBattleState.slotEnergyCount[B_SIDE_PLAYER][0] = 3;
    gTcgBattleState.slotEnergyByType[B_SIDE_PLAYER][0][ENERGY_GRASS] = 2;
    gTcgBattleState.slotEnergyByType[B_SIDE_PLAYER][0][ENERGY_FIRE] = 1;

    Check(TcgField_CanEvolve(B_SIDE_PLAYER, 0, GetTcgCardInfo(CARD_IVYSAUR_LV20)),
          "Bulbasaur is eligible to evolve into Ivysaur");
    Check(TcgField_Evolve(B_SIDE_PLAYER, 0, CARD_IVYSAUR_LV20),
          "evolution resolves through TcgField_Evolve");
    Check(gParties[B_TRAINER_PLAYER][0].cardId == CARD_IVYSAUR_LV20,
          "evolution replaces the field card id");
    Check(gTcgBattleState.slotEnergyCount[B_SIDE_PLAYER][0] == 3
       && gTcgBattleState.slotEnergyByType[B_SIDE_PLAYER][0][ENERGY_GRASS] == 2
       && gTcgBattleState.slotEnergyByType[B_SIDE_PLAYER][0][ENERGY_FIRE] == 1,
          "evolution preserves attached Energy and its types");
    Check(gTcgBattleState.fieldCardDepth[B_SIDE_PLAYER][0] == 2
       && gTcgBattleState.fieldCardStack[B_SIDE_PLAYER][0][0] == CARD_BULBASAUR_LV12
       && gTcgBattleState.fieldCardStack[B_SIDE_PLAYER][0][1] == CARD_IVYSAUR_LV20,
          "evolution keeps the previous card under the new top card");
}

static void TestTcgPlayerController3DInHost(void)
{
    char *player = ReadSourceFile("src/battle_controller_player.c");
    char *tcg = ReadSourceFile("src/tcg.c");
    char *field = ReadSourceFile("src/tcg_field.c");
    char *flowHeader = ReadSourceFile("include/tcg_flow.h");
    char *partyHeader = ReadSourceFile("include/party_menu.h");
    char *saveSrc = ReadSourceFile("src/save.c");
    char *tcgMessage = ReadSourceFile("src/tcg_message.c");
    char *tcgVisual = ReadSourceFile("src/tcg_visual.c");
    char *tcgBenchUi = ReadSourceFile("src/tcg_bench_ui.c");
    char *battleInterface = ReadSourceFile("src/battle_interface.c");
    char *battleUtil2 = ReadSourceFile("src/battle_util2.c");

    Check(player != NULL && tcg != NULL && field != NULL
       && flowHeader != NULL && partyHeader != NULL && saveSrc != NULL
       && tcgMessage != NULL && tcgVisual != NULL && tcgBenchUi != NULL
       && battleInterface != NULL && battleUtil2 != NULL,
          "3D TCG sources are readable by the host harness");

    if (player != NULL)
    {
        Check(strstr(player, "static EWRAM_DATA struct TcgFlowGuard sTcgPlayerFlowGuard;") != NULL
           && strstr(player, "TcgFlowGuard_Arm(&sTcgPlayerFlowGuard, kind, battler, stage, budget);") != NULL
           && strstr(player, "TcgFlowGuard_Update(&sTcgPlayerFlowGuard, sig, ownerProgressing)") != NULL,
              "player flow uses the shared TcgFlowGuard deadline engine");
        Check(strstr(player, "static void Task_TcgPlayerMonitor(u8 taskId)") != NULL
           && strstr(player, "bool32 TcgPlayerFlow_TickWatchdog(enum BattlerId battler)") != NULL
           && strstr(player, "TcgFlowGuard_Disarm(&sTcgPlayerFlowGuard);") != NULL
           && strstr(player, "TcgFlowGuard_Reset(&sTcgPlayerFlowGuard);") != NULL,
              "player monitor and recovery arm/disarm/reset the flow guard");
        Check(strstr(player, "static void TcgPlayerFlow_Recover(enum BattlerId battler)") != NULL
           && strstr(player, "gBattlerControllerFuncs[battler] = PlayerHandleChooseAction;") != NULL
           && strstr(player, "TcgBench_RestoreGroupPriority();") != NULL,
              "flow recovery restores controller ownership and UI priorities");
        Check(strstr(player, "static void HandleInputChooseAction(enum BattlerId battler)\n{\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgHandleInputChooseAction(battler);\n    else\n        VanillaHandleInputChooseAction(battler);\n}") != NULL
           && strstr(player, "void HandleInputChooseMove(enum BattlerId battler)\n{\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgHandleInputChooseMove(battler);\n    else\n        VanillaHandleInputChooseMove(battler);\n}") != NULL
           && strstr(player, "static void PlayerHandleChooseAction(enum BattlerId battler)\n{\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgPlayerHandleChooseAction(battler);\n    else\n        VanillaPlayerHandleChooseAction(battler);\n}") != NULL,
              "action and move dispatchers keep the vanilla paths behind the TCG flag");
        Check(strstr(player, "static void TcgHandleInputChooseAction(enum BattlerId battler)") != NULL
           && strstr(player, "static void TcgPlayerHandleChooseAction(enum BattlerId battler)") != NULL
           && strstr(player, "static void TcgPlayer_ShowMainPrompt(enum BattlerId battler)") != NULL
           && strstr(player, "static void TcgPlayer_ShowEndTurnConfirm(enum BattlerId battler)") != NULL
           && strstr(player, "static void TcgPlayer_EndTurnConfirmInput(enum BattlerId battler)") != NULL,
              "TCG action menu, prompt and end-turn confirmation are present");
        Check(strstr(player, "void TcgHandleInputChooseMove(enum BattlerId battler)") != NULL
           && strstr(player, "static void TcgPlayer_EmitSelectedMove(enum BattlerId battler)") != NULL
           && strstr(player, "TcgMove_GetCardEffect(battler, moveInfo->moves[gMoveSelectionCursor[battler]],") != NULL
           && strstr(player, "HasEnoughEnergyForAttack(B_SIDE_PLAYER, costEnergySlot, cost)") != NULL
           && strstr(player, "TcgPlayer_StartBenchSniperSelection()") != NULL
           && strstr(player, "static void TcgPlayer_EmitSelectedMove(enum BattlerId battler)\n{\n    u32 canSelectTarget = 0;\n    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);\n\n    // Hide the move-select page immediately.") != NULL,
              "TCG attack selection validates card effects, costs and Bench Sniper targets");
        Check(strstr(player, "sTcgMoveSelectionLock != 0") != NULL
           && strstr(player, "sTcgMoveSelectionLock = 2;") != NULL,
              "move selection locks stale confirm input when the menu opens");
        Check(strstr(player, "static bool8 TcgPlayer_StartPowerTargetSelection(enum BattlerId battler, u8 slot, u16 powerId)") != NULL
           && strstr(player, "static bool8 TcgPlayer_TryUsePower(enum BattlerId battler, u8 slot)") != NULL
           && strstr(player, "static void Task_TcgPlayerPowerAnimation(u8 taskId)") != NULL
           && strstr(player, "TcgPlayer_PowerPickerLoad") != NULL
           && strstr(player, "TcgPower_BuildSelectionList(powerId, B_SIDE_PLAYER, stage,") != NULL
           && strstr(player, "TcgPower_CancelPendingUse(B_SIDE_PLAYER);") != NULL,
              "Power selector, field target mode and B-cancel path are present");
        Check(strstr(player, "if (TcgTrainerCards_SelectionRequired(cardId)\n             && !ChallengeMenu_IsAutoBattleActive())") != NULL
           && strstr(player, "TcgTrainerCards_BuildSelectionList(cardId, B_SIDE_PLAYER, stage,") != NULL
           && strstr(player, "TcgPlayer_CancelTrainerPicker(taskId, battler);") != NULL
           && strstr(player, "TcgTrainerCards_CancelPendingUse(B_SIDE_PLAYER);") != NULL
           && strstr(player, "TcgTrainerCards_GetSelectionStageCount(cardId)") != NULL,
              "Trainer picker opens only for interactive cards and B returns the pending card");
        Check(strstr(player, "ConvertIntToDecimalStringN(ptr, cursor + 1") != NULL
           && strstr(player, "ConvertIntToDecimalStringN(ptr, count") != NULL
           && strstr(player, "1/6") == NULL,
              "Trainer picker renders the live option count instead of a stale fixed counter");
        Check(strstr(player, "bool8 TcgPlayer_StartRetreatSelection(enum BattlerId battler)") != NULL
           && strstr(player, "static void Task_TcgPlayerRetreatPresentation(u8 taskId)") != NULL
           && strstr(player, "TcgHandleManualRetreatTriggers(B_SIDE_PLAYER, slot)") != NULL
           && strstr(player, "TcgBattlerVisual_ReleaseSwitch(B_SIDE_PLAYER)") != NULL
           && strstr(player, "CanPlayerRetreatThisTurn()") != NULL,
              "TCG retreat selector pays the cost and runs presentation/triggers");
        Check(strstr(player, "static void TcgPlayer_AttachEnergyToActive(enum BattlerId battler)") != NULL
           && strstr(player, "AttachTurnEnergyToSlot(B_SIDE_PLAYER, 0);") != NULL
           && strstr(player, "TcgEnergy_PlayAttachAnimation(B_SIDE_PLAYER, 0,") != NULL
           && strstr(player, "static void Task_TcgPlayerAttachEnergyThenFight(u8 taskId)") != NULL
           && strstr(player, "static void TcgPlayer_ShowEnergyFightPrompt(enum BattlerId battler)") != NULL
           && strstr(player, "static void TcgPlayer_EnergyFightPromptInput(enum BattlerId battler)") != NULL,
              "Energy attachment and the unused-Energy FIGHT prompt are present");
        Check(strstr(player, "PlayerOpenInitialActiveHand(enum BattlerId battler)") != NULL
           && strstr(player, "bool32 PlayerInitialHandIsOpening(void)") != NULL
           && strstr(player, "sPlayerInitialHandOpening") != NULL
           && strstr(player, "sPlayerInitialFieldSelectionActive") != NULL,
              "opening hand and opening Active selection share the corrected intro state");
        Check(strstr(field, "bool8 TcgField_Evolve(u8 side, u8 slot, u16 cardId)") != NULL
           && strstr(field, "TcgField_Evolve") != NULL,
              "field evolution entry point is present for the energy-preservation path");
        Check(strstr(field, "\" was placed\\nin the Arena!\"") == NULL
           && strstr(field, "\" was placed\\non the Bench!\"") == NULL,
              "TcgField_PlayBasic no longer queues a transient placed message before the send-out Go! line");
    }

    if (tcg != NULL)
    {
        Check(strstr(tcg, "bool8 TcgPower_SelectionRequired(u16 powerId)") != NULL
           && strstr(tcg, "return powerId == 36 || powerId == 39 || powerId == 58;") != NULL
           && strstr(tcg, "if (powerId == 39)\n        return TCG_TRAINER_MAX_SELECTIONS;") != NULL
           && strstr(tcg, "if (powerId == 36 || powerId == 58)\n        return 1;") != NULL
           && strstr(tcg, "u8 TcgPower_BuildSelectionList(") != NULL
           && strstr(tcg, "void TcgPower_CancelPendingUse(u8 side)") != NULL,
              "Matter Exchange, Reel In and Special Delivery expose bounded Power selection metadata");
        Check(strstr(tcg, "if (TcgHasBetweenTurnEffects())\n        TcgUi_ShowMessageAuto(B_WIN_MSG, TCG_TEXT_BETWEEN_TURNS);") != NULL
           && strstr(tcg, "status & (STATUS1_POISON | STATUS1_TOXIC_POISON | STATUS1_BURN | STATUS1_SLEEP)") != NULL
           && strstr(tcg, "sTcgParalysisAppliedSide[battler] != gTcgBattleState.currentTurnSide") != NULL
           && CountSubstring(tcg, "TcgUi_ShowMessageAuto(B_WIN_MSG, TCG_TEXT_BETWEEN_TURNS);") == 1,
              "empty Between Turns checkups are suppressed and only real status effects open the page");
        Check(strstr(tcg, "volatiles.confusionTurns") != NULL
           && strstr(tcg, "confusionTimer") == NULL
           && strstr(tcg, "enum Species") == NULL
           && strstr(tcg, "POCKET_TCG_POKEMON") == NULL
           && strstr(tcg, "TcgSave_GetCardCount(") != NULL,
              "TCG core uses destination volatile, species and isolated save APIs");
        Check(strstr(tcg, "static struct Pokemon *TcgPowerParty(u8 side);") != NULL
           && strstr(tcg, "static bool8 TcgPowerBenchAlive(u8 side);") != NULL
           && strstr(tcg, "#ifndef B_ANIM_HELD_ITEM_BERRY") != NULL
           && strstr(tcg, "#ifndef B_ANIM_PROTECTED_ITSELF") != NULL,
              "TCG core keeps forward declarations and fallback animation ids for Phase 4");
        Check(strstr(tcg, "else if (!Tcg_IsWildBattle())") != NULL
           && strstr(tcg, "benchOutSuppressedWild") != NULL,
              "wild KO does not queue the trainer Bench Out narration");
    }

    if (tcgBenchUi != NULL)
    {
        Check(strstr(tcgBenchUi, "void TcgBenchUi_SetSelection(u8 side, u8 slot)") != NULL
           && strstr(tcgBenchUi, "gSprites[sTcgBenchArrowSpriteId].oam.paletteNum = palNum;") != NULL
           && strstr(tcgBenchUi, "if (tileStart == TAG_NONE || palNum == 0xFF)") != NULL,
              "bench cursor arrows fail closed on palette exhaustion and bind live palettes");
    }
    if (tcgVisual != NULL)
    {
        Check(strstr(tcgVisual, "void TcgAnim_Reset(void)") != NULL
           && strstr(tcgVisual, "void TcgAnim_RestoreBattleVisuals(void)") != NULL
           && strstr(tcgVisual, "void TcgBattlerVisual_ReleaseSwitch(u8 side)") != NULL,
              "real TCG visual module provides reset, release and battle visual restoration");
    }
    if (battleInterface != NULL)
    {
        Check(strstr(battleInterface, "void TcgBench_SetGroupPriority(u8 priority)") != NULL
           && strstr(battleInterface, "void TcgBench_RestoreGroupPriority(void)") != NULL
           && strstr(battleInterface, "bool32 TcgBench_IsVisible(u8 side)") != NULL
           && strstr(battleInterface, "return gTcgBattleState.firstTurnAnnounced;") != NULL
           && strstr(battleInterface, "void UpdateTcgBenchHealthboxes(void)") != NULL,
              "battle interface implements the bench priority, visibility and healthbox hooks");
    }
    if (battleUtil2 != NULL)
    {
        Check(strstr(battleUtil2, "void AllocateBattleGfxResources(void)") != NULL
           && strstr(battleUtil2, "void CloseMainBattleScreen(void)") != NULL
           && strstr(battleUtil2, "ResetTcgBenchIcons();") != NULL,
              "battle graphics resource lifecycle is implemented outside the transition stubs");
    }
    if (tcgMessage != NULL)
    {
        Check(strstr(tcgMessage, "TcgMessage_GetSideName(B_SIDE_OPPONENT, sideName);") != NULL
           && strstr(tcgMessage, "ptr = StringCopy(ptr, COMPOUND_STRING(\" sent out\\n\"));") != NULL
           && strstr(tcgMessage, "ptr = StringCopy(ptr, nick);") != NULL,
              "opponent sent-out line keeps the Pokemon nickname bare after the Trainer prefix");
    }

    if (flowHeader != NULL)
    {
        Check(strstr(flowHeader, "bool32 TcgFlowGuard_Update(struct TcgFlowGuard *guard, u32 signature, bool32 ownerProgressing);") != NULL
           && strstr(flowHeader, "void TcgPlayerFlow_BeginWatch(u8 kind, u8 battler, u8 stage);") != NULL
           && strstr(flowHeader, "bool32 TcgPlayerFlow_TickWatchdog(enum BattlerId battler);") != NULL,
              "tcg_flow.h declares the player guard and watchdog contract");
    }

    if (partyHeader != NULL)
    {
        Check(strstr(partyHeader, "void OpenHandPartyMenuInBattle(void);") != NULL
           && strstr(partyHeader, "void ResetTcgPartyMenuState(void);") != NULL,
              "party menu transition hooks are declared for the TCG controller");
    }

    if (saveSrc != NULL)
    {
        Check(strstr(saveSrc, "TcgSaveCombinedFreeSpace") != NULL
           && strstr(saveSrc, "TcgSaveCardCountsSize") != NULL
           && strstr(saveSrc, "TcgSaveAppendedAfterLegacyFields") == NULL
           && strstr(saveSrc, "TcgSaveAlignmentPaddingBounded") == NULL,
              "TCG save layout is clean and single-array without legacy-save compatibility assertions");
    }

    free(player);
    free(tcg);
    free(field);
    free(flowHeader);
    free(partyHeader);
    free(saveSrc);
    free(tcgMessage);
    free(tcgVisual);
    free(tcgBenchUi);
    free(battleInterface);
    free(battleUtil2);
}


static void TestTcgPhase4AUiInvariantsInHost(void)
{
    char *message = ReadSourceFile("src/tcg_message.c");
    char *visual = ReadSourceFile("src/tcg_visual.c");
    char *benchUi = ReadSourceFile("src/tcg_bench_ui.c");
    char *cardIcons = ReadSourceFile("src/tcg_card_icons.c");
    char *itemPalettes = ReadSourceFile("src/data/tcg_item_palettes.h");
    char *cursor = ReadSourceFile("src/tcg_cursor.c");
    char *battleInterface = ReadSourceFile("src/battle_interface.c");
    char *battleBg = ReadSourceFile("src/battle_bg.c");
    char *battleAnim = ReadSourceFile("src/battle_anim.c");
    char *gfxSfx = ReadSourceFile("src/battle_gfx_sfx_util.c");
    char *energyIcons = ReadSourceFile("src/tcg_energy_icons.c");
    char *energyIconsHeader = ReadSourceFile("include/tcg_energy_icons.h");

    Check(message != NULL && visual != NULL && benchUi != NULL && cardIcons != NULL
       && itemPalettes != NULL
       && cursor != NULL && battleInterface != NULL && battleBg != NULL
       && battleAnim != NULL && gfxSfx != NULL && energyIcons != NULL
       && energyIconsHeader != NULL,
          "Phase 4A real UI/render/icon modules are readable by the host harness");

    if (message != NULL && visual != NULL && benchUi != NULL && cardIcons != NULL && cursor != NULL)
    {
        Check(strstr(message, "void TcgMessage_Print(u8 windowId, const u8 *text)") != NULL
           && strstr(message, "static void Task_TcgMessage(u8 taskId)") != NULL
           && strstr(visual, "void TcgAnim_Reset(void)") != NULL
           && strstr(visual, "void TcgAnim_RestoreBattleVisuals(void)") != NULL
           && strstr(benchUi, "void TcgBenchUi_SetSelection(u8 side, u8 slot)") != NULL
           && strstr(cardIcons, "u8 TcgCardIcon_CreateSprite(u16 cardId, s16 x, s16 y, u8 priority)") != NULL
           && strstr(cursor, "void TcgCursor_LoadPalette(void)") != NULL,
              "real message, visual, bench, card-icon and cursor modules replace the 3C/3D stubs");
        Check(strstr(message, "Phase 3C transition layer") == NULL
           && strstr(cardIcons, "TcgCardIcon_CreateSprite(u16 cardId, s16 x, s16 y, u8 priority)\n{\n    return MAX_SPRITES;") == NULL,
              "Phase 4A modules no longer carry transition-stub bodies");
    }

    if (visual != NULL)
    {
        Check(strstr(visual, "void TcgAnim_Reset(void)") != NULL
           && strstr(visual, "BattleAnim_ResetAll();") != NULL
           && strstr(visual, "TcgRestoreAllActiveSprites();") != NULL
           && strstr(visual, "UpdateTcgBenchHealthboxes();") != NULL
           && strstr(visual, "TcgBattle_EnsureHealthboxPriority();") != NULL
           && strstr(visual, "TcgUi_RestoreBattlePalettes();") != NULL,
              "TcgAnim_Reset restores Active sprites, bench healthboxes, priorities and palettes");
        Check(strstr(visual, "void TcgAnim_RestoreBattleVisuals(void)") != NULL
           && strstr(visual, "gBattle_BG0_X = 0;") != NULL
           && strstr(visual, "gBattle_BG0_Y = 0;") != NULL
           && strstr(visual, "TcgRestoreAllActiveSprites();") != NULL
           && strstr(visual, "UpdateTcgBenchHealthboxes();") != NULL
           && strstr(visual, "TcgBattle_EnsureHealthboxPriority();") != NULL,
              "TcgAnim_RestoreBattleVisuals restores BG offsets, Active sprites, bench and palettes");
        Check(strstr(visual, "static void TcgAnim_ResetForTimeout(void)") != NULL
           && strstr(visual, "BattleAnim_AbortAll();") != NULL
           && strstr(visual, "TcgAnim_Reset();") != NULL,
              "timeout recovery aborts leaked animation tiles/palettes before restoring UI");
        Check(strstr(visual, "#define TCG_ENERGY_SETTLE_MAX_FRAMES 600") != NULL
           && strstr(visual, "TcgAnim_LogActiveOwners(\"energy-timeout\");") != NULL
           && strstr(visual, "gPaletteFade.softwareFadeFinishing") != NULL,
              "energy attach settle allows the full target animation budget and dumps active owners on timeout");
        Check(strstr(visual, "gSprites[spriteId].oam.affineMode == ST_OAM_AFFINE_OFF") != NULL
           && strstr(visual, "gSprites[spriteId].oam.matrixNum = gBattleSpritesDataPtr->healthBoxesData[battler].matrixNum;") != NULL,
              "mid-move timeout restore recovers the saved battler affine matrix binding");
    }

    if (battleAnim != NULL && gfxSfx != NULL)
    {
        Check(strstr(battleAnim, "void BattleAnim_ResetAll(void)") != NULL
           && strstr(battleAnim, "void BattleAnim_AbortAll(void)") != NULL
           && strstr(battleAnim, "bool32 IsBattleAnimScriptIdle(void)") != NULL
           && strstr(battleAnim, "BattleAnim_ClearMonBgTasks();") != NULL
           && strstr(battleAnim, "BattleAnim_CancelCompletionTasks();") != NULL
           && strstr(battleAnim, "sBattleAnimScriptRetAddr[MAX_ANIM_CALL_DEPTH]") != NULL
           && strstr(battleAnim, "sBattleAnimScriptCallDepth = 0;") != NULL
           && strstr(battleAnim, "sBattleAnimScriptRetAddr[sBattleAnimScriptCallDepth++] = sBattleAnimScriptPtr + 4;") != NULL
           && strstr(battleAnim, "sBattleAnimScriptRetAddr[sBattleAnimScriptCallDepth] = 0;") != NULL
           && strstr(battleAnim, "sBattleAnimScriptCallDepth--;") != NULL
           && strstr(battleAnim, "sAnimSpriteIndexArray[i] = 0xFFFF;") != NULL,
              "animation reset/abort and idle checks clean scripts, monbg tasks and tracked tags");
        Check(strstr(battleAnim, "if (gAnimVisualTaskCount > 0)\n        gAnimVisualTaskCount--;") != NULL
           && strstr(battleAnim, "if (gAnimSoundTaskCount > 0)\n        gAnimSoundTaskCount--;") != NULL,
              "animation sprite/task destruction never underflows visual or sound counters");
        Check(strstr(gfxSfx, "void BattleAnim_CancelCompletionTasks(void)") != NULL
           && strstr(gfxSfx, "if (paletteData == NULL)") != NULL
           && strstr(gfxSfx, "if (gMonSpritesGfxPtr == NULL || gMonSpritesGfxPtr->spritesGfx[position] == NULL") != NULL,
              "battle gfx/sfx completion cancellation and sprite/palette guards are present");
    }

    if (battleInterface != NULL)
    {
        Check(strstr(battleInterface, "static u16 TcgBenchIconPaletteTag(u16 species, u32 personality)") != NULL
           && strstr(battleInterface, "if (palNum == 0xFF)") != NULL
           && strstr(battleInterface, "gSprites[iconId].oam.paletteNum = palNum;") != NULL
           && strstr(battleInterface, "never write the failed 0xFF sentinel") != NULL,
              "bench icon palette assignment fails closed and never writes 0xFF into OBJ paletteNum");
        Check(strstr(battleInterface, "static void EnsureTcgBenchHealthboxSheet(bool8 isPlayer)") != NULL
           && strstr(battleInterface, "UseGen4BattleUI() ? gHealthboxDoublesPlayerGfxGen4 : gHealthboxDoublesPlayerGfxGen3") != NULL
           && strstr(battleInterface, "UseGen4BattleUI() ? gHealthboxDoublesOpponentGfxGen4 : gHealthboxDoublesOpponentGfxGen3") != NULL,
              "bench healthbox sheets use destination HnS Gen3/Gen4 assets");
        Check(strstr(battleInterface, "void UpdateTcgBenchHealthboxes(void)") != NULL
           && strstr(battleInterface, "void TcgBench_SetGroupPriority(u8 priority)") != NULL
           && strstr(battleInterface, "void TcgBench_RestoreGroupPriority(void)") != NULL
           && strstr(battleInterface, "if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || !sTcgBenchIconsInitialized)") != NULL
           && strstr(battleInterface, "sTcgBenchPriorityOverrideActive = FALSE;") != NULL,
              "bench priority override is TCG-only and restores the canonical group priority");
        Check(strstr(battleInterface, "void TcgBattle_EnsureHealthboxPriority(void)") != NULL
           && strstr(battleInterface, "if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))\n        return;") != NULL
           && strstr(battleInterface, "gSprites[id].oam.priority = 1;") != NULL
           && strstr(battleInterface, "gSprites[rightId].oam.priority = 1;") != NULL
           && strstr(battleInterface, "gSprites[barId].oam.priority = 1;") != NULL
           && strstr(battleInterface, "sTcgBenchGroupPriority = 1;") != NULL,
              "TCG healthboxes and bench force canonical priority 1 against BG0 dialogue windows");
        Check(strstr(battleInterface, "u16 cardId = GetMonCardId(mon);") != NULL
           && strstr(battleInterface, "TcgFormatCardCode(cardId, text);") != NULL
           && strstr(battleInterface, "TcgFormatCardNumber(cardId, text + 2);") == NULL
           && strstr(battleInterface, "sTcgHealthboxCardCache") != NULL
           && strstr(battleInterface, "bool8 tcgCardText = FALSE;") != NULL
           && strstr(battleInterface, "if (UseGen4BattleUI())") != NULL
           && strstr(battleInterface, "FillSpriteRectColor(spriteId, 8, 5, 24, 11, HEALTHBOX_BG_INDEX);") != NULL,
              "UpdateLvlInHealthbox draws the plain two-letter TCG card code with caching and keeps Gen4/Gen3 paths");
        Check(strstr(battleInterface, "static void TcgHealthboxEnergy_Draw(struct Sprite *sprite, u8 side)") != NULL
           && strstr(battleInterface, "static const u8 textColors[3] = {3, 13, 15}; // white bg, gray digits, light shadow") != NULL
           && strstr(battleInterface, "if (!TcgEnergyCost_BuildLayoutWithSize(&cost, FONT_SMALL, 24, TRUE, &layout))") != NULL
           && strstr(battleInterface, "FillWindowPixelRect(winId, PIXEL_FILL(3), 0, 2, 24, 11);") != NULL
           && strstr(battleInterface, "x = (layout.width < 24) ? (24 - layout.width) : 0;") != NULL
           && strstr(battleInterface, "TcgEnergyCost_DrawToWindow(winId, &layout, x, 0, textColors);") != NULL
           && strstr(battleInterface, "sprite->invisible = right->invisible;") != NULL
           && strstr(battleInterface, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgHealthboxEnergy_Ensure(healthboxSpriteId);") != NULL
           && strstr(battleInterface, "if (LoadSpritePaletteWithTag(TcgEnergyIcons_GetPalette(), TAG_TCG_HEALTHBOX_ENERGY_PAL) == 0xFF)") != NULL
           && strstr(energyIcons, "const u16 *TcgEnergyIcons_GetPalette(void)\n{\n    return sTcgEnergyIconsPal;\n}") != NULL
           && strstr(energyIconsHeader, "const u16 *TcgEnergyIcons_GetPalette(void);") != NULL,
              "active TCG healthboxes overlay attached Energy icons in cost format (normal first, small when too wide) and hide the overlay at zero Energy so the card code returns");
        Check(strstr(battleInterface, "struct TcgHealthboxNickCache *cache = NULL;") != NULL
           && strstr(battleInterface, "StringCopy(ptr, gText_HealthboxGender_None);") != NULL
           && strstr(battleInterface,
            "    tcgCardHealthbox = (gBattleTypeFlags & BATTLE_TYPE_TCG)\n"
            "        || (GameMode_IsTcg()\n"
            "         && (gBattleTypeFlags & BATTLE_TYPE_SAFARI)\n"
            "         && !IsOnPlayerSide(gSprites[healthboxSpriteId].hMain_Battler));\n"
            "    if (tcgCardHealthbox)\n"
            "    {\n"
            "        struct TcgHealthboxNickCache") != NULL
           && strstr(battleInterface,
            "        // A raw wild mon's RPG EXP is not a card ID. Treat it as missing so\n"
            "        // the initial healthbox never paints the invalid \"----\" card code.\n"
            "        if (cardId == 0 || GetTcgCardInfo(cardId) == NULL)") != NULL,
              "UpdateNickInHealthbox caches nicknames and omits gender symbols for TCG cards, including Safari enemy cards, and the healthbox rejects RPG EXP as a card ID");
        Check(strstr(battleInterface, "static void SetTcgPartyStatusBalls(struct HpAndStatus *partyInfo, bool8 isOpponent)") != NULL
           && strstr(battleInterface, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        SetTcgPartyStatusBalls(partyInfo, isOpponent);") != NULL
           && strstr(battleInterface, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        bar_Y += TCG_BATTLE_UI_SHIFT_Y;") != NULL
           && strstr(battleInterface, "gTcgBattleState.playerPrizeTarget") != NULL
           && strstr(battleInterface, "gTcgBattleState.opponentPrizeTarget") != NULL,
              "party status summary displays TCG prize targets only behind the TCG flag and follows the shifted TCG scene");
        Check(strstr(battleInterface, "taskId = CreateTask(TaskDummy, 5);\n    if (taskId >= NUM_TASKS || gTasks[taskId].func != TaskDummy)") != NULL
           && strstr(battleInterface, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !PartyStatusSummary_IsActive())\n        {\n            if (gTcgBattleState.firstTurnAnnounced)\n                TcgBench_StartEntranceAnimation();\n            UpdateTcgBenchHealthboxes();\n        }") != NULL
           && strstr(battleInterface, "if (PartyStatusSummary_IsActive())\n        return FALSE;\n    return gTcgBattleState.firstTurnAnnounced;") != NULL
           && strstr(battleInterface, "static void Task_HidePartyStatusSummary_BattleStart_2(u8 taskId)") != NULL
           && strstr(battleInterface, "static void Task_HidePartyStatusSummary_DuringBattle(u8 taskId)") != NULL,
              "task creation fails closed and TCG bench reveals only after the party tray fully exits");
        Check(strstr(battleInterface, "(!(gBattleTypeFlags & BATTLE_TYPE_TCG) || !TcgStatus_IsIconRefreshPending(battler))") != NULL
           && strstr(battleInterface, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        UpdateTcgBenchHealthboxes();") != NULL,
              "status icon refresh honors pending TCG icons and healthbox updates refresh the bench");
        Check(strstr(battleInterface, "static u32 EnsureAbilityPopUpPalette(void)") != NULL
           && strstr(battleInterface, "FreeSpritePaletteByTag(TAG_MEGA_INDICATOR_PAL);") != NULL
           && strstr(battleInterface, "FreeSpritePaletteByTag(TAG_MISC_INDICATOR_PAL);") != NULL
           && strstr(battleInterface, "FreeSpritePaletteByTag(TAG_TERA_INDICATOR_PAL);") != NULL
           && strstr(battleInterface, "if (paletteIndex == 0xFF)") != NULL
           && strstr(battleInterface, "gSprites[gBattleStruct->ballSpriteIds[1]].oam.paletteNum = paletteIndex;") != NULL
           && strstr(battleInterface, "gSprites[gBattleStruct->moveInfoSpriteId].oam.paletteNum = paletteIndex;") != NULL,
              "shared window palettes reclaim TCG indicator banks and fail closed before palette assignment");
        Check(strstr(battleInterface, "if (gBattleStruct->ballSpriteIds[0] >= MAX_SPRITES\n     || !gSprites[gBattleStruct->ballSpriteIds[0]].inUse)") != NULL
           && strstr(battleInterface, "if (gBattleStruct->ballSpriteIds[1] >= MAX_SPRITES\n         || !gSprites[gBattleStruct->ballSpriteIds[1]].inUse)") != NULL
           && strstr(battleInterface, "if (gBattleStruct->moveInfoSpriteId >= MAX_SPRITES\n     || !gSprites[gBattleStruct->moveInfoSpriteId].inUse)") != NULL
           && strstr(battleInterface, "if (gBattleStruct == NULL\n     || gBattleStruct->moveInfoSpriteId >= MAX_SPRITES\n     || !gSprites[gBattleStruct->moveInfoSpriteId].inUse)") != NULL
           && strstr(battleInterface, "taskId = CreateTask(Task_BounceBall, 10);\n    if (taskId >= NUM_TASKS || gTasks[taskId].func != Task_BounceBall)") != NULL,
              "ball/move-info sprite updates guard stale ids and task creation fails closed");
        Check(strstr(battleInterface, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n    {\n        if (healthboxSpriteId >= MAX_SPRITES || !gSprites[healthboxSpriteId].inUse)") != NULL
           && strstr(battleInterface, "bool32 invisible = FALSE;\n\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL
           && strstr(battleInterface, "void UpdateOamPriorityInAllHealthboxes(u8 priority, bool32 hideHPBoxes)\n{\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL,
              "healthbox visibility and OAM priority hooks preserve vanilla paths outside TCG");
    }

    if (benchUi != NULL && cardIcons != NULL && cursor != NULL)
    {
        Check(TCG_BENCH_SUBPRIO_ARROW < TCG_BENCH_SUBPRIO_HP
           && TCG_BENCH_SUBPRIO_ARROW < TCG_BENCH_SUBPRIO_ICON
           && TCG_BENCH_SUBPRIO_ARROW < TCG_BENCH_SUBPRIO_FRAME,
              "selection arrows sort in front of bench HP labels, icons and frames");
        Check(strstr(benchUi, "gSprites[sTcgBenchArrowSpriteId].subpriority = TCG_BENCH_SUBPRIO_ARROW;") != NULL
           && strstr(benchUi, "if (boxId < MAX_SPRITES && gSprites[boxId].inUse)") != NULL
           && strstr(benchUi, "TcgBenchUi_GetSlotLayout(side, slot, baseX, baseY, &layout);") != NULL
           && strstr(benchUi, "TcgBenchUi_SetPriority(priority);") != NULL,
              "bench arrow tracks live healthbox priority and keeps fixed fallback anchors");
        Check(strstr(cardIcons, "u8 TcgCardIcon_GetItemAtlasIndex(u16 cardId)") != NULL
           && strstr(cardIcons, "u8 TcgCardIcon_GetItemAtlasPalette(u8 atlas)") != NULL
           && strstr(cardIcons, "void TcgCardIcon_BuildDeckItemAtlases(const u16 *cardIds, u8 count)") != NULL
           && strstr(cardIcons, "u8 TcgCardIcon_CreateHandSprite(u16 cardId, s16 x, s16 y, u8 priority)") != NULL
           && strstr(cardIcons, "void TcgCardIcon_FreeHandItemPalettes(void)") != NULL
           && strstr(cardIcons, "EWRAM_DATA static u16 sActiveItemAtlasPalettes[TCG_ITEM_ATLAS_COUNT][16];") != NULL
           && strstr(cardIcons, "TcgItemCopyExactPalette") != NULL
           && strstr(cardIcons, "void TcgCardIcon_RemapItemIconToAtlasPalette(enum Item itemId, u8 *tiles, u8 atlas)") != NULL
           && strstr(cardIcons, "#include \"data/tcg_item_palettes.h\"") != NULL
           && strstr(itemPalettes, "static const u8 sTcgItemAtlasByCard[TCG_ITEM_ATLAS_CARD_COUNT]") != NULL
           && strstr(itemPalettes, "static const u16 sTcgItemAtlasPalettes[TCG_ITEM_ATLAS_COUNT][16]") != NULL,
              "deck Trainer icons remap into two dedicated TCG Trainer palette atlases");
        Check(strstr(cardIcons, "palNum = LoadSpritePalette(&spritePalette);\n        if (palNum == 0xFF)\n            return 0xFF;") != NULL
           && strstr(cardIcons, "palNum = TcgCardIcon_GetSharedItemPalette();\n        if (palNum == 0xFF)\n        {\n            DestroySprite(&gSprites[spriteId]);\n            return MAX_SPRITES;\n        }") != NULL
           && strstr(cardIcons, "if (IndexOfSpritePaletteTag(POKE_ICON_BASE_PAL_TAG + gSpeciesInfo[species].iconPalIndex) == 0xFF)\n        {\n            FreeAndDestroyMonIconSprite(&gSprites[spriteId]);\n            return MAX_SPRITES;\n        }") != NULL,
              "card icon sprites fail closed on palette and icon-palette exhaustion");
        Check(strstr(cursor, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n    {\n        LoadPalette(sTcgCursorPalette, BG_PLTT_ID(TCG_CURSOR_PALETTE), PLTT_SIZE_4BPP);\n        TcgBattleUi_ReapplyCardDimToPalette(BG_PLTT_ID(TCG_CURSOR_PALETTE), PLTT_SIZE_4BPP);\n    }") != NULL
           && strstr(cursor, "return TCG_CURSOR_PALETTE;") != NULL
           && strstr(cursor, "return 0x11;") != NULL,
              "TCG cursor palette is loaded and selected only behind the TCG battle flag");
    }

    if (battleBg != NULL)
    {
        const char *standard = strstr(battleBg, "static const struct WindowTemplate sStandardBattleWindowTemplates[] =");
        const char *pp;

        Check(strstr(battleBg, "struct WindowTemplate tcgTemplates[B_WIN_OAK_OLD_MAN + 2];") != NULL
           && strstr(battleBg, "sTcgBattleWindowTemplates") == NULL
           && strstr(battleBg, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_PP].width = 8;") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_PP].paletteNum = TCG_ENERGY_ICON_PALETTE_BATTLE;") != NULL
           && strstr(battleBg, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !TcgBattleUi_IsClassicCaptureEpilogue())\n        TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_DUMMY].baseBlock = 0x02a0;") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_PP_REMAINING].baseBlock = 0x02a0;") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_PP_REMAINING].width = 0;") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_PP_REMAINING].height = 0;") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_MOVE_DESCRIPTION].tilemapTop = 49;") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_MOVE_DESCRIPTION].height = 4;") != NULL
           && strstr(battleBg, "windowTemplates = tcgTemplates;") != NULL
           && strstr(battleBg, "InitWindows(windowTemplates);") != NULL,
              "TCG window patches run on a private stack copy instead of reserving EWRAM or mutating vanilla templates");
        Check(strstr(battleBg, "tcgTemplates[B_WIN_MOVE_DESCRIPTION].tilemapTop = 49;") != NULL
           && strstr(battleBg, "tcgTemplates[B_WIN_MOVE_DESCRIPTION].height = 4;") != NULL,
              "TCG move info description window is two lines tall and bottom-anchored above the move/cost panels");
        pp = standard != NULL ? strstr(standard, "[B_WIN_PP] = {") : NULL;
        Check(pp != NULL && strstr(pp, ".width = 4,") != NULL
           && strstr(pp, "sStandardBattleWindowTemplates[B_WIN_PP]") == NULL,
              "standard vanilla battle window template keeps its original PP width");
    }

    free(message);
    free(visual);
    free(benchUi);
    free(cardIcons);
    free(itemPalettes);
    free(cursor);
    free(battleInterface);
    free(battleBg);
    free(battleAnim);
    free(gfxSfx);
}


static void TestTcgPhase4BBagAndPokedexInHost(void)
{
    char *itemConst = ReadSourceFile("include/constants/item.h");
    char *globalConst = ReadSourceFile("include/constants/global.h");
    char *itemSrc = ReadSourceFile("src/item.c");
    char *itemMenu = ReadSourceFile("src/item_menu.c");
    char *itemMenuIcons = ReadSourceFile("src/item_menu_icons.c");
    char *itemIcon = ReadSourceFile("src/item_icon.c");
    char *pokedex = ReadSourceFile("src/pokedex.c");
    char *strings = ReadSourceFile("src/strings.c");
    char *tcgSave = ReadSourceFile("src/tcg_save.c");

    Check(itemConst != NULL && globalConst != NULL && itemSrc != NULL && itemMenu != NULL
       && itemMenuIcons != NULL && itemIcon != NULL && pokedex != NULL && strings != NULL
       && tcgSave != NULL,
          "Phase 4B bag/Pokedex sources are readable by the host harness");

    if (itemConst != NULL && globalConst != NULL)
    {
        Check(strstr(itemConst, "POCKET_TCG_") == NULL
           && strstr(itemConst, "    POCKET_ITEMS,\n    POCKET_MEDICINE,\n    POCKET_POKE_BALLS,\n    POCKET_TM_HM,\n    POCKET_BERRIES,\n    POCKET_KEY_ITEMS,\n    POCKET_BINDER_GRASS,\n    POCKET_BINDER_FIRE,\n    POCKET_BINDER_WATER,\n    POCKET_BINDER_LIGHTNING,\n    POCKET_BINDER_FIGHTING,\n    POCKET_BINDER_PSYCHIC,\n    POCKET_BINDER_COLORLESS,\n    POCKET_BINDER_TRAINER,") != NULL
           && strstr(itemConst, "#define POCKET_ITEMS_LEG POCKET_ITEMS") != NULL,
              "bag pocket enum preserves HnS pockets first and appends the 8 ordered binder pockets");
        Check(strstr(globalConst, "#define BAG_TCG_POCKET_CAPACITY 180") != NULL
           && strstr(globalConst, "BAG_TCG_POKEMON_COUNT") == NULL
           && strstr(globalConst, "BAG_TCG_ITEMS_COUNT") == NULL
           && strstr(globalConst, "BAG_TCG_SUPPORTERS_COUNT") == NULL,
              "binder pocket capacity replaces the old TCG pocket capacities");
    }

    if (itemSrc != NULL)
    {
        Check(strstr(itemSrc, "static bool8 IsTcgBagPocket(enum Pocket pocketId)") != NULL
           && strstr(itemSrc, "return IsBinderBagPocket(pocketId);") != NULL
           && strstr(itemSrc, "static enum Pocket TcgEnergyTypeToBinderPocket(u8 energyType)") != NULL
           && strstr(itemSrc, "case ENERGY_GRASS:\n        return POCKET_BINDER_GRASS;") != NULL
           && strstr(itemSrc, "case ENERGY_FIRE:\n        return POCKET_BINDER_FIRE;") != NULL
           && strstr(itemSrc, "case ENERGY_WATER:\n        return POCKET_BINDER_WATER;") != NULL
           && strstr(itemSrc, "case ENERGY_LIGHTNING:\n        return POCKET_BINDER_LIGHTNING;") != NULL
           && strstr(itemSrc, "case ENERGY_FIGHTING:\n        return POCKET_BINDER_FIGHTING;") != NULL
           && strstr(itemSrc, "case ENERGY_PSYCHIC:\n        return POCKET_BINDER_PSYCHIC;") != NULL
           && strstr(itemSrc, "case ENERGY_COLORLESS:\n    default:\n        // Metal/Darkness and unknown energies fall back to Colorless.\n        return POCKET_BINDER_COLORLESS;") != NULL,
              "binder pockets split Pokemon by TCG energy type with Colorless fallback");
        Check(strstr(itemSrc, "if (pocketId == POCKET_BINDER_TRAINER)\n        return TcgCard_IsTrainerLike(info);") != NULL
           && strstr(itemSrc, "return POCKET_BINDER_TRAINER;") != NULL
           && strstr(itemSrc, "static struct ItemSlot BagPocket_GetTcgSlotData(enum Pocket pocketId, u32 pocketPos)") != NULL
           && strstr(itemSrc, "static void BagPocket_SetTcgSlotData(enum Pocket pocketId, u32 pocketPos, struct ItemSlot newSlot)") != NULL
           && strstr(itemSrc, "u16 count = TcgSave_GetCardCount(cardId);") != NULL
           && strstr(itemSrc, "TcgSave_SetCardCount((u16)newSlot.itemId, newSlot.quantity);") != NULL
           && strstr(itemSrc, "TcgPokedex_MarkOwnedCard((u16)newSlot.itemId);") != NULL,
              "Trainer binder pocket merges item/supporter cards and all binder pockets are virtual card-count views");
        Check(strstr(itemSrc, "gBagPockets[POCKET_BINDER_GRASS].itemSlots = NULL;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_FIRE].itemSlots = NULL;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_WATER].itemSlots = NULL;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_LIGHTNING].itemSlots = NULL;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_FIGHTING].itemSlots = NULL;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_PSYCHIC].itemSlots = NULL;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_COLORLESS].itemSlots = NULL;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_TRAINER].itemSlots = NULL;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_GRASS].capacity = BAG_TCG_POCKET_CAPACITY;") != NULL
           && strstr(itemSrc, "gBagPockets[POCKET_BINDER_TRAINER].capacity = BAG_TCG_POCKET_CAPACITY;") != NULL
           && strstr(itemSrc, "if (IsTcgBagPocket(pocketId) || gBagPockets[pocketId].itemSlots == NULL)") != NULL
           && strstr(itemSrc, "if (IsTcgBagPocket(pocketId))\n        return; // virtual binder pockets compact automatically") != NULL,
              "all 8 binder pockets are virtual pockets that skip encryption/compaction");
        Check(strstr(itemSrc, "if (GameMode_IsTcg())\n    {\n        enum Pocket itemPocket = GetItemPocket(itemId);") != NULL
           && strstr(itemSrc, "tcgCardId = GetCardIdFromItemId(itemId);") != NULL
           && strstr(itemSrc, "return TcgSave_GetCardCount(cardId) >= count;") != NULL
           && strstr(itemSrc, "TcgSave_ClearCardCounts();") != NULL,
              "AddBagItem conversion, checks and ClearBag are isolated behind Tcg_IsModeEnabled");
        Check(strstr(itemSrc,
            "static bool8 TcgPocketStoresRealItems(enum Pocket pocket)\n"
            "{\n"
            "    return pocket == POCKET_KEY_ITEMS\n"
            "        || pocket == POCKET_POKE_BALLS\n"
            "        || pocket == POCKET_TM_HM;\n"
            "}") != NULL
           && strstr(itemSrc,
            "    if (GameMode_IsTcg() && !TcgPocketStoresRealItems(GetItemPocket(itemId)))\n"
            "    {\n"
            "        u16 cardId = GetCardIdFromItemId(itemId);\n"
            "        if (cardId != 0)\n"
            "        {\n"
            "            enum Pocket tcgPocket = GetTcgCardBagPocket(cardId);") != NULL
           && strstr(itemSrc,
            "        if (GetTcgCardInfo(itemId) != NULL)\n"
            "        {\n"
            "            enum Pocket tcgPocket = GetTcgCardBagPocket(itemId);") == NULL,
              "RemoveBagItem/CheckBagHasItem/CountTotalItemQuantityInBag keep real balls, Key Items and TMs in their vanilla pockets instead of treating numeric item IDs as TCG card IDs");
    }

    if (itemMenu != NULL)
    {
        Check(strstr(itemMenu, "max(BAG_TCG_POCKET_CAPACITY,") != NULL
           && strstr(itemMenu, "struct ItemSlot bagPocket_Medicine[BAG_MEDICINE_COUNT];") != NULL
           && strstr(itemMenu, "u8 bagPocket_TcgCounts[TCG_SAVE_CARD_COUNT_BYTES];") != NULL
           && strstr(itemMenu, "bagPocket_TcgCountsExtended") == NULL,
              "item list buffers account for the larger binder pockets and preserve Wally backup");
        Check(strstr(itemMenu, "return GameMode_IsTcg() ? POCKET_BINDER_GRASS : POCKET_ITEMS;") != NULL
           && strstr(itemMenu, "gBagPosition.pocket = DefaultBagPocketForGame();") != NULL
           && strstr(itemMenu, "GoToBagMenu(ITEMMENULOCATION_FIELD, DefaultBagPocketForGame(), CB2_ReturnToFieldWithOpenMenu);") != NULL
           && strstr(itemMenu, "if (GameMode_IsTcg())\n        SyncTcgPokedexFlags();") != NULL
           && strstr(itemMenu, "if (gBagPosition.pocket >= POCKETS_COUNT)\n            gBagPosition.pocket = DefaultBagPocketForGame();") != NULL,
              "TCG opens on the Binder Grass pocket and non-TCG opens on normal Items");
        Check(strstr(itemMenu, "[ACTION_SUMMARY]           = {COMPOUND_STRING(\"SUMMARY\"),   {ItemMenu_Summary}},") != NULL
           && strstr(itemMenu, "[ACTION_SELECT_CARD]       = {COMPOUND_STRING(\"SELECT\"),    {ItemMenu_SelectCard}},") != NULL
           && strstr(itemMenu, "static const u8 sContextMenuItems_TcgCardsPocket[] = {") != NULL
           && strstr(itemMenu, "static const u8 sContextMenuItems_TcgCardsBattle[] = {") != NULL
           && strstr(itemMenu, "static const u8 sContextMenuItems_TcgCardsPcBox[] = {") != NULL,
              "binder card summary/toss/battle/PC context menus are present");
        Check(strstr(itemMenu, "if (IsBinderBagPocket(gBagPosition.pocket))\n    {\n        const struct TcgCardInfo *cardInfo = GetTcgCardInfo(itemId);") != NULL
           && strstr(itemMenu, "end = TcgFormatCardCode(cardInfo->cardId, dest);") != NULL
           && strstr(itemMenu, "end = StringCopy(end, cardName);") != NULL
           && strstr(itemMenu, "TcgFormatCardNumber(cardInfo->cardId, end);") == NULL
           && strstr(itemMenu, "const u8 *description = TcgCard_GetDescriptionText(cardInfo, descBuf, sizeof(descBuf),\n                        FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 3);") != NULL
           && strstr(itemMenu, "str = (cardInfo->description != NULL) ? cardInfo->description : GetItemDescription(itemId);") == NULL
           && strstr(itemMenu, "CreateTempMonFromCardId(&sBagSummaryMon, gSpecialVar_ItemId);") != NULL
           && strstr(itemMenu, "ShowPokemonSummaryScreen(SUMMARY_MODE_LOCK_MOVES, &sBagSummaryMon, 0, 0, CB2_ReturnToBagMenuPocket);") != NULL,
              "binder card names use the two-letter card code prefix, descriptions use the shared card helper and summary screen entry");
        Check(strstr(itemMenu, "if (IsBinderBagPocket(gBagPosition.pocket))\n    {\n        if (gBagPosition.location == ITEMMENULOCATION_BATTLE") != NULL
           && strstr(itemMenu, "static void Task_ItemContext_GiveToPC(u8 taskId)\n{\n    if (IsBinderBagPocket(gBagPosition.pocket))") != NULL
           && strstr(itemMenu, "GetItemNameFromPocket(gStringVar1, gSpecialVar_ItemId);") != NULL,
              "binder cards never route through vanilla battle-use or item-give item logic");
        Check(strstr(itemMenu,
            "static const u8 sContextMenuItems_ItemsPocket_Tcg[] = {\n"
            "    ACTION_USE,         ACTION_TOSS,\n"
            "    ACTION_DUMMY,       ACTION_CANCEL\n"
            "};") != NULL
           && strstr(itemMenu,
            "static const u8 sContextMenuItems_BallsPocket_Tcg[] = {\n"
            "    ACTION_TOSS,        ACTION_CANCEL\n"
            "};") != NULL
           && strstr(itemMenu,
            "static const u8 sContextMenuItems_TmHmPocket_Tcg[] = {\n"
            "    ACTION_CANCEL\n"
            "};") != NULL
           && strstr(itemMenu,
            "static const u8 sContextMenuItems_BerriesPocket_Tcg[] = {\n"
            "    ACTION_CHECK_TAG,   ACTION_TOSS,\n"
            "    ACTION_DUMMY,       ACTION_CANCEL\n"
            "};") != NULL
           && strstr(itemMenu,
            "static const u8 sContextMenuItems_MedicinePocket_Tcg[] = {\n"
            "    ACTION_TOSS,        ACTION_CANCEL\n"
            "};") != NULL
           && strstr(itemMenu, "if (GameMode_IsTcg())\n            {\n                switch (gBagPosition.pocket)") != NULL
           && strstr(itemMenu,
            "        if (GameMode_IsTcg()\n"
            "         && (gBagPosition.pocket == POCKET_MEDICINE\n"
            "          || gBagPosition.pocket == POCKET_BERRIES\n"
            "          || gBagPosition.pocket == POCKET_TM_HM))\n"
            "        {\n"
            "            gBagMenu->contextMenuItemsPtr = sContextMenuItems_Cancel;") != NULL,
              "TCG pocket menus drop Give, drop Use from Medicine/Berries/TMHM, place gaps bottom-left, order Berries Check Tag before Toss, and allow Poke Ball Use only in battle");
        Check(strstr(itemMenu,
            "static void PrintThereIsNoPokemon(u8 taskId)\n"
            "{\n"
            "    if (GameMode_IsTcg())\n"
            "        DisplayDadsAdviceCannotUseItemMessage(taskId, FALSE);\n"
            "    else\n"
            "        DisplayItemMessage(taskId, FONT_NORMAL, gText_NoPokemon, HandleErrorMessage);\n"
            "}") != NULL,
              "TCG items that used to report There is no POKeMON now show ELM's advice without affecting distinct item messages like Repel");
    }

    {
        char *scriptCmd = ReadSourceFile("src/scrcmd.c");
        char *obtainScript = ReadSourceFile("data/scripts/obtain_item.inc");
        char *scriptMenuConst = ReadSourceFile("include/constants/script_menu.h");
        char *scriptMenuData = ReadSourceFile("src/data/script_menu.h");
        char *goldenrodStore = ReadSourceFile("data/maps/GoldenrodCity_DepartmentStore_2F_hns/scripts.inc");
        char *lilycoveStore = ReadSourceFile("data/maps/LilycoveCity_DepartmentStoreRooftop/scripts.inc");

        Check(itemSrc != NULL
           && strstr(itemSrc, "u16 Tcg_GetCardIdForItemDisplay(enum Item itemId)") != NULL
           && strstr(itemSrc, "return GetCardIdFromItemId(itemId);") != NULL
           && strstr(itemSrc, "u8 *Tcg_CopyItemDisplayName(enum Item itemId, u8 *dst, u16 quantity)") != NULL
           && strstr(itemSrc, "u8 *end = TcgFormatCardCodeName(cardId, dst);") != NULL
           && strstr(itemSrc,
              "    if (GameMode_IsTcg())\n"
              "    {\n"
              "        u16 cardId = Tcg_GetCardIdForItemDisplay(itemId);\n"
              "\n"
              "        if (cardId != 0)\n"
              "            return BagPocket_GetFreeSpaceForItem(&gBagPockets[GetTcgCardBagPocket(cardId)], (enum Item)cardId);\n"
              "    }") != NULL,
              "TCG obtained/found item names use the converted card code+name and bag space checks use its binder pocket");
        Check(scriptCmd != NULL
           && strstr(scriptCmd, "Tcg_CopyItemDisplayName(itemId, sScriptStringVars[stringVarIndex], 1);") != NULL
           && strstr(scriptCmd, "Tcg_CopyItemDisplayName(itemId, sScriptStringVars[stringVarIndex], quantity);") != NULL
           && strstr(scriptCmd,
              "    cardId = Tcg_GetCardIdForItemDisplay(itemId);\n"
              "    if (cardId != 0)\n"
              "        gSpecialVar_Result = GetTcgCardBagPocket(cardId);\n"
              "    else\n"
              "        gSpecialVar_Result = GetItemPocket(itemId);") != NULL,
              "bufferitemname/bufferitemnameplural/checkitemtype resolve the converted TCG card name and pocket");
        Check(obtainScript != NULL
           && CountSubstring(obtainScript, "case POCKET_BINDER_TRAINER") == 2
           && strstr(obtainScript,
              "EventScript_BufferBinderTrainerPocket::\n"
              "\tbufferstdstring STR_VAR_3, STDSTRING_BINDER_TRAINER") != NULL
           && strstr(obtainScript,
              "EventScript_BufferPutAwayPocketBinderTrainer::\n"
              "\tbufferstdstring STR_VAR_3, STDSTRING_BINDER_TRAINER") != NULL,
              "obtain/found/put-away scripts handle TRAINER and all binder pocket names");
        Check(scriptMenuConst != NULL && scriptMenuData != NULL
           && strstr(scriptMenuConst, "#define STDSTRING_BINDER_TRAINER   49") != NULL
           && strstr(scriptMenuData, "[STDSTRING_BINDER_TRAINER]   = COMPOUND_STRING(\"TRAINER\"),") != NULL,
              "binder pocket names are exposed as script strings");
        Check(goldenrodStore != NULL && lilycoveStore != NULL
           && strstr(goldenrodStore, "\tcheckitemtype VAR_TEMP_0\n\tcall EventScript_BufferPutAwayPocketName") != NULL
           && strstr(lilycoveStore, "\tcheckitemtype VAR_TEMP_0\n\tcall EventScript_BufferPutAwayPocketName") != NULL,
              "HnS vending scripts derive the resulting pocket dynamically instead of hardcoding MEDICINE");
    }

    if (itemMenuIcons != NULL && itemIcon != NULL)
    {
        Check(strstr(itemMenuIcons, "sBagIconTemplates") == NULL
           && strstr(itemMenuIcons, "if (GameMode_IsTcg() && itemId != ITEM_LIST_END\n         && IsBinderBagPocket(gBagPosition.pocket)\n         && gBagPosition.pocket != POCKET_BINDER_TRAINER)") != NULL
           && strstr(itemMenuIcons, "GetMonIconTiles(cardInfo->species, FALSE)") != NULL
           && strstr(itemMenuIcons, "SetSpriteTemplateForSprite(iconSpriteId, &spriteTemplate);") != NULL
           && strstr(itemMenuIcons, "gSprites[iconSpriteId].x2 = isMonIcon ? 20 : 24;") != NULL
           && strstr(itemMenuIcons, "gSprites[iconSpriteId].y2 = isMonIcon ? 81 : 88;") != NULL,
              "binder previews draw real Pokemon card icons and shared item icons for trainer cards");
        Check(strstr(itemIcon, "memset(dest, 0, 0x200);") != NULL
           && strstr(itemIcon, "sItemIconTemplates") == NULL
           && CountSubstring(itemIcon, "SetSpriteTemplateForSprite(spriteId, &spriteTemplate);") == 2
           && strstr(itemIcon, "if (IndexOfSpriteTileTag(tilesTag) == 0xFF)") != NULL
           && strstr(itemIcon, "if (LoadSpritePalette(&spritePalette) == 0xFF)") != NULL
           && strstr(itemIcon, "Free(spriteTemplate);") == NULL,
              "item icon creation clears padding, fails closed and keeps template storage alive");
    }

    if (pokedex != NULL)
    {
        Check(strstr(pokedex, "static bool32 PlayerOwnsSpeciesCard(u16 dexNum)") != NULL
           && strstr(pokedex, "if (!GameMode_IsTcg())\n        return FALSE;") != NULL
           && strstr(pokedex, "if (GameMode_IsTcg())\n            SyncTcgPokedexFlags();") != NULL
           && strstr(pokedex, "GetCardQuantityInBag(cardId) > 0") != NULL,
              "Pokedex card ownership helper and sync are isolated behind Tcg_IsModeEnabled");
        Check(strstr(pokedex, "GetSetPokedexFlag(temp_dexNum, FLAG_GET_SEEN) || ownsCard") != NULL
           && strstr(pokedex, "GetSetPokedexFlag(temp_dexNum, FLAG_GET_CAUGHT) || ownsCard") != NULL
           && CountSubstring(pokedex, "PlayerOwnsSpeciesCard(temp_dexNum)") >= 3,
              "Pokedex list and seen/owned views merge TCG card ownership");
    }

    if (strings != NULL && tcgSave != NULL)
    {
        Check(strstr(strings, "POCKET_TCG_") == NULL
           && strstr(strings, "[POCKET_BINDER_GRASS] =     COMPOUND_STRING(\"GRASS\"),") != NULL
           && strstr(strings, "[POCKET_BINDER_FIRE] =      COMPOUND_STRING(\"FIRE\"),") != NULL
           && strstr(strings, "[POCKET_BINDER_WATER] =     COMPOUND_STRING(\"WATER\"),") != NULL
           && strstr(strings, "[POCKET_BINDER_LIGHTNING] = COMPOUND_STRING(\"LIGHTNING\"),") != NULL
           && strstr(strings, "[POCKET_BINDER_FIGHTING] =  COMPOUND_STRING(\"FIGHTING\"),") != NULL
           && strstr(strings, "[POCKET_BINDER_PSYCHIC] =   COMPOUND_STRING(\"PSYCHIC\"),") != NULL
           && strstr(strings, "[POCKET_BINDER_COLORLESS] = COMPOUND_STRING(\"COLORLESS\"),") != NULL
           && strstr(strings, "[POCKET_BINDER_TRAINER] =   COMPOUND_STRING(\"TRAINER\"),") != NULL,
              "bag pocket labels preserve normal pockets and name all 8 binder pockets");
        Check(strstr(tcgSave, "bool32 AddCardToBag(u16 cardId, u16 count)") != NULL
           && strstr(tcgSave, "TcgPokedex_MarkOwnedCard(cardId);") != NULL,
              "AddCardToBag marks owned species in the Pokedex");
    }

    free(itemConst);
    free(globalConst);
    free(itemSrc);
    free(itemMenu);
    free(itemMenuIcons);
    free(itemIcon);
    free(pokedex);
    free(strings);
    free(tcgSave);
}


static void TestTcgBagBinderModesInHost(void)
{
    char *itemHeader = ReadSourceFile("include/item.h");
    char *itemConst = ReadSourceFile("include/constants/item.h");
    char *itemSrc = ReadSourceFile("src/item.c");
    char *itemMenu = ReadSourceFile("src/item_menu.c");
    char *itemMenuHeader = ReadSourceFile("include/item_menu.h");
    char *itemMenuIcons = ReadSourceFile("src/item_menu_icons.c");
    char *strings = ReadSourceFile("src/strings.c");

    Check(itemHeader != NULL && itemConst != NULL && itemSrc != NULL && itemMenu != NULL
       && itemMenuHeader != NULL && itemMenuIcons != NULL && strings != NULL,
          "binder-mode bag sources are readable by the host harness");

    if (itemHeader != NULL)
    {
        Check(strstr(itemHeader, "static inline bool8 IsBinderBagPocket(enum Pocket pocketId)") != NULL
           && strstr(itemHeader, "return pocketId >= POCKET_BINDER_GRASS && pocketId <= POCKET_BINDER_TRAINER;") != NULL,
              "shared binder predicate covers the contiguous 8-pocket binder range");
    }

    if (itemConst != NULL && itemSrc != NULL && strings != NULL)
    {
        Check(strstr(itemConst, "    POCKET_BINDER_GRASS,\n    POCKET_BINDER_FIRE,\n    POCKET_BINDER_WATER,\n    POCKET_BINDER_LIGHTNING,\n    POCKET_BINDER_FIGHTING,\n    POCKET_BINDER_PSYCHIC,\n    POCKET_BINDER_COLORLESS,\n    POCKET_BINDER_TRAINER,") != NULL,
              "binder pockets follow the exact GRASS/FIRE/WATER/LIGHTNING/FIGHTING/PSYCHIC/COLORLESS/TRAINER order");
        Check(strstr(itemSrc, "if (pocketId == POCKET_BINDER_TRAINER)\n        return TcgCard_IsTrainerLike(info);\n    if (TcgCard_IsItemPokemon(info))\n        return FALSE;") != NULL
           && strstr(itemSrc, "if (pocketId >= POCKET_BINDER_GRASS && pocketId <= POCKET_BINDER_COLORLESS)\n        return (info->cardType == CARD_TYPE_POKEMON_BASIC\n             || info->cardType == CARD_TYPE_POKEMON_STAGE1\n             || info->cardType == CARD_TYPE_POKEMON_STAGE2)\n            && TcgEnergyTypeToBinderPocket(TcgChallenges_GetCardEnergyType(info)) == pocketId;") != NULL
           && strstr(itemSrc, "if (TcgCard_IsTrainerLike(info))\n        return POCKET_BINDER_TRAINER;") != NULL
           && strstr(itemSrc, "// Metal/Darkness and unknown energies fall back to Colorless.") != NULL,
              "binder matching merges trainer item/supporter and item-Pokemon cards into the Trainer pocket and routes other Pokemon to their energy pocket");
        Check(strstr(strings, "[POCKET_ITEMS] =        COMPOUND_STRING(\"ITEMS\"),") != NULL
           && strstr(strings, "[POCKET_MEDICINE] =     COMPOUND_STRING(\"MEDICINE\"),") != NULL
           && strstr(strings, "[POCKET_POKE_BALLS] =   COMPOUND_STRING(\"POKé BALLS\"),") != NULL
           && strstr(strings, "[POCKET_TM_HM]  =       COMPOUND_STRING(\"TMs & HMs\"),") != NULL
           && strstr(strings, "[POCKET_BERRIES] =      COMPOUND_STRING(\"BERRIES\"),") != NULL
           && strstr(strings, "[POCKET_KEY_ITEMS] =    COMPOUND_STRING(\"KEY ITEMS\"),") != NULL,
              "all original HnS pocket labels remain intact");
    }

    if (itemMenuHeader != NULL)
    {
        Check(strstr(itemMenuHeader, "u8 pocketSwitchTarget;") != NULL,
              "bag menu stores the in-flight pocket switch target for mode transitions");
    }

    if (itemMenu != NULL)
    {
        Check(strstr(itemMenu, "static const u8 sText_BagModeHeader[] = _(\"{L_BUTTON} BINDER {R_BUTTON} BAG\");") != NULL
           && strstr(itemMenu, "static const u16 sBagModeHeaderPalette[] = INCBIN_U16(\"graphics/interface/option_menu_text_custom.gbapal\");") != NULL
           && strstr(itemMenu, "[WIN_BAG_MODE] = {\n        .bg = 1,\n        .tilemapLeft = 0,\n        .tilemapTop = 2,\n        .width = 14,\n        .height = 3,\n        .paletteNum = 2,\n        .baseBlock = 0x280,\n    },\n    [WIN_TCG_POCKET_DOTS] = {\n        .bg = 1,\n        .tilemapLeft = 0,\n        .tilemapTop = 5,\n        .width = 5,\n        .height = 4,\n        .paletteNum = 1,\n        .baseBlock = 0x2B0,\n    },") != NULL
           && strstr(itemMenu, "[WIN_POCKET_NAME] = {\n        .bg = 0,\n        .tilemapLeft = 4,\n        .tilemapTop = 1,\n        .width = 8,\n        .height = 2,") != NULL
           && strstr(itemMenu, "if (!GameMode_IsTcg())\n        return;\n    FillWindowPixelBuffer(WIN_BAG_MODE, PIXEL_FILL(0));\n    offset = GetStringCenterAlignXOffset(FONT_SMALL_NARROW, sText_BagModeHeader, 0x70);\n    BagMenu_Print(WIN_BAG_MODE, FONT_SMALL_NARROW, sText_BagModeHeader, offset, 6, 0, 0, TEXT_SKIP_DRAW, COLORID_BAG_MODE);\n    CopyWindowToVram(WIN_BAG_MODE, COPYWIN_FULL);") != NULL
           && strstr(itemMenu, "if (GameMode_IsTcg())\n    {\n        FillWindowPixelBuffer(WIN_BAG_MODE, PIXEL_FILL(0));\n        PutWindowTilemap(WIN_BAG_MODE);\n        FillWindowPixelBuffer(WIN_TCG_POCKET_DOTS, PIXEL_FILL(0));\n        PutWindowTilemap(WIN_TCG_POCKET_DOTS);\n    }") != NULL
           && strstr(itemMenu, "LoadPalette(sBagModeHeaderPalette, BG_PLTT_ID(2), PLTT_SIZE_4BPP);") != NULL,
              "TCG bag mode header is one centered L BINDER R BAG line lowered to y-offset 6 on a BG1 overlay while non-TCG hides it along with the TCG dot window");
        Check(strstr(itemMenu, ".firstY = 16,") != NULL
           && strstr(itemMenu, ".secondY = 16,") != NULL
           && strstr(itemMenu, "ShiftBagBannerRowsForModeHeader") == NULL
           && strstr(itemMenu, "DecompressDataWithHeaderWram(gBagScreen_GfxTileMap, gBagMenu->tilemapBuffer);\n            if (GameMode_IsTcg())\n                PatchBagPocketHeaderTilemap();\n            gBagMenu->graphicsLoadState++;") != NULL,
              "bag banner and pocket title stay in their original top position above the pocket indicators");
        Check(strstr(itemMenu, "static void DrawTcgPocketDots(u8 selectedSlot)\n{\n    u8 row, col;\n\n    FillWindowPixelBuffer(WIN_TCG_POCKET_DOTS, PIXEL_FILL(0));\n    for (row = 0; row < 4; row++)\n    {\n        u8 centerY = 2 + row * 8;") != NULL
           && strstr(itemMenu, "if (row < 2)\n        {\n            u8 baseSlot = row * 4;\n\n            for (col = 0; col < 4; col++)\n            {\n                u8 centerX = 8 + col * 8;") != NULL
           && strstr(itemMenu, "FillWindowPixelRect(WIN_TCG_POCKET_DOTS, 0x0E, centerX - 2, selectedY, 4, 4);") != NULL
           && strstr(itemMenu, "FillWindowPixelRect(WIN_TCG_POCKET_DOTS, 0x0A, centerX - 1, unselectedY, 2, 2);") != NULL
           && strstr(itemMenu, "else\n        {\n            u8 baseBag = (row - 2) * 3;\n\n            for (col = 0; col < 3; col++)\n            {\n                u8 centerX = 12 + col * 8;") != NULL
           && strstr(itemMenu, "CopyWindowToVram(WIN_TCG_POCKET_DOTS, COPYWIN_GFX);") != NULL
           && strstr(itemMenu, "FillBgTilemapBufferRect_Palette0(2, 0x0002, 3, 3, 8, 1);\n        ScheduleBgCopyTilemapToVram(2);\n        DrawTcgPocketDots(CombinedBagSlotForPocket(pocketId));") != NULL
           && strstr(itemMenu, "for (i = 0; i < TCG_COMBINED_BAG_COUNT; i++)\n        {\n            tile = (POCKET_ITEMS + i == pocketId) ? 0x102B : 0x1017;\n            FillBgTilemapBufferRect_Palette0(2, tile, 5 + i, 3, 1, 1);\n        }") != NULL,
              "TCG pocket indicators are transparent BG1-window pixel indicators drawn with half-tile x offsets so 4-dot rows are centered on the item preview cell, 3-dot rows sit in their gaps, and the block sits lower near the card preview; non-TCG keeps vanilla six dots at cols 5..10 row 3");
        Check(strstr(itemMenu, "static void LoadBagPocketHeaderPalette(u8 pocketId)") != NULL
           && strstr(itemMenu, "static void PatchBagPocketHeaderTilemap(void)") != NULL
           && strstr(itemMenu, "LoadBagPocketHeaderPalette(gBagPosition.pocket);\n        gBagMenu->graphicsLoadState++;") != NULL
           && strstr(itemMenu, "LoadBagPocketHeaderPalette(gBagPosition.pocket);\n        LoadBagItemListBuffers(gBagPosition.pocket);") != NULL
           && strstr(itemMenu, "tilemap[row * 32 + col] = (tilemap[row * 32 + col] & 0x0FFF) | 0x3000;") != NULL
           && strstr(itemMenu, "palette[3] = RGB(16, 15, 14);") != NULL
           && strstr(itemMenu, "#define TCG_BINDER_COLORLESS_SHADOW_IDX 5") != NULL
           && strstr(itemMenu, "palette[TCG_BINDER_COLORLESS_SHADOW_IDX] = RGB(22, 22, 22);") != NULL
           && strstr(itemMenu, "if (tPocketSwitchTimer == 8)\n            LoadBagPocketHeaderPalette(gBagMenu->pocketSwitchTarget);") != NULL
           && strstr(itemMenu, "palette[10] = GetBagPocketHeaderColor(pocketId);") != NULL
           && strstr(itemMenu, "[WIN_POCKET_NAME] = {\n        .bg = 0,\n        .tilemapLeft = 4,\n        .tilemapTop = 1,\n        .width = 8,\n        .height = 2,\n        .paletteNum = 3,") != NULL
           && strstr(itemMenu, "COLORID_TCG_BINDER_NAME") != NULL
           && strstr(itemMenu, "COLORID_TCG_BINDER_DARK_NAME") != NULL
           && strstr(itemMenu, "fontId1 = IsBinderPocketName(pocketName1) ? FONT_SMALL : FONT_NORMAL;") != NULL
           && strstr(itemMenu, "colorId1 = IsBinderPocketName(pocketName1)\n        ? ((pocketName1 == gPocketNamesStringsTable[POCKET_BINDER_COLORLESS])\n            ? COLORID_TCG_BINDER_DARK_NAME : COLORID_TCG_BINDER_NAME)\n        : COLORID_POCKET_NAME;") != NULL
           && strstr(itemMenu, "if (pocketName2 != NULL)\n    {\n        fontId2 = IsBinderPocketName(pocketName2) ? FONT_SMALL : FONT_NORMAL;") != NULL
           && strstr(itemMenu, "RGB(15, 25, 10), // Grass (energy icon)") != NULL
           && strstr(itemMenu, "RGB(30, 10,  6), // Fire (energy icon)") != NULL
           && strstr(itemMenu, "RGB( 5, 19, 31), // Water (energy icon)") != NULL
           && strstr(itemMenu, "RGB(29, 26,  6), // Lightning (energy icon)") != NULL
           && strstr(itemMenu, "RGB(25,  7, 13), // Fighting (energy icon)") != NULL
           && strstr(itemMenu, "RGB(19, 11, 28), // Psychic (energy icon)") != NULL
           && strstr(itemMenu, "RGB(31, 31, 31), // Colorless (energy icon: white)") != NULL
           && strstr(itemMenu, "RGB(13, 20, 18), // Trainer") != NULL
           && strstr(itemMenu, "CreateBagPocketTypeIcon") == NULL
           && strstr(itemMenu, "GetBagPocketTypeIcon") == NULL
           && strstr(itemMenu, "LoadCompressedSpriteSheet(&gSpriteSheet_MoveTypes);") == NULL,
              "binder header colors the ribbon with the pocket color and draws the pocket name with the font instead of overlaying type badge sprites");
        Check(strstr(itemMenuIcons, "CreateSprite(&sBagSpriteTemplate, GameMode_IsTcg() ? 72 : 68, GameMode_IsTcg() ? 68 : 66, 0);") != NULL,
              "TCG bag sprite shifts one tile left to x=72 and 2px down to y=68 while non-TCG restores vanilla x=68/y=66");
        Check(strstr(itemMenu, "TcgCard_BuildMemoText(cardInfo, gStringVar4, TCG_CARD_MEMO_WIDTH);") != NULL
           && strstr(itemMenu, "if (TcgCard_IsTrainerLike(cardInfo))") != NULL,
              "bag descriptions show the summary ability/moves memo for Pokemon cards and effect text for Trainer cards (including item-Pokemon like Mysterious Fossil/Clefairy Doll)");
        Check(strstr(itemMenu, "if (pocketId >= POCKET_BINDER_GRASS && pocketId <= POCKET_BINDER_TRAINER)\n        return pocketId - POCKET_BINDER_GRASS;") != NULL
           && strstr(itemMenu, "return TCG_COMBINED_BINDER_COUNT + (pocketId - POCKET_ITEMS);") != NULL
           && strstr(itemMenu, "return (CombinedBagSlotForPocket(targetPocket) > CombinedBagSlotForPocket(currentPocket))\n        ? MENU_CURSOR_DELTA_RIGHT : MENU_CURSOR_DELTA_LEFT;") != NULL
           && strstr(itemMenu, "if (JOY_NEW(L_BUTTON))\n            {\n                if (gBagPosition.pocket != POCKET_BINDER_GRASS)\n                {\n                    PlaySECursorMove(SE_SELECT);\n                    SwitchBagPocketTo(taskId, POCKET_BINDER_GRASS,\n                        CombinedBagSwitchDirection(gBagPosition.pocket, POCKET_BINDER_GRASS), FALSE);\n                }\n                return;\n            }\n            if (JOY_NEW(R_BUTTON))\n            {\n                if (gBagPosition.pocket != POCKET_ITEMS)\n                {\n                    PlaySECursorMove(SE_SELECT);\n                    SwitchBagPocketTo(taskId, POCKET_ITEMS,\n                        CombinedBagSwitchDirection(gBagPosition.pocket, POCKET_ITEMS), FALSE);\n                }\n                return;\n            }") != NULL
           && strstr(itemMenu, "if (GameMode_IsTcg())\n    {\n        s16 slot = CombinedBagSlotForPocket(*bagPocketId) + deltaBagPocketId;") != NULL
           && strstr(itemMenu, "if (!GameMode_IsTcg())\n        LRKeys = GetLRKeysPressed();\n    if (JOY_NEW(DPAD_LEFT) || LRKeys == MENU_L_PRESSED)\n    {\n        PlaySECursorMove(SE_SELECT);\n        return SWITCH_POCKET_LEFT;\n    }\n    if (JOY_NEW(DPAD_RIGHT) || LRKeys == MENU_R_PRESSED)\n    {\n        PlaySECursorMove(SE_SELECT);\n        return SWITCH_POCKET_RIGHT;\n    }\n    return SWITCH_POCKET_NONE;") != NULL,
              "TCG combines 8 binder then 6 bag pockets in one DPAD carousel; L jumps to BINDER grass (slot 1) and R to BAG items (slot 9), while non-TCG cycles only the six vanilla bag pockets");
        Check(strstr(itemMenu, "return GameMode_IsTcg() ? POCKET_BINDER_GRASS : POCKET_ITEMS;") != NULL
           && strstr(itemMenu, "GoToBagMenu(ITEMMENULOCATION_FIELD, DefaultBagPocketForGame(), CB2_ReturnToFieldWithOpenMenu);") != NULL
           && strstr(itemMenu, "gBagPosition.pocket = DefaultBagPocketForGame();") != NULL,
              "default open is normal BAG for non-TCG and BINDER (Grass) for TCG");
        Check(strstr(itemMenu, "GameMode_IsTcg() ? POCKET_BINDER_TRAINER : POCKET_MEDICINE,") != NULL
           && strstr(itemMenu, "if (GameMode_IsTcg())\n                SwitchBagPocketTo(taskId, POCKET_POKE_BALLS, MENU_CURSOR_DELTA_RIGHT, FALSE);") != NULL
           && strstr(itemMenu, "static void SwitchBagPocketTo(u8 taskId, u8 newPocket, s16 direction, bool16 skipEraseList)") != NULL
           && strstr(itemMenu, "gBagPosition.pocket = gBagMenu->pocketSwitchTarget;") != NULL,
              "Wally/Old Man tutorial routes TCG Potion card to Trainer and explicitly switches to Poke Balls");
        Check(strstr(itemMenu, "IsBinderBagPocket(gBagPosition.pocket)") != NULL
           && strstr(itemMenu, "POCKET_TCG_") == NULL,
              "bag UI routes all binder pockets through the binder predicate without old TCG pocket ids");
    }

    if (itemSrc != NULL)
    {
        Check(strstr(itemSrc, "POCKET_TCG_") == NULL,
              "item storage no longer references the old TCG pocket ids");
    }

    if (itemMenuIcons != NULL)
    {
        Check(strstr(itemMenuIcons, "[POCKET_BINDER_GRASS]     = sSpriteAnim_Bag_Items,") != NULL
           && strstr(itemMenuIcons, "[POCKET_BINDER_FIRE]      = sSpriteAnim_Bag_Items,") != NULL
           && strstr(itemMenuIcons, "[POCKET_BINDER_WATER]     = sSpriteAnim_Bag_Items,") != NULL
           && strstr(itemMenuIcons, "[POCKET_BINDER_LIGHTNING] = sSpriteAnim_Bag_Items,") != NULL
           && strstr(itemMenuIcons, "[POCKET_BINDER_FIGHTING]  = sSpriteAnim_Bag_Items,") != NULL
           && strstr(itemMenuIcons, "[POCKET_BINDER_PSYCHIC]   = sSpriteAnim_Bag_Items,") != NULL
           && strstr(itemMenuIcons, "[POCKET_BINDER_COLORLESS] = sSpriteAnim_Bag_Items,") != NULL
           && strstr(itemMenuIcons, "[POCKET_BINDER_TRAINER]   = sSpriteAnim_Bag_Items,") != NULL
           && strstr(itemMenuIcons, "POCKET_TCG_") == NULL,
              "all binder pockets have bag visual animations and drop old TCG pocket checks");
    }

    free(itemHeader);
    free(itemConst);
    free(itemSrc);
    free(itemMenu);
    free(itemMenuHeader);
    free(itemMenuIcons);
    free(strings);
}

static void TestTcgPhase4BPartyHandInHost(void)
{
    char *party = ReadSourceFile("src/party_menu.c");
    char *partyData = ReadSourceFile("src/data/party_menu.h");
    char *partyHeader = ReadSourceFile("include/party_menu.h");
    char *battleUi = ReadSourceFile("src/tcg_battle_ui.c");
    char *battleUiHeader = ReadSourceFile("include/tcg_battle_ui.h");
    char *cardView = ReadSourceFile("src/tcg/ui/card_view.c");
    char *cardTransition = ReadSourceFile("src/tcg/ui/card_transition.c");
    char *cardViewHeader = ReadSourceFile("include/tcg_card_view.h");
    char *battleMain = ReadSourceFile("src/battle_main.c");
    char *battleCtrl = ReadSourceFile("src/battle_controller_player.c");

    Check(party != NULL && partyData != NULL && partyHeader != NULL
       && battleUi != NULL && battleUiHeader != NULL
       && cardView != NULL && cardTransition != NULL && cardViewHeader != NULL
       && battleMain != NULL && battleCtrl != NULL,
          "TCG hand party-menu sources are readable by the host harness");

    if (partyHeader != NULL)
    {
        Check(strstr(partyHeader, "void OpenHandPartyMenuInBattle(void);") != NULL
           && strstr(partyHeader, "void ResetTcgPartyMenuState(void);") != NULL
           && strstr(partyHeader, "bool8 Test_IsPartyMenuConfirmSlot(bool8 viewingTcgHand, s8 slot);") != NULL,
              "party menu header declares the real HAND entry/state and confirm-slot test hooks");
    }

    if (partyData != NULL)
    {
        Check(strstr(partyData, "static const struct WindowTemplate sTcgNewHandWindowTemplates[] =") != NULL
           && strstr(partyData, "static const struct WindowTemplate sTcgHandCancelButtonWindowTemplate =") != NULL
           && strstr(partyData, ".baseBlock = 0x37e") != NULL
           && strstr(partyData, "sTcgHandPartyMenuWindowTemplate") == NULL
           && strstr(partyData, "sTcgHandConfirmButtonWindowTemplate") == NULL
           && strstr(partyData, "sTcgHandDefaultMsgWindowTemplate") == NULL
           && strstr(partyData, "sTcgHandSpriteCoords") == NULL
           && strstr(partyData, "[PARTY_BOX_HAND_COLUMN] =") == NULL,
              "TCG HAND uses only the new card-viewer window templates and drops legacy hand templates");
    }

    if (party != NULL)
    {
        Check(strstr(party, "static const s16 sTcgNewHandSlotX[TCG_HAND_MAX] =") != NULL
           && strstr(party, "51, 120, 189, 51, 120, 189, 51, 120, 189, 120,") != NULL
           && strstr(party, "static const s16 sTcgNewHandSlotY[TCG_HAND_MAX] =") != NULL
           && strstr(party, "25, 25, 25, 62, 62, 62, 99, 99, 99, 136,") != NULL
           && strstr(party, "static const u8 sTcgNewHandRows[4][4] =") != NULL
           && strstr(party, "#define TCG_NEW_HAND_WIN_MSG       10") != NULL,
              "TCG HAND layout is the centered 3-3-3-1 bench grid with isolated card windows");
        Check(strstr(party, "gSprites[id].vFlip = FALSE;") != NULL
           && strstr(party, "sTcgHandNewFingerTX = x;") != NULL
           && strstr(party, "sTcgHandNewFingerX += 5;") != NULL
           && strstr(party, "TcgNewHand_OpenCard(sTcgNewCardSummaryIndex);") != NULL,
              "TCG HAND finger is never inverted and moves smoothly across all rows");
        Check(strstr(party, "[5] = RGB(28, 27, 31),") != NULL
           && strstr(party, "[3] = RGB(27, 26, 27),") != NULL
           && strstr(party, "TcgCardView_DrawSmallCostWindow(TCG_NEW_HAND_WIN_WEAK,") != NULL
           && strstr(party, "TcgCardView_DrawRetreatWindow(TCG_NEW_HAND_WIN_RETREAT,") != NULL
           && strstr(cardView, "static const u8 sTextWeakPlus20[] = _(\"+20\");") != NULL
           && strstr(cardView, "void TcgCardView_DrawSmallCostWindow(u32 winId, u8 energyType, u8 count, s16 x,") != NULL
           && strstr(cardView, "TcgCardView_DrawCostWindow(TCG_NEW_HAND_WIN_COST1 + slot, &rows[i]);") == NULL
           && strstr(party, "TcgCardView_DrawCostWindow(TCG_NEW_HAND_WIN_COST1 + slot, &rows[i]);") != NULL
           && strstr(party, "if (rowCount == 2)") != NULL
           && strstr(party, "gWindows[TCG_NEW_HAND_WIN_COST1].window.tilemapTop = 10 + ((rowCount == 2) ? 1 : 0) - raiseTiles;") != NULL
           && strstr(party, "s16 nameScreen = 9 + layout.width;") != NULL
           && strstr(party, "if (nameScreen < winEnd)\n                    nameScreen = winEnd;") != NULL
           && strstr(party, "y = 56 + 16 * sTcgNewCardAction - raise;") != NULL
           && strstr(party, "y = 80 + 16 * slot - raise;") != NULL
           && strstr(party, "{7, 10, 5}") == NULL,
              "TCG HAND card viewer matches battle card palette, weakness+20, action text and finger/cost/name geometry");
        Check(strstr(party, "TcgNewHand_StartCardRaise(bool8 up)") != NULL
           && strstr(party, "TcgNewHand_TickCardRaise(void)") != NULL
           && strstr(party, "TcgNewHand_FinishCardRaiseAnimation(void)") != NULL
           && strstr(party, "TcgNewHand_CreateActionSnapshots") == NULL
           && strstr(party, "static EWRAM_DATA struct TcgCardRaiseState sTcgNewCardRaise;") != NULL
           && strstr(party, "TcgNewHand_ShowMoveInfo();\n        }\n        gMain.state++;") != NULL
           && strstr(party, "if (sTcgNewCardMoveInfo)\n            TcgNewHand_CloseMoveInfo();\n        else\n            TcgNewHand_StartCardRaise(TRUE);") != NULL
           && strstr(party, "gSprites[sTcgNewCardArtSprite].y = TcgNewHand_CardArtY() - sTcgNewCardRaise.anim;") != NULL
           && strstr(party, "return 120 + (sTcgNewCardArtFront ? 0 : TCG_ITEM_ICON_OFFSET_X);") != NULL
           && strstr(party, "return 56 + (sTcgNewCardArtFront ? 0 : TCG_ITEM_ICON_OFFSET_Y);") != NULL
           && strstr(party, "gWindows[winId].window.tilemapTop = 7 + 2 * i - raiseTiles;") != NULL
           && strstr(party, "TcgCardRaise_Begin(&sTcgNewCardRaise, up);\n    // Rising from the normal card layout needs the raised tilemap; lowering\n    // already has the raised card tiles in place and only scrolls them back.\n    if (up)\n        TcgNewHand_DrawCard();") != NULL
           && strstr(party, "if (TcgCardRaise_Tick(&sTcgNewCardRaise))") != NULL
           && strstr(party, "vofs = TcgCardRaise_ResolveVOFS(&sTcgNewCardRaise, 0);") != NULL
           && strstr(party, "static void TcgNewHand_FlushCardTilemap(void)\n{\n    TcgCardRaise_FlushTilemap(&sTcgNewCardRaise);\n}") != NULL
           && strstr(party, "SetGpuReg(REG_OFFSET_BG0VOFS, (u16)vofs);") != NULL
           && strstr(party, "TcgNewHand_VBlankUpdate();") != NULL
           && strstr(party, "WININ_WIN0_BG0 | WININ_WIN0_BG1") != NULL
           && strstr(party, "static void TcgNewHand_FinishCardRaiseAnimation(void)\n{\n    bool8 up = (sTcgNewCardRaise.to > 0);") != NULL
           && strstr(party, "TcgNewHand_ApplyRaiseFrame();\n    TcgNewHand_FinishCardRaiseLayout(up);\n    TcgNewHand_MarkCardTilemapPending();") != NULL
           && strstr(party, "static void TcgNewHand_FinishCardRaiseLayout(bool8 up)") != NULL
           && strstr(party, "TcgNewHand_ReseatCardNormalLayout();") != NULL
           && strstr(party, "ClearWindowTilemap(panel);") != NULL
           && strstr(party, "BuildOamBuffer();\n    TcgNewHand_FlushCardTilemap();\n    DoScheduledBgTilemapCopiesToVram();") != NULL,
              "HAND Move Info raises/lowers the card through the shared battle raise state, clears old panel cells, reseats the lowered layout without a full redraw and commits BG0 atomically after OAM");
        Check(strstr(party, "TcgNewHand_ClearCardWindows(void)") != NULL
           && strstr(party, "TcgNewHand_ResetCardWindows(void)") != NULL
           && strstr(party, "TcgNewHand_ClearCardWindows();\n    TcgNewHand_ResetCardWindows();") != NULL
           && strstr(party, "TcgNewHand_RestoreCancelWindow") == NULL
           && strstr(party, "TcgNewHand_ApplyCardDim(void)") != NULL
           && strstr(party, "TcgNewHand_RestoreCardDim(void)") != NULL
           && strstr(party, "BlendPalettes(sTcgNewCardDimMask, sTcgNewCardDim, RGB_BLACK);") != NULL
           && strstr(party, "sTcgNewCardDimApplied = sTcgNewCardDim;") != NULL
           && strstr(party, "if (++sTcgNewCardDimTimer <= 4)") != NULL
           && strstr(party, "TcgNewHand_MarkCardTilemapPending();") != NULL
           && strstr(party, "TcgNewHand_MarkCardTilemapPending();\n    TcgNewHand_ApplyCardDim();") != NULL
           && strstr(party, "TcgNewHand_FlushCardTilemap();") != NULL
           && strstr(partyData, "static const struct WindowTemplate sTcgHandCancelButtonWindowTemplate =\n{\n    .bg = 2,") != NULL
           && strstr(party, "ScheduleBgCopyTilemapToVram(2);") != NULL
           && strstr(party, "TcgNewHand_SetHandWidgetsVisible") == NULL
           && strstr(party, "TcgNewHand_HideCancelBg") == NULL
           && strstr(party, "TcgNewHand_SetCardFingerTarget(FALSE);") != NULL
           && strstr(party, "TcgNewHand_SetFingerTarget(sTcgHandNewFingerTX, sTcgHandNewFingerTY, TRUE);") != NULL
           && strstr(party, "if (*y < 20)") == NULL
           && strstr(party, "#define TCG_NEW_HAND_OBJ_FRAME_PRIO 2") != NULL
           && strstr(partyData, ".width = 30, .height = 3, .paletteNum = 4, .baseBlock = 0x37e,") != NULL
           && strstr(party, "gWindows[win].window.height = 3;") != NULL,
              "HAND clears every card window on close, dims the hand view behind the card, glides the finger into the card and snaps it to the first slot initially");
        Check(strstr(party, "sTcgHandNewView") == NULL
           && strstr(party, "sViewingTcgHand = TRUE;") != NULL
           && strstr(party, "static void SyncTcgHandToPartyMenu(void)") != NULL
           && strstr(party, "if (sViewingTcgHand)\n            TcgNewHand_Create();") != NULL
           && strstr(party, "if (!sViewingTcgHand)\n            DisplayPartyMenuStdMessage(sPartyMenuInternal->messageId);") != NULL,
              "the same new HAND view is used for the opening Active choice and mid-battle HAND");
        Check(strstr(party, "DisplayTcgHandCardData") == NULL
           && strstr(party, "UpdatePartySelectionTcgHandLayout") == NULL
           && strstr(party, "Task_ReturnToChooseMonAfterTcgHandError") == NULL
           && strstr(party, "sTcgTrainerIconSpriteIds") == NULL
           && strstr(party, "TCG_HAND_WINDOW_COUNT") == NULL
           && strstr(party, "sHandTilemapColumns[14]") == NULL
           && strstr(party, "PARTY_BOX_HAND_COLUMN") == NULL,
              "legacy TCG HAND boxes, navigation, errors and trainer-icon tracking are removed");
        Check(strstr(party, "if (sViewingTcgHand)\n    {\n        // CANCEL uses the vanilla party-menu tilemap area") != NULL
           && strstr(party, "sPartyMenuInternal->spriteIdCancelPokeball = CreatePokeballButtonSprite(198, 148);") != NULL
           && strstr(party, "PartyMenuStartSpriteAnim(spriteId, animNum);") != NULL
           && strstr(party, "if (sViewingTcgHand && !gTcgBattleState.activeMonPlaced)") != NULL,
              "TCG HAND keeps the vanilla CANCEL button graphic/pokeball animation and rejects cancelling the opening Active choice");
        Check(strstr(party, "TcgNewHand_HandleInput(taskId);") != NULL
           && strstr(party, "PlaySE(SE_FAILURE);\n            return;\n        }\n        PlaySE(SE_SELECT);\n        TcgNewHand_OpenCard(sTcgHandNewFocus);") != NULL
           && strstr(party, "gPartyMenu.slotId = GetPartyMenuCancelSlot();\n            HandleChooseMonCancel(taskId, &gPartyMenu.slotId);") != NULL,
              "empty HAND slots stay focusable and confirm with the error beep; A opens the card view");
        Check(strstr(party, "static const u8 sTextActionSendOut[] = _(\"Send Out\");") != NULL
           && strstr(party, "static const u8 sTextActionView[] = _(\"View\");") != NULL
           && strstr(party, "TcgNewHand_TrySendOut(taskId, handIndex);") != NULL
           && strstr(party, "sTcgNewCardFocusKind = 1;") != NULL
           && strstr(party, "TcgNewHand_ShowMoveInfo();") != NULL
           && strstr(party, "sPartyMenuInternal->exitCallback = CB2_ShowPokemonSummaryScreen;") != NULL,
              "HAND card view exposes Send Out/View, START Move Info and SELECT summary");
        Check(strstr(party, "sTcgNewCardActionCount = (info != NULL && TcgCard_IsTrainerLike(info)) ? 1 : 2;") != NULL,
              "HAND card view hides the no-op View action for Trainer cards");
        Check(strstr(party, "sTcgNewCardSavedFocusKind = sTcgNewCardFocusKind;") != NULL
           && strstr(party, "sTcgNewCardSavedAction = sTcgNewCardAction;") != NULL
           && strstr(party, "sTcgNewCardSavedMove = sTcgNewCardMove;") != NULL
           && strstr(party, "sTcgNewCardSavedMoveMode = sTcgNewCardMoveMode;") != NULL
           && strstr(party, "sTcgNewCardSavedMoveInfo = sTcgNewCardMoveInfo;") != NULL
           && strstr(party, "TcgNewHand_ShowMoveInfo();\n        }\n        gMain.state++;") != NULL,
              "returning from summary restores the same HAND card focus, move row, mode and Move Info");
        Check(strstr(party, "else if (!gTcgBattleState.activeMonPlaced\n          && info->cardType != CARD_TYPE_POKEMON_BASIC)\n        failure = sText_TcgBasicForActive;") != NULL
           && strstr(party, "if (!TcgTrainerRules_CanUse(cardId, B_SIDE_PLAYER))") != NULL
           && strstr(party, "failure = TCG_TEXT_BENCH_FULL;") != NULL
           && strstr(party, "gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_EVOLVE;") != NULL
           && strstr(party, "TcgNewHand_ShowCardMessage(failure);") != NULL
           && strstr(party, "Task_ClosePartyMenu(taskId);") != NULL,
              "HAND Send Out validates Active/Basic/Trainer/Bench/evolution rules and shows errors under the card");
        Check(strstr(party, "#include \"tcg_card_view.h\"") != NULL
           && strstr(party, "TcgCardView_BuildRows(cardId, rows);") != NULL
           && strstr(party, "TcgCardView_BuildMoveInfoLines(cardId, sTcgNewCardMove, line1, line2);") != NULL
           && strstr(party, "TcgCardView_LoadPalette(cardId);") != NULL
           && strstr(party, "TcgCardView_SplitCardName(rowName, line1, line2, maxNameWidth)") != NULL
           && strstr(party, "TcgNewHand_ApplyCardDim();") != NULL,
              "HAND card view reuses the shared TcgCardView presentation model/palette over the party-menu backdrop");
        Check(strstr(party, "if (!GameMode_IsTcg())\n        RestoreTcgFieldFromPartyMenu();") != NULL
           && strstr(party, "if (GameMode_IsTcg())\n            TcgCardIcon_Reset();") != NULL
           && strstr(party, "TcgCardIcon_FreeSharedItemPalette();") != NULL
           && strstr(party, "TcgCardIcon_FreeHandItemPalettes();") != NULL
           && strstr(party, "if (sViewingTcgHand)\n        return TRUE;\n    RenderPartyMenuBox(sPartyMenuInternal->data[0]);") != NULL,
              "non-TCG party menu rendering is preserved and stale TCG hand state is cleared when TCG is off");
        Check(strstr(party, "if (ModeResources_UseClassicPartyMenuAssets(sViewingTcgHand))\n            LoadHeldItemIcons();") != NULL
           && strstr(party, "if (ModeResources_UseClassicPartyMenuAssets(sViewingTcgHand))\n            LoadPartyMenuAilmentGfx();") != NULL
           && strstr(party, "if (ModeResources_UseClassicPartyMenuAssets(sViewingTcgHand))\n            LoadPartyMenuBoxes(gPartyMenu.layout);") != NULL
           && strstr(party, "if (ModeResources_UseClassicPartyMenuAssets(sViewingTcgHand))\n        LoadCompressedSpriteSheet(&sSpriteSheet_MenuPokeballSmall);") != NULL
           && strstr(party, "if (!ModeResources_UseClassicPartyMenuAssets(sViewingTcgHand))\n        return;\n    sPartyMenuBoxes = Alloc(") != NULL
           && strstr(party, "if (ModeResources_UseTcgHandAssets(sViewingTcgHand))\n        {\n            LoadPalette(gPartyMenuBg_Pal, BG_PLTT_ID(0), 3 * PLTT_SIZE_4BPP);") != NULL
           && strstr(party, "if (ModeResources_UseTcgHandAssets(sViewingTcgHand))\n        return;\n    LoadUserWindowBorderGfx") != NULL
           && strstr(party, "if (ModeResources_UseTcgHandAssets(sViewingTcgHand))\n            {\n                Free(sPartyBgGfxTilemap);\n                sPartyBgGfxTilemap = NULL;\n            }") != NULL
           && strstr(party, "#include \"mode_resources.h\"") != NULL,
              "TCG HAND skips non-TCG party menu boxes, palette copies, window border and unused sprite resources through ModeResources policy");
    }

    if (battleUi != NULL && battleUiHeader != NULL)
    {
        Check(strstr(cardViewHeader, "struct TcgCardRowData") != NULL
           && strstr(cardViewHeader, "u8 TcgCardView_BuildRows(u16 cardId, struct TcgCardRowData *rows);") != NULL
           && strstr(cardViewHeader, "void TcgCardView_LoadPalettesForInfo(const struct TcgCardInfo *info);") != NULL
           && strstr(cardViewHeader, "void TcgCardView_Init(struct TcgCardView *view, u16 cardId, u8 variant);") != NULL
           && strstr(cardViewHeader, "enum TcgCardViewVariant") != NULL
           && strstr(cardView, "u8 TcgCardView_BuildRowsForInfo(const struct TcgCardInfo *info, struct TcgCardRowData *rows)") != NULL
           && strstr(cardView, "const u8 *TcgCardView_GetRowDescription(u16 cardId, u8 rowIndex)") != NULL
           && strstr(cardView, "void TcgCardView_LoadPalettesForInfo(const struct TcgCardInfo *info)") != NULL
           && strstr(cardView, "void TcgCardView_DrawCostWindow(u32 winId, const struct TcgCardRowData *row)") != NULL
           && strstr(cardView, "void TcgCardView_DrawSmallCostWindow(u32 winId, u8 energyType, u8 count, s16 x,") != NULL
           && strstr(cardView, "bool8 TcgCardView_SplitCardName(") != NULL
           && strstr(cardView, "u8 TcgCardView_BuildMoveInfoLines(") != NULL
           && strstr(cardTransition, "void TcgCardRaise_Reset(struct TcgCardRaiseState *state)") != NULL
           && strstr(cardTransition, "s16 TcgCardRaise_ResolveVOFS(struct TcgCardRaiseState *state, s16 baseVofs)") != NULL
           && strstr(cardTransition, "bool8 TcgCardRaise_FlushTilemap(struct TcgCardRaiseState *state)") != NULL
           && strstr(battleUi, "TcgCardView_BuildRowsForInfo(info, rows)") != NULL
           && strstr(battleUi, "TcgCardView_LoadPalettesForInfo(") != NULL
           && strstr(battleUi, "TcgCardView_DrawCostWindow(") != NULL
           && strstr(battleUi, "TcgCardView_DrawSmallCostWindow(") != NULL
           && strstr(battleUi, "TcgCardView_SplitCardName(") != NULL
           && strstr(battleUi, "TcgCardView_BuildMoveInfoLines(") != NULL
           && strstr(battleUi, "TcgBattleUi_BuildCardRowsForCard") == NULL
           && strstr(battleUi, "TcgUi_DrawCardCostWindow") == NULL
           && strstr(battleUi, "TcgUi_DrawCardSmallCostWindow") == NULL,
              "card row/description/palette/cost/move-info/raise logic is centralized in shared TcgCardView and TcgCardRaise modules");
        Check(strstr(battleUi, "TcgBattleUi_OpenHandBackground") == NULL
           && strstr(battleUi, "TcgUi_HandUiCreate") == NULL
           && strstr(battleUi, "sTcgHandBg") == NULL
           && strstr(battleUi, "cardHandMode") == NULL
           && strstr(battleUi, "TcgBattleUi_IsHandCardView") == NULL
           && strstr(battleUiHeader, "TcgBattleUi_OpenHandBackground") == NULL
           && strstr(battleUiHeader, "TcgBattleUi_IsHandCardView") == NULL
           && strstr(battleUiHeader, "TcgBattleUi_GetHandFocus") == NULL
           && strstr(battleUiHeader, "TcgBattleUi_OpenHandCard") == NULL,
              "the discarded TCG battle-UI hand overlay and its APIs are removed");
        Check(strstr(battleMain, "TcgBattleUi_IsHandBackgroundLayerActive") == NULL
           && strstr(battleMain, "TcgBattleUi_GetHandBackgroundVOFS") == NULL
           && strstr(battleMain, "SetGpuReg(REG_OFFSET_BG1VOFS, gBattle_BG1_Y);") != NULL,
              "battle VBlank no longer hooks the discarded hand background layer");
        Check(strstr(battleCtrl, "TcgBattleUi_OpenHandBackground") == NULL
           && strstr(battleCtrl, "Task_TcgHandCardView") == NULL
           && strstr(battleCtrl, "sTcgHandSendOutPending") == NULL
           && strstr(battleCtrl, "gBattlerControllerFuncs[battler] = Task_OpenTcgHandAfterFade;") != NULL
           && strstr(battleCtrl, "TcgPlayerFlow_BeginWatch(TCG_FLOW_WAIT_HAND, battler, TCG_FLOW_STAGE_FADE);") != NULL,
              "mid-battle HAND opens the party-menu hand view through the fade/reshow flow");
    }

    free(party);
    free(partyData);
    free(partyHeader);
    free(battleUi);
    free(battleUiHeader);
    free(cardView);
    free(cardTransition);
    free(cardViewHeader);
    free(battleMain);
    free(battleCtrl);
}

static void TestTcgPhase4BSummaryInHost(void)
{
    char *summary = ReadSourceFile("src/pokemon_summary_screen.c");
    char *tcgHeader = ReadSourceFile("include/tcg.h");
    char *tcgSrc = ReadSourceFile("src/tcg.c");
    char *tcgCards = ReadSourceFile("src/data/tcg_cards.h");
    char *gfxRules = ReadSourceFile("graphics_file_rules.mk");

    Check(summary != NULL && tcgHeader != NULL && tcgSrc != NULL,
          "Phase 4B summary-screen sources are readable by the host harness");

    if (tcgSrc != NULL)
    {
        Check(strstr(tcgSrc, "const u8 *TcgCard_GetMoveName(const struct TcgCardInfo *info, u8 slot)") != NULL
           && strstr(tcgSrc, "if (move == MOVE_NONE)\n        return NULL;\n    if (name != NULL && name[0] != EOS)\n        return name;\n    return GetMoveName(move);") != NULL
           && strstr(tcgSrc, "void TcgCard_BuildMemoText(const struct TcgCardInfo *info, u8 *dst, u32 maxWidthPx)") != NULL
           && strstr(tcgSrc, "static u32 TcgWrapMemoPiece(u8 *dst, const u8 *src, u32 maxWidthPx, u32 fontId)") != NULL
           && strstr(tcgSrc, "static u32 TcgWrapMemoVariant(u8 *dst, const u8 *ability, const u8 *moves, u32 maxWidthPx, u32 fontId, bool8 join)") != NULL
           && strstr(tcgSrc, "TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NORMAL, FALSE) <= 3") != NULL
           && strstr(tcgSrc, "TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NORMAL, TRUE) <= 3") != NULL
           && strstr(tcgSrc, "TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NARROW, FALSE) <= 3") != NULL
           && strstr(tcgSrc, "TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NARROW, TRUE) <= 3") != NULL
           && strstr(tcgSrc, "TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NORMAL, TRUE) <= 3") < strstr(tcgSrc, "TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NARROW, FALSE) <= 3")
           && strstr(tcgSrc, "StringCopy(dst, COMPOUND_STRING(\"{FONT_NARROW}\"));") != NULL
           && strstr(tcgHeader, "#define TCG_CARD_MEMO_WIDTH 104") != NULL,
              "shared TCG memo text word-wraps Ability/Moves lines to at most three lines with narrow fallback");
    }

    if (summary != NULL)
    {
        Check(strstr(summary, "#include \"item_icon.h\"") != NULL
           && strstr(summary, "#include \"tcg.h\"") != NULL
           && strstr(summary, "#include \"tcg_card_icons.h\"") != NULL,
              "summary screen includes TCG card and item-icon dependencies");
        Check(strstr(summary, "sMonSummaryScreen = AllocZeroed(sizeof(*sMonSummaryScreen));") != NULL
           && strstr(summary, "if (sMonSummaryScreen == NULL)\n        return;") != NULL
           && strstr(summary, "if (monIndex > maxMonIndex)\n            monIndex = maxMonIndex;") != NULL,
              "summary screen uses the heap buffer and clamps stale mon indexes");
        Check(strstr(summary, "static const struct TcgCardInfo *GetSummaryCardInfo(struct Pokemon *mon)") != NULL
           && strstr(summary, "if (!GameMode_IsTcg())\n        return NULL;\n    return GetTcgCardInfo(GetMonCardId(mon));") != NULL
           && strstr(summary, "static bool32 SummaryCardIsTrainer(const struct TcgCardInfo *info)") != NULL,
              "summary card helpers are gated by Tcg_IsModeEnabled so ordinary HnS mons cannot be card data");

        Check(strstr(summary, "CreateTempMonFromCardId(mon, cardId);\n            // While a duel is active, keep the deck viewer's Summary in sync") != NULL
           && strstr(summary, "TcgBattle_ApplyLiveCardState(cardId, mon);") != NULL
           && strstr(tcgSrc, "bool8 TcgBattle_ApplyLiveCardState(u16 cardId, struct Pokemon *mon)") != NULL
           && strstr(tcgSrc, "knockedOutPlayerCards[i] == cardId") != NULL,
              "TCG deck-box summary projects live field HP/status and the FNT state for KO'd cards");
        Check(strstr(tcgSrc, "TCG_TEXT_FAINTED") != NULL
           && strstr(tcgSrc, "TcgMessage_GetSlotName(side, slot, name);") != NULL,
              "TCG fallback faint narration uses the non-TCG fainted wording");
        Check(strstr(summary, "static void CopyMonToSummaryStruct(struct Pokemon *mon)") != NULL
           && strstr(summary, "if (GameMode_IsTcg())\n        {\n            struct TcgSaveData *tcg = TcgSave_Get();") != NULL
           && strstr(summary, "gTcgBattleState.pcStorageMode == TCG_PC_MODE_DEFAULT_DECKS") != NULL
           && strstr(summary, "GetDefaultDeckIndexForBox(boxId)") != NULL
           && strstr(summary, "u8 deckIdx = GetDefaultDeckIndexForBox(boxId);\n                    if (deckIdx < MAX_DEFAULT_DECKS && pos < DECK_SIZE\n                     && (tcg->unlockedDefaultDecksMask & (1u << deckIdx)))\n                        cardId = gDefaultDecks[deckIdx].cards[pos];") != NULL
           && strstr(summary, "gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS") != NULL
           && strstr(summary, "TcgCustomDeck_GetCard(&tcg->customDecks[boxId], pos)") != NULL
           && strstr(summary, "else if (gTcgBattleState.pcStorageMode == TCG_PC_MODE_QUICK_SWAP)\n                {\n                    if (boxId < TCG_QUICK_SWAP_SLOTS && pos < DECK_SIZE)\n                        cardId = TcgQuickSwap_GetSlotCard(boxId, pos);\n                }") != NULL
           && strstr(summary, "tcg->isCurrentDeckDefault") != NULL
           && strstr(summary, "CreateTempMonFromCardId(mon, cardId);") != NULL,
              "box summaries recover legacy deck cards from TcgSaveData using the active PC mode (including quick-swap slots)");
        Check(strstr(summary, "sum->species = SanitizeSpeciesId(GetMonData(mon, MON_DATA_SPECIES));") != NULL
           && strstr(summary, "sum->species2 = SanitizeSpeciesId(GetMonData(mon, MON_DATA_SPECIES_OR_EGG));") != NULL
           && strstr(summary, "if (GetSummaryCardInfo(mon) != NULL)\n        {\n            sum->sanity = 0;\n            sum->isEgg = FALSE;") != NULL,
              "card summaries sanitize species and clear bad-egg/egg flags");
        Check(strstr(summary, "static void FreeSummaryScreen(void)\n{\n    FreeAllWindowBuffers();\n    Free(sMonSummaryScreen);\n    sMonSummaryScreen = NULL;\n}") != NULL
           && strstr(summary, "if (cardInfo != NULL && cardInfo->maxHp > 0)\n    {\n        sum->atk = TcgChallenges_GetAttackDamage(cardInfo, 0);") != NULL
           && strstr(summary, "sum->def = TcgChallenges_GetAttackDamage(cardInfo, 1);") != NULL
           && strstr(summary, "sum->spdef = (TcgChallenges_GetCardWeaknessType(cardInfo) < NUM_ENERGY_TYPES) ? 20 : 0;") != NULL,
              "summary frees the heap buffer safely and maps card stats into the skills page");

        Check(strstr(summary, "static void ForceSummaryInfoPage(void)") != NULL
           && strstr(summary, "UpdateTcgSummaryPageLimit();\n        if (GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_IS_EGG)\n         || sMonSummaryScreen->currPageIndex > sMonSummaryScreen->maxPageIndex)\n            ForceSummaryInfoPage();") != NULL
           && strstr(summary, "else if (SummaryCardIsTrainer(cardInfo))\n        return;") == NULL
           && strstr(summary, "sMonSummaryScreen->maxPageIndex = SummaryCardIsTrainer(info) ? PSS_PAGE_SKILLS : PSS_PAGE_CONTEST_MOVES;") != NULL
           && strstr(summary, "if (GameMode_IsTcg())\n    {\n        s8 index = sMonSummaryScreen->curMonIndex + delta;") != NULL
           && strstr(summary, "while (index >= 0 && index <= sMonSummaryScreen->maxMonIndex") != NULL,
              "TCG Trainer cards keep Info/Skills tabs while Pokemon cards keep the Contest Moves tab and AdvanceMonIndex skips empty slots");
        Check(strstr(summary, "static void ClearSummaryInfoWindow(u8 windowId)") != NULL
           && strstr(summary, "DeactivateTextPrinterOnWindow(windowId);") != NULL
           && strstr(summary, "while (IsDma3ManagerBusyWithBgCopy())\n        ;") != NULL
           && strstr(summary, "ClearSummaryInfoWindow(abilWin);") != NULL
           && strstr(summary, "ClearSummaryInfoWindow(memoWin);") != NULL
           && strstr(summary, "ClearSummaryInfoWindow(AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_ABILITY));") != NULL
           && strstr(summary, "FillWindowPixelBuffer(PSS_LABEL_WINDOW_POKEMON_INFO_RENTAL, PIXEL_FILL(0));") != NULL
           && strstr(summary, "FillWindowPixelBuffer(PSS_LABEL_WINDOW_POKEMON_INFO_TYPE, PIXEL_FILL(0));") != NULL,
              "Info page clears real window buffers and tilemaps so old glyphs cannot survive card changes");
        Check(strstr(summary, "static const u8 sTcgEnergyNames[][12] = {") == NULL
           && strstr(summary, "static void PrintInfoPageText(void)") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_INFO_RENTAL, COMPOUND_STRING(\"TYPE/\"), 0, 1, 0, 0);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_INFO_TYPE, COMPOUND_STRING(\"WEAKNESS/\"), 0, 1, 0, 0);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_INFO_TYPE, COMPOUND_STRING(\" +20\"), weakLabelWidth + 32, 1, 0, 0);") != NULL
           && strstr(summary, "PrintTextOnWindow(abilWin, sText_TcgItemEffect, 0, 1, 0, 0);") != NULL
           && strstr(summary, "PrintTextOnWindow(abilWin, sText_TcgSupporterEffect, 0, 1, 0, 0);") != NULL
           && strstr(summary, "PrintTextOnWindow(abilWin, sText_TcgSameName, 0, 1, 0, 0);") != NULL
           && strstr(summary, "sText_TrainerItem") == NULL
           && strstr(summary, "sText_TrainerSupporter") == NULL
           && strstr(summary, "PrintTextOnWindow(abilWin, sText_TcgPokemonType, 0, 1, 0, 1);") == NULL
           && strstr(summary, "static const u8 sText_TcgItemEffect[] = _(\"Play during your turn\\nbefore attacking.\");") != NULL
           && strstr(summary, "static const u8 sText_TcgSupporterEffect[] = _(\"Limit 1 Supporter\\ncard per turn.\");") != NULL
           && strstr(summary, "static const u8 sText_TcgSameName[] = _(\"Up to 2 cards with\\nthe same name.\");") != NULL
           && strstr(summary, "PrintTcgCardMemo(memoWin, info);") != NULL
           && strstr(summary, "TcgCard_BuildMemoText(info, gStringVar2, TCG_CARD_MEMO_WIDTH);") != NULL
           && strstr(summary, "static const u8 sText_AbilityHeader[] = _(\"Ability\");") != NULL
           && strstr(summary, "sText_PkmnPowerHeader") == NULL
           && strstr(summary, "if (GetSummaryCardInfo(&sMonSummaryScreen->currentMon) != NULL)\n    {\n        PrintInfoPageText();\n        DestroyTask(taskId);\n        return;\n    }") != NULL,
              "TCG Info page puts two-line white CARD INFO text in both rows and moves the card kind above the sprite");
        Check(strstr(summary, "const struct TcgCardInfo *cardInfo = GetSummaryCardInfo(mon);\n    u16 dexNum = SpeciesToPokedexNum(summary->species);") != NULL
           && strstr(summary, "if (cardInfo != NULL)\n    {\n        const u8 *kindLabel = TcgCard_IsTrainerLike(cardInfo) ? sText_TcgTrainerLabel : sText_TcgPokemonType;") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_PORTRAIT_DEX_NUMBER, kindLabel, 0, 1, 0, 1);") != NULL
           && strstr(summary, "[PSS_LABEL_WINDOW_PORTRAIT_DEX_NUMBER] = {\n        .bg = 0,\n        .tilemapLeft = 1,\n        .tilemapTop = 2,\n        .width = 8,\n        .height = 2,\n        .paletteNum = 7,\n        .baseBlock = 387,") != NULL
           && strstr(summary, "[PSS_LABEL_WINDOW_PORTRAIT_NICKNAME] = {\n        .bg = 0,\n        .tilemapLeft = 1,\n        .tilemapTop = 12,\n        .width = 9,\n        .height = 2,\n        .paletteNum = 6,\n        .baseBlock = 403,") != NULL
           && strstr(summary, "[PSS_LABEL_WINDOW_PORTRAIT_SPECIES] = {\n        .bg = 0,\n        .tilemapLeft = 1,\n        .tilemapTop = 14,\n        .width = 9,\n        .height = 4,\n        .paletteNum = 6,\n        .baseBlock = 421,") != NULL
           && strstr(summary, "PutWindowTilemap(PSS_LABEL_WINDOW_PORTRAIT_DEX_NUMBER);") != NULL
           && strstr(summary, "if (cardInfo != NULL)\n    {\n        gStringVar1[0] = CHAR_EXTRA_SYMBOL;\n        gStringVar1[1] = CHAR_NO;\n        TcgFormatCardNumber(GetMonCardId(mon), gStringVar1 + 2);") != NULL
           && strstr(summary, "if (SummaryCardIsTrainer(cardInfo) || TcgCard_IsItemPokemon(cardInfo))\n    {\n        PrintTextOnWindowToFitPx(PSS_LABEL_WINDOW_PORTRAIT_SPECIES,") != NULL
           && strstr(summary, "if (GameMode_IsTcg() && GetSummaryCardInfo(mon) != NULL)\n        return; // TCG cards have no gender symbols") != NULL,
              "card portraits hide the dex number, show card number/stage labels and never print gender symbols");
        Check(strstr(summary, "static const u8 sText_TcgCardInfoTab[] = _(\"CARD INFO\");") != NULL
           && strstr(summary, "static const u8 sText_TcgCardStatsTab[] = _(\"CARD STATS\");") != NULL
           && strstr(summary, "sText_TcgMovesTab") == NULL
           && strstr(summary, "const u8 *infoTitle = (tcgInfo != NULL) ? sText_TcgCardInfoTab : gText_PkmnInfo;") != NULL
           && strstr(summary, "const u8 *skillsTitle = (tcgInfo != NULL) ? sText_TcgCardStatsTab : gText_PkmnSkills;") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_INFO_TITLE, infoTitle, 2, 1, 0, 1);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_SKILLS_TITLE, skillsTitle, 2, 1, 0, 1);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_BATTLE_MOVES_TITLE, gText_BattleMoves, 2, 1, 0, 1);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_CONTEST_MOVES_TITLE, gText_ContestMoves, 2, 1, 0, 1);") != NULL,
              "TCG summary tab titles say CARD INFO, CARD STATS and BATTLE MOVES while non-TCG keeps its labels and Contest Moves tab");
        Check(strstr(summary, "if (tcgInfo != NULL)\n    {\n        SetWindowAttribute(PSS_LABEL_WINDOW_MOVES_POWER_ACC, WINDOW_PALETTE_NUM,\n            TCG_ENERGY_ICON_PALETTE_SUMMARY);\n        statsXPos = 6 + GetStringCenterAlignXOffset(FONT_NORMAL, sText_TcgHpLabel, 42);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_SKILLS_STATS_LEFT, sText_TcgHpLabel, statsXPos, 1, 0, 1);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_SKILLS_STATS_LEFT, sText_TcgExpanLabel, statsXPos, 17, 0, 1);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_SKILLS_STATS_LEFT, sText_TcgRarityLabel, statsXPos, 33, 0, 1);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_MOVES_POWER_ACC, COMPOUND_STRING(\"COST\"), 0, 1, 0, 1);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_MOVES_POWER_ACC, COMPOUND_STRING(\"DAMAGE\"), 0, 17, 0, 1);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_MOVES_POWER_ACC, COMPOUND_STRING(\"DMG\")") == NULL,
              "card skills page uses white HP/EXPAN./RARITY labels and normal-font COST/DAMAGE labels");
        Check(strstr(summary, "StringAppend(gStringVar1, COMPOUND_STRING(\"/ \"));") != NULL
           && strstr(summary, "PSS_DATA_WINDOW_SKILLS_TCG_HEADER") == NULL
           && strstr(summary, "sText_TcgStatsHeader") == NULL
           && strstr(summary, "PrintTextOnWindow(windowId, labels[i], 6, y, 0, 1);") != NULL
           && strstr(summary, "skills[6 * 32 + 12 + c] = sCardDataHeaderTiles[c];") != NULL
           && strstr(summary, "skills[13 * 32 + 12 + c] = sRecordHeaderTiles[c];") != NULL
           && strstr(summary, "info[13 * 32 + 12 + c] = sCardMemoHeaderTiles[c];") != NULL,
              "HP shows the spaced 60/ 60 format, EXP labels align with vanilla and DATA/RECORD are baked image headers");
        Check(strstr(summary, "if (cardInfo != NULL)\n    {\n        text = gText_None;\n    }\n    else if (sMonSummaryScreen->summary.item == ITEM_ENIGMA_BERRY_E_READER") != NULL
           && strstr(summary, "if (cardInfo != NULL)\n    {\n        text = gText_None;\n    }\n    else if (sMonSummaryScreen->summary.ribbonCount == 0)") != NULL
           && strstr(summary, "sText_CardKind") == NULL,
              "card ITEM and RIBBON slots both display NONE while non-TCG keeps held item/ribbon values");
        Check(strstr(summary, "static void PrintTcgSkillsExp(const struct TcgCardInfo *info)") != NULL
           && strstr(summary, "values[0] = GetCardQuantityInBag(info->cardId);") != NULL
           && strstr(summary, "values[1] = TcgSave_GetCardUsedCount(info->cardId);") != NULL
           && strstr(summary, "values[2] = TcgSave_GetCardWonCount(info->cardId);") != NULL
           && strstr(summary, "sText_TcgBagOwnLabel, sText_TcgBattlesUsedLabel, sText_TcgBattlesWonLabel") != NULL
           && strstr(summary, "TcgWins_GetBonusHalfWins((u16)values[2])") != NULL
           && strstr(summary, "PSS_TEXT_COLOR_TCG_BLUE") != NULL
           && strstr(summary, "if (sMonSummaryScreen->currPageIndex == PSS_PAGE_SKILLS\n     && GetSummaryCardInfo(&sMonSummaryScreen->currentMon) == NULL)\n        DrawExperienceProgressBar") != NULL,
              "card EXP section prints owned/used/won rows and skips the XP bar in TCG");
        Check(strstr(summary, "static void FormatSummaryAttackCost") == NULL
           && strstr(summary, "static void PrintMoveNameAndPP(u8 moveIndex)") != NULL
           && strstr(summary, "if (cardInfo != NULL && sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES)") != NULL
           && strstr(summary, "if (moveIndex == 0 && TcgChallenges_GetCardPowerId(cardInfo) != 0)") != NULL
           && strstr(summary, "const struct TcgAttackCost *cost = NULL;") != NULL
           && strstr(summary, "retreatCost.energyCount[ENERGY_COLORLESS] = cardInfo->retreatCost;") != NULL
           && strstr(summary, "cost = TcgChallenges_GetAttackCost(cardInfo, atkSlot);") != NULL
           && strstr(summary, "damage = TcgChallenges_GetAttackDamage(cardInfo, atkSlot);") != NULL
           && strstr(summary, "PrintTcgMoveCost(costWindowId, cost, y);") != NULL
           && strstr(summary, "PrintTcgMoveDamage(damageWindowId, damage, y);") != NULL
           && strstr(summary, "PrintTcgMoveCost(costWindowId, NULL, y);") != NULL
           && strstr(summary, "PrintTcgMoveDamage(damageWindowId, 0, y);") != NULL
           && strstr(summary, "u8 costWindowId = AddWindowFromTemplateList(sPageMovesTemplate, PSS_DATA_WINDOW_MOVE_COST_TCG);") != NULL
           && strstr(summary, "u8 damageWindowId = AddWindowFromTemplateList(sPageMovesTemplate, PSS_DATA_WINDOW_MOVE_DAMAGE_TCG);") != NULL
           && strstr(summary, "PrintTextOnWindow(moveNameWindowId, gText_OneDash, 0, y, 0, 1);") != NULL
           && strstr(summary, "if (cardInfo != NULL && sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES\n     && moveIndex == 0 && TcgChallenges_GetCardPowerId(cardInfo) != 0)") != NULL
           && strstr(summary, "if (move == MOVE_RETREAT)\n                mName = sText_CardRetreat;") != NULL
           && strstr(summary, "const u8 *attackName = TcgChallenges_GetAttackName(cardInfo, atkSlot);") != NULL
           && strstr(summary, "u8 currentPp = (cardInfo != NULL) ? pp : summary->pp[moveIndex];") != NULL
           && strstr(summary, "if (summary->moves[i] == MOVE_NONE\n         || (cardInfo != NULL && i == 0 && TcgChallenges_GetCardPowerId(cardInfo) != 0))") != NULL
           && strstr(summary, "[PSS_DATA_WINDOW_MOVE_DAMAGE_TCG] = {\n        .bg = 0,\n        .tilemapLeft = 24,\n        .tilemapTop = 4,\n        .width = 6,\n        .height = 10,\n        .paletteNum = TCG_ENERGY_ICON_PALETTE_SUMMARY,\n        .baseBlock = 697,\n    },") != NULL
           && strstr(summary, "[PSS_DATA_WINDOW_MOVE_COST_TCG] = {\n        .bg = 0,\n        .tilemapLeft = 10,\n        .tilemapTop = 4,\n        .width = 5,\n        .height = 8,\n        .paletteNum = TCG_ENERGY_ICON_PALETTE_SUMMARY,\n        .baseBlock = 757,\n    },") != NULL
           && strstr(summary, "TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_SUMMARY);") != NULL
           && strstr(summary, "if (cardInfo == NULL && B_SHOW_CATEGORY_ICON == TRUE)\n                ShowCategoryIcon") != NULL
           && strstr(summary, "static void PrintTcgMoveCost(u8 windowId, const struct TcgAttackCost *cost, u8 y)") != NULL
           && strstr(summary, "static void PrintTcgAbilityIcon(u8 windowId, u8 y)") != NULL
           && strstr(summary, "TcgAbilityIcon_DrawToWindow(windowId, x, y + 2);") != NULL
           && strstr(summary, "PrintTcgAbilityIcon(costWindowId, y);") != NULL
           && strstr(summary, "#define PSS_TEXT_COLOR_TCG_ABILITY 13") != NULL
           && strstr(summary, "{0, 11, 4}, // PSS_TEXT_COLOR_TCG_ABILITY: pale cyan with normal dark shadow\n    {0, 8, 2} // PSS_TEXT_COLOR_TCG_BLUE: same blue as the EV page bonus color") != NULL
           && strstr(summary, "PrintTextOnWindowToFit(moveNameWindowId, pName, 0, y, 0, PSS_TEXT_COLOR_TCG_ABILITY);") != NULL
           && strstr(summary, "static const u8 sTcgSummaryCostTextColors[3] = {0, 1, 15};") != NULL
           && strstr(summary, "const int areaLeft = 4;") != NULL
           && strstr(summary, "const int areaWidth = 34;") != NULL
           && strstr(summary, "FillWindowPixelRect(windowId, PIXEL_FILL(0), 0, y - 1, WindowWidthPx(windowId), 16);") != NULL
           && strstr(summary, "TcgEnergyCost_BuildLayout(cost, FONT_SMALL, 32, &layout)") != NULL
           && strstr(summary, "TcgEnergyCost_DrawToWindow(windowId, &layout, x, y, sTcgSummaryCostTextColors);") != NULL
           && strstr(summary, "CopyWindowToVram(windowId, COPYWIN_GFX);") != NULL
           && strstr(summary, "static void PrintTcgMoveDamage(u8 windowId, u32 damage, u8 y)") != NULL
           && strstr(summary, "text = gText_TwoDashes;") != NULL
           && strstr(summary, "ConvertIntToDecimalStringN(gStringVar1, damage, STR_CONV_MODE_LEFT_ALIGN, 3);") != NULL
           && strstr(summary, "x = GetStringCenterAlignXOffset(FONT_NORMAL, text, windowWidth);") != NULL
           && strstr(summary, "AddTextPrinterParameterized4(windowId, FONT_NORMAL, x, y, 0, 0,\n                                 sTcgSummaryCostTextColors, 0, text);") != NULL
           && strstr(summary, "static void PrintCenteredTcgMoveCostValue(u8 windowId, const struct TcgAttackCost *cost, u8 y)") != NULL
           && strstr(summary, "!TcgEnergyCost_BuildLayout(cost, FONT_SMALL, whiteWidth, &layout)") != NULL
           && strstr(summary, "TcgEnergyCost_DrawToWindow(windowId, &layout, x, y, sTcgSummaryCostTextColors);") != NULL
           && strstr(summary, "PrintCenteredTcgMoveCostValue(PSS_LABEL_WINDOW_MOVES_POWER_ACC, cost, 1);") != NULL
           && strstr(summary, "static void ApplySummaryCostWindowPalette(const struct TcgCardInfo *tcgInfo)") != NULL
           && strstr(summary, "SetWindowAttribute(PSS_LABEL_WINDOW_MOVES_POWER_ACC, WINDOW_PALETTE_NUM,\n            TCG_ENERGY_ICON_PALETTE_SUMMARY);") != NULL
           && strstr(summary, "SetWindowAttribute(PSS_LABEL_WINDOW_MOVES_POWER_ACC, WINDOW_PALETTE_NUM, 6);") != NULL
           && strstr(summary, "ApplySummaryCostWindowPalette(cardInfo);") != NULL
           && strstr(summary, "ApplySummaryCostWindowPalette(NULL);") != NULL
           && strstr(summary, "if (cardInfo == NULL && B_SHOW_CATEGORY_ICON == TRUE)\n                ShowCategoryIcon(GetBattleMoveCategory(move));") != NULL
           && strstr(summary, "PrintCenteredTcgMoveStatValue(PSS_LABEL_WINDOW_MOVES_POWER_ACC, gText_TwoDashes, 17);") != NULL
           && strstr(summary, "PrintCenteredTcgMoveStatValue(PSS_LABEL_WINDOW_MOVES_POWER_ACC, gStringVar1, 17);") != NULL,
              "battle move rows show energy costs on the left and damage on the right (--- when absent), while the bottom-left COST value renders energy icons and DAMAGE stays text");
        Check(strstr(summary, "static void TcgPatchSummaryTilemaps(void)") != NULL
           && strstr(summary, "if (slidingWindow == &sPowerAccSlidingWindow\n     && isOpeningToTheLeft\n     && visibleColumns == 0\n     && GameMode_IsTcg())") != NULL
           && strstr(summary, "alloced[base + 6] = alloced[base + 7];") != NULL
           && strstr(summary, "alloced[base + 7] = alloced[base + 8];") != NULL
           && strstr(summary, "0x00F0, 0x00F1, 0x00F2, 0x00F3, 0x00F4, 0x00F5, 0x00F6") != NULL
           && strstr(summary, "info[8 * 32 + 12 + c] = sCardInfoHeaderTiles[c];") != NULL
           && strstr(summary, "info[8 * 32 + c] = 0x0088;") != NULL
           && strstr(summary, "info[9 * 32 + c] = info[14 * 32 + c];") != NULL
           && strstr(summary, "info[10 * 32 + c] = info[15 * 32 + c];") != NULL
           && strstr(summary, "static const u8 sText_TcgTrainerLabel[] = _(\"TRAINER\");") != NULL
           && strstr(summary, "0x00F7, 0x00F8, 0x00F9, 0x00FA, 0x00FB, 0x00FC, 0x00FD, 0x00FE, 0x00FF") != NULL
           && strstr(summary, "0x20A0, 0x20A1, 0x20A2, 0x20A3, 0x20A4, 0x20A5, 0x20A6") != NULL
           && strstr(summary, "0x20A7, 0x20A8, 0x20C9, 0x20DA, 0x20E9") != NULL
           && strstr(summary, "skills[6 * 32 + c] = 0x208D;") != NULL
           && strstr(summary, "skills[19 * 32 + c] = bottomRow[c - 10];") != NULL
           && strstr(summary, "if (GameMode_IsTcg())\n            TcgPatchSummaryTilemaps();") != NULL
           && strstr(summary, "static const u8 sText_CardStageBasic[] = _(\"Basic {PKMN}\");") != NULL
           && strstr(summary, "static const u8 sText_CardStage1[] = _(\"Stage 1 {PKMN}\");") != NULL
           && strstr(summary, "static const u8 sText_CardStage2[] = _(\"Stage 2 {PKMN}\");") != NULL
           && strstr(summary, "Basic Pokémon") == NULL
           && strstr(summary, "sText_TcgPokemonType[] = _(\"Pokémon\")") == NULL
           && strstr(summary, "sText_TcgTypeTrainer") == NULL
           && strstr(summary, "sText_TcgNone") == NULL
           && strstr(summary, "static const u8 sText_TcgPokemonType[] = _(\"POKéMON\");") != NULL
           && strstr(summary, "case 'S': return sText_TcgExpansionSkyFlying;") != NULL
           && strstr(summary, "static const u8 sText_TcgExpansionSkyFlying[] = _(\"Sky Flying {PKMN}\");") != NULL
           && strstr(summary, "for (c = 19; c <= 29; c++)\n        skills[6 * 32 + c] = skills[13 * 32 + c];") != NULL
           && strstr(summary, "switch (info->rarity)") != NULL
           && strstr(summary, "case TCG_RARITY_UNCOMMON: return sText_TcgRarityUncommonShort;") != NULL
           && strstr(summary, "battleMoves[16 * 32 + 6] = 0x346D;") != NULL
           && strstr(summary, "battleMoves[16 * 32 + 7] = 0x3027;") != NULL
           && strstr(summary, "StringAppend(gStringVar1, sText_Dash);") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_POKEMON_INFO_TYPE, sText_Dash, weakLabelWidth, 1, 0, 0);") != NULL
           && strstr(summary, "if (sMonSummaryScreen->maxPageIndex < sMonSummaryScreen->minPageIndex)") != NULL,
              "TCG summary patches CARD INFO/STATS headers, matches EXP header width, uses explicit rarity and WEAKNESS/-");
        Check(strstr(summary, "static u8 TcgEnergyTypeBadgePaletteNum(u8 energyType)") != NULL
           && strstr(summary, "static void SetTcgEnergyTypeSpritePosAndPal(u8 energyType, u8 x, u8 y, u8 spriteArrayId)") != NULL
           && strstr(summary, "static enum Type TcgEnergyToBattleType") == NULL
           && strstr(summary, "const struct TcgCardInfo *cardInfo = GetSummaryCardInfo(&sMonSummaryScreen->currentMon);\n\n    if (summary->isEgg)") != NULL
           && strstr(summary, "SetTcgEnergyTypeSpritePosAndPal(TcgChallenges_GetCardEnergyType(cardInfo), typeX, 32, SPRITE_ARR_ID_TYPE);") != NULL
           && strstr(summary, "SetTcgEnergyTypeSpritePosAndPal(TcgChallenges_GetCardWeaknessType(cardInfo), weakX, 48, SPRITE_ARR_ID_TYPE + 1);") != NULL
           && strstr(summary, "if (cardInfo != NULL)\n    {\n        for (i = 0; i < MAX_MON_MOVES; i++)\n            SetSpriteInvisibility(i + SPRITE_ARR_ID_TYPE, TRUE);\n        return;\n    }") != NULL
           && strstr(summary, "LoadTcgTypeBadgePalettes();") != NULL
           && strstr(summary, "StartSpriteAnim(sprite, TYPE_ICON_FRAME_TCG_BASE + energyType);") != NULL,
               "TCG summary card type and weakness badges use dedicated TCG energy frames/palettes while non-TCG uses vanilla type frames");
        Check(strstr(summary, "static const union AnimCmd sSpriteAnim_TypeTrainer[]") != NULL
           && strstr(summary, "ANIMCMD_FRAME(TYPE_ICON_FRAME_TRAINER * 8, 0, FALSE, FALSE),") != NULL
           && strstr(summary, "sSpriteAnimTable_MoveTypes[TYPE_ICON_FRAME_COUNT]") != NULL
           && strstr(summary, "[TYPE_ICON_FRAME_TRAINER] = sSpriteAnim_TypeTrainer,") != NULL
           && strstr(summary, ".size = TYPE_ICON_FRAME_COUNT * 0x100,") != NULL
           && strstr(summary, "static void SetTrainerTypeSpritePosAndPal(u8 x, u8 y, u8 spriteArrayId)") != NULL
           && strstr(summary, "StartSpriteAnim(sprite, TYPE_ICON_FRAME_TRAINER);") != NULL
           && strstr(summary, "sprite->oam.paletteNum = TCG_TYPE_BADGE_OBJ_SLOT_0 + 2;") != NULL
           && strstr(summary, "SetTrainerTypeSpritePosAndPal(typeX, 32, SPRITE_ARR_ID_TYPE);") != NULL,
               "Trainer cards draw a dedicated TCG-plane trainer badge frame instead of TYPE/TRAINER text");
        Check(strstr(summary, "if (GameMode_IsTcg())\n    {\n        const struct TcgCardInfo *cardInfo = GetSummaryCardInfo(&sMonSummaryScreen->currentMon);\n\n        if (SummaryCardIsTrainer(cardInfo) || TcgCard_IsItemPokemon(cardInfo))\n            return FALSE;\n    }") != NULL,
              "Trainer cards hide the A Pokédex prompt and cannot open the Pokédex screen");
        Check(strstr(summary, "if (GetSummaryCardInfo(mon) != NULL)\n    {\n        sMonSummaryScreen->spriteIds[SPRITE_ARR_ID_BALL] = SPRITE_NONE;\n        return;\n    }") != NULL
           && strstr(summary, "if (sMonSummaryScreen->spriteIds[SPRITE_ARR_ID_BALL] != SPRITE_NONE)") != NULL
           && strstr(summary, "PrintTextOnWindow(PSS_LABEL_WINDOW_PORTRAIT_SPECIES, gStringVar1, (cardInfo != NULL) ? 4 : 24, 17, 0, 1);") != NULL
           && strstr(summary, "if (GetSummaryCardInfo(&sMonSummaryScreen->currentMon) != NULL)\n    {\n        if (*spriteId != SPRITE_NONE)\n            SetSpriteInvisibility(SPRITE_ARR_ID_FRIENDSHIP, TRUE);\n        return;\n    }") != NULL
           && strstr(summary, "if (GetSummaryCardInfo(mon) != NULL)\n    {\n        sMonSummaryScreen->markingsSprite = NULL;\n        return;\n    }") != NULL
           && strstr(summary, "if (sMonSummaryScreen->markingsSprite != NULL)\n    {\n        DestroySprite(sMonSummaryScreen->markingsSprite);\n        sMonSummaryScreen->markingsSprite = NULL;\n    }") != NULL,
              "TCG summaries hide the Poké Ball, friendship heart and Trainer card markings icons and align No B52 with the deck panel");
        Check(strstr(summary, "u8 *dest = NULL;\n\n            if (gMonSpritesGfxPtr != NULL)\n                dest = gMonSpritesGfxPtr->spritesGfx[B_POSITION_OPPONENT_LEFT];\n            else\n                dest = MonSpritesGfxManager_GetSpritePtr(MON_SPR_GFX_MANAGER_A, B_POSITION_OPPONENT_LEFT);") != NULL
           && strstr(summary, "if (dest != NULL)\n                HandleLoadSpecialPokePicIsEgg(TRUE, dest, summary->species, summary->pid, summary->isEgg);") != NULL
           && strstr(summary, "if (TcgCard_IsTrainerLike(GetSummaryCardInfo(&sMonSummaryScreen->currentMon)))\n        return;") != NULL
           && strstr(summary, "#define TAG_SUMMARY_TRAINER_ICON 0xD75A") != NULL
           && strstr(summary, "u8 iconSpriteId = AddItemIconSprite(TAG_SUMMARY_TRAINER_ICON, TAG_SUMMARY_TRAINER_ICON, itemId);") != NULL
           && strstr(summary, "if (GetSummaryCardInfo(&sMonSummaryScreen->currentMon) != NULL)\n        return FALSE;") != NULL,
              "card portraits use safe sprite buffers, skip cries for Trainer cards, draw item icons and disable rename");
        Check(strstr(summary, "if (newWindowId == WINDOW_NONE)\n            return WINDOW_NONE;") != NULL
           && strstr(summary, "if (windowId >= WINDOWS_MAX)\n        return;") != NULL
           && strstr(summary, "u32 createdId = CreateSpriteUnchecked(&sMoveSelectorSpriteTemplate,") != NULL,
              "summary move/details windows and selector sprites fail closed instead of writing out of bounds");
    }

    if (summary != NULL)
    {
        Check(strstr(summary, "u32 memoMaxWidth = (memoWin < WINDOWS_MAX) ? WindowWidthPx(memoWin) : 0;\n                const u8 *description = TcgCard_GetDescriptionText(info, descBuf, sizeof(descBuf),\n                    FONT_NORMAL, memoMaxWidth);") != NULL
           && strstr(summary, "TcgFormatCardText(desc, descBuf, sizeof(descBuf),\n                        FONT_NORMAL, WindowWidthPx(windowId) - 6);") != NULL,
              "Trainer summary memo and move descriptions format Pokémon for their window widths");
    }

    if (tcgCards != NULL && gfxRules != NULL)
    {
        Check(strstr(gfxRules, "$(TYPESGFXDIR)/move_types.4bpp: $(types:%=$(TYPESGFXDIR)/%.4bpp) $(contest_types:%=$(TYPESGFXDIR)/contest_%.4bpp) $(TYPESGFXDIR)/trainer.4bpp $(tcg_types:%=$(TYPESGFXDIR)/%.4bpp)") != NULL
           && strstr(gfxRules, "types := none normal fight flying poison ground rock bug ghost steel mystery fire water grass electric psychic ice dragon dark fairy stellar") != NULL
           && strstr(gfxRules, "tcg_types := tcg_grass tcg_fire tcg_water tcg_lightn tcg_psychic tcg_fightn tcg_darkns tcg_metal tcg_colrls") != NULL
           && strstr(gfxRules, "move_types_6.gbapal") != NULL
           && strstr(tcgCards, ".cardType = CARD_TYPE_TRAINER_ITEM,\n        .rarity = TCG_RARITY_") != NULL
           && strstr(tcgCards, ".cardType = CARD_TYPE_TRAINER_SUPPORTER,\n        .rarity = TCG_RARITY_") != NULL
           && strstr(tcgCards, ".cardType = CARD_TYPE_TRAINER_ITEM,\n        .energyType") == NULL
           && strstr(tcgCards, ".cardType = CARD_TYPE_TRAINER_SUPPORTER,\n        .energyType") == NULL,
               "Trainer Item/Supporter cards store explicit rarity data while TCG-only badges are appended after the untouched vanilla type frames");
    }

    free(summary);
    free(tcgHeader);
    free(tcgSrc);
    free(tcgCards);
    free(gfxRules);
}

static bool DefaultDeckWallpapersAreThematic(const char *decks)
{
    static const u8 sExpected[MAX_DEFAULT_DECKS] = {
        0, 0, 5, 5, 8, 9, 10, 12, 14, 14, 4, 15, 7, 3, 11, 12,
        2, 7, 1, 10, 14, 13, 6, 6, 5, 4, 7, 7, 4, 11, 11, 11,
    };
    const char *p;
    const char *end;
    const char *prefix = ".wallpaper = ";
    u32 seenMask = 0;
    u32 count = 0;

    if (decks == NULL)
        return FALSE;
    p = strstr(decks, "const struct TcgDefaultDeck gDefaultDecks[MAX_DEFAULT_DECKS]");
    if (p == NULL)
        return FALSE;
    end = strstr(p, "const u16 gDefaultDeckCount");
    if (end == NULL)
        return FALSE;
    while ((p = strstr(p, prefix)) != NULL && p < end)
    {
        u32 wallpaper = (u32)strtoul(p + strlen(prefix), NULL, 10);

        if (count >= MAX_DEFAULT_DECKS
         || wallpaper >= TCG_STANDARD_WALLPAPER_COUNT
         || wallpaper != sExpected[count])
            return FALSE;
        seenMask |= 1u << wallpaper;
        count++;
        p++;
    }
    return count == MAX_DEFAULT_DECKS && seenMask == ((1u << TCG_STANDARD_WALLPAPER_COUNT) - 1u);
}

static void TestTcgPhase4BStorageDeckPcInHost(void)
{
    char *storage = ReadSourceFile("src/pokemon_storage_system.c");
    char *storageHeader = ReadSourceFile("include/pokemon_storage_system.h");
    char *startMenu = ReadSourceFile("src/start_menu.c");
    char *tcgHeader = ReadSourceFile("include/tcg.h");
    char *tcgSrc = ReadSourceFile("src/tcg.c");
    char *tcgSave = ReadSourceFile("src/tcg_save.c");
    char *decks = ReadSourceFile("src/data/tcg_decks.h");
    char *generator = ReadSourceFile("tools/generate_tcg_data.py");
    char *globalH = ReadSourceFile("include/global.h");
    char *markingsSrc = ReadSourceFile("src/mon_markings.c");
    char *markingsHeader = ReadSourceFile("include/mon_markings.h");

    Check(storage != NULL && storageHeader != NULL && startMenu != NULL && tcgHeader != NULL
       && tcgSrc != NULL && tcgSave != NULL && decks != NULL && generator != NULL
       && globalH != NULL && markingsSrc != NULL && markingsHeader != NULL,
          "Phase 4B deck PC sources are readable by the host harness");

    if (storageHeader != NULL)
    {
        Check(strstr(storageHeader, "void ShowDeckStorageSystem(MainCallback exitCallback);") != NULL,
              "storage header exports the real MainCallback deck PC entry");
    }

    if (storage != NULL)
    {
        Check(strstr(storage, "#include \"tcg.h\"") != NULL
           && strstr(storage, "#include \"tcg_card_icons.h\"") != NULL
           && strstr(storage, "static u8 GetStorageColumns(void)\n{\n    return GameMode_IsTcg() ? TCG_DECK_COLUMNS : IN_BOX_COLUMNS;\n}") != NULL
           && strstr(storage, "static u8 GetStorageRows(void)\n{\n    return GameMode_IsTcg() ? TCG_DECK_ROWS : IN_BOX_ROWS;\n}") != NULL
           && strstr(storage, "static u8 GetStorageSlotCount(void)\n{\n    return GameMode_IsTcg() ? DECK_SIZE : IN_BOX_COUNT;\n}") != NULL,
              "storage adapts a 5x4/20-slot deck grid inside the unchanged 6x5/30-slot storage layout");
        Check(strstr(storage, "static u8 GetPcMainMenuOptionCount(void)\n{\n    return GameMode_IsTcg() ? 4 : OPTIONS_COUNT;\n}") != NULL
           && strstr(storage, "static bool8 IsPcMainMenuExit(u8 option)") != NULL
           && strstr(storage, "static const u8 sPcMenuTextDefaultDecks[] = _(\"DEFAULT DECKS\");") != NULL
           && strstr(storage, "static const u8 sPcMenuTextCustomDecks[] = _(\"CUSTOM DECKS\");") != NULL
           && strstr(storage, "static const u8 sPcMenuTextQuickSwap[] = _(\"QUICK SWAP\");") != NULL
           && strstr(storage, "static const u8 sPcMenuTextCurrentDeck[]") == NULL
           && strstr(storage, "CURRENT DECK") == NULL
           && strstr(storage, "case OPTION_WITHDRAW:   return sPcMenuTextDefaultDecks;") != NULL
           && strstr(storage, "case OPTION_DEPOSIT:    return sPcMenuTextCustomDecks;") != NULL
           && strstr(storage, "case OPTION_MOVE_MONS:  return sPcMenuTextQuickSwap;") != NULL
           && strstr(storage, "static const u8 sPcMenuDescCustomDecks[] = _(\"Build and edit your own\\n20-card custom decks.\");") != NULL
           && strstr(storage, "case OPTION_WITHDRAW:   return COMPOUND_STRING") == NULL,
              "TCG mode replaces the PC main menu with DEFAULT/CUSTOM/QUICK SWAP options and removes CURRENT DECK");
        Check(strstr(storage, "if (GameMode_IsTcg())\n            {\n                SyncTcgPokedexFlags();\n                if (task->tInput == OPTION_WITHDRAW)") != NULL
           && strstr(storage, "gTcgBattleState.pcStorageMode = TCG_PC_MODE_DEFAULT_DECKS;\n                    SyncDefaultDecksToBoxes();\n                    SetCurrentBox(gTcgBattleState.pcDefaultBox);\n                    EnterPokeStorage(OPTION_SELECT_MON);") != NULL
           && strstr(storage, "gTcgBattleState.pcStorageMode = TCG_PC_MODE_CUSTOM_DECKS;\n                    SyncCustomDecksToBoxes();\n                    SetCurrentBox(gTcgBattleState.pcCustomBox);\n                    EnterPokeStorage(OPTION_MOVE_MONS);") != NULL
           && strstr(storage, "gTcgBattleState.pcStorageMode = TCG_PC_MODE_QUICK_SWAP;\n                    SyncQuickSwapDecksToBoxes();\n                    curSlot = TcgQuickSwap_FindCurrentSlot();\n                    SetCurrentBox((curSlot < TCG_QUICK_SWAP_SLOTS) ? curSlot : 0);\n                    EnterPokeStorage(OPTION_SELECT_MON);") != NULL
           && strstr(storage, "else if (gTcgBattleState.pcStorageMode == TCG_PC_MODE_QUICK_SWAP)\n        {\n            sPreviousBoxOption = OPTION_MOVE_MONS;\n        }") != NULL,
              "default/custom/quick-swap deck modes sync the right boxes and keep TCG entry behind the mode gate");
        Check(strstr(tcgHeader, "TCG_PC_MODE_QUICK_SWAP,") != NULL
           && strstr(tcgHeader, "TCG_PC_MODE_CURRENT_DECK") == NULL
           && strstr(globalH, "#define TCG_QUICK_SWAP_SLOTS        4") != NULL
           && strstr(globalH, "u16 quickSwapDecks[TCG_QUICK_SWAP_SLOTS];") != NULL,
              "quick-swap mode replaces the old current-deck PC mode in the save/state model");
        Check(strstr(storage, "void ShowDeckStorageSystem(MainCallback exitCallback)\n{\n    if (!GameMode_IsTcg())\n    {\n        if (exitCallback != NULL)\n            SetMainCallback2(exitCallback);\n        return;\n    }\n    gTcgBattleState.pcStorageMode = TCG_PC_MODE_VIEW_ONLY;\n    SyncTcgPokedexFlags();\n    SetCurrentBox(0);\n    SyncCurrentDeckToBox0();\n    sPokeStorageExitCallback = exitCallback;\n    sPokeStorageSkipPcEffects = TRUE;\n    EnterPokeStorage(OPTION_SELECT_MON);\n}") != NULL
           && strstr(storage, "static MainCallback sPokeStorageExitCallback = NULL;") != NULL
           && strstr(storage, "static bool8 sPokeStorageSkipPcEffects;") != NULL
           && strstr(storage, "if (sPokeStorageExitCallback != NULL)\n        {\n            MainCallback cb = sPokeStorageExitCallback;\n            sPokeStorageExitCallback = NULL;\n            sMovingItemId = ITEM_NONE;\n            FreePokeStorageData();\n            SetMainCallback2(cb);\n            break;\n        }") != NULL,
              "ShowDeckStorageSystem opens the current deck read-only without PC effects and exits to the supplied callback");
        Check(strstr(storage, "case STATE_ENTER_PC:\n        if (!gPaletteFade.active)\n        {\n            sPokeStorageSkipPcEffects = FALSE;") != NULL
           && strstr(storage, "sAutoActionOn = FALSE;\n    ClearSavedCursorPos();\n    CreateCursorSprites();\n    sStorage->cursorFlipTimer = 0;") != NULL
           && strstr(storage, "case 0:\n        if (sPokeStorageSkipPcEffects)\n        {\n            BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);\n        }\n        else\n        {\n            PlaySE(SE_PC_LOGIN);\n            ComputerScreenOpenEffect(20, 0, 1);\n        }") != NULL
           && strstr(storage, "case 1:\n        if (sPokeStorageSkipPcEffects)\n        {\n            if (!UpdatePaletteFade())\n                SetPokeStorageTask(Task_PokeStorageMain);\n        }\n        else if (!IsComputerScreenOpenEffectActive())") != NULL,
              "start-menu/battle deck views fade in like the bag without the PC login sound/effect while PC entries keep them");
        Check(strstr(storage, "static bool8 TcgDeckPcExitPromptsEnabled(void)\n{\n    if (!GameMode_IsTcg())\n        return TRUE;\n    return gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS;\n}") != NULL
           && CountSubstring(storage, "else if (!TcgDeckPcExitPromptsEnabled())\n        {\n            sStorage->state = 3;\n        }") == 2
           && strstr(storage, "case 3:\n        if (sPokeStorageSkipPcEffects)\n        {\n            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);\n        }\n        else\n        {\n            PlaySE(SE_PC_OFF);\n            ComputerScreenCloseEffect(20, 0, 1);\n        }") != NULL
           && strstr(storage, "case 3:\n        if (sPokeStorageSkipPcEffects)\n        {\n            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);\n        }\n        else\n        {\n            PlaySE(SE_PC_OFF);\n            ComputerScreenCloseEffect(20, 0, 0);\n        }") != NULL
           && CountSubstring(storage, "if (UpdatePaletteFade())\n                break;") == 2,
              "non-custom TCG decks close directly and start-menu/battle views fade out like the bag with no PC power-off effect while PC exits keep them");
        Check(strstr(storage, "if (sStorage->taskId >= NUM_TASKS || gTasks[sStorage->taskId].func != Task_InitPokeStorage)") != NULL
           && CountSubstring(storage, "if (taskId >= NUM_TASKS || gTasks[taskId].func != Task_PCMainMenu)") >= 2
           && strstr(storage, "if (taskId >= NUM_TASKS || gTasks[taskId].func != Task_InitBox)\n        return;") != NULL,
              "PC menu, storage entry/reopen and box init validate task creation failures");
        Check(strstr(storage, "static const u8 *GetDeckDisplayName(u8 boxId)") != NULL
           && strstr(storage, "if (GameMode_IsTcg() && tcg != NULL && tcg->magic == TCG_SAVE_MAGIC)") != NULL
           && strstr(storage, "boxName = GetDefaultDeckDisplayName(deckIdx);\n        numInBox = GetDefaultDeckCardCount(deckIdx);") != NULL
           && strstr(storage, "fontId = GetFontIdToFit(boxName, FONT_NORMAL, 0, CHOOSE_BOX_MENU_TEXT_WIDTH);") != NULL
           && strstr(storage, "struct Sprite *curBoxTitleSprites[4];") != NULL
           && strstr(storage, "struct Sprite *nextBoxTitleSprites[4];") != NULL
           && CountSubstring(storage, "struct SpriteSheet spriteSheet = {sStorage->boxTitleTiles, 0x400, GFXTAG_BOX_TITLE};") == 2
           && CountSubstring(storage, "DrawTextWindowAndBufferTilesWithFont(sStorage->boxTitleText, sStorage->boxTitleTiles, 0, 0, 4, titleFont);") == 2
           && CountSubstring(storage, "GetFontIdToFit(displayName, FONT_NORMAL, 0, titleWidth)") == 2
           && CountSubstring(storage, "// Title is split across four sprites\n    for (i = 0; i < 4; i++)") == 2
           && strstr(storage, "static const union AnimCmd sAnim_BoxTitle_Right3[] =\n{\n    ANIMCMD_FRAME(24, 5),\n    ANIMCMD_END\n};") != NULL
           && strstr(storage, "static u32 GetBoxTitleMaxWidth(void)\n{\n    return GameMode_IsTcg() ? 120 : 96;\n}") != NULL
           && strstr(storage, "u32 fontId = GetFontIdToFit(string, FONT_NORMAL, 0, GetBoxTitleMaxWidth());") != NULL
           && strstr(storage, "return DISPLAY_WIDTH - 64 - GetStringWidth(fontId, string, 0) / 2;") != NULL
           && CountSubstring(storage, "const u8 *displayName = GetDeckDisplayName(boxId);") >= 2
           && strstr(storage, "sStorage->curBoxTitleSprites[3] = sStorage->nextBoxTitleSprites[3];") != NULL,
              "box titles show full default deck names via a four-sprite 120px TCG title (96px vanilla)");
        Check(strstr(storage, "#define CHOOSE_BOX_MENU_TEXT_WIDTH 64") != NULL
           && strstr(storage, "static u32 GetDeckNameGlyphLength(const u8 *str)\n{\n    if (*str == CHAR_EXTRA_SYMBOL || *str == CHAR_KEYPAD_ICON\n     || *str == CHAR_DYNAMIC || *str == PLACEHOLDER_BEGIN)\n        return 2;\n    return 1;\n}") != NULL
           && strstr(storage, "static void CopyDeckNameRange(u8 *dst, const u8 *src, u32 start, u32 end)") != NULL
           && strstr(storage, "static bool8 SplitChooseBoxMenuName(const u8 *name, u8 *line1, u8 *line2)\n{\n    u32 i;\n    u32 total = StringLength(name);") != NULL
           && strstr(storage, "if (GameMode_IsTcg()\n     && GetStringWidth(FONT_NORMAL, boxName, 0) > CHOOSE_BOX_MENU_TEXT_WIDTH\n     && SplitChooseBoxMenuName(boxName, boxNameLine1, boxNameLine2))\n    {\n        template.height = 5;\n        twoLines = TRUE;\n    }") != NULL
           && strstr(storage, "AddTextPrinterParameterized3(windowId, FONT_SMALL, center, 0, sChooseBoxMenu_TextColors, TEXT_SKIP_DRAW, boxNameLine1);") != NULL
           && strstr(storage, "AddTextPrinterParameterized3(windowId, FONT_SMALL, center, 13, sChooseBoxMenu_TextColors, TEXT_SKIP_DRAW, boxNameLine2);") != NULL
           && strstr(storage, "fontId = twoLines ? FONT_SMALL : FONT_NORMAL;\n    center = GetStringCenterAlignXOffset(fontId, numBoxMonsText, CHOOSE_BOX_MENU_TEXT_WIDTH);\n    AddTextPrinterParameterized3(windowId, fontId, center, twoLines ? 25 : 17, sChooseBoxMenu_TextColors, TEXT_SKIP_DRAW, numBoxMonsText);") != NULL
           && strstr(storage, "u8 *dst = (u8 *)OBJ_VRAM0 + 0x100 + (GetSpriteTileStartByTag(sChooseBoxMenu->tileTag) * 32);") != NULL
           && strstr(storage, "CpuCopy32((void *)winTileData, dst, 0x500);") != NULL
           && strstr(storage, "for (tile = 0; tile < 8; tile++)") != NULL
           && strstr(storage, "CpuCopy32((void *)(sChooseBoxMenuCenter_Gfx + 0x500 + tile * 32 + 20),") != NULL
           && strstr(storage, "dst + 0x400 + tile * 32 + 20, 12);") != NULL
           && strstr(storage, "fontId = GetFontIdToFit(boxName, FONT_NORMAL, 0, CHOOSE_BOX_MENU_TEXT_WIDTH);\n        center = GetStringCenterAlignXOffset(fontId, boxName, CHOOSE_BOX_MENU_TEXT_WIDTH);\n        AddTextPrinterParameterized3(windowId, fontId, center, 1, sChooseBoxMenu_TextColors, TEXT_SKIP_DRAW, boxName);") != NULL
           && strstr(storage, "CpuCopy32((void *)winTileData, dst, 0x400);\n            // Restore the unchanged bottom strip so a previous two-line name\n            // and count cannot leave remnants below a short one-line name.\n            CpuCopy32((void *)(sChooseBoxMenuCenter_Gfx + 0x500), dst + 0x400, 0x100);") != NULL,
              "JUMP popup wraps long TCG deck names into two lines with the count inside the five-tile window, restores the bottom border, and clears the extra strip when returning to a single-line name");
        Check(strstr(storage, "static EWRAM_DATA u8 sDeckDisplayNameBuf[40];") != NULL
           && strstr(storage, "static const u8 *GetDefaultDeckDisplayName(u8 deckIdx)") != NULL
           && strstr(storage, "static const u8 sLockedDeckName[] = _(\"LOCKED\");") != NULL
           && strstr(storage, "    ptr = ConvertIntToDecimalStringN(sDeckDisplayNameBuf,\n        deckIdx + 1, STR_CONV_MODE_LEFT_ALIGN, 2);") != NULL
           && strstr(storage, "*ptr++ = CHAR_SLASH;\n    *ptr++ = CHAR_SPACE;") != NULL
           && strstr(storage, "locked = (tcg == NULL || tcg->magic != TCG_SAVE_MAGIC\n           || !(tcg->unlockedDefaultDecksMask & (1u << deckIdx)));") != NULL
           && strstr(storage, "baseName = locked ? sLockedDeckName : gDefaultDecks[deckIdx].name;") != NULL,
              "default deck PC titles use canonical deck numbers 1/..32/ and show LOCKED for locked boards");
        Check(strstr(tcgSrc, "STATIC_ASSERT(TCG_DEFAULT_DECK_PAGE_SIZE == TOTAL_BOXES_COUNT, DefaultDeckPageMatchesBoxes);") != NULL
           && strstr(tcgSrc, "u8 GetDefaultDeckIndexForBox(u8 boxId)\n{\n    return TcgDefaultDeckIndexForPageBox(gTcgBattleState.pcDefaultPage, boxId);\n}") != NULL
           && strstr(tcgSrc, "else if (mask & (1u << deckIdx))\n            PopulateBoxWithDefaultDeck(boxId, &gDefaultDecks[deckIdx]);\n        else\n            PopulateBoxWithDeckData(boxId, NULL, NULL, gDefaultDecks[deckIdx].wallpaper);") != NULL
           && strstr(tcgSrc, "gPokemonStoragePtr->boxWallpapers[boxId] = wallpaper;\n        for (u32 i = 0; i < IN_BOX_COUNT; i++)\n            ZeroBoxMonData(&gPokemonStoragePtr->boxes[boxId][i]);") != NULL,
              "default decks map canonically by page and locked decks keep their own wallpaper");
        Check(TcgDefaultDeckIndexForPageBox(0, 0) == 0
           && TcgDefaultDeckIndexForPageBox(0, 2) == 2
           && TcgDefaultDeckIndexForPageBox(0, 4) == 4
           && TcgDefaultDeckIndexForPageBox(0, 13) == 13
           && TcgDefaultDeckIndexForPageBox(1, 0) == 14
           && TcgDefaultDeckIndexForPageBox(1, 13) == 27
           && TcgDefaultDeckIndexForPageBox(2, 3) == 31
           && TcgDefaultDeckIndexForPageBox(2, 4) == 0xFF
           && TcgDefaultDeckIndexForPageBox(3, 0) == 0xFF,
              "32 default decks keep canonical slots across the 14-box pages (starters at 1/3/5 and tail at 29..32)");
        {
            bool seen[MAX_DEFAULT_DECKS] = {0};
            bool mappingOk = TRUE;
            u32 mapped = 0;

            for (u8 page = 0; page < TCG_DEFAULT_DECK_PAGE_COUNT; page++)
            {
                for (u8 boxId = 0; boxId < TCG_DEFAULT_DECK_PAGE_SIZE; boxId++)
                {
                    u8 index = TcgDefaultDeckIndexForPageBox(page, boxId);
                    u32 expected = (u32)page * TCG_DEFAULT_DECK_PAGE_SIZE + boxId;

                    if (expected < MAX_DEFAULT_DECKS)
                    {
                        if (index != expected || seen[index])
                            mappingOk = FALSE;
                        else
                        {
                            seen[index] = TRUE;
                            mapped++;
                        }
                    }
                    else if (index != 0xFF)
                    {
                        mappingOk = FALSE;
                    }
                }
            }
            Check(mappingOk && mapped == MAX_DEFAULT_DECKS,
                  "paging exposes every one of the 32 default decks exactly once with no compacted renumbering");
        }
        Check(strstr(storage, "static u8 GetChooseBoxMenuBoxCount(void)\n{\n    if (GameMode_IsTcg())\n    {\n        if (sStorage->copyDeckTargetMode)\n            return MAX_CUSTOM_DECKS;\n        if (gTcgBattleState.pcStorageMode == TCG_PC_MODE_DEFAULT_DECKS)\n            return MAX_DEFAULT_DECKS;\n        if (gTcgBattleState.pcStorageMode == TCG_PC_MODE_QUICK_SWAP)\n            return TCG_QUICK_SWAP_SLOTS;\n    }\n    return TOTAL_BOXES_COUNT;\n}") != NULL
           && strstr(storage, "static void SetUpDefaultDeckScroll(s8 direction)") != NULL
           && strstr(storage, "SetUpDefaultDeckScroll(1);") != NULL
           && strstr(storage, "SetUpDefaultDeckScroll(-1);") != NULL
           && strstr(storage, "gTcgBattleState.pcDefaultPage = newPage;\n        SyncDefaultDecksToBoxes();") != NULL
           && strstr(storage, "if (++sChooseBoxMenu->curBox >= count)") != NULL
           && strstr(storage, "if (GameMode_IsTcg() && gTcgBattleState.pcStorageMode == TCG_PC_MODE_DEFAULT_DECKS)\n            CreateChooseBoxMenuSprites(GetDefaultDeckIndexForBox(StorageGetCurrentBox()));") != NULL
           && strstr(storage, "u8 newPage = selected / TOTAL_BOXES_COUNT;\n\n                        if (newPage != gTcgBattleState.pcDefaultPage)\n                        {\n                            gTcgBattleState.pcDefaultPage = newPage;\n                            SyncDefaultDecksToBoxes();\n                        }\n                        sStorage->newCurrBoxId = selected % TOTAL_BOXES_COUNT;") != NULL
           && strstr(storage, "else if (GameMode_IsTcg() && gTcgBattleState.pcStorageMode == TCG_PC_MODE_QUICK_SWAP)\n                {\n                    if (selected == StorageGetCurrentBox())") != NULL
           && strstr(storage, "static void SetUpQuickSwapScroll(s8 direction)") != NULL
           && strstr(storage, "SetUpQuickSwapScroll(1);") != NULL
           && strstr(storage, "SetUpQuickSwapScroll(-1);") != NULL
           && strstr(tcgHeader, "u8 pcDefaultPage;") != NULL
           && strstr(tcgHeader, "static inline u8 TcgDefaultDeckIndexForPageBox") != NULL,
              "default-deck PC scrolls/Jump cycles all 32 default decks and quick-swap cycles its 4 slots");
        Check(strstr(storage, "if (deckIdx < MAX_DEFAULT_DECKS && TcgQuickSwap_CanUseDeck(TRUE, deckIdx))") != NULL
           && strstr(tcgSrc, "if (!(save->unlockedDefaultDecksMask & (1u << deckIndex)))\n            return FALSE;\n        return CanBuildDefaultDeck(deckIndex) && ValidateDefaultDeck(&gDefaultDecks[deckIndex]);") != NULL
           && strstr(storage, "u8 deckIdx = GetDefaultDeckIndexForBox(boxId);\n        if (deckIdx < MAX_DEFAULT_DECKS\n         && (tcg->unlockedDefaultDecksMask & (1u << deckIdx)))\n            cardId = gDefaultDecks[deckIdx].cards[pos];") != NULL,
              "locked canonical default deck slots stay empty and cannot be quick-swapped or projected as current");
        Check(strstr(tcgHeader, "#define TCG_STANDARD_WALLPAPER_COUNT 16") != NULL
           && strstr(tcgHeader, "#define TCG_BOX_DEFAULT_WALLPAPER_COUNT 4") != NULL
           && strstr(storage, "SetBoxWallpaper(boxId, boxId % (MAX_DEFAULT_WALLPAPER + 1));") != NULL
           && strstr(tcgSave, "save->customDecks[i].wallpaper = i % TCG_BOX_DEFAULT_WALLPAPER_COUNT;") != NULL,
              "non-TCG boxes keep their vanilla 4-wallpaper cycle and custom decks mirror it");
        Check(DefaultDeckWallpapersAreThematic(decks),
              "default deck wallpapers match each deck's theme and cover all 16 standard wallpapers");
        Check(strstr(generator, "default_deck_wallpapers = [") != NULL
           && strstr(generator, "'wallpaper': default_deck_wallpapers[idx],") != NULL
           && strstr(generator, "'wallpaper': len(thematic_decks) % 16,") != NULL
           && CountSubstring(generator, "'wallpaper': len(thematic_decks) % 16,") >= 3,
              "TCG deck generator keeps the thematic default wallpapers and standard thematic range");
        Check(strstr(storage, "static const union AnimCmd sAnim_BoxTitle_Right2[] =") != NULL
           && strstr(storage, "sAnim_BoxTitle_Right2") != NULL
           && strstr(storage, "static bool8 TcgGetQuickSwapDeckFromBox(u8 boxId, bool8 *isDefault, u8 *deckIndex)") != NULL
           && strstr(storage, "static void Task_ShowQuickSwapMenu(u8 taskId)") != NULL
           && strstr(storage, "static bool8 TcgEditedCurrentDeckIsValid(void)") != NULL
           && strstr(tcgSrc, "u16 TcgQuickSwap_EncodeDeck(bool8 isDefault, u8 deckIndex)") != NULL
           && strstr(tcgSrc, "bool8 TcgQuickSwap_AssignDeckRef(u8 slot, u16 ref)") != NULL
           && strstr(tcgSrc, "bool8 TcgQuickSwap_SetCurrentSlot(u8 slot)") != NULL
           && strstr(tcgSrc, "void SyncQuickSwapDecksToBoxes(void)") != NULL
           && strstr(tcgSrc, "TcgSave_Get()->quickSwapDecks[0] = TcgQuickSwap_EncodeDeck(TRUE, deckIndex);") != NULL,
              "quick-swap encoding lives in TcgSaveData and the starter deck seeds the circle slot");
        Check(strstr(storage, "if (GameMode_IsTcg() && gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS)\n            SaveBoxesToCustomDecks();") != NULL
           && strstr(storage, "if (GameMode_IsTcg() && gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS)\n        SaveBoxesToCustomDecks();") != NULL
           && strstr(storage, "if (GameMode_IsTcg() && gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS)\n    {\n        sStorage->releaseStatusResolved = TRUE;\n        sStorage->canReleaseMon = TRUE;\n        return;\n    }") != NULL,
              "custom deck moves/releases persist to TcgSaveData and can always release cards");
        Check(strstr(storage, "static bool8 TcgDeckPcExitIsAllowed(void)\n{\n    if (GameMode_IsTcg() && gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS)\n    {\n        SaveBoxesToCustomDecks();\n        return TcgEditedCurrentDeckIsValid();\n    }\n    return TRUE;\n}") != NULL
           && strstr(storage, "for (slot = 0; slot < TCG_QUICK_SWAP_SLOTS; slot++)\n    {\n        bool8 isDefault;\n        u8 deckIdx;\n\n        if (TcgQuickSwap_GetSlotInfo(slot, &isDefault, &deckIdx)\n         && !isDefault && deckIdx < MAX_CUSTOM_DECKS\n         && !ValidateCustomDeck(&tcg->customDecks[deckIdx]))\n            return FALSE;\n    }") != NULL
           && CountSubstring(storage, "if (!TcgDeckPcExitIsAllowed())\n            {\n                PlaySE(SE_FAILURE);\n                ClearBottomWindow();\n                PrintMessage(MSG_DECK_INVALID);\n                sStorage->state = 5;\n                break;\n            }") >= 2
           && CountSubstring(storage, "ComputerScreenCloseEffect(") == 2
           && strstr(storage, "case 5:\n        if (JOY_NEW(A_BUTTON | B_BUTTON))\n        {\n            ClearBottomWindow();\n            SetPokeStorageTask(Task_PokeStorageMain);\n        }\n        break;") != NULL,
              "closing via A/B validates edited custom decks (current or in quick swap) before closing; default decks skip exit validation");
        Check(strstr(storage, "static bool8 TryAddCardToCustomDeckBox") == NULL
           && strstr(storage, "if (GameMode_IsTcg())\n    {\n        if (itemId == ITEM_NONE || gTcgBattleState.pcStorageMode != TCG_PC_MODE_CUSTOM_DECKS)\n        {\n            gSpecialVar_Result = FALSE;\n            return;\n        }\n        if (TryAddCardToCustomDeckBox(StorageGetCurrentBox(), itemId))") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n                {\n                    if (gSpecialVar_Result == TRUE)\n                    {\n                        PrintMessage(MSG_CARD_ADDED);\n                    }\n                    else\n                    {\n                        u8 failure = TCG_ADD_CARD_INVALID;\n                        Tcg_GetCustomDeckAddCapacity(StorageGetCurrentBox(), gSpecialVar_ItemId, &failure);\n                        PrintMessage(failure == TCG_ADD_CARD_ALREADY_ADDED\n                            ? MSG_CARD_ALREADY_ADDED : MSG_CARD_LIMIT);\n                    }\n                }") != NULL
           && strstr(storage, "static void HandleTcgAddCards(void)\n{\n    if (gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS)\n    {\n        if (CountMonsInBox(StorageGetCurrentBox()) >= TCG_DECK_SIZE)\n        {\n            PlaySE(SE_FAILURE);\n            PrintMessage(MSG_DECK_FULL);\n            sStorage->state = MSTATE_WAIT_MSG;\n        }\n        else\n        {\n            PlaySE(SE_SELECT);\n            gTcgBattleState.pcCustomBox = StorageGetCurrentBox();\n            SaveBoxesToCustomDecks();\n            gSpecialVar_ItemId = ITEM_NONE;\n            gSpecialVar_Result = FALSE;\n            SetPokeStorageTask(Task_GiveItemFromBag);\n        }\n    }\n    else\n    {\n        PlaySE(SE_FAILURE);\n        PrintMessage((gTcgBattleState.pcStorageMode == TCG_PC_MODE_DEFAULT_DECKS)\n            ? MSG_CANT_ADD_DEFAULT_DECK : MSG_CANT_ADD_THIS_DECK);\n        sStorage->state = MSTATE_WAIT_MSG;\n    }\n}") != NULL
           && strstr(storage, "case INPUT_ADD_CARDS:\n            HandleTcgAddCards();\n            break;") != NULL
           && strstr(storage, "gSpecialVar_ItemId = ITEM_NONE;\n            gSpecialVar_Result = FALSE;\n            SetPokeStorageTask(Task_GiveItemFromBag);") != NULL,
              "top-left ADD CARDS opens the PC bag only in custom decks and reports Added/Limit messages using TCG save counts");
        Check(strstr(storage, "[MSG_CANT_ADD_DEFAULT_DECK] = {COMPOUND_STRING(\"Can't add to DEFAULT DECK.\"), MSG_VAR_NONE},") != NULL
           && strstr(storage, "[MSG_CANT_ADD_THIS_DECK]   = {COMPOUND_STRING(\"Can't add to this DECK.\"),    MSG_VAR_NONE},") != NULL
           && strstr(storage, "MSG_CANT_ADD_CURRENT_DECK") == NULL
           && strstr(storage, "if (GameMode_IsTcg())\n                return (cursorPosition == 0) ? INPUT_ADD_CARDS : INPUT_CLOSE_BOX;") != NULL
           && strstr(storage, "static bool8 TcgPcCanAddCards(void)\n{\n    return GameMode_IsTcg() && gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS;\n}") != NULL
           && strstr(storage, "LoadPalette(TcgPcCanAddCards() ? gStorageSystemPartyMenu_Pal : sTcgAddCardsGray_Pal,\n            BG_PLTT_ID(1), PLTT_SIZE_4BPP);") != NULL
           && strstr(storage, "TilemapUtil_SetMap(TILEMAPID_PARTY_MENU, 1, sTcgAddCardsButton_Tilemap, 9, 2);") != NULL
           && strstr(storage, "static const u16 sTcgAddCardsButton_Tilemap[] = INCBIN_U16(\"graphics/pokemon_storage/add_cards_button.bin\");") != NULL
           && strstr(storage, "static const u16 sTcgAddCardsGray_Pal[]      = INCBIN_U16(\"graphics/pokemon_storage/add_cards_gray.gbapal\");") != NULL,
              "top-left button is active/colored in custom decks and gray with a context message in other deck views");
        Check(strstr(storage, "static void InitCursorOnReopen(void)\n{\n    CreateCursorSprites();\n    sStorage->cursorFlipTimer = 0;\n    if (sStorage->cursorSprite != NULL)\n        sStorage->cursorSprite->vFlip = (sCursorArea == CURSOR_AREA_BUTTONS);") != NULL
           && strstr(storage, "sAutoActionOn = FALSE;\n    ClearSavedCursorPos();\n    CreateCursorSprites();\n    sStorage->cursorFlipTimer = 0;") != NULL,
              "reopening storage restores the hand cursor vertical flip state from the active cursor area");
        Check(strstr(storage, "[MSG_EXIT_DECK]            = {COMPOUND_STRING(\"Exit from the DECK?\"),        MSG_VAR_NONE},") != NULL
           && strstr(storage, "[MSG_CONTINUE_DECK]        = {COMPOUND_STRING(\"Continue DECK operations?\"),  MSG_VAR_NONE},") != NULL
           && strstr(storage, "[MSG_JUMP_TO_WHICH_DECK]   = {COMPOUND_STRING(\"Jump to which DECK?\"),        MSG_VAR_NONE},") != NULL
           && strstr(storage, "else if (!TcgDeckPcExitPromptsEnabled())\n        {\n            sStorage->state = 3;\n        }\n        else\n        {\n            PlaySE(SE_SELECT);\n            PrintMessage(GameMode_IsTcg() ? MSG_EXIT_DECK : MSG_EXIT_BOX);") != NULL
           && strstr(storage, "else if (!TcgDeckPcExitPromptsEnabled())\n        {\n            sStorage->state = 3;\n        }\n        else\n        {\n            PlaySE(SE_SELECT);\n            PrintMessage(GameMode_IsTcg() ? MSG_CONTINUE_DECK : MSG_CONTINUE_BOX);") != NULL
           && strstr(storage, "PrintMessage(GameMode_IsTcg() ? MSG_JUMP_TO_WHICH_DECK : MSG_JUMP_TO_WHICH_BOX);") != NULL
           && strstr(storage, "static const u16 sTcgCloseDeckButton_Tilemap[] = INCBIN_U16(\"graphics/pokemon_storage/close_deck_button.bin\");") != NULL
           && strstr(storage, "TilemapUtil_SetMap(TILEMAPID_CLOSE_BUTTON, 1, sTcgCloseDeckButton_Tilemap, 9, 4);") != NULL,
              "DECK close/continue prompts remain only for custom decks while jump/button art still say DECK");
        Check(strstr(storage, "static const u16 sTcgCardData_Tilemap[]      = INCBIN_U16(\"graphics/pokemon_storage/card_data.bin\");") != NULL
           && strstr(storage, "TilemapUtil_SetMap(TILEMAPID_PKMN_DATA, 1,\n        GameMode_IsTcg() ? sTcgCardData_Tilemap : sPkmnData_Tilemap, 8, 4);") != NULL
           && strstr(storage, "StringAppend(numBoxMonsText, GameMode_IsTcg() ? sText_OutOf20 : sText_OutOf30);") != NULL,
              "TCG storage swaps PKMN DATA for CARD DATA and shows /20 deck counts");
        {
            char *cardData = ReadSourceFile("graphics/pokemon_storage/card_data.bin");
            char *pkmnData = ReadSourceFile("graphics/pokemon_storage/pkmn_data.bin");
            char *closeDeck = ReadSourceFile("graphics/pokemon_storage/close_deck_button.bin");
            char *addCards = ReadSourceFile("graphics/pokemon_storage/add_cards_button.bin");
            bool tilesFit = cardData != NULL && pkmnData != NULL && closeDeck != NULL && addCards != NULL;

            if (tilesFit)
            {
                for (int i = 0; i < 32; i++)
                {
                    u16 c = (u8)cardData[i * 2] | ((u16)(u8)cardData[i * 2 + 1] << 8);
                    u16 p = (u8)pkmnData[i * 2] | ((u16)(u8)pkmnData[i * 2 + 1] << 8);
                    if ((c & 0x3FF) > 0x1BF)
                        tilesFit = FALSE;
                    if (((i >= 4 && i <= 7) || (i >= 12 && i <= 15)) && c != p)
                        tilesFit = FALSE;
                }
                for (int i = 0; i < 36; i++)
                {
                    u16 e = (u8)closeDeck[i * 2] | ((u16)(u8)closeDeck[i * 2 + 1] << 8);
                    if ((e & 0x3FF) > 0x1BF)
                        tilesFit = FALSE;
                }
                for (int i = 0; i < 18; i++)
                {
                    u16 e = (u8)addCards[i * 2] | ((u16)(u8)addCards[i * 2 + 1] << 8);
                    if ((e & 0x3FF) > 0x1BF)
                        tilesFit = FALSE;
                }
            }
            Check(tilesFit,
                  "TCG storage art stays below the BG1 window tile region and CARD DATA keeps the original DATA half alignment");
            free(cardData);
            free(pkmnData);
            free(closeDeck);
            free(addCards);
        }
        Check(strstr(storage, "case MENU_QUICK_SWAP:\n            PlaySE(SE_SELECT);\n            ClearBottomWindow();\n            SetPokeStorageTask(Task_ShowQuickSwapMenu);") != NULL
           && strstr(storage, "MENU_ADD_CARDS") == NULL
           && strstr(storage, "SetMenuText(MENU_QUICK_SWAP);\n            SetMenuText(MENU_JUMP);\n            SetMenuText(MENU_WALLPAPER);\n            SetMenuText(MENU_NAME);\n            SetMenuText(MENU_CANCEL);") != NULL
           && strstr(storage, "SetMenuText(MENU_QUICK_SWAP);\n            SetMenuText(MENU_COPY);\n            SetMenuText(MENU_JUMP);\n            SetMenuText(MENU_CANCEL);") != NULL
           && strstr(storage, "[MENU_QUICK_SWAP]  = COMPOUND_STRING(\"QUICK SWAP\"),") != NULL
           && strstr(storage, "[MENU_COPY]        = COMPOUND_STRING(\"COPY\"),") != NULL
           && strstr(storage, "SET CURRENT") == NULL,
              "default/custom deck title menus replace SET CURRENT with QUICK SWAP (and COPY under it for default decks) and open the quick-swap icon menu");
        Check(strstr(storage, "case MENU_COPY:\n            PlaySE(SE_SELECT);\n            ClearBottomWindow();\n            SetPokeStorageTask(Task_CopyDeck);") != NULL
           && strstr(storage, "static void Task_CopyDeck(u8 taskId)\n{\n    switch (sStorage->state)\n    {\n    case 0:\n        {\n            struct TcgSaveData *tcg = TcgSave_Get();\n            u8 sourceDeckIdx = GetDefaultDeckIndexForBox(StorageGetCurrentBox());") != NULL
           && strstr(storage, "PrintMessage(MSG_COPY_TO_WHICH_DECK);\n            LoadChooseBoxMenuGfx(&sStorage->chooseBoxMenu, GFXTAG_CHOOSE_BOX_MENU, PALTAG_MISC_1, 3, FALSE);\n            sStorage->copyDeckTargetMode = TRUE;\n            CreateChooseBoxMenuSprites(0);") != NULL
           && strstr(storage, "if (GetCustomDeckCardCount(selected) != 0)\n                {\n                    PlaySE(SE_FAILURE);\n                    PrintMessage(MSG_COPY_DECK_NOT_EMPTY);\n                    sStorage->state = 4;\n                }\n                else\n                {\n                    PrintMessage(MSG_COPY_DECK_CONFIRM);\n                    ShowYesNoWindow(0);\n                    sStorage->state = 2;\n                }") != NULL
           && strstr(storage, "if (TcgCopyDefaultDeckToCustomDeck(sourceDeckIdx, sStorage->copyDeckTarget))\n                {\n                    PlaySE(SE_SELECT);\n                    PrintMessage(MSG_DECK_COPIED);\n                }") != NULL
           && strstr(storage, "static const u8 *GetCustomDeckDisplayName(u8 deckIdx)") != NULL
           && strstr(storage, "static u8 GetCustomDeckCardCount(u8 deckIdx)") != NULL
           && strstr(storage, "if (GameMode_IsTcg() && sStorage->copyDeckTargetMode)\n    {\n        u8 deckIdx = sChooseBoxMenu->curBox;\n\n        boxName = GetCustomDeckDisplayName(deckIdx);\n        numInBox = GetCustomDeckCardCount(deckIdx);\n    }") != NULL
           && strstr(storage, "case MSG_VAR_CUSTOM_DECK_NAME:\n        DynamicPlaceholderTextUtil_SetPlaceholderPtr(0, GetCustomDeckDisplayName(sStorage->copyDeckTarget));\n        break;") != NULL,
              "COPY opens a custom-deck chooser from default decks, confirms empty targets, rejects non-empty targets, and shows the copied deck name dynamically");
        Check(strstr(storage, "[MSG_COPY_TO_WHICH_DECK]   = {COMPOUND_STRING(\"Copy to which DECK?\"),        MSG_VAR_NONE},") != NULL
           && strstr(storage, "[MSG_COPY_DECK_CONFIRM]    = {COMPOUND_STRING(\"Copy to {DYNAMIC 0}?\"),       MSG_VAR_CUSTOM_DECK_NAME},") != NULL
           && strstr(storage, "[MSG_COPY_DECK_NOT_EMPTY]  = {COMPOUND_STRING(\"Can't copy to decks that\\naren't empty!\"), MSG_VAR_NONE},") != NULL
           && strstr(storage, "[MSG_DECK_COPIED]          = {COMPOUND_STRING(\"DECK copied successfully!\"),  MSG_VAR_NONE},") != NULL
           && strstr(storage, "if (tcg == NULL || tcg->magic != TCG_SAVE_MAGIC\n             || sourceDeckIdx >= MAX_DEFAULT_DECKS\n             || !(tcg->unlockedDefaultDecksMask & (1u << sourceDeckIdx)))\n            {\n                AnimateBoxScrollArrows(TRUE);\n                PlaySE(SE_FAILURE);\n                PrintMessage(MSG_DECK_LOCKED);\n                sStorage->state = 4;\n                break;\n            }") != NULL
           && strstr(tcgSrc, "u8 TcgCustomDeck_GetCardCount(const struct TcgCustomDeck *deck)") != NULL
           && strstr(tcgSrc, "bool8 TcgCopyDefaultDeckToCustomDeck(u8 defaultIndex, u8 customIndex)") != NULL
           && strstr(tcgSrc, "if (!(save->unlockedDefaultDecksMask & (1u << defaultIndex)))\n        return FALSE;\n    target = &save->customDecks[customIndex];\n    if (TcgCustomDeck_GetCardCount(target) != 0)\n        return FALSE;") != NULL
           && strstr(tcgSrc, "source = &gDefaultDecks[defaultIndex];\n    // Custom deck names are capped at 8 characters, so keep the target slot's\n    // name and copy the deck's cards and theme into it.\n    target->wallpaper = source->wallpaper;\n    for (u32 i = 0; i < DECK_SIZE; i++)\n        TcgCustomDeck_SetCard(target, i, source->cards[i]);") != NULL
           && strstr(tcgSrc, "StringCopyN(target->name, source->name") == NULL
           && strstr(tcgHeader, "u8 TcgCustomDeck_GetCardCount(const struct TcgCustomDeck *deck);") != NULL
           && strstr(tcgHeader, "bool8 TcgCopyDefaultDeckToCustomDeck(u8 defaultIndex, u8 customIndex);") != NULL,
              "COPY rejects locked default sources, only fills empty custom decks, and copies cards/theme into SaveBlock3 TCG data while keeping the 8-char target deck name");
        Check(strstr(storage, "[MSG_QUICK_SWAP_CHOOSE]    = {COMPOUND_STRING(\"Choose a QUICK SWAP\\nicon for this deck.\"), MSG_VAR_NONE},") != NULL
           && strstr(storage, "[MSG_QUICK_SWAP_OCCUPIED]  = {COMPOUND_STRING(\"That QUICK SWAP slot is\\nalready occupied!\"), MSG_VAR_NONE},") != NULL
           && strstr(storage, "[MSG_DECK_SET_CURRENT]     = {COMPOUND_STRING(\"QUICK SWAP slot\\nupdated!\"),  MSG_VAR_NONE},") != NULL
           && strstr(storage, "Set as current deck!") == NULL
           && strstr(storage, "OpenTcgQuickSwapMenu(sStorage->markMenu.quickSwapStates, PALTAG_QUICK_SWAP_RED, FALSE, 0xb0, 0x20);") != NULL
           && strstr(storage, "TcgQuickSwap_AssignDeckRef(slot, sStorage->quickSwapTargetRef)") != NULL
           && strstr(storage, "else if (ref == sStorage->quickSwapTargetRef)\n            sStorage->markMenu.quickSwapStates[slot] = QUICK_SWAP_SLOT_CURRENT;\n        else\n            sStorage->markMenu.quickSwapStates[slot] = QUICK_SWAP_SLOT_OCCUPIED;") != NULL
           && strstr(storage, "TcgQuickSwap_IsSlotCurrent(slot)") == NULL
           && CountSubstring(storage, "SetQuickSwapMenuStates();") == 2
           && strstr(storage, "case QUICK_SWAP_INPUT_OCCUPIED:\n" ) == NULL
           && strstr(storage, "else if (input == QUICK_SWAP_INPUT_OCCUPIED)\n            {\n                PlaySE(SE_FAILURE);\n                PrintMessage(MSG_QUICK_SWAP_OCCUPIED);\n            }") != NULL
           && strstr(storage, "if (TcgQuickSwap_AssignDeckRef(slot, sStorage->quickSwapTargetRef))\n                {\n                    SetQuickSwapMenuStates();\n                    PlaySE(SE_SELECT);\n                    PrintMessage(MSG_DECK_SET_CURRENT);\n                }") != NULL
           && strstr(storage, "HandleTcgQuickSwapMenuInput(&slot, FALSE)") != NULL
           && strstr(markingsSrc, "static const u16 sQuickSwapRed_Pal[16]") != NULL
           && strstr(markingsSrc, "[7] = RGB(31, 8, 8),") != NULL
           && strstr(markingsSrc, "static const u16 sQuickSwapGreen_Pal[16]") != NULL
           && strstr(markingsSrc, "[2] = RGB(4, 31, 4),") != NULL
           && strstr(markingsSrc, "[7] = RGB(8, 31, 8),") != NULL
           && strstr(markingsSrc, "palettes[paletteCount].data = sMenu->quickSwapUseGreenPalette ? sQuickSwapGreen_Pal : sQuickSwapRed_Pal;") != NULL
           && strstr(markingsSrc, "RGB(16, 2, 2)") == NULL
           && strstr(markingsSrc, "void OpenTcgQuickSwapMenu(const u8 *states, u16 altPaletteTag, bool8 useGreenPalette, s16 x, s16 y)") != NULL
           && strstr(markingsSrc, "u8 HandleTcgQuickSwapMenuInput(u8 *selectedSlot, bool8 chooserMode)") != NULL
           && strstr(markingsHeader, "u8 HandleTcgQuickSwapMenuInput(u8 *selectedSlot, bool8 chooserMode);") != NULL
           && strstr(markingsHeader, "QUICK_SWAP_INPUT_EMPTY,") != NULL
           && strstr(markingsHeader, "QUICK_SWAP_INPUT_SELECTED,") != NULL
           && strstr(markingsHeader, "void CompactMonMarkingsMenuWindow(void);") != NULL
           && strstr(markingsSrc, "void CompactMonMarkingsMenuWindow(void)\n{\n    u8 *tiles = sMenu->windowSpriteTiles;") != NULL
           && strstr(markingsSrc, "memcpy(tiles + 9 * 0x100, tiles + 13 * 0x100, 0x100);\n    memset(tiles + 10 * 0x100, 0, 6 * 0x100);") != NULL
           && strstr(storage, "BufferMonMarkingsMenuTiles();\n            if (GameMode_IsTcg())\n                CompactMonMarkingsMenuWindow();") != NULL
           && strstr(markingsSrc, "if (state == QUICK_SWAP_SLOT_OCCUPIED && sMenu->quickSwapAltPaletteLoaded)\n                sprite->oam.paletteNum = sMenu->quickSwapAltPaletteSlot;") != NULL
           && strstr(markingsSrc, "if (chooserMode)\n        {\n            if (state == QUICK_SWAP_SLOT_AVAILABLE)\n                return QUICK_SWAP_INPUT_EMPTY;\n            sMenu->quickSwapSelected = sMenu->cursorPos;\n            if (selectedSlot != NULL)\n                *selectedSlot = sMenu->cursorPos;\n            return QUICK_SWAP_INPUT_SELECTED;\n        }") != NULL
           && strstr(markingsSrc, "// Create OK/Cancel text sprite (quick-swap menus use the four icons only)\n    sMenu->textSprite = NULL;\n    if (!sMenu->quickSwapMode)") != NULL,
              "deck-view quick-swap menu shows gray available slots, black for the viewed deck's assigned slot, and red for slots occupied by other decks; chooser mode rejects empty slots and the compact window has four options only");
        Check(strstr(storage, "static const u8 sQuickSwapSlotGlyphs[TCG_QUICK_SWAP_SLOTS] =\n{\n    0xE4, // {EMOJI_CIRCLE}\n    0xE6, // {EMOJI_SQUARE}\n    0x16, // {TRIANGLE} (upward)\n    0xE7, // {EMOJI_HEART}\n};") != NULL
           && strstr(storage, "0xE5, // {EMOJI_TRIANGLE}") == NULL
           && strstr(storage, "else if (isDefault)\n    {\n        if (deckIdx >= MAX_DEFAULT_DECKS)\n            deckIdx = 0;\n        StringCopy(ptr, gDefaultDecks[deckIdx].name);\n    }") != NULL,
              "quick-swap titles use the upward triangle glyph and omit the 1/ default-deck prefix");
        Check(strstr(storage, "if (GameMode_IsTcg())\n    {\n        if (gMain.inBattle || gTcgBattleState.pcStorageMode == TCG_PC_MODE_VIEW_ONLY)\n        {\n            if (species == SPECIES_NONE)\n                return FALSE;\n            SetMenuText(MENU_SUMMARY);\n            if (!gMain.inBattle\n             && gTcgBattleState.pcStorageMode == TCG_PC_MODE_VIEW_ONLY\n             && TcgCursorCardCanBeFollower())\n                SetMenuText(MENU_PKMN_FOLLOWER);\n            SetMenuText(MENU_CANCEL);\n            return TRUE;\n        }") != NULL
           && strstr(storage, "else if (gTcgBattleState.pcStorageMode == TCG_PC_MODE_DEFAULT_DECKS\n              || gTcgBattleState.pcStorageMode == TCG_PC_MODE_QUICK_SWAP)\n        {\n            if (species == SPECIES_NONE)\n                return FALSE;\n            SetMenuText(MENU_SUMMARY);\n            SetMenuText(MENU_CANCEL);\n            return TRUE;\n        }") != NULL
           && strstr(storage, "else if (gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS)\n        {\n            if (sIsMonBeingMoved)") != NULL
           && strstr(storage, "SetMenuText(MENU_WITHDRAW);\n                SetMenuText(MENU_CANCEL);\n                return TRUE;") != NULL
           && strstr(storage, "if (species == SPECIES_NONE)\n                    return FALSE;\n                SetMenuText(MENU_MOVE);\n                SetMenuText(MENU_SUMMARY);\n                SetMenuText(MENU_WITHDRAW);\n                SetMenuText(MENU_CANCEL);") != NULL
           && strstr(storage, "SetMenuText(MENU_MOVE);\n                    SetMenuText(MENU_SUMMARY);\n                    SetMenuText(MENU_QUICK_SWAP);\n                    SetMenuText(MENU_RELEASE);") == NULL,
              "empty card slots do nothing; custom card menu is Move, Summary, Withdraw, Cancel and QUICK SWAP is title-only");
        Check(strstr(storage, "MENU_PKMN_FOLLOWER,") != NULL
           && strstr(storage, "[MENU_PKMN_FOLLOWER] = COMPOUND_STRING(\"{PKMN} FOLLOWER\"),") != NULL
           && strstr(storage, "static bool8 TcgCursorCardCanBeFollower(void)\n{\n    const struct TcgCardInfo *info = GetTcgCursorCardInfo();\n\n    return info != NULL\n        && info->species != SPECIES_NONE\n        && !TcgCard_IsTrainerLike(info);\n}") != NULL
           && strstr(storage, "case MENU_PKMN_FOLLOWER:\n            if (TcgCursorCardCanBeFollower())\n            {\n                const struct TcgCardInfo *info = GetTcgCursorCardInfo();\n                u32 i;\n\n                PlaySE(SE_SELECT);\n                if (GetTcgFollowerSpecies() == info->species)\n                    SetTcgFollowerSpecies(SPECIES_NONE);\n                else\n                    SetTcgFollowerSpecies(info->species);\n                for (i = 0; i < sStorage->menuItemsCount; i++)\n                {\n                    if (sStorage->menuItems[i].textId == MENU_PKMN_FOLLOWER)\n                    {\n                        RedrawMenuItem(i);\n                        break;\n                    }\n                }\n            }\n            break;") != NULL
           && strstr(storage, "static const u8 sFollowerActiveTextColors[3] =\n{\n    TEXT_COLOR_WHITE, TEXT_COLOR_BLUE, TEXT_COLOR_LIGHT_BLUE,\n};\n\nstatic const u8 sFollowerInactiveTextColors[3] =\n{\n    TEXT_COLOR_TRANSPARENT, TEXT_COLOR_LIGHT_GRAY, TEXT_COLOR_DARK_GRAY,\n};") != NULL
           && strstr(storage, "LoadPalette(gStandardMenuPalette, BG_PLTT_ID(15), PLTT_SIZE_4BPP);") != NULL
           && strstr(storage, "if (sStorage->menuItems[index].textId != MENU_PKMN_FOLLOWER)\n        return NULL;\n    cursorInfo = GetTcgCursorCardInfo();\n    if (cursorInfo != NULL && cursorInfo->species == GetTcgFollowerSpecies())\n        return sFollowerActiveTextColors;\n    return sFollowerInactiveTextColors;") != NULL
           && strstr(storage, "// Same 10-tile width as the party menu action window.\n    sStorage->menuWindow.width = 10;") != NULL
           && strstr(storage, "if (input != MENU_NOTHING_CHOSEN\n     && !(input >= 0 && sStorage->menuItems[input].textId == MENU_PKMN_FOLLOWER))\n        RemoveMenu();") != NULL
           && strstr(storage, "MSG_PKMN_FOLLOWER_SET") == NULL,
              "active deck view offers PKMN FOLLOWER only for non-Trainer cards, uses party-menu blue/gray letter colors with the party action width, toggles the single follower off without a message, and redraws in place");
        Check(strstr(tcgSrc, "static void TcgSyncFollowerToActiveDeck(void)") != NULL
           && strstr(tcgSrc, "if (info != NULL\n     && info->species != SPECIES_NONE\n     && !TcgCard_IsTrainerLike(info))\n        return info->species;\n    return SPECIES_NONE;") != NULL
           && strstr(tcgSrc, "save->isCurrentDeckDefault = isDefault ? TRUE : FALSE;\n    save->currentDeckIndex = deckIndex;\n    TcgSyncFollowerToActiveDeck();") != NULL
           && strstr(tcgSrc, "save->currentDeckIndex = freeSlot;\n        TcgSyncFollowerToActiveDeck();") != NULL
           && CountSubstring(tcgSrc, "TcgSyncFollowerToActiveDeck();") >= 4
           && strstr(tcgSrc, "GetStarterSpeciesForDeck") == NULL
           && strstr(tcgSrc, "TcgDeckLeadSpecies") == NULL,
              "deck switches reset the follower to the first Pokemon card in deck order while start-menu DECK choices last until the next switch");
        Check(strstr(storage, "[MSG_DECK_LOCKED]          = {COMPOUND_STRING(\"You need to unlock\\nthis DECK first.\"), MSG_VAR_NONE},") != NULL
           && strstr(storage, "static u8 GetDeckQuickSwapFailureMessage(u8 boxId)") != NULL
           && strstr(storage, "if (deckIdx < MAX_DEFAULT_DECKS\n         && !(tcg->unlockedDefaultDecksMask & (1u << deckIdx)))\n            return MSG_DECK_LOCKED;") != NULL
           && CountSubstring(storage, "PrintMessage(GetDeckQuickSwapFailureMessage(StorageGetCurrentBox()));") >= 2,
              "Quick Swap reports a locked-default-deck message separately from the custom-deck validity error");
        Check(strstr(storage, "static u8 WrapStorageMessageText(u8 *text, u32 maxWidthPx)") != NULL
           && strstr(storage, "static void SetStorageMessageWindowLines(u8 lines)") != NULL
           && strstr(storage, "lines = WrapStorageMessageText(sStorage->messageText, WindowWidthPx(WIN_MESSAGE));\n    SetStorageMessageWindowLines(lines);") != NULL
           && strstr(storage, "[WIN_MESSAGE] = {\n        .bg = 0,\n        .tilemapLeft = 11,\n        .tilemapTop = 15,\n        .width = 18,\n        .height = 4,") != NULL
           && strstr(storage, "u8 height = (lines >= 2) ? 4 : 2;\n    u8 top = (lines >= 2) ? 15 : 17;") != NULL,
              "message box stays one line for short text and expands to two lines for wrapped/locked messages");
        Check(strstr(storage, "[RELEASE_ANIM_WITHDRAW]  = sAffineAnim_ReleaseMon_Release") != NULL
           && strstr(storage, "sAffineAnim_ReleaseMon_Withdraw") == NULL
           && strstr(storage, "AFFINEANIMCMD_FRAME(-4, -4, 0, 60)") == NULL
           && strstr(storage, "if (GameMode_IsTcg() && gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS)\n                SetPokeStorageTask(Task_TcgWithdrawCard);\n            else\n                SetPokeStorageTask(Task_WithdrawMon);") != NULL
           && strstr(storage, "static void Task_TcgWithdrawCard(u8 taskId)\n{\n    switch (sStorage->state)\n    {\n    case 0:\n        InitTcgWithdrawCard();") != NULL
           && strstr(storage, "    case 1:\n        if (sStorage->releaseMonSpritePtr == NULL || *sStorage->releaseMonSpritePtr == NULL)\n            sStorage->state++;\n        else if (!TryHideReleaseMon())\n            sStorage->state++;\n        break;") != NULL
           && strstr(storage, "->invisible || TryHideReleaseMon()") == NULL
           && strstr(storage, "    case 2:\n        ReleaseMon();\n        RefreshDisplayMonData();\n        SetPokeStorageTask(Task_PokeStorageMain);\n        break;\n    }\n}") != NULL
           && strstr(storage, "SetReleaseMon(mode, sCursorPosition, RELEASE_ANIM_WITHDRAW);") != NULL,
              "custom-deck Withdraw waits for the full release animation at the same speed as Release without release prompts/messages");
        Check(strstr(storage, "static bool8 TcgPcIsSingleDeckView(void)\n{\n    return GameMode_IsTcg()\n        && gTcgBattleState.pcStorageMode == TCG_PC_MODE_VIEW_ONLY;\n}") != NULL
           && strstr(storage, "if (TcgPcIsSingleDeckView())\n    {\n        sStorage->arrowSprites[0] = NULL;\n        sStorage->arrowSprites[1] = NULL;\n        return;\n    }") != NULL
           && strstr(storage, "if (sStorage->arrowSprites[0] == NULL || sStorage->arrowSprites[1] == NULL)\n        return;") != NULL,
              "single-deck TCG views (start menu DECK, battle DECK) hide the box scroll arrows while PC quick-swap shows them");
        Check(strstr(storage, "if (sStorage->boxOption != OPTION_MOVE_ITEMS)\n        {\n            sStorage->markMenu.baseTileTag = GFXTAG_MARKING_MENU;\n            sStorage->markMenu.basePaletteTag = PALTAG_MARKING_MENU;\n            InitMonMarkingsMenu(&sStorage->markMenu);\n            sStorage->markMenu.quickSwapAltPaletteTag = PALTAG_QUICK_SWAP_RED;") != NULL
           && strstr(storage, "TCG deck PC has no marking menu") == NULL
           && strstr(storage, "PALTAG_MARKING_MENU_2, // Used implicitly by CreateMonMarkingsMenuSprites") != NULL
           && strstr(storage, "PALTAG_QUICK_SWAP_RED,") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n    {\n        CreateTcgTypeIconSprite();\n        return;\n    }") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n    {\n        UpdateTcgTypeIconDisplay();\n    }\n    else if (sStorage->markingComboSprite != NULL)\n    {\n        if (sStorage->displayMonSpecies != SPECIES_NONE)") != NULL
           && strstr(storage, "sInPartyMenu = (!GameMode_IsTcg() && sStorage->boxOption == OPTION_DEPOSIT);") != NULL
           && strstr(storage, "if (GameMode_IsTcg() || sStorage->boxOption != OPTION_DEPOSIT)\n        sCursorArea = CURSOR_AREA_IN_BOX;") != NULL,
              "TCG PC swaps markings for the card type icon while buffering the marking menu for quick swap and keeping the cursor out of the hidden party column");
        Check(strstr(storage, "static const ALIGNED(4) u8 sTcgTypeIcon_Grass[]    = INCBIN_U8(\"graphics/types/tcg_grass.4bpp\");") != NULL
           && strstr(storage, "static const ALIGNED(4) u8 sTcgTypeIcon_Lightn[]   = INCBIN_U8(\"graphics/types/tcg_lightn.4bpp\");") != NULL
           && strstr(storage, "static const ALIGNED(4) u8 sTcgTypeIcon_Colrls[]   = INCBIN_U8(\"graphics/types/tcg_colrls.4bpp\");") != NULL
           && strstr(storage, "static const ALIGNED(4) u8 sTcgTypeIcon_Darkns[]   = INCBIN_U8(\"graphics/types/tcg_darkns.4bpp\");") != NULL
           && strstr(storage, "static const ALIGNED(4) u8 sTcgTypeIcon_Metal[]    = INCBIN_U8(\"graphics/types/tcg_metal.4bpp\");") != NULL
           && strstr(storage, "static const ALIGNED(4) u8 sTcgTypeIcon_Fightn[]   = INCBIN_U8(\"graphics/types/tcg_fightn.4bpp\");") != NULL
           && strstr(storage, "static const ALIGNED(4) u8 sTcgTypeIcon_Trainer[]  = INCBIN_U8(\"graphics/types/trainer.4bpp\");") != NULL
           && strstr(storage, "struct SpriteSheet sheet = { sTcgTypeIcon_Colrls, 0x100, GFXTAG_TCG_TYPE_ICON };") != NULL
           && strstr(storage, "struct SpritePalette palette = { gMoveTypes_Pal + TCG_TYPE_BADGE_PALETTE_OFFSET * 16, PALTAG_TCG_TYPE_ICON };") != NULL
           && strstr(storage, "static void CreateTcgTypeIconSprite(void)") != NULL
           && strstr(storage, "static const u8 *GetTcgTypeIconGfx(const struct TcgCardInfo *info)") != NULL
           && strstr(storage, "return sTcgTypeIcon_Trainer;") != NULL
           && strstr(storage, "case ENERGY_GRASS:     return sTcgTypeIcon_Grass;") != NULL
           && strstr(storage, "case ENERGY_LIGHTNING: return sTcgTypeIcon_Lightn;") != NULL
           && strstr(storage, "case ENERGY_FIGHTING:  return sTcgTypeIcon_Fightn;") != NULL
           && strstr(storage, "case ENERGY_DARKNESS:  return sTcgTypeIcon_Darkns;") != NULL
           && strstr(storage, "case ENERGY_METAL:     return sTcgTypeIcon_Metal;") != NULL
           && strstr(storage, "default:               return sTcgTypeIcon_Colrls;") != NULL
           && strstr(storage, "static u8 GetTcgTypeIconPaletteIndex(const struct TcgCardInfo *info)") != NULL
           && strstr(storage, "return TCG_TYPE_BADGE_PALETTE_OFFSET + 2;") != NULL
           && strstr(storage, "return TCG_TYPE_BADGE_PALETTE_OFFSET + 1;") != NULL
           && strstr(storage, "LoadPalette(gMoveTypes_Pal + GetTcgTypeIconPaletteIndex(cardInfo) * 16,") != NULL
           && strstr(storage, "OBJ_PLTT_ID(sStorage->tcgTypeIconPalSlot), PLTT_SIZE_4BPP);") != NULL
           && strstr(storage, "if (sStorage->displayMonCardId != 0)\n        cardInfo = GetTcgCardInfo(sStorage->displayMonCardId);") != NULL
           && strstr(storage, "CpuCopy32(gfx, sStorage->tcgTypeIconTilesPtr, 0x100);") != NULL,
               "every deck view renders the selected card's TCG badge in the old markings slot using TCG-only badge assets");
        Check(strstr(storage, "static const ALIGNED(4) u8 sTcgStatusIcon_Dscard[] = INCBIN_U8(\"graphics/pokemon_storage/status_dscard.4bpp\");") != NULL
           && strstr(storage, "static const ALIGNED(4) u8 sTcgStatusIcon_Onplay[] = INCBIN_U8(\"graphics/pokemon_storage/status_onplay.4bpp\");") != NULL
           && strstr(storage, "static const ALIGNED(4) u8 sTcgStatusIcon_Ondeck[] = INCBIN_U8(\"graphics/pokemon_storage/status_ondeck.4bpp\");") != NULL
           && strstr(storage, "static const u16 sTcgStatusIcon_DscardPal[] = INCBIN_U16(\"graphics/pokemon_storage/status_dscard.gbapal\");") != NULL
           && strstr(storage, "static const u16 sTcgStatusIcon_OnplayPal[] = INCBIN_U16(\"graphics/pokemon_storage/status_onplay.gbapal\");") != NULL
           && strstr(storage, "static const u16 sTcgStatusIcon_OndeckPal[] = INCBIN_U16(\"graphics/pokemon_storage/status_ondeck.gbapal\");") != NULL
           && strstr(storage, "static bool8 IsTcgBattleDeckStatusView(void)\n{\n    return GameMode_IsTcg()\n        && gMain.inBattle\n        && gTcgBattleState.pcStorageMode == TCG_PC_MODE_VIEW_ONLY;\n}") != NULL
           && strstr(storage, "static const u8 *GetTcgStatusIconGfx(u8 status)") != NULL
           && strstr(storage, "case TCG_DECK_STATUS_DISCARD: return sTcgStatusIcon_Dscard;") != NULL
           && strstr(storage, "case TCG_DECK_STATUS_PLAY:    return sTcgStatusIcon_Onplay;") != NULL
           && strstr(storage, "case TCG_DECK_STATUS_DECK:    return sTcgStatusIcon_Ondeck;") != NULL
           && strstr(storage, "static const u16 *GetTcgStatusIconPal(const u8 *gfx)") != NULL
           && strstr(storage, "if (statusView)\n    {\n        if (cardInfo != NULL && sCursorArea == CURSOR_AREA_IN_BOX)\n            status = GetTcgDeckCardStatus(StorageGetCurrentBox(), sCursorPosition);\n        gfx = GetTcgStatusIconGfx(status);\n        statusPal = GetTcgStatusIconPal(gfx);\n    }") != NULL
           && strstr(storage, "sStorage->markingComboSprite->oam.shape = SPRITE_SHAPE(32x8);\n            sStorage->markingComboSprite->oam.size = SPRITE_SIZE(32x8);") != NULL
           && strstr(storage, "sStorage->markingComboSprite->oam.shape = SPRITE_SHAPE(32x16);\n            sStorage->markingComboSprite->oam.size = SPRITE_SIZE(32x16);") != NULL
           && strstr(storage, "CalcCenterToCornerVec(sStorage->markingComboSprite,") != NULL
           && strstr(storage, "CpuCopy32(gfx, sStorage->tcgTypeIconTilesPtr, 0x80);") != NULL
           && strstr(storage, "LoadPalette(statusPal, OBJ_PLTT_ID(sStorage->tcgTypeIconPalSlot), PLTT_SIZE_4BPP);") != NULL
           && strstr(storage, "static u8 GetTcgDeckCardStatus(u8 boxId, u8 boxPosition)") != NULL
           && strstr(storage, "if (ShouldBoxmonSpriteBeDiscarded(boxId, boxPosition))\n        return TCG_DECK_STATUS_DISCARD;\n    if (ShouldBoxmonSpriteBeTransparent(boxId, boxPosition))\n        return TCG_DECK_STATUS_PLAY;\n    return TCG_DECK_STATUS_DECK;") != NULL
           && strstr(storage, "enum TcgDeckCardStatus\n{\n    TCG_DECK_STATUS_NONE,\n    TCG_DECK_STATUS_DECK,\n    TCG_DECK_STATUS_PLAY,\n    TCG_DECK_STATUS_DISCARD,\n};") != NULL,
               "battle deck view swaps the selected card's type badge for 32x8 DSCARD/ONPLAY/ONDECK status badges driven by discard, transparent and normal card copies");
        {
            static const char *const statusPngs[] = {
                "graphics/pokemon_storage/status_dscard.png",
                "graphics/pokemon_storage/status_onplay.png",
                "graphics/pokemon_storage/status_ondeck.png",
            };
            bool32 statusAssetsOk = TRUE;
            u32 statusPngIndex;

            for (statusPngIndex = 0; statusPngIndex < ARRAY_COUNT(statusPngs); statusPngIndex++)
            {
                char *png = ReadSourceFile(statusPngs[statusPngIndex]);
                const u8 *bytes = (const u8 *)png;

                if (png == NULL
                 || bytes[0] != 0x89 || bytes[1] != 'P' || bytes[2] != 'N' || bytes[3] != 'G'
                 || bytes[12] != 'I' || bytes[13] != 'H' || bytes[14] != 'D' || bytes[15] != 'R'
                 || bytes[16] != 0 || bytes[17] != 0 || bytes[18] != 0 || bytes[19] != 32
                 || bytes[20] != 0 || bytes[21] != 0 || bytes[22] != 0 || bytes[23] != 8)
                    statusAssetsOk = FALSE;
                if (png != NULL)
                    free(png);
            }
            Check(statusAssetsOk,
                  "all three TCG deck status badges are indexed PNG assets sized 32x8");
        }
        Check(strstr(storage, "case INPUT_SHOW_PARTY:\n            if (sStorage->boxOption != OPTION_MOVE_MONS && sStorage->boxOption != OPTION_MOVE_ITEMS && sStorage->boxOption != OPTION_SELECT_MON)") != NULL
           && strstr(storage, "if (GameMode_IsTcg()\n         && (gMain.inBattle || gTcgBattleState.pcStorageMode == TCG_PC_MODE_VIEW_ONLY))\n        {\n            if (JOY_NEW(A_BUTTON | DPAD_LEFT | DPAD_RIGHT))\n            {\n                PlaySE(SE_FAILURE);\n                return INPUT_NONE;\n            }\n        }") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n                cursorPosition = DECK_SIZE - 1;") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n                return (cursorPosition == 0) ? INPUT_ADD_CARDS : INPUT_CLOSE_BOX;\n            return (cursorPosition == 0) ? INPUT_SHOW_PARTY : INPUT_CLOSE_BOX;") != NULL
           && strstr(storage, "if (JOY_REPEAT(DPAD_UP))\n        {\n            retVal = INPUT_MOVE_CURSOR;\n            cursorArea = CURSOR_AREA_BUTTONS;\n            cursorPosition = 0;\n            sStorage->cursorFlipTimer = 1;\n            break;\n        }") != NULL
           && strstr(storage, "cursorPosition = GameMode_IsTcg() ? 1 : 0;") == NULL
           && strstr(storage, "if (JOY_REPEAT(DPAD_LEFT))\n                cursorPosition = (cursorPosition == 0) ? 1 : cursorPosition - 1;\n            else\n                cursorPosition = (cursorPosition >= 1) ? 0 : cursorPosition + 1;") != NULL,
              "view-only/battle deck PC keeps box-title/scroll restrictions, both top buttons stay reachable, and Up from the title selects the left button like vanilla");
        Check(strstr(storage, "u8 columns = GetStorageColumns();\n    u16 slots = GetStorageSlotCount();") != NULL
           && strstr(storage, "if (sCursorPosition >= columns)\n            {\n                cursorPosition -= columns;") != NULL
           && strstr(storage, "if (cursorPosition >= slots)\n            {\n                cursorArea = CURSOR_AREA_BUTTONS;\n                cursorPosition = (cursorPosition - slots) / 3;") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n                cursorPosition = 1;") == NULL
           && strstr(storage, "&& (sCursorPosition + 1) < slots") != NULL
           && strstr(storage, "&& (!GameMode_IsTcg()\n          || (!gMain.inBattle && gTcgBattleState.pcStorageMode != TCG_PC_MODE_VIEW_ONLY)))") != NULL,
              "box cursor/multi-move input use the 5x4/20-slot TCG grid, allow both buttons and block LR scroll in view-only");
        Check(strstr(storage, "static void ResetItemSpritePalettes(void)") != NULL
           && strstr(storage, "TcgCardIcon_FreeItemAtlasPalettes();") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n    {\n        ResetItemSpritePalettes();\n        LoadTcgItemAtlasPalettes();\n    }\n    else\n    {\n        LoadMonIconPalettes();\n    }") != NULL
           && strstr(storage, "static bool8 LoadTcgItemAtlasPalettes(void)") != NULL
           && strstr(storage, "static bool8 ApplyTcgTrainerCardBoxIcon(struct Sprite *sprite, u16 cardId)") != NULL
           && strstr(storage, "TcgCardIcon_RemapItemIconToAtlasPalette(itemId, buffer4x4, atlas);") != NULL
           && strstr(storage, "sprite->oam.paletteNum = GetOrCreateItemSpritePalette(atlas);") != NULL
           && strstr(storage, "u8 palNum = TcgCardIcon_GetItemAtlasPalette(atlas);") != NULL
           && strstr(storage, "if (palNum == 0xFF)\n        palNum = IndexOfSpritePaletteTag(PALTAG_DISPLAY_MON);") != NULL,
              "TCG box icons use the two-atlas item palettes and fail closed instead of writing 0xFF");
        Check(strstr(storage, "static void BuildTcgDeckItemAtlasesForBox(u8 boxId)") != NULL
           && strstr(storage, "TcgCardIcon_BuildDeckItemAtlases(deckCards, DECK_SIZE);") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n    {\n        BuildTcgDeckItemAtlasesForBox(boxId);\n        ResetItemSpritePalettes();\n        LoadTcgItemAtlasPalettes();\n    }") != NULL
           && strstr(storage, "static void RefreshTcgDeckItemAtlases(u8 boxId)") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n                RefreshTcgDeckItemAtlases(sStorage->newCurrBoxId);") != NULL,
              "deck item palettes are rebuilt per deck box and refreshed after switching decks");
        Check(strstr(storage, "static struct Sprite *CreateMonIconSprite(u16 species, u32 personality, s16 x, s16 y, u8 oamPriority, u8 subpriority, bool32 isEgg)") != NULL
           && strstr(storage, "if (IndexOfSpritePaletteTag(template.paletteTag) == 0xFF)\n        LoadSpritePalette(&gMonIconPaletteTable[template.paletteTag - POKE_ICON_BASE_PAL_TAG]);\n    if (IndexOfSpritePaletteTag(template.paletteTag) == 0xFF)\n        return NULL;") != NULL
           && strstr(storage, "sStorageMonIconTemplates") == NULL
           && strstr(storage, "SetSpriteTemplateForSprite(spriteId, &template);") != NULL
           && strstr(storage, "spriteId = CreateSpriteUnchecked(&template, x, y, subpriority);") != NULL
           && strstr(storage, "if (spriteId >= MAX_SPRITES)\n    {\n        RemoveSpeciesFromIconList(GetMonIconListKey(species, personality, isEgg));\n        return NULL;\n    }") != NULL,
              "stored mon icons load palettes on demand, keep template storage alive and fail closed on sprite/palette exhaustion");
        Check(strstr(storage, "s16 spacingX = GameMode_IsTcg() ? 29 : 24;\n    s16 spacingY = GameMode_IsTcg() ? 30 : 24;\n    s16 baseX = GameMode_IsTcg() ? 102 : 100;\n    s16 baseY = GameMode_IsTcg() ? 47 : 44;") != NULL
           && CountSubstring(storage, "GetStorageColumns()") >= 8
           && strstr(storage, "sStorage->boxMonsSprites[position]->subpriority = 19 - (position % GetStorageColumns());") != NULL
           && strstr(storage, "s16 bgX = GameMode_IsTcg() ? (2 + 29 * x) : (24 * x);") != NULL
           && strstr(storage, "u8 boxPosition = (GetStorageColumns() * i) + sMultiMove->minColumn;") != NULL,
              "box icons, cursor, columns and multi-move geometry follow the TCG 29x30 5x4 layout while vanilla keeps 24x24 6x5");
        Check(strstr(storage, "else if (gTcgBattleState.pcStorageMode == TCG_PC_MODE_QUICK_SWAP)\n    {\n        cardId = TcgQuickSwap_GetSlotCard(boxId, pos);\n    }") != NULL,
              "quick-swap PC card projections read cards from the referenced quick-swap slot");
        Check(strstr(storage, "static u16 GetBoxCardIdWithFallback(u8 boxId, u8 pos)") != NULL
           && strstr(storage, "sStorage->displayMonCardId = GetMonCardId(mon);") != NULL
           && strstr(storage, "sStorage->displayMonCardId = GetBoxCardIdWithFallback(StorageGetCurrentBox(), sCursorPosition);") != NULL
           && strstr(storage, "if (GameMode_IsTcg() && sStorage->displayMonCardId != 0)\n            cardInfo = GetTcgCardInfo(sStorage->displayMonCardId);") != NULL
           && strstr(storage, "sStorage->displayMonSprite->x2 = TCG_ITEM_ICON_OFFSET_X;\n            sStorage->displayMonSprite->y2 = TCG_ITEM_ICON_OFFSET_Y;") != NULL
           && strstr(storage, "cardName = TcgCard_GetName(cardInfo);\n\n        if (cardInfo != NULL)\n        {\n            if (cardName != NULL)\n                StringCopyPadded(sStorage->displayMonNameText, cardName, CHAR_SPACE, 5);") != NULL,
              "displayed box card uses TcgSaveData deck fallback, card labels/card number and item-icon bitmap");
        Check(strstr(storage, "static const u8 sText_CardStageBasic[] = _(\"Basic {PKMN}\");") != NULL
           && strstr(storage, "static const u8 sText_CardStage1[] = _(\"Stage 1 {PKMN}\");") != NULL
           && strstr(storage, "static const u8 sText_CardStage2[] = _(\"Stage 2 {PKMN}\");") != NULL
           && strstr(storage, "const u8 *stage = sText_CardStageBasic;") != NULL
           && strstr(storage, "stage = sText_CardStage1;") != NULL
           && strstr(storage, "stage = sText_CardStage2;") != NULL
           && strstr(storage, "COMPOUND_STRING(\"Stage 1 {PKMN}\")") == NULL
           && strstr(storage, "Basic Pokémon") == NULL,
              "box card labels use static charmap strings for compact PKMN Basic/Stage 1/Stage 2 glyphs");
        Check(strstr(storage, "static u32 GetDisplayMonSpeciesFont(void)") != NULL
           && strstr(storage, "return FONT_SHORT;\n    }\n    return GetFontIdToFit(sStorage->displayMonSpeciesName, FONT_SHORT, 0, WindowWidthPx(WIN_DISPLAY_INFO) - 12);") != NULL
           && strstr(storage, "GetFontIdToFit(sStorage->displayMonNameText, FONT_SHORT, 0, WindowWidthPx(WIN_DISPLAY_INFO) - 12), sStorage->displayMonSpeciesName") == NULL
           && strstr(storage, "AddTextPrinterParameterized(WIN_DISPLAY_INFO, GetDisplayMonSpeciesFont(), sStorage->displayMonSpeciesName, 6, 15, TEXT_SKIP_DRAW, NULL);") != NULL
           && strstr(storage, "AddTextPrinterParameterized(WIN_DISPLAY_INFO, GetDisplayMonSpeciesFont(), sStorage->displayMonSpeciesName, 6, 28, TEXT_SKIP_DRAW, NULL);") != NULL,
              "box card sprite info fits the species/stage line from its own text while Trainer /ITEM and /SUPPORTER keep the regular short font");
        Check(strstr(storage, "if (GameMode_IsTcg())\n    {\n        u16 cardId = (u16)(GetBoxMonDataAt(boxId, boxPosition, MON_DATA_EXP) & 0xFFFF);\n        if (cardId != 0 && GetTcgCardInfo(cardId) != NULL)") != NULL
           && strstr(storage, "else if (GetCardQuantityInBag(cardId) < copyIdx)\n            {\n                return TRUE;\n            }") != NULL
           && strstr(storage, "else if (sStorage->boxOption == OPTION_MOVE_ITEMS\n          && GetBoxMonDataAt(boxId, boxPosition, MON_DATA_HELD_ITEM) == ITEM_NONE)") != NULL
           && strstr(storage, "if (!GameMode_IsTcg())\n    {\n        struct Pokemon mon = {0};") != NULL,
              "card transparency tracks owned/deck copies in TCG while vanilla/HnS Move Items and Nuzlocke transparency stay untouched");
        Check(strstr(storage, "sStorage->summaryMaxPos = (GameMode_IsTcg() ? DECK_SIZE : IN_BOX_COUNT) - 1;") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n    {\n        sCursorArea = CURSOR_AREA_IN_BOX;\n        if (sIsMonBeingMoved)\n            LoadSavedMovingMon();\n        else if (gLastViewedMonIndex < DECK_SIZE)\n            sCursorPosition = gLastViewedMonIndex;") != NULL
           && strstr(storage, "if (!GameMode_IsTcg() && sStorage->boxOption == OPTION_DEPOSIT)") == NULL
           && strstr(storage, "sStorage->cursorMoveSteps = 0;") != NULL,
              "deck summaries clamp to DECK_SIZE/20 and restore a valid box cursor");
        Check(strstr(storage, "if (itemId == ITEM_NONE || gTcgBattleState.pcStorageMode != TCG_PC_MODE_CUSTOM_DECKS)\n        {\n            gSpecialVar_Result = FALSE;\n            return;\n        }\n        if (TryAddCardToCustomDeckBox(StorageGetCurrentBox(), itemId))\n        {\n            SaveBoxesToCustomDecks();\n            gSpecialVar_Result = TRUE;") != NULL
           && strstr(storage, "if (GameMode_IsTcg())\n        {\n            sMovingItemId = ITEM_NONE;\n            FreePokeStorageData();\n            SetMainCallback2(CB2_ExitPokeStorage);\n            break;\n        }") != NULL,
              "bag-return card adds and deck PC exit return to the storage menu instead of the field script");
    }

    if (startMenu != NULL)
    {
        Check(strstr(startMenu, "#include \"pokemon_storage_system.h\"") != NULL
           && strstr(startMenu, "#include \"tcg.h\"") != NULL
           && strstr(startMenu, "if (GameMode_IsTcg())\n            ShowDeckStorageSystem(CB2_ReturnToFieldWithOpenMenu);\n        else\n            SetMainCallback2(CB2_PartyMenuFromStartMenu);") != NULL,
              "start menu opens the deck PC only when TCG mode is enabled and returns like the bag with the menu reopened");
        Check(strstr(startMenu, "static const u8 sText_MenuDeck[] = _(\"DECK\");") != NULL
           && strstr(startMenu, "if (action == MENU_ACTION_POKEMON && GameMode_IsTcg())\n                text = sText_MenuDeck;") != NULL
           && strstr(startMenu, "StringExpandPlaceholders(gStringVar4, text);") != NULL,
              "start menu relabels Pokemon as DECK only in TCG mode without changing gText_MenuPokemon");
    }

    Check(strstr(storage, "void ShowDeckStorageSystem(MainCallback exitCallback)\n{\n    if (!GameMode_IsTcg())\n    {\n        if (exitCallback != NULL)\n            SetMainCallback2(exitCallback);\n        return;\n    }\n    gTcgBattleState.pcStorageMode = TCG_PC_MODE_VIEW_ONLY;") != NULL,
          "real deck PC implementation replaces the Phase 4B transition stub");

    free(storage);
    free(storageHeader);
    free(startMenu);
    free(tcgHeader);
    free(tcgSrc);
    free(tcgSave);
    free(decks);
    free(generator);
    free(globalH);
    free(markingsSrc);
    free(markingsHeader);
}

static void TestTcgPhase4CMusicInHost(void)
{
    static const char *const sTcgMusicTargets[] = {
        "boop", "boosterpack", "cardpop", "challengehall", "club1", "club2", "club3",
        "credits", "credits_tcg1", "deckmachine", "duelthemeclubmaster", "duelthemeclubmember",
        "duelthemegrandmaster", "duelthemegrking", "duelthemegrleader", "duelthemegrmember",
        "fanfare1", "fanfare2", "fort1", "fort2", "fort3", "fort4", "gamecenter",
        "gamecenterpoweron", "grandmastercupchampion", "grblimp", "grcastle", "grchallengecup",
        "groverworld", "hallofhonor", "herecomesgr", "imakuniblack", "imakunired", "ishihara",
        "matchdraw", "matchloss", "matchstartclubmaster", "matchstartgrandmaster",
        "matchstartgrexecs", "matchstartgrleader", "matchstartmember", "matchvictory", "medal",
        "overworld", "pausemenu", "pcmainmenu", "pokemondome", "ronald", "sting", "titlescreen",
        "titlescreen_tcg1",
    };
    static const struct {
        const char *constant;
        const char *header;
        const char *player;
    } sExpectedMappings[] = {
        { "MUS_HG_INTRO", "mus_tcg_titlescreen_tcg1_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_TITLE", "mus_tcg_titlescreen_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_NEW_GAME", "mus_tcg_pcmainmenu_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_NEW_BARK", "mus_tcg_overworld_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_CHERRYGROVE", "mus_tcg_overworld_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_GOLDENROD", "mus_tcg_overworld_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ECRUTEAK", "mus_tcg_overworld_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_LAVENDER", "mus_tcg_fort3_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VERMILION", "mus_tcg_grblimp_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ROUTE1", "mus_tcg_overworld_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ROUTE3", "mus_tcg_fort2_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ROUTE11", "mus_tcg_fort4_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ROUTE24", "mus_tcg_fort1_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ROUTE29", "mus_tcg_overworld_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ROUTE47", "mus_tcg_fort2_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VICTORY_ROAD", "mus_tcg_fort4_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_POKEMON_LEAGUE", "mus_tcg_grcastle_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_POKE_CENTER", "mus_tcg_club1_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_POKE_MART", "mus_tcg_club1_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_GYM", "mus_tcg_club2_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ELM_LAB", "mus_tcg_club3_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_OAK", "mus_tcg_ishihara_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_SPROUT_TOWER", "mus_tcg_fort1_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_UNION_CAVE", "mus_tcg_fort2_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_BURNED_TOWER", "mus_tcg_fort3_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_TEAM_ROCKET_HQ", "mus_tcg_groverworld_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ICE_PATH", "mus_tcg_fort4_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_DRAGONS_DEN", "mus_tcg_grcastle_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_CYCLING", "mus_tcg_grblimp_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_SURF", "mus_tcg_grblimp_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_SS_AQUA", "mus_tcg_grblimp_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_GAME_CORNER", "mus_tcg_gamecenter_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ROCKET_TAKEOVER", "mus_tcg_groverworld_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_HALL_OF_FAME", "mus_tcg_hallofhonor_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_CREDITS", "mus_tcg_credits_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_END", "mus_tcg_credits_tcg1_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_WILD", "mus_tcg_duelthemeclubmember_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_WILD_KANTO", "mus_tcg_duelthemegrmember_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_TRAINER", "mus_tcg_duelthemeclubmaster_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_TRAINER_KANTO", "mus_tcg_duelthemeclubmaster_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_GYM_LEADER", "mus_tcg_duelthemegrandmaster_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_GYM_LEADER_KANTO", "mus_tcg_duelthemegrandmaster_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_RIVAL", "mus_tcg_duelthemegrandmaster_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_CHAMPION", "mus_tcg_duelthemegrking_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_ROCKET", "mus_tcg_duelthemegrleader_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_SUICUNE", "mus_tcg_duelthemegrking_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VS_HO_OH", "mus_tcg_duelthemegrking_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ENCOUNTER_RIVAL", "mus_tcg_ronald_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_ENCOUNTER_ROCKET", "mus_tcg_herecomesgr_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_RG_ENCOUNTER_GYM_LEADER", "mus_tcg_matchstartgrleader_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VICTORY_WILD", "mus_tcg_matchvictory_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VICTORY_TRAINER", "mus_tcg_matchvictory_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_VICTORY_GYM_LEADER", "mus_tcg_grandmastercupchampion_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_VICTORY_LEAGUE", "mus_tcg_grandmastercupchampion_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_LEVEL_UP", "mus_tcg_fanfare1_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_HG_LEVEL_UP", "mus_tcg_fanfare1_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_HEAL", "mus_tcg_fanfare1_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_CAUGHT", "mus_tcg_fanfare2_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_EVOLVED", "mus_tcg_fanfare2_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_OBTAIN_ITEM", "mus_tcg_boosterpack_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_OBTAIN_BADGE", "mus_tcg_medal_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_OBTAIN_SYMBOL", "mus_tcg_medal_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_RG_DEX_RATING", "mus_tcg_medal_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_HG_DEX_RATING_6", "mus_tcg_medal_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_MOVE_DELETED", "mus_tcg_sting_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_TOO_BAD", "mus_tcg_matchloss_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_SLOTS_JACKPOT", "mus_tcg_grandmastercupchampion_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_SLOTS_WIN", "mus_tcg_fanfare1_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_ROULETTE", "mus_tcg_gamecenterpoweron_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_RG_PHOTO", "mus_tcg_cardpop_Header", "MUSIC_PLAYER_SE2" },
        { "MUS_RG_VS_WILD", "mus_tcg_duelthemeclubmember_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_RG_VS_TRAINER", "mus_tcg_duelthemeclubmaster_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_RG_VS_GYM_LEADER", "mus_tcg_duelthemegrandmaster_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_RG_VS_CHAMPION", "mus_tcg_duelthemegrking_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_RG_CREDITS", "mus_tcg_credits_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_HG_SINJOU_RUINS", "mus_tcg_fort4_Header", "MUSIC_PLAYER_BGM" },
        { "MUS_OCEANIC_MUSEUM", "mus_tcg_overworld_Header", "MUSIC_PLAYER_BGM" },
        { "SE_FASTER_JOY_HEAL", "mus_tcg_fanfare1_Header", "MUSIC_PLAYER_SE2" },
    };
    char *makefile = ReadSourceFile("Makefile");
    char *audioRules = ReadSourceFile("audio_rules.mk");
    char *songTable = ReadSourceFile("sound/song_table.inc");
    char *voiceGroups = ReadSourceFile("sound/voice_groups.inc");
    char *gbsMacros = ReadSourceFile("asm/macros/gbs.inc");
    char *gbsHeader = ReadSourceFile("include/gbs.h");
    char *gbsSource = ReadSourceFile("src/gbs.c");
    char *gbsData = ReadSourceFile("src/data/gbs.h");
    char *m4a = ReadSourceFile("src/m4a.c");
    char *sound = ReadSourceFile("src/sound.c");
    char *itemUse = ReadSourceFile("src/item_use.c");
    char *itemsData = ReadSourceFile("src/data/items.h");
    char *pokemon = ReadSourceFile("src/pokemon.c");
    char *doc = ReadSourceFile("docs/tcg_phase4c_music_correlation.md");
    const char *gbsTable = NULL;
    const char *tcgGbsTable = NULL;
    char *gbsBlock = NULL;

    Check(makefile != NULL && audioRules != NULL && songTable != NULL && voiceGroups != NULL
       && gbsMacros != NULL && gbsHeader != NULL && gbsSource != NULL && gbsData != NULL
       && m4a != NULL && sound != NULL && itemUse != NULL && itemsData != NULL && pokemon != NULL
       && doc != NULL,
          "Phase 4C music, GBS, item, m4a and correlation-doc sources are readable by the host harness");

    if (songTable != NULL)
    {
        gbsTable = strstr(songTable, "\ngGBSSongTable::");
        tcgGbsTable = strstr(songTable, "\ngTcgGBSSongTable::");
        if (gbsTable != NULL && tcgGbsTable != NULL && tcgGbsTable > gbsTable)
        {
            size_t len = (size_t)(tcgGbsTable - gbsTable);
            gbsBlock = malloc(len + 1);
            if (gbsBlock != NULL)
            {
                memcpy(gbsBlock, gbsTable, len);
                gbsBlock[len] = '\0';
            }
        }
    }
    Check(gbsTable != NULL && tcgGbsTable != NULL,
          "gGBSSongTable and gTcgGBSSongTable exist in sound/song_table.inc");

    if (makefile != NULL)
    {
        Check(strstr(makefile, "TCG_SUBDIR = sound/songs/tcg") != NULL
           && strstr(makefile, "TCG_BUILDDIR = $(OBJ_DIR)/$(TCG_SUBDIR)") != NULL
           && strstr(makefile, "TCG_SRCS := $(wildcard $(TCG_SUBDIR)/*.s)") != NULL
           && strstr(makefile, "TCG_OBJS := $(patsubst $(TCG_SUBDIR)/%.s,$(TCG_BUILDDIR)/%.o,$(TCG_SRCS))") != NULL
           && strstr(makefile, "OBJS     := $(C_OBJS) $(C_ASM_OBJS) $(ASM_OBJS) $(DATA_ASM_OBJS) $(MID_OBJS) $(GBS_OBJS) $(TCG_OBJS)") != NULL,
              "Makefile compiles and links all TCG GBS song assemblies into the normal OBJS set");
    }
    if (audioRules != NULL)
    {
        Check(strstr(audioRules, "$(TCG_BUILDDIR)/%.o: $(TCG_SUBDIR)/%.s $(EXPANSION_BATTLE_CONFIG)") != NULL
           && strstr(audioRules, "$(AS) $(ASFLAGS) -I sound -o $@ $<") != NULL,
              "audio_rules.mk builds sound/songs/tcg/*.s with the standard GBS assembler flags");
    }
    if (voiceGroups != NULL)
    {
        Check(strstr(voiceGroups, ".global voicegroup000") != NULL
           && strstr(voiceGroups, ".set voicegroup000, voicegroup_dummy") != NULL,
              "sound/voice_groups.inc aliases voicegroup000 to the dummy voicegroup for TCG GBS headers");
    }
    Check(gbsMacros != NULL && strstr(gbsMacros, "gbs_switch") != NULL
       && gbsHeader != NULL && strstr(gbsHeader, "struct GBSTrack") != NULL
       && gbsSource != NULL && strstr(gbsSource, "GBSTrack_Update") != NULL
       && gbsData != NULL && strstr(gbsData, "sFrequencyTable") != NULL,
          "destination GBS interpreter and data are present for the ported TCG songs");

    if (m4a != NULL)
    {
        Check(strstr(m4a, "const struct Song *GetSong(int songID, bool32 gbsEnabled)") != NULL
           && strstr(m4a, "if (gbsEnabled)") != NULL
           && strstr(m4a, "const struct GBSSongItem *table = GameMode_IsTcg() ? gTcgGBSSongTable : gGBSSongTable;") != NULL
           && strstr(m4a, "table[i].songID == songID") != NULL
           && strstr(m4a, "return &table[i].song;") != NULL
           && strstr(m4a, "return &gSongTable[songID];") != NULL,
              "GetSong selects the TCG GB Sounds table only in TCG mode and keeps vanilla gGBSSongTable otherwise");
    }
    if (itemUse != NULL)
    {
        Check(strstr(itemUse, "static void Task_UseGBPlayer(u8 taskId)") != NULL
           && strstr(itemUse, "if (FlagGet(FLAG_SYS_GBS_ENABLED))") != NULL
           && strstr(itemUse, "FlagClear(FLAG_SYS_GBS_ENABLED);") != NULL
           && strstr(itemUse, "FlagSet(FLAG_SYS_GBS_ENABLED);") != NULL
           && strstr(itemUse, "PlayNewMapMusic(MUS_DUMMY);") != NULL
           && strstr(itemUse, "Overworld_PlaySpecialMapMusic();") != NULL
           && strstr(itemUse, "void ItemUseOutOfBattle_GBPlayer(u8 taskId)") != NULL,
              "GB Sounds is toggled exclusively by the GB Player item task and restores the current map music");
    }
    if (itemsData != NULL)
    {
        Check(strstr(itemsData, "[ITEM_GB_PLAYER] =") != NULL
           && strstr(itemsData, ".fieldUseFunc = ItemUseOutOfBattle_GBPlayer,") != NULL
           && CountSubstring(itemsData, ".fieldUseFunc = ItemUseOutOfBattle_GBPlayer,") == 1,
              "ITEM_GB_PLAYER is the single HnS item wired to the GB Sounds toggle");
    }
    if (sound != NULL)
    {
        Check(strstr(sound, "void PlayBGM(u16 songNum)") != NULL
           && strstr(sound, "m4aSongNumStart(songNum, FlagGet(FLAG_SYS_GBS_ENABLED));") != NULL
           && strstr(sound, "bool32 isGBSEnabled = FlagGet(FLAG_SYS_GBS_ENABLED);") != NULL
           && strstr(sound, "songNum = sFanfaresHnS[fanfareNum].songNum;") != NULL
           && strstr(sound, "m4aSongNumStart(songNum, isGBSEnabled);") != NULL,
              "PlayBGM, fanfares and sound effects pass the GB Sounds flag to m4a without touching standard playback");
    }
    if (pokemon != NULL)
    {
        Check(strstr(pokemon, "return MUS_HG_VS_WILD;") != NULL
           && strstr(pokemon, "return MUS_HG_VS_WILD_KANTO;") != NULL
           && strstr(pokemon, "return MUS_HG_VS_TRAINER;") != NULL
           && strstr(pokemon, "return MUS_HG_VS_TRAINER_KANTO;") != NULL
           && strstr(pokemon, "return MUS_HG_VS_GYM_LEADER;") != NULL
           && strstr(pokemon, "return MUS_HG_VS_GYM_LEADER_KANTO;") != NULL
           && strstr(pokemon, "return MUS_HG_VS_RIVAL;") != NULL
           && strstr(pokemon, "return MUS_HG_VS_CHAMPION;") != NULL
           && strstr(pokemon, "return MUS_HG_VS_ROCKET;") != NULL,
              "HnS wild, trainer, leader, rival, champion and Rocket battle IDs are all part of the correlation contract");
    }

    Check(ARRAY_COUNT(sTcgMusicTargets) == 51, "all 51 ported TCG GBS tracks are listed by the host audit");
    if (doc != NULL)
    {
        Check(strstr(doc, "ITEM_GB_PLAYER") != NULL
           && strstr(doc, "ITEM_GB_SOUNDS") != NULL
           && strstr(doc, "GB Sounds OFF") != NULL
           && strstr(doc, "GB Sounds ON") != NULL
           && strstr(doc, "gSongTable") != NULL
           && strstr(doc, "gGBSSongTable") != NULL,
              "correlation doc states the item-only GB Sounds contract and OFF/ON isolation");
    }

    if (songTable != NULL && gbsTable != NULL && tcgGbsTable != NULL)
    {
        Check(strstr(songTable, "song mus_hg_new_bark, MUSIC_PLAYER_BGM, 0") != NULL
           && (strstr(songTable, "mus_tcg_") == NULL || strstr(songTable, "mus_tcg_") >= tcgGbsTable)
           && (strstr(songTable, "song_gbs ") == NULL || strstr(songTable, "song_gbs ") >= gbsTable)
           && gbsBlock != NULL
           && strstr(gbsBlock, "mus_tcg_") == NULL
           && strstr(tcgGbsTable, "mus_tcg_") != NULL,
              "standard gSongTable entries are untouched; non-TCG gGBSSongTable has no TCG tracks; gTcgGBSSongTable holds the TCG mappings");
        Check(gbsBlock != NULL
           && CountSubstring(gbsBlock, ", gbs_") == 207
           && CountSubstring(tcgGbsTable, ", gbs_") == 0
           && CountSubstring(gbsBlock, ".4byte 0xFFFFFFFF") == 1
           && CountSubstring(tcgGbsTable, ".4byte 0xFFFFFFFF") == 1
           && strstr(tcgGbsTable, "song_gbs MUS_DUMMY,") == NULL
           && strstr(tcgGbsTable, "song_gbs MUS_NONE,") == NULL
           && strstr(tcgGbsTable, "song_gbs MUS_ROUTE118,") == NULL,
              "non-TCG gGBSSongTable keeps the original HnS GB Sounds mappings and gTcgGBSSongTable maps every entry to TCG GBS tracks");
    }
    else
    {
        Check(FALSE, "gGBSSongTable/gTcgGBSSongTable could not be partitioned for the standard-table isolation audit");
    }

    if (songTable != NULL && tcgGbsTable != NULL && doc != NULL)
    {
        const char *cursor = tcgGbsTable;
        int mappingCount = 0;
        int invalidCount = 0;

        while (cursor != NULL && *cursor != '\0')
        {
            const char *lineEnd = strchr(cursor, '\n');
            size_t lineLength = lineEnd ? (size_t)(lineEnd - cursor) : strlen(cursor);
            const char *trimmed = cursor;
            const char *trimmedEnd = cursor + lineLength;

            while (trimmed < trimmedEnd && (*trimmed == ' ' || *trimmed == '\t'))
                trimmed++;
            if (trimmedEnd - trimmed > 9 && strncmp(trimmed, "song_gbs ", 9) == 0)
            {
                char constantName[96];
                char headerName[96];
                char playerName[64];
                const char *p = trimmed + 9;
                const char *comma1 = strchr(p, ',');
                const char *comma2 = comma1 ? strchr(comma1 + 1, ',') : NULL;
                const char *comma3 = comma2 ? strchr(comma2 + 1, ',') : NULL;
                bool valid = TRUE;

                if (comma1 == NULL || comma2 == NULL || comma3 == NULL)
                {
                    valid = FALSE;
                }
                else
                {
                    size_t n;
                    const char *q;

                    n = (size_t)(comma1 - p);
                    if (n >= sizeof(constantName)) valid = FALSE;
                    else { memcpy(constantName, p, n); constantName[n] = '\0'; }

                    q = comma1 + 1;
                    while (*q == ' ') q++;
                    n = (size_t)(comma2 - q);
                    if (n >= sizeof(headerName)) valid = FALSE;
                    else { memcpy(headerName, q, n); headerName[n] = '\0'; }

                    q = comma2 + 1;
                    while (*q == ' ') q++;
                    n = (size_t)(comma3 - q);
                    if (n >= sizeof(playerName)) valid = FALSE;
                    else { memcpy(playerName, q, n); playerName[n] = '\0'; }
                }

                if (valid)
                {
                    size_t headerLength = strlen(headerName);
                    char path[256];
                    char *track;

                    if (strncmp(headerName, "gbs_", 4) == 0)
                    {
                        if (headerLength <= 7
                         || strcmp(headerName + headerLength - 7, "_Header") != 0)
                            valid = FALSE;
                    }
                    else if (strncmp(headerName, "mus_tcg_", 8) != 0
                     || headerLength <= 15
                     || strcmp(headerName + headerLength - 7, "_Header") != 0)
                    {
                        valid = FALSE;
                    }
                    else
                    {
                        headerName[headerLength - 7] = '\0';
                        snprintf(path, sizeof(path), "sound/songs/tcg/%s.s", headerName);
                        headerName[headerLength - 7] = '_';
                        track = ReadSourceFile(path);
                        if (track == NULL || strstr(track, headerName) == NULL)
                            valid = FALSE;
                        free(track);
                    }
                    if (!DocRowHasMapping(doc, constantName, headerName, playerName))
                        valid = FALSE;
                }
                mappingCount++;
                if (!valid)
                    invalidCount++;
            }
            cursor = lineEnd ? lineEnd + 1 : NULL;
        }
        Check(mappingCount == 397 && invalidCount == 0,
              "all 397 gTcgGBSSongTable entries link valid GB Sounds/TCG headers and match the exact docs correlation table");
        Check(CountDocMusicRows(doc) == mappingCount,
              "correlation doc has exactly one table row per gTcgGBSSongTable mapping");
    }

    if (tcgGbsTable != NULL && doc != NULL)
    {
        size_t i;
        bool allTargetsLinked = TRUE;

        for (i = 0; i < ARRAY_COUNT(sTcgMusicTargets); i++)
        {
            char header[128];
            char path[256];
            char *track;

            snprintf(header, sizeof(header), "mus_tcg_%s_Header", sTcgMusicTargets[i]);
            snprintf(path, sizeof(path), "sound/songs/tcg/mus_tcg_%s.s", sTcgMusicTargets[i]);
            track = ReadSourceFile(path);
            if (track == NULL
             || strstr(track, header) == NULL
             || strstr(tcgGbsTable, header) == NULL
             || strstr(doc, header) == NULL)
            {
                allTargetsLinked = FALSE;
            }
            free(track);
        }
        Check(allTargetsLinked, "every one of the 51 ported TCG GBS tracks has its header, build file, gTcgGBSSongTable link and doc row");
    }

    if (songTable != NULL)
    {
        size_t i;
        bool allExpected = TRUE;

        for (i = 0; i < ARRAY_COUNT(sExpectedMappings); i++)
        {
            if (!SongTableHasMapping(songTable, sExpectedMappings[i].constant, sExpectedMappings[i].header, sExpectedMappings[i].player))
                allExpected = FALSE;
            if (doc != NULL && !DocRowHasMapping(doc, sExpectedMappings[i].constant, sExpectedMappings[i].header, sExpectedMappings[i].player))
                allExpected = FALSE;
        }
        Check(allExpected, "core Johto/Kanto town, route, facility, encounter, battle, legendary, victory and fanfare mappings are exact in code and docs");
    }

    free(makefile);
    free(audioRules);
    free(gbsBlock);
    free(songTable);
    free(voiceGroups);
    free(gbsMacros);
    free(gbsHeader);
    free(gbsSource);
    free(gbsData);
    free(m4a);
    free(sound);
    free(itemUse);
    free(itemsData);
    free(pokemon);
    free(doc);
}

static void TestTcgPhase4CBattleAnimationsInHost(void)
{
    char *battleAnim = ReadSourceFile("src/battle_anim.c");
    char *battleAnimMons = ReadSourceFile("src/battle_anim_mons.c");
    char *battleAnimHeader = ReadSourceFile("include/battle_anim.h");
    char *gfxSfxUtil = ReadSourceFile("src/battle_gfx_sfx_util.c");

    Check(battleAnim != NULL && battleAnimMons != NULL && battleAnimHeader != NULL && gfxSfxUtil != NULL,
          "Phase 4C battle-animation sources are readable by the host harness");

    if (battleAnimMons != NULL)
    {
        Check(strstr(battleAnimMons, "u8 coordsIndex = (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL
           && strstr(battleAnimMons, "? (IsDoubleBattle() ? BATTLE_COORDS_DOUBLES : BATTLE_COORDS_SINGLES)") != NULL
           && strstr(battleAnimMons, ": GetBattlerCoordsIndex(battler);") != NULL
           && CountSubstring(battleAnimMons, "coordsIndex = (gBattleTypeFlags & BATTLE_TYPE_TCG)") >= 2
           && strstr(battleAnimMons, "sBattlerCoords[coordsIndex][position].x") != NULL
           && strstr(battleAnimMons, "sBattlerCoords[coordsIndex][position].y") != NULL
           && CountSubstring(battleAnimMons, "if ((u32)position >= MAX_BATTLERS_COUNT)") >= 2,
              "TCG animation coordinates use the TCG singles layout while vanilla/HnS 2v1 keeps GetBattlerCoordsIndex behavior");
        Check(strstr(battleAnimMons, "if (species >= NUM_SPECIES)\n        species = SPECIES_NONE;\n    species = SanitizeSpeciesId(species);") != NULL
           && strstr(battleAnimMons, "if (species >= NUM_SPECIES)\n                species = SPECIES_NONE;\n            species = SanitizeSpeciesId(species);") != NULL
           && strstr(battleAnimMons, "if (battler >= gBattlersCount || gBattlerPositions[battler] == B_POSITION_ABSENT)\n                species = SPECIES_NONE;") != NULL
           && strstr(battleAnimMons, "if (species >= NUM_SPECIES)\n                species = SPECIES_NONE;\n        }") != NULL
           && strstr(battleAnimMons, "if ((u32)position >= MAX_BATTLERS_COUNT)\n        position = IsOnPlayerSide(battler) ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT;") != NULL,
              "animation species/elevation/y-delta lookups defensively sanitize out-of-range, absent and recycled battlers");
    }

    if (battleAnim != NULL)
    {
        Check(strstr(battleAnim, "if (i < gBattlersCount && gBattlerPositions[i] != B_POSITION_ABSENT)") != NULL
           && strstr(battleAnim, "if (species >= NUM_SPECIES)\n                species = SPECIES_NONE;\n            gAnimBattlerSpecies[i] = species;") != NULL
           && strstr(battleAnim, "if (animId >= NUM_B_ANIMS_GENERAL || sBattleAnims_General[animId] == NULL)") != NULL
           && strstr(battleAnim, "animId = B_ANIM_STATS_CHANGE;") != NULL
           && strstr(battleAnim, "BattleAnim_ClearMonBgTasks();") != NULL
           && strstr(battleAnim, "void BattleAnim_ResetAll(void)") != NULL
           && strstr(battleAnim, "void BattleAnim_AbortAll(void)") != NULL
           && strstr(battleAnim, "bool32 IsBattleAnimScriptIdle(void)") != NULL,
              "TCG animation cache, general-animation fallback and completion/reset cleanup are guarded and present");
        Check(strstr(battleAnim, "gAnimVisualTaskCount++;\n    taskFunc(taskId);") != NULL
           && strstr(battleAnim, "gAnimVisualTaskCount++;\n        taskFunc(taskId);") != NULL
           && strstr(battleAnim, "gAnimVisualTaskCount++;\n    if (CreateSpriteAndAnimate(") != NULL
           && strstr(battleAnim, "gAnimVisualTaskCount++;\n        if (CreateSpriteAndAnimate(") != NULL,
              "visual counters are incremented before synchronous animation callbacks so self-destroying level-up tasks finish cleanly");
    }
    if (battleAnimHeader != NULL)
    {
        Check(strstr(battleAnimHeader, "void BattleAnim_ResetAll(void);") != NULL
           && strstr(battleAnimHeader, "void BattleAnim_AbortAll(void);") != NULL
           && strstr(battleAnimHeader, "bool32 IsBattleAnimScriptIdle(void);") != NULL
           && strstr(battleAnimHeader, "void BattleAnim_ClearMonBgTasks(void);") != NULL
           && strstr(battleAnimHeader, "void BattleAnim_CancelCompletionTasks(void);") != NULL,
              "battle animation cleanup APIs are exported in include/battle_anim.h");
    }
    if (gfxSfxUtil != NULL)
    {
        Check(strstr(gfxSfxUtil, "void BattleAnim_CancelCompletionTasks(void)") != NULL,
              "BattleAnim_CancelCompletionTasks completion cleanup is implemented for animation aborts");
        Check(CountSubstring(gfxSfxUtil, "if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || gAnimScriptActive)\n        gAnimScriptCallback();") == 2
           && strstr(gfxSfxUtil, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n     && (taskId >= NUM_TASKS || !gTasks[taskId].isActive || gTasks[taskId].func != Task_ClearBitWhenBattleTableAnimDone))") != NULL
           && strstr(gfxSfxUtil, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n     && (taskId >= NUM_TASKS || !gTasks[taskId].isActive\n      || gTasks[taskId].func != Task_ClearBitWhenSpecialAnimDone))") != NULL,
              "table/special animation tasks keep master's unconditional callback and task handling outside TCG while guarding them in TCG mode");
    }

    free(battleAnim);
    free(battleAnimMons);
    free(battleAnimHeader);
    free(gfxSfxUtil);
}

#define HNS_THEMATIC_DECK_COUNT 215
#define HNS_BASE_CARD_MAX 431

struct HnsHostCard
{
    u16 cardId;
    u8 cardType;
    char species[48];
    char preEvo[48];
};

struct HnsHostDeck
{
    char name[32];
    u16 cards[DECK_SIZE];
};

static struct HnsHostCard sHnsHostCards[NUM_TCG_CARDS + 1];
static struct HnsHostDeck sHnsHostDecks[HNS_THEMATIC_DECK_COUNT];
static char sHnsSeenMissing[220][48];

static bool HnsCopyField(const char *start, const char *end, const char *key, char *out, size_t outSize)
{
    const char *pos = strstr(start, key);
    size_t len = 0;

    if (pos == NULL || pos >= end)
        return FALSE;
    pos += strlen(key);
    while (pos < end && (*pos == ' ' || *pos == '\t'))
        pos++;
    while (pos < end && *pos != ',' && *pos != '\n' && *pos != '\r' && *pos != '}'
        && len + 1 < outSize)
    {
        out[len++] = *pos++;
    }
    while (len > 0 && (out[len - 1] == ' ' || out[len - 1] == '\t'))
        len--;
    out[len] = '\0';
    return len > 0;
}

static u8 HnsCardTypeFromName(const char *name)
{
    if (strcmp(name, "CARD_TYPE_POKEMON_BASIC") == 0)
        return CARD_TYPE_POKEMON_BASIC;
    if (strcmp(name, "CARD_TYPE_POKEMON_STAGE1") == 0)
        return CARD_TYPE_POKEMON_STAGE1;
    if (strcmp(name, "CARD_TYPE_POKEMON_STAGE2") == 0)
        return CARD_TYPE_POKEMON_STAGE2;
    if (strcmp(name, "CARD_TYPE_TRAINER_ITEM") == 0)
        return CARD_TYPE_TRAINER_ITEM;
    if (strcmp(name, "CARD_TYPE_TRAINER_SUPPORTER") == 0)
        return CARD_TYPE_TRAINER_SUPPORTER;
    return 0xFF;
}

static int HnsParseCards(const char *text)
{
    const char *p = text;
    int count = 0;

    memset(sHnsHostCards, 0, sizeof(sHnsHostCards));
    while ((p = strstr(p, "\n    [")) != NULL)
    {
        const char *q = p + 6;
        const char *limit;
        char *endp;
        long cardId;

        if (*q < '0' || *q > '9')
        {
            p = q;
            continue;
        }
        cardId = strtol(q, &endp, 10);
        if (strncmp(endp, "] = {\n", 6) != 0)
        {
            p = q;
            continue;
        }
        limit = strstr(endp + 6, "\n    },");
        if (limit == NULL)
            break;
        if (cardId >= 1 && cardId <= NUM_TCG_CARDS)
        {
            struct HnsHostCard *card = &sHnsHostCards[cardId];
            char typeName[48];

            card->cardId = (u16)cardId;
            if (!HnsCopyField(endp + 6, limit, ".species = ", card->species, sizeof(card->species))
             || !HnsCopyField(endp + 6, limit, ".cardType = ", typeName, sizeof(typeName))
             || !HnsCopyField(endp + 6, limit, ".preEvoSpecies = ", card->preEvo, sizeof(card->preEvo)))
                return -1;
            card->cardType = HnsCardTypeFromName(typeName);
            if (card->cardType == 0xFF)
                return -1;
            count++;
        }
        p = limit + 6;
    }
    return count;
}

static int HnsParseThematicDecks(const char *text)
{
    const char *section = strstr(text, "const struct TcgDeck gThematicDecks");
    const char *p;
    int count = 0;

    memset(sHnsHostDecks, 0, sizeof(sHnsHostDecks));
    if (section == NULL)
        return 0;
    p = section;
    while (count < HNS_THEMATIC_DECK_COUNT && (p = strstr(p, ".name = _(\"")) != NULL)
    {
        const char *nameStart = p + strlen(".name = _(\"");
        const char *nameEnd = strstr(nameStart, "\")");
        const char *cardsKey;
        const char *cardsStart;
        const char *cardsEnd;
        const char *cursor;
        size_t nameLen;
        int cardCount = 0;

        if (nameEnd == NULL)
            return -1;
        nameLen = (size_t)(nameEnd - nameStart);
        if (nameLen >= sizeof(sHnsHostDecks[count].name))
            nameLen = sizeof(sHnsHostDecks[count].name) - 1;
        memcpy(sHnsHostDecks[count].name, nameStart, nameLen);
        sHnsHostDecks[count].name[nameLen] = '\0';

        cardsKey = strstr(nameEnd, ".cards = {");
        if (cardsKey == NULL)
            return -1;
        cardsStart = strchr(cardsKey, '{');
        if (cardsStart == NULL)
            return -1;
        cardsStart++;
        cardsEnd = strchr(cardsStart, '}');
        if (cardsEnd == NULL)
            return -1;

        cursor = cardsStart;
        while (cursor < cardsEnd && cardCount < DECK_SIZE)
        {
            char *endp;
            long value;

            while (cursor < cardsEnd
                && (*cursor == ' ' || *cursor == '\t' || *cursor == ',' || *cursor == '\n' || *cursor == '\r'))
                cursor++;
            if (cursor >= cardsEnd)
                break;
            value = strtol(cursor, &endp, 10);
            if (endp == cursor)
                return -1;
            sHnsHostDecks[count].cards[cardCount++] = (u16)value;
            cursor = endp;
        }
        if (cardCount != DECK_SIZE)
            return -1;
        count++;
        p = cardsEnd + 1;
    }
    return count;
}

static bool HnsDeckHasSpeciesType(const struct HnsHostDeck *deck, u8 cardType, const char *species)
{
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cardId = deck->cards[i];
        const struct HnsHostCard *card;

        if (cardId == 0 || cardId > HNS_BASE_CARD_MAX)
            continue;
        card = &sHnsHostCards[cardId];
        if (card->cardType == cardType && strcmp(card->species, species) == 0)
            return TRUE;
    }
    return FALSE;
}

static bool HnsValidateThematicDeck(const struct HnsHostDeck *deck)
{
    u32 total = 0;
    bool hasBasic = FALSE;

    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cardId = deck->cards[i];
        const struct HnsHostCard *card;
        u32 sameCard = 0;
        u32 sameSpecies = 0;
        bool hasSpecies;

        if (cardId == 0 || cardId > HNS_BASE_CARD_MAX)
            return FALSE;
        card = &sHnsHostCards[cardId];
        hasSpecies = strcmp(card->species, "SPECIES_NONE") != 0;
        total++;
        if (card->cardType == CARD_TYPE_POKEMON_BASIC && hasSpecies
            && cardId != CARD_MYSTERIOUS_FOSSIL)
            hasBasic = TRUE;
        for (u32 j = 0; j < DECK_SIZE; j++)
        {
            u16 otherId = deck->cards[j];

            if (otherId == cardId)
                sameCard++;
            if (otherId >= 1 && otherId <= HNS_BASE_CARD_MAX && hasSpecies
                && strcmp(sHnsHostCards[otherId].species, card->species) == 0)
                sameSpecies++;
        }
        if (sameCard > 2 || (hasSpecies && sameSpecies > 2))
            return FALSE;
    }
    if (total != DECK_SIZE || !hasBasic)
        return FALSE;

    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        const struct HnsHostCard *card = &sHnsHostCards[deck->cards[i]];

        if (card->cardType == CARD_TYPE_POKEMON_STAGE1)
        {
            if (!HnsDeckHasSpeciesType(deck, CARD_TYPE_POKEMON_BASIC, card->preEvo))
                return FALSE;
        }
        else if (card->cardType == CARD_TYPE_POKEMON_STAGE2)
        {
            bool hasStage1 = FALSE;
            bool hasStage1Basic = FALSE;

            for (u32 j = 0; j < DECK_SIZE && !hasStage1; j++)
            {
                const struct HnsHostCard *stage1 = &sHnsHostCards[deck->cards[j]];

                if (stage1->cardType == CARD_TYPE_POKEMON_STAGE1
                    && strcmp(stage1->species, card->preEvo) == 0)
                {
                    hasStage1 = TRUE;
                    hasStage1Basic = HnsDeckHasSpeciesType(
                        deck, CARD_TYPE_POKEMON_BASIC, stage1->preEvo);
                }
            }
            if (!hasStage1 || !hasStage1Basic)
                return FALSE;
        }
    }
    return TRUE;
}

static bool HnsCardSpeciesExists(const char *species, bool baseOnly)
{
    int maxId = baseOnly ? HNS_BASE_CARD_MAX : NUM_TCG_CARDS;

    for (int id = 1; id <= maxId; id++)
    {
        if (strcmp(sHnsHostCards[id].species, species) == 0)
            return TRUE;
    }
    return FALSE;
}

static bool HnsIsRequiredCuratedClass(const char *className)
{
    static const char *const classes[] = {
        "Leader Hns",
        "Leader Kanto Hns",
        "Elite Four Hns",
        "Champion Hns",
        "Rival Hns",
        "Rocket Admin Hns",
        "Pkmn Trainer 1 Hns",
        "Professor Hns",
    };

    for (size_t i = 0; i < sizeof(classes) / sizeof(classes[0]); i++)
    {
        if (strcmp(className, classes[i]) == 0)
            return TRUE;
    }
    return FALSE;
}

static void TestTcgPhase5HnsTrainerDecksInHost(void)
{
    char *header = ReadSourceFile("src/data/trainer_tcg_decks_hns.h");
    char *cardsText = ReadSourceFile("src/data/tcg_cards.h");
    char *decksText = ReadSourceFile("src/data/tcg_decks.h");
    char *manifest = ReadSourceFile("tools/hns_deck_assignment.tsv");
    char *tcg = ReadSourceFile("src/tcg.c");
    char *frlgMap = ReadSourceFile("src/data/trainer_tcg_decks.h");
    char *frlgVariants = ReadSourceFile("src/data/trainer_variant_decks.h");
    int curatedCount = 0;
    int thematicCount = 0;
    int hashCount = 0;
    int mapReferencedCount = 0;
    int specialCuratedRows = 0;
    int substitutionPairs = 0;
    int distinctMissing = 0;
    int manifestRows = 0;
    int legalDecks = 0;
    int usedDeckCount = 0;
    bool usedDecks[HNS_THEMATIC_DECK_COUNT] = {0};

    Check(header != NULL && cardsText != NULL && decksText != NULL && manifest != NULL && tcg != NULL
       && frlgMap != NULL && frlgVariants != NULL,
          "Phase 5 HnS deck sources and generated table are readable by the host harness");
    if (header == NULL || cardsText == NULL || decksText == NULL || manifest == NULL || tcg == NULL
     || frlgMap == NULL || frlgVariants == NULL)
    {
        free(header); free(cardsText); free(decksText); free(manifest); free(tcg);
        free(frlgMap); free(frlgVariants);
        return;
    }

    Check(CountSubstring(header, "#if IS_HNS\n") == 1
       && CountSubstring(header, "#endif // IS_HNS\n") == 1
       && strstr(header, "#include \"constants/opponents_hns.h\"") != NULL
       && strstr(header, "const u16 gTrainerToDeckMapHns[TRAINERS_COUNT_HNS] = {") != NULL
       && strstr(header, "const struct TcgDeck gTrainerVariantDecksHns[TRAINERS_COUNT_HNS] = {") != NULL,
          "HnS deck tables are generated and isolated under #if IS_HNS");
    Check(CountSubstring(header, "#if IS_HNS\n") == 1
       && strstr(header, "#ifndef GUARD_DATA_TRAINER_TCG_DECKS_HNS_H") != NULL
       && strstr(header, "#endif // GUARD_DATA_TRAINER_TCG_DECKS_HNS_H") != NULL,
          "HnS deck table has its own include guard");
    Check(CountSubstring(frlgMap, "const u16 gTrainerToDeckMap[624] = {") == 1
       && CountSubstring(frlgVariants, "const struct TcgDeck gTrainerVariantDecks[624] = {") == 1,
          "FRLG trainer deck tables remain 624-entry files untouched by the HnS generator");

    Check(sizeof(gTrainerToDeckMapHns) / sizeof(gTrainerToDeckMapHns[0]) == TRAINERS_COUNT_HNS
       && sizeof(gTrainerVariantDecksHns) / sizeof(gTrainerVariantDecksHns[0]) == TRAINERS_COUNT_HNS
       && TRAINERS_COUNT_HNS == 653,
          "HnS tables compile in host with exactly 653 trainer entries");
    {
        bool32 victoriaHasSentret = FALSE;
        bool32 victoriaHasFurret = FALSE;

        for (u32 i = 0; i < DECK_SIZE; i++)
        {
            if (gTrainerVariantDecksHns[TRAINER_VICTORIA_HNS].cards[i] == CARD_SENTRET)
                victoriaHasSentret = TRUE;
            if (gTrainerVariantDecksHns[TRAINER_VICTORIA_HNS].cards[i] == CARD_FURRET)
                victoriaHasFurret = TRUE;
        }
        Check(victoriaHasSentret && victoriaHasFurret,
              "HnS trainer decks substitute the party species' own surrogate cards");
    }
    Check(gTrainerToDeckMapHns[TRAINER_NONE] < HNS_THEMATIC_DECK_COUNT
       && gTrainerToDeckMapHns[330] < HNS_THEMATIC_DECK_COUNT,
          "TRAINER_NONE and retired slot 330 still map to legal decks");
    for (u32 id = 0; id < TRAINERS_COUNT_HNS; id++)
    {
        if (gTrainerToDeckMapHns[id] >= HNS_THEMATIC_DECK_COUNT)
        {
            Check(FALSE, "every HnS trainer ID maps to a thematic deck index in range");
            break;
        }
        if (!usedDecks[gTrainerToDeckMapHns[id]])
        {
            usedDecks[gTrainerToDeckMapHns[id]] = TRUE;
            usedDeckCount++;
        }
    }
    Check(usedDeckCount > 0, "HnS assignments use the thematic deck pool");
    Check(gTrainerToDeckMapHns[TRAINER_SAWYER_1_HNS] == 124
       && gTrainerToDeckMapHns[TRAINER_ROSS_HNS] == 41
       && gTrainerToDeckMapHns[TRAINER_MITCH_HNS] == 50,
          "generic HnS trainer assignments match the deterministic manifest pool");
    Check(gTrainerToDeckMapHns[TRAINER_FALKNER_1_HNS] == 199
       && gTrainerToDeckMapHns[TRAINER_FALKNER_2_HNS] == 30
       && gTrainerToDeckMapHns[TRAINER_BUGSY_1_HNS] == 106
       && gTrainerToDeckMapHns[TRAINER_WHITNEY_1_HNS] == 212
       && gTrainerToDeckMapHns[TRAINER_MORTY_1_HNS] == 26
       && gTrainerToDeckMapHns[TRAINER_PRYCE_1_HNS] == 22
       && gTrainerToDeckMapHns[TRAINER_JASMINE_1_HNS] == 10
       && gTrainerToDeckMapHns[TRAINER_CHUCK_1_HNS] == 25
       && gTrainerToDeckMapHns[TRAINER_CLAIR_1_HNS] == 29,
          "Johto Gym Leaders receive curated thematic decks");
    Check(gTrainerToDeckMapHns[TRAINER_BROCK_HNS] == 10
       && gTrainerToDeckMapHns[TRAINER_MISTY_HNS] == 5
       && gTrainerToDeckMapHns[TRAINER_LTSURGE_HNS] == 8
       && gTrainerToDeckMapHns[TRAINER_ERIKA_HNS] == 6
       && gTrainerToDeckMapHns[TRAINER_SABRINA_HNS] == 14
       && gTrainerToDeckMapHns[TRAINER_JANINE_HNS] == 13
       && gTrainerToDeckMapHns[TRAINER_BLAINE_HNS] == 3
       && gTrainerToDeckMapHns[TRAINER_BLUE_HNS] == 21,
          "Kanto Gym Leaders receive curated thematic decks");
    Check(gTrainerToDeckMapHns[TRAINER_WILL_1_HNS] == 58
       && gTrainerToDeckMapHns[TRAINER_BRUNO_1_HNS] == 24
       && gTrainerToDeckMapHns[TRAINER_KAREN_1_HNS] == 17
       && gTrainerToDeckMapHns[TRAINER_KOGA_1_HNS] == 12
       && gTrainerToDeckMapHns[TRAINER_LANCE_1_HNS] == 28
       && gTrainerToDeckMapHns[TRAINER_LANCE_2_HNS] == 29
       && gTrainerToDeckMapHns[TRAINER_LANCE_POSTOBC_HNS] == 177,
          "Elite Four and Champion receive curated signature decks");
    Check(gTrainerToDeckMapHns[TRAINER_RIVAL_CHIKORITA_1_HNS] == 0
       && gTrainerToDeckMapHns[TRAINER_RIVAL_CYNDAQUIL_1_HNS] == 2
       && gTrainerToDeckMapHns[TRAINER_RIVAL_TOTODILE_1_HNS] == 4
       && gTrainerToDeckMapHns[TRAINER_RIVAL_TOTODILE_7_HNS] == 163
       && gTrainerToDeckMapHns[TRAINER_GIOVANNI_HNS] == 16
       && gTrainerToDeckMapHns[TRAINER_RED_HNS] == 55
       && gTrainerToDeckMapHns[TRAINER_SAMSON_OAK_HNS] == 6
       && gTrainerToDeckMapHns[TRAINER_BROCK_POSTOBC_HNS] == 67
       && gTrainerToDeckMapHns[TRAINER_BLUE_POSTOBC_HNS] == 21
       && gTrainerToDeckMapHns[TRAINER_RED_POSTOBC_HNS] == 30,
          "Rivals, Rocket Admins, special trainers and post-OBC IDs are curated");

    {
        int parsedCards = HnsParseCards(cardsText);
        int parsedDecks = HnsParseThematicDecks(decksText);

        Check(parsedCards == NUM_TCG_CARDS, "Phase 5 host parser reads all catalog cards");
        Check(parsedDecks == HNS_THEMATIC_DECK_COUNT,
              "Phase 5 host parser reads all 215 legal thematic decks");
        if (parsedCards == NUM_TCG_CARDS && parsedDecks == HNS_THEMATIC_DECK_COUNT)
        {
            bool allDecksLegal = TRUE;

            for (int i = 0; i < HNS_THEMATIC_DECK_COUNT; i++)
            {
                if (!HnsValidateThematicDeck(&sHnsHostDecks[i]))
                {
                    allDecksLegal = FALSE;
                    break;
                }
                legalDecks++;
            }
            Check(allDecksLegal && legalDecks == HNS_THEMATIC_DECK_COUNT,
                  "100% of thematic/HnS decks are legal (20 cards, copy/species limits, Basic, evolution chain, base IDs)");
            Check(sHnsHostDecks[gTrainerToDeckMapHns[TRAINER_BROCK_HNS]].cards[0] != 0
               && strstr(sHnsHostDecks[gTrainerToDeckMapHns[TRAINER_BROCK_HNS]].name, "Brock Rock") != NULL
               && strstr(sHnsHostDecks[gTrainerToDeckMapHns[TRAINER_LANCE_1_HNS]].name, "Lance Dragon") != NULL
               && strstr(sHnsHostDecks[gTrainerToDeckMapHns[TRAINER_SAMSON_OAK_HNS]].name, "Erika Perfume") != NULL,
                  "curated HnS deck indices resolve to the expected named decks");
        }
    }

    {
        const char *expectedHeader =
            "trainer_id\ttrainer_const\ttrainer_class\tdeck_index\tdeck_name\tsource\tscore\tmap_referenced\tsubstitutions\n";
        const char *line;
        size_t headerLen = strlen(expectedHeader);

        Check(strncmp(manifest, expectedHeader, headerLen) == 0
           && manifest[headerLen - 1] == '\n',
              "HnS manifest has the audited TSV schema");
        line = strchr(manifest, '\n');
        line = line ? line + 1 : NULL;
        while (line != NULL && *line != '\0')
        {
            const char *newline = strchr(line, '\n');
            size_t length = newline ? (size_t)(newline - line) : strlen(line);
            char buffer[2048];
            char *fields[10];
            int fieldCount = 0;
            char *cursor;

            if (length == 0)
                break;
            if (length >= sizeof(buffer))
            {
                Check(FALSE, "HnS manifest line fits host audit buffer");
                break;
            }
            memcpy(buffer, line, length);
            buffer[length] = '\0';
            if (length > 0 && buffer[length - 1] == '\r')
                buffer[length - 1] = '\0';

            fields[fieldCount++] = buffer;
            cursor = buffer;
            while (fieldCount < 10)
            {
                char *tab = strchr(cursor, '\t');

                if (tab == NULL)
                    break;
                *tab = '\0';
                cursor = tab + 1;
                fields[fieldCount++] = cursor;
            }
            if (fieldCount != 9)
            {
                Check(FALSE, "every HnS manifest row has 9 tab-separated fields");
                break;
            }

            {
                long rowId = strtol(fields[0], NULL, 10);
                long deckIndex = strtol(fields[3], NULL, 10);
                long score = strtol(fields[6], NULL, 10);
                bool specialClass = HnsIsRequiredCuratedClass(fields[2]);
                const char *source = fields[5];

                if (rowId != manifestRows || rowId < 0 || rowId >= TRAINERS_COUNT_HNS)
                    Check(FALSE, "HnS manifest trainer IDs are complete and sorted 0..652");
                if (deckIndex != gTrainerToDeckMapHns[rowId]
                    || deckIndex < 0 || deckIndex >= HNS_THEMATIC_DECK_COUNT
                    || strcmp(fields[4], sHnsHostDecks[deckIndex].name) != 0)
                    Check(FALSE, "manifest deck index/name matches the generated HnS table");
                if (strcmp(source, "curated") == 0)
                {
                    curatedCount++;
                    if (score <= 0)
                        Check(FALSE, "curated HnS decks have positive thematic affinity");
                }
                else if (strcmp(source, "thematic") == 0)
                {
                    thematicCount++;
                    if (score <= 0)
                        Check(FALSE, "thematic HnS decks have positive affinity score");
                }
                else if (strcmp(source, "hash") == 0)
                {
                    hashCount++;
                }
                else
                {
                    Check(FALSE, "HnS deck selection source is curated/thematic/hash");
                }

                if (strcmp(fields[7], "yes") == 0)
                    mapReferencedCount++;
                else if (strcmp(fields[7], "no") != 0)
                    Check(FALSE, "manifest map_referenced is yes/no");

                if (rowId == 0)
                {
                    if (strcmp(fields[1], "TRAINER_NONE") != 0 || strcmp(fields[2], "-") != 0)
                        Check(FALSE, "TRAINER_NONE manifest row is labelled as the debug fallback");
                }
                else if (rowId == 330)
                {
                    if (strcmp(fields[1], "-") != 0 || strcmp(fields[2], "-") != 0)
                        Check(FALSE, "retired HnS slot 330 manifest row has no trainer constant/class");
                }
                else
                {
                    size_t constLen = strlen(fields[1]);

                    if (strncmp(fields[1], "TRAINER_", 8) != 0
                        || constLen < 12
                        || strcmp(fields[1] + constLen - 4, "_HNS") != 0
                        || strcmp(fields[2], "-") == 0)
                        Check(FALSE, "every real HnS manifest row names its HNS trainer constant and class");
                }

                if (specialClass)
                {
                    specialCuratedRows++;
                    if (strcmp(source, "curated") != 0)
                        Check(FALSE, "all required boss/rival/leader/E4/champion classes are curated");
                }

                if (strcmp(fields[8], "-") != 0)
                {
                    char subBuffer[768];
                    char *token;

                    if (strlen(fields[8]) >= sizeof(subBuffer))
                    {
                        Check(FALSE, "HnS manifest substitution list fits audit buffer");
                    }
                    else
                    {
                        strcpy(subBuffer, fields[8]);
                        token = subBuffer;
                        while (token != NULL && *token != '\0')
                        {
                            char *bar = strchr(token, '|');
                            char *arrow;
                            const char *missing;
                            const char *fallback;

                            if (bar != NULL)
                                *bar = '\0';
                            arrow = strstr(token, "->");
                            if (arrow == NULL)
                            {
                                Check(FALSE, "HnS manifest substitutions use MISSING->FALLBACK");
                                break;
                            }
                            *arrow = '\0';
                            missing = token;
                            fallback = arrow + 2;
                            {
                                char expectedCardConst[96];

                                snprintf(expectedCardConst, sizeof(expectedCardConst),
                                         "CARD_%s", missing + strlen("SPECIES_"));
                                if (strncmp(missing, "SPECIES_", 8) != 0
                                    || strcmp(fallback, expectedCardConst) != 0
                                    || !HnsCardSpeciesExists(missing, FALSE))
                                {
                                    Check(FALSE, "HnS substitution maps a species to its own surrogate card constant");
                                }
                            }
                            substitutionPairs++;
                            {
                                int seenIndex = -1;

                                for (int i = 0; i < distinctMissing; i++)
                                {
                                    if (strcmp(sHnsSeenMissing[i], missing) == 0)
                                    {
                                        seenIndex = i;
                                        break;
                                    }
                                }
                                if (seenIndex < 0 && distinctMissing < 220)
                                    strcpy(sHnsSeenMissing[distinctMissing++], missing);
                            }
                            token = bar ? bar + 1 : NULL;
                        }
                    }
                }
            }
            manifestRows++;
            line = newline ? newline + 1 : NULL;
        }
        Check(manifestRows == TRAINERS_COUNT_HNS,
              "HnS manifest contains one audited row for each of the 653 trainer IDs");
        Check(curatedCount == 110 && thematicCount == 541 && hashCount == 2,
              "HnS assignment source counts are curated=110, thematic=541, hash=2");
        Check(specialCuratedRows == 100,
              "all 100 boss/rival/Gym Leader/Elite Four/Champion trainer rows use curated decks");
        Check(mapReferencedCount == 477,
              "all 477 map/script-referenced HnS trainers are covered by legal non-empty decks");
        Check(substitutionPairs == 709 && distinctMissing == 192,
              "all 192 surrogate species substitutions (709 trainer rows) are audited in the manifest");
        Check(strstr(manifest, "SPECIES_CHIKORITA->CARD_CHIKORITA") != NULL
           && strstr(manifest, "SPECIES_DUNSPARCE->CARD_DUNSPARCE") != NULL
           && strstr(manifest, "SPECIES_DUDUNSPARCE->CARD_DUDUNSPARCE") != NULL
           && strstr(manifest, "SPECIES_UMBREON->CARD_UMBREON") != NULL,
              "manifest records representative Gen 2+/alternate-form species own-card substitutions");
    }

    Check(strstr(tcg, "#if IS_HNS\n#include \"data/trainer_tcg_decks_hns.h\"\n#endif") != NULL,
          "src/tcg.c includes the HnS table only under #if IS_HNS");
    Check(strstr(tcg, "if (trainerId < TRAINERS_COUNT_HNS)\n        chosen = &gTrainerVariantDecksHns[trainerId];") != NULL
       && strstr(tcg, "#else\n    // Every FRLG trainer has its own unique 20-card variant deck.") != NULL
       && strstr(tcg, "if (trainerId < 624)\n        chosen = &gTrainerVariantDecks[gTrainerToDeckMap[trainerId]];") != NULL,
          "BuildTemporaryTrainerDeck uses the HnS variant decks only under IS_HNS and preserves the FRLG variant path");
    Check(strstr(tcg, "#if IS_HNS\n    switch (trainerId)\n    {\n    case TRAINER_FALKNER_1_HNS:") != NULL
       && strstr(tcg, "case TRAINER_BROCK_HNS:\n    case TRAINER_BROCK_POSTOBC_HNS:\n        deckIndex = 10;") != NULL
       && strstr(tcg, "case TRAINER_RIVAL_TOTODILE_6_HNS:\n    case TRAINER_RIVAL_TOTODILE_7_HNS:\n        deckIndex = 20;") != NULL
       && strstr(tcg, "#else\n    switch (trainerId)\n    {\n    case TRAINER_LEADER_BROCK:") != NULL
       && strstr(tcg, "#endif // IS_HNS\n\n    if (deckIndex < MAX_DEFAULT_DECKS)") != NULL,
          "UnlockGymLeaderDeck unlocks HnS leader decks under IS_HNS without altering the FRLG switch");

    free(header);
    free(cardsText);
    free(decksText);
    free(manifest);
    free(tcg);
    free(frlgMap);
    free(frlgVariants);
}

static void TestTcgPhase6HnsStarterAndWorldInHost(void)
{
    char *worldSrc = ReadSourceFile("src/tcg_world.c");
    char *worldHeader = ReadSourceFile("src/data/tcg_hns_world.h");
    char *storySrc = ReadSourceFile("src/tcg_hns_story.c");
    char *tcgSrc = ReadSourceFile("src/tcg.c");
    char *tcgSaveSrc = ReadSourceFile("src/tcg_save.c");
    char *labSrc = ReadSourceFile("data/maps/NewBarkTown_Lab_hns/scripts.inc");
    char *sharedSrc = ReadSourceFile("data/scripts/tcg_hns.inc");
    char *nurseScript = ReadSourceFile("data/scripts/pkmn_center_nurse.inc");
    char *eventScripts = ReadSourceFile("data/event_scripts.s");
    char *globalH = ReadSourceFile("include/global.h");
    char *shopSrc = ReadSourceFile("src/shop.c");
    char *scriptMenuH = ReadSourceFile("src/data/script_menu.h");
    char *scriptMenuConstH = ReadSourceFile("include/constants/script_menu.h");
    u32 progress;
    u16 cardsA[5], cardsB[5], cardsTiny[2];
    u32 seedA = 12345, seedB = 12345, seedTiny = 777;
    u8 countA, countB, countTiny;
    int packCards = 0;
    int shopCards = 0;
    bool uniqueGymDecks[MAX_DEFAULT_DECKS] = {0};
    static const char *const packSets = "ABFLMPRS";
    static const char *const gymFiles[] = {
        "data/maps/VioletCity_Gym_hns/scripts.inc",
        "data/maps/AzaleaTown_Gym_hns/scripts.inc",
        "data/maps/GoldenrodCity_Gym_hns/scripts.inc",
        "data/maps/EcruteakCity_Gym_hns/scripts.inc",
        "data/maps/CianwoodGym_hns/scripts.inc",
        "data/maps/OlivineCity_Gym_hns/scripts.inc",
        "data/maps/MahoganyTown_Gym_hns/scripts.inc",
        "data/maps/BlackthornCity_Gym_hns/scripts.inc",
        "data/maps/PewterCity_Gym_hns/scripts.inc",
        "data/maps/CeruleanCity_Gym_hns/scripts.inc",
        "data/maps/VermilionCity_Gym_hns/scripts.inc",
        "data/maps/CeladonCity_Gym_hns/scripts.inc",
        "data/maps/FuchsiaCity_Gym_hns/scripts.inc",
        "data/maps/SaffronCity_Gym_hns/scripts.inc",
        "data/maps/SeafoamIslands_Gym_hns/scripts.inc",
        "data/maps/ViridianCity_Gym_hns/scripts.inc",
    };
    static const char *const npcFiles[] = {
        "data/maps/CherrygroveCity_PokemonCenter_hns/scripts.inc",
        "data/maps/VioletCity_PokemonCenter_hns/scripts.inc",
        "data/maps/AzaleaTown_PokemonCenter_hns/scripts.inc",
        "data/maps/GoldenrodCity_DepartmentStore_1F_hns/scripts.inc",
        "data/maps/EcruteakCity_PokemonCenter_hns/scripts.inc",
        "data/maps/OlivineCity_PokemonCenter_hns/scripts.inc",
        "data/maps/CianwoodPokecenter_hns/scripts.inc",
        "data/maps/MahoganyTown_PokemonCenter_hns/scripts.inc",
        "data/maps/BlackthornCity_PokemonCenter_hns/scripts.inc",
        "data/maps/PalletTown_Lab_hns/scripts.inc",
        "data/maps/PewterCity_PokemonCenter_hns/scripts.inc",
        "data/maps/CeruleanCity_PokemonCenter_hns/scripts.inc",
        "data/maps/VermilionCity_PokemonCenter_hns/scripts.inc",
        "data/maps/CeladonCity_PokemonCenter_hns/scripts.inc",
        "data/maps/FuchsiaCity_PokemonCenter_hns/scripts.inc",
        "data/maps/SaffronCity_PokemonCenter_hns/scripts.inc",
        "data/maps/LavenderTown_PokemonCenter_hns/scripts.inc",
        "data/maps/CinnabarIsland_PokemonCenter_hns/scripts.inc",
        "data/maps/ViridianCity_PokemonCenter_hns/scripts.inc",
        "data/maps/IndigoPlateau_PokemonCenter_hns/scripts.inc",
        "data/maps/VioletCity_Mart_hns/scripts.inc",
        "data/maps/AzaleaTown_Mart_hns/scripts.inc",
        "data/maps/PewterCity_Mart_hns/scripts.inc",
        "data/maps/CeruleanCity_Mart_hns/scripts.inc",
    };
    static const char *const untouchedScripts[] = {
        "data/maps/PalletTown_ProfessorOaksLab_Frlg/scripts.inc",
        "data/maps/LittlerootTown_ProfessorBirchsLab/scripts.inc",
        "data/scripts/pc.inc",
    };

    Check(worldSrc != NULL && worldHeader != NULL && storySrc != NULL && tcgSrc != NULL
       && tcgSaveSrc != NULL && labSrc != NULL && sharedSrc != NULL && nurseScript != NULL
       && eventScripts != NULL && globalH != NULL && shopSrc != NULL
       && scriptMenuH != NULL && scriptMenuConstH != NULL,
          "Phase 6 HnS TCG sources and scripts are readable by the host harness");
    if (worldSrc == NULL || worldHeader == NULL || storySrc == NULL || tcgSrc == NULL
     || tcgSaveSrc == NULL || labSrc == NULL || sharedSrc == NULL || nurseScript == NULL
     || eventScripts == NULL || globalH == NULL || shopSrc == NULL
     || scriptMenuH == NULL || scriptMenuConstH == NULL)
    {
        free(worldSrc); free(worldHeader); free(storySrc); free(tcgSrc); free(tcgSaveSrc);
        free(labSrc); free(sharedSrc); free(nurseScript); free(eventScripts); free(globalH); free(shopSrc);
        free(scriptMenuH); free(scriptMenuConstH);
        return;
    }

    // Explicit HnS starter translation without mutating VAR_STARTER_MON.
    Check(TcgWorld_HnsStarterDeckIndex(0) == DEFAULT_DECK_BULBASAUR,
          "HnS VAR_STARTER_MON 0 (Chikorita) maps to the Bulbasaur/Grass deck");
    Check(TcgWorld_HnsStarterDeckIndex(1) == DEFAULT_DECK_CHARMANDER,
          "HnS VAR_STARTER_MON 1 (Cyndaquil) maps to the Charmander/Fire deck");
    Check(TcgWorld_HnsStarterDeckIndex(2) == DEFAULT_DECK_SQUIRTLE,
          "HnS VAR_STARTER_MON 2 (Totodile) maps to the Squirtle/Water deck");
    Check(TcgWorld_StarterDeckMask(0) == 1u && TcgWorld_StarterDeckMask(1) == (1u << 2)
       && TcgWorld_StarterDeckMask(2) == (1u << 4),
          "HnS starter masks unlock the matching default deck indices");
    Check(strstr(tcgSrc, "#if IS_HNS\n    // HnS: 0 Chikorita -> Bulbasaur/Grass") != NULL
       && strstr(tcgSrc, "deckIndex = TcgWorld_HnsStarterDeckIndex(starterNum);") != NULL
       && strstr(tcgSrc, "deckIndex = DEFAULT_DECK_SQUIRTLE;") != NULL
       && strstr(tcgSrc, "deckIndex = DEFAULT_DECK_CHARMANDER;") != NULL,
          "GiveStarterDeck translates HnS starters under IS_HNS and preserves FRLG mapping");
    Check(CountSubstring(labSrc, "setvar VAR_STARTER_MON, 0") == 1
       && CountSubstring(labSrc, "setvar VAR_STARTER_MON, 1") == 1
       && CountSubstring(labSrc, "setvar VAR_STARTER_MON, 2") == 1
       && strstr(labSrc, "givemon PLAYER_STARTER_SPECIES") != NULL,
          "HnS lab keeps VAR_STARTER_MON 0/1/2 assignment and the vanilla givemon path");
    Check(strstr(labSrc, "call TcgHns_EventScript_OfferStarterDeck") == NULL
       && strstr(labSrc, "callnative TcgHns_Script_IsModeActive") != NULL
       && strstr(labSrc, "goto_if_eq VAR_RESULT, TRUE, NewBarkTown_Lab_EventScript_ChoseStarter_Tcg") != NULL
       && strstr(labSrc, "NewBarkTown_Lab_EventScript_ChoseStarter_Tcg::\n\tcallnative TcgHns_Script_StartAdventure\n\tplayfanfare MUS_OBTAIN_ITEM") != NULL
       && strstr(labSrc, "TcgHns_EventScript_LabAidePack") != NULL,
          "HnS lab uses the startup mode directly, grants the TCG starter deck and keeps the starter pack aide");
    Check(strstr(storySrc, "void TcgHns_Script_StartAdventure") != NULL
       && strstr(storySrc, "if (!GameMode_IsTcg())") != NULL
       && strstr(storySrc, "ChallengeMenu_SanitizeForTcg();") != NULL
       && strstr(storySrc, "GiveStarterDeck(VarGet(VAR_STARTER_MON));") != NULL
       && strstr(storySrc, "TCG_PROGRESS_INTRO_DONE | TCG_PROGRESS_MODE_CHOSEN") != NULL,
          "StartAdventure grants the starter deck after the startup mode selector already enabled TCG");
    Check(strstr(worldSrc, "VarGet") == NULL && strstr(worldSrc, "VarSet") == NULL
       && strstr(sharedSrc, "TcgHns_EventScript_OfferStarterDeck") == NULL
       && strstr(sharedSrc, "TcgHns_Text_StarterDeckOffer") == NULL
       && strstr(sharedSrc, "TcgHns_Text_ReceivedStarterDeck") != NULL,
          "TCG starter translation leaves VAR_STARTER_MON storage untouched and the lab offer dialog is removed");
    Check(strstr(storySrc, "TcgHns_Script_DeclineAdventure") == NULL
       && strstr(storySrc, "TcgMode_SetEnabled(TRUE);") == NULL
       && strstr(tcgSaveSrc, "#if IS_HNS\n    // The new-game mode selector locks the chosen mode once per save.\n    if (save->progressFlags & TCG_PROGRESS_MODE_CHOSEN)\n        return;\n#endif") != NULL,
          "HnS mode choice is locked once selected at new game and cannot be flipped later in the save");
    {
        char *modeSelectSrc = ReadSourceFile("src/mode_select.c");
        char *introSrc = ReadSourceFile("src/intro.c");
        char *menuSrc = ReadSourceFile("src/main_menu.c");
        char *newGameSrc = ReadSourceFile("src/new_game.c");
        char *modeSelectHeader = ReadSourceFile("include/mode_select.h");

        if (modeSelectSrc != NULL && introSrc != NULL && menuSrc != NULL
         && newGameSrc != NULL && modeSelectHeader != NULL)
        {
            Check(strstr(modeSelectSrc, "#if GAME_MODE_BOTH_ACTIVE") != NULL
               && strstr(modeSelectSrc, "ModeSelect_Start(MainCallback onConfirm, MainCallback onCancel, bool8 fadeFromBlack)") != NULL
               && strstr(modeSelectSrc, "JOY_NEW(DPAD_UP)") != NULL
               && strstr(modeSelectSrc, "JOY_NEW(DPAD_DOWN)") != NULL
               && strstr(modeSelectSrc, "JOY_NEW(A_BUTTON | START_BUTTON | SELECT_BUTTON)") != NULL
               && CountSubstring(modeSelectSrc, "PlaySE(SE_SELECT);") >= 2
               && strstr(modeSelectSrc, "sPendingGameMode = (sSelection == 0) ? MODE_SELECT_TCG : MODE_SELECT_CLASSIC;") != NULL
               && strstr(modeSelectSrc, "void ModeSelect_ApplyPendingPreview(void)") != NULL
               && strstr(modeSelectSrc, "ANIMCMD_FRAME(28, 4),") != NULL
               && strstr(modeSelectSrc, "BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);") != NULL
               && strstr(modeSelectSrc, "BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_WHITEALPHA);") != NULL
               && strstr(modeSelectSrc, "graphics/mode_select/ball.4bpp") != NULL
               && strstr(modeSelectSrc, "graphics/mode_select/bg.8bpp") != NULL,
                  "MODE_BOTH mode selector implements the island screen, rotating Pokeballs, input and confirm sound");
            Check(strstr(introSrc, "if (gSaveFileStatus == SAVE_STATUS_EMPTY || gSaveFileStatus == SAVE_STATUS_CORRUPT)\n    {\n        Sav2_ClearSetDefault();\n        ClearSav3();\n        SetDefaultChallengeSettings();\n        ModeSelect_Start(CB2_InitCopyrightScreenAfterSaveReady, NULL, FALSE);\n        return;\n    }") != NULL
               && strstr(introSrc, "SetMainCallback2(CB2_InitCopyrightScreenAfterSaveReady);") != NULL
               && strstr(introSrc, "InitCopyrightScreenWithSaveReady();") != NULL,
                  "the boot selector runs before copyright only when no saved game exists");
            Check(strstr(menuSrc, "#if GAME_MODE_BOTH_ACTIVE\n                if (ModeSelect_HasPendingMode())\n                    StartNewGameSceneHns();\n                else\n                    ModeSelect_Start(StartNewGameSceneHns, CB2_ReinitMainMenu, TRUE);\n#else\n                StartNewGameSceneHns();\n#endif") != NULL,
                  "New Game from the main menu reuses the boot mode choice or opens the selector when a save exists");
            Check(strstr(newGameSrc, "InitTcgSaveData();\n#if GAME_MODE_BOTH_ACTIVE\n    {\n        u8 selectedMode;\n\n        if (ModeSelect_TakePendingMode(&selectedMode))") != NULL
               && strstr(newGameSrc, "TcgMode_SetEnabled(TRUE);\n                ChallengeMenu_SanitizeForTcg();") != NULL
               && strstr(newGameSrc, "TcgMode_SetEnabled(FALSE);") != NULL
               && strstr(newGameSrc, "gSaveBlock3Ptr->tcg.progressFlags |= TCG_PROGRESS_MODE_CHOSEN;") != NULL,
                  "new-game initialization applies the pending TCG/Classic choice and sanitizes TCG challenge settings");
        }
        else
        {
            Check(FALSE, "mode select sources could be read by the host harness");
        }
        free(modeSelectSrc);
        free(introSrc);
        free(menuSrc);
        free(newGameSrc);
        free(modeSelectHeader);
    }
    Check(strstr(tcgSrc, "if (!GameMode_IsTcg())\n    {\n        gBattleTypeFlags &= ~BATTLE_TYPE_TCG;\n        return;\n    }") != NULL,
          "vanilla battles clear any stale TCG battle flag when the TCG mode is disabled");

    // Shops and packs: every tier/pool is non-empty and within base Gen 1 IDs.
    Check(TcgWorld_GetPackCount() == 8, "eight Gen 1 set booster packs are defined");
    Check(TcgWorld_GetShopTier(0) == 0, "fresh progress starts at shop tier 0");
    for (u8 tier = 0; tier < 6; tier++)
    {
        u8 n = TcgWorld_GetShopCardCount(tier);
        const u16 *items = TcgWorld_GetShopInventory(tier);

        Check(n >= 12, "each TCG card shop tier has a useful stock list");
        for (u8 i = 0; i < n; i++)
        {
            u16 cid = items[i];
            Check(cid >= 1 && cid <= TCG_WORLD_GEN1_CARD_MAX,
                  "shop entries stay inside the base Gen 1 card catalog");
            Check(TcgWorld_GetCardPrice(cid) > 0, "every shop card has a positive money price");
            shopCards++;
        }
    }
    for (u8 pack = 0; pack < TcgWorld_GetPackCount(); pack++)
    {
        char setCode = (char)TcgWorld_GetPackSetCode(pack);
        u8 poolCount = TcgWorld_GetPackPoolCount(pack);

        Check(poolCount > 0 && strchr(packSets, setCode) != NULL,
              "each booster pack maps to a base Gen 1 catalog set");
        Check(TcgWorld_GetPackPrice(pack) > 0 && TcgWorld_GetPackName(pack) != NULL,
              "each booster pack has a name and positive price");
        Check(TcgWorld_IsPackUnlocked(pack, 0) == FALSE,
              "no booster pack is available before TCG mode intro");
        for (u8 i = 0; i < poolCount; i++)
        {
            u16 cid = TcgWorld_GetPackPoolCard(pack, i);
            Check(cid >= 1 && cid <= TCG_WORLD_GEN1_CARD_MAX,
                  "booster pools reference only existing base catalog card IDs");
            packCards++;
        }
        Check(TcgWorld_GetPackPoolCard(pack, poolCount) == 0,
              "booster pool lookups are bounds checked");
    }
    Check(shopCards > 0 && packCards == 431,
          "booster pools cover the 431-card base Gen 1 catalog without surrogates");

    // Progress gating across Johto and Kanto gyms.
    progress = TCG_PROGRESS_INTRO_DONE;
    Check(TcgWorld_IsPackUnlocked(0, progress) == TRUE
       && TcgWorld_IsPackUnlocked(1, progress) == FALSE,
          "intro unlocks the Base pack only");
    progress |= TCG_WORLD_GYM_BIT(0) | TCG_WORLD_GYM_BIT(1);
    Check(TcgWorld_GetShopTier(progress) == 1 && TcgWorld_IsPackUnlocked(1, progress) == TRUE,
          "two Johto gyms unlock shop tier 1 and the second booster pack");
    progress |= TCG_WORLD_GYM_BIT(2) | TCG_WORLD_GYM_BIT(3);
    Check(TcgWorld_GetShopTier(progress) == 2 && TcgWorld_IsPackUnlocked(2, progress) == TRUE,
          "four Johto gyms unlock shop tier 2 and the third booster pack");
    progress |= TCG_WORLD_GYM_BIT(4) | TCG_WORLD_GYM_BIT(5);
    Check(TcgWorld_GetShopTier(progress) == 3 && TcgWorld_IsPackUnlocked(3, progress) == TRUE,
          "six Johto gyms unlock shop tier 3 and the fourth booster pack");
    progress |= TCG_WORLD_GYM_BIT(6) | TCG_WORLD_GYM_BIT(7);
    progress = TcgWorld_UpdateDerivedProgress(progress);
    Check(TcgWorld_GetShopTier(progress) == 4 && TcgWorld_IsPackUnlocked(4, progress) == TRUE
       && (progress & TCG_PROGRESS_JOHTO_CLEARED) != 0,
          "all eight Johto gyms unlock tier 4, the fifth pack and Johto completion");
    progress |= TCG_WORLD_GYM_BIT(8) | TCG_WORLD_GYM_BIT(9);
    progress = TcgWorld_UpdateDerivedProgress(progress);
    Check(TcgWorld_IsPackUnlocked(5, progress) == TRUE && TcgWorld_IsPackUnlocked(6, progress) == FALSE,
          "two Kanto gyms unlock the sixth booster pack");
    progress |= TCG_WORLD_GYM_BIT(10) | TCG_WORLD_GYM_BIT(11);
    progress = TcgWorld_UpdateDerivedProgress(progress);
    Check(TcgWorld_GetShopTier(progress) == 5 && TcgWorld_IsPackUnlocked(6, progress) == TRUE,
          "four Kanto gyms unlock shop tier 5 and the seventh booster pack");
    progress |= TCG_WORLD_GYM_BIT(12) | TCG_WORLD_GYM_BIT(13);
    progress = TcgWorld_UpdateDerivedProgress(progress);
    Check(TcgWorld_IsPackUnlocked(7, progress) == TRUE, "six Kanto gyms unlock the final booster pack");
    progress |= TCG_WORLD_GYM_BIT(14) | TCG_WORLD_GYM_BIT(15);
    progress = TcgWorld_UpdateDerivedProgress(progress);
    Check((progress & TCG_PROGRESS_KANTO_CLEARED) != 0
       && TcgWorld_CountGymBits(progress, 0, 8) == 8
       && TcgWorld_CountGymBits(progress, 8, 8) == 8,
          "all sixteen Johto/Kanto gym bits set completion");

    for (u8 gym = 0; gym < TCG_WORLD_GYM_COUNT; gym++)
    {
        u8 deck = TcgWorld_GetGymDeckIndex(gym);
        u8 pack = TcgWorld_GetGymRewardPack(gym);

        Check(deck < MAX_DEFAULT_DECKS && uniqueGymDecks[deck] == FALSE,
              "every Johto/Kanto gym maps to a unique unlockable default deck");
        Check(pack < TcgWorld_GetPackCount() && TcgWorld_GymProgressBit(gym) != 0,
              "every gym has a valid reward pack and distinct progress bit");
        if (deck < MAX_DEFAULT_DECKS)
            uniqueGymDecks[deck] = TRUE;
    }

    countA = TcgWorld_OpenPack(1, &seedA, cardsA, 5);
    countB = TcgWorld_OpenPack(1, &seedB, cardsB, 5);
    Check(countA == 5 && countB == 5 && memcmp(cardsA, cardsB, sizeof(cardsA)) == 0
       && seedA == seedB,
          "booster opening is deterministic for a given seed");
    for (u8 i = 0; i < countA; i++)
    {
        bool found = FALSE;
        for (u8 j = 0; j < TcgWorld_GetPackPoolCount(1); j++)
        {
            if (TcgWorld_GetPackPoolCard(1, j) == cardsA[i])
                found = TRUE;
        }
        Check(found, "opened pack cards come from that pack's catalog set");
    }
    countTiny = TcgWorld_OpenPack(0, &seedTiny, cardsTiny, 2);
    Check(countTiny == 2, "booster opening respects the caller's output capacity");
    Check(TcgWorld_OpenPack(99, &seedTiny, cardsTiny, 2) == 0,
          "invalid booster pack IDs open nothing");

    // HnS-only script/flag isolation.
    Check(strstr(eventScripts, "#if IS_HNS\n\t.include \"data/scripts/field_move_scripts_hns.inc\"\n\t.include \"data/scripts/tcg_hns.inc\"\n#else") != NULL,
          "shared TCG scripts are included only in the IS_HNS event script block");
    Check(strstr(sharedSrc, "TcgHns_EventScript_PackVendor::") != NULL
       && strstr(sharedSrc, "TcgHns_EventScript_OpenDeckPc::") != NULL
       && strstr(sharedSrc, "TcgHns_EventScript_GymReward::") != NULL
       && strstr(sharedSrc, "TcgHns_EventScript_RivalReward::") != NULL
       && strstr(sharedSrc, "callnative TcgHns_Script_IsModeActive") == NULL,
          "shared TCG script helpers cover packs, deck PC, gyms and rival rewards");
    for (u32 i = 0; i < ARRAY_COUNT(gymFiles); i++)
    {
        char *gym = ReadSourceFile(gymFiles[i]);
        Check(gym != NULL && strstr(gym, "callnative TcgHns_Script_OnGymVictory") != NULL
           && strstr(gym, "call_if_eq VAR_RESULT, TRUE, TcgHns_EventScript_GymReward") != NULL,
              "every Johto/Kanto HnS gym script has a TCG victory reward hook");
        free(gym);
    }
    for (u32 i = 0; i < ARRAY_COUNT(npcFiles); i++)
    {
        char *npc = ReadSourceFile(npcFiles[i]);
        Check(npc != NULL && strstr(npc, "callnative TcgHns_Script_IsModeActive") != NULL
           && (strstr(npc, "TcgHns_EventScript_PackVendor") != NULL
            || strstr(npc, "TcgHns_EventScript_OpenDeckPc") != NULL),
              "Johto/Kanto HnS center/mart/lab NPCs gate TCG pack or deck-PC service on mode");
        free(npc);
    }
    for (u32 i = 0; i < ARRAY_COUNT(untouchedScripts); i++)
    {
        char *other = ReadSourceFile(untouchedScripts[i]);
        Check(other != NULL && strstr(other, "TcgHns_") == NULL && strstr(other, "TcgWorld_") == NULL,
              "FRLG/Emerald/shared vanilla scripts stay free of HnS TCG hooks");
        free(other);
    }
    Check(strstr(storySrc, "#if IS_HNS\n") != NULL
       && strstr(storySrc, "FlagSet") == NULL && strstr(storySrc, "FlagClear") == NULL
       && strstr(storySrc, "progressFlags") != NULL
       && strstr(storySrc, "ShowPokemonStorageSystemPC()") != NULL,
          "HnS TCG story state uses SaveBlock3 progressFlags, not HnS flags, and opens the deck PC menu");
    Check(strstr(globalH, "u32 progressFlags;         // TCG-only story/progress bits, separate from HnS flags") != NULL
       && strstr(globalH, "struct TcgSaveData tcg;") != NULL
       && strstr(worldSrc, "FlagSet") == NULL && strstr(worldSrc, "FlagClear") == NULL,
          "TCG progress remains isolated in SaveBlock3->tcg.progressFlags");
    Check(strstr(shopSrc, "#if IS_HNS\n#include \"constants/flags.h\"") != NULL
       && strstr(shopSrc, "if (GameMode_IsTcg())\n    {\n        CreateShopMenu(MART_TYPE_TCG);") != NULL
       && strstr(shopSrc, "SetTcgCardShopInventory(itemsForSale);") != NULL
       && strstr(shopSrc, "static void SetTcgCardShopInventory(const u16 *items)") != NULL
       && strstr(shopSrc, "TcgSource_GetBPShopItem(") != NULL
       && strstr(shopSrc, "TcgWorld_GetShopTier") != NULL
       && strstr(shopSrc, "const u8 *cardDescription = TcgCard_GetDescriptionText(info, cardDescBuf, sizeof(cardDescBuf),\n                        FONT_NORMAL, WindowWidthPx(WIN_ITEM_DESCRIPTION) - 3);") != NULL
       && strstr(shopSrc, "TCG_SHOP_ENTRY_IS_CARD(entry)") != NULL
       && strstr(shopSrc, "AddCardToBag(entryId, tItemCount)") != NULL
       && strstr(shopSrc, "AddBagItem((enum Item)entryId, tItemCount)") != NULL,
          "HnS marts switch to the 1:1 TCG card shop with mixed card/real-item inventories and keep the non-TCG order only when TCG mode is enabled");
    Check(strstr(shopSrc, "if (info == NULL || !TcgCard_IsTrainerLike(info))") != NULL
       && strstr(shopSrc, "item = (info->iconItemId != ITEM_NONE) ? info->iconItemId : ITEM_POKE_BALL;") != NULL
       && strstr(shopSrc, "spriteId = AddItemIconSprite(iconSlot + TAG_ITEM_ICON_BASE, iconSlot + TAG_ITEM_ICON_BASE, item);") != NULL,
          "shop Trainer card icons use the item's own 15-color palette instead of the shared deck-atlas palette");
    Check(strstr(storySrc, "TcgHns_Script_OnGymVictory") != NULL
       && strstr(storySrc, "TcgHns_Script_OnRivalEncounter") != NULL
       && strstr(storySrc, "TcgHns_Script_ClaimStarterPack") != NULL
       && strstr(storySrc, "TcgHns_AddOpenedPackToCollection") != NULL,
          "HnS story, rival and gym natives are wired to the TCG collection");
    Check(strstr(nurseScript, ".if IS_HNS\n\tcallnative TcgHns_Script_IsModeActive\n\tgoto_if_eq VAR_RESULT, TRUE, TcgHns_EventScript_PkmnCenterNurse\n.endif") != NULL
       && strstr(nurseScript, "msgbox gText_WouldYouLikeToRestYourPkmn, MSGBOX_YESNO") != NULL
       && strstr(nurseScript, "special HealPlayerParty") != NULL,
          "vanilla nurse healing stays untouched outside TCG mode and routes TCG saves to the quick-swap nurse");
    Check(strstr(sharedSrc, "TcgHns_EventScript_PkmnCenterNurse::\n\tcallnative TcgHns_Script_IsPokecenterBlocked\n\tgoto_if_eq VAR_RESULT, TRUE, TcgHns_EventScript_PkmnCenterNurse_Blocked\nTcgHns_EventScript_PkmnCenterNurse_Ask::\n\tgoto_if_set FLAG_EVEN_FASTER_JOY, TcgHns_EventScript_PkmnCenterNurse_AskFast\n\tmessage TcgHns_Text_NurseQuickSwapAsk\n\twaitmessage\n\tgoto TcgHns_EventScript_PkmnCenterNurse_OpenMenu\n\nTcgHns_EventScript_PkmnCenterNurse_AskFast::\n\tmessage TcgHns_Text_NurseQuickSwapAskFast\n\twaitmessage\n\nTcgHns_EventScript_PkmnCenterNurse_OpenMenu::\n\tcallnative TcgHns_Script_OpenNurseQuickSwapMenu\n\tgoto_if_eq VAR_RESULT, MULTI_B_PRESSED, TcgHns_EventScript_PkmnCenterNurse_Goodbye") != NULL
       && strstr(sharedSrc, "TcgHns_EventScript_PkmnCenterNurse_Blocked::\n\tmsgbox TcgHns_Text_NurseBlocked, MSGBOX_DEFAULT") != NULL
       && strstr(sharedSrc, "TcgHns_Text_NurseQuickSwapAskFast:\n\t.string \"Which QUICK SWAP deck should be\\n\"\n\t.string \"your current deck?$\"") != NULL
       && strstr(sharedSrc, "callnative TcgHns_Script_SetQuickSwapCurrent\n\tgoto_if_eq VAR_RESULT, FALSE, TcgHns_EventScript_PkmnCenterNurse_Empty\n\tgoto TcgHns_EventScript_PkmnCenterNurse_Heal") != NULL
       && strstr(sharedSrc, "TcgHns_EventScript_PkmnCenterNurse_Heal::\n\tgoto_if_set FLAG_EVEN_FASTER_JOY, TcgHns_EventScript_PkmnCenterNurse_HealFast\n\tmessage TcgHns_Text_NurseQuickSwapTake\n\twaitmessage\n\tincrementgamestat GAME_STAT_USED_POKECENTER") != NULL
       && strstr(sharedSrc, "dofieldeffect FLDEFF_POKECENTER_HEAL\n\twaitfieldeffect FLDEFF_POKECENTER_HEAL") != NULL
       && strstr(sharedSrc, "TcgHns_Text_NurseQuickSwapAsk:\n\t.string \"Hello, and welcome to\\n\"\n\t.string \"the POKéMON CENTER.\\p\"\n\t.string \"We can switch your current deck\\n\"\n\t.string \"to a QUICK SWAP deck for you.\\p\"") != NULL
       && strstr(sharedSrc, "We restore your tired") == NULL
       && strstr(sharedSrc, "TcgHns_Text_NurseQuickSwapTake:\n\t.string \"Okay, I'll switch your deck\\n\"\n\t.string \"for a few seconds.$\"") != NULL
       && strstr(sharedSrc, "TcgHns_Text_NurseQuickSwapDone:\n\t.string \"Thank you for waiting.\\p\"\n\t.string \"Your current deck is now\\n\"\n\t.string \"{STR_VAR_1}!$\"") != NULL
       && strstr(sharedSrc, "TcgHns_EventScript_PkmnCenterNurse_HealFast::\n\tincrementgamestat GAME_STAT_USED_POKECENTER\n\tplayse SE_FASTER_JOY_HEAL\n\tmessage TcgHns_Text_NurseQuickSwapFastDone\n\twaitmessage\n\tapplymovement VAR_0x800B, Movement_PkmnCenterNurse_Bow\n\twaitmovement 0\n\tmessage gText_WeHopeToSeeYouAgain") != NULL
       && strstr(sharedSrc, "TcgHns_Text_NurseQuickSwapFastDone:\n\t.string \"Your current deck is now\\n\"\n\t.string \"{STR_VAR_1}!$\"") != NULL
       && strstr(sharedSrc, "MULTI_TCG_QUICK_SWAP") == NULL
       && strstr(sharedSrc, "multichoice") == NULL
       && strstr(storySrc, "void TcgHns_Script_SetQuickSwapCurrent(struct ScriptContext *ctx)") != NULL
       && strstr(storySrc, "if (!TcgQuickSwap_SetCurrentSlot(slot))\n        return;") != NULL
       && strstr(storySrc, "#include \"mon_markings.h\"") != NULL
       && strstr(storySrc, "void TcgHns_Script_OpenNurseQuickSwapMenu(struct ScriptContext *ctx)") != NULL
       && strstr(storySrc, "static void Task_NurseQuickSwapMenu(u8 taskId)\n{\n    u8 slot = 0xFF;\n    u8 input = HandleTcgQuickSwapMenuInput(&slot, TRUE);") != NULL
       && strstr(storySrc, "if (input == QUICK_SWAP_INPUT_EMPTY)\n    {\n        PlaySE(SE_FAILURE);\n        return;\n    }") != NULL
       && strstr(storySrc, "if (input == QUICK_SWAP_INPUT_CANCEL)\n        gSpecialVar_Result = MULTI_B_PRESSED;\n    else if (input == QUICK_SWAP_INPUT_SELECTED)\n        gSpecialVar_Result = slot;") != NULL
       && strstr(storySrc, "TcgHns_CloseNurseQuickSwapMenu();\n    ScriptContext_Enable();\n    DestroyTask(taskId);") != NULL
       && strstr(storySrc, "sNurseQuickSwapMenu = Alloc(sizeof(*sNurseQuickSwapMenu));") != NULL
       && strstr(storySrc, "sNurseQuickSwapMenu->baseTileTag = TAG_NURSE_QUICK_SWAP_MENU_TILES;\n    sNurseQuickSwapMenu->basePaletteTag = TAG_NURSE_QUICK_SWAP_MENU_PAL;\n    InitMonMarkingsMenu(sNurseQuickSwapMenu);\n    sNurseQuickSwapMenu->quickSwapAltPaletteTag = TAG_NURSE_QUICK_SWAP_GREEN_PAL;\n    BufferMonMarkingsMenuTiles();\n    CompactMonMarkingsMenuWindow();") != NULL
       && strstr(storySrc, "OpenTcgQuickSwapMenu(sNurseQuickSwapMenu->quickSwapStates, TAG_NURSE_QUICK_SWAP_GREEN_PAL, TRUE, 0xa0, 0x20);") != NULL
       && strstr(storySrc, "sNurseQuickSwapMenu->quickSwapStates[slot] = QUICK_SWAP_SLOT_OCCUPIED;") != NULL
       && strstr(storySrc, "taskId = CreateTask(Task_NurseQuickSwapMenu, 80);\n    if (taskId >= NUM_TASKS || gTasks[taskId].func != Task_NurseQuickSwapMenu)\n    {\n        TcgHns_CloseNurseQuickSwapMenu();\n        return FALSE;\n    }") != NULL
       && strstr(storySrc, "ScriptContext_Stop();\n    ctx->waitAfterCallNative = TRUE;") != NULL,
          "TCG nurse greets exactly like the vanilla nurse (or starts faster joy at the quick-swap question), opens the shared four-icon quick-swap menu shifted left and down, and uses slow heal animation or faster-joy direct confirmation");
    Check(strstr(sharedSrc, "MULTI_TCG_QUICK_SWAP") == NULL
       && strstr(sharedSrc, "multichoice") == NULL
       && strstr(scriptMenuH, "MultichoiceList_TcgQuickSwap") == NULL
       && strstr(scriptMenuConstH, "MULTI_TCG_QUICK_SWAP") == NULL,
          "nurse quick-swap menu no longer uses a script multichoice list; it shares the four-icon markings menu");

    free(worldSrc); free(worldHeader); free(storySrc); free(tcgSrc); free(tcgSaveSrc);
    free(labSrc); free(sharedSrc); free(nurseScript); free(eventScripts); free(globalH); free(shopSrc);
    free(scriptMenuH); free(scriptMenuConstH);
}

static void TestVanillaModeDataIsolationInHost(void)
{
    char *moveSrc = ReadSourceFile("src/move.c");
    char *itemSrc = ReadSourceFile("src/item.c");
    char *moveHeader = ReadSourceFile("include/move.h");
    char *itemHeader = ReadSourceFile("include/item.h");
    char *vanillaMoves = ReadSourceFile("src/data/vanilla_moves_info.h");
    char *vanillaItems = ReadSourceFile("src/data/vanilla_items.h");
    char *tcgItems = ReadSourceFile("src/data/items.h");
    char *wildData = ReadSourceFile("src/data/wild_encounters.h");
    char *itemIcon = ReadSourceFile("src/item_icon.c");
    char *itemMenu = ReadSourceFile("src/item_menu.c");
    char *randomizer = ReadSourceFile("src/randomizer.c");
    char *trainerPools = ReadSourceFile("src/trainer_pools.c");

    Check(moveSrc != NULL && itemSrc != NULL && moveHeader != NULL && itemHeader != NULL
       && vanillaMoves != NULL && vanillaItems != NULL && tcgItems != NULL && wildData != NULL,
          "mode-isolated move/item data sources are readable by the host harness");

    if (moveSrc != NULL && moveHeader != NULL && vanillaMoves != NULL)
    {
        Check(strstr(moveSrc, "#include \"data/vanilla_moves_info.h\"") != NULL
           && strstr(moveSrc, "const struct MoveInfo *GetMoveInfo(enum Move moveId)") != NULL
           && strstr(moveSrc, "if (!GameMode_IsTcg() && gVanillaMovesInfo[moveId].name != NULL)") != NULL
           && strstr(moveSrc, "return &gVanillaMovesInfo[moveId];") != NULL
           && strstr(moveSrc, "return &gMovesInfo[moveId];") != NULL,
              "GetMoveInfo serves vanilla move metadata only while TCG mode is off");

        Check(strstr(moveHeader, "enum BattleMoveEffects GetMoveEffect(enum Move moveId)\n{\n    return GetMoveInfo(moveId)->effect;") != NULL
           && strstr(moveHeader, "assertf(gBattleMoveEffects[GetMoveEffect(moveId)].battleScript, \"No battle script for %S\", GetMoveInfo(moveId)->name)") != NULL,
              "GetMoveEffect and GetMoveBattleScript resolve through the mode-isolated move table");

        Check(strstr(moveHeader, "GetMoveInfo(moveId)->effect;\n}") != NULL
           && strstr(moveHeader, "gMovesInfo[SanitizeMoveId") == NULL
           && strstr(moveHeader, "gMovesInfo[moveId]") == NULL
           && strstr(moveHeader, "gMovesInfo[move]") == NULL,
              "no inline move getter bypasses GetMoveInfo");

        Check(vanillaMoves != NULL
           && CountSubstring(vanillaMoves, "    [MOVE_") == 398
           && strstr(vanillaMoves, "EFFECT_TCG_") == NULL
           && strstr(vanillaMoves, "[MOVE_GROWL] =") != NULL
           && strstr(vanillaMoves, "Growls cutely to reduce the") != NULL
           && strstr(vanillaMoves, ".effect = EFFECT_ATTACK_DOWN,") != NULL,
              "the pre-TCG move table keeps Growl and every overwritten vanilla move non-TCG");
    }

    if (itemSrc != NULL && itemHeader != NULL && vanillaItems != NULL && tcgItems != NULL)
    {
        Check(strstr(itemSrc, "#include \"data/vanilla_items.h\"") != NULL
           && strstr(itemSrc, "const struct ItemInfo *GetItemInfo(enum Item itemId)") != NULL
           && strstr(itemSrc, "if (!GameMode_IsTcg() && gVanillaItemsInfo[itemId].name != NULL)") != NULL
           && strstr(itemSrc, "return &gVanillaItemsInfo[itemId];") != NULL
           && strstr(itemSrc, "return &gItemsInfo[itemId];") != NULL
           && strstr(itemHeader, "const struct ItemInfo *GetItemInfo(enum Item itemId);") != NULL,
              "GetItemInfo serves vanilla item metadata only while TCG mode is off");

        Check(strstr(itemSrc, "const u8 *GetItemName(enum Item itemId)\n{\n    const u8 *name = GetItemInfo(itemId)->name;") != NULL
           && strstr(itemSrc, "return GetItemInfo(itemId)->description;") != NULL
           && strstr(itemSrc, "return GetItemInfo(itemId)->pocket;") != NULL
           && CountSubstring(itemSrc, "gItemsInfo[") == 1,
              "every vanilla item getter resolves through GetItemInfo");

        Check(vanillaItems != NULL
           && CountSubstring(vanillaItems, "    [ITEM_") == 50
           && strstr(vanillaItems, "[ITEM_EXP_SHARE] =") != NULL
           && strstr(vanillaItems, ".name = ITEM_NAME(\"EXP. SHARE\")") != NULL
           && strstr(vanillaItems, "A hold item that") != NULL
           && strstr(vanillaItems, ".name = ITEM_NAME(\"Bill\")") == NULL
           && strstr(vanillaItems, "Draw 2 cards") == NULL,
              "non-TCG item data restores Exp. Share and all overwritten vanilla items");

        {
            char *trainerCards = ReadSourceFile("src/data/tcg_cards.h");
            Check(tcgItems != NULL
               && strstr(tcgItems, "[ITEM_EXP_SHARE] =") != NULL
               && strstr(tcgItems, ".name = ITEM_NAME(\"EXP. SHARE\")") != NULL
               && strstr(tcgItems, ".name = ITEM_NAME(\"BILL\")") == NULL
               && strstr(tcgItems, "Draw 2 cards from\\n") == NULL,
                  "the restored TCG item table keeps vanilla Exp. Share instead of overwriting it with card text");
            Check(trainerCards != NULL
               && strstr(trainerCards, "sCardName_420[] = _(\"BILL\");") != NULL
               && strstr(trainerCards, "sCardDesc_420[] = _(\"Draw 2 cards from\\nyour deck into\\nyour hand.\");") != NULL
               && strstr(trainerCards, ".equivItemId = ITEM_MAX_POTION,\n        .iconItemId = ITEM_EXP_SHARE,") != NULL,
                  "Bill card keeps its EXP. SHARE icon and description while converting from Max Potion");
            free(trainerCards);
        }

        Check(itemIcon != NULL && strstr(itemIcon, "gItemsInfo[") == NULL && strstr(itemIcon, "GetItemInfo(") != NULL
           && itemMenu != NULL && strstr(itemMenu, "gItemsInfo[") == NULL && strstr(itemMenu, "GetItemInfo(") != NULL
           && randomizer != NULL && strstr(randomizer, "gItemsInfo[") == NULL && strstr(randomizer, "GetItemInfo(") != NULL
           && trainerPools != NULL && strstr(trainerPools, "gItemsInfo[") == NULL && strstr(trainerPools, "GetItemInfo(") != NULL,
              "item menu, icons, randomizer and trainer pools consume mode-isolated item data");
    }

    if (wildData != NULL)
    {
        const char *route29 = strstr(wildData, "const struct WildPokemon gRoute29_hns_Day_LandMons[] =");
        Check(route29 != NULL
           && strstr(route29, "SPECIES_PIDGEY") != NULL
           && strstr(route29, "SPECIES_SENTRET") != NULL
           && strstr(route29, "SPECIES_HOPPIP") != NULL
           && strstr(route29, "SPECIES_HOOTHOOT") != NULL
           && strstr(wildData, ".landMonsInfo = &gRoute29_hns_Day_LandMonsInfo,") != NULL
           && strstr(wildData, ".landMonsInfo = &gRoute29_hns_Night_LandMonsInfo,") != NULL,
              "Route 29 HnS day/night tables keep Gen 2 species and are wired without TCG filtering");
    }

    free(moveSrc);
    free(itemSrc);
    free(moveHeader);
    free(itemHeader);
    free(vanillaMoves);
    free(vanillaItems);
    free(tcgItems);
    free(wildData);
    free(itemIcon);
    free(itemMenu);
    free(randomizer);
    free(trainerPools);
}

static void TestTcgBattleIntegrationParityInHost(void)
{
    char *reshow = ReadSourceFile("src/reshow_battle_screen.c");
    char *mainSrc = ReadSourceFile("src/battle_main.c");
    char *battleMessage = ReadSourceFile("src/battle_message.c");
    char *battleMessageHeader = ReadSourceFile("include/battle_message.h");
    char *tcgMessage = ReadSourceFile("src/tcg_message.c");
    char *battleInterface = ReadSourceFile("src/battle_interface.c");
    char *gfxSfx = ReadSourceFile("src/battle_gfx_sfx_util.c");
    char *mallocHeader = ReadSourceFile("include/malloc.h");
    char *itemMenu = ReadSourceFile("src/item_menu.c");
    char *charactersHeader = ReadSourceFile("include/constants/characters.h");
    char *stringUtilSrc = ReadSourceFile("src/string_util.c");
    char *textSrc = ReadSourceFile("src/text.c");
    char *moveEffects = ReadSourceFile("src/data/battle_move_effects.h");
    char *tcgSrc = ReadSourceFile("src/tcg.c");
    char *fallbackTable = ReadSourceFile("tools/tcg_species_fallback.py");
    char *cardConstants = ReadSourceFile("include/constants/tcg_cards.h");
    char *playerController = ReadSourceFile("src/battle_controller_player.c");

    Check(reshow != NULL && mainSrc != NULL && battleMessage != NULL
       && battleMessageHeader != NULL && tcgMessage != NULL
       && battleInterface != NULL && gfxSfx != NULL && mallocHeader != NULL
       && itemMenu != NULL && charactersHeader != NULL && stringUtilSrc != NULL
       && textSrc != NULL && moveEffects != NULL
       && tcgSrc != NULL && fallbackTable != NULL && cardConstants != NULL
       && playerController != NULL,
          "TCG battle integration sources are readable by the host harness");

    if (reshow != NULL)
    {
        Check(strstr(reshow, "static void CreateTcgOpeningPlayerTrainerSprite(enum BattlerId battler)") != NULL
           && strstr(reshow, "static void CreateTcgOpeningOpponentTrainerSprite(enum BattlerId battler)") != NULL
           && strstr(reshow, "CreateTcgOpeningPlayerTrainerSprite(battler);") != NULL
           && strstr(reshow, "CreateTcgOpeningOpponentTrainerSprite(battler);") != NULL
           && strstr(reshow, "(8 - gTrainerBacksprites[trainerPicId].coordinates.size) * 4 + 80\n                            + TCG_BATTLE_UI_SHIFT_Y,\n                            30);") != NULL
           && strstr(reshow, "CreateSprite(&gMultiuseSpriteTemplate, 176,\n                            40 + TCG_BATTLE_UI_SHIFT_Y,\n                            GetBattlerSpriteSubpriority(battler));") != NULL,
              "reshow rebuilds the TCG opening trainer sprites instead of the hidden Active and shifts both the player and rival opening trainers with the arena");

        Check(strstr(reshow, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n    {\n        // Release the ~7 KiB TCG message queue while the battle screen is") != NULL
           && strstr(reshow, "TcgMessage_SuspendForFullScreenView();\n        // The hand/party menu frees these to make room for item-icon sprites.") != NULL
           && strstr(reshow, "for (u8 b = 0; b < gBattlersCount; b++)\n            SyncBattlerStructFromPartyMon(b);") != NULL
           && strstr(reshow, "case 0:\n        ScanlineEffect_Clear();\n        BattleInitBgsAndWindows();\n        AllocateBattleGfxResources();") != NULL
           && strstr(reshow, "ReshowBattleScreen_MarkBattlerSprite(battler, gBattlerSpriteIds[battler]);") != NULL
           && CountSubstring(reshow, "ReshowBattleScreen_MarkBattlerSprite(battler, gBattlerSpriteIds[battler]);") == 2,
              "reshow restores battle gfx/structs in TCG mode and marks both Active stand-ins");
        Check(strstr(reshow, "bool32 tcgOpeningPlayerHidden = (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL
           && strstr(reshow, "bool32 tcgOpeningOpponentHidden = (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL
           && strstr(reshow, "if (tcgOpeningPlayerHidden || tcgOpeningOpponentHidden)") != NULL,
              "reshow keeps the opening TCG player and unrevealed rival healthboxes hidden");
    }

    if (mainSrc != NULL)
    {
        Check(strstr(mainSrc, "if (GameMode_IsTcg())\n    {\n        if (!(gBattleTypeFlags & BATTLE_TYPE_RECORDED))\n        {\n            // H3.78") != NULL
           && strstr(mainSrc, "FreeMonSpritesGfx();\n            FreeBattleSpritesData();\n            FreeBattleResources();") != NULL
           && strstr(mainSrc, "if (GameMode_IsTcg())\n        TcgBattle_ResetAllRuntimeState();") != NULL,
              "CB2_InitBattle releases stale battle allocations and resets TCG runtime state before sprites");

        Check(strstr(mainSrc, "if (tableId == B_WIN_PP)\n            return 8 * TILE_WIDTH;") != NULL
           && strstr(mainSrc, "if (tableId == B_WIN_PP_REMAINING)\n            return 0;") != NULL,
              "GetBattleWindowTemplatePixelWidth reflects the TCG PP window patches");

        Check(strstr(mainSrc, "memset(&gBattleMons, 0, sizeof(struct BattlePokemon) * MAX_BATTLERS_COUNT);") != NULL
           && strstr(mainSrc, "TCG_LOG(\"[TCG-BOOT] freeReset flags=%08X hp=%d/%d species=%d/%d\",") != NULL
           && strstr(mainSrc, "if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))\n        {\n            for (enum BattlerId i = 0; i < MAX_BATTLERS_COUNT; i++)") != NULL,
               "TCG battle end clears the full gBattleMons array before runtime reset while vanilla keeps species cleanup");
    }

    if (battleMessage != NULL && battleMessageHeader != NULL && tcgMessage != NULL)
    {
        Check(strstr(battleMessage, "#define BATTLE_TEXT_COPY_WINDOWS 3") != NULL
           && strstr(battleMessage, "static EWRAM_DATA u8 sBattleTextCopy[BATTLE_TEXT_COPY_WINDOWS][BATTLE_TEXT_COPY_LENGTH];") != NULL
           && strstr(battleMessage, "u8 *BattleGetTextCopyBuffer(u8 windowId)") != NULL
           && strstr(battleMessage, "if (tcgBattleUi\n     && windowId < BATTLE_TEXT_COPY_WINDOWS\n     && text != sBattleTextCopy[windowId])") != NULL
           && strstr(battleMessageHeader, "u8 *BattleGetTextCopyBuffer(u8 windowId);") != NULL,
              "BattlePutTextOnWindow copies dynamic text into persistent per-window buffers only in TCG battles");

        Check(strstr(tcgMessage, "u8 *printedText = BattleGetTextCopyBuffer(windowId);") != NULL
           && strstr(tcgMessage, "BattlePutTextOnWindow(printedText, windowId | B_WIN_COPYTOVRAM);") != NULL
           && strstr(tcgMessage, "sTcgPrintedText") == NULL
           && strstr(tcgMessage, "void TcgMessage_ShowWait(u8 windowId, const u8 *text)") != NULL
           && strstr(tcgMessage, "void TcgUi_ShowMessageAutoEx(u8 windowId, const u8 *text, u16 autoDelay)") != NULL
           && strstr(tcgMessage, "void TcgUi_ShowMessageManualEx(u8 windowId, const u8 *text, u16 autoDelay)") != NULL
           && strstr(tcgMessage, "void TcgMessage_PrintManual(u8 windowId, const u8 *text)") != NULL
           && strstr(tcgMessage, "bool32 TcgMessage_IsWaitingForInput(void)") != NULL
           && strstr(tcgMessage, "static bool8 TcgMessage_ForceAutoAdvance(void)") != NULL
           && strstr(tcgMessage, "static bool32 TcgMessage_QueueInternal(u8 windowId, const u8 *text, u16 autoDelay,") != NULL
           && strstr(tcgMessage, "bool8 waitForInput, bool8 forceManual)") != NULL
           && strstr(tcgMessage, "sTcgCurrentMessage.waitForInput, sTcgCurrentMessage.waitForInput);") != NULL
           && strstr(tcgMessage, "printedText[len++] = CHAR_PROMPT_CLEAR;") != NULL
           && strstr(tcgMessage, "static void TcgUi_EndInternal(bool8 keepMessage)\n{\n    // Only a queue/fallback owner that opened the UI overlay may close it.") != NULL
           && strstr(tcgMessage, "if (!wasSuspended && (gBattleTypeFlags & BATTLE_TYPE_TCG))\n            TcgBattleUi_HoldMessageWindow();") != NULL
           && strstr(tcgMessage, "printedText[0] = EXT_CTRL_CODE_BEGIN;\n        printedText[1] = EXT_CTRL_CODE_BACKGROUND;\n        printedText[2] = 0;\n        printedText[3] = EXT_CTRL_CODE_BEGIN;\n        printedText[4] = EXT_CTRL_CODE_ACCENT;\n        printedText[5] = 0;") != NULL
           && strstr(tcgMessage, "TcgBattleUi_RestoreCardViewerPalettes();") != NULL
           && strstr(tcgMessage, "static bool32 TcgMessage_IsFallbackPrinting(void)") != NULL
           && strstr(tcgMessage, "#define TCG_MSG_MIN_AUTO_HOLD_FRAMES 30") != NULL
           && strstr(tcgMessage, "bool32 TcgMessage_AutoPrintStillHolding(void)") != NULL
           && strstr(tcgMessage, "if (TcgMessage_IsPrinting(sTcgCurrentMessage.windowId))") != NULL,
              "TcgMessage_Print shares the persistent battle-text buffers and never aliases caller text, with A-press prompts only for manual messages while rival turns and automatic categories advance on their own; queue messages clear the textbox on finish while persistent prompts stay until TcgMessage_Reset clears them");

        Check(strstr(battleMessage, "if (windowId == B_WIN_ACTION_MENU\n     && (tcgBattleUi\n      || (GameMode_IsTcg() && !(gBattleTypeFlags & BATTLE_TYPE_SAFARI))))\n        printerTemplate.fontId = FONT_NARROW;") != NULL,
              "TCG action menu uses FONT_NARROW without changing vanilla or Safari window fonts");
    }

    if (battleInterface != NULL)
    {
        Check(strstr(battleInterface, "void TcgBattle_ResetAllRuntimeState(void)\n{\n    bool32 tcg = (gBattleTypeFlags & BATTLE_TYPE_TCG) != 0 || GameMode_IsTcg();") != NULL,
              "TCG runtime reset also clears stale sprite ids before the TCG battle flag is set");

        Check(strstr(battleInterface, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || GameMode_IsTcg())\n        return BATTLE_COORDS_SINGLES;") != NULL
           && strstr(battleInterface, "if (TcgBattleUi_IsShiftedBattle())\n        *y += TCG_BATTLE_UI_SHIFT_Y;") != NULL,
               "TCG active healthboxes use the singles layout shifted down 18 px while vanilla doubles stay untouched");
    }

    if (textSrc != NULL)
    {
        Check(strstr(textSrc, "if (GameMode_IsTcg())\n        GenerateFontHalfRowLookupTable(textPrinter->printerTemplate.color);") != NULL,
              "TCG RenderFont refreshes the font lookup table per active printer");
    }

    if (moveEffects != NULL)
    {
        Check(strstr(moveEffects, "[EFFECT_TCG_COIN_DAMAGE_BONUS] =\n        { .battleScript = BattleScript_EffectHit, .battleTvScore = 0 },") != NULL
           && strstr(moveEffects, "[EFFECT_TCG_RULE_POST] =\n        { .battleScript = BattleScript_EffectHit, .battleTvScore = 0 },") != NULL
           && CountSubstring(moveEffects, "BattleScript_EffectHit, .battleTvScore = 0 },") >= 18,
              "all TCG-only move effects resolve to an engine battle script");
    }

    if (tcgSrc != NULL && fallbackTable != NULL && cardConstants != NULL)
    {
        Check(strstr(tcgSrc, "data/tcg_hns_species_fallback.h") == NULL
           && strstr(tcgSrc, "static u16 GetFallbackWildCardId(u16 species)") != NULL
           && strstr(tcgSrc, "    if (cardId == 0)\n        cardId = GetFallbackWildCardId(wildSpecies);") != NULL,
              "wild card lookup has no duplicate HnS fallback table and keeps only a type safety net");

        Check(strstr(fallbackTable, "\"SPECIES_SENTRET\":") != NULL
           && strstr(fallbackTable, "\"base\": \"SPECIES_RATTATA\"") != NULL
           && strstr(fallbackTable, "\"SPECIES_UNOWN_B\":") != NULL
           && CountSubstring(fallbackTable, "\"base\": \"SPECIES_") >= 292,
              "single species fallback table covers all cardless HnS wild/trainer species");
        Check(strstr(cardConstants, "#define CARD_SENTRET ") != NULL
           && strstr(cardConstants, "#define CARD_HOOTHOOT ") != NULL
           && strstr(cardConstants, "#define CARD_UNOWN_B ") != NULL,
              "generated catalog defines a real surrogate card constant for every fallback species");
        Check(ReadSourceFile("src/data/tcg_hns_species_fallback.h") == NULL
           && ReadSourceFile("tools/hns_species_fallback.py") == NULL,
              "legacy duplicate HnS fallback table and runtime header were removed");
    }

    if (gfxSfx != NULL)
    {
        Check(CountSubstring(gfxSfx, "bool32 tcgBattle = (gBattleTypeFlags & BATTLE_TYPE_TCG) != 0\n        || (GameMode_IsTcg() && !(gBattleTypeFlags & BATTLE_TYPE_SAFARI));") == 2
           && strstr(gfxSfx, "else if (!IsDoubleBattle()\n              && !tcgBattle)") != NULL
           && strstr(gfxSfx, "if (!IsDoubleBattle()\n     && !tcgBattle)") != NULL
           && strstr(gfxSfx, "else if (!IsDoubleBattle()\n              && tcgBattle)") != NULL
           && strstr(gfxSfx, "// TCG is strictly 1v1 and uses the singles healthbox sheets; the\n        // status/Card labels are laid out for the singles tile sheet.\n        sheet = GetSinglesPlayerHealthbox();\n        LoadCompressedSpriteSheet(&sheet);\n        sheet = GetSinglesOpponentHealthbox();\n        LoadCompressedSpriteSheet(&sheet);") != NULL
           && strstr(gfxSfx, "// TCG uses the singles healthbox sheets (1v1): player sheet in\n            // state 2, opponent sheet in state 3, then the two real health\n            // bars in states 6..7 and finish at state 8 without touching\n            // B_POSITION_ABSENT.") != NULL
           && strstr(gfxSfx, "else if (state == 4 || state == 5)") != NULL
           && strstr(gfxSfx, "// Singles has one sheet per side; no extra halves to load.") != NULL,
               "TCG healthboxes load the singles player/opponent sheets while vanilla doubles keep the doubles sheets, and never index absent battlers 2/3");
        Check(strstr(gfxSfx, "bool32 AllocateMonSpritesGfx(void)") != NULL
           && strstr(gfxSfx, "if (gMonSpritesGfxPtr != NULL)\n        return TRUE;") != NULL
           && strstr(gfxSfx, "if (gMonSpritesGfxPtr == NULL)\n        return FALSE;") != NULL
           && strstr(gfxSfx, "fail:\n    FREE_AND_SET_NULL(gMonSpritesGfxPtr->barFontGfx);") != NULL,
              "AllocateMonSpritesGfx fails closed on heap exhaustion instead of NULL-dereferencing");
        Check(strstr(gfxSfx, "gMonSpritesGfxPtr->firstDecompressed = AllocZeroed(MON_PIC_SIZE * 4 * MAX_BATTLERS_COUNT);") != NULL
           && strstr(gfxSfx, "gMonSpritesGfxPtr->spritesGfx[i] = gMonSpritesGfxPtr->firstDecompressed + (i * MON_PIC_SIZE * 4);") != NULL
           && strstr(mallocHeader, "#define HEAP_SIZE 0x1D500") != NULL,
              "battle heap keeps the expanded 0x1D500 budget and four mon gfx frames per battler so windows, TCG messages and five-frame trainer backs never overwrite the heap");
        Check(strstr(charactersHeader, "#define EXT_CTRL_CODE_TCG_PREFIX             0x1D") != NULL
           && strstr(charactersHeader, "#define EXT_CTRL_CODE_TCG_PREFIX_END         0x1E") != NULL
           && strstr(textSrc, "static const u8 sTcgPrefixGlyphRows[27][5] =") != NULL
           && strstr(textSrc, "[FONT_TCG_PREFIX] = {\n        .fontFunction = FontFunc_TcgPrefix,\n        .maxLetterWidth = 4,\n        .maxLetterHeight = 6,") != NULL
           && strstr(textSrc, "static u8 GetTcgPrefixYOffset(u8 fontId)\n{\n    switch (fontId)\n    {\n    case FONT_NORMAL:\n    case FONT_NARROW:\n    case FONT_NARROWER:\n        return 7;\n    default:\n        return 6;\n    }\n}") != NULL
           && strstr(textSrc, "case EXT_CTRL_CODE_TCG_PREFIX:\n                textPrinter->savedFontId = textPrinter->fontId;\n                textPrinter->savedY = textPrinter->printerTemplate.currentY;\n                textPrinter->fontId = FONT_TCG_PREFIX;\n                textPrinter->printerTemplate.currentY = textPrinter->savedY\n                    + GetTcgPrefixYOffset(textPrinter->savedFontId);\n                return RENDER_REPEAT;\n            case EXT_CTRL_CODE_TCG_PREFIX_END:\n                textPrinter->fontId = textPrinter->savedFontId;\n                textPrinter->printerTemplate.currentY = textPrinter->savedY;\n                return RENDER_REPEAT;") != NULL
           && strstr(textSrc, "static void DecompressGlyph_TcgPrefix(u16 glyphId, bool32 isJapanese)") != NULL
           && strstr(textSrc, "DecompressGlyphTile(rows, gCurGlyph.gfxBufferTop);\n    CpuFill32(0, gCurGlyph.gfxBufferBottom, 0x20);\n    gCurGlyph.width = 4;\n    gCurGlyph.height = 6;") != NULL
           && strstr(tcgSrc, "*dest++ = EXT_CTRL_CODE_BEGIN;\n    *dest++ = EXT_CTRL_CODE_TCG_PREFIX;\n    if (first >= 'A' && first <= 'Z' && second >= 'A' && second <= 'Z')") != NULL
           && strstr(tcgSrc, "*dest++ = EXT_CTRL_CODE_BEGIN;\n    *dest++ = EXT_CTRL_CODE_TCG_PREFIX_END;\n    dest = ConvertIntToDecimalStringN(dest, info->setNumber, STR_CONV_MODE_LEADING_ZEROS, 2);") != NULL
           && strstr(stringUtilSrc, "[EXT_CTRL_CODE_TCG_PREFIX]             = 1,\n        [EXT_CTRL_CODE_TCG_PREFIX_END]         = 1,") != NULL
           && strstr(battleInterface, "if (tcgCardText)\n        {\n            xPos = 5;\n        }\n        else\n        {\n            endPtr = ConvertIntToDecimalStringN(text + 2, lvl, STR_CONV_MODE_LEFT_ALIGN, 3);\n            xPos = 5 * (3 - (endPtr - (text + 2)));\n        }") != NULL,
              "TCG card-code prefixes use compact 3x5 uppercase glyphs with bottom alignment offsets for large and small base fonts, and the healthbox Gen4 layout keeps the code x position stable");
        Check(strstr(itemMenu, "#define BAG_LIST_NAME_WIDTH (max(ITEM_NAME_LENGTH, MOVE_NAME_LENGTH) + 15)") != NULL
           && strstr(itemMenu, "static EWRAM_DATA u8 *sListBuffer2 = 0;") != NULL
           && strstr(itemMenu, "static void AllocateBagItemListBuffers(void)\n{\n    sListBuffer1 = Alloc(sizeof(*sListBuffer1));\n}") != NULL
           && strstr(itemMenu, "for (i = 0; i < nameCount; i++)\n    {\n        GetItemNameFromPocket(name, GetBagItemId(pocketId, i));\n        totalBytes += StringLength(name) + 1;\n    }\n\n    Free(sListBuffer2);\n    sListBuffer2 = Alloc(totalBytes);") != NULL
           && strstr(itemMenu, "subBuffer[i].name = sListBuffer2 + used;\n        subBuffer[i].id = i;\n        used += StringLength(sListBuffer2 + used) + 1;") != NULL
           && strstr(itemMenu, "if (sListBuffer2 == NULL)\n    {\n        gBagMenu->numItemStacks[pocketId] = 0;") != NULL,
              "bag item names use a tightly packed heap arena sized to the current pocket so battle bags no longer require the full 8.3 KiB list buffer");
    }

    {
        char *gimmickSrc = ReadSourceFile("src/battle_gimmick.c");
        char *commandsSrc = ReadSourceFile("src/battle_script_commands.c");
        char *fieldEffectSrc = ReadSourceFile("src/field_effect.c");
        char *avatarSrc = ReadSourceFile("src/field_player_avatar.c");
        char *itemUseSrc = ReadSourceFile("src/item_use.c");
        char *scriptMonSrc = ReadSourceFile("src/script_pokemon_util.c");
        char *scriptCmdSrc = ReadSourceFile("src/scrcmd.c");
        char *overworldSrc = ReadSourceFile("src/overworld.c");
        char *iconSrc = ReadSourceFile("src/pokemon_icon.c");
        char *cardSrc = ReadSourceFile("src/trainer_card.c");
        char *pokeballSrc = ReadSourceFile("src/pokeball.c");
        char *utilSrc = ReadSourceFile("src/util.c");
        char *oakSrc = ReadSourceFile("src/battle_controller_oak_old_man.c");

        Check(gimmickSrc != NULL
           && strstr(gimmickSrc, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        return;") != NULL
           && strstr(gimmickSrc, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        invisible = TRUE;") != NULL
           && strstr(gimmickSrc, "gSprites[spriteId].invisible = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? TRUE : FALSE;") != NULL,
              "TCG hides vanilla gimmick/party-ball indicators and skips their three palette loads");
        Check(commandsSrc != NULL
           && strstr(commandsSrc, "#include \"tcg_visual.h\"") != NULL
           && strstr(commandsSrc, "TcgAnim_RequestPairWithArg(battler, battler, B_ANIM_STATS_CHANGE, statAnimId);") != NULL,
              "TCG stat-change sparkle routes through the TCG animation owner instead of a dropped controller command");
        Check(commandsSrc != NULL
           && strstr(commandsSrc, "[TCG-MSG] resultMessage suppressed superEffective") != NULL
           && strstr(commandsSrc, "[TCG-MSG] resultMessage suppressed notVeryEffective") != NULL,
               "TCG suppresses vanilla effectiveness result messages like the reference");
        Check(fieldEffectSrc != NULL && CountSubstring(fieldEffectSrc, "if (GameMode_IsTcg() && nPokemon == 0)") == 2,
              "TCG heal and Hall of Fame effects keep six ball slots when the RPG party is empty");
        Check(avatarSrc != NULL
           && strstr(avatarSrc, "if (GameMode_IsTcg() && CheckBagHasItem(ITEM_HM03, 1))\n            return TRUE;") != NULL,
              "TCG Surf field movement works from HM03 ownership without an RPG party");
        Check(itemUseSrc != NULL
           && strstr(itemUseSrc, "if (GameMode_IsTcg()\n     && Overworld_MapTypeAllowsTeleportAndFly(gMapHeader.mapType)") != NULL
           && strstr(itemUseSrc, "gBagMenu->newScreenCallback = CB2_OpenFlyMap;") != NULL,
              "TCG Town Map uses Fly from badge/HM ownership while vanilla keeps its original behavior");
        Check(scriptMonSrc != NULL
           && strstr(scriptMonSrc, "if (GameMode_IsTcg())\n    {\n#if RANDOMIZER_AVAILABLE") != NULL
           && strstr(scriptMonSrc, "u16 cardId = GetRandomCardIdFromSpecies(species);") != NULL
           && strstr(scriptMonSrc, "if (item != ITEM_NONE)\n            AddBagItem(item, 1);") != NULL,
              "TCG script-given mons randomize species first, then convert to collection cards instead of corrupting the empty RPG party");
        Check(scriptCmdSrc != NULL
           && CountSubstring(scriptCmdSrc, "if (GameMode_IsTcg() && CalculatePlayerPartyCount() == 0)") == 2
           && strstr(scriptCmdSrc, "else if (GameMode_IsTcg())\n    {\n        u16 species = GetTcgFollowerSpecies();") != NULL
           && strstr(scriptCmdSrc, "if (reqHmItem != ITEM_NONE && CheckBagHasItem(reqHmItem, 1))") != NULL
           && strstr(scriptCmdSrc, "u16 leadSpeciesCard = 0;") != NULL
           && strstr(scriptCmdSrc, "TcgCustomDeck_GetCard(&tcg->customDecks[deckIndex], 0)") != NULL
           && strstr(scriptCmdSrc, "else if (GameMode_IsTcg())\n        species = GetTcgFollowerSpecies();") != NULL,
              "TCG script name/cry buffers and HM field moves use the saved follower or current deck");
        Check(overworldSrc != NULL
           && strstr(overworldSrc, "SyncTcgPokedexFlags();") != NULL
           && strstr(overworldSrc, "|| (GameMode_IsTcg() && FlagGet(FLAG_BADGE01_GET) && CheckBagHasItem(ITEM_HM05, 1)))") != NULL,
              "saved TCG games resync Pokedex ownership and Flash works from HM05 ownership");
        Check(iconSrc != NULL
           && strstr(iconSrc, "sMonIconSpriteTemplates") == NULL
           && strstr(iconSrc, "SetSpriteTemplateForSprite(spriteId, &spriteTemplate);") != NULL
           && CountSubstring(iconSrc, "if (spriteId >= MAX_SPRITES)\n        return MAX_SPRITES;") >= 3,
              "mon icon sprites fail closed and keep stable per-sprite templates instead of dangling stack storage");
        Check(cardSrc != NULL
           && strstr(cardSrc, "static bool8 TrainerCard_IsValidMonSpecies(u16 species)") != NULL
           && CountSubstring(cardSrc, "TrainerCard_IsValidMonSpecies(sData->trainerCard.monSpecies[i])") == 2,
              "trainer card skips invalid party species left by TCG saves");
        Check(pokeballSrc != NULL
           && strstr(pokeballSrc, "if (taskId >= NUM_TASKS || !gTasks[taskId].isActive)") != NULL
           && strstr(pokeballSrc, "if (ballSpriteId >= MAX_SPRITES)") != NULL
           && strstr(pokeballSrc, "if (gHealthboxSpriteIds[battler] >= MAX_SPRITES\n     || !gSprites[gHealthboxSpriteIds[battler]].inUse)") != NULL,
              "Pokeball send-out and healthbox slide-in reject exhausted task/sprite ids");
        Check(utilSrc != NULL
           && strstr(utilSrc, "if (sprite >= MAX_SPRITES)\n        return MAX_SPRITES;") != NULL,
              "CreateInvisibleSpriteWithCallback fails closed on a full sprite pool");
        Check(oakSrc != NULL
           && strstr(oakSrc, "if (gBattleControllerData[battler] >= NUM_TASKS\n     || gTasks[gBattleControllerData[battler]].func != TaskDummy)") != NULL
           && strstr(oakSrc, "if (gBattlerStatusSummaryTaskId[battler] >= NUM_TASKS)") != NULL
           && strstr(oakSrc, "&& gBattlerStatusSummaryTaskId[battler] < NUM_TASKS") != NULL,
              "Oak/Old Man controller guards exhausted tasks and party-summary ids");
        Check(battleMessage != NULL
           && strstr(battleMessage, "case STRINGID_PLAYERDEFEATEDTRAINER1:") == NULL
           && strstr(battleMessage, "\"Player defeated {B_TRAINER1_NAME_WITH_CLASS}") == NULL,
              "trainer-defeat text keeps the shared vanilla table without an artificial TCG message branch");
    }

    if (tcgMessage != NULL)
    {
        Check(strstr(tcgMessage, "void TcgMessage_ResetForBattleEnd(void)\n{\n    // Freeze TCG palette/window/print re-entry for the whole fade to the map.") != NULL
           && strstr(tcgMessage, "if (sTcgBattleEnding)\n        return;") != NULL
           && strstr(tcgMessage, "void TcgMessage_BeginBattle(void)\n{\n    sTcgBattleEnding = FALSE;\n}") != NULL,
              "battle-end reset locks palette/window/print re-entry for the whole map fade");
    }

    if (playerController != NULL)
    {
        Check(strstr(playerController, "CloseMainBattleScreen();\n        // Release the battle mon graphics while the summary owns its own") != NULL
           && strstr(playerController, "FreeMonSpritesGfx();") != NULL,
              "opening the battle summary releases battle mon graphics so move-detail windows have heap room");
    }

    if (tcgSrc != NULL)
    {
        Check(strstr(tcgSrc, "TcgMessage_BeginBattle();\n    TcgTurn_Reset();") != NULL,
              "new TCG duels clear the battle-end fade lock before rebuilding UI state");
        Check(strstr(tcgSrc, "[TCG-BOOT] wildInit species=%d card=%d heldItem=%d flags=%08X") != NULL
           && strstr(tcgSrc, "[TCG-FAINT] knockedOut side=%d slot=%d card=%d nick=%s") != NULL,
              "wild mapping and KO message paths emit TCG debug traces");
    }

    {
        char *visualSrc = ReadSourceFile("src/tcg_visual.c");
        char *controllerSrc = ReadSourceFile("src/battle_controllers.c");
        char *commandsTraceSrc = ReadSourceFile("src/battle_script_commands.c");
        Check(visualSrc != NULL && controllerSrc != NULL
           && strstr(visualSrc, "[TCG-ANIM] moveWatchdog") == NULL
           && strstr(controllerSrc, "[TCG-ANIM] moveWatchdog") != NULL
           && strstr(visualSrc, "[TCG-ENERGY] attachAnim") != NULL
           && strstr(visualSrc, "[TCG-VIS] restoreReset") != NULL
           && strstr(visualSrc, "[TCG-ANIM] timeoutReset") != NULL,
              "move, Energy, restore and timeout paths emit TCG debug traces");
        Check(battleInterface != NULL
           && strstr(battleInterface, "[TCG-HPBOX] resetRuntime") != NULL
           && strstr(battleInterface, "[TCG-HPBOX] create battler=") != NULL
           && strstr(battleInterface, "[TCG-HPBOX] visible") != NULL
           && strstr(tcgMessage, "[TCG-MSG] uiShow") != NULL
           && commandsTraceSrc != NULL
           && strstr(commandsTraceSrc, "[TCG-WILDEND] tryDropItems") != NULL,
              "healthbox, message and wild-end paths emit TCG debug traces");
        free(visualSrc);
        free(controllerSrc);
        free(commandsTraceSrc);
    }

    free(reshow);
    free(mainSrc);
    free(battleMessage);
    free(battleMessageHeader);
    free(tcgMessage);
    free(battleInterface);
    free(gfxSfx);
    free(mallocHeader);
    free(itemMenu);
    free(charactersHeader);
    free(stringUtilSrc);
    free(textSrc);
    free(moveEffects);
    free(tcgSrc);
    free(fallbackTable);
    free(cardConstants);
    free(playerController);
}

// Regression coverage for the latest playtest fixes: centralized HP-bar
// animation, bench summary selection, HnS battle wording, wild victory flow,
// reshow sprite-id invalidation and Gust/Tailwind layer guards.
static void TestTcgBattleTextAndPresentationFixesInHost(void)
{
    char *tcgSrc = ReadSourceFile("src/tcg.c");
    char *tcgProgress = ReadSourceFile("src/tcg_progress.c");
    char *tcgMessageH = ReadSourceFile("include/tcg_message.h");
    char *tcgText = ReadSourceFile("src/tcg_text.c");
    char *tcgMessage = ReadSourceFile("src/tcg_message.c");
    char *tcgAttackRules = ReadSourceFile("src/tcg_attack_rules.c");
    char *tcgVisual = ReadSourceFile("src/tcg_visual.c");
    char *battleInterface = ReadSourceFile("src/battle_interface.c");
    char *battleUtil = ReadSourceFile("src/battle_util.c");
    char *battleMain = ReadSourceFile("src/battle_main.c");
    char *playerController = ReadSourceFile("src/battle_controller_player.c");
    char *opponentController = ReadSourceFile("src/battle_controller_opponent.c");
    char *reshow = ReadSourceFile("src/reshow_battle_screen.c");
    char *battleAnimSrc = ReadSourceFile("src/battle_anim.c");
    char *battleAnimUtil = ReadSourceFile("src/battle_anim_utility_funcs.c");
    char *battleControllers = ReadSourceFile("src/battle_controllers.c");
    char *battleGfxSfx = ReadSourceFile("src/battle_gfx_sfx_util.c");
    char *tcgTrainerCards = ReadSourceFile("src/tcg_trainer_cards.c");
    char *spriteSrc = ReadSourceFile("src/sprite.c");
    char *energyIcons = ReadSourceFile("src/tcg_energy_icons.c");
    char *energyIconsHeader = ReadSourceFile("include/tcg_energy_icons.h");
    char *energyIconPal = ReadSourceFile("graphics/types/energy_icons.pal");
    char *tcgBattleTextPal = ReadSourceFile("graphics/battle_interface/text_tcg.pal");

    Check(tcgSrc != NULL && tcgText != NULL && tcgMessage != NULL
       && tcgAttackRules != NULL && tcgVisual != NULL
       && battleInterface != NULL && battleUtil != NULL
       && battleMain != NULL && playerController != NULL
       && opponentController != NULL && reshow != NULL
       && battleAnimSrc != NULL && battleAnimUtil != NULL
       && battleControllers != NULL
       && battleGfxSfx != NULL && tcgTrainerCards != NULL && spriteSrc != NULL
       && energyIcons != NULL && energyIconsHeader != NULL && energyIconPal != NULL,
          "battle text/presentation fix sources are readable");

    Check(strstr(playerController, "// The generated-Energy presentation must stay still: clear any\n            // leftover turn bounce so neither the Active, its healthbox nor\n            // the right-side Energy icon moves during the message/animation.\n            EndBounceEffect(playerBattler, BOUNCE_HEALTHBOX);\n            EndBounceEffect(playerBattler, BOUNCE_MON);") != NULL
       && strstr(playerController, "PlaySE(SE_M_STAT_INCREASE);\n            DoBounceEffect(0, BOUNCE_MON, 7, 1);\n            TcgBattleUi_RevealGeneratedEnergy(B_SIDE_PLAYER);") == NULL,
          "the generated-Energy message/animation ends any leftover turn bounce and does not bounce the Active or Energy icon");

    Check(strstr(tcgMessageH, "extern const u8 TCG_TEXT_FOE_MOVES[];") != NULL
       && strstr(tcgText, "const u8 TCG_TEXT_FOE_MOVES[] = _(\"You can't use the\\nopposing side's moves!\");") != NULL
       && strstr(tcgText, "const u8 TCG_TEXT_BENCH_CANNOT_ATTACK[] = _(\"This move can't be used\\nfrom the Bench!\");") != NULL,
          "rival move inspection uses an HnS-style opposing-side notice and bench attacks explain they cannot be used from the Bench");

    if (tcgSrc != NULL && tcgVisual != NULL && battleUtil != NULL
     && battleInterface != NULL)
    {
        Check(strstr(tcgSrc, "TcgHpAnim_OnMonHpChanged(mon, oldHp, hp);") != NULL
           && strstr(tcgSrc, "void TcgCard_SetHp(struct Pokemon *mon, u16 hp)") != NULL
           && strstr(tcgVisual, "void TcgHpAnim_OnMonHpChanged(struct Pokemon *mon, u16 oldHp, u16 newHp)") != NULL
           && strstr(tcgVisual, "static void Task_TcgHpBarAnim(u8 taskId)") != NULL
           && strstr(tcgVisual, "MoveBattleBar(b, healthboxId, HEALTH_BAR, 0)") != NULL
           && strstr(tcgVisual, "UpdateHpTextInHealthbox(healthboxId, HP_CURRENT, hpValue,\n                                    GetMonData(GetBattlerMon(b), MON_DATA_MAX_HP));") != NULL,
              "direct TCG HP mutations animate the engine health bar through the TCG HP task");

        Check(strstr(battleUtil, "BtlController_EmitHealthBarUpdate(battlerAtk") == NULL
           && strstr(battleUtil, "TcgCard_SetHp(GetBattlerMon(battlerAtk), gBattleMons[battlerAtk].hp);") != NULL,
              "Recover-style Energy discard relies on the centralized TCG HP bar update");

        Check(strstr(battleInterface, "bool8 tcgHpAnimating = (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL
           && strstr(battleInterface, "&& TcgHpAnim_IsAnimating(battler);") != NULL
           && strstr(battleInterface, "if (!tcgHpAnimating)") != NULL,
              "field/healthbox refreshes do not snap the bar while the TCG HP animation is active");

        Check(strstr(tcgSrc, "void TcgEffect_ShowHeal(u8 side, u8 slot, u16 amount, bool8 deferred)") != NULL
           && strstr(tcgSrc, "COMPOUND_STRING(\"'s HP\\nwas restored!\")") != NULL
           && strstr(tcgSrc, "COMPOUND_STRING(\"'s attack\\nwas boosted by \")") != NULL,
              "TCG healing narration uses the HnS restored-HP wording");
        Check(strstr(tcgText, "const u8 TCG_TEXT_INTRO_FIRST_WILD[] = _(\"Coin flip: Tails! The wild\\n{B_OPPONENT_MON1_NAME} takes the 1st turn!\\p\");") != NULL
           && strstr(tcgText, "Coin flip: Tails!\\pThe wild") == NULL
           && strstr(tcgText, "const u8 TCG_TEXT_INTRO_FIRST_OPPONENT[] = _(\"Coin flip: Tails!\\n{B_TRAINER1_NAME_WITH_CLASS} takes the 1st turn!\\p\");") != NULL
           && strstr(tcgText, "const u8 TCG_TEXT_INTRO_FIRST_PLAYER[] = _(\"Coin flip: Heads!\\n{B_PLAYER_NAME} takes the 1st turn!\\p\");") != NULL,
              "first-turn Tails message is shown together with who takes the first turn, matching the Heads counterpart with a single A press");
        Check(strstr(tcgText, "const u8 TCG_TEXT_NO_EFFECT[] = _(\"But it had no effect!\");") != NULL
           && strstr(tcgSrc, "TcgEffect_ShowText(COMPOUND_STRING(\"But it had no effect!\"), deferred);") != NULL
           && strstr(tcgSrc, "ptr = StringCopy(line, COMPOUND_STRING(\"It won't have any effect\\non \"));") != NULL,
              "generic no-effect text matches the non-TCG HnS string and the targeted message matches STRINGID_NOEFFECTONTARGET");
        Check(strstr(battleUtil, "COMPOUND_STRING(\"'s\\nKabuto Armor halved the damage!\")") != NULL
           && strstr(battleUtil, "COMPOUND_STRING(\"'s\\nInvisible Wall blocked the damage!\")") != NULL
           && strstr(battleUtil, "COMPOUND_STRING(\"'s Neutralizing\\nShield blocked the damage!\")") != NULL,
              "long TCG damage-modifier messages wrap to two lines so the prompt arrow is not clipped");
    }

    if (playerController != NULL)
    {
        Check(strstr(playerController, "u8 maxSlot = MAX_FIELD_POKEMON - 1;") != NULL
           && strstr(playerController, "u8 maxSlot = (gPartiesCount[trainer] > 0)") == NULL
           && strstr(playerController, "ShowPokemonSummaryScreen(SUMMARY_MODE_LOCK_MOVES, gParties[trainer], slot, maxSlot, CB2_SetUpReshowBattleScreenAfterMenu2);") != NULL,
              "bench summary opens the selected sparse bench slot instead of clamping to Active");

        Check(strstr(playerController, "data[7] = 0;") != NULL
           && strstr(playerController, "if (data[7] != 0)\n                TcgAnim_RestoreBattleLayerForAnimation(animId);") != NULL
           && strstr(opponentController, "if (data[12] != 0)") != NULL,
              "Trainer/Power tasks restore the battle layer only after an animation actually starts");

        Check(strstr(playerController, "desc = TCG_TEXT_RETREAT_DESCRIPTION;") != NULL
           && strstr(playerController, "sText_TcgRetreatDescription") == NULL
           && strstr(playerController, "desc = COMPOUND_STRING(") == NULL
           && strstr(tcgText, "const u8 TCG_TEXT_RETREAT_DESCRIPTION[] = _(\"Switch Active Pokémon with\\na Bench Pokémon.\");") != NULL,
              "battle and summary Retreat share the persistent uppercase RETREAT label and description");

        Check(strstr(battleInterface, "activeBattler = gSprites[healthboxSpriteId].hMain_Battler;") != NULL
           && strstr(battleInterface, "&& GetBattlerSide(activeBattler) == B_SIDE_OPPONENT\n         && !gTcgBattleState.opponentActiveRevealed)") != NULL
           && strstr(tcgVisual, "if (GetBattlerSide(battler) == B_SIDE_OPPONENT\n     && !gTcgBattleState.opponentActiveRevealed)\n        return;") != NULL
           && strstr(tcgVisual, "if (GetBattlerSide(b) == B_SIDE_OPPONENT\n         && !gTcgBattleState.opponentActiveRevealed)\n            continue;") != NULL
           && strstr(playerController, "if (GetBattlerSide(b) == B_SIDE_OPPONENT\n             && !gTcgBattleState.opponentActiveRevealed)\n                continue;") != NULL
           && strstr(opponentController, "gTcgBattleState.opponentActiveRevealed = TRUE;\n    gBattleResources->bufferA[battler][1] = gBattlerPartyIndexes[battler];") != NULL,
              "player-first setup keeps the rival Active healthbox and sprite hidden until the rival send-out reveal");

        Check(CountSubstring(playerController, "u8 cat_desc[7] = _(\"CAT: \");") == 1
           && CountSubstring(playerController, "u8 pwr_desc[7] = _(\"DMG: \");") == 0
           && CountSubstring(playerController, "u8 acc_desc[7] = _(\"ACC: \");") == 1
           && strstr(playerController, "TcgFormatCardText(desc, descBuf, sizeof(descBuf),\n        FONT_NARROW, WindowWidthPx(B_WIN_MOVE_DESCRIPTION));\n    descEnd = StringCopy(gDisplayedStringBattle, descBuf);") != NULL
           && strstr(playerController, "WrapFontIdToFit(gDisplayedStringBattle, descEnd, FONT_NORMAL, WindowWidthPx(B_WIN_MOVE_DESCRIPTION));") != NULL
           && strstr(playerController, "ptr = StringCopy(gDisplayedStringBattle, TCG_TEXT_DAMAGE_PREFIX);") != NULL
           && strstr(playerController, "GetMoveEffectivenessIcon(CheckTargetTypeEffectiveness(battler))") != NULL
           && strstr(playerController, "u8 *ptr = StringCopy(gDisplayedStringBattle, TCG_TEXT_DAMAGE_PREFIX);\n        StringCopy(ptr, sText_TwoDashes);") != NULL
           && strstr(playerController, "static const u8 sText_TwoDashes[] = _(\"--\");") != NULL
           && strstr(playerController, "MoveSelectionDisplayMoveType(battler);\n        return;") != NULL,
              "TCG move info shows only the description and formats right panel as COST/ and DAMAGE/ plus effectiveness icon, with -- when there is no damage");

        Check(strstr(playerController, "FillWindowPixelBuffer(B_WIN_PP, PIXEL_FILL(3));") != NULL
           && strstr(playerController, "static const u8 sCostTextColors[3] = {3, 13, 15};") != NULL
           && strstr(playerController, "showAbility = TRUE;") != NULL
           && strstr(playerController, "TcgAbilityIcon_DrawToWindow(B_WIN_PP, 0, 3);") != NULL
           && strstr(playerController, "TcgEnergyCost_BuildLayout(cost, FONT_NARROW, windowWidth, &layout)") != NULL
           && strstr(playerController, "TcgEnergyCost_DrawToWindow(B_WIN_PP, &layout, 0, 1, sCostTextColors);") != NULL
           && strstr(playerController, "retreatCost.energyCount[ENERGY_COLORLESS] = rc;") != NULL
           && strstr(playerController, "FormatTcgAttackCost") == NULL
           && strstr(playerController, "TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);\n    FillWindowPixelBuffer(B_WIN_PP, PIXEL_FILL(3));") != NULL
           && strstr(tcgMessage, "TcgEnergyIcons_LoadPalette(TCG_ENERGY_ICON_PALETTE_BATTLE);") != NULL
           && strstr(playerController, "gCategoryIconSpriteId = CreateSprite(&gSpriteTemplate_CategoryIcons, 38, 64, 1);") != NULL
           && strstr(energyIconsHeader, "#define TCG_ENERGY_ICON_PALETTE_SUMMARY 9") != NULL
           && strstr(energyIconsHeader, "#define TCG_ENERGY_ICON_PALETTE_BATTLE  8") != NULL
           && strstr(energyIconsHeader, "#define TCG_ABILITY_ICON_WIDTH  32") != NULL
           && strstr(energyIconsHeader, "#define TCG_ABILITY_ICON_HEIGHT 11") != NULL
           && strstr(energyIconsHeader, "void TcgAbilityIcon_DrawToWindow(u8 windowId, s16 x, s16 y);") != NULL
           && strstr(energyIcons, "static const u8 sTcgEnergyIconsGfx[] = INCBIN_U8(\"graphics/types/energy_icons.4bpp\");") != NULL
           && strstr(energyIcons, "static const u16 sTcgEnergyIconsPal[] = INCBIN_U16(\"graphics/types/energy_icons.gbapal\");") != NULL
           && strstr(energyIcons, "static const u8 sTcgAbilityIconGfx[] = INCBIN_U8(\"graphics/types/ability.4bpp\");") != NULL
           && strstr(energyIcons, "void TcgAbilityIcon_DrawToWindow(u8 windowId, s16 x, s16 y)\n{\n    BlitBitmapRectToWindow(windowId, sTcgAbilityIconGfx, 0, 0,\n        TCG_ABILITY_ICON_SRC_WIDTH, TCG_ABILITY_ICON_SRC_HEIGHT,\n        x, y, TCG_ABILITY_ICON_WIDTH, TCG_ABILITY_ICON_HEIGHT);\n}") != NULL
           && strstr(energyIcons, "compact = (total > 2);") != NULL
           && strstr(energyIcons, "if (compact && n > 1)\n        {\n            if (n > 9)\n                n = 9;\n            layout->tokens[layout->count].isCount = TRUE;") != NULL
           && strstr(energyIcons, "for (i = 0; i < n; i++)") != NULL
           && strstr(energyIcons, "if (maxWidth != 0 && layout->width > maxWidth)\n        BuildTcgEnergyCostLayoutInternal(cost, fontId, TRUE, layout);") != NULL
            && strstr(energyIcons, "s32 iconY = y + (layout->small ? 4 : 2);") != NULL
            && strstr(energyIcons, "TCG_ENERGY_ICON_NORMAL_SECTION_SIZE + token->energyType * TCG_ENERGY_ICON_SMALL_FRAME_STRIDE") != NULL
           && strstr(energyIcons, "BlitBitmapRectToWindow(windowId, frame, 0, 0,") != NULL
           && strstr(energyIcons, "AddTextPrinterParameterized4(windowId, layout->fontId, cursorX, y, 0, 0,\n                                         textColors, TEXT_SKIP_DRAW, digit);") != NULL
           && strstr(energyIconPal, "JASC-PAL\n0100\n16\n0 0 0\n0 0 0\n48 186 168\n255 255 255\n49 57 49\n120 200 80\n240 82 48\n41 156 255\n239 214 49\n156 92 230\n206 57 107\n62 76 122\n126 145 163\n74 74 74\n131 123 115\n213 213 205\n") != NULL,
              "energy cost layout expands up to two icons and compresses 3+ costs into digits plus icons, with normal icons by default and small icons when width is tight, used by battle move selection without touching vanilla move info");

        Check(strstr(tcgText, "const u8 TCG_TEXT_ABILITY_PREFIX[] = _(\"{COLOR 8}{SHADOW 15}\");") != NULL
           && strstr(tcgText, "const u8 TCG_TEXT_ABILITY_DISABLED_PREFIX[] = _(\"{COLOR 9}{SHADOW 15}\");") != NULL
           && strstr(playerController, "bool8 isAbility = (move == MOVE_HELPING_HAND && info != NULL && TcgChallenges_GetCardPowerId(info) != 0);") != NULL
           && strstr(playerController, "prefix = gray ? TCG_TEXT_ABILITY_DISABLED_PREFIX : TCG_TEXT_ABILITY_PREFIX;") != NULL
           && strstr(tcgMessage, "static const u16 sTcgBattleTextPalette[] = INCBIN_U16(\"graphics/battle_interface/text_tcg.gbapal\");") != NULL
           && strstr(tcgMessage, "LoadPalette(sTcgBattleTextPalette, BG_PLTT_ID(5), PLTT_SIZE_4BPP);") != NULL
           && strstr(tcgMessage, "static const u16 sTcgKeypadIconPalette[] =") != NULL
           && strstr(tcgMessage, "LoadPalette(sTcgKeypadIconPalette, BG_PLTT_ID(0) + 2, sizeof(sTcgKeypadIconPalette));") != NULL
           && strstr(tcgText, "{FONT_SMALL}{B_BUTTON}CANCEL\");") != NULL
           && strstr(tcgText, "{FONT_SMALL}{B_BUTTON}BACK\");") != NULL
           && strstr(tcgBattleTextPal, "JASC-PAL\n0100\n16\n0 0 0\n255 0 0\n131 0 0\n255 164 98\n131 82 49\n172 230 172\n123 205 115\n160 160 160\n0 140 189\n74 173 206\n0 0 0\n131 131 131\n74 74 74\n74 74 74\n255 255 255\n213 213 205\n") != NULL,
              "TCG Ability names use a distinct cyan: usable Powers use the base tone, non-activatable Powers a lighter tint, and summary uses pale cyan against white names");

        Check(strstr(playerController, "static u32 CheckTcgWeaknessEffectiveness(") != NULL
           && strstr(playerController, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        return CheckTcgWeaknessEffectiveness(battlerAtk, battlerDef);") != NULL
           && strstr(playerController, "TcgChallenges_GetCardWeaknessType(infoDef) == NUM_ENERGY_TYPES") != NULL
           && strstr(playerController, "if (gTcgBattleState.attackShield[battlerDef] != 0)") != NULL
           && strstr(playerController, "TcgSideHasPowerOnField(B_SIDE_PLAYER, 46)") != NULL
           && strstr(playerController, "TcgSideHasPowerOnField(defSide, 4)") != NULL
           && strstr(playerController, "atkType = TcgSlotEffectiveType(atkSide, 0);") != NULL
           && strstr(playerController, "return (atkType == TcgChallenges_GetCardWeaknessType(infoDef))\n        ? EFFECTIVENESS_SUPER_EFFECTIVE : EFFECTIVENESS_NORMAL;") != NULL,
              "TCG move info marks the Weakness +20 damage bonus as super effective and mirrors its shield exceptions");

        Check(strstr(battleUtil, "bool32 CanMoveBeBlockedByTarget(struct BattleContext *ctx, s32 movePriority)\n{\n    // TCG Pocket has no vanilla RPG type/ability/terrain immunities or powder\n    // restrictions: every card attack can affect every Pokemon. Card rules\n    // own their own prevention messages.\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        return FALSE;") != NULL
           && strstr(battleUtil, "bool32 IsAffectedByPowderMove(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect)\n{\n    // TCG Pocket powder moves affect every Pokemon, including Grass types.\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        return TRUE;") != NULL,
              "TCG ignores vanilla target-block and powder immunities so Stun Spore and other moves affect every Pokemon");
    }

    if (tcgText != NULL)
    {
        Check(strstr(tcgText, "const u8 TCG_TEXT_DAMAGE_PREFIX[] = _(\"DAMAGE/\");") != NULL
           && strstr(tcgText, "TCG_TEXT_DAMAGE_SUFFIX") == NULL,
              "TCG damage label uses the DAMAGE/ prefix");
    }

    if (tcgMessage != NULL && tcgText != NULL && tcgAttackRules != NULL)
    {
        Check(strstr(tcgMessage, "COMPOUND_STRING(\"The opposing \")") != NULL
           && strstr(tcgMessage, "COMPOUND_STRING(\"the opposing \")") != NULL
           && strstr(tcgMessage, "COMPOUND_STRING(\"The wild \")") != NULL
           && strstr(tcgMessage, "COMPOUND_STRING(\"the wild \")") != NULL
           && strstr(tcgMessage, "COMPOUND_STRING(\"Foe \")") == NULL
           && strstr(tcgMessage, "COMPOUND_STRING(\"Wild \")") == NULL
           && strstr(tcgMessage, "if (name[0] == 'T' && name[1] == 'h' && name[2] == 'e' && name[3] == ' ')") != NULL,
              "TCG name prefixes follow HnS 'The opposing'/'The wild' battle wording");

        Check(strstr(tcgText, "Pokémon Powers\\nare blocked!") == NULL
           && strstr(tcgText, "Abilities are\\nblocked!") != NULL
           && strstr(tcgText, "This Ability is\\npassive.") != NULL
           && strstr(tcgText, "use its Ability!") != NULL
           && strstr(tcgText, "No valid target for\\nthis Ability!") != NULL
           && strstr(tcgText, "Coin flip: Tails! The wild\\n{B_OPPONENT_MON1_NAME} takes the 1st turn!") != NULL
           && strstr(tcgAttackRules, "The opposing Pokémon") != NULL,
              "TCG battle text uses HnS Pokémon casing, Ability naming and wild/opposing wording");
    }

    if (tcgMessage != NULL && tcgMessageH != NULL && tcgSrc != NULL
     && battleUtil != NULL && playerController != NULL)
    {
        Check(strstr(tcgMessageH, "#define TCG_SLOT_NAME_BUFFER_LEN (POKEMON_NAME_LENGTH + 16)") != NULL
           && strstr(tcgMessage, "u8 ownName[TCG_SLOT_NAME_BUFFER_LEN];") != NULL
           && strstr(tcgMessage, "u8 ownNameMid[TCG_SLOT_NAME_BUFFER_LEN];") != NULL
           && strstr(tcgMessage, "u8 targetName[TCG_SLOT_NAME_BUFFER_LEN];") != NULL
           && strstr(tcgMessage, "u8 name[TCG_SLOT_NAME_BUFFER_LEN];") != NULL
           && strstr(tcgMessage, "[POKEMON_NAME_LENGTH + 8]") == NULL
           && strstr(tcgSrc, "[POKEMON_NAME_LENGTH + 8]") == NULL
           && strstr(tcgSrc, "sTcgSummonedNames[2][TCG_SLOT_NAME_BUFFER_LEN];") != NULL
           && strstr(battleUtil, "[POKEMON_NAME_LENGTH + 8]") == NULL
           && strstr(playerController, "[POKEMON_NAME_LENGTH + 8]") == NULL,
              "TCG slot-name buffers fit 'The opposing <name>' without overlapping StringCopy or stack corruption");
    }

    if (battleInterface != NULL)
    {
        Check(strstr(battleInterface, "u8 fontId = FONT_SMALL;") != NULL
           && strstr(battleInterface, "u32 boxWidth = IsOnPlayerSide(battler) ? 32 : 24;") != NULL
           && strstr(battleInterface, "u8 left = (width < boxWidth) ? (u8)(boxWidth - width) : 0;") != NULL
           && strstr(battleInterface, "s16 savedNextX = gSprites[spriteId].data[1];") != NULL
           && strstr(battleInterface, "gSprites[spriteId].data[1] = SPRITE_NONE;") != NULL
           && strstr(battleInterface, "AddSpriteTextPrinterParameterized6(spriteId, fontId, left, 3, 0, 0, sHealthBoxTextColor, 0, text);") != NULL,
              "TCG healthbox card numbers use the healthbox name font (the compact two-letter prefix is kept) and fit the 24px opponent box without sprite text chaining into the battler sprite");
    }

    if (tcgSrc != NULL && battleMain != NULL)
    {
        Check(strstr(tcgProgress, "void TcgSave_RecordBattleStats(bool8 won)") != NULL
           && strstr(tcgProgress, "TcgCollectDeckCard(gDefaultDecks[deckIndex].cards[i], seen, &seenCount);") != NULL
           && strstr(tcgProgress, "progress[i].previousWins = won ? TcgWins_GetEffectiveWins(TcgSave_GetCardWonCount(seen[i])) : 0;") != NULL
           && strstr(tcgProgress, "TcgSave_AddBattleStat(seen[i], won);") != NULL
           && strstr(tcgProgress, "progress[i].newWins = won ? TcgWins_GetEffectiveWins(TcgSave_GetCardWonCount(seen[i])) : 0;") != NULL
           && strstr(tcgProgress, "TcgWins_Evaluate(progress, seenCount, &result)") != NULL
           && strstr(tcgProgress, "PlayFanfare(MUS_LEVEL_UP);") != NULL
           && strstr(tcgProgress, "SE_EXP") == NULL
           && strstr(battleMain, "SE_EXP") == NULL
           && strstr(battleMain,
              "            bool8 completed = (gBattleOutcome != B_OUTCOME_RAN\n"
              "                            && gBattleOutcome != B_OUTCOME_MON_FLED\n"
              "                            && gBattleOutcome != B_OUTCOME_PLAYER_TELEPORTED);\n\n"
              "            if (TcgWinMilestone_BeginBattleEnd(completed,\n"
              "                    gBattleOutcome == B_OUTCOME_WON))\n"
              "                return;") != NULL,
              "completed TCG battles record unique deck card usage/wins, show one highest milestone with the level-up fanfare and never play the exp-bar sound");

        Check(strstr(tcgSrc, "enginePrinted = (gTcgBattleState.faintMessageMask & sideBit) != 0;") != NULL
           && strstr(tcgSrc, "else if (!enginePrinted)\n    {\n        TcgMessage_GetSlotName(side, slot, name);\n        ptr = StringCopy(line, name);\n        ptr = StringCopy(ptr, TCG_TEXT_FAINTED);") != NULL
           && strstr(tcgSrc, "ptr = StringCopy(ptr, TCG_TEXT_FAINTED);\n        *ptr = EOS;\n        TcgUi_ShowMessageManual(B_WIN_MSG, line);") != NULL
           && strstr(tcgSrc, "void Tcg_ShowWildVictory(void)") != NULL
           && strstr(tcgSrc, "COMPOUND_STRING(\"You defeated the wild\\n\")") != NULL,
              "engine fainted lines are not duplicated and the fallback TCG KO line keeps the wild victory name while staying manual");

        Check(strstr(battleMain, "PlayBGM(MUS_HG_VICTORY_WILD);") != NULL
           && strstr(battleMain, "Tcg_ShowWildVictory();") != NULL
           && strstr(battleMain, "gBattlescriptCurrInstr = BattleScript_PayDayMoneyAndPickUpItems;\n        TCG_LOG") != NULL,
              "TCG wild victory plays the non-TCG wild victory BGM and displays the defeated wild message");
    }

    if (reshow != NULL && battleInterface != NULL && tcgVisual != NULL)
    {
        Check(reshow != NULL
           && CountSubstring(reshow, "TcgBattle_ResetSpriteRuntimeState();") == 2
           && CountSubstring(reshow,
            "        if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || GameMode_IsTcg())\n"
            "            TcgBattle_ResetSpriteRuntimeState();") == 2
           && strstr(battleInterface, "void TcgBattle_ResetSpriteRuntimeState(void)") != NULL
           && strstr(battleInterface,
            "    TcgHealthboxNickCache_Reset();\n"
            "    TcgHealthboxCardCache_Reset();\n"
            "    TcgBenchHpTextCache_Reset();\n"
            "    TcgHealthboxEnergy_Reset();\n"
            "    TcgHpAnim_Reset();") != NULL
           && strstr(battleInterface,
            "    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || GameMode_IsTcg())\n"
            "    {\n"
            "        TcgHealthboxNickCache_Reset();\n"
            "        TcgHealthboxCardCache_Reset();\n"
            "    }") != NULL
           && strstr(battleInterface, "gHealthboxSpriteIds[b] = MAX_SPRITES;\n        gBattlerSpriteIds[b] = MAX_SPRITES;") != NULL,
              "menu reshow invalidates stale TCG bench/healthbox sprite ids and nickname/card caches after ResetSpriteData, Safari included");

        Check(strstr(battleInterface, "void TcgBench_InvalidateVisualCaches(void)") != NULL
           && strstr(battleInterface, "sTcgBenchIconDirtyMask & TCG_BENCH_ICON_DIRTY_BIT(side, slot)") != NULL
           && strstr(battleInterface, "GetMonIconPtr(species, personality)") != NULL
           && CountSubstring(tcgVisual, "TcgBench_InvalidateVisualCaches();") >= 5
           && strstr(battleInterface, "TcgBench_InvalidateVisualCaches();\n            UpdateTcgBenchHealthboxes();") != NULL
           && strstr(tcgVisual, "if (!switching") != NULL,
              "post-animation refreshes reload Bench icon/HP digit tiles and skip switching Actives");

        Check(strstr(tcgVisual, "if (sTcgSwitchSmokeMask & (1u << side))\n        return; // the switch task commits the incoming Active and healthbox") != NULL
           && strstr(tcgVisual, "TcgHpBarAnim_CancelBattler(battler);") != NULL,
              "deferred visual settle leaves the in-progress switch to its owner task");
        Check(strstr(tcgVisual, "if (sTcgSwitchSmokeMask & (1u << GetBattlerSide(battler)))\n        return; // the switch task owns reveal order until the ball release") != NULL
           && strstr(tcgVisual, "switching = (sTcgSwitchSmokeMask & (1u << GetBattlerSide(b))) != 0;\n        // The switch task owns reveal order") != NULL
           && strstr(tcgVisual, "if (!switching\n         && gBattlerSpriteIds[b] < MAX_SPRITES") != NULL,
              "generic visibility restores skip a switching side so the incoming TCG mon is only revealed by its ball send-out");
    }

    {
        char *tcgCards = ReadSourceFile("src/data/tcg_cards.h");
        Check(tcgCards != NULL
           && strstr(tcgCards, "static const u8 sCardM2Desc_41[] = _(\"Search deck for a Basic\\nmatching this Pokémon.\");") != NULL
           && strstr(tcgCards, "Flip coin. Heads: Bench") == NULL,
              "Sprout's card description matches its unconditional deck-search effect with Pokémon wording");
        Check(tcgCards != NULL
           && strstr(tcgCards, "\\nmon ") == NULL
           && strstr(tcgCards, "Pokemon") == NULL
           && strstr(tcgCards, "POKéMON TRADER") != NULL,
              "TCG card descriptions use Pokémon wording instead of mon/Pokemon while names stay uppercase");
        free(tcgCards);
    }

    if (playerController != NULL && opponentController != NULL
     && tcgVisual != NULL && tcgSrc != NULL)
    {
        Check(strstr(tcgVisual, "void TcgAnim_AbortAndReset(void)") != NULL
           && strstr(playerController, "TcgAnim_AbortAndReset();") != NULL
           && strstr(opponentController, "TcgAnim_AbortAndReset();") != NULL
           && strstr(playerController, "data[3] > 600") != NULL
           && strstr(opponentController, "data[4] > 600") != NULL,
              "long Trainer animations finish before timeout and abort/reset cleanly if they exceed it");
        Check(strstr(playerController, "enum BattlerId playerBattler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);") != NULL
           && strstr(playerController, "if (b == playerBattler)\n            continue;\n        EndBounceEffect(b, BOUNCE_HEALTHBOX);\n        EndBounceEffect(b, BOUNCE_MON);") != NULL
           && strstr(playerController, "DoBounceEffect(playerBattler, BOUNCE_HEALTHBOX, 7, 1);") != NULL
           && strstr(playerController, "DoBounceEffect(playerBattler, BOUNCE_MON, 7, 1);") != NULL,
              "action prompt only bounces the player's Active and clears stale rival bounces");
        Check(strstr(tcgSrc, "u8 *TcgFormatCardCode(u16 cardId, u8 *dest)") != NULL
           && strstr(tcgSrc, "u8 *TcgFormatCardCodeName(u16 cardId, u8 *dest)") != NULL
           && strstr(tcgSrc, "case 'A': first = 'A'; second = 'M'; break; // Ambition") != NULL
           && strstr(tcgSrc, "case 'B': first = 'B'; second = 'E'; break; // Beginning") != NULL
           && strstr(tcgSrc, "case 'M': first = 'P'; second = 'R'; break; // Promo") != NULL,
              "two-letter expansion code helpers cover Ambition/Beginning/Promo and prefix card names");
        Check(strstr(tcgText, "const u8 TCG_TEXT_PROMOTE_CONFIRM_PREFIX[] = _(\"Put \");") != NULL
           && strstr(tcgText, "const u8 TCG_TEXT_PROMOTE_CONFIRM_SUFFIX[] = _(\" as your\\nnew Active Pok") != NULL
           && strstr(tcgMessageH, "extern const u8 TCG_TEXT_PROMOTE_CONFIRM_PREFIX[];") != NULL
           && strstr(tcgMessageH, "extern const u8 TCG_TEXT_PROMOTE_CONFIRM_SUFFIX[];") != NULL
           && strstr(playerController, "static void TcgPlayer_ShowPromotionConfirm(enum BattlerId battler, u8 slot)") != NULL
           && strstr(playerController, "gBattlerControllerFuncs[battler] = TcgPlayer_PromotionConfirmInput;") != NULL
           && strstr(playerController, "TcgMessage_Reset();\n\n        if (choice == 0)\n            TcgPlayer_CommitPromotion(battler);\n        else\n            TcgPlayer_CancelPromotionConfirm(battler);") != NULL
           && strstr(playerController, "TcgPlayer_ShowPromotionConfirm(battler, slot);\n            return;") != NULL
           && strstr(playerController, "TcgPlayer_CancelPromotionConfirm(battler);") != NULL
           && strstr(playerController, "gMultiUsePlayerCursor = 1;\n    BattleCreateYesNoCursorAt(1);") != NULL,
              "choosing a Bench replacement opens a Yes/No confirmation and only promotes on Yes, cancel restores selection");
        Check(strstr(battleInterface, "bool8 showMaxHp") == NULL
           && strstr(battleInterface, "u8 *ptr = ConvertIntToDecimalStringN(lineBuf, hp, STR_CONV_MODE_LEFT_ALIGN, 3);\n                *ptr = EOS;") != NULL
           && strstr(battleInterface, "Bench\n                // labels always show a single HP value") != NULL,
              "TCG Bench healthboxes always show a single HP value instead of hp/maxHp");
        Check(strstr(tcgVisual, "void TcgAnim_RestoreBattleLayerForAnimation(u16 animationId)") != NULL
           && strstr(tcgVisual, "DrawMainBattleBackground();\n    TcgBattleBg_ApplyLayout();\n    TcgUi_RestoreBattlePalettes();\n    TcgUi_ClearWindowWithBattleFill(B_WIN_MSG);") != NULL
           && strstr(tcgVisual, "if (TcgUi_IsSuspended() || TcgMessage_IsBusyRaw())\n        return;\n    LoadBattleTextboxAndBackground();") == NULL,
              "TCG background-animation restore reloads only the BG3 environment and never rebuilds BG0's live textbox map");
        Check(strstr(opponentController, "if (TcgMessage_IsBusy())\n                return;\n            TcgMessage_Reset();\n            data[0] = 2;") != NULL
           && strstr(opponentController, "if (TcgMessage_IsPrinting(B_WIN_MSG))") != NULL
           && strstr(playerController, "static void TcgPlayer_EndTurnWait(enum BattlerId battler)\n{\n    if (TcgMessage_IsBusy())\n        return;\n\n    TcgPlayerFlow_EndWatch();") != NULL
           && strstr(battleMain, "gFieldStatuses &= ~STATUS_FIELD_ION_DELUGE;\n\n    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))\n        BattlePutTextOnWindow(gText_EmptyString3, B_WIN_MSG);") != NULL
           && strstr(tcgSrc, "TcgUi_ShowMessageManual(B_WIN_MSG, line);") != NULL,
               "finished TCG messages persist until the next print while slow printing resets watchdogs and never cuts the rival Energy announcement");
    }

    {
        char *trainerRules = ReadSourceFile("src/tcg_trainer_rules.c");
        Check(trainerRules != NULL
           && strstr(trainerRules, "TCG_TRAINER_RULE(CARD_PROFESSOR_OAK,       TCG_TRAINER_TARGET_NONE,       B_ANIM_HELD_ITEM_EFFECT),") != NULL
           && strstr(trainerRules, "TCG_TRAINER_RULE(CARD_GAMBLER,             TCG_TRAINER_TARGET_NONE,       B_ANIM_HELD_ITEM_EFFECT),") != NULL
           && strstr(trainerRules, "B_ANIM_RAINBOW") == NULL,
              "Professor Oak and Gambler use a safe draw animation instead of the background-changing rainbow sequence");
        free(trainerRules);
    }

    if (tcgText != NULL)
    {
        Check(strstr(tcgText, "const u8 TCG_TEXT_FAINTED[] = _(\" fainted!\");") != NULL
           && strstr(tcgText, "was knocked") == NULL
           && CountSubstring(tcgText, "takes the 1st turn!\\p") == 3,
              "TCG fallback KO narration uses the same fainted wording as non-TCG battles");
        Check(strstr(tcgText, "const u8 TCG_TEXT_DISABLED_PREFIX[] = _(\"{COLOR 11}{SHADOW 15}\");") != NULL
           && CountSubstring(tcgText, "{COLOR 11}{SHADOW 15}") == 7
           && strstr(tcgText, "{COLOR 8}{SHADOW 0}") == NULL,
              "unavailable moves, FIGHT and ENERGY keep the normal window style with a light gray foreground");
        Check(strstr(tcgText, "const u8 TCG_TEXT_RETREAT_LABEL[] = _(\"RETREAT\");") != NULL,
              "Retreat uses the uppercase move-label style");
        Check(strstr(tcgText, "const u8 *TcgCard_GetName(const struct TcgCardInfo *info)") != NULL
           && strstr(tcgText, "if (info->name != NULL)\n        return info->name;") != NULL
           && strstr(tcgText, "return GetItemName((enum Item)info->equivItemId);") != NULL
           && strstr(tcgText, "return GetSpeciesName(info->species);") != NULL
           && strstr(tcgText, "ch >= CHAR_A") == NULL,
              "TcgCard_GetName returns canonical uppercase species/item names without title-casing");
        Check(strstr(tcgText, "const u8 *TcgCard_GetDescription(const struct TcgCardInfo *info)") != NULL
           && strstr(tcgText, "return GetItemDescription((enum Item)info->equivItemId);") != NULL,
              "TcgCard_GetDescription falls back to the mapped item description");
    }

    {
        char *battleControllersSrc = ReadSourceFile("src/battle_controllers.c");
        char *commandsRestoreSrc = ReadSourceFile("src/battle_script_commands.c");
        Check(battleControllersSrc != NULL && commandsRestoreSrc != NULL
           && strstr(battleControllersSrc, "if (!TcgMove_IsCardMove(battler, move))\n                    TcgAnim_EnsureActiveVisible();") != NULL
           && strstr(commandsRestoreSrc, "TcgMove_ApplyPostAnimationEffect(gBattlerAttacker, gBattlerTarget, gCurrentMove);\n        }\n        // Restore after the card effect so a forced switch mask is already\n        // set and Whirlwind's slid-off target stays offscreen.\n        TcgAnim_EnsureActiveVisible();") != NULL,
              "TCG card Active restore runs after post-animation effects so Whirlwind's slid-off target stays offscreen for a forced switch");
        free(battleControllersSrc);
        free(commandsRestoreSrc);
    }

    if (battleUtil != NULL)
    {
        Check(strstr(battleUtil, "slot = TcgMove_GetCardMoveSlot(ctx->battlerAtk, ctx->move);\n    if (slot != 0xFF)\n        desc = TcgChallenges_GetAttackDescription(info, slot);") != NULL
           && strstr(battleUtil, "desc = GetMoveDescription(attackMove);") != NULL,
              "coin-flip text detection falls back to the canonical move description when the card shares it");
    }

    if (battleAnimUtil != NULL && battleAnimSrc != NULL && battleMain != NULL
     && reshow != NULL && spriteSrc != NULL)
    {
        Check(strstr(battleAnimUtil, "if (!TcgBattleAnim_EnsureSpritePalette(gBattleAnimArgs[0]))") != NULL
           && strstr(battleAnimUtil, "if (paletteIndex >= 16)") != NULL
           && strstr(battleAnimUtil, "StartBlendAnimSpriteColor(taskId, 1u << (paletteIndex + 16));") != NULL
           && strstr(battleAnimUtil, "selectedPalettes = (u32)(u16)gTasks[taskId].data[0]") != NULL
           && strstr(battleAnimUtil, "| ((u32)(u16)gTasks[taskId].data[1] << 16);") != NULL,
              "particle palette blends fail closed when the tag is missing and never sign-extend the palette mask");
        Check(strstr(battleAnimSrc, "bool32 TcgBattleAnim_ReclaimUnusedPalette(void)") != NULL
           && strstr(battleAnimSrc, "bool32 TcgBattleAnim_EnsureSpritePalette(u32 tag)") != NULL
           && CountSubstring(battleAnimSrc, "if (template->paletteTag != 0 && template->paletteTag != TAG_NONE\n     && !TcgBattleAnim_EnsureSpritePalette(template->paletteTag))") == 2
           && strstr(spriteSrc, "TcgBattleAnim_ReclaimUnusedPalette()") != NULL
           && CountSubstring(battleMain, "gReservedSpritePaletteCount = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? 2 : MAX_BATTLERS_COUNT;") >= 3
           && CountSubstring(reshow, "gReservedSpritePaletteCount = (gBattleTypeFlags & BATTLE_TYPE_TCG) ? 2 : MAX_BATTLERS_COUNT;") >= 2,
              "TCG reserves two OBJ palette banks and reclaims unused helper palettes before animation loads");
        Check(strstr(battleAnimSrc, "Helper\n    // sprites such as SimplePaletteBlend use paletteTag 0 (no palette)") != NULL
           && CountSubstring(battleAnimSrc, "if (template->paletteTag != 0 && template->paletteTag != TAG_NONE") == 2,
              "palette-less helper sprites (SimplePaletteBlend/ComplexPaletteBlend) still spawn so attack background tints play");
    }

    if (battleControllers != NULL && tcgVisual != NULL)
    {
        Check(strstr(battleControllers, "void BtlController_HandleFaintAnimation(enum BattlerId battler)\n{\n    // A lingering idle/feedback bounce overwrites the battler's y2 every frame,\n    // so the player's faint slide (Controller_FaintPlayerMon waits for y + y2 to\n    // pass the screen bottom) can never finish. Drop any bounce before the KO\n    // animation starts.\n    EndBounceEffect(battler, BOUNCE_HEALTHBOX);\n    EndBounceEffect(battler, BOUNCE_MON);\n    SetHealthboxSpriteInvisible(gHealthboxSpriteIds[battler]);") != NULL
           && strstr(tcgVisual, "if (battler < gBattlersCount\n             && !ChallengeMenu_IsAutoBattleActive()\n             && IsBattlerAlive(battler))\n                DoBounceEffect(battler, BOUNCE_MON, 7, 1);") != NULL,
               "faint animations clear lingering bounces and AUTO BATTLES does not start new switch-smoke bounces");
    }

    if (battleGfxSfx != NULL)
    {
        Check(strstr(battleGfxSfx, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n    {\n        // TCG table animations run outside a battle script") != NULL
           && strstr(battleGfxSfx, "gBattlerAttacker = atkBattler;\n        gBattlerTarget = defBattler;\n        gEffectBattler = defBattler;") != NULL
           && strstr(battleGfxSfx, "gBattleAnimAttacker = atkBattler;\n    gBattleAnimTarget = defBattler;") != NULL,
              "TCG table animations sync battle-script battler globals so ItemSteal targets the card owner's Active");
    }

    if (battleInterface != NULL && playerController != NULL
     && opponentController != NULL && tcgVisual != NULL)
    {
        Check(strstr(battleInterface, "void TcgBench_PlaySlotFeedback(u8 side, u8 slot)") != NULL
           && strstr(battleInterface, "static void Task_TcgBenchFeedback(u8 taskId)") != NULL
           && strstr(battleInterface, "if (++sTcgBenchFeedbackFrame > TCG_BENCH_FEEDBACK_FRAMES)") != NULL
           && strstr(playerController, "DoBounceEffect(2,") == NULL
           && strstr(playerController, "DoBounceEffect(3,") == NULL
           && strstr(opponentController, "DoBounceEffect(2 +") == NULL
           && strstr(opponentController, "DoBounceEffect(3,") == NULL
           && strstr(tcgVisual, "DoBounceEffect(2 +") == NULL,
              "TCG Bench feedback bounces the slot icon/HP with a finite task and never slides the shared Bench frame");
    }

    if (playerController != NULL && tcgTrainerCards != NULL)
    {
        Check(strstr(playerController, "case TCG_EVOLVE_NO_TARGET:\n                    if (slot > 0 && !TcgPlayer_BenchSlotAlive(slot))\n                        TcgFieldSelection_ShowErrorAndPrompt(TCG_TEXT_BENCH_EMPTY);") != NULL,
              "selecting an empty Bench slot with an evolution card reports That Bench slot is empty!");
        Check(strstr(playerController, "if (!TcgHand_InsertCard(sTcgFieldSelectCard,\n                                    gTcgBattleState.pendingHandCardIndex))\n                RecordDiscardedCard(B_SIDE_PLAYER, sTcgFieldSelectCard);") != NULL
           && strstr(playerController, "if (!TcgHand_InsertCard(gTcgBattleState.pendingTrainerCard,\n                                gTcgBattleState.pendingHandCardIndex))") != NULL
           && strstr(tcgTrainerCards, "TcgHand_InsertCard(gTcgBattleState.pendingTrainerCard,") != NULL,
              "cancelling an evolution or targeted Trainer card restores its exact original hand slot");
    }

    if (battleInterface != NULL && tcgVisual != NULL)
    {
        Check(strstr(battleInterface, "gSprites[spriteId].data[1] = SPRITE_NONE;\n    gSprites[spriteId].data[2] = SPRITE_NONE;\n    // FONT_SMALL_NARROWER keeps \"100/100\" (28 px) fully inside the 32 px HP\n    // sprite; FONT_SMALL_NARROW needs 35 px and clipped the last digit.\n    AddSpriteTextPrinterParameterized6(spriteId, FONT_SMALL_NARROWER, 0, 1, 0, 0, sHealthBoxTextColor, 0, text);") != NULL
           && strstr(battleInterface, "void TcgBattle_EnsureHealthboxPriority(void)") != NULL
           && strstr(battleInterface, "u8 oamPriority = 1;") != NULL
           && strstr(battleInterface, "TryToggleHealboxVisibility(priority, healthboxLeftSpriteId, healthboxRightSpriteId, healthbarSpriteId);") != NULL,
              "TCG Bench HP labels terminate the sprite text chain, use the narrower font so 100/100 fits, and healthboxes keep OAM priority 1 over BG0 dialogue during animations");
        Check(strstr(tcgVisual, "if (gAnimScriptActive || TcgAnim_IsBusy() || TcgSpecialAnimationActive()\n     || !IsBattleAnimScriptIdle() || gBattleControllerExecFlags != 0)\n        return;") != NULL,
              "deferred TCG visual settle waits for active move/table/special animations to finish");
        Check(strstr(tcgVisual, "if (TcgBattlerSpriteIsValid(battler))\n    {\n        spriteId = gBattlerSpriteIds[battler];\n        BattleLoadMonSpriteGfx(mon, battler);") != NULL
           && strstr(tcgVisual, "copying the 64x64 picture would\n    // overwrite neighbouring OBJ tiles. Rebuild a missing battler sprite instead.") != NULL,
              "TCG evolution refresh only DMA-copies into the battler's own live sprite and rebuilds stale slots");
    }

    free(tcgSrc);
    free(tcgText);
    free(tcgMessage);
    free(tcgAttackRules);
    free(tcgVisual);
    free(battleInterface);
    free(battleUtil);
    free(battleMain);
    free(playerController);
    free(opponentController);
    free(reshow);
    free(battleAnimSrc);
    free(battleAnimUtil);
    free(battleControllers);
    free(battleGfxSfx);
    free(tcgTrainerCards);
    free(spriteSrc);
    free(energyIcons);
    free(energyIconsHeader);
    free(energyIconPal);
}

static void TestTcgCardNameDerivationInHost(void)
{
    static const u8 sExpectedBulbasaur[] = {
        CHAR_B, CHAR_U, CHAR_L, CHAR_B, CHAR_A, CHAR_S, CHAR_A, CHAR_U, CHAR_R, EOS
    };
    static const u8 sExpectedMetapod[] = {
        CHAR_M, CHAR_E, CHAR_T, CHAR_A, CHAR_P, CHAR_O, CHAR_D, EOS
    };
    static const u8 sExpectedNidoranF[] = {
        CHAR_N, CHAR_I, CHAR_D, CHAR_O, CHAR_R, CHAR_A, CHAR_N, CHAR_FEMALE, EOS
    };
    static const u8 sExpectedNidoranM[] = {
        CHAR_N, CHAR_I, CHAR_D, CHAR_O, CHAR_R, CHAR_A, CHAR_N, CHAR_MALE, EOS
    };
    static const u8 sExplicitName[] = "ExplicitCard";
    struct TcgCardInfo info;
    const u8 *bulbasaur;
    const u8 *metapod;
    const u8 *nidoranF;
    const u8 *nidoranM;

    memset(&info, 0, sizeof(info));
    Check(TcgCard_GetName(NULL) == NULL, "TcgCard_GetName returns NULL for a missing card");

    info.name = sExplicitName;
    info.species = SPECIES_BULBASAUR;
    Check(TcgCard_GetName(&info) == sExplicitName,
          "variant/Trainer card names stay explicit and bypass species derivation");

    info.name = NULL;
    info.species = SPECIES_BULBASAUR;
    bulbasaur = TcgCard_GetName(&info);
    info.species = SPECIES_METAPOD;
    metapod = TcgCard_GetName(&info);
    info.species = SPECIES_NIDORAN_F;
    nidoranF = TcgCard_GetName(&info);
    info.species = SPECIES_NIDORAN_M;
    nidoranM = TcgCard_GetName(&info);

    Check(bulbasaur == GetSpeciesName(SPECIES_BULBASAUR)
       && metapod == GetSpeciesName(SPECIES_METAPOD)
       && nidoranF == GetSpeciesName(SPECIES_NIDORAN_F)
       && nidoranM == GetSpeciesName(SPECIES_NIDORAN_M),
          "derived card names return canonical species names directly");
    Check(memcmp(bulbasaur, sExpectedBulbasaur, sizeof(sExpectedBulbasaur)) == 0
       && memcmp(metapod, sExpectedMetapod, sizeof(sExpectedMetapod)) == 0,
          "derived card names preserve canonical uppercase species text");
    Check(memcmp(nidoranF, sExpectedNidoranF, sizeof(sExpectedNidoranF)) == 0
       && memcmp(nidoranM, sExpectedNidoranM, sizeof(sExpectedNidoranM)) == 0,
          "Nidoran card names preserve the same gender glyphs as species names");

    memset(&info, 0, sizeof(info));
    info.species = SPECIES_NONE;
    info.equivItemId = ITEM_POTION;
    Check(TcgCard_GetName(&info) == sStubItemName,
          "Trainer/item cards reuse the mapped item name when no species exists");
    Check(TcgCard_GetDescription(&info) == sStubItemDescription,
          "Trainer/item cards fall back to the mapped item description");
    info.description = sExplicitName;
    Check(TcgCard_GetDescription(&info) == sExplicitName,
          "an explicit card description still overrides the item fallback");
    info.description = NULL;
    info.equivItemId = ITEM_NONE;
    Check(TcgCard_GetName(&info) == NULL && TcgCard_GetDescription(&info) == NULL,
          "missing species and item mappings return NULL text instead of stale data");
    Check(TcgCard_GetDescription(NULL) == NULL,
          "TcgCard_GetDescription handles a NULL card safely");

    {
        enum { HOST_FONT_NORMAL = 1, HOST_FONT_NARROW = 7 };
        static const u8 sWithPokemon[] = {
            CHAR_S, CHAR_w, CHAR_i, CHAR_t, CHAR_c, CHAR_h, CHAR_SPACE,
            CHAR_P, CHAR_o, CHAR_k, CHAR_e_ACUTE, CHAR_m, CHAR_o, CHAR_n,
            CHAR_PERIOD, EOS
        };
        static const u8 sExpectedPkmn[] = {
            CHAR_S, CHAR_w, CHAR_i, CHAR_t, CHAR_c, CHAR_h, CHAR_SPACE,
            CHAR_PK, CHAR_MN, CHAR_PERIOD, EOS
        };
        static const u8 sBadLineOnly[] = {
            CHAR_f, CHAR_r, CHAR_o, CHAR_m, CHAR_SPACE, CHAR_1, CHAR_SPACE,
            CHAR_o, CHAR_f, CHAR_SPACE, CHAR_y, CHAR_o, CHAR_u, CHAR_r, CHAR_SPACE,
            CHAR_P, CHAR_o, CHAR_k, CHAR_e_ACUTE, CHAR_m, CHAR_o, CHAR_n,
            CHAR_PERIOD, EOS
        };
        static const u8 sBadLineCompact[] = {
            CHAR_f, CHAR_r, CHAR_o, CHAR_m, CHAR_SPACE, CHAR_1, CHAR_SPACE,
            CHAR_o, CHAR_f, CHAR_SPACE, CHAR_y, CHAR_o, CHAR_u, CHAR_r, CHAR_SPACE,
            CHAR_PK, CHAR_MN, CHAR_PERIOD, EOS
        };
        static const u8 sMixedLines[] = {
            CHAR_P, CHAR_o, CHAR_k, CHAR_e_ACUTE, CHAR_m, CHAR_o, CHAR_n,
            CHAR_PERIOD, CHAR_NEWLINE,
            CHAR_f, CHAR_r, CHAR_o, CHAR_m, CHAR_SPACE, CHAR_1, CHAR_SPACE,
            CHAR_o, CHAR_f, CHAR_SPACE, CHAR_y, CHAR_o, CHAR_u, CHAR_r, CHAR_SPACE,
            CHAR_P, CHAR_o, CHAR_k, CHAR_e_ACUTE, CHAR_m, CHAR_o, CHAR_n,
            CHAR_PERIOD, EOS
        };
        static const u8 sMixedLinesExpected[] = {
            CHAR_P, CHAR_o, CHAR_k, CHAR_e_ACUTE, CHAR_m, CHAR_o, CHAR_n,
            CHAR_PERIOD, CHAR_NEWLINE,
            CHAR_f, CHAR_r, CHAR_o, CHAR_m, CHAR_SPACE, CHAR_1, CHAR_SPACE,
            CHAR_o, CHAR_f, CHAR_SPACE, CHAR_y, CHAR_o, CHAR_u, CHAR_r, CHAR_SPACE,
            CHAR_PK, CHAR_MN, CHAR_PERIOD, EOS
        };
        u8 out[64];
        s32 fullWidth = GetStringWidth(HOST_FONT_NORMAL, sWithPokemon, 0);
        s32 shortLineWidth = GetStringWidth(HOST_FONT_NORMAL, sBadLineOnly, 0);
        s32 compactLineWidth = GetStringWidth(HOST_FONT_NORMAL, sBadLineCompact, 0);

        Check(shortLineWidth > 109 && shortLineWidth > compactLineWidth && compactLineWidth <= 109,
              "host width model places the Potion line between PKMN and full Pokémon widths");

        TcgFormatCardText(sWithPokemon, out, sizeof(out), HOST_FONT_NORMAL, fullWidth);
        Check(memcmp(out, sWithPokemon, sizeof(sWithPokemon)) == 0,
              "TCG description formatter keeps full Pokémon when the line fits");

        TcgFormatCardText(sWithPokemon, out, sizeof(out), HOST_FONT_NORMAL, fullWidth - 1);
        Check(memcmp(out, sExpectedPkmn, sizeof(sExpectedPkmn)) == 0,
              "TCG description formatter falls back to compact PKMN when the line overflows");

        TcgFormatCardText(sBadLineOnly, out, sizeof(out), HOST_FONT_NORMAL, shortLineWidth);
        Check(memcmp(out, sBadLineOnly, sizeof(sBadLineOnly)) == 0,
              "TCG description formatter preserves full Pokémon up to the exact fit width");

        TcgFormatCardText(sBadLineOnly, out, sizeof(out), HOST_FONT_NORMAL, 109);
        Check(shortLineWidth > 109 && compactLineWidth <= 109
           && memcmp(out, sBadLineCompact, sizeof(sBadLineCompact)) == 0,
              "Potion-style overflow line compacts Pokémon to PKMN at bag width");

        TcgFormatCardText(sMixedLines, out, sizeof(out), HOST_FONT_NORMAL, 109);
        Check(memcmp(out, sMixedLinesExpected, sizeof(sMixedLinesExpected)) == 0,
              "line-aware formatting keeps full Pokémon on lines that fit and compacts only overflowing lines");

        TcgFormatCardText(sBadLineOnly, out, sizeof(out), HOST_FONT_NARROW, shortLineWidth);
        Check(memcmp(out, sBadLineOnly, sizeof(sBadLineOnly)) == 0,
              "narrow-font overflows still use the same width-aware rule");

        TcgFormatCardText(sWithPokemon, out, sizeof(out), HOST_FONT_NORMAL, 0);
        Check(memcmp(out, sWithPokemon, sizeof(sWithPokemon)) == 0,
              "zero width disables PKMN compaction");

        info.description = sWithPokemon;
        info.equivItemId = ITEM_NONE;
        Check(TcgCard_GetDescriptionText(&info, out, sizeof(out), HOST_FONT_NORMAL, 0) == out
           && memcmp(out, sWithPokemon, sizeof(sWithPokemon)) == 0,
              "TcgCard_GetDescriptionText returns the shared width-aware description");
        Check(TcgCard_GetDescriptionText(&info, out, sizeof(out), HOST_FONT_NORMAL, fullWidth) == out
           && memcmp(out, sWithPokemon, sizeof(sWithPokemon)) == 0,
              "TcgCard_GetDescriptionText keeps fit Pokémon lines for summary/bag/shop callers");
        Check(TcgCard_GetDescriptionText(&info, out, sizeof(out), HOST_FONT_NORMAL, fullWidth - 1) == out
           && memcmp(out, sExpectedPkmn, sizeof(sExpectedPkmn)) == 0,
              "TcgCard_GetDescriptionText compacts only overflowing lines");
        Check(TcgCard_GetDescriptionText(NULL, out, sizeof(out), HOST_FONT_NORMAL, 109) == NULL,
              "TcgCard_GetDescriptionText fails safely for a missing card");
    }
}

static void TestTcgDeckPcSelectQuantityInHost(void)
{
    char *itemMenu = ReadSourceFile("src/item_menu.c");
    char *storage = ReadSourceFile("src/pokemon_storage_system.c");
    char *tcgSrc = ReadSourceFile("src/tcg.c");
    char *tcgHeader = ReadSourceFile("include/tcg.h");
    char *namingScreen = ReadSourceFile("src/naming_screen.c");

    Check(itemMenu != NULL && storage != NULL && tcgSrc != NULL && tcgHeader != NULL
       && namingScreen != NULL,
          "deck PC SELECT quantity sources are readable by the host harness");

    if (itemMenu != NULL)
    {
        Check(strstr(itemMenu, "ACTION_SELECT_CARD, ACTION_SUMMARY,\n    ACTION_DUMMY,       ACTION_CANCEL,") != NULL
           && strstr(itemMenu, "ACTION_SUMMARY,     ACTION_TOSS,\n    ACTION_DUMMY,       ACTION_CANCEL,") != NULL
           && strstr(itemMenu, "ACTION_SELECT_CARD, ACTION_SUMMARY,\n    ACTION_CANCEL,      ACTION_DUMMY,") == NULL
           && strstr(itemMenu, "ACTION_SUMMARY,     ACTION_TOSS,\n    ACTION_CANCEL,      ACTION_DUMMY,") == NULL
           && strstr(itemMenu, "ACTION_SUMMARY]           = {COMPOUND_STRING(\"SUMMARY\"),   {ItemMenu_Summary}},") != NULL
           && strstr(itemMenu, "[ACTION_SELECT_CARD]       = {COMPOUND_STRING(\"SELECT\"),    {ItemMenu_SelectCard}},") != NULL
           && strstr(itemMenu, "[ACTION_DESELECT_CARD]     = {COMPOUND_STRING(\"DESELECT\"),  {ItemMenu_SelectCard}},") != NULL
           && strstr(itemMenu, "ItemMenu_AddCard") == NULL,
              "PC/bag binder context menus keep CANCEL on the right side and SELECT/DESELECT on the top-left");
        Check(strstr(itemMenu, "static bool8 IsTcgPcCardFullySelected(u16 cardId)") != NULL
           && strstr(itemMenu, "if (IsTcgPcCardFullySelected(gSpecialVar_ItemId))\n                gBagMenu->contextMenuItemsBuffer[0] = ACTION_DESELECT_CARD;") != NULL
           && strstr(itemMenu, "if (IsTcgPcCardFullySelected(gSpecialVar_ItemId))\n    {\n        Tcg_SetCardCountInCustomDeckBox(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId, 0);") != NULL,
              "PC binder swaps SELECT to DESELECT once every owned copy is selected and clears it from the deck");
        Check(strstr(itemMenu, "static const u8 sTcgCardBadgeAll1_Gfx[] = INCBIN_U8(\"graphics/bag/select_badge_1.4bpp\");") != NULL
           && strstr(itemMenu, "static const u8 sTcgCardBadgeAll2_Gfx[] = INCBIN_U8(\"graphics/bag/select_badge_2.4bpp\");") != NULL
           && strstr(itemMenu, "static const u8 sTcgCardBadgeSome1_Gfx[] = INCBIN_U8(\"graphics/bag/select_badge_hold_1.4bpp\");") != NULL
           && strstr(itemMenu, "static const u8 sTcgCardBadgeSome2_Gfx[] = INCBIN_U8(\"graphics/bag/select_badge_hold_2.4bpp\");") != NULL
           && strstr(itemMenu, "bool8 allSelected = (selectedCount >= itemSlot.quantity);\n                const u8 *badgeGfx;\n\n                if (allSelected)\n                    badgeGfx = (selectedCount >= 2) ? sTcgCardBadgeAll2_Gfx : sTcgCardBadgeAll1_Gfx;\n                else\n                    badgeGfx = (selectedCount >= 2) ? sTcgCardBadgeSome2_Gfx : sTcgCardBadgeSome1_Gfx;\n                BlitBitmapToWindow(windowId, badgeGfx, 96, y - 1, 24, 16);") != NULL
           && strstr(itemMenu, "TCG_BADGE_SHADOW_RED = 7,\n    TCG_BADGE_SHADOW_GREEN = 8,\n    TCG_BADGE_SHADOW_GRAY = 9,") != NULL
           && strstr(itemMenu, "static const u16 sTcgBadgeShadowPalette[] =\n{\n    RGB(20, 0, 0),\n    RGB(0, 20, 0),\n    RGB(12, 12, 12),\n};") != NULL
           && strstr(itemMenu, "if (GameMode_IsTcg())\n            LoadPalette(sTcgBadgeShadowPalette, BG_PLTT_ID(1) + TCG_BADGE_SHADOW_RED,\n                sizeof(sTcgBadgeShadowPalette));") != NULL
           && strstr(itemMenu, "sText_TcgBadgeQuantity") == NULL
           && strstr(itemMenu, "FONT_TCG_BADGE") == NULL
           && strstr(itemMenu, "selectedCount = Tcg_CountCardInCustomDeckBox(gTcgBattleState.pcCustomBox, itemSlot.itemId);") != NULL,
              "binder PC rows blit pre-rendered x1/x2 badges for all-selected red and partial hold states with badge-fill-matched TCG-only shadows");
        Check(strstr(itemMenu, "selected = Tcg_CountCardInCustomDeckBox(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId);") != NULL
           && strstr(itemMenu, "maxAdd = Tcg_GetCustomDeckAddCapacity(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId, &failure);\n    maxTotal = selected + maxAdd;") != NULL
           && strstr(itemMenu, "if (maxTotal == 0)") != NULL
           && strstr(itemMenu, "if (selected == 0 && maxTotal == 1)\n    {\n        Tcg_SetCardCountInCustomDeckBox(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId, 1);\n        RestoreTcgPcBinderList(taskId, TRUE);\n        return;\n    }") != NULL
           && strstr(itemMenu, "sText_AddCardHowManyVar1[] = _(\"Add how many\\n{STR_VAR_1}?\");") != NULL
           && strstr(itemMenu, "tItemCount = (selected > 0) ? selected : 1;\n    tQuantity = maxTotal;") != NULL
           && strstr(itemMenu, "AddItemQuantityWindow(ITEMWIN_QUANTITY);\n    gTasks[taskId].func = Task_ChooseHowManyToAddCard;") != NULL
           && strstr(itemMenu, "if (AdjustTcgCardQuantity(&tItemCount, tQuantity) == TRUE)") != NULL
           && strstr(itemMenu, "Tcg_SetCardCountInCustomDeckBox(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId, tItemCount);") != NULL,
              "SELECT edits the card total from x0 (deselect) up to the allowed maximum via the shop-style quantity selector");
        Check(strstr(itemMenu, "sText_AlreadyAddedThisCard[] = _(\"You already added\\nthis card!\");") != NULL
           && strstr(itemMenu, "case TCG_ADD_CARD_ALREADY_ADDED:\n        return sText_AlreadyAddedThisCard;") != NULL
           && strstr(itemMenu, "sText_MaxTwoCopiesOrDeckFull[] = _(\"Max 2 copies or\\n20 cards!\");") != NULL
           && strstr(itemMenu, "sText_DeckHas20Cards[] = _(\"This DECK has\\n20 cards!\");") != NULL
           && strstr(itemMenu, "if (GameMode_IsTcg() && gBagPosition.location == ITEMMENULOCATION_PCBOX)\n            gSpecialVar_ItemId = ITEM_NONE;") != NULL,
              "SELECT reports already-added/copy-limit/deck-full separately and PC bag exit skips legacy add");
    }

    if (storage != NULL)
    {
        Check(strstr(storage, "[MSG_CARD_ALREADY_ADDED]   = {COMPOUND_STRING(\"You already added\\nthis card!\"), MSG_VAR_NONE},") != NULL
           && strstr(storage, "Tcg_GetCustomDeckAddCapacity(StorageGetCurrentBox(), gSpecialVar_ItemId, &failure);") != NULL
           && strstr(storage, "PrintMessage(failure == TCG_ADD_CARD_ALREADY_ADDED\n                            ? MSG_CARD_ALREADY_ADDED : MSG_CARD_LIMIT);") != NULL,
              "storage fallback prints already-added instead of the 20-card limit for exhausted owned copies");
        Check(strstr(storage, "gTcgBattleState.pcCustomBox = StorageGetCurrentBox();\n            SaveBoxesToCustomDecks();") != NULL
           && strstr(storage, "GoToBagMenu(ITEMMENULOCATION_PCBOX,\n            GameMode_IsTcg() ? POCKET_BINDER_GRASS : POCKET_ITEMS,\n            CB2_ReturnToPokeStorage);") != NULL,
              "ADD CARDS syncs the target custom box and opens the binder pocket in TCG");
        Check(strstr(storage, "#define TAG_TCG_DISCARD_TINT_PAL 55270") != NULL
           && strstr(storage, "#define TAG_TCG_DISCARD_ITEM_TINT_PAL 55271") != NULL
           && strstr(storage, "static const u8 sTcgDiscardMonLuminance[16] =") != NULL
           && strstr(storage, "static u16 TcgDiscardTintTone(u8 luminance)") != NULL
           && strstr(storage, "BuildTcgDiscardTintPal(tintPal, isItemIcon, atlas);") != NULL
           && strstr(storage, "const u16 *itemPal = TcgCardIcon_GetItemAtlasPaletteColors(atlas);") != NULL
           && strstr(storage, "sprite->oam.paletteNum = palNum;") != NULL
           && strstr(storage, "sprite->oam.objMode = ST_OAM_OBJ_NORMAL;") != NULL
           && strstr(storage, "static bool32 ShouldBoxmonSpriteBeDiscarded(u32 boxId, u32 boxPosition)") != NULL
           && strstr(storage, "if (!GameMode_IsTcg() || !gMain.inBattle)\n        return FALSE;") != NULL
           && strstr(storage, "return (copyIdx <= remainingInDeck + discardCount);") != NULL
           && strstr(storage, "ApplyTcgDiscardTint(sStorage->boxMonsSprites[count], isItemIcon,") != NULL
           && strstr(storage, "ApplyTcgDiscardTint(sStorage->boxMonsSprites[boxPosition], isItemIcon,") != NULL
           && strstr(storage, "RGB(31, 0, 0), RGB(31, 0, 0)") == NULL,
              "in-battle deck view applies an opaque multi-tone red tint palette only to card copies counted in the discard pile, removing their used-card transparency so the discarded art stays readable");
    }

    if (tcgSrc != NULL && tcgHeader != NULL)
    {
        Check(strstr(tcgHeader, "enum TcgAddCardResult") != NULL
           && strstr(tcgHeader, "u8 Tcg_GetCustomDeckAddCapacity(u8 boxId, u16 cardId, u8 *failure);") != NULL
           && strstr(tcgHeader, "u8 Tcg_SetCardCountInCustomDeckBox(u8 boxId, u16 cardId, u8 count);") != NULL
           && strstr(tcgSrc, "u8 Tcg_CountCardInCustomDeckBox(u8 boxId, u16 cardId)") != NULL
           && strstr(tcgSrc, "remainingOwned = (owned > sameCardCount) ? owned - sameCardCount : 0;") != NULL
           && strstr(tcgSrc, "if (remainingOwned == 0)\n                *failure = TCG_ADD_CARD_ALREADY_ADDED;") != NULL
           && strstr(tcgSrc, "u8 Tcg_AddCardsToCustomDeckBox(u8 boxId, u16 cardId, u8 count)") != NULL
           && strstr(tcgSrc, "u8 Tcg_SetCardCountInCustomDeckBox(u8 boxId, u16 cardId, u8 count)\n{") != NULL
           && strstr(tcgSrc, "for (u32 pos = 0; pos < DECK_SIZE; pos++)\n        {\n            u16 species = GetBoxMonDataAt(boxId, pos, MON_DATA_SPECIES);\n            u16 cid = (u16)(GetBoxMonDataAt(boxId, pos, MON_DATA_EXP) & 0xFFFF);\n            if (species != SPECIES_NONE && cid != 0)\n                tempCards[pos] = cid;\n        }") != NULL
           && strstr(tcgSrc, "// Keep every other card (and any empty slot) in place; only add or\n    // remove this card's copies.") != NULL
           && strstr(tcgSrc, "bool8 TryAddCardToCustomDeckBox(u8 boxId, u16 cardId)\n{\n    return Tcg_AddCardsToCustomDeckBox(boxId, cardId, 1) == 1;\n}") != NULL,
              "TCG helpers distinguish exhausted owned copies from copy/deck limits and can set a card's selected total");
    }

    if (namingScreen != NULL)
    {
        Check(strstr(namingScreen, "static const struct NamingScreenTemplate sDeckNamingScreenTemplate =") != NULL
           && strstr(namingScreen, ".title = COMPOUND_STRING(\"DECK NAME?\"),") != NULL
           && strstr(namingScreen, "if (GameMode_IsTcg() && sNamingScreen->templateNum == NAMING_SCREEN_BOX)\n        sNamingScreen->template = &sDeckNamingScreenTemplate;") != NULL,
              "TCG storage naming screen shows DECK NAME? while vanilla keeps BOX NAME?");
    }
}

static void TestTcgBinderSortAndMoveInHost(void)
{
    char *itemSrc = ReadSourceFile("src/item.c");
    char *itemMenu = ReadSourceFile("src/item_menu.c");
    char *itemMenuHeader = ReadSourceFile("include/item_menu.h");

    Check(itemSrc != NULL && itemMenu != NULL && itemMenuHeader != NULL,
          "binder sort and move sources are readable by the host harness");

    if (itemSrc != NULL)
    {
        Check(strstr(itemSrc, "#define TCG_BINDER_ORDER_BITS 10") != NULL
           && strstr(itemSrc, "static EWRAM_DATA u8 sTcgBinderOrder[TCG_BINDER_ORDER_BYTES];") != NULL
           && strstr(itemSrc, "static void TcgBinderOrder_Init(void)") != NULL
           && strstr(itemSrc, "u16 cardId = TcgBinderOrder_Get(i);") != NULL
           && strstr(itemSrc, "if (!GameMode_IsTcg() || save == NULL || save->magic != TCG_SAVE_MAGIC)") != NULL,
              "binder cards render from a packed 10-bit persistent order");
        Check(strstr(itemSrc, "static s32 TcgBinder_CompareByName(u16 a, u16 b)\n{\n    s32 cmp = StringCompare(TcgBinder_GetCardName(a), TcgBinder_GetCardName(b));") != NULL
           && strstr(itemSrc, "static s32 TcgBinder_CompareByAmount(u16 a, u16 b)\n{\n    u16 countA = TcgSave_GetCardCount(a);\n    u16 countB = TcgSave_GetCardCount(b);") != NULL
           && strstr(itemSrc, "static u16 TcgBinder_GetCodePrefix(u8 setCode)") != NULL
           && strstr(itemSrc, "case 'A': return (u16)(('A' << 8) | 'M'); // Ambition") != NULL
           && strstr(itemSrc, "case 'B': return (u16)(('B' << 8) | 'E'); // Beginning") != NULL
           && strstr(itemSrc, "if (countA > countB)\n        return -1;") != NULL,
              "binder sort modes order by card name only, quantity descending, and displayed code");
        Check(strstr(itemSrc, "void SortTcgBinderPocket(enum Pocket pocketId, enum BagSortOptions type)") != NULL
           && strstr(itemSrc, "while (j > 0 && TcgBinder_CompareCards(cards[j - 1], key, type) > 0)") != NULL
           && strstr(itemSrc, "void MoveTcgBinderCardInPocket(enum Pocket pocketId, u32 from, u32 to)") != NULL
           && strstr(itemSrc, "if (IsTcgBagPocket(pocketId))\n    {\n        MoveTcgBinderCardInPocket(pocketId, from, to);\n        return;\n    }") != NULL,
              "binder count order is sortable and SELECT-driven moves persist without touching card counts");
    }

    if (itemMenu != NULL)
    {
        Check(strstr(itemMenu, "static const u8 sBagMenuSortBinderCards[] =\n{\n    ACTION_BY_NAME,\n    ACTION_BY_AMOUNT,\n    ACTION_BY_INDEX,\n    ACTION_CANCEL,\n};") != NULL
           && strstr(itemMenu, "case POCKET_BINDER_TRAINER:\n        gBagMenu->contextMenuItemsPtr = sBagMenuSortBinderCards;") != NULL
           && strstr(itemMenu, "if ((gBagMenu->numItemStacks[gBagPosition.pocket] - 1) <= 1) //can't sort with 0 or 1 item in bag") != NULL
           && strstr(itemMenu, "static void StartItemSwap(u8 taskId)") != NULL
           && strstr(itemMenu, "if (IsBinderBagPocket(gBagPosition.pocket))\n        GetItemNameFromPocket(gStringVar1, GetBagItemId(gBagPosition.pocket, tListPosition));") != NULL
           && strstr(itemMenu, "if (IsBinderBagPocket(pocket->id))\n    {\n        SortTcgBinderPocket(pocket->id, type);\n        return;\n    }") != NULL
           && strstr(itemMenu, "// TMHMs/berries are numbered; no swapping.") != NULL
           && strstr(itemMenu, "Binder cards are virtual views, and TMHMs/berries are numbered; no swapping.") == NULL,
              "binder START offers NAME/AMOUNT/INDEX and SELECT enters the same move flow as vanilla pockets");
    }

    if (itemMenuHeader != NULL)
    {
        Check(strstr(itemMenuHeader, "void SortTcgBinderPocket(enum Pocket pocketId, enum BagSortOptions type);") != NULL
           && strstr(itemMenuHeader, "void MoveTcgBinderCardInPocket(enum Pocket pocketId, u32 from, u32 to);") != NULL,
              "binder sort and move helpers are exported to the bag menu");
    }

    free(itemSrc);
    free(itemMenu);
    free(itemMenuHeader);
}

static void TestNonTcgIsolationRegressionsInHost(void)
{
    char *summary = ReadSourceFile("src/pokemon_summary_screen.c");
    char *itemMenu = ReadSourceFile("src/item_menu.c");
    char *m4a = ReadSourceFile("src/m4a.c");
    char *reshow = ReadSourceFile("src/reshow_battle_screen.c");
    const char *bagFunction = NULL;
    const char *reshowSync = NULL;

    Check(summary != NULL && itemMenu != NULL && m4a != NULL && reshow != NULL,
          "non-TCG isolation regression sources are readable by the host harness");

    if (summary != NULL)
    {
        Check(strstr(summary,
            "    if (cardInfo != NULL)\n"
            "    {\n"
            "        gStringVar1[0] = CHAR_EXTRA_SYMBOL;\n"
            "        gStringVar1[1] = CHAR_NO;\n"
            "        TcgFormatCardNumber(GetMonCardId(mon), gStringVar1 + 2);\n"
            "    }\n"
            "    else\n"
            "    {\n"
            "        StringCopy(gStringVar1, gText_LevelSymbol);\n"
            "        ConvertIntToDecimalStringN(gStringVar2, summary->level, STR_CONV_MODE_LEFT_ALIGN, 3);\n"
            "        StringAppend(gStringVar1, gStringVar2);\n"
            "    }\n") != NULL,
              "non-TCG summary level prefix resolves to Lv/gText_LevelSymbol instead of the card-number glyph");
    }

    if (itemMenu != NULL)
    {
        bagFunction = strstr(itemMenu,
            "static u8 GetSwitchBagPocketDirection(void)\n"
            "{\n"
            "    u8 LRKeys = 0;\n"
            "\n"
            "    if (gBagMenu->pocketSwitchDisabled)\n"
            "        return SWITCH_POCKET_NONE;\n"
            "    if (!GameMode_IsTcg())\n"
            "        LRKeys = GetLRKeysPressed();\n"
            "    if (JOY_NEW(DPAD_LEFT) || LRKeys == MENU_L_PRESSED)\n"
            "    {\n"
            "        PlaySECursorMove(SE_SELECT);\n"
            "        return SWITCH_POCKET_LEFT;\n"
            "    }\n"
            "    if (JOY_NEW(DPAD_RIGHT) || LRKeys == MENU_R_PRESSED)\n"
            "    {\n"
            "        PlaySECursorMove(SE_SELECT);\n"
            "        return SWITCH_POCKET_RIGHT;\n"
            "    }\n"
            "    return SWITCH_POCKET_NONE;\n"
            "}");
        Check(bagFunction != NULL
           && strstr(itemMenu, "if (!GameMode_IsTcg())\n        LRKeys = GetLRKeysPressed();") != NULL,
              "non-TCG bag pocket switching still reads GetLRKeysPressed while TCG binder menus leave LRKeys untouched");
        Check(bagFunction != NULL
           && strstr(bagFunction, "if (JOY_NEW(DPAD_LEFT) || LRKeys == MENU_L_PRESSED)") != NULL
           && strstr(bagFunction, "return SWITCH_POCKET_LEFT;") != NULL
           && strstr(bagFunction, "if (JOY_NEW(DPAD_RIGHT) || LRKeys == MENU_R_PRESSED)") != NULL
           && strstr(bagFunction, "return SWITCH_POCKET_RIGHT;") != NULL,
              "L and R map to left/right vanilla bag pocket switching outside TCG");
    }

    if (m4a != NULL)
    {
        Check(strstr(m4a, "const struct Song *GetSong(int songID, bool32 gbsEnabled)\n{\n    if (gbsEnabled)\n    {\n        const struct GBSSongItem *table = GameMode_IsTcg() ? gTcgGBSSongTable : gGBSSongTable;") != NULL
           && strstr(m4a, "return &table[i].song;") != NULL
           && strstr(m4a, "return &gSongTable[songID];") != NULL,
              "GetSong returns non-TCG gGBSSongTable mappings when GameMode_IsTcg() is false and falls back to gSongTable when GB Sounds is off");
    }

    if (reshow != NULL)
    {
        reshowSync = strstr(reshow,
            "    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n"
            "    {\n"
            "        // Release the ~7 KiB TCG message queue while the battle screen is\n"
            "        // rebuilt. The environment tileset decompressor needs a temporary heap\n"
            "        // buffer after the menu has been freed; keeping the message queue\n"
            "        // allocated can starve that allocation and trip the malloc assert.\n"
            "        // The queue is reallocated lazily on the next TCG message.\n"
            "        TcgMessage_SuspendForFullScreenView();\n"
            "        // The hand/party menu frees these to make room for item-icon sprites.\n"
            "        if (!AllocateMonSpritesGfx())\n"
            "        {\n"
            "            // Heap exhausted: rebuilding the battle screen would dereference NULL\n"
            "            // sprite buffers. Return to the field as a last-resort recovery.\n"
            "            SetMainCallback2(CB2_ReturnToField);\n"
            "            return;\n"
            "        }\n"
            "        for (u8 b = 0; b < gBattlersCount; b++)\n"
            "            SyncBattlerStructFromPartyMon(b);\n"
            "    }\n"
            "    gPaletteFade.bufferTransferDisabled = 1;");
        Check(CountSubstring(reshow, "SyncBattlerStructFromPartyMon(") == 1 && reshowSync != NULL,
              "ReshowBattleScreenAfterMenu only calls SyncBattlerStructFromPartyMon inside the TCG branch and never resyncs battlers in non-TCG battles");
    }

    free(summary);
    free(itemMenu);
    free(m4a);
    free(reshow);
}

static void TestTcgSafariAndWildFleeInHost(void)
{
    char *tcgSrc = ReadSourceFile("src/tcg.c");
    char *mainSrc = ReadSourceFile("src/battle_main.c");
    char *gfxSfx = ReadSourceFile("src/battle_gfx_sfx_util.c");
    char *battleMessage = ReadSourceFile("src/battle_message.c");
    char *commandsSrc = ReadSourceFile("src/battle_script_commands.c");
    char *itemMenu = ReadSourceFile("src/item_menu.c");
    char *opponentSrc = ReadSourceFile("src/battle_controller_opponent.c");
    char *aiMain = ReadSourceFile("src/battle_ai_main.c");
    char *aiHeader = ReadSourceFile("include/battle_ai_main.h");
    char *itemIcons = ReadSourceFile("src/item_menu_icons.c");
    char *battleInterface = ReadSourceFile("src/battle_interface.c");
    char *battleScripts2 = ReadSourceFile("data/battle_scripts_2.s");
    char *tcgMessage = ReadSourceFile("src/tcg_message.c");
    char *itemSrc = ReadSourceFile("src/item.c");
    char *battleControllers = ReadSourceFile("src/battle_controllers.c");

    Check(tcgSrc != NULL && mainSrc != NULL && gfxSfx != NULL
       && battleMessage != NULL && commandsSrc != NULL && itemMenu != NULL
       && opponentSrc != NULL && aiMain != NULL && aiHeader != NULL
       && itemIcons != NULL && battleInterface != NULL
       && battleScripts2 != NULL && tcgMessage != NULL && itemSrc != NULL
       && battleControllers != NULL,
          "TCG Safari and wild flee sources are readable by the host harness");

    if (tcgSrc != NULL)
    {
        Check(strstr(tcgSrc,
            "    // Safari battles keep the vanilla Safari controllers, menu, AI and catch\n"
            "    // rules even when TCG mode is active. They are never card duels.\n"
            "    if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)\n"
            "    {\n"
            "        gBattleTypeFlags &= ~BATTLE_TYPE_TCG;\n"
            "        return;\n"
            "    }") != NULL
           && strstr(tcgSrc,
            "u16 TcgWild_ConvertEnemyToCard(struct Pokemon *mon)\n"
            "{\n"
            "    u16 wildSpecies;\n"
            "    u16 wildHeldItem;\n"
            "    u16 cardId;\n") != NULL
           && strstr(tcgSrc,
            "        u16 cardId = GetMonCardId(&gParties[B_TRAINER_OPPONENT_A][0]);\n"
            "        if (!TcgMon_IsCardMon(&gParties[B_TRAINER_OPPONENT_A][0]))\n"
            "            cardId = TcgWild_ConvertEnemyToCard(&gParties[B_TRAINER_OPPONENT_A][0]);") != NULL
           && strstr(tcgSrc,
            "    CreateTempMonFromCardIdWild(mon, cardId);\n"
            "    if (wildHeldItem != ITEM_NONE)\n"
            "        SetMonData(mon, MON_DATA_HELD_ITEM, &wildHeldItem);\n"
            "    return cardId;") != NULL
           && strstr(tcgSrc,
            "void TcgWild_PrepareEnemyForBattle(void)\n"
            "{\n"
            "    if (!GameMode_IsTcg())\n"
            "        return;\n"
            "    if ((gBattleTypeFlags & BATTLE_TYPE_SAFARI)\n"
            "     || ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n"
            "      && !(gBattleTypeFlags & BATTLE_TYPE_TRAINER)))\n"
            "    {\n"
            "        if (sTcgPreparedEnemyCardId != 0\n"
            "         && GetMonCardId(&gEnemyParty[0]) == sTcgPreparedEnemyCardId\n"
            "         && TcgMon_IsCardMon(&gEnemyParty[0]))\n"
            "        {\n"
            "            sTcgPreparedEnemyCardId = 0;\n"
            "            return;\n"
            "        }\n"
            "        sTcgPreparedEnemyCardId = 0;\n"
            "        TcgWild_ConvertEnemyToCard(&gEnemyParty[0]);\n"
            "    }\n"
            "}") != NULL
           && strstr(battleControllers,
            "    TcgBattle_NormalizeFormat();\n"
            "    // Build the wild TCG card before BattleInitAllSprites creates and paints\n"
            "    // the healthboxes. The initial healthbox must already see the card ID.\n"
            "    TcgWild_PrepareEnemyForBattle();") != NULL,
              "Safari battles stay vanilla while the wild enemy uses the shared TCG card conversion helper before the initial healthbox is created");
    }

    if (mainSrc != NULL)
    {
        Check(strstr(mainSrc,
            "    if (GameMode_IsTcg()\n"
            "     && !(gBattleTypeFlags & BATTLE_TYPE_SAFARI)\n"
            "     && !Tcg_CurrentDeckIsValid())") != NULL,
              "an invalid TCG deck never blocks entering a vanilla Safari battle");
        Check(strstr(mainSrc,
            "    if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n"
            "     || (GameMode_IsTcg() && !(gBattleTypeFlags & BATTLE_TYPE_SAFARI)))\n"
            "    {\n"
            "        if (tableId == B_WIN_PP)") != NULL,
              "Safari keeps vanilla battle window widths in TCG mode");
        Check(strstr(mainSrc,
            "            bool8 completed = (gBattleOutcome != B_OUTCOME_RAN\n"
            "                            && gBattleOutcome != B_OUTCOME_MON_FLED\n"
            "                            && gBattleOutcome != B_OUTCOME_PLAYER_TELEPORTED);\n\n"
            "            if (TcgWinMilestone_BeginBattleEnd(completed,\n"
            "                    gBattleOutcome == B_OUTCOME_WON))\n"
            "                return;") != NULL,
              "a wild mon fleeing does not record a used TCG battle or a loss");
        Check(strstr(mainSrc,
            "    gBattleStruct->safariEscapeFactor = 3;\n"
            "    if (GameMode_IsTcg() && (gBattleTypeFlags & BATTLE_TYPE_SAFARI))\n"
            "    {\n"
            "        // Safari keeps the vanilla controller/menu/AI, but the wild mon was\n"
            "        // already converted to the same TCG card a regular wild encounter\n"
            "        // gets (TcgWild_PrepareEnemyForBattle) so the initial Safari healthbox\n"
            "        // shows the card code and hides gender. Keep a defensive fallback.\n"
            "        u16 safariCardId = GetMonCardId(&gEnemyParty[0]);\n"
            "        if (!TcgMon_IsCardMon(&gEnemyParty[0]))\n"
            "            safariCardId = TcgWild_ConvertEnemyToCard(&gEnemyParty[0]);") != NULL,
              "Safari TCG keeps the already-converted wild enemy and only converts as a defensive fallback");
    }

    if (gfxSfx != NULL)
    {
        Check(CountSubstring(gfxSfx,
            "bool32 tcgBattle = (gBattleTypeFlags & BATTLE_TYPE_TCG) != 0\n"
            "        || (GameMode_IsTcg() && !(gBattleTypeFlags & BATTLE_TYPE_SAFARI));") == 2,
              "Safari uses the vanilla Safari healthbox sheets even when TCG mode is enabled");
    }

    if (battleMessage != NULL)
    {
        Check(strstr(battleMessage,
            "    if (windowId == B_WIN_ACTION_MENU\n"
            "     && (tcgBattleUi\n"
            "      || (GameMode_IsTcg() && !(gBattleTypeFlags & BATTLE_TYPE_SAFARI))))\n"
            "        printerTemplate.fontId = FONT_NARROW;") != NULL,
              "Safari keeps the non-TCG battle font while TCG mode is enabled");
        Check(strstr(battleMessage,
            "[STRINGID_TCG_CARD_PUT_AWAY]                    = COMPOUND_STRING(\"{STR_VAR_2} was put away\\nin the {STR_VAR_3} POCKET.\"),") != NULL,
              "the TCG capture final message reports the card name and bag pocket passively");
    }

    if (commandsSrc != NULL)
    {
        const char *giveCaught = strstr(commandsSrc,
            "static void Cmd_givecaughtmon(void)\n{\n    CMD_ARGS(const u8 *passInstr);");
        const char *giveCaughtState = giveCaught ? strstr(giveCaught,
            "    enum GiveCaughtMonStates state = gBattleCommunication[MULTIUSE_STATE];") : NULL;
        const char *tcgCaptureReturn = giveCaught ? strstr(giveCaught,
            "        gSelectedMonPartyId = PARTY_SIZE;\n"
            "        gBattleCommunication[MULTIUSE_STATE] = 0;\n"
            "        gBattlescriptCurrInstr = cmd->nextInstr;\n"
            "        return;\n"
            "    }\n"
            "\n"
            "    enum GiveCaughtMonStates state") : NULL;
        const char *nonTcgCapture = giveCaught ? strstr(giveCaught,
            "        if (GiveCapturedMonToPlayer(caughtMon) != MON_GIVEN_TO_PARTY") : NULL;
        const char *firstPlayerParty = giveCaught ? strstr(giveCaught, "&gPlayerParty") : NULL;

        Check(strstr(commandsSrc,
            "static void Cmd_givecaughtmon(void)\n"
            "{\n"
            "    CMD_ARGS(const u8 *passInstr);\n"
            "\n"
            "    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || GameMode_IsTcg())\n"
            "    {\n"
            "        // TCG Pocket stores captured cards in the collection, never in\n"
            "        // gPlayerParty or the RPG PC boxes. Handle the capture before the\n"
            "        // vanilla party-full/swap-to-PC state machine so no state can touch\n"
            "        // the overworld party. This also covers Safari battles, which keep\n"
            "        // vanilla Safari rules while TCG mode is enabled.\n") != NULL
           && strstr(commandsSrc,
            "        if (cardId != 0)\n"
            "            AddCardToBag(cardId, 1);") != NULL
           && strstr(commandsSrc,
            "            const struct TcgCardInfo *info = GetTcgCardInfo(cardId);\n"
            "            const u8 *cardName = (info != NULL) ? TcgCard_GetName(info) : NULL;\n"
            "            enum Pocket pocket = GetTcgCardBagPocket(cardId);") != NULL
           && strstr(commandsSrc,
            "            StringCopy(gStringVar3, gPocketNamesStringsTable[pocket]);") != NULL
           && strstr(commandsSrc,
            "        gBattlescriptCurrInstr = cmd->nextInstr;\n"
            "        return;\n"
            "    }\n"
            "\n"
            "    enum GiveCaughtMonStates state") != NULL
           && giveCaught != NULL && giveCaughtState != NULL
           && tcgCaptureReturn != NULL && nonTcgCapture != NULL
           && tcgCaptureReturn < giveCaughtState
           && giveCaughtState < nonTcgCapture
           && (firstPlayerParty == NULL || firstPlayerParty > giveCaughtState)
           && CountSubstring(commandsSrc, "GiveCapturedMonToPlayer(caughtMon)") == 1
           && CountSubstring(commandsSrc, "CopyMonToPC(&gPlayerParty[gSelectedMonPartyId])") == 1
           && strstr(itemSrc, "enum Pocket GetTcgCardBagPocket(u16 cardId)\n{") != NULL,
              "TCG/Safari captures are handled before the vanilla party/PC state machine, use the bag's pocket mapping and never touch gPlayerParty, GiveCapturedMonToPlayer or CopyMonToPC");
        Check(strstr(commandsSrc,
            "    bool8 tcgCapture = ((gBattleTypeFlags & BATTLE_TYPE_TCG) || GameMode_IsTcg());") != NULL
           && strstr(commandsSrc,
            "        gBattlescriptCurrInstr = tcgCapture\n"
            "            ? BattleScript_TryGiveCaughtMonTcg\n"
            "            : cmd->failInstr;") != NULL
           && strstr(commandsSrc,
            "        gBattlescriptCurrInstr = tcgCapture\n"
            "            ? BattleScript_TryCatchMonTcgDexInfo\n"
            "            : cmd->nextInstr;") != NULL
           && strstr(commandsSrc,
            "            if (GameMode_IsTcg())\n"
            "                TcgMessage_SuspendForFullScreenView();\n"
            "            // The capture Pokedex page and the short post-Pokedex capture\n"
            "            // message use the classic presentation: stop the TCG VBlank\n"
            "            // masks/blend so the Pokedex renders uncorrupted, then rebuild the\n"
            "            // battle return screen below as the vanilla textbox.\n"
            "            TcgBattleUi_BeginClassicCaptureEpilogue();\n"
            "            FreeAllWindowBuffers();\n"
            "            gBattleCommunication[TASK_ID] = DisplayCaughtMonDexPage(species,") != NULL
           && strstr(commandsSrc,
            "    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || GameMode_IsTcg())\n"
            "    {\n"
            "        // TCG cards never gain RPG experience") != NULL,
              "TCG/Safari captures keep the Pokedex new-entry page, skip nickname/RPG exp and free the TCG message heap before the page");
    }

    if (tcgSrc != NULL)
    {
        Check(strstr(tcgSrc, "sSavedOverworldParty") == NULL
           && strstr(tcgSrc, "sPartyIsBackedUp") == NULL
           && strstr(tcgSrc,
              "    // TCG has no RPG party: field cards live in gParties only for the duel.\n"
              "    // Clear them on exit so the overworld and vanilla scripts always see an\n"
              "    // empty party, without keeping a permanent 6-mon EWRAM backup.\n"
              "    for (u32 i = 0; i < PARTY_SIZE; i++)\n"
              "    {\n"
              "        ZeroMonData(&gParties[B_TRAINER_PLAYER][i]);\n"
              "        ZeroMonData(&gSaveBlock1Ptr->playerParty[i]);\n"
              "    }\n"
              "    gPartiesCount[B_TRAINER_PLAYER] = 0;\n"
              "    gSaveBlock1Ptr->playerPartyCount = 0;") != NULL,
              "TCG battle end clears the temporary field party instead of maintaining a dead overworld-party backup");
    }

    if (battleScripts2 != NULL)
    {
        Check(strstr(battleScripts2,
            "BattleScript_TryCatchMonTcgDexInfo::\n"
            "\tprintstring STRINGID_PKMNDATAADDEDTODEX\n"
            "\twaitstate\n"
            "\tsetbyte gBattleCommunication, 0\n"
            "\tdisplaydexinfo\n"
            "\tgoto BattleScript_TryGiveCaughtMonTcg\n"
            "BattleScript_TryGiveCaughtMonTcg::\n"
            "\tgivecaughtmon BattleScript_SuccessBallThrowEnd\n"
            "\tprintstring STRINGID_TCG_CARD_PUT_AWAY\n"
            "\twaitmessage B_WAIT_TIME_LONG\n"
            "\tgoto BattleScript_SuccessBallThrowEnd") != NULL,
              "the TCG capture battle script keeps the Pokedex page for new entries and prints the pocket storage message after storing the card");
        Check(strstr(battleScripts2,
            "BattleScript_TryNicknameCaughtMon::\n"
            "\tprintstring STRINGID_GIVENICKNAMECAPTURED\n") != NULL
           && strstr(battleScripts2,
            "\tgivecaughtmon BattleScript_SuccessBallThrowEnd\n"
            "\tprintfromtable gCaughtMonStringIds\n"
            "\twaitmessage B_WAIT_TIME_LONG\n"
            "\tgoto BattleScript_SuccessBallThrowEnd") != NULL,
              "non-TCG captures keep the vanilla nickname and PC-transfer final message flow");
    }

    if (tcgMessage != NULL)
    {
        Check(strstr(tcgMessage,
            "void TcgMessage_SuspendForFullScreenView(void)\n"
            "{\n"
            "    if (sTcgMessageStorage == NULL)\n"
            "        return;") != NULL
           && strstr(tcgMessage,
            "    TcgMessage_ResetInternal(FALSE);\n"
            "    Free(sTcgMessageStorage);\n"
            "    sTcgMessageStorage = NULL;") != NULL,
              "the TCG message heap is released for the Pokedex page and reallocated lazily afterwards");
    }

    if (battleInterface != NULL)
    {
        Check(strstr(battleInterface,
            "    bool32 tcgCardLabels = (gBattleTypeFlags & BATTLE_TYPE_TCG)\n"
            "        || (GameMode_IsTcg()\n"
            "         && (gBattleTypeFlags & BATTLE_TYPE_SAFARI)\n"
            "         && !IsOnPlayerSide(battler));") != NULL
           && strstr(battleInterface,
            "    if (tcgCardLabels)\n"
            "    {\n"
            "        u16 tileNum = gSprites[spriteId].oam.tileNum;") != NULL
           && strstr(battleInterface,
            "            TcgFormatCardCode(cardId, text);\n"
            "            tcgCardText = TRUE;") != NULL,
              "Safari enemy healthbox shows the TCG card code instead of Lv in TCG mode");
    }

    if (itemMenu != NULL && itemIcons != NULL)
    {
        Check(strstr(itemIcons, "CreateSprite(&sBagSpriteTemplate, GameMode_IsTcg() ? 72 : 68, GameMode_IsTcg() ? 68 : 66, 0);") != NULL
           && strstr(itemMenu, "IsSafariBattleBagMenu") == NULL
           && strstr(itemMenu, "if (GameMode_IsTcg())\n        SyncTcgPokedexFlags();") != NULL,
              "the Safari Ball bag keeps the TCG bag presentation while TCG mode is enabled");
    }

    if (opponentSrc != NULL && aiMain != NULL && aiHeader != NULL)
    {
        Check(strstr(aiHeader, "bool32 AI_RoamingCanFlee(enum BattlerId battlerAtk, enum BattlerId battlerDef);") != NULL
           && strstr(aiMain,
            "bool32 AI_RoamingCanFlee(enum BattlerId battlerAtk, enum BattlerId battlerDef)\n"
            "{\n"
            "    bool32 roamerCanFlee = FALSE;\n") != NULL
           && strstr(aiMain,
            "    if (AI_RoamingCanFlee(battlerAtk, battlerDef))\n"
            "        AI_Flee();\n"
            "    return score;\n"
            "}") != NULL,
              "vanilla roamer flee logic is shared with the TCG opponent controller");
        Check(strstr(opponentSrc,
            "static bool32 TcgOpponent_TryWildRoamerFlee(enum BattlerId battler)\n"
            "{\n"
            "    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG)\n"
            "     || (gBattleTypeFlags & BATTLE_TYPE_TRAINER)\n"
            "     || !(gBattleTypeFlags & BATTLE_TYPE_ROAMER))\n"
            "        return FALSE;") != NULL
           && strstr(opponentSrc,
            "    if (!AI_RoamingCanFlee(battler, GetBattlerAtPosition(B_POSITION_PLAYER_LEFT)))\n"
            "        return FALSE;") != NULL
           && strstr(opponentSrc,
            "    BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_RUN, 0);\n"
            "    BtlController_Complete(battler);\n"
            "    return TRUE;\n"
            "}") != NULL
           && strstr(opponentSrc,
            "        if (data[2] == STEP_DRAW && TcgOpponent_TryWildRoamerFlee(battler))\n"
            "        {\n"
            "            TcgOpponent_FinishTurnTask(taskId);\n"
            "            return;\n"
            "        }") != NULL
           && strstr(opponentSrc,
            "    if (TcgOpponent_TryWildRoamerFlee(battler))\n"
            "        return;") != NULL,
              "TCG roamer battles emit the vanilla B_ACTION_RUN flee action on the wild mon's turn");
    }

    free(tcgSrc);
    free(mainSrc);
    free(gfxSfx);
    free(battleMessage);
    free(commandsSrc);
    free(itemMenu);
    free(opponentSrc);
    free(aiMain);
    free(aiHeader);
    free(itemIcons);
    free(battleInterface);
    free(battleScripts2);
    free(tcgMessage);
    free(itemSrc);
    free(battleControllers);
}

static void TestTcgItemIconMappingInHost(void)
{
    char *items = ReadSourceFile("src/data/items.h");
    char *vanillaItems = ReadSourceFile("src/data/vanilla_items.h");
    char *updater = ReadSourceFile("tools/update_moves_and_items.py");
    char *audit = ReadSourceFile("tools/audit_tcg_data.py");
    char *cardIcons = ReadSourceFile("src/tcg_card_icons.c");
    char *itemIcons = ReadSourceFile("src/item_menu_icons.c");

    Check(items != NULL && vanillaItems != NULL && updater != NULL
       && audit != NULL && cardIcons != NULL && itemIcons != NULL,
          "TCG item icon mapping sources are readable by the host harness");

    if (items != NULL && vanillaItems != NULL)
    {
        Check(strstr(vanillaItems,
            "    [ITEM_SUPER_POTION] =\n"
            "        {\n"
            "            .name = ITEM_NAME(\"SUPER POTION\"),\n") != NULL
           && strstr(vanillaItems, ".iconPic = gItemIcon_Potion,\n            .iconPalette = gItemIconPalette_SuperPotion,") != NULL
           && strstr(items,
            "        .effect = gItemEffect_SuperPotion,\n"
            "        .flingPower = 30,\n"
            "        .iconPic = gItemIcon_Potion,\n"
            "        .iconPalette = gItemIconPalette_SuperPotion,") != NULL,
              "Super Potion reuses the Potion iconPic with its own Super Potion palette instead of the Full Restore bottle");
        Check(strstr(vanillaItems, ".iconPic = gItemIcon_LargePotion,\n            .iconPalette = gItemIconPalette_FullRestore,") != NULL
           && strstr(items,
            "        .effect = gItemEffect_FullRestore,\n"
            "        .flingPower = 30,\n"
            "        .iconPic = gItemIcon_LargePotion,\n"
            "        .iconPalette = gItemIconPalette_FullRestore,") != NULL,
              "Pokemon Center/Full Restore keeps the LargePotion icon with the Full Restore palette");
        Check(strstr(items,
            "        .effect = gItemEffect_MaxPotion,\n"
            "        .flingPower = 30,\n"
            "        .iconPic = gItemIcon_LargePotion,\n"
            "        .iconPalette = gItemIconPalette_MaxPotion,") != NULL,
              "Max Potion keeps the LargePotion icon with its own Max Potion palette");
        Check(strstr(vanillaItems, ".iconPic = gItemIcon_BattleStatItem,\n            .iconPalette = gItemIconPalette_XDefend,") != NULL
           && strstr(items,
            "        .effect = gItemEffect_XDefense,\n"
            "        .flingPower = 30,\n"
            "        .iconPic = gItemIcon_BattleStatItem,\n"
            "        .iconPalette = gItemIconPalette_XDefend,") != NULL,
              "Defender reuses the Battle Stat Item iconPic with the X Defend palette instead of Protector");
        Check(strstr(items, ".name = ITEM_NAME(\"REPEL\"),") != NULL
           && strstr(items, ".iconPic = gItemIcon_Repel,\n        .iconPalette = gItemIconPalette_SuperRepel,") != NULL,
              "Restored field items keep vanilla indentation and metadata for exact generator parsing");
        Check(strstr(items,
            "        .effect = gItemEffect_Ether,\n"
            "        .flingPower = 30,\n"
            "        .iconPic = gItemIcon_Ether,\n"
            "        .iconPalette = gItemIconPalette_Ether,") != NULL
           && strstr(items,
            "        .effect = gItemEffect_MaxEther,\n"
            "        .flingPower = 30,\n"
            "        .iconPic = gItemIcon_Ether,\n"
            "        .iconPalette = gItemIconPalette_MaxEther,") != NULL
           && strstr(items,
            "        .effect = gItemEffect_Elixir,\n"
            "        .flingPower = 30,\n"
            "        .iconPic = gItemIcon_Ether,\n"
            "        .iconPalette = gItemIconPalette_Elixir,") != NULL
           && strstr(items,
            "        .effect = gItemEffect_MaxElixir,\n"
            "        .flingPower = 30,\n"
            "        .iconPic = gItemIcon_Ether,\n"
            "        .iconPalette = gItemIconPalette_MaxElixir,") != NULL,
              "Ether, Max Ether, Elixir and Max Elixir keep sharing gItemIcon_Ether with distinct palettes");
    }

    if (updater != NULL)
    {
        Check(strstr(updater, "unique_icon_overrides") == NULL
           && strstr(updater, "TcgCardInfo; overworld items stay vanilla") != NULL
           && strstr(updater, "TCG_CARD_SOURCE:") != NULL
           && strstr(updater, "def update_items_content(items_content, use_tcg_pockets):") != NULL,
              "the item/TGC synchronizer leaves vanilla item rows untouched and reports the 1:1 card-source assignment");
        if (cardIcons != NULL)
            Check(strstr(cardIcons, "info->iconItemId") != NULL
               && strstr(cardIcons, "info->equivItemId") == NULL,
                  "Trainer card icons use the preserved iconItemId instead of the conversion source item");
    }

    if (audit != NULL)
    {
        Check(strstr(audit, "Distinct Trainer cards may share an iconPic when their iconPalette\n        # differs") != NULL
           && strstr(audit, "Expected 50 unique item-sourced cards, found ") != NULL
           && strstr(audit, "forbidden real item as conversion source") != NULL,
              "the TCG audit requires unique 1:1 source items and rejects real field items as conversion sources");
    }

    if (cardIcons != NULL && itemIcons != NULL)
    {
        Check(strstr(cardIcons, "pal = GetItemIconPalette(itemId);") != NULL
           && strstr(cardIcons, "TcgCardIcon_RemapItemIconToSharedPalette(itemId, iconBuffer);") != NULL
           && strstr(itemIcons, "iconSpriteId = AddItemIconSprite(id + TAG_ITEM_ICON, id + TAG_ITEM_ICON, iconItem);") != NULL,
              "shared-icon items keep distinct palettes in both card sprites and bag icons");
    }

    free(items);
    free(vanillaItems);
    free(updater);
    free(audit);
    free(cardIcons);
    free(itemIcons);
}

static void TestTcgChallengeRulesInHost(void)
{
    struct SaveBlock3 saved = sSaveBlock3;
    struct ChallengeSettings *cs = &sSaveBlock3.challengeSettings;
    struct TcgCardInfo info;
    const struct TcgCardInfo *bulbasaur;
    u8 typeA, typeB, weaknessA, weaknessB;

    memset(&sSaveBlock3, 0, sizeof(sSaveBlock3));
    InitTcgSaveData();
    TcgMode_SetEnabled(TRUE);
    bulbasaur = GetTcgCardInfo(CARD_BULBASAUR_LV12);
    Check(GameMode_IsTcg() && bulbasaur != NULL,
          "challenge rule test enables TCG mode with a real card lookup");

    cs->tx_Random_Type = 1;
    typeA = TcgChallenges_GetCardEnergyType(bulbasaur);
    typeB = TcgChallenges_GetCardEnergyType(bulbasaur);
    Check(typeA == typeB && typeA < NUM_ENERGY_TYPES,
          "randomized card energy type is deterministic per card ID and stays in range");

    cs->tx_Random_TypeEffectiveness = 1;
    weaknessA = TcgChallenges_GetCardWeaknessType(bulbasaur);
    weaknessB = TcgChallenges_GetCardWeaknessType(bulbasaur);
    Check(weaknessA == weaknessB && weaknessA < NUM_ENERGY_TYPES,
          "randomized card weakness is deterministic per card ID and stays in range");

    {
        u16 id;
        u16 baseAbilityCards = 0;
        u16 randomizedAbilityCards = 0;
        bool8 grantedAbility = FALSE;
        bool8 deterministic = TRUE;

        cs->tx_Random_Abilities = 1;
        for (id = 1; id <= gTcgCardCount; id++)
        {
            struct TcgCardInfo local = *GetTcgCardInfo(id);
            u16 basePower = local.pokemonPowerId;
            u16 randomizedPower = TcgChallenges_GetCardPowerId(&local);
            u16 randomizedPowerAgain = TcgChallenges_GetCardPowerId(&local);

            if (basePower != 0)
            {
                baseAbilityCards++;
                if (randomizedPower == 0)
                    deterministic = FALSE;
            }
            else if (randomizedPower != 0)
            {
                grantedAbility = TRUE;
            }
            if (randomizedPower != 0)
                randomizedAbilityCards++;
            if (randomizedPower != randomizedPowerAgain)
                deterministic = FALSE;
        }
        Check(baseAbilityCards > 0
           && randomizedAbilityCards == baseAbilityCards
           && !grantedAbility,
              "randomized ABILITIES keep the same proportion of Ability cards and never grant Abilities to cards without one");
        Check(deterministic,
              "randomized ABILITIES stay deterministic per card ID and only swap abilities among Ability cards");
        Check(TcgChallenges_GetPostKnockOutCardCount(3, FALSE) == 2
           && TcgChallenges_GetPostKnockOutCardCount(1, FALSE) == 0
           && TcgChallenges_GetPostKnockOutCardCount(0, FALSE) == 0
           && TcgChallenges_GetPostKnockOutCardCount(3, TRUE) == 0
           && TcgChallenges_GetPostKnockOutCardCount(1, TRUE) == 0,
              "KO PENALTY LOSE 1 removes one copy per KO while LOSE ALL removes every copy");
        cs->tx_Random_Abilities = 0;
    }

    memset(&info, 0, sizeof(info));
    info.cardType = CARD_TYPE_POKEMON_STAGE2;
    cs->tx_Challenges_EvoLimit = 1;
    Check(!TcgChallenges_CanEvolveCard(&info) && !TcgChallenges_CanUsePokemonBreeder(),
          "EVO LIMIT FIRST blocks Stage 2 evolution and Pokemon Breeder");
    info.cardType = CARD_TYPE_POKEMON_STAGE1;
    Check(TcgChallenges_CanEvolveCard(&info),
          "EVO LIMIT FIRST still allows Basic to Stage 1 evolution");
    cs->tx_Challenges_EvoLimit = 2;
    Check(!TcgChallenges_CanEvolveCard(&info),
          "EVO LIMIT ALL blocks Stage 1 evolution as well");
    cs->tx_Challenges_EvoLimit = 0;
    Check(TcgChallenges_CanEvolveCard(&info) && TcgChallenges_CanUsePokemonBreeder(),
          "EVO LIMIT OFF restores normal evolution and Pokemon Breeder");

    cs->tx_Challenges_PartyLimit = 3;
    Check(TcgChallenges_GetPrizeTargetCap() == 3,
          "PARTY LIMIT 3 maps to a three-prize target cap in TCG");
    cs->tx_Challenges_PartyLimit = 5;
    Check(TcgChallenges_GetPrizeTargetCap() == 1,
          "PARTY LIMIT 1 maps to a one-prize target cap in TCG");
    cs->tx_Challenges_PartyLimit = 0;
    Check(TcgChallenges_GetPrizeTargetCap() == PARTY_SIZE,
          "PARTY LIMIT OFF leaves the TCG prize cap at the full party size");

    cs->tx_Challenges_Expensive = 0;
    Check(TcgChallenges_GetShopPriceMultiplier() == 1, "ULTRA EXPENSIVE OFF is x1 in TCG");
    cs->tx_Challenges_Expensive = 2;
    Check(TcgChallenges_GetShopPriceMultiplier() == 10, "ULTRA EXPENSIVE x10 scales TCG shop prices");
    cs->tx_Challenges_Expensive = 3;
    Check(TcgChallenges_GetShopPriceMultiplier() == 50, "ULTRA EXPENSIVE x50 scales TCG shop prices");

    info.cardType = CARD_TYPE_TRAINER_ITEM;
    cs->tx_Challenges_NoItemPlayer = 1;
    cs->tx_Challenges_NoItemTrainer = 0;
    Check(!TcgChallenges_CanUseTrainerItem(B_SIDE_PLAYER, &info)
       && TcgChallenges_CanUseTrainerItem(B_SIDE_OPPONENT, &info),
          "PLAYER ITEMS blocks only the player's Trainer Item cards in TCG");
    cs->tx_Challenges_NoItemPlayer = 0;
    cs->tx_Challenges_NoItemTrainer = 1;
    Check(TcgChallenges_CanUseTrainerItem(B_SIDE_PLAYER, &info)
       && !TcgChallenges_CanUseTrainerItem(B_SIDE_OPPONENT, &info),
          "TRAINER ITEMS blocks only the opponent's Trainer Item cards in TCG");
    info.cardType = CARD_TYPE_TRAINER_SUPPORTER;
    Check(TcgChallenges_CanUseTrainerItem(B_SIDE_OPPONENT, &info),
          "item challenge restrictions leave Supporter cards playable");

    {
        struct TcgCardInfo basic;
        struct TcgCardInfo stage1;
        struct TcgCardInfo stage2;
        struct TcgAttackCost cost;

        memset(&basic, 0, sizeof(basic));
        memset(&stage1, 0, sizeof(stage1));
        memset(&stage2, 0, sizeof(stage2));
        basic.cardId = CARD_BULBASAUR_LV12;
        basic.cardType = CARD_TYPE_POKEMON_BASIC;
        basic.species = SPECIES_BULBASAUR;
        basic.energyType = ENERGY_GRASS;
        basic.move1 = MOVE_TACKLE;
        basic.move1Cost.energyCount[ENERGY_FIRE] = 1;
        basic.move1Cost.energyCount[ENERGY_COLORLESS] = 1;
        stage1.cardType = CARD_TYPE_POKEMON_STAGE1;
        stage1.species = SPECIES_CHARMELEON;
        stage1.preEvoSpecies = SPECIES_CHARMANDER;
        stage2.cardType = CARD_TYPE_POKEMON_STAGE2;
        stage2.species = SPECIES_CHARIZARD;
        stage2.preEvoSpecies = SPECIES_CHARMELEON;

        cs->tx_Challenges_NoItemTrainer = 0;
        cs->tx_Random_EvolutionMethods = 0;
        cs->tx_Random_Evolutions = 0;
        Check(!TcgChallenges_IsEvolutionMatch(&basic, &stage1),
              "normal TCG evolution still requires the printed previous species");
        cs->tx_Random_EvolutionMethods = 1;
        Check(TcgChallenges_IsEvolutionMatch(&basic, &stage1)
           && TcgChallenges_CanBreederEvolve(&basic, &stage2),
              "EVO LINES lets any Basic evolve into any Stage 1 and any Stage 2");
        cs->tx_Random_EvolutionMethods = 0;
        stage1.preEvoSpecies = SPECIES_BULBASAUR;
        cs->tx_Random_Evolutions = 1;
        Check(TcgChallenges_IsEvolutionMatch(&basic, &stage1),
              "randomized EVOLUTIONS keeps printed evolution lines legal for prebuilt decks");
        cs->tx_Random_Evolutions = 0;
        stage1.preEvoSpecies = SPECIES_CHARMANDER;

        cs->tx_Random_Type = 1;
        {
            u8 targetType = TcgChallenges_GetCardEnergyType(&basic);
            u8 nonColorless = 0;

            TcgChallenges_GetAttackCostValue(&basic, 0, &cost);
            nonColorless = 0;
            for (u8 t = 0; t < NUM_ENERGY_TYPES; t++)
                if (t != ENERGY_COLORLESS)
                    nonColorless += cost.energyCount[t];
            Check(targetType < NUM_ENERGY_TYPES
               && nonColorless == 1
               && cost.energyCount[ENERGY_FIRE] == 1
               && cost.energyCount[ENERGY_COLORLESS] == 1,
                  "off-type attack costs stay unchanged when TYPE randomization changes the card type");
        }

        // Multi-type cost: the card's original type is the one replaced;
        // any secondary non-Colorless requirement must survive.
        memset(&basic.move1Cost, 0, sizeof(basic.move1Cost));
        basic.energyType = ENERGY_FIRE;
        basic.move1Cost.energyCount[ENERGY_FIRE] = 1;
        basic.move1Cost.energyCount[ENERGY_WATER] = 1;
        basic.move1Cost.energyCount[ENERGY_COLORLESS] = 1;
        {
            u8 targetType = TcgChallenges_GetCardEnergyType(&basic);
            u8 nonColorless = 0;

            TcgChallenges_GetAttackCostValue(&basic, 0, &cost);
            for (u8 t = 0; t < NUM_ENERGY_TYPES; t++)
                if (t != ENERGY_COLORLESS)
                    nonColorless += cost.energyCount[t];
            Check(targetType < NUM_ENERGY_TYPES
               && nonColorless == 2
               && cost.energyCount[ENERGY_COLORLESS] == 1
               && cost.energyCount[ENERGY_WATER] == (targetType == ENERGY_WATER ? 2 : 1),
                  "multi-type attack costs retype only the card's own type and keep other non-Colorless costs");
        }
        cs->tx_Random_Type = 0;
    }

    {
        const struct TcgAttackCost *cost0;
        const struct TcgAttackCost *cost1;

        cs->tx_Random_Type = 0;
        cs->tx_Random_Moves = 0;
        cost0 = TcgChallenges_GetAttackCost(bulbasaur, 0);
        cost1 = TcgChallenges_GetAttackCost(bulbasaur, 1);
        Check(cost0 == &bulbasaur->move1Cost
           && cost1 == &bulbasaur->move2Cost
           && cost0 != NULL && cost1 != NULL
           && cost0->energyCount[ENERGY_COLORLESS] == bulbasaur->move1Cost.energyCount[ENERGY_COLORLESS]
           && cost1->energyCount[ENERGY_GRASS] == bulbasaur->move2Cost.energyCount[ENERGY_GRASS],
              "unedited attack costs return the card's persistent cost instead of a dangling stack copy");
    }

    TcgMode_SetEnabled(FALSE);
    cs->tx_Random_Type = 1;
    Check(TcgChallenges_GetCardEnergyType(bulbasaur) == bulbasaur->energyType,
          "challenge card randomizers are inert when TCG mode is disabled");
    sSaveBlock3 = saved;
}

static void TestTcgDeterministicShinySystemInHost(void)
{
    u16 poolCards;
    u16 poolSpecies;
    u16 quota;
    u32 seedA = 0x12345678u;
    u32 seedB = 0x87654321u;
    u32 sigA;
    u32 sigB;
    u16 shinyId = 0;
    u16 normalId = 0;
    u16 id;

    Check(TcgShiny_GetQuota(TCG_SHINY_RATIO_8192, 381) >= 4
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_8192, 381) <= 6
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_4096, 381) >= 8
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_4096, 381) <= 12
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_2048, 381) >= 15
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_2048, 381) <= 22
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_1024, 381) >= 30
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_1024, 381) <= 45
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_512, 381) >= 60
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_512, 381) <= 80,
          "TCG shiny quotas match the reference 381-card pool bands");
    Check(TcgShiny_GetQuota(TCG_SHINY_RATIO_8192, 900) >= 11
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_8192, 900) <= 14
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_4096, 900) >= 20
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_4096, 900) <= 28
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_2048, 900) >= 36
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_2048, 900) <= 52
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_1024, 900) >= 72
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_1024, 900) <= 108
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_512, 900) >= 144
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_512, 900) <= 190,
          "TCG shiny quotas scale from total_cards for future 900-card pools");
    Check(TcgShiny_GetQuota(TCG_SHINY_RATIO_8192, 10) == 4
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_8192, 2) == 2
       && TcgShiny_GetQuota(TCG_SHINY_RATIO_8192, 0) == 0,
          "TCG shiny quota enforces the four-card floor and clamps tiny pools");
    Check(TcgShiny_HashCard(seedA, 1) == TcgShiny_HashCard(seedA, 1)
       && TcgShiny_HashCard(seedA, 1) != TcgShiny_HashCard(seedB, 1)
       && TcgShiny_HashCard(seedA, 1) != TcgShiny_HashCard(seedA, 2),
          "TCG shiny card hash is deterministic and depends on seed and card ID");

    memset(&sSaveBlock3, 0, sizeof(sSaveBlock3));
    InitTcgSaveData();
    TcgShiny_InitForNewGame(TCG_SHINY_DEFAULT_RATIO);
    TcgMode_SetEnabled(TRUE);
    Check(TcgShiny_GetSeed() != 0 && TcgShiny_GetRatioMode() == TCG_SHINY_DEFAULT_RATIO,
          "a TCG save initializes a non-zero shiny seed and 1/8192 default mode");

    poolCards = TcgShiny_GetPoolCardCount();
    poolSpecies = TcgShiny_GetPoolSpeciesCount();
    Check(poolCards == 15 && poolSpecies == 13,
          "TCG shiny pool counts derive from the live catalog, excluding Trainers and encounterWeight-0 fallbacks");
    Check(!TcgShiny_IsCardShiny(CARD_BILLS_TELEPORTER)
       && !TcgShiny_IsCardShiny(CARD_SENTRET),
          "Trainer cards and fallback/surrogate cards can never be shiny");

    TcgSave_Get()->shinySeed = seedA;
    TcgShiny_SetRatioMode(TCG_SHINY_RATIO_8192);
    quota = TcgShiny_GetQuota(TCG_SHINY_RATIO_8192, poolCards);
    {
        u16 shinyCount = 0;
        u16 seenSpecies[32];
        u16 seenCount = 0;
        bool8 speciesCapOk = TRUE;

        sigA = 0;
        for (id = 1; id <= gTcgCardCount; id++)
        {
            if (!TcgShiny_IsCardShiny(id))
                continue;
            shinyCount++;
            sigA = sigA * 31u + id;
            if (shinyId == 0)
                shinyId = id;
            {
                u16 species = GetTcgCardInfo(id)->species;
                u16 s;
                bool8 duplicate = FALSE;

                for (s = 0; s < seenCount; s++)
                    if (seenSpecies[s] == species)
                        duplicate = TRUE;
                if (duplicate)
                    speciesCapOk = FALSE;
                else if (seenCount < ARRAY_COUNT(seenSpecies))
                    seenSpecies[seenCount++] = species;
            }
        }
        Check(shinyCount == quota,
              "deterministic selection marks exactly the quota number of pool cards");
        Check(speciesCapOk,
              "deterministic selection respects the per-species shiny ceiling");
    }
    Check(TcgShiny_IsCardShiny(shinyId) && shinyId != 0,
          "a shiny card ID stays shiny across repeated evaluations in the same save");
    Check(!TcgShiny_IsCardShinyRevealed(shinyId),
          "an unowned hidden shiny card is not revealed in player-facing displays");
    for (id = 1; id <= gTcgCardCount; id++)
    {
        if (TcgShiny_IsCardShiny(id))
            continue;
        if (TcgShiny_GetCardWeight(id) > 0)
        {
            normalId = id;
            break;
        }
    }
    Check(normalId != 0 && TcgShiny_GetCardWeight(normalId) == 50 * TCG_SHINY_WEIGHT_NORMAL,
          "normal cards keep their full encounterWeight (scaled x4 internally)");
    TcgSave_ClearCardCounts();
    Check(TcgShiny_GetCardWeight(shinyId) == 50 * TCG_SHINY_WEIGHT_UNSEEN,
          "an unseen shiny card uses half of a normal card's encounter weight");
    TcgSave_AddCard(shinyId, 1);
    Check(TcgShiny_IsCardShinyRevealed(shinyId),
          "owning a copy reveals the card as shiny in player-facing displays");
    Check(TcgShiny_GetCardWeight(shinyId) == 50 * TCG_SHINY_WEIGHT_SEEN,
          "registering a shiny card halves that species' shiny weight again without zeroing it");

    TcgSave_Get()->shinySeed = seedB;
    TcgShiny_SetRatioMode(TCG_SHINY_RATIO_8192);
    sigB = 0;
    for (id = 1; id <= gTcgCardCount; id++)
        if (TcgShiny_IsCardShiny(id))
            sigB = sigB * 31u + id;
    Check(sigA != sigB,
          "a different save seed produces a different deterministic shiny set");
    TcgSave_Get()->shinySeed = seedA;
    TcgShiny_SetRatioMode(TCG_SHINY_RATIO_8192);
    {
        u32 sigAgain = 0;

        for (id = 1; id <= gTcgCardCount; id++)
            if (TcgShiny_IsCardShiny(id))
                sigAgain = sigAgain * 31u + id;
        Check(sigAgain == sigA,
              "restoring seed and mode reproduces the exact same shiny set");
    }

    TcgShiny_InitForNewGame(TCG_SHINY_RATIO_512);
    Check(TcgShiny_GetSeed() != 0
       && TcgShiny_GetRatioMode() == TCG_SHINY_RATIO_512
       && TcgSave_Get()->shinyRatioMode == TCG_SHINY_RATIO_512,
          "new-game init writes a non-zero seed and a plain ratio profile without legacy validity bits");
    sSaveBlock3.challengeSettings.tx_Features_ShinyChance = TCG_SHINY_RATIO_2048;
    TcgShiny_SyncFromChallengeSettings();
    Check(TcgShiny_GetRatioMode() == TCG_SHINY_RATIO_2048,
          "saving Challenge settings updates the persisted TCG shiny ratio mode");

    {
        char *tcg = ReadSourceFile("src/tcg.c");
        char *tcgMon = ReadSourceFile("src/tcg_mon.c");
        char *tcgField = ReadSourceFile("src/tcg_field.c");
        char *tcgTrainer = ReadSourceFile("src/tcg_trainer_cards.c");
        char *tcgAttack = ReadSourceFile("src/tcg_attack_rules.c");
        char *tcgHeader = ReadSourceFile("include/tcg.h");
        char *menu = ReadSourceFile("src/challenge_menu.c");
        char *newGame = ReadSourceFile("src/new_game.c");
        char *nuzlocke = ReadSourceFile("src/nuzlocke.c");
        char *saveSrc = ReadSourceFile("src/tcg_save.c");
        char *tcgShinySrc = ReadSourceFile("src/tcg_shiny.c");
        char *globalH = ReadSourceFile("include/global.h");

        Check(tcg != NULL && strstr(tcg, "totalWeight += TcgShiny_GetCardWeight(i);") != NULL
           && strstr(tcg, "roll = Random() % totalWeight;") != NULL,
              "species -> card selection uses the deterministic shiny-aware relative weights");
        Check(tcg != NULL
           && strstr(tcg, "s32 basicInHand = -1;\n    s32 basicInDeck = -1;") != NULL
           && strstr(tcg, "u32 handSlot = Random() % 5;") != NULL
           && strstr(tcg, "swapHandIdx = (s8)(Random() % 5);") != NULL
           && strstr(tcg, "s8 handSlot = (s8)(Random() % 5);") != NULL
           && strstr(tcg, "if (basicIdx > 0)") == NULL,
              "opening hands keep a natural Basic in hand and use a random slot when repairing, instead of forcing Basic to slot 0");
        Check(tcg != NULL
           && strstr(tcg, "ptr = StringCopy(line, COMPOUND_STRING(\"It won't have any effect\\non \"));") != NULL
           && strstr(tcg, "*ptr++ = CHAR_EXCL_MARK;") != NULL,
              "the TCG no-effect message uses the non-TCG wording and wraps before the target name so the exclamation mark and A-press arrow stay inside the battle textbox");
        Check(tcgMon != NULL
           && strstr(tcgMon, "isShiny = TcgShiny_IsCardShinyRevealed(cardId) ? TRUE : FALSE;") != NULL
           && strstr(tcgMon, "isShiny = TcgShiny_IsCardShiny(cardId) ? TRUE : FALSE;") != NULL
           && strstr(tcgMon, "void CreateTempMonFromCardIdWild(struct Pokemon *mon, u16 cardId)") != NULL
           && strstr(tcgMon, "void CreateTempMonFromCardIdNoShiny(struct Pokemon *mon, u16 cardId)") != NULL
           && strstr(tcgMon, "SetMonData(mon, MON_DATA_IS_SHINY, &isShiny);") != NULL,
              "player displays use revealed shiny state, wild battles use hidden state, and rival cards can suppress it");
        Check(tcg != NULL
           && strstr(tcg, "CreateTempMonFromCardIdWild(mon, cardId);") != NULL
           && strstr(tcg, "CreateTempMonFromCardIdNoShiny(&gParties[B_TRAINER_OPPONENT_A][0], activeCardId);") != NULL
           && tcgField != NULL
           && strstr(tcgField, "if (side == B_SIDE_PLAYER)\n        CreateTempMonFromCardId(mon, cardId);\n    else\n        CreateTempMonFromCardIdNoShiny(mon, cardId);") != NULL
           && tcgTrainer != NULL
           && strstr(tcgTrainer, "CreateTempMonFromCardIdNoShiny(&oppParty[slot], cid);") != NULL
           && strstr(tcgTrainer, "CreateTempMonFromCardIdNoShiny(&sEnemyParty[slot], cid);") != NULL
           && tcgAttack != NULL
           && strstr(tcgAttack, "CreateTempMonFromCardIdNoShiny(&party[benchSlot], cardId);") != NULL,
              "wild cards keep their shiny reveal while every rival-side card creation suppresses shininess");
        Check(tcgHeader != NULL && strstr(tcgHeader, "isRareShiny") == NULL
           && tcg != NULL && strstr(tcg, "isRareShiny") == NULL
           && tcgMon != NULL && strstr(tcgMon, "isRareShiny") == NULL,
              "the legacy static isRareShiny card field has been removed");
        Check(menu != NULL
           && strstr(menu, "static const u8 *const sDescTcg_ShinyChance[] = {") != NULL
           && strstr(menu, "TcgShiny_SyncFromChallengeSettings();") != NULL
           && strstr(menu, "cs->tx_Features_ShinyChance = 0;") == NULL
           && strstr(menu, "return itemIndex == ITEM_FEATURES_SHINY_CHANCE;") == NULL,
              "SHINY CHANCE is visible in TCG Challenges, has TCG wording, and is preserved on save");
        Check(menu != NULL
           && strstr(menu, "static const u8 *const sDescTcg_ShinyClause[] = {") != NULL
           && strstr(menu, ".tcgDescriptions = sDescTcg_ShinyClause,") != NULL
           && strstr(menu, "case ITEM_NUZLOCKE_SHINY_CLAUSE:\n            return TRUE;") == NULL
           && strstr(menu, "    // NUZLOCKE: SHINY CLAUSE is TCG-supported; keep it active.\n"
                           "    cs->tx_Nuzlocke_Nicknaming = 0;\n"
                           "    cs->tx_Nuzlocke_RareCandy = 0;") != NULL
           && nuzlocke != NULL
           && strstr(nuzlocke, "if (GameMode_IsTcg())\n        TcgWild_PrepareEnemyForNuzlocke();") != NULL
           && strstr(nuzlocke, "if ((IsMonShiny(&gEnemyParty[0]) && gSaveBlock3Ptr->challengeSettings.tx_Nuzlocke_ShinyClause)") != NULL
           && tcg != NULL
           && strstr(tcg, "void TcgWild_PrepareEnemyForNuzlocke(void)") != NULL
           && strstr(tcg, "sTcgPreparedEnemyCardId = TcgWild_ConvertEnemyToCard(&gEnemyParty[0]);") != NULL,
              "SHINY CLAUSE is visible in TCG Nuzlocke Challenges, preserved on save, and checks the converted wild card before battle init");
        Check(newGame != NULL
           && strstr(newGame, "gSaveblock3.challengeSettings.tx_Features_ShinyChance     = 0;") != NULL,
              "the default Challenge setting remains the classic 1/8192 label");
        Check(newGame != NULL
           && strstr(newGame, "TcgShiny_InitForNewGame(gSaveBlock3Ptr->challengeSettings.tx_Features_ShinyChance);") != NULL
           && globalH != NULL
           && strstr(globalH, "u32 shinySeed;") != NULL
           && strstr(globalH, "u8 shinyRatioMode;") != NULL,
              "new games persist only the shiny seed and ratio mode inside TcgSaveData");
        Check(tcg != NULL
           && strstr(tcg, "TcgQuickSwap_EnsureMigrated") == NULL
           && strstr(tcg, "sSavedOverworldParty") == NULL
           && saveSrc != NULL
           && strstr(saveSrc, "void InitTcgSaveData(void)") != NULL
           && strstr(saveSrc, "Tcg_EnsureSaveData") == NULL
           && tcgShinySrc != NULL
           && strstr(tcgShinySrc, "TcgShiny_EnsureInitialized") == NULL
           && strstr(tcgShinySrc, "TCG_SHINY_MODE_VALID") == NULL,
              "TCG save initialization is new-game only; old-save lazy-init and validity compatibility code is gone");

        free(tcg);
        free(tcgMon);
        free(tcgField);
        free(tcgTrainer);
        free(tcgAttack);
        free(tcgHeader);
        free(menu);
        free(newGame);
        free(nuzlocke);
        free(saveSrc);
        free(tcgShinySrc);
        free(globalH);
    }
}

static void TestTcgWinMilestonesInHost(void)
{
    static const u16 expectedMilestones[TCG_WIN_MILESTONE_COUNT] = {
        1, 3, 5, 7, 10, 12, 15, 20, 25, 30, 40, 50, 75,
        100, 150, 200, 250, 300, 400, 500, 750, 1000, 1500, 2000
    };
    static const u16 nonMilestones[] = {
        0, 2, 4, 6, 8, 9, 11, 13, 14, 16, 19, 21, 24, 29, 31, 39,
        49, 51, 74, 76, 99, 101, 149, 151, 199, 201, 249, 251,
        299, 301, 399, 401, 499, 501, 749, 751, 999, 1001,
        1499, 1501, 1999, 2001, 5000, 9999, 65535
    };
    struct SaveBlock3 saved = sSaveBlock3;
    struct TcgWinMilestoneCard cards[3];
    struct TcgWinMilestoneResult result;
    u32 i;

    Check(TCG_WIN_MILESTONE_COUNT == ARRAY_COUNT(expectedMilestones),
          "win milestone table has the exact 24 requested tiers");
    for (i = 0; i < ARRAY_COUNT(expectedMilestones); i++)
        Check(TcgWins_IsWinMilestone(expectedMilestones[i]),
              "every requested win milestone is recognized");
    for (i = 0; i < ARRAY_COUNT(nonMilestones); i++)
        Check(!TcgWins_IsWinMilestone(nonMilestones[i]),
              "non-milestone win totals never trigger a notification");

    {
        u8 oldMult = sSaveBlock3.challengeSettings.tx_Tcg_WinMultiplier;
        bool8 multipliersOk = TRUE;

        sSaveBlock3.challengeSettings.tx_Tcg_WinMultiplier = 0;
        multipliersOk &= (TcgWins_GetEffectiveWins(5) == 5 && TcgWins_GetBonusHalfWins(5) == 0);
        sSaveBlock3.challengeSettings.tx_Tcg_WinMultiplier = 1;
        multipliersOk &= (TcgWins_GetEffectiveWins(5) == 7 && TcgWins_GetBonusHalfWins(5) == 5);
        sSaveBlock3.challengeSettings.tx_Tcg_WinMultiplier = 2;
        multipliersOk &= (TcgWins_GetEffectiveWins(5) == 10 && TcgWins_GetBonusHalfWins(5) == 10);
        sSaveBlock3.challengeSettings.tx_Tcg_WinMultiplier = 3;
        multipliersOk &= (TcgWins_GetEffectiveWins(5) == 0 && TcgWins_GetBonusHalfWins(5) == 0);
        sSaveBlock3.challengeSettings.tx_Tcg_WinMultiplier = oldMult;
        Check(multipliersOk,
              "Battles Won multiplier maps x1.0/x1.5/x2.0/x0.0 to effective rewards and half-win display bonuses");
    }

    Check(TcgWins_GetCrossedMilestone(0, 1) == 1
       && TcgWins_GetCrossedMilestone(1, 2) == 0
       && TcgWins_GetCrossedMilestone(2, 3) == 3
       && TcgWins_GetCrossedMilestone(9, 10) == 10
       && TcgWins_GetCrossedMilestone(10, 10) == 0
       && TcgWins_GetCrossedMilestone(1999, 2000) == 2000
       && TcgWins_GetCrossedMilestone(2000, 2001) == 0
       && TcgWins_GetCrossedMilestone(0, 2000) == 2000
       && TcgWins_GetCrossedMilestone(0, 9999) == 2000,
          "crossed milestone lookup returns the highest threshold crossed and ignores totals past the last tier");

    memset(cards, 0, sizeof(cards));
    cards[0].cardId = 10; cards[0].previousWins = 9; cards[0].newWins = 10;
    cards[1].cardId = 20; cards[1].previousWins = 9; cards[1].newWins = 10;
    cards[2].cardId = 30; cards[2].previousWins = 9; cards[2].newWins = 10;
    Check(TcgWins_Evaluate(cards, 3, &result)
       && result.kind == TCG_WIN_MILESTONE_DECK
       && result.milestone == 10
       && result.cardId == 0,
          "Rule A: when every unique card in the deck crosses the same milestone, the deck name is announced");

    cards[0].cardId = 11; cards[0].previousWins = 999; cards[0].newWins = 1000;
    cards[1].cardId = 22; cards[1].previousWins = 9; cards[1].newWins = 10;
    cards[2].cardId = 33; cards[2].previousWins = 0; cards[2].newWins = 1;
    Check(TcgWins_Evaluate(cards, 3, &result)
       && result.kind == TCG_WIN_MILESTONE_CARD
       && result.milestone == 1000
       && result.cardId == 11,
          "Rule B and priority: only the highest milestone is shown, naming the single card that reached it");

    cards[0].cardId = 44; cards[0].previousWins = 4; cards[0].newWins = 5;
    cards[1].cardId = 55; cards[1].previousWins = 4; cards[1].newWins = 5;
    cards[2].cardId = 66; cards[2].previousWins = 5; cards[2].newWins = 6;
    Check(TcgWins_Evaluate(cards, 3, &result)
       && result.kind == TCG_WIN_MILESTONE_SEVERAL
       && result.milestone == 5
       && result.cardId == 0,
          "Rule C: when some but not all deck cards hit the highest milestone, the several-cards message is selected");

    cards[0].cardId = 77; cards[0].previousWins = 1; cards[0].newWins = 2;
    cards[1].cardId = 88; cards[1].previousWins = 10; cards[1].newWins = 11;
    cards[2].cardId = 99; cards[2].previousWins = 1999; cards[2].newWins = 1999;
    Check(!TcgWins_Evaluate(cards, 3, &result)
       && result.kind == TCG_WIN_MILESTONE_NONE,
          "battles with no crossed threshold produce no milestone notification");

    cards[0].cardId = 5; cards[0].previousWins = 1999; cards[0].newWins = 2000;
    cards[1].cardId = 6; cards[1].previousWins = 1999; cards[1].newWins = 2000;
    Check(TcgWins_Evaluate(cards, 2, &result)
       && result.kind == TCG_WIN_MILESTONE_DECK
       && result.milestone == 2000,
          "the final 2000-win milestone is evaluated with the full u16 threshold");

    {
        u8 buf[TCG_WIN_MILESTONE_MSG_LEN];
        u8 longName[40];
        const u8 *built;

        memset(&result, 0, sizeof(result));
        result.kind = TCG_WIN_MILESTONE_DECK;
        result.milestone = 50;
        built = TcgWins_BuildMessage(&result, (const u8 *)"Jungle Deck", NULL, buf, sizeof(buf));
        Check(built == buf && strcmp((const char *)buf, "Jungle Deck\nreached 50 wins!") == 0,
              "deck milestone message formats as DECK_NAME / reached X wins!");

        result.kind = TCG_WIN_MILESTONE_CARD;
        result.milestone = 2000;
        built = TcgWins_BuildMessage(&result, NULL, (const u8 *)"DARK CHARIZARD", buf, sizeof(buf));
        Check(built == buf && strcmp((const char *)buf, "DARK CHARIZARD\nreached 2000 wins!") == 0,
              "card milestone message formats as CARD_NAME / reached X wins! and fits the dialogue box");

        result.kind = TCG_WIN_MILESTONE_SEVERAL;
        result.milestone = 250;
        built = TcgWins_BuildMessage(&result, NULL, NULL, buf, sizeof(buf));
        Check(built == buf && strcmp((const char *)buf, "Several cards reached\n250 wins!") == 0,
              "several-cards milestone message formats with the threshold on its own line");

        memset(longName, 'A', sizeof(longName));
        longName[sizeof(longName) - 1] = 0;
        result.kind = TCG_WIN_MILESTONE_CARD;
        result.milestone = 100;
        TcgWins_BuildMessage(&result, NULL, longName, buf, sizeof(buf));
        Check(strlen((const char *)buf) < sizeof(buf)
           && memcmp(buf, longName, TCG_WIN_MILESTONE_NAME_MAX) == 0
           && buf[TCG_WIN_MILESTONE_NAME_MAX] == '\n',
              "overlong card/deck names are truncated before the newline so the first line never overflows");

        result.kind = TCG_WIN_MILESTONE_NONE;
        TcgWins_BuildMessage(&result, (const u8 *)"Deck", NULL, buf, sizeof(buf));
        Check(buf[0] == EOS, "no milestone result builds an empty message");
    }

    memset(&sSaveBlock3, 0, sizeof(sSaveBlock3));
    InitTcgSaveData();
    TcgMode_SetEnabled(TRUE);
    for (i = 0; i < TCG_SAVE_BATTLE_STATS_CAP; i++)
        TcgSave_AddBattleStat((u16)(i + 1), TRUE);
    Check(TcgSave_GetCardUsedCount(1) == 1
       && TcgSave_GetCardWonCount(1) == 1
       && TcgSave_GetCardUsedCount(TCG_SAVE_BATTLE_STATS_CAP) == 1
       && TcgSave_GetCardWonCount(TCG_SAVE_BATTLE_STATS_CAP) == 1,
          "all packed battle-stat slots round-trip, including the final entry crossing a byte boundary");
    for (i = 0; i < 130; i++)
        TcgSave_AddBattleStat(TCG_SAVE_BATTLE_STATS_CAP, TRUE);
    Check(TcgSave_GetCardWonCount(TCG_SAVE_BATTLE_STATS_CAP) == 131
       && TcgSave_GetCardWonCount(1) == 1,
          "accumulating wins past 127 in the final packed entry leaves the first entry intact");
    sSaveBlock3 = saved;
}

enum
{
    TEST_REWARD_BULBASAUR = 650,
    TEST_REWARD_IVYSAUR,
    TEST_REWARD_IVYSAUR_2,
    TEST_REWARD_VENUSAUR,
    TEST_REWARD_CHARMANDER,
    TEST_REWARD_CHARMELEON,
    TEST_REWARD_CHARIZARD,
    TEST_REWARD_SQUIRTLE,
    TEST_REWARD_WARTORTLE,
    TEST_REWARD_BLASTOISE,
    TEST_REWARD_EEVEE,
    TEST_REWARD_VAPOREON,
    TEST_REWARD_JOLTEON,
    TEST_REWARD_FLAREON,
    TEST_REWARD_EXEGGCUTE,
    TEST_REWARD_EXEGGUTOR,
    TEST_REWARD_CLEFAIRY,
    TEST_REWARD_CLEFABLE,
    TEST_REWARD_SURROGATE,
    TEST_REWARD_TRAINER,
};

static const u16 sRewardTestPokemonIds[] = {
    TEST_REWARD_BULBASAUR, TEST_REWARD_IVYSAUR, TEST_REWARD_IVYSAUR_2,
    TEST_REWARD_VENUSAUR, TEST_REWARD_CHARMANDER, TEST_REWARD_CHARMELEON,
    TEST_REWARD_CHARIZARD, TEST_REWARD_SQUIRTLE, TEST_REWARD_WARTORTLE,
    TEST_REWARD_BLASTOISE, TEST_REWARD_EEVEE, TEST_REWARD_VAPOREON,
    TEST_REWARD_JOLTEON, TEST_REWARD_FLAREON, TEST_REWARD_EXEGGCUTE,
    TEST_REWARD_EXEGGUTOR, TEST_REWARD_CLEFAIRY, TEST_REWARD_CLEFABLE,
};

static void ResetRewardTestSave(void)
{
    memset(&sSaveBlock3, 0, sizeof(sSaveBlock3));
    memset(sHostDexSeen, 0, sizeof(sHostDexSeen));
    memset(sHostDexCaught, 0, sizeof(sHostDexCaught));
    InitTcgSaveData();
    TcgMode_SetEnabled(TRUE);
    TcgSave_Get()->shinySeed = 0x13579BDFu;
    TcgShiny_SetRatioMode(TCG_SHINY_RATIO_8192);
}

static void RegisterRewardTestSpecies(u16 species)
{
    GetSetPokedexFlag((enum NationalDexOrder)species, FLAG_SET_CAUGHT);
}

static u32 FindRewardTestSeedAvoidingShiny(const u16 *ids, u8 count)
{
    u32 seed;

    for (seed = 1; seed < 100000; seed++)
    {
        u8 i;
        bool8 anyShiny = FALSE;

        TcgSave_Get()->shinySeed = seed;
        for (i = 0; i < count; i++)
        {
            if (TcgShiny_IsCardShiny(ids[i]))
            {
                anyShiny = TRUE;
                break;
            }
        }
        if (!anyShiny)
            return seed;
    }
    return 1;
}

static void TestTcgEvolutionTurnRulesInHost(void)
{
    // Wild rival-first: the wild Pokémon's first turn is engine round 0 and
    // the player's first turn is round 1. Neither may evolve on its first turn.
    ResetTestState();
    TcgTurn_Reset();
    gBattleTypeFlags = BATTLE_TYPE_TCG;
    gTcgBattleState.firstTurnFirstPlayer = FALSE;
    Check(TcgTurn_Begin(B_SIDE_OPPONENT), "wild rival-first starts the rival's opening turn");
    Check(TcgEvolveTurnFailureReason(B_SIDE_OPPONENT, 0) == TCG_EVOLVE_FIRST_TURN,
          "wild rival cannot evolve on its first turn");
    TcgTurn_End();
    gBattleTurnCounter = 1;
    Check(TcgTurn_Begin(B_SIDE_PLAYER), "wild rival-first then starts the player's first turn");
    Check(TcgEvolveTurnFailureReason(B_SIDE_PLAYER, 0) == TCG_EVOLVE_FIRST_TURN,
          "player cannot evolve the Active on their first turn when a wild Pokemon went first");
    TcgTurn_End();
    gBattleTurnCounter = 2;
    Check(TcgTurn_Begin(B_SIDE_OPPONENT), "wild rival starts its second turn");
    Check(TcgEvolveTurnFailureReason(B_SIDE_OPPONENT, 0) == TCG_EVOLVE_OK,
          "wild rival can evolve on its second turn");
    TcgTurn_End();
    gBattleTurnCounter = 3;
    Check(TcgTurn_Begin(B_SIDE_PLAYER), "player starts their second turn");
    Check(TcgEvolveTurnFailureReason(B_SIDE_PLAYER, 0) == TCG_EVOLVE_OK,
          "player can evolve on their second turn after a wild Pokemon went first");
    gTcgBattleState.turnMonPlaced[B_SIDE_PLAYER * PARTY_SIZE + 1] = (u8)gBattleTurnCounter;
    Check(TcgEvolveTurnFailureReason(B_SIDE_PLAYER, 1) == TCG_EVOLVE_SAME_TURN,
          "a Basic placed this turn still cannot evolve on that same turn");
    gTcgBattleState.turnMonPlaced[B_SIDE_PLAYER * PARTY_SIZE + 1] = 0;
    gTcgBattleState.turnMonEvolved[B_SIDE_PLAYER * PARTY_SIZE + 1] = (u8)gBattleTurnCounter;
    Check(TcgEvolveTurnFailureReason(B_SIDE_PLAYER, 1) == TCG_EVOLVE_ALREADY_EVOLVED,
          "a Pokemon can only evolve once per turn");
    TcgTurn_End();

    // Trainer rival-first: the rival's opening turn runs during the intro
    // without consuming an engine round; the player's first turn is round 0
    // and the rival's second turn is round 1.
    ResetTestState();
    TcgTurn_Reset();
    gBattleTypeFlags = BATTLE_TYPE_TCG | BATTLE_TYPE_TRAINER;
    gTcgBattleState.firstTurnFirstPlayer = FALSE;
    Check(TcgTurn_Begin(B_SIDE_OPPONENT), "trainer rival-first starts the intro opening turn");
    Check(TcgEvolveTurnFailureReason(B_SIDE_OPPONENT, 0) == TCG_EVOLVE_FIRST_TURN,
          "trainer rival cannot evolve on its intro opening turn");
    TcgTurn_End();
    gBattleTurnCounter = 0;
    Check(TcgTurn_Begin(B_SIDE_PLAYER), "trainer rival-first then starts the player's first turn at round 0");
    Check(TcgEvolveTurnFailureReason(B_SIDE_PLAYER, 0) == TCG_EVOLVE_FIRST_TURN,
          "player cannot evolve on their first turn when a trainer went first");
    TcgTurn_End();
    gBattleTurnCounter = 1;
    Check(TcgTurn_Begin(B_SIDE_OPPONENT), "trainer rival starts its second turn");
    Check(TcgEvolveTurnFailureReason(B_SIDE_OPPONENT, 0) == TCG_EVOLVE_OK,
          "trainer rival can evolve on its second turn");
    TcgTurn_End();
    gBattleTurnCounter = 2;
    Check(TcgTurn_Begin(B_SIDE_PLAYER), "player starts their second turn vs a rival-first trainer");
    Check(TcgEvolveTurnFailureReason(B_SIDE_PLAYER, 0) == TCG_EVOLVE_OK,
          "player can evolve on their second turn vs a rival-first trainer");
    TcgTurn_End();

    // Trainer player-first: round 0 is the player's first turn and round 1 is
    // the rival's first turn.
    ResetTestState();
    TcgTurn_Reset();
    gBattleTypeFlags = BATTLE_TYPE_TCG | BATTLE_TYPE_TRAINER;
    gTcgBattleState.firstTurnFirstPlayer = TRUE;
    Check(TcgTurn_Begin(B_SIDE_PLAYER), "trainer player-first starts the player's first turn");
    Check(TcgEvolveTurnFailureReason(B_SIDE_PLAYER, 0) == TCG_EVOLVE_FIRST_TURN,
          "player cannot evolve on their first turn when going first");
    TcgTurn_End();
    gBattleTurnCounter = 1;
    Check(TcgTurn_Begin(B_SIDE_OPPONENT), "trainer rival starts its first turn at round 1");
    Check(TcgEvolveTurnFailureReason(B_SIDE_OPPONENT, 0) == TCG_EVOLVE_FIRST_TURN,
          "trainer rival cannot evolve on its first turn");
    TcgTurn_End();
    gBattleTurnCounter = 2;
    Check(TcgTurn_Begin(B_SIDE_PLAYER), "trainer player-first starts the player's second turn");
    Check(TcgEvolveTurnFailureReason(B_SIDE_PLAYER, 0) == TCG_EVOLVE_OK,
          "player can evolve on their second turn when going first");
    TcgTurn_End();
}

static void TestTcgEvolutionRewardsInHost(void)
{
    struct SaveBlock3 saved = sSaveBlock3;
    struct TcgWinMilestoneCard cards[3];
    struct TcgEvolutionRewardResult result;
    u16 i;
    u32 roll;
    u32 totalWeight;
    u8 found;

    BeginRewardTestCards();
    AddRewardTestCard(TEST_REWARD_BULBASAUR, "BULBASAUR", SPECIES_BULBASAUR,
                      SPECIES_NONE, CARD_TYPE_POKEMON_BASIC, ENERGY_GRASS, 50);
    AddRewardTestCard(TEST_REWARD_IVYSAUR, "IVYSAUR", SPECIES_IVYSAUR,
                      SPECIES_BULBASAUR, CARD_TYPE_POKEMON_STAGE1, ENERGY_GRASS, 50);
    AddRewardTestCard(TEST_REWARD_IVYSAUR_2, "IVYSAUR 2", SPECIES_IVYSAUR,
                      SPECIES_BULBASAUR, CARD_TYPE_POKEMON_STAGE1, ENERGY_GRASS, 50);
    AddRewardTestCard(TEST_REWARD_VENUSAUR, "VENUSAUR", SPECIES_VENUSAUR,
                      SPECIES_IVYSAUR, CARD_TYPE_POKEMON_STAGE2, ENERGY_GRASS, 50);
    AddRewardTestCard(TEST_REWARD_CHARMANDER, "CHARMANDER", SPECIES_CHARMANDER,
                      SPECIES_NONE, CARD_TYPE_POKEMON_BASIC, ENERGY_FIRE, 50);
    AddRewardTestCard(TEST_REWARD_CHARMELEON, "CHARMELEON", SPECIES_CHARMELEON,
                      SPECIES_CHARMANDER, CARD_TYPE_POKEMON_STAGE1, ENERGY_FIRE, 50);
    AddRewardTestCard(TEST_REWARD_CHARIZARD, "CHARIZARD", SPECIES_CHARIZARD,
                      SPECIES_CHARMELEON, CARD_TYPE_POKEMON_STAGE2, ENERGY_FIRE, 50);
    AddRewardTestCard(TEST_REWARD_SQUIRTLE, "SQUIRTLE", SPECIES_SQUIRTLE,
                      SPECIES_NONE, CARD_TYPE_POKEMON_BASIC, ENERGY_WATER, 50);
    AddRewardTestCard(TEST_REWARD_WARTORTLE, "WARTORTLE", SPECIES_WARTORTLE,
                      SPECIES_SQUIRTLE, CARD_TYPE_POKEMON_STAGE1, ENERGY_WATER, 50);
    AddRewardTestCard(TEST_REWARD_BLASTOISE, "BLASTOISE", SPECIES_BLASTOISE,
                      SPECIES_WARTORTLE, CARD_TYPE_POKEMON_STAGE2, ENERGY_WATER, 50);
    AddRewardTestCard(TEST_REWARD_EEVEE, "EEVEE", SPECIES_EEVEE,
                      SPECIES_NONE, CARD_TYPE_POKEMON_BASIC, ENERGY_COLORLESS, 50);
    AddRewardTestCard(TEST_REWARD_VAPOREON, "VAPOREON", SPECIES_VAPOREON,
                      SPECIES_EEVEE, CARD_TYPE_POKEMON_STAGE1, ENERGY_WATER, 50);
    AddRewardTestCard(TEST_REWARD_JOLTEON, "JOLTEON", SPECIES_JOLTEON,
                      SPECIES_EEVEE, CARD_TYPE_POKEMON_STAGE1, ENERGY_LIGHTNING, 50);
    AddRewardTestCard(TEST_REWARD_FLAREON, "FLAREON", SPECIES_FLAREON,
                      SPECIES_EEVEE, CARD_TYPE_POKEMON_STAGE1, ENERGY_FIRE, 50);
    AddRewardTestCard(TEST_REWARD_EXEGGCUTE, "EXEGGCUTE", SPECIES_EXEGGCUTE,
                      SPECIES_NONE, CARD_TYPE_POKEMON_BASIC, ENERGY_GRASS, 50);
    AddRewardTestCard(TEST_REWARD_EXEGGUTOR, "EXEGGUTOR", SPECIES_EXEGGUTOR,
                      SPECIES_EXEGGCUTE, CARD_TYPE_POKEMON_STAGE1, ENERGY_GRASS, 50);
    AddRewardTestCard(TEST_REWARD_CLEFAIRY, "CLEFAIRY", SPECIES_CLEFAIRY,
                      SPECIES_NONE, CARD_TYPE_POKEMON_BASIC, ENERGY_COLORLESS, 50);
    AddRewardTestCard(TEST_REWARD_CLEFABLE, "CLEFABLE", SPECIES_CLEFABLE,
                      SPECIES_CLEFAIRY, CARD_TYPE_POKEMON_STAGE1, ENERGY_COLORLESS, 50);
    AddRewardTestCard(TEST_REWARD_SURROGATE, "SURROGATE", SPECIES_BULBASAUR,
                      SPECIES_BULBASAUR, CARD_TYPE_POKEMON_STAGE1, ENERGY_GRASS, 0);
    AddRewardTestCard(TEST_REWARD_TRAINER, "ITEM", SPECIES_NONE,
                      SPECIES_NONE, CARD_TYPE_TRAINER_ITEM, ENERGY_COLORLESS, 0);

    Check(TcgEvoRewards_GetStageBaseWins(TCG_EVO_REWARD_STAGE_1) == 20
       && TcgEvoRewards_GetStageBaseWins(TCG_EVO_REWARD_STAGE_2) == 150
       && TcgEvoRewards_GetStageBaseWins(TCG_EVO_REWARD_STAGE_NONE) == 0,
          "evolution rewards use 20-win Stage 1 and 150-win Stage 2 base thresholds");
    Check(TcgEvoRewards_IsStageCard(GetTcgCardInfo(TEST_REWARD_IVYSAUR), TCG_EVO_REWARD_STAGE_1)
       && !TcgEvoRewards_IsStageCard(GetTcgCardInfo(TEST_REWARD_IVYSAUR), TCG_EVO_REWARD_STAGE_2)
       && TcgEvoRewards_IsStageCard(GetTcgCardInfo(TEST_REWARD_VENUSAUR), TCG_EVO_REWARD_STAGE_2)
       && !TcgEvoRewards_IsStageCard(GetTcgCardInfo(TEST_REWARD_VENUSAUR), TCG_EVO_REWARD_STAGE_1)
       && TcgEvoRewards_IsStageCard(GetTcgCardInfo(TEST_REWARD_EXEGGUTOR), TCG_EVO_REWARD_STAGE_1)
       && !TcgEvoRewards_IsStageCard(GetTcgCardInfo(TEST_REWARD_EXEGGUTOR), TCG_EVO_REWARD_STAGE_2),
          "stage eligibility follows real TCG cardType metadata (Exeggutor is Stage 1)");
    Check(!TcgEvoRewards_IsStageCard(GetTcgCardInfo(TEST_REWARD_BULBASAUR), TCG_EVO_REWARD_STAGE_1)
       && !TcgEvoRewards_IsStageCard(GetTcgCardInfo(TEST_REWARD_TRAINER), TCG_EVO_REWARD_STAGE_1),
          "Basic and Trainer cards are not evolution reward candidates");

    ResetRewardTestSave();
    Check(!TcgEvoRewards_IsSpeciesRegistered(SPECIES_BULBASAUR),
          "an unseen/unowned base species is not a registered reward pool species");
    GetSetPokedexFlag((enum NationalDexOrder)SPECIES_BULBASAUR, FLAG_SET_SEEN);
    Check(!TcgEvoRewards_IsSpeciesRegistered(SPECIES_BULBASAUR),
          "a seen-only Pokedex entry is not treated as a captured/registered base species");
    RegisterRewardTestSpecies(SPECIES_BULBASAUR);
    Check(TcgEvoRewards_IsSpeciesRegistered(SPECIES_BULBASAUR),
          "a captured Pokedex species registers the base species");
    ResetRewardTestSave();
    TcgSave_AddCard(TEST_REWARD_BULBASAUR, 1);
    Check(TcgEvoRewards_IsSpeciesRegistered(SPECIES_BULBASAUR)
       && TcgEvoRewards_IsSpeciesOwned(SPECIES_BULBASAUR)
       && TcgEvoRewards_IsCardOwned(TEST_REWARD_BULBASAUR),
          "card-storage ownership is the fallback when Pokedex flags are not synced");
    TcgSave_AddCard(TEST_REWARD_IVYSAUR, 1);
    Check(TcgEvoRewards_IsSpeciesOwned(SPECIES_IVYSAUR)
       && TcgEvoRewards_IsCardOwned(TEST_REWARD_IVYSAUR)
       && !TcgEvoRewards_IsCardOwned(TEST_REWARD_IVYSAUR_2),
          "owning one printing marks the evolution species owned without owning its alternate printings");

    // Stage 1 candidate pool: trigger Grass + Colorless, registered base
    // species only, no surrogates, no Stage 2 cards, and triggered line x4.
    ResetRewardTestSave();
    {
        static const u16 avoidIds[] = {
            TEST_REWARD_IVYSAUR, TEST_REWARD_IVYSAUR_2,
            TEST_REWARD_EXEGGUTOR, TEST_REWARD_CLEFABLE
        };
        static const u16 allowedIds[] = {
            TEST_REWARD_IVYSAUR, TEST_REWARD_IVYSAUR_2,
            TEST_REWARD_EXEGGUTOR, TEST_REWARD_CLEFABLE
        };
        bool8 seenAllowed[ARRAY_COUNT(allowedIds)] = {FALSE};
        bool8 ok = TRUE;

        RegisterRewardTestSpecies(SPECIES_BULBASAUR);
        RegisterRewardTestSpecies(SPECIES_EXEGGCUTE);
        RegisterRewardTestSpecies(SPECIES_CLEFAIRY);
        RegisterRewardTestSpecies(SPECIES_CHARMANDER);
        RegisterRewardTestSpecies(SPECIES_SQUIRTLE);
        RegisterRewardTestSpecies(SPECIES_EEVEE);
        FindRewardTestSeedAvoidingShiny(avoidIds, ARRAY_COUNT(avoidIds));

        totalWeight = 0;
        totalWeight += TcgEvoRewards_GetCandidateWeight(TEST_REWARD_IVYSAUR, TRUE);
        totalWeight += TcgEvoRewards_GetCandidateWeight(TEST_REWARD_IVYSAUR_2, TRUE);
        totalWeight += TcgEvoRewards_GetCandidateWeight(TEST_REWARD_EXEGGUTOR, FALSE);
        totalWeight += TcgEvoRewards_GetCandidateWeight(TEST_REWARD_CLEFABLE, FALSE);
        Check(totalWeight > 0, "eligible Stage 1 pool has a positive total weight");

        memset(cards, 0, sizeof(cards));
        cards[0].cardId = TEST_REWARD_BULBASAUR;
        cards[0].previousWins = 19;
        cards[0].newWins = 20;
        for (roll = 0; roll < totalWeight; roll++)
        {
            u8 j;

            if (!TcgEvoRewards_SelectForBattleWithRoll(cards, 1, roll, &result)
             || result.stage != TCG_EVO_REWARD_STAGE_1
             || result.milestone != 20
             || result.usedDuplicateFallback)
            {
                ok = FALSE;
                break;
            }
            found = 0;
            for (j = 0; j < ARRAY_COUNT(allowedIds); j++)
            {
                if (result.cardId == allowedIds[j])
                {
                    seenAllowed[j] = TRUE;
                    found = 1;
                    break;
                }
            }
            if (!found)
            {
                ok = FALSE;
                break;
            }
        }
        Check(ok, "Stage 1 reward draws only eligible type/registration/stage candidates and never surrogates");
        for (i = 0; i < ARRAY_COUNT(seenAllowed); i++)
            Check(seenAllowed[i], "every eligible Stage 1 candidate is reachable by weighted roll");
    }

    // Base milestone duplicate fallback is per species: own one Ivysaur
    // printing; base 20 can still grant an Ivysaur duplicate, preferring the
    // unowned printing x5, but milestone 25 grants nothing at all.
    ResetRewardTestSave();
    {
        static const u16 ivyIds[] = { TEST_REWARD_IVYSAUR, TEST_REWARD_IVYSAUR_2 };
        u32 ownedPrintWeight, unownedPrintWeight, firstCount = 0, secondCount = 0;

        RegisterRewardTestSpecies(SPECIES_BULBASAUR);
        TcgSave_AddCard(TEST_REWARD_IVYSAUR, 1);
        FindRewardTestSeedAvoidingShiny(ivyIds, ARRAY_COUNT(ivyIds));

        ownedPrintWeight = TcgEvoRewards_GetCandidateWeight(TEST_REWARD_IVYSAUR, FALSE);
        unownedPrintWeight = TcgEvoRewards_GetCandidateWeight(TEST_REWARD_IVYSAUR_2, FALSE);
        Check(ownedPrintWeight == TCG_SHINY_WEIGHT_NORMAL
           && unownedPrintWeight == TCG_SHINY_WEIGHT_NORMAL * TCG_EVO_REWARD_UNOWNED_CARD_BOOST,
              "base duplicate fallback weights an unowned printing 5x over an owned printing");

        cards[0].cardId = TEST_REWARD_BULBASAUR;
        cards[0].previousWins = 19;
        cards[0].newWins = 20;
        totalWeight = ownedPrintWeight + unownedPrintWeight;
        for (roll = 0; roll < totalWeight; roll++)
        {
            if (!TcgEvoRewards_SelectForBattleWithRoll(cards, 1, roll, &result)
             || !result.usedDuplicateFallback
             || result.stage != TCG_EVO_REWARD_STAGE_1
             || result.milestone != 20)
            {
                firstCount = secondCount = 0;
                break;
            }
            if (result.cardId == TEST_REWARD_IVYSAUR)
                firstCount++;
            else if (result.cardId == TEST_REWARD_IVYSAUR_2)
                secondCount++;
            else
            {
                firstCount = secondCount = 0;
                break;
            }
        }
        Check(firstCount == ownedPrintWeight && secondCount == unownedPrintWeight,
              "base duplicate fallback probability matches the 1x owned / 5x unowned printing weights");

        cards[0].previousWins = 24;
        cards[0].newWins = 25;
        Check(!TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result)
           && result.cardId == 0 && result.stage == TCG_EVO_REWARD_STAGE_NONE,
              "higher milestones never force another printing of an already-owned evolution species");
    }

    // At a higher milestone, another missing line may be rewarded, but the
    // owned species/printing is discarded from that pool.
    ResetRewardTestSave();
    RegisterRewardTestSpecies(SPECIES_BULBASAUR);
    RegisterRewardTestSpecies(SPECIES_CHARMANDER);
    TcgSave_AddCard(TEST_REWARD_IVYSAUR, 1);
    memset(cards, 0, sizeof(cards));
    cards[0].cardId = TEST_REWARD_BULBASAUR;
    cards[0].previousWins = 24;
    cards[0].newWins = 25;
    cards[1].cardId = TEST_REWARD_CHARMANDER;
    cards[1].previousWins = 24;
    cards[1].newWins = 25;
    Check(TcgEvoRewards_SelectForBattleWithRoll(cards, 2, 12345, &result)
       && result.cardId == TEST_REWARD_CHARMELEON
       && result.stage == TCG_EVO_REWARD_STAGE_1
       && result.milestone == 25
       && !result.usedDuplicateFallback,
          "higher milestone re-check selects only a missing evolution species, never an owned line printing");

    // Triggered-line boost: Bulbasaur crossed 20; Ivysaur candidates get x4
    // while Exeggutor (registered Grass line, not triggered) keeps 1x.
    ResetRewardTestSave();
    {
        static const u16 avoidIds[] = {
            TEST_REWARD_IVYSAUR, TEST_REWARD_IVYSAUR_2, TEST_REWARD_EXEGGUTOR
        };
        u32 ivyCount = 0, exeCount = 0;

        RegisterRewardTestSpecies(SPECIES_BULBASAUR);
        RegisterRewardTestSpecies(SPECIES_EXEGGCUTE);
        FindRewardTestSeedAvoidingShiny(avoidIds, ARRAY_COUNT(avoidIds));
        Check(TcgEvoRewards_GetCandidateWeight(TEST_REWARD_IVYSAUR, TRUE)
              == TCG_SHINY_WEIGHT_NORMAL * TCG_EVO_REWARD_TRIGGER_LINE_BOOST * TCG_EVO_REWARD_UNOWNED_CARD_BOOST
           && TcgEvoRewards_GetCandidateWeight(TEST_REWARD_EXEGGUTOR, FALSE)
              == TCG_SHINY_WEIGHT_NORMAL * TCG_EVO_REWARD_UNOWNED_CARD_BOOST,
              "triggered evolution line receives the 4x reward weight boost");

        totalWeight = TcgEvoRewards_GetCandidateWeight(TEST_REWARD_IVYSAUR, TRUE)
                    + TcgEvoRewards_GetCandidateWeight(TEST_REWARD_IVYSAUR_2, TRUE)
                    + TcgEvoRewards_GetCandidateWeight(TEST_REWARD_EXEGGUTOR, FALSE);
        cards[0].cardId = TEST_REWARD_BULBASAUR;
        cards[0].previousWins = 19;
        cards[0].newWins = 20;
        for (roll = 0; roll < totalWeight; roll++)
        {
            if (!TcgEvoRewards_SelectForBattleWithRoll(cards, 1, roll, &result))
                break;
            if (result.cardId == TEST_REWARD_IVYSAUR || result.cardId == TEST_REWARD_IVYSAUR_2)
                ivyCount++;
            else if (result.cardId == TEST_REWARD_EXEGGUTOR)
                exeCount++;
        }
        Check(ivyCount == 160 && exeCount == 20,
              "weighted selection gives the triggered Bulbasaur line 4x the untriggered Exeggcute line");
    }

    // Stage 2 rewards at 150/200, base duplicate fallback, and higher
    // missing-only: once every registered Stage 2 species and Stage 1 species
    // are owned, 200 grants nothing.
    ResetRewardTestSave();
    RegisterRewardTestSpecies(SPECIES_BULBASAUR);
    RegisterRewardTestSpecies(SPECIES_EXEGGCUTE);
    cards[0].cardId = TEST_REWARD_IVYSAUR;
    cards[0].previousWins = 149;
    cards[0].newWins = 150;
    Check(TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result)
       && result.cardId == TEST_REWARD_VENUSAUR
       && result.stage == TCG_EVO_REWARD_STAGE_2
       && result.milestone == 150
       && !result.usedDuplicateFallback,
          "Stage 2 base milestone 150 selects a missing Stage 2 evolution, not a Stage 1 card");
    cards[0].previousWins = 199;
    cards[0].newWins = 200;
    Check(TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result)
       && result.cardId == TEST_REWARD_VENUSAUR
       && result.stage == TCG_EVO_REWARD_STAGE_2
       && result.milestone == 200,
          "higher milestones re-check missing Stage 2 evolutions");
    TcgSave_AddCard(TEST_REWARD_VENUSAUR, 1);
    TcgSave_AddCard(TEST_REWARD_IVYSAUR, 1);
    TcgSave_AddCard(TEST_REWARD_EXEGGUTOR, 1);
    cards[0].previousWins = 149;
    cards[0].newWins = 150;
    Check(TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result)
       && result.cardId == TEST_REWARD_VENUSAUR
       && result.stage == TCG_EVO_REWARD_STAGE_2
       && result.usedDuplicateFallback,
          "Stage 2 base milestone allows a duplicate fallback when all eligible evolutions are owned");
    cards[0].previousWins = 199;
    cards[0].newWins = 200;
    Check(!TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result),
          "higher Stage 2 milestone grants no reward once all eligible evolutions are already owned");

    // At most one reward card per battle; Stage 2 wins when a battle crosses
    // both a Stage 1 and a Stage 2 threshold.
    ResetRewardTestSave();
    RegisterRewardTestSpecies(SPECIES_BULBASAUR);
    RegisterRewardTestSpecies(SPECIES_EXEGGCUTE);
    memset(cards, 0, sizeof(cards));
    cards[0].cardId = TEST_REWARD_BULBASAUR;
    cards[0].previousWins = 19;
    cards[0].newWins = 20;
    cards[1].cardId = TEST_REWARD_IVYSAUR;
    cards[1].previousWins = 149;
    cards[1].newWins = 150;
    Check(TcgEvoRewards_SelectForBattleWithRoll(cards, 2, 0, &result)
       && result.cardId == TEST_REWARD_VENUSAUR
       && result.stage == TCG_EVO_REWARD_STAGE_2
       && result.milestone == 150,
          "a battle crossing multiple milestones grants at most one card, preferring the higher stage");

    // No reward below 20 wins.
    ResetRewardTestSave();
    RegisterRewardTestSpecies(SPECIES_BULBASAUR);
    cards[0].cardId = TEST_REWARD_BULBASAUR;
    cards[0].previousWins = 14;
    cards[0].newWins = 15;
    Check(!TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result),
          "milestones below the 20-win Stage 1 threshold grant no evolution reward");

    // Debug helper: set the current card's win total directly and keep used
    // count semantics valid for existing and newly created stat entries.
    ResetRewardTestSave();
    TcgSave_AddBattleStat(TEST_REWARD_BULBASAUR, TRUE);
    TcgSave_AddBattleStat(TEST_REWARD_BULBASAUR, TRUE);
    TcgSave_SetCardWonCount(TEST_REWARD_BULBASAUR, 19);
    TcgSave_SetCardWonCount(TEST_REWARD_CHARMANDER, 149);
    TcgSave_SetCardWonCount(TEST_REWARD_VENUSAUR, 20000);
    Check(TcgSave_GetCardWonCount(TEST_REWARD_BULBASAUR) == 19
       && TcgSave_GetCardUsedCount(TEST_REWARD_BULBASAUR) == 2,
          "debug win setter updates an existing battle-stat entry without changing its used count");
    Check(TcgSave_GetCardWonCount(TEST_REWARD_CHARMANDER) == 149
       && TcgSave_GetCardUsedCount(TEST_REWARD_CHARMANDER) == 1,
          "debug win setter creates a valid entry at 149 wins for the next Stage 2 milestone");
    Check(TcgSave_GetCardWonCount(TEST_REWARD_VENUSAUR) == TCG_SAVE_MAX_BATTLE_WINS,
          "debug win setter clamps values to the packed 4-digit win maximum");

    // Debug toggle: ignore ownership and registration so rewards can still be
    // tested when every evolution is already owned (or no base is captured).
    ResetRewardTestSave();
    memset(cards, 0, sizeof(cards));
    cards[0].cardId = TEST_REWARD_BULBASAUR;
    cards[0].previousWins = 19;
    cards[0].newWins = 20;
    TcgEvoRewards_SetDebugAllowAnyRewards(FALSE);
    Check(!TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result),
          "without the debug toggle, an unregistered base has no reward candidates");
    TcgEvoRewards_SetDebugAllowAnyRewards(TRUE);
    Check(TcgEvoRewards_GetDebugAllowAnyRewards(),
          "the debug reward toggle can be enabled");
    Check(TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result)
       && result.stage == TCG_EVO_REWARD_STAGE_1
       && result.milestone == 20
       && (result.cardId == TEST_REWARD_IVYSAUR
        || result.cardId == TEST_REWARD_IVYSAUR_2
        || result.cardId == TEST_REWARD_EXEGGUTOR
        || result.cardId == TEST_REWARD_CLEFABLE),
          "the debug toggle allows stage/type candidates even with no captured base species");
    ResetRewardTestSave();
    RegisterRewardTestSpecies(SPECIES_BULBASAUR);
    RegisterRewardTestSpecies(SPECIES_EXEGGCUTE);
    TcgSave_AddCard(TEST_REWARD_IVYSAUR, 1);
    TcgSave_AddCard(TEST_REWARD_EXEGGUTOR, 1);
    cards[0].previousWins = 24;
    cards[0].newWins = 25;
    TcgEvoRewards_SetDebugAllowAnyRewards(FALSE);
    Check(!TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result),
          "without the debug toggle, a higher milestone with all evolutions owned grants nothing");
    TcgEvoRewards_SetDebugAllowAnyRewards(TRUE);
    Check(TcgEvoRewards_SelectForBattleWithRoll(cards, 1, 0, &result)
       && result.stage == TCG_EVO_REWARD_STAGE_1
       && result.milestone == 25,
          "the debug toggle permits owned evolution rewards even at higher milestones");
    TcgEvoRewards_SetDebugAllowAnyRewards(FALSE);
    Check(!TcgEvoRewards_GetDebugAllowAnyRewards(),
          "the debug reward toggle can be turned off again");

    // Deterministic shiny profile: shiny candidates carry a lower weight.
    ResetRewardTestSave();
    TcgSave_Get()->shinySeed = 0x2468ACE1u;
    TcgShiny_SetRatioMode(TCG_SHINY_RATIO_512);
    {
        u16 shinyId = 0, normalId = 0;

        for (i = 0; i < ARRAY_COUNT(sRewardTestPokemonIds); i++)
        {
            u16 id = sRewardTestPokemonIds[i];
            const struct TcgCardInfo *info = GetTcgCardInfo(id);

            if (info == NULL || info->encounterWeight == 0)
                continue;
            if (TcgShiny_IsCardShiny(id))
            {
                if (shinyId == 0)
                    shinyId = id;
            }
            else if (normalId == 0)
            {
                normalId = id;
            }
        }
        Check(shinyId != 0 && normalId != 0,
              "deterministic shiny profile marks some reward candidates shiny and others normal");
        if (shinyId != 0 && normalId != 0)
            Check(TcgShiny_IsCardShiny(shinyId)
               && !TcgShiny_IsCardShiny(normalId)
               && TcgEvoRewards_GetCandidateWeight(shinyId, FALSE)
                  < TcgEvoRewards_GetCandidateWeight(normalId, FALSE),
                  "shiny reward candidates have strictly lower probability weight than normal candidates");
    }

    // Source-level integration checks for battle-end selection, deferred
    // evolution animation and post-animation card granting.
    {
        char *tcgSrc = ReadSourceFile("src/tcg_progress.c");
        char *battleSrc = ReadSourceFile("src/battle_main.c");
        char *evoSceneSrc = ReadSourceFile("src/evolution_scene.c");
        char *debugSrc = ReadSourceFile("src/debug.c");
        char *saveSrc = ReadSourceFile("src/tcg_save.c");

        Check(tcgSrc != NULL && battleSrc != NULL && evoSceneSrc != NULL
           && debugSrc != NULL && saveSrc != NULL,
              "evolution-reward integration sources are readable by the host harness");
        if (tcgSrc != NULL)
        {
            Check(strstr(tcgSrc, "#include \"tcg_evolution_rewards.h\"") != NULL
               && strstr(tcgSrc, "TcgEvoRewards_SelectForBattle(progress, seenCount, &reward)") != NULL
               && strstr(tcgSrc, "sPendingEvolutionRewardCardId = reward.cardId;") != NULL
               && strstr(tcgSrc, "bool8 TcgEvolutionReward_HasPending(void)") != NULL
               && strstr(tcgSrc, "bool8 TcgEvolutionReward_PrepareScene(u16 *outPostEvoSpecies, u8 *outPartyId)") != NULL
               && strstr(tcgSrc, "void TcgEvolutionReward_Complete(void)") != NULL
               && strstr(tcgSrc, "const u8 *TcgEvolutionReward_BuildPutAwayMessage(void)") != NULL
               && strstr(tcgSrc, "GetTcgCardBagPocket(sPendingEvolutionRewardCardId)") != NULL
               && strstr(tcgSrc, "gPocketNamesStringsTable[pocket]") != NULL
               && strstr(tcgSrc, "gBattleStringsTable[STRINGID_TCG_CARD_PUT_AWAY]") != NULL
               && strstr(tcgSrc, "*end++ = CHAR_PROMPT_CLEAR;") != NULL
               && strstr(tcgSrc, "AddCardToBag(cardId, 1);") != NULL
               && strstr(tcgSrc, "sPendingEvolutionRewardCardId = 0;") != NULL
               && strstr(tcgSrc, "SE_EXP") == NULL,
                  "TCG battle end selects one reward card, prepares a pre-evolution mon, formats the pocket put-away line and grants the card only after the scene");
        }
        if (battleSrc != NULL)
        {
            Check(strstr(tcgSrc, "bool8 TcgWinMilestone_BeginBattleWon(void)") != NULL
               && strstr(tcgSrc,
                  "        if (TcgMessage_IsBusy())\n"
                  "            return TRUE;") != NULL
               && strstr(tcgSrc,
                  "        if (!IsFanfareTaskInactive() || TcgMessage_IsBusy())\n"
                  "            return TRUE;") != NULL
               && strstr(battleSrc,
                  "    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgWinMilestone_BeginBattleWon())\n"
                  "    {\n"
                  "        gBattleMainFunc = HandleEndTurn_WaitTcgMilestone;\n"
                  "        return;\n"
                  "    }") != NULL
               && strstr(battleSrc,
                  "static void HandleEndTurn_WaitTcgMilestone(void)\n"
                  "{\n"
                  "    if (TcgWinMilestone_BeginBattleWon())\n"
                  "        return;\n"
                  "    HandleEndTurn_BattleWon();\n"
                  "}") != NULL
               && strstr(battleSrc, "BattleScript_LocalTrainerBattleWon") != NULL
               && strstr(battleSrc, "TcgWinMilestone_BeginBattleWon()")
                  < strstr(battleSrc, "BattleScript_LocalTrainerBattleWon"),
                  "TCG win milestone waits before the victory script (You defeated / prize money) like a level-up message");
            Check(strstr(battleSrc, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgEvolutionReward_HasPending())") != NULL
               && strstr(battleSrc, "gBattleMainFunc = StartTcgEvolutionReward;") != NULL
               && strstr(battleSrc, "EvolutionRewardScene(&gPlayerParty[partyId], postEvoSpecies, partyId);") != NULL
               && strstr(battleSrc, "TcgEvolutionReward_Complete();") != NULL
               && strstr(battleSrc, "gBattleMainFunc = TryEvolvePokemon;") != NULL
               && strstr(battleSrc, "SE_EXP") == NULL,
                  "post-battle TCG reward plays EvolutionRewardScene before TryEvolvePokemon while preserving the non-TCG flow");
        }
        if (evoSceneSrc != NULL)
        {
            Check(strstr(evoSceneSrc, "void EvolutionRewardScene(struct Pokemon *mon, u16 postEvoSpecies, u8 partyId)") != NULL
               && strstr(evoSceneSrc, "if (!sEvoRewardMode)\n                PlaySE(SE_EXP);") != NULL
               && strstr(evoSceneSrc, "if (sEvoRewardMode || IsSEPlaying())") != NULL
               && strstr(evoSceneSrc,
                  "            if (sEvoRewardMode)\n"
                  "            {\n"
                  "                // Reward cards are not real party Pokemon: show the capture-\n"
                  "                // style pocket confirmation after the congrats text, then\n"
                  "                // wait for it to be dismissed before fading out.\n"
                  "                BattlePutTextOnWindow(TcgEvolutionReward_BuildPutAwayMessage(), B_WIN_MSG);\n"
                  "                gTasks[taskId].tState = EVOSTATE_REWARD_PUT_AWAY;") != NULL
               && strstr(evoSceneSrc,
                  "    case EVOSTATE_REWARD_PUT_AWAY:\n"
                  "        if (!IsTextPrinterActiveOnWindow(0))\n"
                  "        {\n"
                  "            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);\n"
                  "            gTasks[taskId].tState = EVOSTATE_END;\n"
                  "        }\n"
                  "        break;") != NULL
               && strstr(evoSceneSrc, "if (!sEvoRewardMode && !gTasks[taskId].tEvoWasStopped)\n                CreateShedinja") != NULL,
                  "reward evolution mode replaces move prompts with the capture-style pocket message, waits for dismissal, and skips Shedinja/SE_EXP");
        }
        if (debugSrc != NULL && tcgSrc != NULL && saveSrc != NULL)
        {
            Check(strstr(debugSrc, "COMPOUND_STRING(\"TCG.\")") != NULL
               && strstr(debugSrc, "COMPOUND_STRING(\"Deck wins -> 19\")") != NULL
               && strstr(debugSrc, "COMPOUND_STRING(\"Deck wins -> 149\")") != NULL
               && strstr(debugSrc, "TcgDebug_SetCurrentDeckWins(19)") != NULL
               && strstr(debugSrc, "TcgDebug_SetCurrentDeckWins(149)") != NULL
               && strstr(debugSrc, "TcgEvoRewards_SetDebugAllowAnyRewards(!TcgEvoRewards_GetDebugAllowAnyRewards());") != NULL
               && strstr(debugSrc, "sDebugMenuListData->listId = 3;") != NULL
               && strstr(debugSrc, "DebugAction_OpenSubMenuTcg") != NULL,
                  "debug menu exposes TCG deck win setup and the owned/unregistered reward toggle");
            Check(strstr(tcgSrc, "bool8 TcgDebug_SetCurrentDeckWins(u16 wins)") != NULL
               && strstr(tcgSrc, "TcgCollectDeckCard(gDefaultDecks[deckIndex].cards[i], seen, &seenCount);") != NULL
               && strstr(tcgSrc, "TcgSave_SetCardWonCount(seen[i], wins);") != NULL
               && strstr(saveSrc, "void TcgSave_SetCardWonCount(u16 cardId, u16 wins)") != NULL,
                  "TCG debug win setup updates every unique card in the active deck's packed win stats");
        }
        free(tcgSrc);
        free(battleSrc);
        free(evoSceneSrc);
        free(debugSrc);
        free(saveSrc);
    }

    EndRewardTestCards();
    memset(sHostDexSeen, 0, sizeof(sHostDexSeen));
    memset(sHostDexCaught, 0, sizeof(sHostDexCaught));
    sSaveBlock3 = saved;
}

static void TestTcgChallengeIntegrationIsolationInHost(void)
{
    char *tcgSrc = ReadSourceFile("src/tcg.c");
    char *tcgProgress = ReadSourceFile("src/tcg_progress.c");
    char *menuSrc = ReadSourceFile("src/challenge_menu.c");
    char *storySrc = ReadSourceFile("src/tcg_hns_story.c");
    char *mainSrc = ReadSourceFile("src/battle_main.c");
    char *commandsSrc = ReadSourceFile("src/battle_script_commands.c");
    char *scriptSrc = ReadSourceFile("data/scripts/tcg_hns.inc");
    char *itemSrc = ReadSourceFile("src/item.c");
    char *playerSrc = ReadSourceFile("src/battle_controller_player.c");
    char *itemDataSrc = ReadSourceFile("src/data/items.h");
    char *tcgCardDataSrc = ReadSourceFile("src/data/tcg_cards.h");
    char *tcgChallengesSrc = ReadSourceFile("src/tcg_challenges.c");
    char *battleEndTurnSrc = ReadSourceFile("src/battle_end_turn.c");
    char *fieldPoisonSrc = ReadSourceFile("src/field_poison.c");

    Check(tcgSrc != NULL && menuSrc != NULL && storySrc != NULL
       && mainSrc != NULL && commandsSrc != NULL && scriptSrc != NULL
       && itemSrc != NULL && playerSrc != NULL
       && itemDataSrc != NULL && tcgCardDataSrc != NULL
       && tcgChallengesSrc != NULL && battleEndTurnSrc != NULL
       && fieldPoisonSrc != NULL,
          "TCG challenge integration sources are readable by the host harness");

    if (tcgSrc != NULL)
    {
        Check(strstr(tcgSrc, "void TcgChallenge_ApplyNuzlockeLosses(void)") != NULL
           && strstr(tcgSrc, "void TcgChallenge_ApplyMirrorThief(void)") != NULL
           && strstr(tcgSrc,
               "        remaining = TcgChallenges_GetPostKnockOutCardCount(\n"
               "            count, cs->tx_Nuzlocke_Deletion != 0);\n") != NULL
           && strstr(tcgChallengesSrc,
               "u16 TcgChallenges_GetPostKnockOutCardCount(u16 currentCount, bool8 loseAllCopies)\n"
               "{\n"
               "    if (currentCount == 0 || loseAllCopies)\n"
               "        return 0;\n"
               "    return currentCount - 1;\n"
               "}") != NULL,
              "TCG Nuzlocke KO penalties distinguish LOSE 1 from LOSE ALL, and Mirror Thief is implemented");
        Check(strstr(tcgChallengesSrc,
               "     || info->cardType > CARD_TYPE_POKEMON_STAGE2\n"
               "     || info->pokemonPowerId == 0)\n"
               "        return NULL;") != NULL,
              "ABILITIES randomization only swaps Abilities on cards that already have one");
        Check(strstr(tcgProgress, "void TcgWinMilestone_ResetBattle(void)") != NULL
           && strstr(tcgSrc, "TcgWinMilestone_ResetBattle();\n    TcgMessage_BeginBattle();") != NULL
           && strstr(tcgProgress,
              "    if (sTcgWinMilestoneEndState == 0)\n"
              "    {\n"
              "        sTcgWinMilestoneEndState = 2;\n"
              "        if (completed)\n"
              "            TcgSave_RecordBattleStats(won);") != NULL
           && strstr(tcgProgress,
              "            TcgUi_ShowMessage(B_WIN_MSG, sTcgWinMilestoneMessage);\n"
              "            PlayFanfare(MUS_LEVEL_UP);\n"
              "            sTcgWinMilestoneMessage[0] = EOS;\n"
              "            sTcgWinMilestoneEndState = 1;\n"
              "            return TRUE;") != NULL,
              "post-battle win milestone notification shows one queued message, waits for it, and plays the level-up fanfare only when triggered");
        Check(strstr(tcgSrc,
            "    if (GameMode_IsTcg()\n"
            "     && (gBattleTypeFlags & BATTLE_TYPE_TRAINER)\n"
            "     && gSaveBlock3Ptr->challengeSettings.tx_Challenges_Mirror)\n"
            "    {\n"
            "        // MIRROR MODE: fight trainer battles with the rival's deck recipe") != NULL,
              "Mirror Mode uses the rival deck only for TCG trainer battles");
        Check(strstr(tcgSrc, "if (GameMode_IsTcg()\n     && (gSaveBlock3Ptr->challengeSettings.tx_Random_Starter\n      || IsOneTypeChallengeActive()))") != NULL,
              "randomized starter deck selection also guarantees a legal One Type starter");
    }

    if (mainSrc != NULL)
    {
        Check(strstr(mainSrc,
            "            TcgChallenge_ApplyNuzlockeLosses();\n"
            "            TcgChallenge_ApplyMirrorThief();\n"
            "            TcgMessage_ResetForBattleEnd();") != NULL,
              "Nuzlocke losses and Mirror Thief run only inside the TCG end-of-battle block");
        Check(strstr(mainSrc, "if (!GameMode_IsTcg()\n             && gSaveBlock3Ptr->challengeSettings.tx_Challenges_Mirror") != NULL
           && strstr(mainSrc, "if (!GameMode_IsTcg()\n         && gSaveBlock3Ptr->challengeSettings.tx_Challenges_Mirror") != NULL,
              "the legacy RPG Mirror party swap is disabled in TCG mode at both battle start and end");
    }

    if (commandsSrc != NULL)
    {
        Check(strstr(commandsSrc,
            "    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || GameMode_IsTcg())\n"
            "    {\n"
            "        // TCG Pocket stores captured cards in the collection, never in\n"
            "        // gPlayerParty or the RPG PC boxes. Handle the capture before the\n"
            "        // vanilla party-full/swap-to-PC state machine so no state can touch\n"
            "        // the overworld party. This also covers Safari battles, which keep\n"
            "        // vanilla Safari rules while TCG mode is enabled.\n") != NULL,
              "TCG mode capture bypasses GiveCapturedMonToPlayer before card conversion, including Safari");
    }

    if (menuSrc != NULL)
    {
        {
            char *oakSpeech = ReadSourceFile("src/oak_speech_hns.c");
            char *debugSrc = ReadSourceFile("src/debug.c");

            Check(strstr(menuSrc, "static const u8 *const sChoices_RuleEditing[] = {\n    COMPOUND_STRING(\"RECOMMENDED\"),\n    COMPOUND_STRING(\"UNLOCKED\"),\n};") != NULL
               && strstr(menuSrc, "enum {\n    ITEM_FEATURES_RULE_EDITING,\n    ITEM_FEATURES_RTC_TYPE,") != NULL
               && strstr(menuSrc, "if (gSaveBlock3Ptr != NULL && gSaveBlock3Ptr->challengeSettings.tx_Features_RuleEditing)\n        return LOCK_FREE;") != NULL
               && strstr(menuSrc, "&& tab == TAB_FEATURES\n     && itemIndex == ITEM_FEATURES_RULE_EDITING") != NULL
               && strstr(menuSrc, "cs->tx_Features_RuleEditing    = *GetSelectionPtr(TAB_FEATURES, ITEM_FEATURES_RULE_EDITING);") != NULL
               && strstr(menuSrc, ".singleChoice  = TRUE,") != NULL
               && strstr(menuSrc, "if (item->singleChoice)") != NULL
               && debugSrc != NULL
               && strstr(debugSrc, "static const struct DebugMenuOption sDebugMenu_Actions_RuleEditing[]") != NULL
               && strstr(debugSrc, "DebugAction_OpenSubMenuRuleEditing") != NULL
               && strstr(debugSrc, "DebugAction_ToggleRuleEditing") != NULL
               && strstr(debugSrc, "gSaveBlock3Ptr->challengeSettings.tx_Features_RuleEditing ^= 1;") != NULL
               && oakSpeech != NULL
               && strstr(oakSpeech, "RULE EDITING is UNLOCKED in") != NULL
               && strstr(oakSpeech, "However, after starting the game") == NULL,
                  "RULE EDITING keeps recommended locks by default, unlocks all mid-game policies when chosen, is toggleable from the debug menu, and its Oak disclaimer no longer hardcodes one-way rules");
            free(oakSpeech);
            free(debugSrc);
        }
        {
            char *aiMainSrc = ReadSourceFile("src/battle_ai_main.c");
            char *controllersSrc = ReadSourceFile("src/battle_controllers.c");
            char *battleMessageSrc = ReadSourceFile("src/battle_message.c");
            char *tcgMessageSrc = ReadSourceFile("src/tcg_message.c");
            char *optionMenuSrc = ReadSourceFile("src/option_menu.c");

            Check(strstr(menuSrc, "ITEM_FEATURES_AUTO_BATTLES") == NULL
               && strstr(menuSrc, "tx_Features_AutoBattles") == NULL
               && optionMenuSrc != NULL
               && strstr(optionMenuSrc, "ITEM_BATTLE_FAST_INTRO,\n    ITEM_BATTLE_FAST_BATTLES,\n    ITEM_BATTLE_AUTO_BATTLES,\n    ITEM_BATTLE_NEW_BACKGROUNDS,") != NULL
               && strstr(optionMenuSrc, "static const u8 *const sChoices_OffOn[] = {\n    COMPOUND_STRING(\"OFF\"),\n    COMPOUND_STRING(\"ON\"),\n};") != NULL
               && strstr(optionMenuSrc, "static const u8 *const sDesc_AutoBattles[] = {\n    COMPOUND_STRING(\"You choose the actions in\\nTrainer battles.\"),\n    COMPOUND_STRING(\"An AI plays your side in\\nTrainer battles.\"),\n};") != NULL
               && strstr(optionMenuSrc, "[ITEM_BATTLE_AUTO_BATTLES] = {\n        .name         = COMPOUND_STRING(\"AUTO BATTLES\"),\n        .descriptions = sDesc_AutoBattles,\n        .numChoices   = 2,\n        .choiceNames  = sChoices_OffOn,\n    },") != NULL
               && strstr(optionMenuSrc, "cs->autoBattles        = *GetSelectionPtr(TAB_BATTLE, ITEM_BATTLE_AUTO_BATTLES);") != NULL
               && strstr(optionMenuSrc, "*GetSelectionPtr(TAB_BATTLE, ITEM_BATTLE_AUTO_BATTLES)    = cs->autoBattles;") != NULL
               && strstr(menuSrc, "bool32 ChallengeMenu_IsAutoBattleActive(void)") != NULL
               && strstr(menuSrc, "if (gSaveBlock3Ptr == NULL || !gSaveBlock3Ptr->challengeSettings.autoBattles)") != NULL
               && strstr(menuSrc, "if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))") != NULL
               && playerSrc != NULL
               && strstr(playerSrc, "AutoBattle_PlayerChooseAction(battler);") != NULL
               && strstr(playerSrc, "AutoBattle_PlayerChooseMove(battler);") != NULL
               && strstr(playerSrc, "AutoBattle_PlayerChoosePokemon(battler);") != NULL
               && strstr(playerSrc, "TcgAutoBattle_OpenInitialActive(battler)") != NULL
               && strstr(playerSrc, "TcgAutoBattle_RunTurnStep(battler);") != NULL
               && strstr(playerSrc, "TcgAutoBattle_ChooseMove(battler);") != NULL
               && strstr(playerSrc, "TcgAI_FindEvolution(B_SIDE_PLAYER") != NULL
               && strstr(playerSrc, "TcgAI_FindTrainerCard(B_SIDE_PLAYER)") != NULL
               && strstr(playerSrc, "u8 autoSlot = TcgAutoBattle_PickPromotionSlot();") != NULL
               && strstr(playerSrc, "if (TcgAnim_IsBusy() || TcgTableAnimationActive(0) || !IsBattleAnimScriptIdle())\n            return;") != NULL
               && aiMainSrc != NULL
               && strstr(aiMainSrc, "bool32 autoClassic = ChallengeMenu_IsAutoBattleActive() && !(gBattleTypeFlags & BATTLE_TYPE_TCG);") != NULL
               && strstr(aiMainSrc, "else if (autoClassic)") != NULL
               && controllersSrc != NULL
               && strstr(controllersSrc, "if (ChallengeMenu_IsAutoBattleActive()\n     && !(gBattleTypeFlags & BATTLE_TYPE_TCG)\n     && BattlerIsPlayer(battlerId))") != NULL
               && battleMessageSrc != NULL
               && strstr(battleMessageSrc, "if ((gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED)) || gTestRunnerEnabled\n     || ((gBattleTypeFlags & BATTLE_TYPE_POKEDUDE) && windowId != B_WIN_OAK_OLD_MAN)\n     || ChallengeMenu_IsAutoBattleActive())\n        gTextFlags.autoScroll = TRUE;") != NULL
               && tcgMessageSrc != NULL
               && strstr(tcgMessageSrc, "if (ChallengeMenu_IsAutoBattleActive())\n        return TRUE;") != NULL
               && strstr(tcgMessageSrc, "if (ChallengeMenu_IsAutoBattleActive())\n    {\n        TcgUi_ShowMessageEx(windowId, text, autoDelay);\n        return;\n    }") != NULL,
                  "AUTO BATTLES is a BATTLE OPTIONS toggle that hands Trainer battles to the rival AI for classic battles, auto-plays TCG turns without opening menus, and auto-advances battle messages like recorded battles");
            free(aiMainSrc);
            free(controllersSrc);
            free(battleMessageSrc);
            free(tcgMessageSrc);
            free(optionMenuSrc);
        }
        Check(strstr(menuSrc, "static bool8 IsChallengeItemHiddenInTcg(u8 tab, u8 itemIndex)\n{\n    if (!GameMode_IsTcg())\n        return FALSE;") != NULL
           && strstr(menuSrc, "case ITEM_MODE_GEN_ONE_RECHARGE:\n            return TRUE;") != NULL
           && strstr(menuSrc, "case ITEM_MODE_SURVIVE_POISON:\n        case ITEM_MODE_GEN_ONE_RECHARGE:\n            return TRUE;") != NULL
           && strstr(menuSrc, "case ITEM_DIFFICULTY_LESS_ESCAPES:\n            return TRUE;") == NULL
           && strstr(menuSrc, "return itemIndex == ITEM_CHALLENGES_BST_EQUALIZER;") != NULL
           && strstr(menuSrc, "return itemIndex == ITEM_FEATURES_SHINY_CHANCE;") == NULL
           && strstr(menuSrc, ".tcgDescriptions = sDescTcg_ShinyChance,") != NULL
           && strstr(menuSrc, ".tcgName      = COMPOUND_STRING(\"TRAINER AI\"),") != NULL
           && strstr(menuSrc, "sDescTcg_TrainerAI[]") != NULL
           && strstr(menuSrc, ".tcgDescriptions = sDescTcg_TrainerAI,") != NULL
           && strstr(menuSrc, ".tcgChoiceNames  = sChoicesTcg_TrainerAI,") != NULL
           && strstr(menuSrc, ".tcgName      = COMPOUND_STRING(\"WIN MULTIPLIER\"),") != NULL
           && strstr(menuSrc, "sDescTcg_WinMultiplier[]") != NULL
           && strstr(menuSrc, ".tcgDescriptions = sDescTcg_WinMultiplier,") != NULL
           && strstr(menuSrc, ".tcgDescriptions = sDescTcg_LessEscapes,") == NULL
           && strstr(menuSrc, ".tcgDescriptions = sDescTcg_Expensive,") == NULL
           && strstr(menuSrc, "sDescTcg_SurvivePoison") == NULL
           && strstr(menuSrc, ".tcgDescriptions = sDescTcg_OneType,") == NULL,
              "TCG mode hides the MODE tab and other unsupported rows, keeps SHINY CHANCE with TCG wording, and reuses vanilla wording for LESS ESCAPES, ULTRA EXPENSIVE and ONE TYPE");
        Check(strstr(menuSrc,
               "static bool8 IsChallengeTabHiddenInTcg(u8 tab)\n"
               "{\n"
               "    return GameMode_IsTcg() && tab == TAB_MODE;\n"
               "}\n") != NULL
           && strstr(menuSrc,
               "static s8 GetNextVisibleTab(s8 tab, s8 direction)\n"
               "{\n"
               "    while (tab >= 0 && tab < TAB_COUNT && IsChallengeTabHiddenInTcg((u8)tab))\n"
               "        tab += direction;\n"
               "    return tab;\n"
               "}") != NULL
           && strstr(menuSrc, "sMenu->currentTab = GameMode_IsTcg() ? TAB_FEATURES : TAB_MODE;") != NULL
           && strstr(menuSrc, "s8 newTab = GetNextVisibleTab(sMenu->currentTab + direction, direction);") != NULL,
              "TCG mode removes the MODE tab, starts on FEATURES and skips hidden tabs while navigating");
        Check(strstr(menuSrc, ".tcgName      = COMPOUND_STRING(\"PRIZE LIMIT\"),") != NULL
           && strstr(menuSrc, ".tcgName      = COMPOUND_STRING(\"KO PENALTY\"),") != NULL
           && strstr(menuSrc, ".tcgChoiceNames  = sChoicesTcg_NuzlockeFainting,") != NULL
           && strstr(menuSrc, "COMPOUND_STRING(\"LOSE 1\"),\n    COMPOUND_STRING(\"LOSE ALL\"),") != NULL
           && strstr(menuSrc, ".tcgName      = COMPOUND_STRING(\"POWERS\"),") == NULL
           && strstr(menuSrc, "COMPOUND_STRING(\"ABILITIES\"),") != NULL
           && strstr(menuSrc, "sDescTcg_MirrorThief[]") != NULL,
              "TCG mode provides mode-specific names and choices, distinct KO penalties, and keeps the ABILITIES label");
        Check(strstr(menuSrc, "sDescTcg_ItemPlayer[] = {\n    COMPOUND_STRING(\"The player can use battle items.\"),") != NULL
           && strstr(menuSrc, "You can play Item cards.") == NULL
           && strstr(menuSrc, "Card attacks stay as printed.") == NULL
           && strstr(menuSrc, "Cards and packs") == NULL
           && strstr(menuSrc, "sDescTcg_RandomMoves[] = {\n    COMPOUND_STRING(\"Card attacks stay the same as in\\nthe base game.\"),\n    COMPOUND_STRING(\"Randomize all card attacks.\"),") != NULL
           && strstr(menuSrc, "sDescTcg_RandomAbilities[] = {\n    COMPOUND_STRING(\"Card Abilities stay the same as\\nin the base game.\"),\n    COMPOUND_STRING(\"Randomize only the Abilities\\ncards already have.\"),") != NULL
           && strstr(menuSrc, "sDescTcg_ShinyClause[] = {\n    COMPOUND_STRING(\"The player can always catch shiny\\ncards. RECOMMENDED!\"),") != NULL
           && strstr(menuSrc, "sDescTcg_EvoLimit[] = {\n    COMPOUND_STRING(\"Cards evolve as expected.\"),\n    COMPOUND_STRING(\"Cards can only evolve into their\\nfirst evolution.\"),\n    COMPOUND_STRING(\"Cards can NOT evolve at all!\"),") != NULL,
              "TCG challenge wording mirrors the non-TCG text (battle items, base-game phrasing, evolutions and shiny clause) while ABILITIES explains that only Ability cards are randomized");
        Check(strstr(menuSrc, "void ChallengeMenu_SanitizeForTcg(void)") != NULL
           && strstr(menuSrc, "if (GameMode_IsTcg())\n        ChallengeMenu_SanitizeForTcg();") != NULL
           && strstr(menuSrc, "    // SURVIVE POISON is an RPG-only rule and must never affect TCG poison KO.\n    cs->tx_Mode_PoisonSurvive = 0;") != NULL
           && strstr(menuSrc, "    cs->newBattleUI = 0;\n") != NULL
           && strstr(menuSrc, "    cs->tx_Challenges_ExpMultiplier = 0;\n    cs->tx_Challenges_TrainerScalingEVs = 0;\n") != NULL,
              "hidden RPG-only options, including SURVIVE POISON and classic battle UI, are sanitized at TCG activation and after a TCG menu save");
        Check(strstr(menuSrc, "cs->tx_Tcg_WinMultiplier        = *GetSelectionPtr(TAB_DIFFICULTY, ITEM_DIFFICULTY_EXP_MULTIPLIER);") != NULL
           && strstr(menuSrc, "cs->tx_Tcg_TrainerAiTier        = *GetSelectionPtr(TAB_DIFFICULTY, ITEM_DIFFICULTY_SCALING_EVS);") != NULL
           && strstr(menuSrc, "*GetSelectionPtr(TAB_DIFFICULTY, ITEM_DIFFICULTY_EXP_MULTIPLIER) = cs->tx_Tcg_WinMultiplier;") != NULL
           && strstr(menuSrc, "*GetSelectionPtr(TAB_DIFFICULTY, ITEM_DIFFICULTY_SCALING_EVS)    = cs->tx_Tcg_TrainerAiTier;") != NULL
           && strstr(menuSrc, "u8 GetCurrentTcgTrainerAiTier(void)\n{\n    if (gSaveBlock3Ptr == NULL)\n        return 0;\n    return gSaveBlock3Ptr->challengeSettings.tx_Tcg_TrainerAiTier;\n}") != NULL,
              "TCG WIN MULTIPLIER and TRAINER AI save to and load from their own TCG fields instead of classic EXP/EV fields");
        Check(battleEndTurnSrc != NULL
           && strstr(battleEndTurnSrc, "tx_Mode_PoisonSurvive") == NULL
           && strstr(fieldPoisonSrc,
               "static bool32 IsSurvivePoisonActive(void)\n"
               "{\n"
               "    return !GameMode_IsTcg()\n"
               "        && gSaveBlock3Ptr->challengeSettings.tx_Mode_PoisonSurvive != 0;\n"
               "}") != NULL,
              "SURVIVE POISON is ignored in TCG battle and overworld poison handling");
    }

    if (storySrc != NULL)
    {
        Check(strstr(storySrc, "    ChallengeMenu_SanitizeForTcg();\n    GiveStarterDeck(VarGet(VAR_STARTER_MON));") != NULL
           && strstr(storySrc, "void TcgHns_Script_IsPokecenterBlocked(struct ScriptContext *ctx)") != NULL
           && strstr(storySrc, "if (!GameMode_IsTcg() || IsPokecenterChallengeActivated())") != NULL,
              "HnS TCG activation sanitizes challenge settings and blocks the nurse under POKeMON CENTER");
    }

    if (scriptSrc != NULL)
    {
        Check(strstr(scriptSrc, "TcgHns_EventScript_PkmnCenterNurse::\n\tcallnative TcgHns_Script_IsPokecenterBlocked") != NULL
           && strstr(scriptSrc, "TcgHns_EventScript_PkmnCenterNurse_Blocked::") != NULL,
              "the TCG nurse script routes blocked POKeMON CENTER visits to a dedicated refusal");
    }

    if (itemSrc != NULL && itemDataSrc != NULL)
    {
        Check(strstr(itemSrc, "IsTcgFieldOnlyItem") == NULL
           && strstr(itemDataSrc, ".name = ITEM_NAME(\"ESCAPE ROPE\"),") != NULL
           && strstr(itemDataSrc, "Use to escape\\n") != NULL
           && strstr(itemDataSrc, ".name = ITEM_NAME(\"REPEL\"),") != NULL
           && strstr(itemDataSrc, ".name = ITEM_NAME(\"SUPER REPEL\"),") != NULL
           && strstr(itemDataSrc, ".name = ITEM_NAME(\"SWITCH\"),") == NULL,
              "Escape Rope and Repels keep their vanilla item definitions in the TCG item table");
    }

    if (tcgSrc != NULL && tcgCardDataSrc != NULL)
    {
        Check(strstr(tcgSrc, "case ITEM_ESCAPE_ROPE:\n        return CARD_SWITCH;") == NULL
           && strstr(tcgSrc, "switch (itemId)\n    {\n    case ITEM_POKE_DOLL:") == NULL
           && strstr(tcgCardDataSrc, ".equivItemId = ITEM_ESCAPE_ROPE,") == NULL
           && strstr(tcgCardDataSrc, ".equivItemId = ITEM_REPEL,") == NULL
           && strstr(tcgCardDataSrc, ".equivItemId = ITEM_SUPER_REPEL,") == NULL
           && strstr(tcgCardDataSrc, "        .name = sCardName_410,\n        .species = SPECIES_NONE,\n        .preEvoSpecies = SPECIES_NONE,\n        .equivItemId = ITEM_CARBOS,\n        .iconItemId = ITEM_EJECT_BUTTON,") != NULL,
              "the rank mapping is strictly 1:1 and converts neither Escape Rope nor Repels; Switch keeps its Eject Button icon but converts from Carbos");
    }

    if (playerSrc != NULL)
    {
        Check(strstr(playerSrc, "else if (JOY_NEW(B_BUTTON) && Tcg_IsWildBattle())") == NULL,
              "TCG wild battles do not expose B as a run shortcut");
    }

    free(tcgSrc);
    free(menuSrc);
    free(storySrc);
    free(mainSrc);
    free(commandsSrc);
    free(scriptSrc);
    free(itemSrc);
    free(playerSrc);
    free(itemDataSrc);
    free(tcgCardDataSrc);
    free(tcgChallengesSrc);
    free(battleEndTurnSrc);
    free(fieldPoisonSrc);
}

static void TestTcgBattleUiV2InHost(void)
{
    char *uiHeader = ReadSourceFile("include/tcg_battle_ui.h");
    char *ui = ReadSourceFile("src/tcg_battle_ui.c");
    char *battleInterface = ReadSourceFile("src/battle_interface.c");
    char *battleAnimMons = ReadSourceFile("src/battle_anim_mons.c");
    char *player = ReadSourceFile("src/battle_controller_player.c");
    char *battleBg = ReadSourceFile("src/battle_bg.c");
    char *battleMain = ReadSourceFile("src/battle_main.c");
    char *battleAnim = ReadSourceFile("src/battle_anim.c");
    char *tcgVisual = ReadSourceFile("src/tcg_visual.c");
    char *summary = ReadSourceFile("src/pokemon_summary_screen.c");
    char *tcgMessage = ReadSourceFile("src/tcg_message.c");
    char *tcgBenchUi = ReadSourceFile("src/tcg_bench_ui.c");
    char *battleGfxSfx = ReadSourceFile("src/battle_gfx_sfx_util.c");
    char *battleMessage = ReadSourceFile("src/battle_message.c");
    char *battleScript = ReadSourceFile("src/battle_script_commands.c");
    char *tcgCardIcons = ReadSourceFile("src/tcg_card_icons.c");
    char *battleIntro = ReadSourceFile("src/battle_intro.c");
    char *battleControllers = ReadSourceFile("src/battle_controllers.c");
    char *battleOpponent = ReadSourceFile("src/battle_controller_opponent.c");
    char *textSrc = ReadSourceFile("src/text.c");
    char *reshow = ReadSourceFile("src/reshow_battle_screen.c");
    char *paletteSrc = ReadSourceFile("src/palette.c");
    char *cardView = ReadSourceFile("src/tcg/ui/card_view.c");
    char *cardTransition = ReadSourceFile("src/tcg/ui/card_transition.c");
    char *party = ReadSourceFile("src/party_menu.c");

    Check(uiHeader != NULL && ui != NULL && battleInterface != NULL
       && battleAnimMons != NULL && player != NULL && battleBg != NULL
       && battleMain != NULL && battleAnim != NULL && tcgVisual != NULL
       && summary != NULL && tcgMessage != NULL && tcgBenchUi != NULL
       && battleGfxSfx != NULL && battleMessage != NULL && battleScript != NULL && tcgCardIcons != NULL
       && battleIntro != NULL && battleControllers != NULL && battleOpponent != NULL
       && textSrc != NULL && reshow != NULL && paletteSrc != NULL
       && cardView != NULL && cardTransition != NULL && party != NULL,
          "TCG battle UI v2 sources are readable by the host harness");

    if (uiHeader == NULL || ui == NULL || battleInterface == NULL
     || battleAnimMons == NULL || player == NULL || battleBg == NULL
     || battleMain == NULL || battleAnim == NULL || tcgVisual == NULL
     || summary == NULL || tcgMessage == NULL || tcgBenchUi == NULL
     || battleGfxSfx == NULL || battleMessage == NULL || battleScript == NULL || tcgCardIcons == NULL
     || battleIntro == NULL || battleControllers == NULL || battleOpponent == NULL
     || textSrc == NULL || reshow == NULL || paletteSrc == NULL
     || cardView == NULL || cardTransition == NULL || party == NULL)
        return;

    Check(strstr(uiHeader, "#define TCG_BATTLE_UI_SHIFT_Y       18") != NULL
       && strstr(uiHeader, "#define TCG_BENCH_BAND_H            30") != NULL
       && strstr(uiHeader, "#define TCG_BATTLE_SCENE_TOP        TCG_BENCH_BAND_H") != NULL
       && strstr(uiHeader, "#define TCG_BATTLE_SCENE_BOTTOM     (DISPLAY_HEIGHT - TCG_BENCH_BAND_H)") != NULL,
          "TCG battle UI defines the 18 px shift and 30 px bench bands");

    Check(strstr(battleInterface, "if (TcgBattleUi_IsShiftedBattle())\n        *y += TCG_BATTLE_UI_SHIFT_Y;") != NULL
       && strstr(battleAnimMons, "retVal += TCG_BATTLE_UI_SHIFT_Y;") != NULL
       && strstr(battleAnimMons, "y += TCG_BATTLE_UI_SHIFT_Y;") != NULL
       && strstr(battleInterface, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) || GameMode_IsTcg())\n        return BATTLE_COORDS_SINGLES;") != NULL,
          "TCG active healthboxes, battlers and coordinates use singles shifted by 18 px");

    Check(strstr(battleInterface, "if (IsDoubleBattle() || (gBattleTypeFlags & BATTLE_TYPE_SAFARI))\n        return;") != NULL
       && strstr(battleInterface, "if (TcgBattleUi_IsShiftedBattle())\n    {\n        for (u8 side = 0; side < NUM_BATTLE_SIDES; side++)") != NULL
       && strstr(ui, "(side == B_SIDE_OPPONENT && Tcg_IsWildBattle() && slot > 2)") != NULL
       && strstr(ui, "if (Tcg_IsWildBattle())\n    {\n        // BAG and RUN stay 70 px apart (the original 6 px gap between their\n        // 64 px slots). Centring them between the 51 px quick-ball card\n        // (x=0..50) and the END TURN card (x=211..235) leaves equal 13 px\n        // gaps on both outer sides: quick-ball -> BAG and RUN -> END TURN.\n        static const s16 sWild[2] = {96, 166};") != NULL
       && strstr(battleInterface, "for (u8 i = 0; i < 2; i++)\n        UpdateTcgWildShortcutIcons") == NULL
       && strstr(battleInterface, "static const u8 sTcgWildShortcutBagText[] = _(\"BAG\");") != NULL
       && strstr(battleInterface, "static const u8 sTcgWildShortcutRunText[] = _(\"RUN\");") != NULL
       && strstr(battleInterface, "DrawTcgBenchHp(side, slot,\n                        (slot == 1) ? sTcgWildShortcutBagText : sTcgWildShortcutRunText,") != NULL
       && strstr(battleInterface, "DrawTcgBenchHp(side, slot,\n                            (slot == 1) ? sTcgWildShortcutBagText : sTcgWildShortcutRunText,\n                            layout.hpX, layout.hpY + TcgBench_GetEntranceOffset(side),\n                            showBench);") != NULL,
          "TCG bench keeps three trainer slots and only two centred wild shortcut slots with BAG/RUN labels in both shifted and classic layouts while vanilla doubles stay untouched");

    Check(strstr(uiHeader, "TCG_UI_TARGET_BALL_MENU") != NULL
       && strstr(uiHeader, "#define TCG_UI_BALL_MENU_X          25") != NULL
       && strstr(uiHeader, "#define TCG_UI_BALL_MENU_SPRITE_X   32") != NULL
       && strstr(ui, "static const u8 sTcgBallWindowGfx[] = INCBIN_U8(\"graphics/battle_interface/tcg/tcg_ball_menu.4bpp\");") != NULL
       && strstr(ui, "static const struct OamData sTcgUiBallWindowOam =\n{\n    .shape = SPRITE_SHAPE(64x32),\n    .size = SPRITE_SIZE(64x32),") != NULL
       && strstr(ui, "static const struct OamData sTcgUiBallLabelOam =\n{\n    .shape = SPRITE_SHAPE(32x16),\n    .size = SPRITE_SIZE(32x16),") != NULL
       && strstr(ui, "static const u8 sText_BallLabel[] = _(\"BALL\");") != NULL
       && strstr(ui, "static const struct SpriteTemplate sTcgUiBallLabelTemplate =\n{\n    .tileTag = TAG_TCG_UI_BALL_LABEL,\n    .paletteTag = TAG_HEALTHBOX_PAL,") != NULL
       && strstr(ui, "AddSpriteTextPrinterParameterized6(sTcgUi.ballLabelSprite,\n                FONT_SMALL_NARROWER, 0, 1, 0, 0, sTcgBallLabelColor, 0,\n                sText_BallLabel);") != NULL
       && strstr(ui, "static void TcgUi_SyncBallLabel(bool32 show, s16 entranceOffset)") != NULL
       && strstr(ui, "gSprites[sTcgUi.ballWindowSprite].x = TCG_UI_BALL_MENU_SPRITE_X;\n    gSprites[sTcgUi.ballWindowSprite].y = TCG_UI_TOP_SLOT_Y + entranceOffset;") != NULL
       && strstr(ui, "gSprites[sTcgUi.ballIconSprite].x = TCG_UI_BALL_ICON_X;\n        gSprites[sTcgUi.ballIconSprite].y = TCG_UI_BALL_ICON_Y + entranceOffset + bounce;") != NULL
       && strstr(ui, "u16 arrow = show ? sTcgUiPalette[10] : sTcgUiPalette[4];\n    u16 outline = show ? sTcgUiPalette[11] : sTcgUiPalette[4];") != NULL
       && strstr(ui, "TcgUi_SyncBallMenu(visible && Tcg_IsWildBattle(),\n        TcgBench_GetEntranceOffset(B_SIDE_OPPONENT));") != NULL
       && strstr(ui, "if (kind == TCG_UI_TARGET_BALL_MENU)\n    {\n        *x = TCG_UI_BALL_MENU_X;\n        *y = TCG_UI_TOP_SLOT_Y + 5;\n    }") != NULL
       && strstr(ui, "if (slot == 1 && Tcg_IsWildBattle())\n            TcgUi_TryMoveFocus(TCG_UI_TARGET_BALL_MENU, 0, 0);") != NULL
       && strstr(player, "if (JOY_HELD(B_LAST_USED_BALL_BUTTON)\n                 && (JOY_NEW(DPAD_DOWN) || JOY_NEW(DPAD_RIGHT)))") != NULL
       && strstr(player, "TcgBattleUi_BounceBallMenuIcon();\n                        TcgBattleUi_Refresh();") != NULL
       && strstr(player, "else if (!JOY_HELD(B_LAST_USED_BALL_BUTTON) && CanThrowLastUsedBall())\n                {\n                    PlaySE(SE_SELECT);\n                    TcgPlayer_ThrowBallFromMenu(battler);\n                }") != NULL
       && strstr(player, "case TCG_UI_TARGET_BALL_MENU:\n            if (CanThrowLastUsedBall())\n            {\n                PlaySE(SE_SELECT);\n                TcgPlayer_ThrowBallFromMenu(battler);\n            }") != NULL,
          "wild TCG battles show the new quick-ball card flush left of BAG aligned with the rival slots, with a dynamic BALL label like BAG/RUN, centered ball icon and R-hold arrows while R cycles and finger A throws only the displayed ball");

    Check(strstr(cardView, "enum Move move = TcgChallenges_GetAttackMove(info, i);\n\n        if (move == MOVE_NONE || move == MOVE_RETREAT)\n            continue;") != NULL
       && strstr(player, "if (move == MOVE_RETREAT)\n            {\n                PlaySE(SE_FAILURE);\n                return;\n            }") == NULL
       && strstr(summary, "if (move == MOVE_RETREAT)\n            {\n                mName = sText_CardRetreat;") != NULL
       && strstr(summary, "if (move == MOVE_RETREAT)\n                {\n                    desc = sText_CardRetreatDescription;") != NULL,
          "MOVE_RETREAT is filtered from TCG battle card rows but still rendered in the Pokemon Summary");

    Check(strstr(player, "TcgBattleUi_SetCardActions(3, TRUE);") != NULL
       && strstr(player, "TcgBattleUi_SetCardActions(2, FALSE);") != NULL
       && strstr(player, "TcgBattleUi_SetCardActions(2, FALSE);\n            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_PLAY, TRUE);\n            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_ATTACH, canAttach);") != NULL
       && strstr(player, "// Bench Play always moves the pointer into the move list. The\n                // first row is the Ability when present; confirming an attack\n                // there is what shows the \"can't be used from the Bench\" notice.\n                PlaySE(SE_SELECT);\n                sTcgBenchMoveSlot = slot;\n                TcgBattleUi_SetCardMoveMode(TRUE);\n                return;") != NULL
       && strstr(player, "static bool8 TcgPlayer_ActiveAttackAllowed(void)\n{\n    // TCG Pocket rule: only the player going first cannot attack on turn 1.\n    // A usable Active Power still keeps the Play action available.\n    return !(gBattleTurnCounter == 0\n          && gTcgBattleState.firstTurnFirstPlayer\n          && !TcgPlayer_PowerUsableAtSlot(0));\n}") != NULL
       && strstr(player, "TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_PLAY, TcgPlayer_ActiveAttackAllowed());") != NULL
       && strstr(player, "if (!TcgPlayer_ActiveAttackAllowed())\n            {\n                PlaySE(SE_FAILURE);\n                // Keep the card viewer open and show the notice in the bottom") != NULL
       && strstr(player, "TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_RETREAT, TRUE);") != NULL
       && strstr(player, "TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_ATTACH, TcgPlayer_CanAttachEnergyNow());\n            TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_RETREAT, TRUE);\n            TcgBattleUi_SetCardMoveMode(TRUE);") != NULL
       && strstr(ui, "// count is the exact number of visible action buttons: 3 for the player's\n    // Active (Play/Attach/Retreat), 2 for Bench (Play/Attach), 1 for the\n    // inspect-only rival View action and 0 for none. allowRetreat is kept for\n    // API compatibility.\n    u8 newCount = (count > TCG_CARD_ACTION_COUNT) ? TCG_CARD_ACTION_COUNT : count;\n    u8 newMask = (1u << newCount) - 1;") != NULL
       && strstr(ui, "if (action == TCG_CARD_ACTION_PLAY)\n    {\n        *out = (sTcgUi.cardSide == B_SIDE_PLAYER) ? sText_ActionPlay : sText_ActionView;\n        return 1;\n    }") != NULL
       && strstr(ui, "if (action == TCG_CARD_ACTION_ATTACH) { *out = sText_ActionAttach; return 1; }") != NULL
       && strstr(ui, "if (action == TCG_CARD_ACTION_RETREAT) { *out = sText_ActionRetreat; return 1; }") != NULL
       && strstr(ui, "static const u8 sText_ActionView[] = _(\"View\");") != NULL,
          "TCG card actions map Active to Play/Attach/Retreat, Bench to Play/Attach with Play always enabled and rival cards to a single View action");

    Check(strstr(player, "TcgBattleUi_SetCardActions(2, FALSE);") != NULL
       && strstr(player, "TcgBattleUi_SetCardActionEnabled(TCG_CARD_ACTION_ATTACH, canAttach);") != NULL
       && strstr(ui, "sTcgUi.cardActionEnabledMask = newMask;") != NULL,
          "player Bench cards expose two action slots so Attach Energy is available on Bench Pokemon");

    Check(strstr(ui, "sTcgUi.cardActionCount = 0;") != NULL
       && strstr(player, "// Rival cards cannot be played, attached or retreated; expose a single\n        // View action that opens their attack list as read-only.\n        TcgBattleUi_SetCardActions(1, FALSE);") != NULL
       && strstr(player, "if (side == B_SIDE_OPPONENT)\n    {\n        // Rival cards only expose View: entering their attack rows is a\n        // read-only inspection, so confirming a move never executes it and\n        // instead explains that the opposing side's moves cannot be used.\n        if (TcgBattleUi_GetCardFocusKind() == 1)\n        {\n            PlaySE(SE_FAILURE);\n            TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_FOE_MOVES);\n            return;\n        }\n        if (TcgBattleUi_GetCardMoveCount() == 0)\n            return;\n        PlaySE(SE_SELECT);\n        TcgBattleUi_SetCardMoveMode(TRUE);\n        return;\n    }") != NULL
       && strstr(player, "if (TcgBattleUi_GetCardActionCount() == 0)\n    {\n        PlaySE(SE_SELECT);\n        TcgBattleUi_CloseCardAnimated();\n        TcgFlow_ReturnToMainMenu(battler);\n        return;\n    }") != NULL,
          "rival cards show only a View action that opens a read-only move list whose moves show an opposing-side notice and do nothing");

    Check(strstr(ui, "void TcgBattleUi_UpdateBlend(void)") != NULL
       && strstr(ui, "BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_DARKEN") != NULL
       && strstr(ui, "SetGpuReg(REG_OFFSET_BLDY, sTcgUi.backdropFade);") != NULL
       && strstr(ui, "#define TCG_UI_BACKDROP_DARK_MAX 6\n#define TCG_UI_BACKDROP_FADE_START 2") != NULL
       && strstr(ui, "if (sTcgUi.backdropActive && sTcgUi.backdropFade < TCG_UI_BACKDROP_DARK_MAX)\n        sTcgUi.backdropFade++;") != NULL
       && strstr(ui, "void TcgBattleUi_ConfigureMessageWindow(const u8 *text)") != NULL
       && strstr(ui, "void TcgBattleUi_ClearMessageWindow(void)") != NULL
       && strstr(ui, "win->window.width = width;") != NULL
       && strstr(ui, "bool32 TcgBattleUi_GetMessageBoxRect(s16 *left, s16 *top, s16 *right, s16 *bottom)") != NULL
       && strstr(ui, "TcgUi_MessageWidthTiles") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_MSG].tilemapLeft = 1;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_MSG].tilemapTop = 7;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_MSG].width = 23;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_MSG].height = 4;") != NULL
       && strstr(battleMessage, "printerTemplate.color.background = 0;\n        printerTemplate.color.accent = 0;\n        // TCG battle messages use the compact small font everywhere") != NULL
       && strstr(battleMessage, "printerTemplate.fontId = FONT_SMALL_NARROW;") != NULL
       && strstr(ui, "width = TcgUi_MessageWidthTiles(text,\n        FONT_SMALL_NARROW,\n        sTcgUi.msgUnderlayBottom ? 29 : 23,\n        &textWidth, &lines, &hasPrompt);") != NULL
       && strstr(tcgMessage, "if (bottomCardMsg && c == CHAR_NEWLINE)\n                c = CHAR_SPACE;") != NULL
       && strstr(player, "HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);\n            task = CreateTask(Task_TcgPlayerAttachEnergyThenFight, 1);") != NULL
       && strstr(ui, "win->window.height = sTcgUi.msgUnderlayBottom ? 2 : 4;") != NULL
       && strstr(ui, "#define TCG_UI_MSG_INK_TOP 5\n#define TCG_UI_MSG_UNDERLAY_PAD 2") != NULL
       && strstr(ui, "tileTop = sTcgUi.msgUnderlayBottom ? 18 : 7;") != NULL
       && strstr(ui, "rectLeft = 0;") != NULL
       && strstr(ui, "rectRight = tileLeft * 8 + textWidth + (hasPrompt ? 8 : 0) + TCG_UI_MSG_UNDERLAY_PAD;") != NULL
       && strstr(ui, "tileLeft = sTcgUi.msgUnderlayBottom ? 0 : 1;") != NULL
       && strstr(ui, "if (sTcgUi.msgUnderlayBottom)\n        width = 30;") != NULL
       && strstr(ui, "s16 textX = (DISPLAY_WIDTH - textWidthTotal) / 2;") != NULL
       && strstr(ui, "sTcgUi.msgTextX = textX;") != NULL
       && strstr(ui, "u8 TcgBattleUi_GetMessageTextX(void)\n{\n    return sTcgUi.msgTextX;\n}") != NULL
       && strstr(battleMessage, "TcgBattleUi_MessageUnderlayNeedsBottomClip())\n        printerTemplate.x = TcgBattleUi_GetMessageTextX();") != NULL
       && strstr(uiHeader, "s16 TcgBattleUi_GetCardSlideVOFS(void);") != NULL
       && strstr(ui, "config.from = Q_24_8(-160);\n        config.to = Q_24_8(0);\n        config.durationFrames = 60;\n        config.easingFunc = ComfyAnimEasing_EaseInOutQuad;") != NULL
       && strstr(ui, "sTcgUi.cardSlideAnim = CreateComfyAnim_Easing(&config);") != NULL
       && strstr(ui, "static void TcgUi_TickCardSlide(void)") != NULL
       && strstr(ui, "sTcgUi.cardSlideVOFS = ReadComfyAnimValueSmooth(&gComfyAnims[sTcgUi.cardSlideAnim]);") != NULL
       && strstr(ui, "s16 TcgBattleUi_GetCardSlideVOFS(void)") != NULL
       && strstr(ui, "return TcgCardRaise_ResolveVOFS(&sTcgUi.cardRaise, sTcgUi.cardSlideVOFS);") != NULL
       && strstr(ui, "gSprites[sTcgUi.artSprite].y = TcgUi_CardArtY() - sTcgUi.cardSlideVOFS - TcgUi_CardRaisePx();") != NULL
       && strstr(ui, "return 120 + (sTcgUi.artFrontPic ? 0 : TCG_ITEM_ICON_OFFSET_X);") != NULL
       && strstr(ui, "return 56 + (sTcgUi.artFrontPic ? 0 : TCG_ITEM_ICON_OFFSET_Y);") != NULL
       && strstr(ui, "if (sTcgUi.cardOpen)\n        sprite->y -= sTcgUi.cardSlideVOFS;") == NULL
       && strstr(ui, "sprite->y = y - ((sTcgUi.cardOpen) ? sTcgUi.cardSlideVOFS : 0);") == NULL
       && strstr(ui, "if (side != B_SIDE_PLAYER)\n        TcgUi_UpdateCardFinger(TRUE);") != NULL
       && strstr(ui, "TcgBattleUi_ConfigureMessageWindow(const u8 *text)") != NULL
       && strstr(ui, "// The message window shares BG0 with the card viewer; never let a notice\n    // print while the card is still sliding in/out.\n    if (sTcgUi.cardClosing)\n        TcgUi_FinishCardCloseAnimation();\n    else\n        TcgUi_FinishCardSlide();") != NULL
       && strstr(uiHeader, "void TcgBattleUi_CloseCardAnimated(void);") != NULL
       && strstr(uiHeader, "bool32 TcgBattleUi_IsCardClosing(void);") != NULL
       && strstr(ui, "void TcgBattleUi_CloseCardAnimated(void)") != NULL
       && strstr(ui, "sTcgUi.cardClosing = TRUE;") != NULL
       && strstr(ui, "config.from = Q_24_8(from);\n        config.to = Q_24_8(-160);\n        config.durationFrames = 60;\n        config.easingFunc = ComfyAnimEasing_EaseInOutQuad;") != NULL
       && strstr(ui, "static void TcgUi_FinishCardCloseAnimation(void)") != NULL
       && strstr(ui, "if (sTcgUi.cardClosing)\n            TcgUi_FinishCardCloseAnimation();\n        else\n            TcgUi_FinishCardSlide();") != NULL
       && strstr(player, "TcgBattleUi_CloseCardAnimated();\n        TcgFlow_ReturnToMainMenu(battler);") != NULL
       && strstr(player, "if (TcgBattleUi_IsCardClosing())\n            return;") != NULL
       && strstr(ui, "rectTop = tileTop * 8 + TCG_UI_MSG_INK_TOP - TCG_UI_MSG_UNDERLAY_PAD;") != NULL
       && strstr(ui, "rectBottom = tileTop * 8 + TCG_UI_MSG_INK_TOP + lines * 8 + TCG_UI_MSG_UNDERLAY_PAD;") != NULL
       && strstr(ui, "*bottom = sTcgUi.msgRectBottom;") != NULL
       && strstr(player, "TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_TURN1_NO_ATTACK);\n                return;") != NULL
       && strstr(tcgMessage, "TcgBattleUi_ConfigureMessageWindow(printedText);") != NULL
       && strstr(tcgMessage, "TcgBattleUi_ClearMessageWindow();") != NULL
       && strstr(battleMain, "SetGpuReg(REG_OFFSET_BG0HOFS, tcgBattleUi ? 0 : gBattle_BG0_X);") != NULL
       && strstr(battleMain, "SetGpuReg(REG_OFFSET_BG0VOFS, tcgBattleUi ? (u16)TcgBattleUi_GetCardSlideVOFS() : gBattle_BG0_Y);") != NULL,
          "TCG message overlay uses a BG3 brightness-darkened backdrop, transparent BG0 glyph background, dynamic width and clears cleanly");

    Check(strstr(ui, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && (sTcgUi.cardOpen || sTcgUi.cardClosing))\n        TcgCardView_LoadPalettesForInfo(TcgUi_CardInfo());") != NULL
       && strstr(ui, "if (TcgUi_IsTargetFocusable(TCG_UI_TARGET_FIELD, sTcgUi.cardSide, sTcgUi.cardSlot))\n    {\n        sTcgUi.focusKind = TCG_UI_TARGET_FIELD;\n        sTcgUi.focusSide = sTcgUi.cardSide;\n        sTcgUi.focusSlot = sTcgUi.cardSlot;\n        sTcgUi.restoreCardFocusPending = TRUE;\n    }") != NULL
       && strstr(ui, "if (sTcgUi.restoreCardFocusPending)\n    {\n        sTcgUi.restoreCardFocusPending = FALSE;\n        if (!TcgUi_IsTargetFocusable(sTcgUi.focusKind, sTcgUi.focusSide, sTcgUi.focusSlot))\n            TcgUi_SetDefaultFocus();") != NULL,
          "the closing card keeps its viewer palettes until fully hidden and B returns the finger to the field Pokemon whose card was inspected");

    Check(strstr(battleBg, "#define TCG_BG_DARK_PAL_BANK 11") != NULL
       && strstr(battleBg, "TcgBattleBg_DarkenColor") != NULL
       && strstr(battleBg, "TcgBattleBg_NormalizeCell") != NULL
       && strstr(battleBg, "LoadPalette(darkPal, BG_PLTT_ID(TCG_BG_DARK_PAL_BANK), 2 * PLTT_SIZE_4BPP);") != NULL
       && strstr(battleBg, "base[(31 - row) * 32 + col] = base[row * 32 + col] ^ 0x0800;") != NULL
       && strstr(battleBg, "base[(14 + row) * 32 + col] = base[(13 - row) * 32 + col] ^ 0x0800;") != NULL
       && strstr(battleBg, "TCG_BG_BOTTOM_BAND_FIRST_ROW 14") != NULL
       && strstr(battleBg, "TCG_BG_BOTTOM_BAND_LAST_ROW 18") != NULL
        && strstr(battleBg, "void TcgBattleBg_ApplyLayout(void)\n{\n    const void *tileset, *tilemap, *palette;") != NULL
       && strstr(battleBg, "if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))\n        return;\n    sTcgAnimBackdropActive = FALSE;") != NULL,
          "TCG background keeps the original 18 px vertical alignment with restored top/bottom band layout");

    Check(strstr(battleBg, "// TCG does not use the classic full-screen battle textbox on BG0.") != NULL
       && strstr(battleBg, "FillBgTilemapBufferRect(0, 0, 0, 0, 32, 32, 0);") != NULL
       && strstr(battleGfxSfx, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        return;\n\n    for (i = 0; i < 9; i++)") != NULL,
          "TCG clears BG0 instead of loading the vanilla battle textbox and skips legacy FillAroundBattleWindows");

    Check(strstr(ui, "static const u8 sTcgUiSlotBottomGfx[] = INCBIN_U8(\"graphics/battle_interface/tcg/tcg_slot_bottom.4bpp\");") != NULL
       && strstr(ui, "static const struct SpriteTemplate sTcgUiSlotBottomTemplate") != NULL
       && strstr(ui, "[2] = RGB(4, 7, 0),") != NULL
       && strstr(ui, "[4] = RGB(28, 28, 28),") != NULL
       && strstr(ui, "[5] = RGB(28, 27, 31),") != NULL
       && strstr(ui, ".shape = SPRITE_SHAPE(32x32),\n    .size = SPRITE_SIZE(32x32),") != NULL
       && strstr(ui, "static const s16 sBottom[3] = {64, 133, 202};") != NULL
       && strstr(ui, "static const s16 sTop[3] = {36, 105, 174};") != NULL
       && strstr(ui, "#define TCG_UI_HAND_X            17") != NULL
       && strstr(ui, "#define TCG_UI_END_TURN_X        224") != NULL,
          "TCG bench slots use the mockup white/lavender cards, 32x32 buttons and measured slot centers");

    Check(strstr(ui, "TcgUi_LoadSheet(TAG_TCG_UI_FINGER, sTcgUiFingerGfx, sizeof(sTcgUiFingerGfx))") != NULL
       && strstr(tcgBenchUi, "layout->iconX = centerX - 17;") != NULL
       && strstr(tcgBenchUi, "layout->iconY = centerY - 4;") != NULL
       && strstr(tcgBenchUi, "layout->hpX = centerX + 16;") != NULL
       && strstr(tcgBenchUi, "layout->hpY = centerY - 6;") != NULL
       && strstr(tcgBenchUi, "layout->hpY = centerY - 3;") == NULL
       && strstr(textSrc, "static const u8 sTcgCompactDownArrowTiles[32] =") != NULL
       && strstr(textSrc, "if (IsTcgCompactMessagePrinter(textPrinter))") != NULL
       && strstr(textSrc, "u16 arrowY = textPrinter->printerTemplate.currentY + 4\n                    + sDownArrowYCoords[textPrinter->downArrowYPosIdx & 3];") != NULL
       && strstr(textSrc, "textPrinter->printerTemplate.currentY + 4,\n                    8,\n                    8);") != NULL
       && strstr(battleInterface, "*ptr++ = CHAR_SLASH;\n                    ConvertIntToDecimalStringN(ptr, GetMonData(mon, MON_DATA_MAX_HP), STR_CONV_MODE_LEFT_ALIGN, 3);") != NULL
       && strstr(battleInterface, "gSprites[spriteId].x = TcgBattleUi_GetBenchSlotCenterX(B_SIDE_OPPONENT, i + 1) - 13;") != NULL
       && strstr(battleInterface, "gSprites[spriteId].y = TcgBattleUi_GetBenchSlotCenterY(B_SIDE_OPPONENT) + 4\n                             + TcgBench_GetEntranceOffset(B_SIDE_OPPONENT);") != NULL,
          "TCG finger cursor sheet is loaded, bench labels show hp/maxHp inside the card HP area and wild item art is centered in the icon panel");

    Check(strstr(ui, "static u32 TcgUi_CardDimMask(void)") != NULL
       && strstr(ui, "static void TcgUi_TickCardDim(void)\n{\n    if (!sTcgUi.cardDimActive)\n        return;\n    if (++sTcgUi.cardDimTimer <= 4)\n        return;\n    sTcgUi.cardDimTimer = 0;\n    BlendPalettes(TcgUi_CardDimMask(), sTcgUi.cardDim, RGB_BLACK);\n    sTcgUi.cardDimApplied = sTcgUi.cardDim;") != NULL
       && strstr(ui, "void TcgBattleUi_ReapplyCardDimToPalette(u32 paletteOffset, u32 size)\n{\n    u32 firstPal, endPal, mask, i;") != NULL
       && strstr(ui, "if (mask & (1u << i))\n            BlendPalette(i * 16, 16, sTcgUi.cardDimApplied, RGB_BLACK);") != NULL
       && strstr(uiHeader, "void TcgBattleUi_ReapplyCardDimToPalette(u32 paletteOffset, u32 size);") != NULL
       && strstr(battleGfxSfx, "TcgBattleUi_ReapplyCardDimToPalette(paletteOffset, PLTT_SIZE_4BPP);") != NULL
       && strstr(battleGfxSfx, "LoadPalette(gGhostPalette, palOffset, PLTT_SIZE_4BPP);\n    TcgBattleUi_ReapplyCardDimToPalette(palOffset, PLTT_SIZE_4BPP);") != NULL
       && strstr(tcgMessage, "TcgBattleUi_RestoreCardViewerPalettes();\n        // Restoring the battle textbox/window/cursor palettes while the card\n        // viewer is open must not lift that board dim for a frame.\n        TcgBattleUi_ReapplyCardDimToPalette(0, PLTT_SIZE);") != NULL
       && strstr(ui, "TcgUi_SetCardDimTarget(8);") != NULL
       && strstr(ui, "sTcgUi.cardDim = 0;\n    TcgUi_SetCardDimTarget(0);\n    CpuCopy16(gPlttBufferUnfaded, gPlttBufferFaded, PLTT_SIZE);") != NULL
       && strstr(player, "TcgBattleUi_CloseCard();\n    AttachTurnEnergyToSlot(B_SIDE_PLAYER, slot);\n    TcgEnergy_PlayAttachAnimation(B_SIDE_PLAYER, slot,") != NULL
       && strstr(ui, "static void TcgUi_FillRoundedWindow(u32 winId, u8 color") != NULL
       && strstr(cardView, "sTcgCardBodyColors[NUM_ENERGY_TYPES]") != NULL
       && strstr(cardView, "void TcgCardView_DrawCostWindow") != NULL
       && strstr(cardView, "void TcgCardView_DrawSmallCostWindow") != NULL
       && strstr(ui, "TcgUi_ScaleArtSprite") == NULL
       && strstr(ui, "gSprites[sTcgUi.artSprite].x = TcgUi_CardArtX();") != NULL
       && strstr(ui, "static void TcgUi_DrawCardArtWindow(u32 panel)") != NULL
       && strstr(ui, "TcgCardIcon_CreateCardArtSprite(info->cardId,\n                TcgUi_CardArtX(), TcgUi_CardArtY(), 0)") != NULL
       && strstr(tcgCardIcons, "u8 TcgCardIcon_CreateCardArtSprite(u16 cardId, s16 x, s16 y, u8 priority)") != NULL
       && strstr(tcgCardIcons, "picBuffer = Alloc(0x1000);") != NULL
       && strstr(tcgCardIcons, "// Card view shows a single large icon, so use the item's exact palette") != NULL
       && strstr(tcgCardIcons, "pal.data = itemPal;\n            pal.tag = TAG_TCG_CARD_ART_PAL;") != NULL
       && strstr(tcgCardIcons, "if (tag == TAG_TCG_CARD_ART_PAL)\n            FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);") != NULL
       && strstr(ui, "TcgCardView_DrawCostWindow") != NULL
       && strstr(ui, "TcgCardView_DrawHeaderInfo(panel, info, sTcgCardTextColors);") != NULL
       && strstr(ui, "TcgCardView_DrawTrainerDescription(panel, info, sTcgCardTextColors);") != NULL
       && strstr(ui, "TcgCardView_DrawBottomInfo(panel, info, info != NULL ? info->cardId : 0, sTcgCardTextColors);") != NULL
       && strstr(cardView, "TcgCardView_DrawHeaderInfo(u32 winId, const struct TcgCardInfo *info, const u8 *colors)") != NULL
       && strstr(cardView, "static const u8 sTextCardTrainer[] = _(\"TRAINER\");") != NULL
       && strstr(cardView, "static const u8 sTextCardSupporter[] = _(\"SUPPORTER\");") != NULL
       && strstr(cardView, "static const u8 sTextCardItem[] = _(\"ITEM\");") != NULL
       && strstr(cardView, "void TcgCardView_DrawTrainerDescription(u32 winId, const struct TcgCardInfo *info, const u8 *colors)") != NULL
       && strstr(cardView, "TcgCard_GetDescriptionText(info, desc, sizeof(desc), FONT_SMALL_NARROW, 100)") != NULL
       && strstr(cardView, "// The wider retreat window owns the card code too so it can sit right") != NULL
       && strstr(cardView, "TcgFormatCardCode(cardId, code);") != NULL
       && strstr(ui, "s16 textY = TcgCardView_GetRowTextY(rowCount, i);") != NULL
       && strstr(cardView, "AddTextPrinterParameterized4(winId, FONT_SMALL_NARROW, 15, 0, 0, 0,\n            sTcgCardCostTextColors, TEXT_SKIP_DRAW, sTextWeakPlus20);") != NULL
       && strstr(ui, "TcgCardView_DrawRetreatWindow(TCG_WIN_CARD_RETREAT,\n            TcgCardView_GetRetreatCost(info), info->cardId);") != NULL
       && strstr(party, "TcgCardView_DrawRetreatWindow(TCG_NEW_HAND_WIN_RETREAT,\n            TcgCardView_GetRetreatCost(info), cardId);") != NULL
       && strstr(cardView, "void TcgCardView_DrawRetreatWindow(u32 winId, u8 retreat, u16 cardId)") != NULL
       && strstr(cardView, "s16 codeRight = (retreat >= 2) ? 24 : 32;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_LEVEL_UP_BOX].tilemapLeft = 8;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_LEVEL_UP_BOX].width = 14;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_LEVEL_UP_BOX].height = 17;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_VS_MULTI_PLAYER_1].tilemapLeft = 23;") != NULL
       && strstr(ui, "for (i = 0; i < 3; i++)\n    {\n        TcgUi_HideCardWindow(TCG_WIN_CARD_COST_1 + i);\n        TcgUi_HideCardWindow(TCG_WIN_CARD_ACTION_1 + i);\n    }") != NULL,
          "TCG card viewer draws the blue card mockup with cost icons, scaled art, right-side action buttons and dims the board while open");

    Check(strstr(ui, "static void TcgUi_UpdateCardFinger(bool8 snap)") != NULL
       && strstr(ui, "        x = 153;\n        y = 80 + 16 * slot - raise;") != NULL
       && strstr(ui, "if (moves <= 1)\n            slot = 1;\n        else\n            slot = sTcgUi.cardMove;") != NULL
       && strstr(ui, "static void TcgUi_SetCardCostRows(u8 rowCount)\n{\n    // Two-move cards are raised half a row (8 px): slots 0..1 with the window\n    // top shifted from 10/12 to 11/13, between the three-row layout and the\n    // single-move middle row.\n    u8 offset = (rowCount == 2) ? 1 : 0;\n    u8 raise = TcgUi_CardRaiseTiles();\n\n    gWindows[TCG_WIN_CARD_COST_1].window.tilemapTop = 10 + offset - raise;") != NULL
       && strstr(cardView, "s16 TcgCardView_GetRowTextY(u8 rowCount, u8 rowIndex)") != NULL
       && strstr(cardView, "    if (rowCount == 2)\n        y += 8;") != NULL
       && strstr(cardView, "u8 TcgCardView_GetRowSlot(u8 rowCount, u8 rowIndex)") != NULL
       && strstr(cardView, "bool8 TcgCardView_HasWeakness(const struct TcgCardInfo *info)") != NULL
       && strstr(cardView, "u8 TcgCardView_GetRetreatCost(const struct TcgCardInfo *info)") != NULL
       && strstr(party, "TcgCardView_GetRowTextY(rowCount, i)") != NULL
       && strstr(party, "TcgCardView_HasWeakness(info)") != NULL
       && strstr(party, "TcgCardView_GetRetreatCost(info)") != NULL
       && strstr(ui, "TcgCardView_HasWeakness(info)") != NULL
       && strstr(ui, "TcgCardView_GetRetreatCost(info)") != NULL
       && strstr(ui, "if (moves == 2)\n            y += 8;") != NULL
       && strstr(ui, "else if (rowCount >= 2 && i < rowCount)\n            rowIndex = i;") != NULL
       && strstr(ui, "static void TcgUi_InitFingerComfyAnims(u8 spriteId)") != NULL
       && strstr(ui, "sprite->data[0] = CreateComfyAnim_Spring(&cfg);\n\n    InitComfyAnimConfig_Spring(&cfg);") != NULL
       && strstr(ui, "sprite->x = ReadComfyAnimValueSmooth(&gComfyAnims[sprite->data[0]]);\n    if (sprite->data[1] < NUM_COMFY_ANIMS)\n        sprite->y = ReadComfyAnimValueSmooth(&gComfyAnims[sprite->data[1]]);") != NULL
       && strstr(battleMain, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n     && !TcgBattleUi_IsClassicCaptureEpilogue()\n     && gMain.callback2 == BattleMainCB2)\n    {\n        TcgBattleUi_TickMessageWindow();\n        TcgBench_TickEntranceAnimation();\n        AdvanceComfyAnimations();\n    }") != NULL,
          "TCG move-selection finger points at the attack row just left of the damage number and glides on per-frame ComfyAnim springs like the reference cursor");

    Check(strstr(ui, "static bool8 TcgUi_ActiveSpriteTarget(u8 side, s16 *x, s16 *y)") != NULL
       && strstr(ui, "    if (side == B_SIDE_PLAYER)\n    {\n        *x = 72;\n        *y = 74;\n    }\n    else\n    {\n        *x = 176;\n        *y = 38;\n    }\n    return TRUE;") != NULL
       && strstr(ui, "*y = TcgUi_SideIsPlayer(side)\n            ? TCG_UI_BOTTOM_SLOT_Y - 16\n            : TCG_UI_TOP_SLOT_Y + 5;") != NULL
       && strstr(ui, "*y = TCG_UI_TOP_SLOT_Y + 5;") != NULL
       && strstr(ui, "static void TcgUi_FieldSlotPosition(u8 side, u8 slot, s16 *x, s16 *y)") != NULL
       && strstr(ui, "TcgUi_FieldSlotPosition(side, slot, x, y);") != NULL
       && strstr(ui, "static bool8 TcgUi_TryMoveFocus(u8 kind, u8 side, u8 slot)") != NULL
       && strstr(ui, "u8 oppBench = Tcg_IsWildBattle() ? 2 : 3;") != NULL
       && strstr(ui, "if (direction == DPAD_UP)\n            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, oppBench);") != NULL
       && strstr(ui, "if (Tcg_IsWildBattle())\n        {\n            // Wild shortcut cards: BAG (slot 1) drops to the player's Active,\n            // RUN (slot 2) drops to the wild Pokémon's Active slot.\n            if (slot == 2)\n                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 0);\n            else\n                TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 0);\n        }\n        else if (slot == oppBench)\n            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 0);\n        else\n            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_PLAYER, 0);") != NULL
       && strstr(ui, "else if (direction == DPAD_LEFT)\n            TcgUi_TryMoveFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, oppBench);") != NULL
       && strstr(ui, "// The last player bench slot does not wrap to END TURN.") != NULL
       && strstr(ui, "// The first rival slot does not wrap to HAND.") != NULL
       && strstr(ui, "bool32 TcgBattleUi_MoveFocusToEndTurn(void)") != NULL
       && strstr(uiHeader, "bool32 TcgBattleUi_MoveFocusToEndTurn(void);") != NULL
       && strstr(player, "if (JOY_NEW(START_BUTTON))\n        {\n            if (TcgBattleUi_MoveFocusToEndTurn())\n                PlaySE(SE_SELECT);\n            return;\n        }") != NULL
       && strstr(ui, "sprite->vFlip = (y <= TCG_UI_TOP_SLOT_Y + 5) ? TRUE : FALSE;") != NULL,
          "TCG board cursor uses fixed active anchors (same height for opening trainer and active sprites), reference bench anchors and flips vertically on the top strip");

    Check(strstr(ui, "slots are focusable too so the finger can visit them; confirming an") != NULL
       && strstr(ui, "return TRUE;\n    }\n    if (slot == 0)\n        return TcgUi_SlotHasPokemon(side, 0);\n    if (Tcg_IsWildBattle())\n        return slot <= 2;\n    return gTcgBattleState.opponentActiveRevealed;") != NULL
       && strstr(player, "// Empty/knocked-out bench slots stay focusable for the finger\n                // cursor, but confirming them only plays the error beep.") != NULL
       && strstr(player, "GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE\n                 || GetMonData(mon, MON_DATA_HP) == 0)\n                {\n                    PlaySE(SE_FAILURE);\n                    return;\n                }") != NULL,
          "TCG empty bench slots stay selectable by the finger cursor and confirming them only plays the failure beep");

    Check(strstr(player, "TcgBenchUi_HideSelection();\n    TcgBenchUi_HideActionCursor();\n\n    if (slot == 0)\n    {\n        u8 battler = (side == B_SIDE_PLAYER) ? B_BATTLER_0 : B_BATTLER_1;") != NULL
       && strstr(player, "// Selection indicator is the finger cursor only; never blink the Active\n    // sprite or bench icons.\n    gTcgBattleState.fieldTargetBlinkState = 0;\n    sTcgFieldBlinkTimer = 0;\n    TcgBattleUi_Refresh();") != NULL
       && strstr(ui, "else if (sTcgUi.selectionCursorActive)\n        {\n            s16 x, y;\n\n            TcgUi_FieldSlotPosition(sTcgUi.selectionCursorSide,\n                sTcgUi.selectionCursorSlot, &x, &y);") != NULL
       && strstr(ui, "&& !sTcgUi.yesNoActive && !sTcgUi.selectionCursorActive;") != NULL
       && strstr(player, "TcgMessage_Reset();\n        gTcgBattleState.pendingFieldCard = 0;\n        gTcgBattleState.pendingHandCardIndex = 0xFF;\n        gTcgBattleState.pendingFieldAction = TCG_FIELD_ACTION_NONE;\n        TcgBattleUi_HideSelectionCursor();\n        sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;\n        sTcgFieldSelectCard = 0;\n        sPlayerInitialFieldSelectionActive = FALSE;\n        TcgFlow_ReturnToMainMenu(battler);") != NULL
       && strstr(player, "TcgAnim_RestoreBattleVisuals();\n            TcgMessage_Reset();\n            TcgPlayerFlow_EndWatch();") != NULL,
          "TCG field selection uses the finger cursor (including the opening trainer backsprite) instead of blinking sprites or bench icons");

    Check(strstr(player, "static bool8 TcgFieldSelection_OwnBenchSlotAllowed(u8 action, u8 slot, u16 powerId)") != NULL
       && strstr(player, "if (JOY_NEW(DPAD_UP))\n        {\n            if (slot > 0\n             && TcgFieldSelection_OwnActiveAllowed(sTcgFieldSelectAction, powerId))\n                newSlot = 0;\n        }\n        else if (JOY_NEW(DPAD_DOWN))\n        {\n            if (slot == 0)\n            {\n                u8 benchSlot = TcgFieldSelection_FindOwnBenchFromActive(\n                    sTcgFieldSelectAction, powerId);") != NULL
       && strstr(player, "if (side == B_SIDE_OPPONENT)\n        {\n            if (slot == 0)\n            {\n                if (JOY_NEW(DPAD_UP))\n                    newSlot = 3;\n            }\n            else if (JOY_NEW(DPAD_DOWN))\n            {\n                newSlot = 0;\n            }\n            else if (JOY_NEW(DPAD_RIGHT) && slot < 3)\n            {\n                newSlot = slot + 1;\n            }\n            else if (JOY_NEW(DPAD_LEFT) && slot > 1)\n            {\n                newSlot = slot - 1;\n            }\n        }") != NULL
       && strstr(player, "if (slot == 0)\n            {\n                if (JOY_NEW(DPAD_DOWN))\n                    newSlot = 1;\n            }\n            else if (JOY_NEW(DPAD_UP))\n            {\n                newSlot = 0;\n            }") != NULL,
          "TCG field selection moves Active<->Bench with Up/Down (own Down-to-Bench, rival Up-to-Bench), keeps Left/Right on Bench slots only and ignores Active Left/Right");

    Check(strstr(player, "if (TcgBattleUi_IsCardOpen() && TcgBattleUi_GetCardFocusKind() == 0)") != NULL
       && strstr(player, "// B closes the Move Info description first; otherwise it returns\n            // the pointer from the attack list to the right-side action menu\n            // (only B there cancels/closes the card).") != NULL
       && strstr(player, "if (TcgBattleUi_IsCardMoveInfoOpen())\n                TcgBattleUi_CloseCardMoveInfo();\n            else\n                TcgBattleUi_SetCardMoveMode(FALSE);\n            return;\n        }\n        if (!JOY_NEW(A_BUTTON))") != NULL
       && strstr(ui, "TcgUi_SetDefaultFocus();\n        // Glide to the board focus instead of snapping") != NULL
       && strstr(ui, "else if (direction == DPAD_LEFT && moves > 0)\n        {\n            sTcgUi.cardFocusKind = 1;\n            sTcgUi.cardMove = 0;\n            sTcgUi.cardMoveMode = TRUE;\n        }") != NULL
       && strstr(ui, "if (sTcgUi.cardFocusKind == 1 && sTcgUi.cardMove == i)\n            colors = sTcgCardTextSelected;") != NULL
       && strstr(ui, "else if (direction == DPAD_RIGHT)\n        {\n            sTcgUi.cardFocusKind = 0;\n            sTcgUi.cardMoveMode = FALSE;") != NULL
       && strstr(ui, "if (direction == DPAD_RIGHT && sTcgUi.cardAction == TCG_CARD_ACTION_PLAY") == NULL,
          "B on the attack list returns the pointer to the right-side action menu while B there closes the card, and Left/A Play/View highlight the focused move in yellow on active, rival and Bench cards");

    Check(strstr(ui, "static void TcgUi_SetMessageWindowBottom(bool8 bottom)") != NULL
       && strstr(ui, "win->window.tilemapTop = bottom ? 18 : 7;") != NULL
       && strstr(ui, "win->window.height = bottom ? 2 : 4;") != NULL
       && strstr(ui, "TcgUi_SetMessageWindowBottom(TRUE);") != NULL
       && strstr(ui, "TcgUi_SetMessageWindowBottom(FALSE);") != NULL,
          "TCG messages shown while the card viewer is open move to the two-tile strip below the card (y=144..159) without cutting the card");

    Check(strstr(ui, "void TcgBattleUi_HoldMessageWindow(void)") != NULL
       && strstr(ui, "void TcgBattleUi_TickMessageWindow(void)") != NULL
       && strstr(ui, "sTcgUi.msgClearPending = TRUE;") != NULL
       && strstr(ui, "#define TCG_UI_MSG_CLEAR_GRACE_FRAMES 12") != NULL
       && strstr(tcgMessage, "TcgUi_EndInternal(TRUE);") != NULL
       && strstr(tcgMessage, "TcgBattleUi_HoldMessageWindow();") != NULL
       && strstr(battleMain, "TcgBattleUi_TickMessageWindow();\n        TcgBench_TickEntranceAnimation();\n        AdvanceComfyAnimations();") != NULL
       && strstr(battleMain, "gTcgBattleState.firstTurnAnnounced = TRUE;\n                if ((gBattleTypeFlags & BATTLE_TYPE_TRAINER) && PartyStatusSummary_IsActive())\n                    BtlController_HideAllPartyStatusSummaries();\n                else\n                    TcgBench_StartEntranceAnimation();\n                UpdateTcgBenchHealthboxes();") != NULL
       && strstr(battleControllers, "TCG also shows the vanilla party-ball tray during the intro") != NULL
       && strstr(battleControllers, "// TCG replaces the vanilla party-ball tray") == NULL
       && strstr(battleInterface, "#define TCG_BENCH_ENTRANCE_FRAMES   16") != NULL
       && strstr(battleInterface, "return (side == B_SIDE_OPPONENT) ? -dist : dist;") != NULL
       && strstr(ui, "+ TcgBench_GetEntranceOffset(side);") != NULL
       && strstr(battleMain, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !gTcgBattleState.introSlideDone)\n                break;") != NULL
       && strstr(battleIntro, "gTcgBattleState.introSlideDone = TRUE;") != NULL
       && strstr(battleInterface, "return gTcgBattleState.firstTurnAnnounced;") != NULL
       && strstr(ui, "TcgBattleUi_FlushPendingMessageClear();\n    TcgUi_EnsureSprites();") != NULL
       && strstr(ui, "TcgBattleUi_FlushPendingMessageClear();\n    TcgUi_CancelCardRaiseState();\n    TcgUi_ClearMoveInfoWindow();\n    sTcgUi.cardOpen = TRUE;") != NULL
       && strstr(ui, "TcgBattleUi_FlushPendingMessageClear();\n    sTcgUi.selectionCursorActive = TRUE;") != NULL
       && strstr(ui, "sTcgUi.msgClearPending = FALSE;\n    sTcgUi.msgClearDelay = 0;\n    win = &gWindows[B_WIN_MSG];") != NULL
       && strstr(player, "TcgBattleUi_CloseCard();\n            HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);\n            task = CreateTask(Task_TcgPlayerAttachEnergyThenFight, 1);") != NULL
       && strstr(ui, "if (!sTcgUi.msgClearPending)\n        TcgUi_SetMessageWindowBottom(FALSE);") != NULL,
          "TCG message resets hold the current textbox/backdrop until the next message replaces it, while interactive returns flush it immediately and the per-frame tick clears it if nothing replaces it");

    Check(strstr(battleMain, "SetGpuReg(REG_OFFSET_BG3VOFS, (u16)(gBattle_BG3_Y - TCG_BATTLE_UI_SHIFT_Y));") != NULL
       && strstr(battleMain, "if (TcgBattleUi_GetMessageBoxRect(&boxLeft, &boxTop, &boxRight, &boxBottom))") != NULL
       && strstr(battleMain, "u32 win0Layers = WININ_WIN0_BG_ALL | WININ_WIN0_CLR;\n\n            if (TcgBattleUi_MessageUnderlayNeedsBottomClip())\n                win0Layers |= WININ_WIN0_OBJ;") != NULL
       && strstr(battleMain, "SetGpuReg(REG_OFFSET_WININ,\n                win0Layers\n                | (WININ_WIN1_BG_ALL | WININ_WIN1_OBJ));") != NULL
       && strstr(ui, "BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_DARKEN") != NULL
       && strstr(ui, "void TcgBattleUi_DrawYesNoChoice(void)") != NULL
       && strstr(ui, "void TcgBattleUi_SetYesNoCursor(u8 cursorPosition)") != NULL
       && strstr(ui, "void TcgBattleUi_ClearYesNoWindow(void)") != NULL
       && strstr(battleScript, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && !(flags & WINDOW_BG1)") != NULL
       && strstr(battleScript, "TcgBattleUi_SetYesNoCursor(cursorPosition);") != NULL
       && strstr(battleMessage, "TcgBattleUi_DrawYesNoChoice();") != NULL
       && strstr(battleAnim, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgBattleBg_SetAnimBackdrop(TRUE);") != NULL
       && strstr(tcgVisual, "DrawMainBattleBackground();\n    TcgBattleBg_ApplyLayout();") != NULL
       && strstr(tcgVisual, "LoadBattleTextboxAndBackground();\n    TcgBattleBg_ApplyLayout();") != NULL
       && strstr(battleMain, "WINOUT_WIN01_BG0 | WINOUT_WIN01_BG3 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);\n            TcgBattleUi_UpdateBlend();\n        }") != NULL
       && strstr(battleMain, "gBattle_WIN0H == 0 && gBattle_WIN0V == 0\n     && gBattle_WIN1H == 0 && gBattle_WIN1V == 0") == NULL
       && strstr(battleAnim, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n    {\n        // Keep the TCG backdrop brightness effect instead") != NULL
       && strstr(battleAnim, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n    {\n        TcgBattleUi_UpdateBlend();\n        return;\n    }\n    SetGpuReg(REG_OFFSET_BLDCNT, 0);") != NULL
       && strstr(tcgVisual, "gBattle_WIN0H = 0;\n        gBattle_WIN0V = 0;\n        gBattle_WIN1H = 0;\n        gBattle_WIN1V = 0;") != NULL,
          "TCG shifts BG3 in VBlank, always keeps its arena/bench/message windows and BG3 darkening active during animations, and restores the expanded background after animations");

    Check(strstr(tcgMessage, "#include \"tcg_battle_ui.h\"") != NULL
       && strstr(tcgMessage, "TcgBattleUi_LoadCardPalette();\n        TcgBattleUi_UpdateBlend();") != NULL
       && strstr(tcgVisual, "TcgUi_RestoreBattlePalettes();\n    TcgBattleUi_UpdateBlend();") != NULL,
          "TCG palette and blend restore paths reapply the card palette, card viewer palettes and translucent overlay after messages and animations");

    Check(strstr(tcgVisual, "static void TcgAnim_RestoreBlendOwnership(void)") != NULL
       && strstr(tcgVisual, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgBattleUi_IsBattleBackdropActive())") != NULL
       && CountSubstring(tcgVisual, "TcgAnim_RestoreBlendOwnership();") == 3
       && strstr(battleAnimMons, "void DestroyAnimSpriteAndDisableBlend(struct Sprite *sprite)\n{\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL
       && strstr(battleAnimMons, "void DestroyAnimVisualTaskAndDisableBlend(u8 taskId)\n{\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)") != NULL,
          "TCG animation cleanup keeps the bench backdrop blend instead of clearing BLDCNT, avoiding a one-frame shadow loss at the end of generated Energy animations");

    {
        char *battleAnimThrow = ReadSourceFile("src/battle_anim_throw.c");
        char *battleUtil = ReadSourceFile("src/battle_util.c");
        char *pokedexPlus = ReadSourceFile("src/pokedex_plus_hgss.c");

        Check(strstr(uiHeader, "bool32 TcgBattleUi_IsClassicCaptureEpilogue(void);") != NULL
           && strstr(uiHeader, "void TcgBattleUi_BeginClassicCaptureEpilogue(void);") != NULL
           && strstr(ui, "bool32 TcgBattleUi_IsClassicCaptureEpilogue(void)\n{\n    return (gBattleTypeFlags & BATTLE_TYPE_TCG) && sTcgClassicCaptureEpilogue;\n}") != NULL
           && strstr(ui, "void TcgBattleUi_BeginClassicCaptureEpilogue(void)\n{\n    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))\n        return;\n\n    sTcgClassicCaptureEpilogue = TRUE;") != NULL
           && strstr(ui, "if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || sTcgClassicCaptureEpilogue)\n        return;") != NULL
           && strstr(battleMain, "bool32 tcgBattleUi = (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        && !TcgBattleUi_IsClassicCaptureEpilogue();") != NULL
           && strstr(battleMain, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n     && !TcgBattleUi_IsClassicCaptureEpilogue()\n     && gMain.callback2 == BattleMainCB2)\n    {\n        TcgBattleUi_TickMessageWindow();") != NULL
           && strstr(battleBg, "bool32 tcgBattleUi = (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        && !TcgBattleUi_IsClassicCaptureEpilogue();") != NULL
           && strstr(battleMessage, "bool32 tcgBattleUi = (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        && !TcgBattleUi_IsClassicCaptureEpilogue();") != NULL
           && strstr(battleControllers, "bool32 tcgBattleUi = (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        && !TcgBattleUi_IsClassicCaptureEpilogue();") != NULL
           && strstr(battleScript, "TcgBattleUi_BeginClassicCaptureEpilogue();\n            FreeAllWindowBuffers();") != NULL
           && battleAnimThrow != NULL
           && strstr(battleAnimThrow, "// TCG keeps the BG3 brightness effect (bench/message backdrop)\n            // active; the ball's palette fade already hides it, so never\n            // replace the blend mode or clear BLDCNT/BLDALPHA here.") != NULL
           && strstr(battleAnimThrow, "if (!(gBattleTypeFlags & BATTLE_TYPE_TCG))\n        {\n            sprite->oam.objMode = ST_OAM_OBJ_BLEND;") != NULL,
              "capture Pokedex and post-capture message use the classic presentation while the ball fade keeps the TCG backdrop blend active");

        Check(CountSubstring(battleScript, "bool32 isTcgCard = TcgMon_IsCardMon(GetBattlerMon(wildMonBattler));") == 2
           && strstr(battleScript, "// TCG cards are stored as level 1 Pokemon, so level-based ball modifiers\n    // must not treat every wild card as an early-route level 1 encounter.") != NULL
           && strstr(battleScript, "if (!isTcgCard\n         && ((B_NEST_BALL_MODIFIER == GEN_5 && battleMon->level < 31)") != NULL
           && strstr(battleScript, "if (GetConfig(B_MISSING_BADGE_CATCH_MALUS) == GEN_9 && badgeCount < NUM_BADGES_CAPPED)\n    {\n        for (u32 i = badgeCount; i < ARRAY_COUNT(sBadgeLevel) && battleMon->level > sBadgeLevel[i]; i++)\n            odds = odds * 4 / 5;\n    }\n\n    // TCG cards always carry level 1, so skip only the early-route low-level\n    // bonus for them; the missing-badge penalty above stays active in both\n    // modes (all card Pokemon are level 1, below the first badge threshold).\n    if (!isTcgCard)\n    {\n        if (GetConfig(B_LOW_LEVEL_CATCH_BONUS) == GEN_8") != NULL
           && strstr(battleScript, "else if (GetConfig(B_LOW_LEVEL_CATCH_BONUS) >= GEN_9 && battleMon->level <= 13)\n            odds = odds * (36 - (battleMon->level * 2)) / 10;\n    }") != NULL,
              "TCG wild captures ignore the early-route low-level bonus for level-1 card Pokemon while the missing-badge penalty stays active");

        Check(strstr(uiHeader, "void TcgBattleUi_MarkBagMenuOpened(void);") != NULL
           && strstr(uiHeader, "bool32 TcgBattleUi_ShouldShowBoardAfterMenu(void);") != NULL
           && strstr(ui, "void TcgBattleUi_MarkBagMenuOpened(void)\n{\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        sTcgBagMenuPending = TRUE;\n}") != NULL
           && strstr(ui, "if (gTcgBattleState.pendingTrainerCard != 0)\n        return FALSE;\n    if (!sTcgBagMenuPending)\n        return TRUE;\n    sTcgBagMenuPending = FALSE;\n    // Any battle item selected from the Bag hides the finger while it is used\n    // (balls, potions, etc.). Cancelling the Bag leaves ItemId as ITEM_NONE and\n    // restores the board normally.\n    if (gSpecialVar_ItemId != ITEM_NONE\n     && GetItemBattleUsage(gSpecialVar_ItemId) != 0)\n        return FALSE;\n    return TRUE;") != NULL
           && strstr(ui, "sTcgClassicCaptureEpilogue = FALSE;\n    sTcgBagMenuPending = FALSE;") != NULL
           && strstr(player, "TcgBattleUi_MarkBagMenuOpened();\n            CloseMainBattleScreen();") != NULL
           && strstr(reshow, "if (!TcgBattleUi_ResumeCardView() && TcgBattleUi_ShouldShowBoardAfterMenu())\n                TcgBattleUi_OpenBoard();") != NULL
       && strstr(reshow, "TcgMessage_SuspendForFullScreenView();\n        // The hand/party menu frees these to make room for item-icon sprites.\n        if (!AllocateMonSpritesGfx())") != NULL
       && strstr(reshow, "ReshowBattleScreen_ResetBattlerSpriteMarks();\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgMessage_SuspendForFullScreenView();") != NULL
           && battleUtil != NULL
           && strstr(battleUtil, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgBattleUi_CloseBoard();\n    if (X_ITEM_FRIENDSHIP_INCREASE > 0") != NULL
           && strstr(battleUtil, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgBattleUi_CloseBoard();\n    gLastUsedItem = gBallToDisplay;") != NULL,
              "selecting a battle item from the Bag keeps the TCG board/finger hidden through its use and restores it after the menu returns");
        Check(strstr(player, "TcgBattleUi_CloseBoard();\n\n    if (Tcg_TrainerNeedsTarget(cardId))") != NULL
           && strstr(player, "TcgPlayerFlow_EndWatch();\n    PlayerHandleChooseAction(battler);") != NULL
           && strstr(ui, "if (gTcgBattleState.pendingTrainerCard != 0)\n        return FALSE;") != NULL,
              "playing a Trainer item card hides the finger while its message/effect resolves and restores it when the main menu reopens the board");
        Check(pokedexPlus != NULL
           && strstr(pokedexPlus, "if (TcgBattleUi_IsClassicCaptureEpilogue())\n            PaletteFade_SetSynchronizedHalves(TRUE);\n        BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_BLACK);") != NULL,
              "the TCG caught-Pokedex fade blends BG and OBJ halves together so type badges cannot flash bright on the black transition frame");
        free(battleAnimThrow);
        free(battleUtil);
        free(pokedexPlus);
    }

    Check(strstr(battleIntro, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n    {\n        gTcgBattleState.introSlideDone = TRUE;\n        // The intro slide owned the hardware windows while it ran.") != NULL
       && strstr(battleIntro, "TcgBattleUi_ActivateBattleBackdrop();\n        TcgBattleUi_UpdateBlend();") != NULL
       && strstr(battleIntro, "gBattle_WIN0H = 0;\n        gBattle_WIN0V = 0;\n        gBattle_WIN1H = 0;\n        gBattle_WIN1V = 0;\n        gTcgBattleState.introSlideActive = FALSE;\n        // Re-arm the arena/bench brightness split") != NULL
       && strstr(battleIntro, "TcgBattleUi_UpdateBlend();") != NULL
       && strstr(battleMain, "if (tcgBattleUi && TcgBattleUi_IsBattleBackdropActive()\n     && !gTcgScriptOwnsWindows && !TcgBattleAnimOwnsObjWindow())\n    {\n        s16 boxLeft, boxTop, boxRight, boxBottom;") != NULL
       && strstr(ui, "if (!sTcgUi.backdropActive)\n        return;") != NULL
       && strstr(ui, "TcgBattleUi_ActivateBattleBackdrop();\n    // A new message replaces the held one directly; never let the deferred\n    // clear erase it afterwards.") != NULL
       && strstr(battleIntro, "TcgBattleUi_ActivateBattleBackdrop();\n        TcgBattleUi_UpdateBlend();") != NULL
       && strstr(reshow, "TcgBattle_ResetSpriteRuntimeState();\n        // Returning from a menu rebuilds the TCG sprites while preserving the\n        // backdrop fade and board focus; re-arm the window/blend registers.\n        TcgBattleUi_ActivateBattleBackdrop();") != NULL
       && strstr(battleMain, "TcgBattleUi_UpdateBlend();\n        }\n    }\n    LoadOam();") != NULL
       && strstr(battleMain, "if (gTcgBattleState.introSlideActive)\n        {\n            // Opening slide reveal") != NULL
       && strstr(battleIntro, "TcgBattleUi_ActivateBattleBackdrop();\n        TcgBattleUi_UpdateBlend();\n        // The VBlank that ran before this callback still holds the slide's") != NULL
       && strstr(battleIntro, "SetGpuReg(REG_OFFSET_WIN0H, DISPLAY_WIDTH);\n        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(TCG_BATTLE_SCENE_TOP, TCG_BATTLE_SCENE_BOTTOM));\n        SetGpuReg(REG_OFFSET_WIN1H, DISPLAY_WIDTH);\n        SetGpuReg(REG_OFFSET_WIN1V, WIN_RANGE(DISPLAY_HEIGHT, DISPLAY_HEIGHT));") != NULL
       && strstr(battleIntro, "gTcgBattleState.introSlideActive = TRUE;\n            TcgBattleUi_ActivateBattleBackdropForIntro();") != NULL
       && strstr(battleIntro, "gTcgBattleState.introSlideActive = FALSE;") != NULL
       && strstr(battleMain, "SetGpuReg(REG_OFFSET_DISPCNT, GetGpuReg(REG_OFFSET_DISPCNT)\n            | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);") != NULL
       && strstr(battleBg, "| (((gBattleTypeFlags & BATTLE_TYPE_TCG) && !TcgBattleUi_IsClassicCaptureEpilogue()) ? DISPCNT_WIN1_ON : 0));") != NULL
       && strstr(battleInterface, "TcgBattleUi_ResetForMenu();") != NULL
       && strstr(ui, "void TcgBattleUi_ResetForMenu(void)") != NULL
       && strstr(ui, "sTcgUi.resumeBoardFocus = (sTcgUi.focusKind != TCG_UI_TARGET_NONE);") != NULL
       && strstr(ui, "resumeFocus = sTcgUi.resumeBoardFocus;") != NULL
       && strstr(ui, "TcgUi_UpdateFocusFinger(TRUE);") != NULL
       && strstr(ui, "sTcgUi.backdropActive = FALSE;\n    sTcgUi.backdropFade = 0;") != NULL
       && strstr(ui, "// Keep backdropActive/backdropFade, focus and the finger anchors across") != NULL
       && strstr(reshow, "if ((gBattleTypeFlags & BATTLE_TYPE_TCG)\n         && gTcgBattleState.phase == TCG_PHASE_BATTLE)\n        {\n            // Return from Hand/Deck/Bag/Summary: rebuild the bench and board\n            // UI before fading in so the cursor and slot cards are already on\n            // screen during the transition instead of popping after ~0.5 s.\n            // An item picked from the Bag or a Trainer card being played keeps\n            // the board/finger hidden while it resolves; cancelling restores it.\n            UpdateTcgBenchHealthboxes();\n            // Returning from the card viewer's summary screen restores the\n            // same card view directly (the card was already prepared for this\n            // reshow); otherwise fall back to the normal board restore.\n            if (!TcgBattleUi_ResumeCardView() && TcgBattleUi_ShouldShowBoardAfterMenu())\n                TcgBattleUi_OpenBoard();\n        }") != NULL
       && strstr(reshow, "BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_BLACK);") != NULL
       && strstr(reshow, "PaletteFade_SetSynchronizedHalves(TRUE);\n            BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_BLACK);") != NULL
       && strstr(reshow, "AnimateSprites();\n            BuildOamBuffer();\n            LoadOam();") != NULL
       && strstr(paletteSrc, "PaletteFade_SetSynchronizedHalves(TRUE);") == NULL
       && strstr(paletteSrc, "void PaletteFade_SetSynchronizedHalves(bool8 synchronized)") != NULL
       && strstr(paletteSrc, "if (gPaletteFade.syncFadeHalves)\n        {\n            // Blend BG and OBJ palettes at the same fade level in one update.") != NULL
       && strstr(paletteSrc, "gPaletteFade.syncFadeHalves = FALSE;") != NULL
       && strstr(reshow, "BeginHardwarePaletteFade(0xFF, 0, 0x10, 0, 1);") != NULL
       && strstr(reshow, "ReshowTcgStateIsNoop") != NULL
       && strstr(ui, "if (sTcgUi.boardActive)\n    {\n        // The board was already restored during the reshow") != NULL,
          "TCG owns the VBlank arena/bench/message mask and darkening for the whole battle (including animations), re-arms BLDCNT and enables WIN1 so ONLY the bench bands and message box darken while the arena stays bright; menu reshow preserves the backdrop fade and finger focus, restores the board before a software fade-in and skips empty TCG reshow states");

    Check(strstr(ui, "void TcgBattleUi_RevealGeneratedEnergy(u8 side)") != NULL
       && strstr(battleMain, "TcgBattleUi_PreloadBattleStart();") != NULL
       && strstr(ui, "void TcgBattleUi_PreloadBattleStart(void)") != NULL
       && strstr(battleInterface, "void TcgBench_PreloadBattleStart(void)") != NULL
       && strstr(ui, "if (TcgMessage_BattleIsEnding())\n    {\n        SetGpuReg(REG_OFFSET_BLDCNT, 0);") == NULL
       && strstr(ui, "Keep the backdrop darkening active during the end-of-battle fade too") != NULL
       && strstr(ui, "Battle teardown runs after the fading screen is black. Release the\n        // backdrop blend now so no bench shadow lingers into the overworld.") != NULL,
          "TCG board, bench frames and finger are preloaded before the opening intro animation, and the bench/message backdrop stays active through the end-of-battle fade until hardware teardown");

    Check(strstr(ui, "void TcgBattleUi_RevealGeneratedEnergy(u8 side)") != NULL
       && strstr(ui, "sTcgUi.energySlideFrame[side] = 0;") != NULL
       && strstr(ui, "s32 startX = (side == B_SIDE_PLAYER) ? (DISPLAY_WIDTH + 8) : -8;") != NULL
       && strstr(ui, "bool8 revealed = available && (sTcgUi.energyRevealMask & (1u << side)) != 0;") != NULL
       && strstr(ui, "TcgUi_TickEnergyIcons();") != NULL
       && strstr(ui, "if (gBattleSpritesDataPtr->healthBoxesData[playerBattler].healthboxIsBouncing\n         && healthboxId < MAX_SPRITES && gSprites[healthboxId].inUse)\n            gSprites[spriteId].y2 = gSprites[healthboxId].y2;") != NULL
       && strstr(ui, "else if (gBattleSpritesDataPtr->healthBoxesData[playerBattler].battlerIsBouncing\n              && battlerId < MAX_SPRITES && gSprites[battlerId].inUse)\n            gSprites[spriteId].y2 = gSprites[battlerId].y2;") != NULL
       && strstr(tcgMessage, "void TcgMessage_BuildEnergyGenerated(u8 side, u8 energyType, u8 *line)") != NULL
       && strstr(player, "TcgBattleUi_RevealGeneratedEnergy(B_SIDE_PLAYER);") != NULL
       && strstr(battleOpponent, "TcgBattleUi_RevealGeneratedEnergy(B_SIDE_OPPONENT);") != NULL
       && strstr(battleOpponent, "case STEP_DRAW:\n            data[2]++;\n            // Announce the rival's Energy Zone roll after the draw line only\n            // when a new Energy was actually generated this turn; an unattached\n            // charge persists silently until it is used.") != NULL,
          "generated Energy icons stay hidden during the draw line, appear when the generated-Energy message starts and slide in from the right (player) / left (rival) edge");

    Check(strstr(ui, "static void TcgUi_HideCardWindow(u32 windowId)\n{\n    // Only mark the window pixels as absent") != NULL
       && strstr(ui, "static void TcgUi_ResetCardCostWidths(void)") != NULL
       && strstr(ui, "PutWindowTilemap(panel);\n    CopyWindowToVram(panel, COPYWIN_GFX);") != NULL
       && strstr(ui, "                PutWindowTilemap(winId);\n                CopyWindowToVram(winId, COPYWIN_GFX);") != NULL
       && strstr(cardTransition, "void TcgCardRaise_Reset(struct TcgCardRaiseState *state)") != NULL
       && strstr(cardTransition, "void TcgCardRaise_Begin(struct TcgCardRaiseState *state, bool8 up)") != NULL
       && strstr(cardTransition, "bool8 TcgCardRaise_Tick(struct TcgCardRaiseState *state)") != NULL
       && strstr(cardTransition, "s16 TcgCardRaise_ResolveVOFS(struct TcgCardRaiseState *state, s16 baseVofs)") != NULL
       && strstr(cardTransition, "void TcgCardRaise_QueueTilemapCommit(struct TcgCardRaiseState *state)\n{\n    u16 ime = REG_IME;") != NULL
       && strstr(cardTransition, "REG_IME = 0;\n    state->tilemapDmaCursor = CopyBgTilemapBufferToVramTracked(0);\n    state->commitPending = TRUE;\n    REG_IME = ime;") != NULL
       && strstr(uiHeader, "struct TcgCardRaiseState") != NULL
       && strstr(uiHeader, "void TcgCardRaise_QueueTilemapCommit(struct TcgCardRaiseState *state);") != NULL
       && strstr(ui, "void TcgBattleUi_FlushCardTilemap(void)\n{\n    TcgCardRaise_FlushTilemap(&sTcgUi.cardRaise);\n}") != NULL
       && strstr(cardTransition, "bool8 TcgCardRaise_FlushTilemap(struct TcgCardRaiseState *state)\n{\n    if (!state->tilemapPending)\n        return FALSE;\n    state->tilemapPending = FALSE;\n    TcgCardRaise_QueueTilemapCommit(state);\n    return TRUE;\n}") != NULL
       && strstr(battleMain, "BuildOamBuffer();\n    if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n        TcgBattleUi_FlushCardTilemap();\n    RunTextPrinters();") != NULL
       && strstr(ui, "    sTcgUi.cardRaise.tilemapPending = TRUE;\n}\n\nstatic void TcgUi_FinishCardRaiseLayout(bool8 up)") != NULL
       && strstr(ui, "    sTcgUi.cardRaise.tilemapPending = TRUE;\n}\n\nstatic void TcgUi_FinishCardCloseAnimation(void)") != NULL
       && strstr(ui, "for (u8 i = 0; i < 3; i++)\n            TcgUi_HideCardWindow(TCG_WIN_CARD_ACTION_1 + i);") != NULL
       && strstr(ui, "    ClearWindowTilemap(B_WIN_YESNO);\n    CopyWindowToVram(B_WIN_YESNO, COPYWIN_GFX);\n    if (sTcgUi.cardOpen)\n    {\n        TcgUi_DrawCard();\n        // Hand control straight back to the card focus so the cursor glides\n        // out of the Yes/No column without blinking out for a frame.\n        TcgUi_UpdateCardFinger(FALSE);\n    }") != NULL
       && strstr(player, "TcgBattleUi_SetCardMoveMode(TRUE);\n            HandleBattleWindow(YESNOBOX_X_Y, WINDOW_CLEAR);\n            TcgPlayer_OpenFightMenu(battler);") != NULL
       && strstr(ui, "    ClearWindowTilemap(B_WIN_MSG);\n    if (sTcgUi.cardOpen)\n        TcgUi_ResetMessageWindowBottomGeometry();\n    TcgBattleUi_UpdateBlend();\n    // The under-card message strip sits below the card; clearing its tilemap\n    // cells must not redraw the whole card while the finger is gliding.\n    CopyBgTilemapBufferToVram(0);") != NULL,
          "TCG card viewer batches tile graphics with a single BG0 tilemap upload per draw so the first frame is complete and does not flicker");

    Check(strstr(battleControllers, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n            yPos += TCG_BATTLE_UI_SHIFT_Y;") != NULL
       && strstr(battleControllers, "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n            slideY += TCG_BATTLE_UI_SHIFT_Y;") != NULL,
          "TCG player trainer sprites stay shifted down with the arena board after an active is chosen");

    Check(strstr(ui, "void TcgBattleUi_FlushCardDraw(void)") != NULL
       && strstr(ui, "static void TcgUi_MarkCardDirty(void)") != NULL
       && strstr(ui, "TcgUi_MarkCardDirty();\n    // Dim the battle board behind the card") != NULL
       && strstr(ui, "    sTcgUi.cardOpen = FALSE;\n    sTcgUi.cardDirty = FALSE;\n    sTcgUi.cardMoveMode = FALSE;") != NULL
       && strstr(player, "TcgBattleUi_FlushCardDraw();\n    if (TcgMessage_IsBusy())\n        return;\n    if (!TcgBattleUi_IsCardOpen())") != NULL
       && strstr(player, "TcgBattleUi_FlushCardDraw();\n    if (TcgUi_IsSuspended() || TcgMessage_IsBusy())") != NULL
       && strstr(player, "TcgBattleUi_FlushCardDraw();\n    if (!IsDma3ManagerBusyWithBgCopy())") != NULL,
          "TCG card state changes coalesce into one dirty-flagged draw per frame, preventing back-to-back tile+DMA bursts from splitting the card across frames");

    Check(strstr(ui, "bool8 firstShow = !sTcgUi.yesNoActive;") != NULL
       && strstr(ui, "bool8 fingerWasVisible = sTcgUi.fingerSprite < MAX_SPRITES") != NULL
       && strstr(ui, "if (!fingerWasVisible)\n            {\n                // A prompt with no on-screen cursor") != NULL
       && strstr(ui, "s16 y = (i == 0) ? 0 : 16;") != NULL
       && strstr(ui, "TcgUi_SetFingerTarget(DISPLAY_WIDTH + 8, 64, TRUE);") != NULL
       && strstr(ui, "TcgUi_SetFingerTarget(218, sTcgUi.yesNoCursor ? 80 : 64, FALSE);") != NULL
       && strstr(ui, "sTcgUi.selectionCursorActive = FALSE;\n    sTcgUi.selectionCursorSide = 0;\n    sTcgUi.selectionCursorSlot = 0;") != NULL
       && strstr(ui, "sTcgUi.boardActive = TRUE;\n    sTcgUi.selectionCursorActive = FALSE;\n    resumeFocus = sTcgUi.resumeBoardFocus;") != NULL
       && strstr(player, "TcgBattleUi_HideSelectionCursor();\n    sTcgFieldSelectAction = TCG_FIELD_ACTION_NONE;") != NULL,
          "TCG Yes/No prompts with no prior on-screen cursor slide the finger in from the right (wild confirm), while prompts opened from an existing cursor (Play/Attach/Retreat, END TURN, field selection) glide from its current position to Yes; moving Yes/No and hiding finished field selections stay intact");

    Check(strstr(uiHeader, "bool32 TcgBattleUi_IsCardMoveInfoOpen(void);") != NULL
       && strstr(uiHeader, "bool32 TcgBattleUi_IsCardRaiseAnimating(void);") != NULL
       && strstr(uiHeader, "void TcgBattleUi_ToggleCardMoveInfo(void);") != NULL
       && strstr(uiHeader, "void TcgBattleUi_CloseCardMoveInfo(void);") != NULL
       && strstr(uiHeader, "void TcgBattleUi_CloseCardMoveInfoImmediate(void);") != NULL
       && strstr(uiHeader, "#define TCG_WIN_CARD_HINT     B_WIN_VS_MULTI_PLAYER_4") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].bg = 0;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].tilemapLeft = 0;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].tilemapTop = 13;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].width = 8;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].height = 5;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].paletteNum = 10;") != NULL
       && strstr(battleBg, "tcgTemplates[B_WIN_VS_MULTI_PLAYER_4].baseBlock = 0x03b0;") != NULL
       && strstr(ui, "static const u8 sText_CardHintInfoA[] = _(\"USE {A_BUTTON}\");") != NULL
       && strstr(ui, "static const u8 sText_CardHintMoveInfoStart[] = _(\"INFO {START_BUTTON}\");") != NULL
       && strstr(ui, "static const u8 sText_CardHintExpandSelect[] = _(\"EXPAND {SELECT_BUTTON}\");") != NULL
       && strstr(ui, "#define TCG_UI_CARD_HINT_RIGHT_X 62") != NULL
       && strstr(ui, "if (sTcgUi.cardFocusKind == 1 && TcgBattleUi_GetCardMoveCount() > 0)") != NULL
       && strstr(ui, "gWindows[TCG_WIN_CARD_HINT].window.tilemapTop =\n        TCG_UI_CARD_HINT_TOP - TcgUi_CardRaiseTiles();") != NULL
       && strstr(ui, "expandX = TCG_UI_CARD_HINT_RIGHT_X - GetStringWidth(FONT_SMALL_NARROW, sText_CardHintExpandSelect, 0);") != NULL
       && strstr(ui, "AddTextPrinterParameterized4(TCG_WIN_CARD_HINT, FONT_SMALL_NARROW,\n        expandX, 28, 0, 0, sTcgCardTextColors, TEXT_SKIP_DRAW, sText_CardHintExpandSelect);") != NULL
       && strstr(ui, "infoX = TCG_UI_CARD_HINT_RIGHT_X - GetStringWidth(FONT_SMALL_NARROW, sText_CardHintInfoA, 0);") != NULL
       && strstr(ui, "moveInfoX = TCG_UI_CARD_HINT_RIGHT_X - GetStringWidth(FONT_SMALL_NARROW, sText_CardHintMoveInfoStart, 0);") != NULL
       && strstr(ui, "AddTextPrinterParameterized4(TCG_WIN_CARD_HINT, FONT_SMALL_NARROW,\n            infoX, 4, 0, 0, sTcgCardTextColors, TEXT_SKIP_DRAW, sText_CardHintInfoA);") != NULL
       && strstr(ui, "AddTextPrinterParameterized4(TCG_WIN_CARD_HINT, FONT_SMALL_NARROW,\n            moveInfoX, 16, 0, 0, sTcgCardTextColors, TEXT_SKIP_DRAW, sText_CardHintMoveInfoStart);") != NULL
       && strstr(ui, "static void TcgUi_DrawCardHints(void)") != NULL
       && strstr(ui, "PutWindowTilemap(TCG_WIN_CARD_HINT);\n    CopyWindowToVram(TCG_WIN_CARD_HINT, COPYWIN_GFX);") != NULL
       && strstr(ui, "TcgUi_DrawCardHints();\n    if (sTcgUi.cardMoveInfoOpen && !sTcgUi.cardRaise.animating)\n        TcgUi_DrawCardMoveInfoWindow();") != NULL
       && strstr(ui, "static void TcgUi_DrawCardMoveInfoWindow(void)") != NULL
       && strstr(cardView, "desc = TcgChallenges_GetAttackDescription(info, slot);") != NULL
       && strstr(cardView, "desc = TcgChallenges_GetCardPowerDescription(info);") != NULL
       && strstr(cardView, "else if (row->move == MOVE_RETREAT)\n        desc = TCG_TEXT_RETREAT_DESCRIPTION;") != NULL
       && strstr(cardView, "desc = GetMoveDescription((enum Move)row->move);") != NULL
       && strstr(cardView, "TcgFormatCardText(desc, formatted, sizeof(formatted), FONT_SMALL_NARROW, 232);") != NULL
       && strstr(ui, "lineCount = TcgCardView_BuildMoveInfoLines(info->cardId, rowIndex, lines[0], lines[1]);") != NULL
       && strstr(ui, "win->window.tilemapLeft = 0;\n    win->window.tilemapTop = 17;\n    win->window.width = 30;\n    win->window.height = 3;") != NULL
       && strstr(ui, "AddTextPrinterParameterized4(B_WIN_MSG, FONT_SMALL_NARROW,\n            (DISPLAY_WIDTH - widths[0]) / 2, 1, 0, 0,\n            sTcgMoveInfoTextColors, TEXT_SKIP_DRAW, lines[0]);") != NULL
       && strstr(ui, "AddTextPrinterParameterized4(B_WIN_MSG, FONT_SMALL_NARROW,\n            (DISPLAY_WIDTH - widths[1]) / 2, 9, 0, 0,\n            sTcgMoveInfoTextColors, TEXT_SKIP_DRAW, lines[1]);") != NULL
       && strstr(ui, "sTcgUi.msgRectTop = 17 * 8;\n    sTcgUi.msgRectBottom = 17 * 8 + 24;") != NULL
       && strstr(ui, "sTcgUi.msgUnderlayMoveInfo = TRUE;\n    sTcgUi.msgUnderlayActive = TRUE;") != NULL
       && strstr(ui, "static const u8 sTcgMoveInfoTextColors[3] = {0, 1, 6};") != NULL
       && strstr(ui, "void TcgBattleUi_CloseCardMoveInfo(void)") != NULL
       && strstr(ui, "void TcgBattleUi_CloseCardMoveInfoImmediate(void)") != NULL
       && strstr(ui, "void TcgBattleUi_ToggleCardMoveInfo(void)") != NULL
       && strstr(ui, "TcgUi_PrepareMoveInfoWindow();\n    sTcgUi.cardMoveInfoOpen = TRUE;\n    TcgCardRaise_Begin(&sTcgUi.cardRaise, TRUE);") != NULL
       && strstr(ui, "static void TcgUi_ResetMessageWindowBottomGeometry(void)") != NULL
       && strstr(ui, "TcgUi_ResetMessageWindowBottomGeometry();\n    sTcgUi.msgUnderlayMoveInfo = FALSE;") != NULL
       && strstr(tcgMessage, "if (TcgBattleUi_IsCardMoveInfoOpen())\n        TcgBattleUi_CloseCardMoveInfoImmediate();") != NULL
       && strstr(tcgMessage, "if (TcgBattleUi_IsCardMoveInfoOpen())\n        {\n            TcgBattleUi_CloseCardMoveInfo();\n            TcgMessage_TouchProgress();\n            return;\n        }\n        if (TcgBattleUi_IsCardRaiseAnimating())\n        {\n            TcgMessage_TouchProgress();\n            return;\n        }") != NULL
       && strstr(player, "if (JOY_NEW(START_BUTTON) && TcgBattleUi_GetCardFocusKind() == 1)\n    {\n        PlaySE(SE_SELECT);\n        TcgBattleUi_ToggleCardMoveInfo();\n        return;\n    }") != NULL
       && strstr(player, "if (JOY_NEW(START_BUTTON))\n        {\n            PlaySE(SE_SELECT);\n            TcgBattleUi_ToggleCardMoveInfo();\n            return;\n        }") != NULL
       && strstr(player, "if (TcgBattleUi_IsCardMoveInfoOpen())\n        {\n            TcgBattleUi_CloseCardMoveInfo();\n            return;\n        }") != NULL
       && strstr(ui, "static s16 TcgUi_CardRaisePx(void)\n{\n    return sTcgUi.cardRaise.anim;\n}") != NULL
       && strstr(ui, "static u8 TcgUi_CardRaiseTiles(void)\n{\n    return sTcgUi.cardRaise.up ? (TCG_UI_CARD_RAISE_PX / 8) : 0;\n}") != NULL
       && strstr(ui, "#define TCG_UI_CARD_RAISE_FRAMES TCG_CARD_RAISE_FRAMES") != NULL
       && strstr(ui, "static bool8 TcgUi_CreateActionSnapshots(void)") != NULL
       && strstr(ui, "LoadSpriteSheet(&sheet) == TAG_NONE") != NULL
       && strstr(ui, "leftId = CreateSprite(&tpl, 200, 64 + 16 * i, 1);") != NULL
       && strstr(ui, "rightId = CreateSprite(&tpl, 224, 64 + 16 * i, 1);") != NULL
       && strstr(ui, "gSprites[rightId].oam.tileNum += 8;") != NULL
       && strstr(ui, "static void TcgUi_TickCardRaise(void)\n{\n    if (!sTcgUi.cardRaise.animating)\n    {\n        if (sTcgUi.cardSnapshotDestroyPending)\n        {\n            if (!sTcgUi.cardRaise.tilemapPending\n             && !TcgCardRaise_IsTilemapDmaPending(&sTcgUi.cardRaise))\n                TcgUi_DestroyActionSnapshots();\n        }\n        return;\n    }") != NULL
       && strstr(ui, "if (!up && (sTcgUi.cardSnapshotCount != 0 || sTcgUi.cardSnapshotSheets != 0))\n        sTcgUi.cardSnapshotDestroyPending = TRUE;") != NULL
       && strstr(ui, "static void TcgUi_FinishCardRaiseLayout(bool8 up)") != NULL
       && strstr(ui, "// Opening: the raised layout was already drawn when the slide began;\n        // just re-seat the fixed BG0 action buttons and draw the Move Info\n        // description. Redrawing the whole card here overran VBlank and made\n        // the last rise step stutter.") != NULL
       && strstr(ui, "// Closing: the card tile graphics are still valid; only move the\n        // windows back down one tile and re-seat the BG0 action buttons.") != NULL
       && strstr(ui, "// Focus can move to the action column (for example Right closes Move\n        // Info), so refresh the small action-button tile data for the current\n        // selection before re-seating them in the map.") != NULL
       && strstr(ui, "    sTcgUi.cardRaise.tilemapPending = TRUE;\n}\n\nstatic void TcgUi_OpenCardInternal(u8 side, u8 slot, bool8 animateSlide)") != NULL
       && strstr(ui, "void TcgBattleUi_OpenCardImmediate(u8 side, u8 slot)\n{\n    TcgUi_OpenCardInternal(side, slot, FALSE);\n}") != NULL
       && strstr(uiHeader, "void TcgBattleUi_OpenCardImmediate(u8 side, u8 slot);") != NULL
       && strstr(player, "if (!TcgBattleUi_IsCardOpen())\n                TcgBattleUi_OpenCardImmediate(B_SIDE_PLAYER, 0);") != NULL
       && strstr(ui, "TcgUi_TickCardRaise();\n    TcgUi_TickCardDim();") != NULL
       && strstr(ui, "static void TcgUi_FinishCardRaiseAnimation(void)") != NULL
       && strstr(ui, "static void TcgUi_CancelCardRaiseState(void)") != NULL
       && strstr(ui, "if (TcgCardRaise_Tick(&sTcgUi.cardRaise))\n    {\n        TcgUi_FinishCardRaiseAnimation();\n        return;\n    }") != NULL
       && strstr(ui, "if (!sTcgUi.cardRaise.animating)\n    {\n        for (i = 0; i < 3; i++)") != NULL
       && strstr(ui, "TcgCardRaise_Begin(&sTcgUi.cardRaise, FALSE);") != NULL
       && strstr(ui, "return TcgCardRaise_ResolveVOFS(&sTcgUi.cardRaise, sTcgUi.cardSlideVOFS);") != NULL
       && strstr(ui, "bool32 TcgBattleUi_IsCardRaiseAnimating(void)\n{\n    return sTcgUi.cardOpen && sTcgUi.cardRaise.animating;\n}") != NULL
       && strstr(player, "if (TcgBattleUi_IsCardRaiseAnimating())\n        return;") != NULL
       && strstr(ui, "mask &= ~(1u << 0);") != NULL
       && strstr(battleGfxSfx, "if (!(gBattleTypeFlags & BATTLE_TYPE_TCG)\n     || (!TcgBattleUi_IsCardOpen() && !TcgBattleUi_IsCardClosing()))\n        LoadPalette(paletteData, BG_PLTT_ID(8) + BG_PLTT_ID(battler), PLTT_SIZE_4BPP);") != NULL
       && strstr(ui, "gWindows[TCG_WIN_CARD_PANEL].window.tilemapTop = 1 - TcgUi_CardRaiseTiles();") != NULL
       && strstr(ui, "gWindows[TCG_WIN_CARD_WEAK].window.tilemapTop = 16 - TcgUi_CardRaiseTiles();") != NULL
       && strstr(ui, "gWindows[TCG_WIN_CARD_RETREAT].window.tilemapTop = 16 - TcgUi_CardRaiseTiles();") != NULL
       && strstr(ui, "gWindows[winId].window.tilemapTop = 7 + 2 * i;") != NULL
       && strstr(ui, "gWindows[winId].window.tilemapTop = 7 + 2 * i -") == NULL
       && strstr(ui, "s16 raise = TcgUi_CardRaisePx();") != NULL
       && strstr(ui, "y = 56 + 16 * sTcgUi.cardAction - raise;") != NULL
       && strstr(ui, "sTcgUi.cardFocusKind = 0;\n            sTcgUi.cardMoveMode = FALSE;\n            if (sTcgUi.cardMoveInfoOpen)\n                TcgBattleUi_CloseCardMoveInfo();") != NULL
       && strstr(ui, "sTcgUi.cardFocusKind = 1;\n            sTcgUi.cardMove = 0;\n            sTcgUi.cardMoveMode = TRUE;") != NULL,
          "Move Info slides the card, art, bottom-left USE A / INFO START hints and pointer by 8 px with fixed action-button snapshots, shows a two-line description in the bottom strip, commits the raise offset atomically with the BG0 tilemap upload so a VBlank-during-draw cannot dip the card/buttons, and restores the card on B/Start/selection changes");
}

static void TestTcgOptionsIntegrationInHost(void)
{
    char *optionMenu = ReadSourceFile("src/option_menu.c");
    char *gfxSfx = ReadSourceFile("src/battle_gfx_sfx_util.c");
    char *battleInterface = ReadSourceFile("src/battle_interface.c");
    char *tcgMessage = ReadSourceFile("src/tcg_message.c");
    char *battleMessage = ReadSourceFile("src/battle_message.c");
    char *battleMain = ReadSourceFile("src/battle_main.c");
    char *player = ReadSourceFile("src/battle_controller_player.c");

    Check(optionMenu != NULL && gfxSfx != NULL && battleInterface != NULL
       && tcgMessage != NULL && battleMessage != NULL && battleMain != NULL && player != NULL,
          "TCG options integration sources are readable by the host harness");

    if (optionMenu == NULL || gfxSfx == NULL || battleInterface == NULL
     || tcgMessage == NULL || battleMessage == NULL || battleMain == NULL || player == NULL)
        return;

    Check(strstr(optionMenu, "#include \"game_mode.h\"") != NULL
       && strstr(optionMenu,
            "static bool8 IsItemVisible(u8 tab, u8 itemIndex)\n"
            "{\n"
            "    if (GameMode_IsTcg())\n"
            "    {\n"
            "        // Classic-only battle options do not apply to the TCG card battle UI,\n"
            "        // so omit them from the list entirely instead of showing a dead row.\n"
            "        if (tab == TAB_MAIN && itemIndex == ITEM_MAIN_BATTLESTYLE)\n"
            "            return FALSE;\n"
            "        if (tab == TAB_BATTLE && itemIndex == ITEM_BATTLE_NEW_BATTLEUI)\n"
            "            return FALSE;\n"
            "    }\n"
            "    return TRUE;\n"
            "}") != NULL
       && strstr(optionMenu,
            "    for (u8 i = 0; i < count; i++)\n"
            "    {\n"
            "        if (!IsItemVisible(sMenu->currentTab, i))\n"
            "            continue;\n"
            "        sListItems[visibleCount].name = items[i].name;\n"
            "        sListItems[visibleCount].id = i;\n"
            "        visibleCount++;\n"
            "    }") != NULL
       && strstr(optionMenu,
            "    if (!IsItemVisible(tab, itemIndex))\n"
            "        return FALSE;") != NULL,
          "Option menu omits Battle Style and Battle UI entirely from the list in TCG mode");

    Check(strstr(gfxSfx,
            "bool8 UseGen4BattleUI(void)\n"
            "{\n"
            "    return gSaveblock3.challengeSettings.newBattleUI;\n"
            "}") != NULL
       && strstr(gfxSfx,
            "if ((gHitMarker & HITMARKER_NO_ANIMATIONS) && tableId != B_ANIM_RESTORE_BG)\n"
            "        return TRUE;") != NULL,
          "UseGen4BattleUI reads the option directly while Battle Scene OFF skips TCG table animations");

    Check(CountSubstring(battleInterface,
            "if (gSaveblock3.challengeSettings.ballPrompt && !(gBattleTypeFlags & BATTLE_TYPE_TCG))") == 0
       && CountSubstring(battleInterface, "if (gSaveblock3.challengeSettings.ballPrompt)\n") == 3,
          "Ball Prompt option also controls TCG quick-ball availability instead of being ignored");

    Check(strstr(tcgMessage, "#define TCG_MSG_FAST_AUTO_HOLD_FRAMES 15") != NULL
       && strstr(tcgMessage,
            "static u16 TcgMessage_AutoHoldFrames(void)\n"
            "{\n"
            "    // fastBattle stores ON as 0 (the options menu uses inverted On/Off indices).\n"
            "    if (!gSaveBlock3Ptr->challengeSettings.fastBattle)\n"
            "        return TCG_MSG_FAST_AUTO_HOLD_FRAMES;\n"
            "    return TCG_MSG_MIN_AUTO_HOLD_FRAMES;\n"
            "}") != NULL
       && strstr(tcgMessage,
            "if (!waitForInput && autoDelay != 0)\n"
            "    {\n"
            "        if (!gSaveBlock3Ptr->challengeSettings.fastBattle)\n"
            "            autoDelay = TCG_MSG_FAST_AUTO_HOLD_FRAMES;\n"
            "        else if (autoDelay < TCG_MSG_MIN_AUTO_HOLD_FRAMES)\n"
            "            autoDelay = TCG_MSG_MIN_AUTO_HOLD_FRAMES;\n"
            "    }") != NULL,
          "Fast Battles option shortens TCG automatic message holds and auto delays");

    Check(strstr(battleMain,
            "if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))\n"
            "                {\n"
            "                    u8 runType = gSaveblock3.challengeSettings.runType;\n"
            "\n"
            "                    if (runType == 1 || runType == 3)\n"
            "                        gBattleStruct->eventState.battleIntro = BATTLE_INTRO_STATE_QUICK_RUN;\n"
            "                    else\n"
            "                        gBattleStruct->eventState.battleIntro = BATTLE_INTRO_STATE_TCG_WILD_CONFIRM;\n"
            "                }") != NULL
       && strstr(battleMain,
            "if (gBattleTypeFlags & BATTLE_TYPE_TCG)\n"
            "                gBattleStruct->eventState.battleIntro = BATTLE_INTRO_STATE_TCG_WILD_CONFIRM;") != NULL
       && strstr(battleMain,
            "case BATTLE_INTRO_STATE_TCG_WILD_CONFIRM:\n"
            "        if (IsBattlerMarkedForControllerExec(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT))\n"
            "         || TcgMessage_IsBusy())\n"
            "            break;") != NULL
       && strstr(battleMain,
            "u8 *ptr = StringCopy(sTcgWildConfirmText, TCG_TEXT_WILD_CONFIRM_PREFIX);") != NULL
       && strstr(battleMessage,
            "else if (!gSaveblock3.challengeSettings.lrToRun && gSaveblock3.challengeSettings.runType == 1)\n"
            "                stringPtr = sText_WildPkmnAppearedLR;\n"
            "            else if (!gSaveblock3.challengeSettings.lrToRun && gSaveblock3.challengeSettings.runType == 3)\n"
            "                stringPtr = sText_WildPkmnAppearedB;") != NULL
       && strstr(player,
            "if (JOY_NEW(B_BUTTON)\n"
            "         && Tcg_IsWildBattle()\n"
            "         && gSaveblock3.challengeSettings.runType == 2\n"
            "         && !TcgBattleUi_IsCardOpen())\n"
            "        {\n"
            "            // Quick Run \"B -> RUN cursor\": move the board finger onto the\n"
            "            // wild battle's RUN shortcut card instead of attacking.\n"
            "            TcgBattleUi_SetFocus(TCG_UI_TARGET_FIELD, B_SIDE_OPPONENT, 2);\n"
            "            PlaySE(SE_SELECT);\n"
            "            return;\n"
            "        }") != NULL,
          "Quick Run runs before the TCG wild confirmation prompt (L+R+A/B), B->RUN focuses the RUN card in battle, and Run Prompt reuses the intro message hint before the always-asked wild confirmation");
}

static void TestTcgHandCardViewFixesInHost(void)
{
    char *party = ReadSourceFile("src/party_menu.c");
    char *tcgText = ReadSourceFile("src/tcg_text.c");
    char *tcgMessageHeader = ReadSourceFile("include/tcg_message.h");

    Check(party != NULL && tcgText != NULL && tcgMessageHeader != NULL,
          "TCG hand card view fix sources are readable by the host harness");
    if (party == NULL || tcgText == NULL || tcgMessageHeader == NULL)
        return;

    Check(strstr(party,
            "    u8 costWidths[3];\n"
            "    u8 i;\n"
            "\n"
            "    // The cost windows were drawn with their actual packed width, which also\n"
            "    // defines how their tile data is laid out.") != NULL
       && strstr(party,
            "    for (i = 0; i < 3; i++)\n"
            "        costWidths[i] = gWindows[TCG_NEW_HAND_WIN_COST1 + i].window.width;") != NULL
       && strstr(party,
            "    TcgNewHand_ResetCardWindows();\n"
            "    for (i = 0; i < 3; i++)\n"
            "        gWindows[TCG_NEW_HAND_WIN_COST1 + i].window.width = costWidths[i];") != NULL,
          "HandView lowering preserves packed cost-window widths so re-seating does not corrupt move rows");

    Check(strstr(party,
            "                sTcgHandNewTextSprites[i] = TcgNewHand_CreateTextSprite(\n"
            "                    sTcgNewHandSlotX[i] + 16, sTcgNewHandSlotY[i] + 3);") != NULL
       && strstr(party,
            "    AddSpriteTextPrinterParameterized6(spriteId, FONT_SMALL_NARROWER, 0, 0,\n"
            "        0, 0, colors, 0, code);\n"
            "    AddSpriteTextPrinterParameterized6(spriteId, FONT_SMALL_NARROWER, 0, 12,\n"
            "        0, 0, colors, 0, kind);") != NULL,
          "Hand slot card code aligns with bench HP height and the kind line has extra separation");

    Check(strstr(tcgText, "const u8 TCG_TEXT_HAND_MOVES[] = _(\"You can't use moves\\nfrom your hand!\");") != NULL
       && strstr(tcgMessageHeader, "extern const u8 TCG_TEXT_HAND_MOVES[];") != NULL
       && strstr(party,
            "            PlaySE(SE_FAILURE);\n"
            "            if (sTcgNewCardMoveInfo)\n"
            "            {\n"
            "                sTcgNewCardPendingMoveRefusal = TRUE;\n"
            "                TcgNewHand_CloseMoveInfo();\n"
            "                if (!sTcgNewCardRaise.animating)\n"
            "                {\n"
            "                    sTcgNewCardPendingMoveRefusal = FALSE;\n"
            "                    TcgNewHand_ShowCardMessage(TCG_TEXT_HAND_MOVES);\n"
            "                }\n"
            "            }\n"
            "            else\n"
            "                TcgNewHand_ShowCardMessage(TCG_TEXT_HAND_MOVES);\n"
            "            return;\n"
            "        }") != NULL
       && strstr(party, "TcgNewHand_CloseMoveInfoImmediate") == NULL
       && strstr(party,
            "    // Match the battle card viewer: the notice is only printed once the\n"
            "    // lowering animation has landed, so the BG0 scroll never drags the message\n"
            "    // off the bottom strip.\n"
            "    if (!up && sTcgNewCardPendingMoveRefusal)\n"
            "    {\n"
            "        sTcgNewCardPendingMoveRefusal = FALSE;\n"
            "        TcgNewHand_ShowCardMessage(TCG_TEXT_HAND_MOVES);\n"
            "    }") != NULL,
          "Pressing A on a hand-view move lowers the card with the same animation as battle view and defers the refusal message until the card lands, keeping it fixed on screen");
}

static void TestTcgOpponentAiTiersInHost(void)
{
    char *opponent = ReadSourceFile("src/battle_controller_opponent.c");
    char *ai = ReadSourceFile("src/tcg_ai.c");

    Check(opponent != NULL, "TCG opponent AI source is readable by the host harness");
    Check(ai != NULL, "shared TCG AI source is readable by the host harness");
    if (opponent == NULL || ai == NULL)
    {
        free(opponent);
        free(ai);
        return;
    }

    Check(strstr(ai,
            "static enum TcgAiTier TcgAiTierFromFlags(u64 flags)\n"
            "{\n"
            "    if ((flags & AI_FLAG_SMART_TRAINER) == AI_FLAG_SMART_TRAINER)\n"
            "    {\n"
            "        if (flags & AI_FLAG_PREDICTION)\n"
            "            return TCG_AI_PREDICTIVE;\n"
            "        return TCG_AI_SMART;\n"
            "    }\n"
            "    if ((flags & AI_FLAG_BASIC_TRAINER) == AI_FLAG_BASIC_TRAINER)\n"
            "        return TCG_AI_STANDARD;\n"
            "    if ((flags & (AI_FLAG_TRY_TO_2HKO | AI_FLAG_HP_AWARE)) != 0)\n"
            "        return TCG_AI_SMART;\n"
            "    if ((flags & AI_FLAG_CHECK_VIABILITY) != 0)\n"
            "        return TCG_AI_STANDARD;\n"
            "    return TCG_AI_BASIC;\n"
            "}") != NULL
       && strstr(ai,
            "static enum TcgAiTier TcgAiApplyConfiguredTier(enum TcgAiTier tier)\n"
            "{\n"
            "    u8 setting = GetCurrentTcgTrainerAiTier();\n"
            "\n"
            "    if (setting == 3)\n"
            "        return TCG_AI_PREDICTIVE;\n"
            "    if (setting == 2)\n"
            "        return (tier < TCG_AI_SMART) ? TCG_AI_SMART : tier;\n"
            "    if (setting == 1)\n"
            "    {\n"
            "        u8 badges = GetChallengesBadgeCount();\n"
            "\n"
            "        if (badges >= 8)\n"
            "            return (tier < TCG_AI_SMART) ? TCG_AI_SMART : tier;\n"
            "        if (badges >= 3)\n"
            "            return (tier < TCG_AI_STANDARD) ? TCG_AI_STANDARD : tier;\n"
            "    }\n"
            "    return tier;\n"
            "}\n"
            "\n"
            "enum TcgAiTier TcgAI_GetTier(u8 side)\n"
            "{\n"
            "    // The player's auto-battle uses the same heuristics as the strongest\n"
            "    // rival tier so it never falls back to the deliberately weak Basic tier.\n"
            "    if (side == B_SIDE_PLAYER)\n"
            "        return TCG_AI_PREDICTIVE;\n"
            "\n"
            "    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))\n"
            "    {\n"
            "        if (!IsWildMonSmart())\n"
            "            return TCG_AI_BASIC;\n"
            "        return TcgAiTierFromFlags(GetWildAiFlags());\n"
            "    }\n"
            "    return TcgAiApplyConfiguredTier(\n"
            "        TcgAiTierFromFlags(GetTrainerAIFlagsFromId(TRAINER_BATTLE_PARAM.opponentA)));\n"
            "}") != NULL
       && strstr(opponent, "return TcgAI_GetTier(B_SIDE_OPPONENT);") != NULL
       && strstr(opponent, "TcgAI_FindTrainerCard(B_SIDE_OPPONENT)") != NULL,
          "TCG opponent AI tier derives from the trainer/wild classic AI flags and the dedicated TRAINER AI tier floor, shared with the player");

    Check(strstr(opponent,
            "static u8 TcgOpponent_ChooseRandomAffordableAttack(void)") != NULL
       && strstr(opponent, "return candidates[Random() % count];") != NULL
       && strstr(ai,
            "    if (tier == TCG_AI_BASIC)\n"
            "    {\n"
            "        if (playableCount == 0 || (Random() % 100) >= 40)\n"
            "            return -1;\n"
            "        return (s8)playable[Random() % playableCount];\n"
            "    }\n"
            "    if (tier == TCG_AI_STANDARD)\n"
            "        return (bestScore >= 35) ? bestIndex : -1;\n"
            "    if (tier == TCG_AI_SMART)\n"
            "        return (bestScore >= 25) ? bestIndex : -1;\n"
            "    return (bestScore >= 20) ? bestIndex : -1;") != NULL
       && strstr(ai,
            "    if (tier == TCG_AI_PREDICTIVE && TcgAiHasLethalAttack(side))\n"
            "        return -1;") != NULL,
          "Basic-tier trainers pick attacks/Trainer cards sloppily while Standard/Smart/Predictive use tighter scoring");

    Check(strstr(ai,
            "    // Only smart trainers (SMART_TRAINER) plan voluntary mid-battle retreats.\n"
            "    if (TcgAI_GetTier(side) < TCG_AI_SMART)\n"
            "        return -1;") != NULL
       && strstr(ai,
            "    if (tier == TCG_AI_BASIC)\n"
            "    {\n"
            "        for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)\n"
            "        {\n"
            "            if (GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE\n"
            "             && GetMonData(&party[slot], MON_DATA_HP) > 0)\n"
            "                return slot;\n"
            "        }\n"
            "        return 0;\n"
            "    }") != NULL
       && strstr(ai,
            "        if (tier == TCG_AI_PREDICTIVE\n"
            "         && TcgAiEnergyUnlocksAttack(side, slot, type))\n"
            "            score += 35;") != NULL
       && strstr(ai,
            "    if (TcgAI_GetTier(side) == TCG_AI_BASIC\n"
            "     && (Random() % 100) < 50)\n"
            "        return FALSE;") != NULL
       && strstr(ai,
            "    if (tier == TCG_AI_BASIC)\n"
            "    {\n"
            "        u16 playable[10];\n"
            "        u8 count = 0;\n"
            "\n"
            "        if (bestSlot != 0 && bench >= 1)\n"
            "            return FALSE;") != NULL,
          "TCG AI tiers differ in retreat planning, energy placement, evolution/power usage and board development");

    Check(strstr(ai,
            "static bool8 TcgAiEnergyUnlocksAttack(u8 side, u8 slot, u8 type)") != NULL
       && strstr(ai,
            "        if (canPay)\n"
            "            return TRUE;") != NULL
       && strstr(ai,
            "static bool8 TcgAiHasLethalAttack(u8 side)") != NULL
       && strstr(ai, "TcgAI_FindEvolution(u8 side, u16 *outCardId, u8 *outSlot)") != NULL
       && strstr(ai, "TcgAI_FindBasic(u8 side, u16 *outCardId, u8 *outSlot)") != NULL
       && strstr(ai, "TcgAI_ChooseEnergySlot(u8 side)") != NULL
       && strstr(ai, "TcgAI_ChooseRetreatSlot(u8 side)") != NULL
       && strstr(ai, "TcgAI_TryPower(u8 side, u8 *outSlot, u16 *outCard)") != NULL
       && strstr(ai, "TcgAI_FindTrainerCard(u8 side)") != NULL
       && strstr(ai, "TcgAI_FindAttackSlot(u8 side, u16 *outDamage)") != NULL,
          "Predictive TCG AI adds lethal-attack and energy-unlock lookahead, and every TCG AI decision is parameterized by side for rival and player");
    free(opponent);
    free(ai);
}
int main(void)
{
    memset(&sStateStorage, 0, sizeof(sStateStorage));
    printf("TCG host harness (Phase 0 baseline)\n");
    RUN_TEST(TestHandBounds);
    RUN_TEST(TestHandCardConservationAtLimit);
    RUN_TEST(TestOpeningHandBasicExcludesFossilAndDoll);
    RUN_TEST(TestTurnOwnershipContract);
    RUN_TEST(TestFlowGuardDeadlineAndProgress);
    RUN_TEST(TestRivalFirstIntroTurnContract);
    RUN_TEST(TestDiggerIsBoundedAndDeterministic);
    RUN_TEST(TestFieldActionIdsAreUnique);
    RUN_TEST(TestTrainerCardConservationOnFailure);
    RUN_TEST(TestTrainerSelectionListsAndCancel);
    RUN_TEST(TestSleepRespectsStatusImmunity);
    RUN_TEST(TestImakuniRespectsStatusImmunity);
    RUN_TEST(TestTrainerRulesSleepPrecondition);
    RUN_TEST(TestAttackRuleTableMetadata);
    RUN_TEST(TestAttackRuleDamageScalingInHost);
    RUN_TEST(TestReferenceCoinFixesInHost);
    RUN_TEST(TestTcgOpponentTargetingAndSelfDamageText);
    RUN_TEST(TestSproutSearchNarrationInHost);
    RUN_TEST(TestTcgBattleResolutionHooksInHost);
    RUN_TEST(TestTcgOpponentControllersInHost);
    RUN_TEST(TestTcgFieldEvolutionPreservesEnergy);
    RUN_TEST(TestTcgPlayerController3DInHost);
    RUN_TEST(TestTcgSaveModeAndCollection);
    RUN_TEST(TestCatalogAndPowerSourceInvariants);
    RUN_TEST(TestTcgCardNameDerivationInHost);
    RUN_TEST(TestTcgPhase4AUiInvariantsInHost);
    RUN_TEST(TestTcgPhase4BBagAndPokedexInHost);
    RUN_TEST(TestTcgBagBinderModesInHost);
    RUN_TEST(TestTcgPhase4BPartyHandInHost);
    RUN_TEST(TestTcgPhase4BSummaryInHost);
    RUN_TEST(TestTcgPhase4BStorageDeckPcInHost);
    RUN_TEST(TestTcgPhase4CMusicInHost);
    RUN_TEST(TestTcgPhase4CBattleAnimationsInHost);
    RUN_TEST(TestTcgPhase5HnsTrainerDecksInHost);
    RUN_TEST(TestTcgPhase6HnsStarterAndWorldInHost);
    RUN_TEST(TestVanillaModeDataIsolationInHost);
    RUN_TEST(TestTcgBattleIntegrationParityInHost);
    RUN_TEST(TestTcgBattleTextAndPresentationFixesInHost);
    RUN_TEST(TestTcgDeckPcSelectQuantityInHost);
    RUN_TEST(TestTcgBinderSortAndMoveInHost);
    RUN_TEST(TestNonTcgIsolationRegressionsInHost);
    RUN_TEST(TestTcgSafariAndWildFleeInHost);
    RUN_TEST(TestTcgItemIconMappingInHost);
    RUN_TEST(TestTcgChallengeRulesInHost);
    RUN_TEST(TestTcgDeterministicShinySystemInHost);
    RUN_TEST(TestTcgWinMilestonesInHost);
    RUN_TEST(TestTcgEvolutionTurnRulesInHost);
    RUN_TEST(TestTcgEvolutionRewardsInHost);
    RUN_TEST(TestTcgChallengeIntegrationIsolationInHost);
    RUN_TEST(TestTcgBattleUiV2InHost);
    RUN_TEST(TestTcgOptionsIntegrationInHost);
    RUN_TEST(TestTcgHandCardViewFixesInHost);
    RUN_TEST(TestTcgOpponentAiTiersInHost);
    printf("\nNative baseline: %d checks, %d failures\n", sChecks, sFailures);
    return sFailures == 0 ? 0 : 1;
}
