#include "global.h"
#include "tcg.h"
#include "tcg_item_sources.h"
#include "tcg_world.h"
#include "challenge_menu.h"
#include "event_data.h"
#include "item.h"
#include "main.h"
#include "malloc.h"
#include "mon_markings.h"
#include "money.h"
#include "overworld.h"
#include "pokemon_storage_system.h"
#include "random.h"
#include "script.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "constants/characters.h"
#include "constants/script_menu.h"
#include "constants/songs.h"
#include "constants/vars.h"

#if IS_HNS

static void TcgHns_SetStringToCardName(u8 *dest, u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *name = TcgCard_GetName(info);

    if (name != NULL)
        StringCopy(dest, name);
    else
        StringCopy(dest, COMPOUND_STRING("Card"));
}

static void TcgHns_SetStringToDeckName(u8 *dest, u8 deckIndex)
{
    if (deckIndex < MAX_DEFAULT_DECKS && gDefaultDecks[deckIndex].name[0] != EOS)
        StringCopy(dest, gDefaultDecks[deckIndex].name);
    else
        StringCopy(dest, COMPOUND_STRING("Default Deck"));
}

static u32 TcgHns_RandomSeed(void)
{
    u32 seed = ((u32)Random() << 16) | Random();

    if (seed == 0)
        seed = 0x54434731;
    return seed;
}

static u8 TcgHns_AddOpenedPackToCollection(u8 packId, u16 *outCards, u8 outCapacity)
{
    struct TcgSaveData *save = TcgSave_Get();
    u32 seed = TcgHns_RandomSeed();
    u8 count = TcgWorld_OpenPack(packId, &seed, outCards, outCapacity);

    for (u8 i = 0; i < count; i++)
    {
        if (outCards[i] != 0)
            AddCardToBag(outCards[i], 1);
    }

    if (save != NULL && save->magic == TCG_SAVE_MAGIC && count > 0)
    {
        // Opening packs is tracked in TCG progress only; never in HnS flags.
        save->progressFlags |= TCG_PROGRESS_PACK_OPENED;
    }
    return count;
}

void TcgHns_Script_IsModeActive(struct ScriptContext *ctx)
{
    (void)ctx;
    gSpecialVar_Result = Tcg_IsModeEnabled() ? TRUE : FALSE;
}

void TcgHns_Script_ResolveTcgItemVar(struct ScriptContext *ctx)
{
    u16 varId = ScriptReadHalfword(ctx);
    u16 tcgItem = ScriptReadHalfword(ctx);

    if (Tcg_IsModeEnabled())
        VarSet(varId, tcgItem);
}

void TcgHns_Script_SetTcgShopSource(struct ScriptContext *ctx)
{
    gTcgShopSourceId = ScriptReadHalfword(ctx);
}

// Unique TCG-mode selector path (via TcgHns_EventScript_OfferStarterDeck):
// do not gate this on Tcg_IsModeEnabled(), because this function is what turns
// TCG mode on. Called by the NewBarkTown lab starter choice. Keep VAR_STARTER_MON
// intact: the HnS translation maps 0/1/2 to the Bulbasaur/Charmander/Squirtle decks.
void TcgHns_Script_StartAdventure(struct ScriptContext *ctx)
{
    struct TcgSaveData *save;

    (void)ctx;
    gSpecialVar_Result = FALSE;
    save = TcgSave_Get();
    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
    if (save->progressFlags & TCG_PROGRESS_MODE_CHOSEN)
        return;

    TcgMode_SetEnabled(TRUE);
    ChallengeMenu_SanitizeForTcg();
    GiveStarterDeck(VarGet(VAR_STARTER_MON));
    save = TcgSave_Get();
    if (save == NULL)
        return;

    save->progressFlags |= TCG_PROGRESS_INTRO_DONE | TCG_PROGRESS_MODE_CHOSEN;
    save->progressFlags = TcgWorld_UpdateDerivedProgress(save->progressFlags);
    TcgHns_SetStringToDeckName(gStringVar1, save->currentDeckIndex);
    gSpecialVar_Result = TRUE;
}

// Called when the player declines the TCG offer. Persist the choice bit while
// keeping the vanilla/HnS mode off so it can never be flipped later in the save.
void TcgHns_Script_DeclineAdventure(struct ScriptContext *ctx)
{
    struct TcgSaveData *save;

    (void)ctx;
    gSpecialVar_Result = FALSE;
    save = TcgSave_Get();
    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
    if (save->progressFlags & TCG_PROGRESS_MODE_CHOSEN)
        return;

    save->modeEnabled = FALSE;
    save->progressFlags |= TCG_PROGRESS_MODE_CHOSEN;
}

void TcgHns_Script_OpenDeckPc(struct ScriptContext *ctx)
{
    (void)ctx;
    if (!Tcg_IsModeEnabled())
        return;

    ScriptContext_Stop();
    ShowPokemonStorageSystemPC();
}

void TcgHns_Script_DescribePack(struct ScriptContext *ctx)
{
    u8 packId = gSpecialVar_0x8004;

    (void)ctx;
    if (!Tcg_IsModeEnabled() || packId >= TcgWorld_GetPackCount())
    {
        StringCopy(gStringVar1, COMPOUND_STRING("Booster Pack"));
        StringCopy(gStringVar2, COMPOUND_STRING("---"));
        return;
    }

    StringCopy(gStringVar1, TcgWorld_GetPackName(packId));
    ConvertIntToDecimalStringN(gStringVar2, TcgWorld_GetPackPrice(packId), STR_CONV_MODE_LEFT_ALIGN, 6);
}

void TcgHns_Script_BuyPack(struct ScriptContext *ctx)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 cards[TCG_WORLD_PACK_SIZE] = {0};
    u8 packId = gSpecialVar_0x8004;
    u16 price;
    u8 count;

    (void)ctx;
    gSpecialVar_Result = FALSE;
    if (!Tcg_IsModeEnabled() || save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
    if (packId >= TcgWorld_GetPackCount()
     || !TcgWorld_IsPackUnlocked(packId, save->progressFlags))
        return;

    price = TcgWorld_GetPackPrice(packId);
    if (!IsEnoughMoney(&gSaveBlock1Ptr->money, price))
        return;

    RemoveMoney(&gSaveBlock1Ptr->money, price);
    count = TcgHns_AddOpenedPackToCollection(packId, cards, ARRAY_COUNT(cards));
    if (count == 0)
        return;

    StringCopy(gStringVar1, TcgWorld_GetPackName(packId));
    TcgHns_SetStringToCardName(gStringVar2, cards[0]);
    TcgHns_SetStringToCardName(gStringVar3, count > 1 ? cards[1] : cards[0]);
    gSpecialVar_Result = TRUE;
}

void TcgHns_Script_ClaimStarterPack(struct ScriptContext *ctx)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 cards[TCG_WORLD_PACK_SIZE] = {0};
    u8 count;

    (void)ctx;
    gSpecialVar_Result = FALSE;
    if (!Tcg_IsModeEnabled() || save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
    if (save->progressFlags & TCG_PROGRESS_STARTER_PACK)
        return;

    save->progressFlags |= TCG_PROGRESS_STARTER_PACK;
    count = TcgHns_AddOpenedPackToCollection(0, cards, ARRAY_COUNT(cards));
    if (count == 0)
        return;

    StringCopy(gStringVar1, TcgWorld_GetPackName(0));
    TcgHns_SetStringToCardName(gStringVar2, cards[0]);
    TcgHns_SetStringToCardName(gStringVar3, count > 1 ? cards[1] : cards[0]);
    gSpecialVar_Result = TRUE;
}

void TcgHns_Script_OnRivalEncounter(struct ScriptContext *ctx)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 cards[TCG_WORLD_PACK_SIZE] = {0};
    const u8 rivalDeck = 18; // Rival's Pallet
    u8 count;

    (void)ctx;
    gSpecialVar_Result = FALSE;
    if (!Tcg_IsModeEnabled() || save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
    if (save->progressFlags & TCG_PROGRESS_RIVAL_REWARD)
        return;

    save->progressFlags |= TCG_PROGRESS_RIVAL_REWARD;
    save->unlockedDefaultDecksMask |= (u32)1u << rivalDeck;
    count = TcgHns_AddOpenedPackToCollection(0, cards, ARRAY_COUNT(cards));
    if (count == 0)
        return;

    TcgHns_SetStringToDeckName(gStringVar1, rivalDeck);
    TcgHns_SetStringToCardName(gStringVar2, cards[0]);
    TcgHns_SetStringToCardName(gStringVar3, count > 1 ? cards[1] : cards[0]);
    gSpecialVar_Result = TRUE;
}

#define TAG_NURSE_QUICK_SWAP_MENU_TILES 0xF2A0
#define TAG_NURSE_QUICK_SWAP_MENU_PAL   0xF2A4
#define TAG_NURSE_QUICK_SWAP_GREEN_PAL  0xF2A8

static EWRAM_DATA struct MonMarkingsMenu *sNurseQuickSwapMenu = NULL;

static void TcgHns_CloseNurseQuickSwapMenu(void)
{
    FreeMonMarkingsMenu();
    if (sNurseQuickSwapMenu != NULL)
    {
        Free(sNurseQuickSwapMenu);
        sNurseQuickSwapMenu = NULL;
    }
}

static void Task_NurseQuickSwapMenu(u8 taskId)
{
    u8 slot = 0xFF;
    u8 input = HandleTcgQuickSwapMenuInput(&slot, TRUE);

    if (input == QUICK_SWAP_INPUT_NONE)
        return;
    if (input == QUICK_SWAP_INPUT_EMPTY)
    {
        PlaySE(SE_FAILURE);
        return;
    }
    if (input == QUICK_SWAP_INPUT_CANCEL)
        gSpecialVar_Result = MULTI_B_PRESSED;
    else if (input == QUICK_SWAP_INPUT_SELECTED)
        gSpecialVar_Result = slot;
    else
        return;

    TcgHns_CloseNurseQuickSwapMenu();
    ScriptContext_Enable();
    DestroyTask(taskId);
}

static bool8 TcgHns_StartNurseQuickSwapMenu(void)
{
    u8 slot;
    u8 taskId;

    if (sNurseQuickSwapMenu != NULL)
        TcgHns_CloseNurseQuickSwapMenu();

    sNurseQuickSwapMenu = Alloc(sizeof(*sNurseQuickSwapMenu));
    if (sNurseQuickSwapMenu == NULL)
        return FALSE;

    sNurseQuickSwapMenu->baseTileTag = TAG_NURSE_QUICK_SWAP_MENU_TILES;
    sNurseQuickSwapMenu->basePaletteTag = TAG_NURSE_QUICK_SWAP_MENU_PAL;
    InitMonMarkingsMenu(sNurseQuickSwapMenu);
    sNurseQuickSwapMenu->quickSwapAltPaletteTag = TAG_NURSE_QUICK_SWAP_GREEN_PAL;
    BufferMonMarkingsMenuTiles();
    CompactMonMarkingsMenuWindow();

    for (slot = 0; slot < TCG_QUICK_SWAP_SLOTS; slot++)
    {
        if (TcgQuickSwap_GetSlotDeck(slot) == 0)
            sNurseQuickSwapMenu->quickSwapStates[slot] = QUICK_SWAP_SLOT_AVAILABLE;
        else if (TcgQuickSwap_IsSlotCurrent(slot))
            sNurseQuickSwapMenu->quickSwapStates[slot] = QUICK_SWAP_SLOT_CURRENT;
        else
            sNurseQuickSwapMenu->quickSwapStates[slot] = QUICK_SWAP_SLOT_OCCUPIED;
    }

    OpenTcgQuickSwapMenu(sNurseQuickSwapMenu->quickSwapStates, TAG_NURSE_QUICK_SWAP_GREEN_PAL, TRUE, 0xa0, 0x20);

    taskId = CreateTask(Task_NurseQuickSwapMenu, 80);
    if (taskId >= NUM_TASKS || gTasks[taskId].func != Task_NurseQuickSwapMenu)
    {
        TcgHns_CloseNurseQuickSwapMenu();
        return FALSE;
    }
    return TRUE;
}

void TcgHns_Script_IsPokecenterBlocked(struct ScriptContext *ctx)
{
    (void)ctx;
    gSpecialVar_Result = (Tcg_IsModeEnabled() && IsPokecenterChallengeActivated()) ? TRUE : FALSE;
}

void TcgHns_Script_OpenNurseQuickSwapMenu(struct ScriptContext *ctx)
{
    if (!Tcg_IsModeEnabled() || IsPokecenterChallengeActivated())
    {
        gSpecialVar_Result = MULTI_B_PRESSED;
        return;
    }
    if (!TcgHns_StartNurseQuickSwapMenu())
    {
        gSpecialVar_Result = MULTI_B_PRESSED;
        return;
    }
    ScriptContext_Stop();
    ctx->waitAfterCallNative = TRUE;
}

void TcgHns_Script_SetQuickSwapCurrent(struct ScriptContext *ctx)
{
    struct TcgSaveData *save;
    bool8 isDefault = FALSE;
    u8 deckIndex = 0;
    u8 slot = gSpecialVar_0x8004;

    (void)ctx;
    gSpecialVar_Result = FALSE;
    if (!Tcg_IsModeEnabled())
        return;
    if (!TcgQuickSwap_SetCurrentSlot(slot))
        return;
    save = TcgSave_Get();
    if (save == NULL || !TcgQuickSwap_GetSlotInfo(slot, &isDefault, &deckIndex))
        return;
    if (isDefault)
    {
        TcgHns_SetStringToDeckName(gStringVar1, deckIndex);
    }
    else if (deckIndex < MAX_CUSTOM_DECKS)
    {
        StringCopy(gStringVar1, save->customDecks[deckIndex].name);
    }
    gSpecialVar_Result = TRUE;
}

// gymId 0..7: Johto gyms (Violet..Blackthorn); 8..15: Kanto gyms
// (Pewter..Viridian). Each first clear unlocks the leader deck and one pack.
void TcgHns_Script_OnGymVictory(struct ScriptContext *ctx)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 cards[TCG_WORLD_PACK_SIZE] = {0};
    u8 gymId = gSpecialVar_0x8004;
    u32 gymBit = TcgWorld_GymProgressBit(gymId);
    u8 deckIndex;
    u8 packId;
    u8 count;

    (void)ctx;
    gSpecialVar_Result = FALSE;
    if (!Tcg_IsModeEnabled() || save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
    if (gymBit == 0 || (save->progressFlags & gymBit))
        return;

    deckIndex = TcgWorld_GetGymDeckIndex(gymId);
    packId = TcgWorld_GetGymRewardPack(gymId);
    if (deckIndex >= MAX_DEFAULT_DECKS || packId >= TcgWorld_GetPackCount())
        return;

    save->progressFlags |= gymBit;
    save->progressFlags = TcgWorld_UpdateDerivedProgress(save->progressFlags);
    save->unlockedDefaultDecksMask |= (u32)1u << deckIndex;
    count = TcgHns_AddOpenedPackToCollection(packId, cards, ARRAY_COUNT(cards));
    if (count == 0)
        return;

    TcgHns_SetStringToDeckName(gStringVar1, deckIndex);
    TcgHns_SetStringToCardName(gStringVar2, cards[0]);
    TcgHns_SetStringToCardName(gStringVar3, count > 1 ? cards[1] : cards[0]);
    gSpecialVar_Result = TRUE;
}

#endif // IS_HNS
