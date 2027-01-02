#include "global.h"
#include "tcg.h"
#include "tcg_shiny.h"
#include "tcg_wins.h"
#include "tcg_evolution_rewards.h"
#include "tcg_message.h"
#include "item.h"
#include "pokemon.h"
#include "pokedex.h"
#include "data.h"
#include "battle.h"
#include "battle_message.h"
#include "strings.h"
#include "string_util.h"
#include "event_data.h"
#include "sound.h"
#include "constants/battle_string_ids.h"
#include "constants/items.h"
#include "constants/species.h"
#include "constants/songs.h"
#include "constants/tcg_cards.h"
#include "constants/characters.h"
static EWRAM_DATA u8 sTcgWinMilestoneMessage[TCG_WIN_MILESTONE_MSG_LEN];
static EWRAM_DATA u8 sTcgWinMilestoneEndState;
// One evolution-card reward selected at battle end.  It is granted only after
// the post-battle evolution animation completes (or cleared on reset).
static EWRAM_DATA u16 sPendingEvolutionRewardCardId;

static void TcgCollectDeckCard(u16 cardId, u16 *seen, u8 *seenCount)
{
    if (cardId == 0)
        return;
    for (u8 i = 0; i < *seenCount; i++)
        if (seen[i] == cardId)
            return;
    if (*seenCount < DECK_SIZE)
        seen[(*seenCount)++] = cardId;
}

// Debug helper for the overworld debug menu: set every unique card in the
// active TCG deck to the given win total (19/149 lets the next win cross the
// Stage 1/Stage 2 base milestone).
bool8 TcgDebug_SetCurrentDeckWins(u16 wins)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 seen[DECK_SIZE];
    u8 seenCount = 0;
    u8 deckIndex;
    u8 i;

    if (!GameMode_IsTcg() || save == NULL || save->magic != TCG_SAVE_MAGIC)
        return FALSE;
    deckIndex = save->currentDeckIndex;
    if (save->isCurrentDeckDefault)
    {
        if (deckIndex >= MAX_DEFAULT_DECKS)
            return FALSE;
        for (i = 0; i < DECK_SIZE; i++)
            TcgCollectDeckCard(gDefaultDecks[deckIndex].cards[i], seen, &seenCount);
    }
    else
    {
        if (deckIndex >= MAX_CUSTOM_DECKS)
            return FALSE;
        for (i = 0; i < DECK_SIZE; i++)
            TcgCollectDeckCard(TcgCustomDeck_GetCard(&save->customDecks[deckIndex], i),
                               seen, &seenCount);
    }
    if (seenCount == 0)
        return FALSE;
    for (i = 0; i < seenCount; i++)
        TcgSave_SetCardWonCount(seen[i], wins);
    return TRUE;
}

void TcgSave_RecordBattleStats(bool8 won)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 seen[DECK_SIZE];
    struct TcgWinMilestoneCard progress[DECK_SIZE];
    struct TcgWinMilestoneResult result;
    struct TcgEvolutionRewardResult reward;
    const u8 *deckName = NULL;
    u8 seenCount = 0;
    u8 deckIndex;
    u8 i;

    sTcgWinMilestoneMessage[0] = EOS;
    sPendingEvolutionRewardCardId = 0;
    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
    deckIndex = save->currentDeckIndex;
    if (save->isCurrentDeckDefault)
    {
        if (deckIndex >= MAX_DEFAULT_DECKS)
            return;
        deckName = gDefaultDecks[deckIndex].name;
        for (i = 0; i < DECK_SIZE; i++)
            TcgCollectDeckCard(gDefaultDecks[deckIndex].cards[i], seen, &seenCount);
    }
    else
    {
        if (deckIndex >= MAX_CUSTOM_DECKS)
            return;
        deckName = save->customDecks[deckIndex].name;
        for (i = 0; i < DECK_SIZE; i++)
            TcgCollectDeckCard(
                TcgCustomDeck_GetCard(&save->customDecks[deckIndex], i), seen, &seenCount);
    }

    for (i = 0; i < seenCount; i++)
    {
        progress[i].cardId = seen[i];
        progress[i].previousWins = won ? TcgWins_GetEffectiveWins(TcgSave_GetCardWonCount(seen[i])) : 0;
        TcgSave_AddBattleStat(seen[i], won);
        progress[i].newWins = won ? TcgWins_GetEffectiveWins(TcgSave_GetCardWonCount(seen[i])) : 0;
    }
    if (!won || seenCount == 0)
        return;
    if (TcgEvoRewards_SelectForBattle(progress, seenCount, &reward))
        sPendingEvolutionRewardCardId = reward.cardId;
    if (!TcgWins_Evaluate(progress, seenCount, &result))
        return;

    {
        const u8 *cardName = NULL;

        if (result.kind == TCG_WIN_MILESTONE_CARD)
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(result.cardId);
            if (info != NULL)
                cardName = TcgCard_GetName(info);
        }
        TcgWins_BuildMessage(&result, deckName, cardName,
            sTcgWinMilestoneMessage, sizeof(sTcgWinMilestoneMessage));
    }
}

void TcgWinMilestone_ResetBattle(void)
{
    sTcgWinMilestoneMessage[0] = EOS;
    sTcgWinMilestoneEndState = 0;
    sPendingEvolutionRewardCardId = 0;
}

bool8 TcgEvolutionReward_HasPending(void)
{
    return (sPendingEvolutionRewardCardId != 0) ? TRUE : FALSE;
}

// Build the temporary pre-evolution Pokemon in the last party slot (TCG
// fields use at most four slots) and report the target species for the
// evolution animation.  The reward card itself is not added yet.
bool8 TcgEvolutionReward_PrepareScene(u16 *outPostEvoSpecies, u8 *outPartyId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(sPendingEvolutionRewardCardId);
    struct Pokemon *mon;
    u8 nickname[POKEMON_NAME_LENGTH + 1];
    bool32 isShiny;
    u8 partyId = PARTY_SIZE - 1;

    if (sPendingEvolutionRewardCardId == 0)
        return FALSE;
    if (info == NULL
     || info->species == SPECIES_NONE
     || info->preEvoSpecies == SPECIES_NONE
     || info->preEvoSpecies >= NUM_SPECIES)
    {
        sPendingEvolutionRewardCardId = 0;
        return FALSE;
    }

    mon = &gParties[B_TRAINER_PLAYER][partyId];
    ZeroMonData(mon);
    CreateMon(mon, info->preEvoSpecies, 1, 0, (struct OriginalTrainerId){0});
    StringCopyN(nickname, GetSpeciesName(info->preEvoSpecies), POKEMON_NAME_LENGTH);
    nickname[POKEMON_NAME_LENGTH] = EOS;
    SetMonData(mon, MON_DATA_NICKNAME, nickname);

    // The reward card keeps its deterministic shiny identity when obtained;
    // show that identity in the evolution animation as well.
    isShiny = TcgShiny_IsCardShiny(sPendingEvolutionRewardCardId) ? TRUE : FALSE;
    SetMonData(mon, MON_DATA_IS_SHINY, &isShiny);

    if (outPostEvoSpecies != NULL)
        *outPostEvoSpecies = info->species;
    if (outPartyId != NULL)
        *outPartyId = partyId;
    return TRUE;
}

// Capture-style confirmation shown right after the evolution congrats text:
// "<card name> was put away in the <TYPE> POCKET."  The prompt is appended so
// the evolution scene waits for the player like the learned-move message.
const u8 *TcgEvolutionReward_BuildPutAwayMessage(void)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(sPendingEvolutionRewardCardId);
    const u8 *cardName = (info != NULL) ? TcgCard_GetName(info) : NULL;
    enum Pocket pocket;
    u8 *end;

    if (cardName != NULL)
        StringCopy(gStringVar2, cardName);
    else
        StringCopy(gStringVar2, COMPOUND_STRING("Card"));

    pocket = GetTcgCardBagPocket(sPendingEvolutionRewardCardId);
    if (pocket >= POCKETS_COUNT || gPocketNamesStringsTable[pocket] == NULL)
        pocket = POCKET_BINDER_COLORLESS;
    StringCopy(gStringVar3, gPocketNamesStringsTable[pocket]);

    BattleStringExpandPlaceholdersToDisplayedString(
        gBattleStringsTable[STRINGID_TCG_CARD_PUT_AWAY]);
    end = gDisplayedStringBattle + StringLength(gDisplayedStringBattle);
    *end++ = CHAR_PROMPT_CLEAR;
    *end = EOS;
    return gDisplayedStringBattle;
}

// Called once the evolution animation has returned to BattleMainCB2.
void TcgEvolutionReward_Complete(void)
{
    u16 cardId = sPendingEvolutionRewardCardId;

    if (cardId != 0)
        AddCardToBag(cardId, 1);
    ZeroMonData(&gParties[B_TRAINER_PLAYER][PARTY_SIZE - 1]);
    sPendingEvolutionRewardCardId = 0;
}

// Called at the start of HandleEndTurn_BattleWon, before the victory script
// prints "You defeated ...!" / prize money.  Returns TRUE while the milestone
// message and its level-up fanfare must still finish displaying.
bool8 TcgWinMilestone_BeginBattleWon(void)
{
    if (sTcgWinMilestoneEndState == 0)
    {
        // Let the final KO narration drain first so the milestone line does
        // not pre-empt queued battle text or play its fanfare early.
        if (TcgMessage_IsBusy())
            return TRUE;

        sTcgWinMilestoneEndState = 2;
        TcgSave_RecordBattleStats(TRUE);
        if (sTcgWinMilestoneMessage[0] != EOS)
        {
            TcgUi_ShowMessage(B_WIN_MSG, sTcgWinMilestoneMessage);
            PlayFanfare(MUS_LEVEL_UP);
            sTcgWinMilestoneMessage[0] = EOS;
            sTcgWinMilestoneEndState = 1;
            return TRUE;
        }
    }
    else if (sTcgWinMilestoneEndState == 1)
    {
        // Like a level-up message, wait for both the text and fanfare before
        // returning to the victory sequence.
        if (!IsFanfareTaskInactive() || TcgMessage_IsBusy())
            return TRUE;
        sTcgWinMilestoneEndState = 2;
    }
    return FALSE;
}

// Called once when the TCG battle is finishing (non-win outcomes record their
// loss/usage here; wins were already recorded before the victory script).
bool8 TcgWinMilestone_BeginBattleEnd(bool8 completed, bool8 won)
{
    if (sTcgWinMilestoneEndState == 0)
    {
        sTcgWinMilestoneEndState = 2;
        if (completed)
            TcgSave_RecordBattleStats(won);
    }
    return FALSE;
}

static bool8 IsValidTcgDexSpecies(u16 species)
{
    return species != SPECIES_NONE
        && species < NUM_SPECIES
        && species != SPECIES_EGG;
}

static void TcgPokedex_MarkSpecies(u16 species, bool8 owned)
{
    enum NationalDexOrder dexNum;

    if (!IsValidTcgDexSpecies(species))
        return;

    dexNum = SpeciesToNationalPokedexNum(species);
    if (dexNum == 0 || dexNum > NATIONAL_DEX_COUNT)
        return;

    GetSetPokedexFlag(dexNum, FLAG_SET_SEEN);
    if (owned)
        GetSetPokedexFlag(dexNum, FLAG_SET_CAUGHT);
}

// Mark a card's real species as seen. Placeholder cards such as Clefairy Doll
// and Mysterious Fossil have SPECIES_NONE and are ignored.
void TcgPokedex_MarkSeenCard(u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    if (info != NULL)
        TcgPokedex_MarkSpecies(info->species, FALSE);
}

// Mark a card's real species as seen and owned. Used whenever the player
// actually obtains a Pokemon card in the collection.
void TcgPokedex_MarkOwnedCard(u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    if (info != NULL)
        TcgPokedex_MarkSpecies(info->species, TRUE);
}

// Rebuild the TCG owned/caught flags from the player's collection only.
// Deck recipes (current, default/unlocked or custom), rival battle sightings
// and TCG field cards are never ownership: seeing a rival Pokemon sets SEEN
// only and must never set CAUGHT. Clearing and rebuilding also heals stale
// false caught flags left by older sync paths, while preserving SEEN.
void SyncTcgPokedexFlags(void)
{
    if (!GameMode_IsTcg() || gSaveBlock1Ptr == NULL)
        return;

    for (u32 i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->dexCaught); i++)
        gSaveBlock1Ptr->dexCaught[i] = 0;

    for (u32 cid = 1; cid <= gTcgCardCount; cid++)
    {
        if (TcgSave_GetCardCount((u16)cid) > 0)
            TcgPokedex_MarkOwnedCard((u16)cid);
    }
}

