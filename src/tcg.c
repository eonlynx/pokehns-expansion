#include "global.h"
#include "tcg.h"
#include "tcg_shiny.h"
#include "tcg_world.h"
#include "tcg_wins.h"
#include "tcg_mon.h"
#include "tcg_hand.h"
#include "tcg_field.h"
#include "tcg_turn.h"
#include "tcg_message.h"
#include "tcg_visual.h"
#include "tcg_attack_rules.h"
#include "tcg_challenges.h"
#include "tcg_evolution_rewards.h"
#include "challenge_menu.h"
#include "randomizer.h"
#include "tcg_bench_ui.h"
#include "item.h"
#include "main.h"
#include "pokemon.h"
#include "pokedex.h"
#include "data.h"
#include "battle.h"
#include "battle_main.h"
#include "battle_gfx_sfx_util.h"
#include "battle_interface.h"
#include "tcg_battle_ui.h"
#include "party_menu.h"
#include "sprite.h"
#include "battle_message.h"
#include "battle_scripts.h"
#include "strings.h"
#include "constants/battle_anim.h"
#include "constants/battle_string_ids.h"
#include "battle_util.h"
#include "battle_setup.h"
#include "move.h"
#include "text.h"
#include "random.h"
#include "event_data.h"
#include "pokemon_storage_system.h"
#include "string_util.h"
#include "constants/items.h"
#include "constants/species.h"
#include "constants/moves.h"
#include "constants/tcg_cards.h"
#include "constants/battle.h"
#include "constants/trainers.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/characters.h"
#include "constants/songs.h"
#include "sound.h"

#include "data/tcg_cards.h"
#include "data/tcg_decks.h"
#if IS_HNS
#include "data/trainer_tcg_decks_hns.h"
#endif
#if !IS_HNS
#include "data/trainer_tcg_decks.h"
#include "data/trainer_variant_decks.h"
#endif

STATIC_ASSERT(TCG_DEFAULT_DECK_PAGE_SIZE == TOTAL_BOXES_COUNT, DefaultDeckPageMatchesBoxes);

EWRAM_DATA struct TcgBattleState gTcgBattleState = {0};

u32 TcgChallenges_GetRandomizerSeed(void)
{
    return GetRandomizerSeed();
}

static EWRAM_DATA u8 sTcgDefeatedWildName[POKEMON_NAME_LENGTH + 1];
static EWRAM_DATA bool8 sTcgWildVictoryShown;
static EWRAM_DATA u8 sTcgWinMilestoneMessage[TCG_WIN_MILESTONE_MSG_LEN];
static EWRAM_DATA u8 sTcgWinMilestoneEndState;
// One evolution-card reward selected at battle end.  It is granted only after
// the post-battle evolution animation completes (or cleared on reset).
static EWRAM_DATA u16 sPendingEvolutionRewardCardId;

static bool8 TcgBuildRandomPoolDeck(u32 salt, struct TcgDeck *dest, bool8 applyRandomizerFilters);
static u16 GetFallbackWildCardId(u16 species);
static u16 TcgDeckLeadSpecies(const struct TcgDeck *deck);
static struct Pokemon *TcgPowerParty(u8 side);
static bool8 TcgPowerBenchAlive(u8 side);
static u8 TcgPowerHandCount(u8 side);
static u8 TcgPowerDeckCount(u8 side);

// Phase 4 ports the dedicated TCG Trainer/Power animations. Until then these
// names resolve to the closest existing general animations in this tree.
#ifndef B_ANIM_HELD_ITEM_BERRY
#define B_ANIM_HELD_ITEM_BERRY B_ANIM_HELD_ITEM_EFFECT
#endif
#ifndef B_ANIM_PROTECTED_ITSELF
#define B_ANIM_PROTECTED_ITSELF B_ANIM_STATS_CHANGE
#endif

const struct TcgCardInfo *GetTcgCardInfo(u16 cardId)
{
    if (cardId == 0 || cardId > gTcgCardCount)
        return NULL;
    return &gTcgCards[cardId];
}

bool8 Tcg_IsWildBattle(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TCG)
        && !(gBattleTypeFlags & BATTLE_TYPE_TRAINER);
}

const struct TcgCardInfo *GetTcgTrainerCardForItem(u16 itemId)
{
    for (u16 cardId = 1; cardId <= gTcgCardCount; cardId++)
    {
        const struct TcgCardInfo *info = &gTcgCards[cardId];
        if (info->equivItemId != itemId)
            continue;
        if (info->cardType == CARD_TYPE_TRAINER_ITEM
         || info->cardType == CARD_TYPE_TRAINER_SUPPORTER)
            return info;
    }
    return NULL;
}

bool8 TcgCard_IsItemPokemon(const struct TcgCardInfo *info)
{
    return info != NULL
        && info->cardType == CARD_TYPE_POKEMON_BASIC
        && info->species == SPECIES_NONE;
}

bool8 TcgCard_IsTrainerLike(const struct TcgCardInfo *info)
{
    return info != NULL
        && (info->cardType == CARD_TYPE_TRAINER_ITEM
         || info->cardType == CARD_TYPE_TRAINER_SUPPORTER
         || TcgCard_IsItemPokemon(info));
}

const u8 *TcgCard_GetMoveName(const struct TcgCardInfo *info, u8 slot)
{
    u16 move = TcgChallenges_GetAttackMove(info, slot);
    const u8 *name = TcgChallenges_GetAttackName(info, slot);

    if (move == MOVE_NONE)
        return NULL;
    if (name != NULL && name[0] != EOS)
        return name;
    return GetMoveName(move);
}

static bool8 TcgCardUsesEnergyType(const struct TcgCardInfo *info, u8 type)
{
    const struct TcgAttackCost *move1 = TcgChallenges_GetAttackCost(info, 0);
    const struct TcgAttackCost *move2 = TcgChallenges_GetAttackCost(info, 1);

    return (move1 != NULL && move1->energyCount[type] > 0)
        || (move2 != NULL && move2->energyCount[type] > 0);
}

static u32 TcgWrapMemoPiece(u8 *dst, const u8 *src, u32 maxWidthPx, u32 fontId)
{
    u8 line[64];
    u8 word[64];
    u8 candidate[128];
    u8 *out = dst;
    u32 lines = 0;

    line[0] = EOS;
    while (*src != EOS)
    {
        u32 wordLen = 0;

        while (*src == CHAR_SPACE)
            src++;
        if (*src == EOS)
            break;
        while (*src != EOS && *src != CHAR_SPACE && wordLen < ARRAY_COUNT(word) - 1)
            word[wordLen++] = *src++;
        word[wordLen] = EOS;

        if (line[0] == EOS)
        {
            StringCopy(line, word);
        }
        else
        {
            StringCopy(candidate, line);
            StringAppend(candidate, COMPOUND_STRING(" "));
            StringAppend(candidate, word);
            if (GetStringWidth(fontId, candidate, 0) > maxWidthPx)
            {
                StringCopy(out, line);
                out += StringLength(out);
                *out++ = CHAR_NEWLINE;
                lines++;
                StringCopy(line, word);
            }
            else
            {
                StringCopy(line, candidate);
            }
        }
    }
    if (line[0] != EOS)
    {
        StringCopy(out, line);
        out += StringLength(out);
        lines++;
    }
    *out = EOS;
    return lines;
}

static u32 TcgWrapMemoVariant(u8 *dst, const u8 *ability, const u8 *moves, u32 maxWidthPx, u32 fontId, bool8 join)
{
    u8 joined[160];
    u8 wrappedAbility[160];
    u8 wrappedMoves[192];
    u8 *out = dst;
    u32 lines;

    if (join)
    {
        StringCopy(joined, ability);
        StringAppend(joined, COMPOUND_STRING(" "));
        StringAppend(joined, moves);
        return TcgWrapMemoPiece(dst, joined, maxWidthPx, fontId);
    }

    lines = TcgWrapMemoPiece(wrappedAbility, ability, maxWidthPx, fontId);
    lines += TcgWrapMemoPiece(wrappedMoves, moves, maxWidthPx, fontId);
    StringCopy(out, wrappedAbility);
    out += StringLength(out);
    *out++ = CHAR_NEWLINE;
    StringCopy(out, wrappedMoves);
    return lines;
}

void TcgCard_BuildMemoText(const struct TcgCardInfo *info, u8 *dst, u32 maxWidthPx)
{
    const u8 *move1 = TcgCard_GetMoveName(info, 0);
    const u8 *move2 = TcgCard_GetMoveName(info, 1);
    u8 ability[64];
    u8 moves[96];
    u8 body[192];

    if (TcgChallenges_GetCardPowerId(info) != 0 && TcgChallenges_GetCardPowerName(info) != NULL && TcgChallenges_GetCardPowerName(info)[0] != EOS)
    {
        StringCopy(ability, COMPOUND_STRING("Ability: "));
        StringAppend(ability, TcgChallenges_GetCardPowerName(info));
        StringAppend(ability, COMPOUND_STRING("."));
    }
    else
    {
        StringCopy(ability, COMPOUND_STRING("No ability."));
    }

    if (move1 == NULL)
    {
        StringCopy(moves, COMPOUND_STRING("Moves: None."));
    }
    else
    {
        StringCopy(moves, COMPOUND_STRING("Moves: "));
        StringAppend(moves, move1);
        if (move2 != NULL)
        {
            StringAppend(moves, COMPOUND_STRING(" and "));
            StringAppend(moves, move2);
        }
        StringAppend(moves, COMPOUND_STRING("."));
    }

    // Keep both the Summary memo and Bag description within three lines.
    // First try the normal font with the Ability/Moves blocks kept separate,
    // then allow the blocks to share a line (Ability/Moves words reflow
    // continuously) before falling back to a narrower font. This lets cards
    // such as Metapod's "GREEN SHIELD / MYSTERIOUS POWDER" stay in the normal
    // font by using the full width of every row.
    if (TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NORMAL, FALSE) <= 3)
    {
        StringCopy(dst, body);
    }
    else if (TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NORMAL, TRUE) <= 3)
    {
        StringCopy(dst, body);
    }
    else if (TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NARROW, FALSE) <= 3)
    {
        StringCopy(dst, COMPOUND_STRING("{FONT_NARROW}"));
        StringAppend(dst, body);
    }
    else if (TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NARROW, TRUE) <= 3)
    {
        StringCopy(dst, COMPOUND_STRING("{FONT_NARROW}"));
        StringAppend(dst, body);
    }
    else
    {
        TcgWrapMemoVariant(body, ability, moves, maxWidthPx, FONT_NARROWER, TRUE);
        StringCopy(dst, COMPOUND_STRING("{FONT_NARROWER}"));
        StringAppend(dst, body);
    }
}

u8 *TcgFormatCardNumber(u16 cardId, u8 *dest)
{
    // Callers prepend the {No} glyph, so the separating space belongs before
    // the two-letter expansion code: "No BE01", never "NoBE 01".
    u8 *end = dest + 1;

    *dest = CHAR_SPACE;
    return TcgFormatCardCode(cardId, end);
}

u8 *TcgFormatCardCode(u16 cardId, u8 *dest)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    u8 first, second;

    if (info == NULL)
    {
        dest[0] = CHAR_HYPHEN;
        dest[1] = CHAR_HYPHEN;
        dest[2] = CHAR_HYPHEN;
        dest[3] = CHAR_HYPHEN;
        dest[4] = EOS;
        return dest + 4;
    }
    switch (info->setCode)
    {
    case 'A': first = 'A'; second = 'M'; break; // Ambition
    case 'B': first = 'B'; second = 'E'; break; // Beginning
    case 'F': first = 'F'; second = 'O'; break; // Fossil
    case 'L': first = 'L'; second = 'E'; break; // Legendary
    case 'P': first = 'P'; second = 'S'; break; // Psychic
    case 'R': first = 'R'; second = 'O'; break; // Rocket
    case 'S': first = 'S'; second = 'K'; break; // Sky Flying
    case 'M': first = 'P'; second = 'R'; break; // Promo
    case 'X': first = 'X'; second = 'S'; break; // Species surrogates
    case 'Y': first = 'Y'; second = 'S'; break;
    case 'Z': first = 'Z'; second = 'S'; break;
    default:  first = 0;   second = 0;   break;
    }
    *dest++ = EXT_CTRL_CODE_BEGIN;
    *dest++ = EXT_CTRL_CODE_TCG_PREFIX;
    if (first >= 'A' && first <= 'Z' && second >= 'A' && second <= 'Z')
    {
        *dest++ = CHAR_A + (first - 'A');
        *dest++ = CHAR_A + (second - 'A');
    }
    else
    {
        *dest++ = CHAR_QUESTION_MARK;
        *dest++ = CHAR_QUESTION_MARK;
    }
    *dest++ = EXT_CTRL_CODE_BEGIN;
    *dest++ = EXT_CTRL_CODE_TCG_PREFIX_END;
    dest = ConvertIntToDecimalStringN(dest, info->setNumber, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest = EOS;
    return dest;
}

u8 *TcgFormatCardCodeName(u16 cardId, u8 *dest)
{
    static const u8 sFallbackCardName[] = _("Card");
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *name;
    u8 *end;

    if (info == NULL)
        return StringCopy(dest, sFallbackCardName);
    end = TcgFormatCardCode(cardId, dest);
    name = TcgCard_GetName(info);
    if (name == NULL)
        name = sFallbackCardName;
    *end++ = CHAR_SPACE;
    StringCopy(end, name);
    return end + StringLength(end);
}

u16 GetMonCardId(const struct Pokemon *mon)
{
    return (u16)(GetMonData((struct Pokemon *)mon, MON_DATA_EXP) & 0xFFFF);
}

void SetMonCardId(struct Pokemon *mon, u16 cardId)
{
    u32 val = cardId;
    SetMonData(mon, MON_DATA_EXP, &val);
}

void TcgCard_SetHp(struct Pokemon *mon, u16 hp)
{
    u16 oldHp;

    if (mon == NULL)
        return;
    oldHp = GetMonData(mon, MON_DATA_HP);
    if (oldHp == hp)
        return;
    SetMonData(mon, MON_DATA_HP, &hp);
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
        TcgHpAnim_OnMonHpChanged(mon, oldHp, hp);
}

void TcgCard_Heal(struct Pokemon *mon, u16 amount)
{
    u16 maxHp, hp;

    if (mon == NULL)
        return;
    maxHp = GetMonData(mon, MON_DATA_MAX_HP);
    hp = GetMonData(mon, MON_DATA_HP);
    hp = (hp + amount > maxHp) ? maxHp : hp + amount;
    TcgCard_SetHp(mon, hp);
}

void TcgCard_Damage(struct Pokemon *mon, u16 amount)
{
    u16 hp;

    if (mon == NULL)
        return;
    hp = GetMonData(mon, MON_DATA_HP);
    hp = (hp > amount) ? hp - amount : 0;
    TcgCard_SetHp(mon, hp);
}

u16 GetCardIdFromItemId(u16 itemId)
{
    if (itemId == ITEM_NONE)
        return 0;

    // The card table is the single source of truth for the ranked 1:1
    // overworld item -> Trainer card assignment.
    for (u16 i = 1; i <= gTcgCardCount; i++)
    {
        if (gTcgCards[i].equivItemId == itemId)
            return i;
    }

    return 0;
}

u16 GetCardQuantityInBag(u16 cardId)
{
    return TcgSave_GetCardCount(cardId);
}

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

void TcgChallenge_ApplyNuzlockeLosses(void)
{
    struct ChallengeSettings *cs;

    if (!Tcg_IsModeEnabled())
        return;
    cs = &gSaveBlock3Ptr->challengeSettings;
    if (!cs->tx_Challenges_Nuzlocke && !cs->tx_Nuzlocke_EasyMode)
        return;

    for (u8 i = 0; i < gTcgBattleState.knockedOutPlayerCardCount; i++)
    {
        u16 cardId = gTcgBattleState.knockedOutPlayerCards[i];
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
        u16 count;
        u16 remaining;

        if (info == NULL || info->species == SPECIES_NONE)
            continue;
        count = TcgSave_GetCardCount(cardId);
        remaining = TcgChallenges_GetPostKnockOutCardCount(
            count, cs->tx_Nuzlocke_Deletion != 0);
        if (remaining != count)
            TcgSave_SetCardCount(cardId, remaining);
    }
}

void TcgChallenge_ApplyMirrorThief(void)
{
    struct ChallengeSettings *cs;
    struct TcgSaveData *save;
    struct TcgDeck deck;
    u8 freeSlot = 0xFF;

    if (!Tcg_IsModeEnabled()
     || !(gBattleTypeFlags & BATTLE_TYPE_TRAINER)
     || gBattleOutcome != B_OUTCOME_WON)
        return;
    cs = &gSaveBlock3Ptr->challengeSettings;
    if (!cs->tx_Challenges_Mirror || !cs->tx_Challenges_Mirror_Thief)
        return;
    save = TcgSave_Get();
    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;

    BuildTemporaryTrainerDeck(gTcgBattleState.opponentTrainerId, &deck);

    // The stolen recipe must be a usable custom deck, so grant any missing
    // collection copies (normally at most two per card).
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cid = deck.cards[i];
        u16 needed = 0;
        u16 owned;

        if (cid == 0)
            continue;
        for (u32 j = 0; j < DECK_SIZE; j++)
            if (deck.cards[j] == cid)
                needed++;
        owned = TcgSave_GetCardCount(cid);
        if (owned < needed)
            AddCardToBag(cid, needed - owned);
    }

    for (u8 slot = 0; slot < MAX_CUSTOM_DECKS; slot++)
    {
        bool8 empty = TRUE;
        for (u32 i = 0; i < DECK_SIZE; i++)
        {
            if (TcgCustomDeck_GetCard(&save->customDecks[slot], i) != 0)
            {
                empty = FALSE;
                break;
            }
        }
        if (empty)
        {
            freeSlot = slot;
            break;
        }
    }
    if (freeSlot == 0xFF)
        return;

    save->customDecks[freeSlot].wallpaper = deck.wallpaper;
    {
        u8 nameLen = 0;
        while (nameLen < TCG_DECK_NAME_LENGTH
            && deck.name[nameLen] != EOS
            && deck.name[nameLen] != 0)
        {
            save->customDecks[freeSlot].name[nameLen] = deck.name[nameLen];
            nameLen++;
        }
        save->customDecks[freeSlot].name[nameLen] = EOS;
    }
    for (u32 i = 0; i < DECK_SIZE; i++)
        TcgCustomDeck_SetCard(&save->customDecks[freeSlot], i, deck.cards[i]);
    // Select the stolen recipe only when it is legal under the player's
    // current challenge rules; it still remains saved for later repair.
    if (ValidateCustomDeck(&save->customDecks[freeSlot]))
    {
        save->isCurrentDeckDefault = FALSE;
        save->currentDeckIndex = freeSlot;
    }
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

    if (!Tcg_IsModeEnabled() || save == NULL || save->magic != TCG_SAVE_MAGIC)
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
        progress[i].previousWins = won ? TcgSave_GetCardWonCount(seen[i]) : 0;
        TcgSave_AddBattleStat(seen[i], won);
        progress[i].newWins = won ? TcgSave_GetCardWonCount(seen[i]) : 0;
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
    if (!Tcg_IsModeEnabled() || gSaveBlock1Ptr == NULL)
        return;

    for (u32 i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->dexCaught); i++)
        gSaveBlock1Ptr->dexCaught[i] = 0;

    for (u32 cid = 1; cid <= gTcgCardCount; cid++)
    {
        if (TcgSave_GetCardCount((u16)cid) > 0)
            TcgPokedex_MarkOwnedCard((u16)cid);
    }
}

u16 CountCardIdInDeck(const struct TcgDeck *deck, u16 cardId)
{
    if (!deck || cardId == 0)
        return 0;

    u16 count = 0;
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        if (deck->cards[i] == cardId)
            count++;
    }
    return count;
}

static bool8 TcgChallengeCardAllowedInDeck(const struct TcgCardInfo *info)
{
    struct ChallengeSettings *cs = &gSaveBlock3Ptr->challengeSettings;

    if (!Tcg_IsModeEnabled() || info == NULL || info->species == SPECIES_NONE)
        return TRUE;

    // FRONTIER BANS (BAN is stored as 0, matching the non-TCG option polarity).
    if (cs->tx_Features_FrontierBans == 0
     && gSpeciesInfo[GET_BASE_SPECIES_ID(info->species)].isFrontierBanned)
        return FALSE;

    // ONE TYPE ONLY applies to every Pokemon card in the recipe; Trainers stay
    // legal because they have no species.
    if (IsOneTypeChallengeActive()
     && !DoesSpeciesPassOneTypeChallenge(info->species))
        return FALSE;

    return TRUE;
}

static bool8 ValidateDeckCards(const u16 *cards)
{
    if (cards == NULL)
        return FALSE;

    u16 totalCards = 0;
    bool8 hasBasic = FALSE;

    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cid = cards[i];
        if (cid != 0)
        {
            totalCards++;
            const struct TcgCardInfo *info = GetTcgCardInfo(cid);
            if (info && info->cardType == CARD_TYPE_POKEMON_BASIC)
            {
                // TCG Pocket: Fossils are items that become basics on field, but DO NOT count as valid basic for deck building or opening hand
                if (info->species != SPECIES_NONE && cid != CARD_MYSTERIOUS_FOSSIL)
                    hasBasic = TRUE;
            }
        }
    }

    // Condition 1: Exactly 20 cards
    if (totalCards != DECK_SIZE)
        return FALSE;

    // Condition 2: Has at least 1 Basic Pokémon
    if (!hasBasic)
        return FALSE;

    // Condition 3 & 4: Sufficient bag quantity and Max 2 copies per species/name
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cid = cards[i];
        if (cid == 0)
            continue;

        const struct TcgCardInfo *info = GetTcgCardInfo(cid);
        if (!info)
            return FALSE;
        if (!TcgChallengeCardAllowedInDeck(info))
            return FALSE;

        // Check bag quantity
        u16 countInDeck = 0;
        for (u32 j = 0; j < DECK_SIZE; j++)
        {
            if (cards[j] == cid)
                countInDeck++;
        }
        if (countInDeck > GetCardQuantityInBag(cid))
            return FALSE;

        // Max 2 copies of the same card, including Trainer Item/Supporter cards.
        if (countInDeck > 2)
            return FALSE;

        // Check max 2 per species
        if (info->species != SPECIES_NONE)
        {
            u16 speciesCount = 0;
            for (u32 j = 0; j < DECK_SIZE; j++)
            {
                const struct TcgCardInfo *otherInfo = GetTcgCardInfo(cards[j]);
                if (otherInfo && otherInfo->species == info->species)
                    speciesCount++;
            }
            if (speciesCount > 2)
                return FALSE;
        }
    }

    // Condition 5: Evolution integrity. A Stage 1 needs its Basic pre-evolution
    // in the deck; a Stage 2 needs a Stage 1 of the required species and that
    // Stage 1's Basic. This mirrors tools/validate_all_decks.py.
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(cards[i]);
        bool8 hasBasic = FALSE;
        bool8 hasStage1 = FALSE;

        if (info == NULL)
            continue;

        if (info->cardType == CARD_TYPE_POKEMON_STAGE1)
        {
            for (u32 j = 0; j < DECK_SIZE; j++)
            {
                const struct TcgCardInfo *preInfo = GetTcgCardInfo(cards[j]);
                if (TcgChallenges_IsEvolutionMatch(preInfo, info))
                {
                    hasBasic = TRUE;
                    break;
                }
            }
            if (!hasBasic)
                return FALSE;
        }
        else if (info->cardType == CARD_TYPE_POKEMON_STAGE2)
        {
            for (u32 j = 0; j < DECK_SIZE; j++)
            {
                const struct TcgCardInfo *stage1Info = GetTcgCardInfo(cards[j]);
                if (!TcgChallenges_IsEvolutionMatch(stage1Info, info))
                    continue;

                hasStage1 = TRUE;
                for (u32 k = 0; k < DECK_SIZE; k++)
                {
                    const struct TcgCardInfo *basicInfo = GetTcgCardInfo(cards[k]);
                    if (TcgChallenges_IsEvolutionMatch(basicInfo, stage1Info))
                    {
                        hasBasic = TRUE;
                        break;
                    }
                }
                break;
            }
            if (!hasStage1 || !hasBasic)
                return FALSE;
        }
    }

    return TRUE;
}

bool8 ValidateDeck(const struct TcgDeck *deck)
{
    return deck != NULL && ValidateDeckCards(deck->cards);
}

bool8 ValidateCustomDeck(const struct TcgCustomDeck *deck)
{
    u16 cards[DECK_SIZE];
    u32 i;

    if (deck == NULL)
        return FALSE;
    for (i = 0; i < DECK_SIZE; i++)
        cards[i] = TcgCustomDeck_GetCard(deck, i);
    return ValidateDeckCards(cards);
}

bool8 ValidateDefaultDeck(const struct TcgDefaultDeck *deck)
{
    struct TcgDeck temp;

    if (deck == NULL)
        return FALSE;

    memcpy(temp.cards, deck->cards, sizeof(temp.cards));
    return ValidateDeck(&temp);
}

bool8 Tcg_CurrentDeckIsValid(void)
{
    struct TcgSaveData *save = TcgSave_Get();

    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return FALSE;
    if (save->isCurrentDeckDefault)
    {
        if (save->currentDeckIndex >= MAX_DEFAULT_DECKS)
            return FALSE;
        return ValidateDefaultDeck(&gDefaultDecks[save->currentDeckIndex]);
    }
    if (save->currentDeckIndex >= MAX_CUSTOM_DECKS)
        return FALSE;
    return ValidateCustomDeck(&save->customDecks[save->currentDeckIndex]);
}

u16 GetCardIdFromSpecies(u16 species)
{
    if (species == SPECIES_NONE)
        return 0;

    u16 fallbackId = 0;
    for (u16 i = 1; i <= gTcgCardCount; i++)
    {
        if (gTcgCards[i].species == species)
        {
            if (gTcgCards[i].cardType == CARD_TYPE_POKEMON_BASIC)
                return i;
            if (fallbackId == 0)
                fallbackId = i;
        }
    }
    return fallbackId;
}

u16 TcgWild_ConvertEnemyToCard(struct Pokemon *mon)
{
    u16 wildSpecies;
    u16 wildHeldItem;
    u16 cardId;

    if (mon == NULL)
        return 0;
    wildSpecies = GetMonData(mon, MON_DATA_SPECIES);
    if (wildSpecies == SPECIES_NONE)
        return 0;

    wildHeldItem = GetMonData(mon, MON_DATA_HELD_ITEM);
    cardId = GetRandomCardIdFromSpecies(wildSpecies);
    if (cardId == 0)
        cardId = GetFallbackWildCardId(wildSpecies);
    if (cardId == 0)
        return 0;

    CreateTempMonFromCardIdWild(mon, cardId);
    if (wildHeldItem != ITEM_NONE)
        SetMonData(mon, MON_DATA_HELD_ITEM, &wildHeldItem);
    return cardId;
}

// SetNuzlockeChecks() runs before battle startup and needs the converted card
// so Shiny Clause can inspect the deterministic TCG shiny state.
static EWRAM_DATA u16 sTcgPreparedEnemyCardId;

void TcgWild_PrepareEnemyForNuzlocke(void)
{
    if (!Tcg_IsModeEnabled())
        return;
    sTcgPreparedEnemyCardId = TcgWild_ConvertEnemyToCard(&gEnemyParty[0]);
}

// Convert the wild enemy before BattleInitAllSprites paints the healthbox.
// Doing it in BattleStartClearSetData/InitTcgBattleState was too late: the
// initial healthbox read the RPG EXP as a card ID (showing "----" for wild
// battles) and treated the unconverted Safari mon as a gendered vanilla mon.
void TcgWild_PrepareEnemyForBattle(void)
{
    if (!Tcg_IsModeEnabled())
        return;
    if ((gBattleTypeFlags & BATTLE_TYPE_SAFARI)
     || ((gBattleTypeFlags & BATTLE_TYPE_TCG)
      && !(gBattleTypeFlags & BATTLE_TYPE_TRAINER)))
    {
        if (sTcgPreparedEnemyCardId != 0
         && GetMonCardId(&gEnemyParty[0]) == sTcgPreparedEnemyCardId
         && TcgMon_IsCardMon(&gEnemyParty[0]))
        {
            sTcgPreparedEnemyCardId = 0;
            return;
        }
        sTcgPreparedEnemyCardId = 0;
        TcgWild_ConvertEnemyToCard(&gEnemyParty[0]);
    }
}

u16 GetRandomCardIdFromSpecies(u16 species)
{
    u32 totalWeight = 0;
    u32 roll;
    u16 i;

    if (species == SPECIES_NONE)
        return 0;

    for (i = 1; i <= gTcgCardCount; i++)
    {
        if (gTcgCards[i].species == species)
            totalWeight += TcgShiny_GetCardWeight(i);
    }

    if (totalWeight == 0)
        return GetCardIdFromSpecies(species);

    roll = Random() % totalWeight;
    for (i = 1; i <= gTcgCardCount; i++)
    {
        u16 weight;

        if (gTcgCards[i].species != species)
            continue;
        weight = TcgShiny_GetCardWeight(i);
        if (weight == 0)
            continue;
        if (roll < weight)
            return i;
        roll -= weight;
    }

    return GetCardIdFromSpecies(species);
}

// Safety net for any uncarded species outside the explicit fallback table:
// choose a same-type Basic card so the encounter still uses a legal card.
static u16 GetFallbackWildCardId(u16 species)
{
    enum Type type = (species < NUM_SPECIES) ? GetSpeciesType(species, 0) : TYPE_NORMAL;
    u16 anyBasic = 0;

    for (u16 i = 1; i <= gTcgCardCount; i++)
    {
        const struct TcgCardInfo *info = &gTcgCards[i];

        if (info->cardType != CARD_TYPE_POKEMON_BASIC || info->encounterWeight == 0)
            continue;
        if (anyBasic == 0)
            anyBasic = i;
        if (info->species != SPECIES_NONE && GetSpeciesType(info->species, 0) == type)
            return i;
    }
    return anyBasic;
}

// Resolve a vanilla party species to the Basic Pokémon of its TCG evolution
// line. A Basic species resolves to itself; Stage 1/2 species walk backwards
// through preEvoSpecies (Ivysaur -> Bulbasaur, Alakazam -> Abra, etc.).
static u16 ResolveVanillaBasicSpecies(u16 species)
{
    u8 depth;

    if (species == SPECIES_NONE)
        return SPECIES_NONE;

    for (depth = 0; depth < 3; depth++)
    {
        u16 cardId = GetCardIdFromSpecies(species);
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

        if (info == NULL)
            return SPECIES_NONE;
        if (info->cardType == CARD_TYPE_POKEMON_BASIC)
            return info->species;
        if (info->preEvoSpecies == SPECIES_NONE || info->preEvoSpecies == species)
            return SPECIES_NONE;
        species = info->preEvoSpecies;
    }
    return SPECIES_NONE;
}

static u16 GetStarterSpeciesForDeck(u8 deckIndex)
{
    switch (deckIndex)
    {
    case DEFAULT_DECK_BULBASAUR:
        return SPECIES_BULBASAUR;
    case DEFAULT_DECK_SQUIRTLE:
        return SPECIES_SQUIRTLE;
    case DEFAULT_DECK_CHARMANDER:
        return SPECIES_CHARMANDER;
    default:
        return SPECIES_NONE;
    }
}

// Return the persistent TCG follower species. TCG mode does not keep an RPG
// party, so the overworld follower reads this saved value instead.
u16 GetTcgFollowerSpecies(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL)
        return SPECIES_NONE;

    u16 species = save->tcgFollowerSpecies;

    // Reject empty slots and invalid species IDs.
    if (species != SPECIES_NONE && species < NUM_SPECIES)
        return species;

    return SPECIES_NONE;
}

void SetTcgFollowerSpecies(u16 species)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL)
        return;
    if (species >= NUM_SPECIES)
        species = SPECIES_NONE;
    save->tcgFollowerSpecies = species;
}

// Build a valid temporary party mon for the persistent TCG follower. TCG mode
// keeps gPlayerParty empty, but follower interaction code still needs mon data
// (friendship, HP, status, Ability and types) to pick messages and effects.
bool8 GetTcgFollowerMon(struct Pokemon *mon)
{
    u16 species = GetTcgFollowerSpecies();
    u16 hp;

    if (species == SPECIES_NONE)
        return FALSE;

    CreateMonWithIVs(mon, species, 1, 0, (struct OriginalTrainerId){0}, 15);
    hp = mon->maxHP;
    TcgCard_SetHp(mon, hp);
    mon->box.isBadEgg = FALSE;
    mon->box.isEgg = FALSE;
    return TRUE;
}

void GiveStarterDeck(u8 starterNum)
{
    u8 deckIndex;
#if IS_HNS
    // HnS: 0 Chikorita -> Bulbasaur/Grass, 1 Cyndaquil -> Charmander/Fire,
    // 2 Totodile -> Squirtle/Water. VAR_STARTER_MON is left untouched.
    deckIndex = TcgWorld_HnsStarterDeckIndex(starterNum);
#else
    // FireRed PLAYER_STARTER_NUM / VAR_STARTER_MON:
    // 0 = Bulbasaur, 1 = Squirtle, 2 = Charmander.
    if (starterNum == 0)
        deckIndex = DEFAULT_DECK_BULBASAUR;
    else if (starterNum == 1)
        deckIndex = DEFAULT_DECK_SQUIRTLE;
    else
        deckIndex = DEFAULT_DECK_CHARMANDER;
#endif

    if (Tcg_IsModeEnabled()
     && (gSaveBlock3Ptr->challengeSettings.tx_Random_Starter
      || IsOneTypeChallengeActive()))
    {
        struct TcgDeck randomDeck;
        bool8 randomizerFilters = gSaveBlock3Ptr->challengeSettings.tx_Random_Starter != 0;

        if (TcgBuildRandomPoolDeck(0x100u + starterNum, &randomDeck, randomizerFilters))
        {
            struct TcgSaveData *save = TcgSave_Get();
            u8 nameLen = 0;

            save->isCurrentDeckDefault = FALSE;
            save->currentDeckIndex = 0;
            for (u32 i = 0; i < TCG_QUICK_SWAP_SLOTS; i++)
                save->quickSwapDecks[i] = 0;
            save->quickSwapDecks[0] = TcgQuickSwap_EncodeDeck(FALSE, 0);

            save->customDecks[0].wallpaper = randomDeck.wallpaper;
            while (nameLen < TCG_DECK_NAME_LENGTH
                && randomDeck.name[nameLen] != EOS
                && randomDeck.name[nameLen] != 0)
            {
                save->customDecks[0].name[nameLen] = randomDeck.name[nameLen];
                nameLen++;
            }
            save->customDecks[0].name[nameLen] = EOS;
            for (u32 i = 0; i < DECK_SIZE; i++)
            {
                u16 cid = randomDeck.cards[i];
                TcgCustomDeck_SetCard(&save->customDecks[0], i, cid);
                if (cid != 0)
                    AddCardToBag(cid, 1);
            }

            SetTcgFollowerSpecies(TcgDeckLeadSpecies(&randomDeck));
            for (u32 i = 0; i < PARTY_SIZE; i++)
            {
                ZeroMonData(&gParties[B_TRAINER_PLAYER][i]);
                ZeroMonData(&gSaveBlock1Ptr->playerParty[i]);
            }
            gPartiesCount[B_TRAINER_PLAYER] = 0;
            gSaveBlock1Ptr->playerPartyCount = 0;
            FlagSet(FLAG_SYS_POKEMON_GET);
            return;
        }
    }

    TcgSave_Get()->isCurrentDeckDefault = TRUE;
    TcgSave_Get()->currentDeckIndex = deckIndex;
    for (u32 i = 0; i < TCG_QUICK_SWAP_SLOTS; i++)
        TcgSave_Get()->quickSwapDecks[i] = 0;
    TcgSave_Get()->quickSwapDecks[0] = TcgQuickSwap_EncodeDeck(TRUE, deckIndex);
    TcgSave_Get()->unlockedDefaultDecksMask |= (1 << deckIndex);
    // Register the chosen starter as the persistent overworld follower for
    // the rest of the save.
    SetTcgFollowerSpecies(GetStarterSpeciesForDeck(deckIndex));

    const struct TcgDefaultDeck *deck = &gDefaultDecks[deckIndex];
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cid = deck->cards[i];
        if (cid != 0)
            AddCardToBag(cid, 1);
    }

    // TCG Pocket has no RPG party: the deck and the Bag are the only storage.
    // Story/HM scripts read the active deck through ScrCmd_checkfieldmove().
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        ZeroMonData(&gParties[B_TRAINER_PLAYER][i]);
        ZeroMonData(&gSaveBlock1Ptr->playerParty[i]);
    }
    gPartiesCount[B_TRAINER_PLAYER] = 0;
    gSaveBlock1Ptr->playerPartyCount = 0;

    FlagSet(FLAG_SYS_POKEMON_GET);
}

void Script_GiveStarterDeck(void)
{
    GiveStarterDeck(VarGet(VAR_STARTER_MON));
}

void RestorePlayerPartyAfterBattle(void)
{
    TcgTurn_Reset();
    TcgMessage_ResetForBattleEnd();
    TcgAnim_Reset();
    ResetTcgPartyMenuState();
    TcgBenchUi_Reset();

    // TCG has no RPG party: field cards live in gParties only for the duel.
    // Clear them on exit so the overworld and vanilla scripts always see an
    // empty party, without keeping a permanent 6-mon EWRAM backup.
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        ZeroMonData(&gParties[B_TRAINER_PLAYER][i]);
        ZeroMonData(&gSaveBlock1Ptr->playerParty[i]);
    }
    gPartiesCount[B_TRAINER_PLAYER] = 0;
    gSaveBlock1Ptr->playerPartyCount = 0;

    TcgHand_Reset();
    TcgField_Reset();
}

static void PopulateBoxWithDeckData(u8 boxId, const u8 *name, const u16 *cards, u8 wallpaper)
{
    if (gPokemonStoragePtr == NULL || boxId >= TOTAL_BOXES_COUNT)
        return;

    if (name == NULL || cards == NULL)
    {
        StringCopyN(gPokemonStoragePtr->boxNames[boxId], COMPOUND_STRING("LOCKED"), BOX_NAME_LENGTH);
        gPokemonStoragePtr->boxNames[boxId][BOX_NAME_LENGTH] = EOS;
        gPokemonStoragePtr->boxWallpapers[boxId] = wallpaper;
        for (u32 i = 0; i < IN_BOX_COUNT; i++)
            ZeroBoxMonData(&gPokemonStoragePtr->boxes[boxId][i]);
        return;
    }

    StringCopyN(gPokemonStoragePtr->boxNames[boxId], name, BOX_NAME_LENGTH);
    gPokemonStoragePtr->boxNames[boxId][BOX_NAME_LENGTH] = EOS;
    gPokemonStoragePtr->boxWallpapers[boxId] = wallpaper;

    for (u32 i = 0; i < IN_BOX_COUNT; i++)
    {
        if (i < DECK_SIZE && cards[i] != 0)
        {
            u16 cid = cards[i];
            const struct TcgCardInfo *info = GetTcgCardInfo(cid);
            if (info)
            {
                struct BoxPokemon boxMon;
                TcgMon_InitBoxMonFromCard(&boxMon, cid);
                if (info->species == SPECIES_NONE)
                {
                    u16 unownSpecies = SPECIES_UNOWN_B + (i % 26);
                    SetBoxMonData(&boxMon, MON_DATA_SPECIES, &unownSpecies);
                }
                gPokemonStoragePtr->boxes[boxId][i] = boxMon;
            }
            else
            {
                ZeroBoxMonData(&gPokemonStoragePtr->boxes[boxId][i]);
            }
        }
        else
        {
            ZeroBoxMonData(&gPokemonStoragePtr->boxes[boxId][i]);
        }
    }
}

static void PopulateBoxWithDeck(u8 boxId, const struct TcgDeck *deck)
{
    if (deck == NULL)
        PopulateBoxWithDeckData(boxId, NULL, NULL, 0);
    else
        PopulateBoxWithDeckData(boxId, deck->name, deck->cards, deck->wallpaper);
}

static void PopulateBoxWithCustomDeck(u8 boxId, const struct TcgCustomDeck *deck)
{
    if (deck == NULL)
    {
        PopulateBoxWithDeckData(boxId, NULL, NULL, 0);
    }
    else
    {
        u16 cards[DECK_SIZE];
        u32 i;

        for (i = 0; i < DECK_SIZE; i++)
            cards[i] = TcgCustomDeck_GetCard(deck, i);
        PopulateBoxWithDeckData(boxId, deck->name, cards, deck->wallpaper);
    }
}

static void PopulateBoxWithDefaultDeck(u8 boxId, const struct TcgDefaultDeck *deck)
{
    if (deck == NULL)
        PopulateBoxWithDeckData(boxId, NULL, NULL, 0);
    else
        PopulateBoxWithDeckData(boxId, deck->name, deck->cards, deck->wallpaper);
}

void SyncCurrentDeckToBox0(void)
{
    if (gPokemonStoragePtr == NULL)
        return;

    if (TcgSave_Get()->isCurrentDeckDefault)
    {
        if (TcgSave_Get()->currentDeckIndex >= MAX_DEFAULT_DECKS)
            TcgSave_Get()->currentDeckIndex = 0;
        PopulateBoxWithDefaultDeck(0, &gDefaultDecks[TcgSave_Get()->currentDeckIndex]);
    }
    else
    {
        if (TcgSave_Get()->currentDeckIndex >= MAX_CUSTOM_DECKS)
            TcgSave_Get()->currentDeckIndex = 0;
        PopulateBoxWithCustomDeck(0, &TcgSave_Get()->customDecks[TcgSave_Get()->currentDeckIndex]);
    }
}

u8 GetDefaultDeckIndexForBox(u8 boxId)
{
    return TcgDefaultDeckIndexForPageBox(gTcgBattleState.pcDefaultPage, boxId);
}

void SyncDefaultDecksToBoxes(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    u32 mask;

    if (gPokemonStoragePtr == NULL)
        return;

    SyncTcgPokedexFlags();
    mask = (save != NULL) ? save->unlockedDefaultDecksMask : 0;
    for (u8 boxId = 0; boxId < TOTAL_BOXES_COUNT; boxId++)
    {
        u8 deckIdx = GetDefaultDeckIndexForBox(boxId);

        if (deckIdx >= MAX_DEFAULT_DECKS)
            PopulateBoxWithDeckData(boxId, NULL, NULL, 0);
        else if (mask & (1u << deckIdx))
            PopulateBoxWithDefaultDeck(boxId, &gDefaultDecks[deckIdx]);
        else
            PopulateBoxWithDeckData(boxId, NULL, NULL, gDefaultDecks[deckIdx].wallpaper);
    }
}

void SyncCustomDecksToBoxes(void)
{
    if (gPokemonStoragePtr == NULL)
        return;

    for (u8 boxId = 0; boxId < TOTAL_BOXES_COUNT; boxId++)
    {
        if (boxId < MAX_CUSTOM_DECKS)
            PopulateBoxWithCustomDeck(boxId, &TcgSave_Get()->customDecks[boxId]);
        else
            PopulateBoxWithDeck(boxId, NULL);
    }
}

void SaveBoxesToCustomDecks(void)
{
    if (gPokemonStoragePtr == NULL)
        return;

    for (u8 boxId = 0; boxId < MAX_CUSTOM_DECKS && boxId < TOTAL_BOXES_COUNT; boxId++)
    {
        struct TcgCustomDeck *deck = &TcgSave_Get()->customDecks[boxId];
        StringCopyN(deck->name, gPokemonStoragePtr->boxNames[boxId], TCG_DECK_NAME_LENGTH);
        deck->name[TCG_DECK_NAME_LENGTH] = EOS;
        deck->wallpaper = gPokemonStoragePtr->boxWallpapers[boxId];

        u16 tempCards[DECK_SIZE] = {0};

        for (u32 pos = 0; pos < DECK_SIZE; pos++)
        {
            u16 species = GetBoxMonDataAt(boxId, pos, MON_DATA_SPECIES);
            u16 cid = (u16)(GetBoxMonDataAt(boxId, pos, MON_DATA_EXP) & 0xFFFF);
            if (species != SPECIES_NONE && cid != 0)
                tempCards[pos] = cid;
        }
        for (u32 pos = 0; pos < DECK_SIZE; pos++)
            TcgCustomDeck_SetCard(deck, pos, tempCards[pos]);
    }
}

u8 TcgCustomDeck_GetCardCount(const struct TcgCustomDeck *deck)
{
    u8 count = 0;

    if (deck == NULL)
        return 0;
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        if (TcgCustomDeck_GetCard(deck, i) != 0)
            count++;
    }
    return count;
}

bool8 TcgCopyDefaultDeckToCustomDeck(u8 defaultIndex, u8 customIndex)
{
    struct TcgSaveData *save = TcgSave_Get();
    struct TcgCustomDeck *target;
    const struct TcgDefaultDeck *source;

    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return FALSE;
    if (defaultIndex >= MAX_DEFAULT_DECKS || customIndex >= MAX_CUSTOM_DECKS)
        return FALSE;
    if (!(save->unlockedDefaultDecksMask & (1u << defaultIndex)))
        return FALSE;
    target = &save->customDecks[customIndex];
    if (TcgCustomDeck_GetCardCount(target) != 0)
        return FALSE;
    source = &gDefaultDecks[defaultIndex];
    // Custom deck names are capped at 8 characters, so keep the target slot's
    // name and copy the deck's cards and theme into it.
    target->wallpaper = source->wallpaper;
    for (u32 i = 0; i < DECK_SIZE; i++)
        TcgCustomDeck_SetCard(target, i, source->cards[i]);
    return TRUE;
}

static void PopulateEmptyQuickSwapBox(u8 boxId, u8 wallpaper)
{
    if (gPokemonStoragePtr == NULL || boxId >= TOTAL_BOXES_COUNT)
        return;
    StringCopyN(gPokemonStoragePtr->boxNames[boxId], COMPOUND_STRING("EMPTY"), BOX_NAME_LENGTH);
    gPokemonStoragePtr->boxNames[boxId][BOX_NAME_LENGTH] = EOS;
    gPokemonStoragePtr->boxWallpapers[boxId] = wallpaper;
    for (u32 i = 0; i < IN_BOX_COUNT; i++)
        ZeroBoxMonData(&gPokemonStoragePtr->boxes[boxId][i]);
}

u16 TcgQuickSwap_EncodeDeck(bool8 isDefault, u8 deckIndex)
{
    if (isDefault)
    {
        if (deckIndex >= MAX_DEFAULT_DECKS)
            return 0;
        return TCG_QUICK_SWAP_DEFAULT_FLAG | deckIndex;
    }
    if (deckIndex >= MAX_CUSTOM_DECKS)
        return 0;
    return TCG_QUICK_SWAP_CUSTOM_FLAG | deckIndex;
}

bool8 TcgQuickSwap_DecodeDeck(u16 ref, bool8 *isDefault, u8 *deckIndex)
{
    bool8 defaultFlag = (ref & TCG_QUICK_SWAP_DEFAULT_FLAG) != 0;
    bool8 customFlag = (ref & TCG_QUICK_SWAP_CUSTOM_FLAG) != 0;
    u8 index = ref & TCG_QUICK_SWAP_INDEX_MASK;

    if (ref == 0 || defaultFlag == customFlag)
        return FALSE;
    if (defaultFlag)
    {
        if (index >= MAX_DEFAULT_DECKS)
            return FALSE;
        if (isDefault != NULL)
            *isDefault = TRUE;
    }
    else
    {
        if (index >= MAX_CUSTOM_DECKS)
            return FALSE;
        if (isDefault != NULL)
            *isDefault = FALSE;
    }
    if (deckIndex != NULL)
        *deckIndex = index;
    return TRUE;
}

bool8 TcgQuickSwap_CanUseDeck(bool8 isDefault, u8 deckIndex)
{
    struct TcgSaveData *save = TcgSave_Get();

    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return FALSE;
    if (isDefault)
    {
        if (deckIndex >= MAX_DEFAULT_DECKS)
            return FALSE;
        if (!(save->unlockedDefaultDecksMask & (1u << deckIndex)))
            return FALSE;
        return CanBuildDefaultDeck(deckIndex) && ValidateDefaultDeck(&gDefaultDecks[deckIndex]);
    }
    if (deckIndex >= MAX_CUSTOM_DECKS)
        return FALSE;
    return CanBuildCustomDeck(&save->customDecks[deckIndex])
        && ValidateCustomDeck(&save->customDecks[deckIndex]);
}

u16 TcgQuickSwap_GetSlotDeck(u8 slot)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 ref;
    bool8 isDefault;
    u8 deckIndex;

    if (save == NULL || save->magic != TCG_SAVE_MAGIC || slot >= TCG_QUICK_SWAP_SLOTS)
        return 0;
    ref = save->quickSwapDecks[slot];
    return TcgQuickSwap_DecodeDeck(ref, &isDefault, &deckIndex) ? ref : 0;
}

bool8 TcgQuickSwap_GetSlotInfo(u8 slot, bool8 *isDefault, u8 *deckIndex)
{
    u16 ref = TcgQuickSwap_GetSlotDeck(slot);
    return TcgQuickSwap_DecodeDeck(ref, isDefault, deckIndex);
}

bool8 TcgQuickSwap_IsSlotCurrent(u8 slot)
{
    struct TcgSaveData *save = TcgSave_Get();
    bool8 isDefault;
    u8 deckIndex;

    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return FALSE;
    if (!TcgQuickSwap_GetSlotInfo(slot, &isDefault, &deckIndex))
        return FALSE;
    return (save->isCurrentDeckDefault ? TRUE : FALSE) == isDefault
        && save->currentDeckIndex == deckIndex;
}

u8 TcgQuickSwap_FindCurrentSlot(void)
{
    for (u8 slot = 0; slot < TCG_QUICK_SWAP_SLOTS; slot++)
    {
        if (TcgQuickSwap_IsSlotCurrent(slot))
            return slot;
    }
    return 0xFF;
}

bool8 TcgQuickSwap_AssignDeckRef(u8 slot, u16 ref)
{
    struct TcgSaveData *save = TcgSave_Get();
    bool8 isDefault;
    u8 deckIndex;

    if (slot >= TCG_QUICK_SWAP_SLOTS || save == NULL || save->magic != TCG_SAVE_MAGIC)
        return FALSE;
    if (!TcgQuickSwap_DecodeDeck(ref, &isDefault, &deckIndex))
        return FALSE;
    if (!TcgQuickSwap_CanUseDeck(isDefault, deckIndex))
        return FALSE;
    if (save->quickSwapDecks[slot] != 0 && save->quickSwapDecks[slot] != ref)
        return FALSE;
    for (u8 i = 0; i < TCG_QUICK_SWAP_SLOTS; i++)
    {
        if (i != slot && save->quickSwapDecks[i] == ref)
        {
            save->quickSwapDecks[i] = 0;
            break;
        }
    }
    save->quickSwapDecks[slot] = ref;
    return TRUE;
}

bool8 TcgQuickSwap_AssignDeck(u8 slot, bool8 isDefault, u8 deckIndex)
{
    return TcgQuickSwap_AssignDeckRef(slot, TcgQuickSwap_EncodeDeck(isDefault, deckIndex));
}

bool8 TcgQuickSwap_SetCurrentSlot(u8 slot)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 ref;
    bool8 isDefault;
    u8 deckIndex;

    if (slot >= TCG_QUICK_SWAP_SLOTS || save == NULL || save->magic != TCG_SAVE_MAGIC)
        return FALSE;
    ref = save->quickSwapDecks[slot];
    if (!TcgQuickSwap_DecodeDeck(ref, &isDefault, &deckIndex))
        return FALSE;
    save->isCurrentDeckDefault = isDefault ? TRUE : FALSE;
    save->currentDeckIndex = deckIndex;
    return TRUE;
}

u16 TcgQuickSwap_GetSlotCard(u8 slot, u8 pos)
{
    struct TcgSaveData *save = TcgSave_Get();
    bool8 isDefault;
    u8 deckIndex;

    if (pos >= DECK_SIZE || !TcgQuickSwap_GetSlotInfo(slot, &isDefault, &deckIndex))
        return 0;
    if (isDefault)
        return (deckIndex < MAX_DEFAULT_DECKS) ? gDefaultDecks[deckIndex].cards[pos] : 0;
    save = TcgSave_Get();
    if (save == NULL || deckIndex >= MAX_CUSTOM_DECKS)
        return 0;
    return TcgCustomDeck_GetCard(&save->customDecks[deckIndex], pos);
}

void SyncQuickSwapDecksToBoxes(void)
{
    struct TcgSaveData *save = TcgSave_Get();

    if (gPokemonStoragePtr == NULL)
        return;
    for (u8 slot = 0; slot < TCG_QUICK_SWAP_SLOTS; slot++)
    {
        bool8 isDefault;
        u8 deckIndex;

        if (TcgQuickSwap_GetSlotInfo(slot, &isDefault, &deckIndex))
        {
            if (isDefault)
                PopulateBoxWithDefaultDeck(slot, &gDefaultDecks[deckIndex]);
            else if (save != NULL)
                PopulateBoxWithCustomDeck(slot, &save->customDecks[deckIndex]);
        }
        else
        {
            PopulateEmptyQuickSwapBox(slot, slot % TCG_BOX_DEFAULT_WALLPAPER_COUNT);
        }
    }
}

bool8 CanBuildDefaultDeck(u8 deckIndex)
{
    if (deckIndex >= MAX_DEFAULT_DECKS)
        return FALSE;
    return ValidateDefaultDeck(&gDefaultDecks[deckIndex]);
}

bool8 CanBuildCustomDeck(const struct TcgCustomDeck *deck)
{
    return ValidateCustomDeck(deck);
}

u8 Tcg_CountCardInCustomDeckBox(u8 boxId, u16 cardId)
{
    struct TcgSaveData *save = TcgSave_Get();
    u8 count = 0;

    if (!save || save->magic != TCG_SAVE_MAGIC || boxId >= MAX_CUSTOM_DECKS || cardId == 0)
        return 0;

    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        if (TcgCustomDeck_GetCard(&save->customDecks[boxId], i) == cardId)
            count++;
    }
    return count;
}

static u8 GetCustomDeckAddCapacity(const struct TcgCustomDeck *deck, u16 cardId,
                                   const struct TcgCardInfo *info, u8 *failure)
{
    u32 count = 0;
    u32 sameCardCount = 0;
    u32 sameSpeciesCount = 0;
    u32 owned;
    u32 remainingOwned;
    u32 copyRoom;
    u32 speciesRoom;
    u32 deckRoom;
    u32 capacity;

    if (failure != NULL)
        *failure = TCG_ADD_CARD_INVALID;
    if (deck == NULL || info == NULL)
        return 0;

    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cid = TcgCustomDeck_GetCard(deck, i);
        if (cid != 0)
        {
            count++;
            if (cid == cardId)
                sameCardCount++;
            const struct TcgCardInfo *other = GetTcgCardInfo(cid);
            if (info->species != SPECIES_NONE && other && other->species == info->species)
                sameSpeciesCount++;
        }
    }

    owned = GetCardQuantityInBag(cardId);
    remainingOwned = (owned > sameCardCount) ? owned - sameCardCount : 0;
    copyRoom = (sameCardCount < 2) ? 2 - sameCardCount : 0;
    speciesRoom = (info->species == SPECIES_NONE) ? 0xFF
        : ((sameSpeciesCount < 2) ? 2 - sameSpeciesCount : 0);
    deckRoom = (count < DECK_SIZE) ? DECK_SIZE - count : 0;

    capacity = remainingOwned;
    if (copyRoom < capacity)
        capacity = copyRoom;
    if (speciesRoom < capacity)
        capacity = speciesRoom;
    if (deckRoom < capacity)
        capacity = deckRoom;

    if (capacity == 0)
    {
        if (failure != NULL)
        {
            if (remainingOwned == 0)
                *failure = TCG_ADD_CARD_ALREADY_ADDED;
            else if (copyRoom == 0 || speciesRoom == 0)
                *failure = TCG_ADD_CARD_COPY_LIMIT;
            else if (deckRoom == 0)
                *failure = TCG_ADD_CARD_DECK_FULL;
        }
        return 0;
    }

    if (failure != NULL)
        *failure = TCG_ADD_CARD_OK;
    return (u8)capacity;
}

u8 Tcg_GetCustomDeckAddCapacity(u8 boxId, u16 cardId, u8 *failure)
{
    struct TcgSaveData *save = TcgSave_Get();
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

    if (!save || save->magic != TCG_SAVE_MAGIC || boxId >= MAX_CUSTOM_DECKS || info == NULL)
    {
        if (failure != NULL)
            *failure = TCG_ADD_CARD_INVALID;
        return 0;
    }
    return GetCustomDeckAddCapacity(&save->customDecks[boxId], cardId, info, failure);
}

u8 Tcg_AddCardsToCustomDeckBox(u8 boxId, u16 cardId, u8 count)
{
    struct TcgCustomDeck *deck;
    const struct TcgCardInfo *info;
    u8 capacity;
    u8 added = 0;

    if (boxId >= MAX_CUSTOM_DECKS || cardId == 0 || count == 0)
        return 0;

    info = GetTcgCardInfo(cardId);
    if (info == NULL)
        return 0;

    SaveBoxesToCustomDecks();
    deck = &TcgSave_Get()->customDecks[boxId];
    capacity = GetCustomDeckAddCapacity(deck, cardId, info, NULL);
    if (count > capacity)
        count = capacity;

    for (u32 i = 0; i < DECK_SIZE && added < count; i++)
    {
        if (TcgCustomDeck_GetCard(deck, i) == 0)
        {
            TcgCustomDeck_SetCard(deck, i, cardId);
            added++;
        }
    }

    if (added > 0)
        PopulateBoxWithCustomDeck(boxId, deck);
    return added;
}

bool8 TryAddCardToCustomDeckBox(u8 boxId, u16 cardId)
{
    return Tcg_AddCardsToCustomDeckBox(boxId, cardId, 1) == 1;
}

u8 Tcg_SetCardCountInCustomDeckBox(u8 boxId, u16 cardId, u8 count)
{
    struct TcgSaveData *save;
    struct TcgCustomDeck *deck;
    const struct TcgCardInfo *info;
    u32 total = 0;
    u32 sameCardCount = 0;
    u32 sameSpeciesCount = 0;
    u32 owned;
    u32 otherSpecies;
    u32 otherCards;
    u32 maxTotal;
    u32 kept = 0;

    if (boxId >= MAX_CUSTOM_DECKS || cardId == 0)
        return 0;

    info = GetTcgCardInfo(cardId);
    if (info == NULL)
        return 0;

    SaveBoxesToCustomDecks();
    save = TcgSave_Get();
    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return 0;
    deck = &save->customDecks[boxId];

    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cid = TcgCustomDeck_GetCard(deck, i);
        if (cid != 0)
        {
            total++;
            if (cid == cardId)
                sameCardCount++;
            const struct TcgCardInfo *other = GetTcgCardInfo(cid);
            if (info->species != SPECIES_NONE && other && other->species == info->species)
                sameSpeciesCount++;
        }
    }

    owned = GetCardQuantityInBag(cardId);
    maxTotal = (owned > 2) ? 2 : owned;
    if (info->species != SPECIES_NONE)
    {
        otherSpecies = (sameSpeciesCount > sameCardCount) ? sameSpeciesCount - sameCardCount : 0;
        if (otherSpecies >= 2)
            maxTotal = 0;
        else if (2 - otherSpecies < maxTotal)
            maxTotal = 2 - otherSpecies;
    }
    otherCards = total - sameCardCount;
    if (otherCards >= DECK_SIZE)
        maxTotal = 0;
    else if (DECK_SIZE - otherCards < maxTotal)
        maxTotal = DECK_SIZE - otherCards;

    if (count > maxTotal)
        count = maxTotal;
    if (count == sameCardCount)
        return count;

    // Keep every other card (and any empty slot) in place; only add or
    // remove this card's copies.
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        if (TcgCustomDeck_GetCard(deck, i) == cardId)
        {
            if (kept < count)
                kept++;
            else
                TcgCustomDeck_SetCard(deck, i, 0);
        }
    }
    for (u32 i = 0; i < DECK_SIZE && kept < count; i++)
    {
        if (TcgCustomDeck_GetCard(deck, i) == 0)
        {
            TcgCustomDeck_SetCard(deck, i, cardId);
            kept++;
        }
    }

    PopulateBoxWithCustomDeck(boxId, deck);
    return count;
}

// TCG Pocket is a one-Active-per-side game. The engine must always run as a
// two-battler singles battle; the Bench is TCG state, never engine battlers.
// This is the single format invariant of the port. Link and recorded battles
// use the vanilla protocol and are outside the TCG format.
bool8 TcgBattle_ApplyLiveCardState(u16 cardId, struct Pokemon *mon)
{
    struct Pokemon *party = gParties[B_TRAINER_PLAYER];
    u16 zeroHp = 0;
    u32 zeroStatus = 0;

    if (mon == NULL || cardId == 0
     || !gMain.inBattle
     || !(gBattleTypeFlags & BATTLE_TYPE_TCG))
        return FALSE;

    // Deck storage shows the deck recipe while a duel is active. Project the
    // live field card state onto the matching card so its Summary status/HP
    // stay consistent with the battle (PAR, damage, etc.).
    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        if (GetMonCardId(&party[slot]) == cardId)
        {
            *mon = party[slot];
            return TRUE;
        }
    }

    // A KO'd player card is removed from the field, but the Summary should
    // still show it as fainted (same FNT icon as non-TCG summary).
    for (u8 i = 0; i < gTcgBattleState.knockedOutPlayerCardCount; i++)
    {
        if (gTcgBattleState.knockedOutPlayerCards[i] == cardId)
        {
            SetMonData(mon, MON_DATA_HP, &zeroHp);
            SetMonData(mon, MON_DATA_STATUS, &zeroStatus);
            return TRUE;
        }
    }
    return FALSE;
}

void TcgBattle_NormalizeFormat(void)
{
    // Leave vanilla Emerald/FRLG/HnS battles completely untouched unless the
    // runtime TCG mode is explicitly enabled in the save. Also strip any stale
    // TCG flag so vanilla battles can never enter TCG controllers or menus.
    if (!Tcg_IsModeEnabled())
    {
        gBattleTypeFlags &= ~BATTLE_TYPE_TCG;
        return;
    }

    // Safari battles keep the vanilla Safari controllers, menu, AI and catch
    // rules even when TCG mode is active. They are never card duels.
    if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
    {
        gBattleTypeFlags &= ~BATTLE_TYPE_TCG;
        return;
    }

    if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_RECORDED))
        return;

    gBattleTypeFlags &= ~(BATTLE_TYPE_DOUBLE
                        | BATTLE_TYPE_MULTI
                        | BATTLE_TYPE_INGAME_PARTNER
                        | BATTLE_TYPE_TWO_OPPONENTS);
    gBattleTypeFlags |= BATTLE_TYPE_TCG;

    gBattlersCount = 2;
    gBattlerPositions[B_BATTLER_0] = B_POSITION_PLAYER_LEFT;
    gBattlerPositions[B_BATTLER_1] = B_POSITION_OPPONENT_LEFT;
    gBattlerPositions[B_BATTLER_2] = B_POSITION_ABSENT;
    gBattlerPositions[B_BATTLER_3] = B_POSITION_ABSENT;
    gBattlerPartyIndexes[B_BATTLER_0] = 0;
    gBattlerPartyIndexes[B_BATTLER_1] = 0;
    gBattlerPartyIndexes[B_BATTLER_2] = 0;
    gBattlerPartyIndexes[B_BATTLER_3] = 0;
    gAbsentBattlerFlags = 0;
}

void InitTcgBattleState(void)
{
    TCG_LOG("[TCG-BOOT] init flags=%08X trainer=%d battlers=%d pParty=%d oParty=%d pIdx=%d oIdx=%d",
            gBattleTypeFlags, TRAINER_BATTLE_PARAM.opponentA, gBattlersCount,
            gPartiesCount[B_TRAINER_PLAYER], gPartiesCount[B_TRAINER_OPPONENT_A],
            gBattlerPartyIndexes[0], gBattlerPartyIndexes[1]);
    memset(&gTcgBattleState, 0, sizeof(gTcgBattleState));
    gTcgBattleState.phase = TCG_PHASE_INTRO;
    gTcgBattleState.pendingPromotionSide = 0xFF;
    gTcgBattleState.pendingHandCardIndex = 0xFF;
    gTcgBattleState.opponentTrainerId = TRAINER_BATTLE_PARAM.opponentA;
    sTcgDefeatedWildName[0] = EOS;
    sTcgWildVictoryShown = FALSE;
    TcgWinMilestone_ResetBattle();
    TcgMessage_BeginBattle();
    TcgTurn_Reset();
    TcgStatus_Reset();
    TcgMessage_Reset();
    TcgAnim_Reset();
    ResetTcgPartyMenuState();
    TcgHand_Reset();
    TcgField_Reset();
    // H3.80: this runs after BattleInitAllSprites() created the Active
    // healthboxes, so it must not touch gHealthboxSpriteIds/gBattlerSpriteIds.
    // The full runtime reset happens in CB2_InitBattle() before sprite init.
    ResetTcgBenchIcons();

    // Zeroed energy types would look like valid Grass energy. Use an explicit
    // "no energy generated yet" sentinel until the first Energy Zone roll.
    for (u32 i = 0; i < NUM_BATTLE_SIDES; i++)
        gTcgBattleState.lastGeneratedEnergyType[i] = NUM_ENERGY_TYPES;

    SyncTcgPokedexFlags();

    u16 customCards[DECK_SIZE];
    const u16 *playerCards;
    struct TcgDeck mirrorDeck;
    bool8 useMirrorDeck = FALSE;

    if (Tcg_IsModeEnabled()
     && (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
     && gSaveBlock3Ptr->challengeSettings.tx_Challenges_Mirror)
    {
        // MIRROR MODE: fight trainer battles with the rival's deck recipe
        // without modifying the player's saved collection or active recipe.
        BuildTemporaryTrainerDeck(TRAINER_BATTLE_PARAM.opponentA, &mirrorDeck);
        useMirrorDeck = TRUE;
    }

    if (useMirrorDeck)
    {
        playerCards = mirrorDeck.cards;
    }
    else if (TcgSave_Get()->isCurrentDeckDefault)
    {
        if (TcgSave_Get()->currentDeckIndex >= MAX_DEFAULT_DECKS)
            TcgSave_Get()->currentDeckIndex = 0;
        playerCards = gDefaultDecks[TcgSave_Get()->currentDeckIndex].cards;
    }
    else
    {
        if (TcgSave_Get()->currentDeckIndex >= MAX_CUSTOM_DECKS)
            TcgSave_Get()->currentDeckIndex = 0;
        struct TcgCustomDeck *custom = &TcgSave_Get()->customDecks[TcgSave_Get()->currentDeckIndex];
        // Use only the selected deck's cards. Never substitute another default
        // deck on invalid data: the duel deck must never gain foreign cards.
        for (u32 i = 0; i < DECK_SIZE; i++)
            customCards[i] = TcgCustomDeck_GetCard(custom, i);
        playerCards = customCards;
    }

    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cid = playerCards[i];
        if (cid == 0)
            continue;

        const struct TcgCardInfo *info = GetTcgCardInfo(cid);
        if (!info)
            continue;

        for (u32 t = 0; t < NUM_ENERGY_TYPES; t++)
        {
            if (t != ENERGY_COLORLESS && TcgCardUsesEnergyType(info, t))
            {
                bool8 exists = FALSE;
                for (u32 k = 0; k < gTcgBattleState.numPlayerDeckEnergyTypes; k++)
                {
                    if (gTcgBattleState.playerDeckEnergyTypes[k] == t)
                    {
                        exists = TRUE;
                        break;
                    }
                }
                if (!exists && gTcgBattleState.numPlayerDeckEnergyTypes < NUM_ENERGY_TYPES)
                    gTcgBattleState.playerDeckEnergyTypes[gTcgBattleState.numPlayerDeckEnergyTypes++] = t;
            }
        }
    }

    if (gTcgBattleState.numPlayerDeckEnergyTypes == 0)
        gTcgBattleState.playerDeckEnergyTypes[gTcgBattleState.numPlayerDeckEnergyTypes++] = ENERGY_GRASS;

    u16 tempDeck[DECK_SIZE];
    for (u32 i = 0; i < DECK_SIZE; i++)
        tempDeck[i] = playerCards[i];

    for (s32 i = DECK_SIZE - 1; i > 0; i--)
    {
        u32 j = Random() % (i + 1);
        u16 tmp = tempDeck[i];
        tempDeck[i] = tempDeck[j];
        tempDeck[j] = tmp;
    }

    // Ensure at least one Basic Pokémon is within opening 5 cards (tempDeck[0..4])
    // Ensure at least one Basic Pokemon is within opening 5 cards without
    // pinning it to the first hand slot: keep the natural shuffle if one is
    // already there, otherwise swap one in from the deck into a random slot.
    s32 basicInHand = -1;
    s32 basicInDeck = -1;
    for (u32 i = 0; i < 5; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(tempDeck[i]);
        if (info && info->cardType == CARD_TYPE_POKEMON_BASIC && info->species != SPECIES_NONE && info->cardId != CARD_MYSTERIOUS_FOSSIL && info->cardId != CARD_CLEFAIRY_DOLL)
        {
            basicInHand = i;
            break;
        }
    }
    if (basicInHand < 0)
    {
        for (u32 i = 5; i < DECK_SIZE; i++)
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(tempDeck[i]);
            if (info && info->cardType == CARD_TYPE_POKEMON_BASIC && info->species != SPECIES_NONE && info->cardId != CARD_MYSTERIOUS_FOSSIL && info->cardId != CARD_CLEFAIRY_DOLL)
            {
                basicInDeck = i;
                break;
            }
        }
    }
    if (basicInHand < 0 && basicInDeck >= 0)
    {
        u32 handSlot = Random() % 5;
        u16 tmp = tempDeck[handSlot];

        tempDeck[handSlot] = tempDeck[basicInDeck];
        tempDeck[basicInDeck] = tmp;
    }

    // 5-card opening hand goes into TcgHand. Build both zones from the current
    // deck's positions only: skip holes/invalid IDs without inventing cards,
    // so hand + remaining deck always conserves the selected deck.
    TcgHand_Reset();
    {
        for (u32 i = 0; i < 5; i++)
        {
            if (tempDeck[i] != 0 && GetTcgCardInfo(tempDeck[i]) != NULL)
                TcgHand_AddCard(tempDeck[i]);
        }
    }

    {
        u8 count = 0;

        for (u32 i = 5; i < DECK_SIZE; i++)
        {
            if (tempDeck[i] != 0 && GetTcgCardInfo(tempDeck[i]) != NULL)
                gTcgBattleState.playerDeckRemaining[count++] = tempDeck[i];
        }
        gTcgBattleState.playerDeckRemainingCount = count;
    }

    // Normalize the opening hand from the active deck only. This never pads
    // the deck or injects cards from outside the selected deck.
    TcgHand_RepairOpeningHand();

    // The player starts with no Pokémon on the field. During the battle intro
    // they choose the Active card from their opening hand, after the opponent's
    // send-out animation has finished.
    for (u32 i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&gParties[B_TRAINER_PLAYER][i]);
    gPartiesCount[B_TRAINER_PLAYER] = 0;
    gTcgBattleState.activeMonPlaced = FALSE;
    // Until the intro decides otherwise, treat the rival Active as revealed.
    // Player-first trainer battles hide it until the player ends Turn 1.
    gTcgBattleState.opponentActiveRevealed = TRUE;
    gTcgBattleState.opponentOpeningTurnActive = FALSE;
    gTcgBattleState.opponentOpeningTurnDone = FALSE;

    // Coin flip determines who goes first (HEADS = player takes 1st turn)
    gTcgBattleState.firstTurnFirstPlayer = (Random() % 2 == 0);
    gTcgBattleState.currentTurnSide = gTcgBattleState.firstTurnFirstPlayer ? B_SIDE_PLAYER : B_SIDE_OPPONENT;
    gTcgBattleState.turnStarted = FALSE;
    gTcgBattleState.energyAttachedSide = 0xFF;
    gTcgBattleState.lastAttachedEnergyType[B_SIDE_PLAYER] = NUM_ENERGY_TYPES;
    gTcgBattleState.lastAttachedEnergyType[B_SIDE_OPPONENT] = NUM_ENERGY_TYPES;

    // Pre-generate preview of next energy type
    gTcgBattleState.nextGeneratedEnergyType[B_SIDE_PLAYER] =
        gTcgBattleState.playerDeckEnergyTypes[Random() % gTcgBattleState.numPlayerDeckEnergyTypes];

    if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
    {
        u8 oppCount = gPartiesCount[B_TRAINER_OPPONENT_A];
        if (oppCount == 0)
            oppCount = 1;

        // Build and shuffle the opponent's 20-card deck before drawing the
        // opening hand. The deck is never rewritten during the duel.
        struct TcgDeck oppDeck;
        if (useMirrorDeck)
            oppDeck = mirrorDeck;
        else
            BuildTemporaryTrainerDeck(TRAINER_BATTLE_PARAM.opponentA, &oppDeck);

        for (s32 i = DECK_SIZE - 1; i > 0; i--)
        {
            u32 j = Random() % (i + 1);
            u16 tmp = oppDeck.cards[i];
            oppDeck.cards[i] = oppDeck.cards[j];
            oppDeck.cards[j] = tmp;
        }

        // The opening Active preference only inspects the first vanilla party
        // slot. A Stage 1/2 species is resolved back to its Basic.
        u16 oppPreferredSpecies = ResolveVanillaBasicSpecies(
            GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES));

        // Draw the normal five-card hand first. The assigned deck is not
        // rewritten unless the preferred Basic is outside the hand.
        for (u32 i = 0; i < 5; i++)
            gTcgBattleState.opponentHand[i] = oppDeck.cards[i];
        gTcgBattleState.opponentHandCount = 5;

        s8 preferredHandIdx = -1;
        s8 preferredDeckIdx = -1;
        s8 defaultHandIdx = -1;
        s8 defaultDeckIdx = -1;

        for (u32 i = 0; i < 5; i++)
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(gTcgBattleState.opponentHand[i]);

            if (info != NULL
             && info->cardType == CARD_TYPE_POKEMON_BASIC
             && info->species != SPECIES_NONE
             && info->cardId != CARD_MYSTERIOUS_FOSSIL
             && info->cardId != CARD_CLEFAIRY_DOLL)
            {
                if (defaultHandIdx < 0)
                    defaultHandIdx = i;
                if (oppPreferredSpecies != SPECIES_NONE
                 && info->species == oppPreferredSpecies
                 && preferredHandIdx < 0)
                    preferredHandIdx = i;
            }
        }

        for (u32 i = 5; i < DECK_SIZE; i++)
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(oppDeck.cards[i]);

            if (info != NULL
             && info->cardType == CARD_TYPE_POKEMON_BASIC
             && info->species != SPECIES_NONE
             && info->cardId != CARD_MYSTERIOUS_FOSSIL
             && info->cardId != CARD_CLEFAIRY_DOLL)
            {
                if (defaultDeckIdx < 0)
                    defaultDeckIdx = i;
                if (oppPreferredSpecies != SPECIES_NONE
                 && info->species == oppPreferredSpecies
                 && preferredDeckIdx < 0)
                    preferredDeckIdx = i;
            }
        }

        s8 activeIdx = preferredHandIdx;

        if (activeIdx < 0 && preferredDeckIdx >= 0)
        {
            // Case B: the preferred Basic is in the deck but outside the hand.
            // Exchange exactly one Basic from the hand for the preferred
            // Basic. If the hand has only one Basic, that is the one replaced;
            // any other Basics stay in hand.
            s8 swapHandIdx = -1;

            for (u32 i = 0; i < 5; i++)
            {
                const struct TcgCardInfo *info = GetTcgCardInfo(gTcgBattleState.opponentHand[i]);

                if (info != NULL
                 && info->cardType == CARD_TYPE_POKEMON_BASIC
                 && info->species != SPECIES_NONE
                 && info->cardId != CARD_MYSTERIOUS_FOSSIL
                 && info->cardId != CARD_CLEFAIRY_DOLL)
                {
                    swapHandIdx = i;
                    break;
                }
            }

            // No Basic in hand: this exchange also satisfies the opening
            // Basic guarantee. Use a random hand slot instead of always
            // putting the Basic first.
            if (swapHandIdx < 0)
                swapHandIdx = (s8)(Random() % 5);

            u16 displacedCard = gTcgBattleState.opponentHand[swapHandIdx];
            gTcgBattleState.opponentHand[swapHandIdx] = oppDeck.cards[preferredDeckIdx];
            oppDeck.cards[preferredDeckIdx] = displacedCard;
            activeIdx = swapHandIdx;
        }

        // Case A: no swap when the preferred Basic is already in the hand.
        // If the preferred Basic is not in the deck at all, use the default
        // Basic from the shuffled hand/deck.
        if (activeIdx < 0)
            activeIdx = defaultHandIdx;

        if (activeIdx < 0 && defaultDeckIdx >= 0)
        {
            s8 handSlot = (s8)(Random() % 5);
            u16 displacedCard = gTcgBattleState.opponentHand[handSlot];

            gTcgBattleState.opponentHand[handSlot] = oppDeck.cards[defaultDeckIdx];
            oppDeck.cards[defaultDeckIdx] = displacedCard;
            activeIdx = handSlot;
        }

        if (activeIdx < 0)
        {
            // Defensive fallback for damaged data: promote an existing hand
            // card instead of inventing a Bulbasaur outside the rival's deck.
            for (u32 i = 0; i < 5; i++)
            {
                if (gTcgBattleState.opponentHand[i] != 0)
                {
                    activeIdx = i;
                    break;
                }
            }
        }

        for (u32 i = 0; i < 15; i++)
            gTcgBattleState.opponentDeckRemaining[i] = oppDeck.cards[5 + i];
        gTcgBattleState.opponentDeckRemainingCount = 15;

        // Mirror the player's opening order: five-card hand, then the Turn 1
        // draw (six), then the Active is removed from hand.
        DrawCardForOpponent();

        for (u32 i = 0; i < PARTY_SIZE; i++)
            ZeroMonData(&gParties[B_TRAINER_OPPONENT_A][i]);
        gPartiesCount[B_TRAINER_OPPONENT_A] = 0;

        if (activeIdx >= 0)
        {
            u16 activeCardId = gTcgBattleState.opponentHand[activeIdx];

            CreateTempMonFromCardIdNoShiny(&gParties[B_TRAINER_OPPONENT_A][0], activeCardId);
            TcgSetFieldCardStack(B_SIDE_OPPONENT, 0, activeCardId);
            for (u32 i = activeIdx; i + 1 < gTcgBattleState.opponentHandCount; i++)
                gTcgBattleState.opponentHand[i] = gTcgBattleState.opponentHand[i + 1];
            gTcgBattleState.opponentHand[--gTcgBattleState.opponentHandCount] = 0;
            gPartiesCount[B_TRAINER_OPPONENT_A] = 1;
        }

        // Energy Zone: cover every type used by the opponent's 20-card deck.
        for (u32 i = 0; i < DECK_SIZE; i++)
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(oppDeck.cards[i]);
            if (!info) continue;
            for (u32 t = 0; t < NUM_ENERGY_TYPES; t++)
            {
                if (t != ENERGY_COLORLESS && TcgCardUsesEnergyType(info, t))
                {
                    bool8 exists = FALSE;
                    for (u32 k = 0; k < gTcgBattleState.numOpponentDeckEnergyTypes; k++)
                    {
                        if (gTcgBattleState.opponentDeckEnergyTypes[k] == t)
                        {
                            exists = TRUE;
                            break;
                        }
                    }
                    if (!exists && gTcgBattleState.numOpponentDeckEnergyTypes < NUM_ENERGY_TYPES)
                        gTcgBattleState.opponentDeckEnergyTypes[gTcgBattleState.numOpponentDeckEnergyTypes++] = t;
                }
            }
        }

        if (gTcgBattleState.numOpponentDeckEnergyTypes == 0)
            gTcgBattleState.opponentDeckEnergyTypes[gTcgBattleState.numOpponentDeckEnergyTypes++] = ENERGY_GRASS;

        // The Bench starts empty; every party slot was cleared before the
        // single Active was placed.

        gTcgBattleState.playerPrizeTarget = oppCount;
        // TCG Pocket asymmetric victory: the player must KO the trainer's N
        // cards, while the trainer needs at least 3 prize points, or N when
        // the trainer deck is larger than 3 (N=2 -> 3, N=6 -> 6).
        gTcgBattleState.opponentPrizeTarget = (oppCount > 3) ? oppCount : 3;
    }
    else
    {
        u16 wildSpecies = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES);
        u16 wildHeldItem = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_HELD_ITEM);
        // TcgWild_PrepareEnemyForBattle() already converted the wild enemy
        // before the initial healthbox was painted; keep a defensive fallback.
        u16 cardId = GetMonCardId(&gParties[B_TRAINER_OPPONENT_A][0]);
        if (!TcgMon_IsCardMon(&gParties[B_TRAINER_OPPONENT_A][0]))
            cardId = TcgWild_ConvertEnemyToCard(&gParties[B_TRAINER_OPPONENT_A][0]);
        if (cardId != 0)
            TcgSetFieldCardStack(B_SIDE_OPPONENT, 0, cardId);
        TCG_LOG("[TCG-BOOT] wildInit species=%d card=%d heldItem=%d flags=%08X",
                wildSpecies, cardId, wildHeldItem, gBattleTypeFlags);
        (void)wildSpecies;
        (void)wildHeldItem;
        for (u32 m = 1; m < PARTY_SIZE; m++)
            ZeroMonData(&gParties[B_TRAINER_OPPONENT_A][m]);
        gPartiesCount[B_TRAINER_OPPONENT_A] = 1;

        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
        u8 wildEnergyType = (info != NULL) ? TcgChallenges_GetCardEnergyType(info) : ENERGY_COLORLESS;
        if (wildEnergyType != ENERGY_COLORLESS)
            gTcgBattleState.opponentDeckEnergyTypes[gTcgBattleState.numOpponentDeckEnergyTypes++] = wildEnergyType;
        else
            gTcgBattleState.opponentDeckEnergyTypes[gTcgBattleState.numOpponentDeckEnergyTypes++] = ENERGY_GRASS;

        gTcgBattleState.playerPrizeTarget = 1;
        gTcgBattleState.opponentPrizeTarget = 3;
    }

    if (Tcg_IsModeEnabled())
    {
        // PARTY LIMIT maps to the TCG win condition: both sides need at most
        // the configured number of prize points.
        u8 prizeCap = TcgChallenges_GetPrizeTargetCap();
        if (gTcgBattleState.playerPrizeTarget > prizeCap)
            gTcgBattleState.playerPrizeTarget = prizeCap;
        if (gTcgBattleState.opponentPrizeTarget > prizeCap)
            gTcgBattleState.opponentPrizeTarget = prizeCap;
    }

    gTcgBattleState.nextGeneratedEnergyType[B_SIDE_OPPONENT] =
        gTcgBattleState.opponentDeckEnergyTypes[Random() % gTcgBattleState.numOpponentDeckEnergyTypes];

    TcgField_SyncAllFromParty();
}

void BeginTcgTurn(u8 side)
{
    if (side >= NUM_BATTLE_SIDES || gTcgBattleState.turnStarted)
        return;

    gTcgBattleState.turnStarted = TRUE;
    gTcgBattleState.energyAttachedSide = 0xFF;
    gTcgBattleState.retreatedThisTurn = FALSE;
    gTcgBattleState.supporterUsedBySide[side] = FALSE;
    gTcgBattleState.opponentBasicsPlayedThisTurn = 0;

    // Goop Gas Attack blocks Pokémon Powers for one full round.
    if (gTcgBattleState.goopGasTurns > 0 && --gTcgBattleState.goopGasTurns == 0)
    {
        gTcgBattleState.goopGasActive[B_SIDE_PLAYER] = FALSE;
        gTcgBattleState.goopGasActive[B_SIDE_OPPONENT] = FALSE;
    }

    // TCG Pocket: the five-card opening hand is drawn before the Active
    // choice, then the Turn 1 card is drawn just before that choice. The first
    // BeginTcgTurn must not draw again or the hand would jump to seven.
    if (gBattleTurnCounter != 0)
    {
        if (gTcgBattleState.skipDrawSide[side])
        {
            gTcgBattleState.skipDrawSide[side] = 0;
            TcgEffect_ShowText(COMPOUND_STRING("The draw was\nskipped!"), FALSE);
        }
        else
        {
            if (side == B_SIDE_PLAYER)
                DrawCardForPlayer();
            else
                DrawCardForOpponent();
            TcgEffect_ShowDrawAuto(side, 1, FALSE);
        }

        // H4.5 Clairvoyance: Omanyte reads the opponent's resources to find an
        // extra card at the start of the turn when the foe holds 5+ cards.
        if (TcgSideActiveHasPower(side, 21)
         && ((side == B_SIDE_PLAYER && gTcgBattleState.opponentHandCount >= 5)
          || (side == B_SIDE_OPPONENT && TcgHand_GetCount() >= 5)))
        {
            if (side == B_SIDE_PLAYER)
                DrawCardForPlayer();
            else
                DrawCardForOpponent();
            TcgEffect_ShowDraw(side, 1, FALSE);
        }
    }

    GenerateTurnEnergy(side);

    // The opponent always attaches its generated energy to its Active Pokémon.
    // The opponent AI chooses the Energy target in the linear turn driver;
    // attaching here blindly would defeat the tactical energy logic. Wild
    // Pokémon still receive their scripted opening Energy right below.

    // Wild Pokémon use a miniature deck and need enough Energy to use their
    // cheapest attack on their first active turn. Trainers still use one
    // Energy per turn. If the wild Pokémon goes first, it gets no Energy.
    if (side == B_SIDE_OPPONENT
     && !(gBattleTypeFlags & BATTLE_TYPE_TRAINER)
     && !gTcgBattleState.wildOpeningEnergyDone
     && !(gBattleTurnCounter == 0 && !gTcgBattleState.firstTurnFirstPlayer))
    {
        gTcgBattleState.wildOpeningEnergyDone = TRUE;
        enum BattlerId opp = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        const struct TcgCardInfo *info = GetTcgCardInfo(GetMonCardId(GetBattlerMon(opp)));
        if (info != NULL)
        {
            u8 moveSlot = (TcgChallenges_GetCardPowerId(info) != 0) ? 1 : 0;
            const struct TcgAttackCost *cost = GetTcgMoveCost(info, moveSlot);
            if (cost != NULL)
            {
                u16 totalCost = 0;
                u8 dominantType = TcgChallenges_GetCardEnergyType(info);
                u8 have;
                for (u8 t = 0; t < NUM_ENERGY_TYPES; t++)
                {
                    totalCost += cost->energyCount[t];
                    if (t != ENERGY_COLORLESS && cost->energyCount[t] > 0)
                        dominantType = t;
                }
                if (dominantType >= NUM_ENERGY_TYPES)
                    dominantType = ENERGY_COLORLESS;
                have = gTcgBattleState.slotEnergyCount[B_SIDE_OPPONENT][0];
                // The opponent AI still attaches this turn's generated Energy
                // during STEP_ENERGY. Count that pending Energy so the scripted
                // opening grant only fills the gap to the cheapest attack cost
                // instead of adding an extra Energy (which produced two icons on
                // the wild Pok�mon's first attachment).
                if (gTcgBattleState.energyAvailable[B_SIDE_OPPONENT]
                 && have < totalCost)
                    have++;
                while (have < totalCost)
                {
                    gTcgBattleState.slotEnergyByType[B_SIDE_OPPONENT][0][dominantType]++;
                    gTcgBattleState.slotEnergyCount[B_SIDE_OPPONENT][0]++;
                    have++;
                }
            }
        }
    }
}

void GenerateTurnEnergy(u8 side)
{
    if (side >= NUM_BATTLE_SIDES)
        return;

    // Only the player going first misses the Energy Zone on the first turn.
    // The player going second has a normal first turn.
    if (gBattleTurnCounter == 0
     && ((side == B_SIDE_PLAYER) == (gTcgBattleState.firstTurnFirstPlayer != 0)))
        return;

    TcgBattleUi_ResetGeneratedEnergyIcon(side);
    if (side == B_SIDE_PLAYER)
    {
        if (gTcgBattleState.numPlayerDeckEnergyTypes == 0)
            return;

        u8 chosenType = gTcgBattleState.nextGeneratedEnergyType[B_SIDE_PLAYER];
        if (chosenType >= NUM_ENERGY_TYPES)
            chosenType = gTcgBattleState.playerDeckEnergyTypes[Random() % gTcgBattleState.numPlayerDeckEnergyTypes];

        gTcgBattleState.lastGeneratedEnergyType[B_SIDE_PLAYER] = chosenType;
        gTcgBattleState.nextGeneratedEnergyType[B_SIDE_PLAYER] =
            gTcgBattleState.playerDeckEnergyTypes[Random() % gTcgBattleState.numPlayerDeckEnergyTypes];
        gTcgBattleState.energyAvailable[B_SIDE_PLAYER] = TRUE;
    }
    else
    {
        if (gTcgBattleState.numOpponentDeckEnergyTypes == 0)
            return;

        u8 chosenType = gTcgBattleState.nextGeneratedEnergyType[B_SIDE_OPPONENT];
        if (chosenType >= NUM_ENERGY_TYPES)
            chosenType = gTcgBattleState.opponentDeckEnergyTypes[Random() % gTcgBattleState.numOpponentDeckEnergyTypes];

        gTcgBattleState.lastGeneratedEnergyType[B_SIDE_OPPONENT] = chosenType;
        gTcgBattleState.nextGeneratedEnergyType[B_SIDE_OPPONENT] =
            gTcgBattleState.opponentDeckEnergyTypes[Random() % gTcgBattleState.numOpponentDeckEnergyTypes];
        gTcgBattleState.energyAvailable[B_SIDE_OPPONENT] = TRUE;
    }
}

void AttachTurnEnergyToSlot(u8 side, u8 slot)
{
    if (side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE)
        return;
    if (!gTcgBattleState.energyAvailable[side])
        return;
    // Once a side turn is active, only that side may attach. This is the
    // engine-level guard for the H3.61 cross-turn attachment.
    if (gTcgBattleState.turnStarted && side != gTcgBattleState.currentTurnSide)
        return;

    u8 energyType = gTcgBattleState.lastGeneratedEnergyType[side];
    if (energyType >= NUM_ENERGY_TYPES)
        energyType = ENERGY_COLORLESS;

    gTcgBattleState.energyAvailable[side] = FALSE;
    gTcgBattleState.energyAttachedSide = side;
    TcgBattleUi_ResetGeneratedEnergyIcon(side);
    gTcgBattleState.lastAttachedEnergyType[side] = energyType;

    gTcgBattleState.slotEnergyCount[side][slot]++;
    gTcgBattleState.slotEnergyByType[side][slot][energyType]++;

}

void DiscardEnergyFromSlot(u8 side, u8 slot, u8 count)
{
    if (side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE || count == 0)
        return;

    for (u8 c = 0; c < count; c++)
    {
        if (gTcgBattleState.slotEnergyCount[side][slot] == 0)
            break;

        gTcgBattleState.slotEnergyCount[side][slot]--;
        for (u8 t = 0; t < NUM_ENERGY_TYPES; t++)
        {
            if (gTcgBattleState.slotEnergyByType[side][slot][t] > 0)
            {
                gTcgBattleState.slotEnergyByType[side][slot][t]--;
                break;
            }
        }
    }

}

u8 TcgSlotEnergyCountOfType(u8 side, u8 slot, u8 energyType)
{
    if (side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE || energyType >= NUM_ENERGY_TYPES)
        return 0;
    return gTcgBattleState.slotEnergyByType[side][slot][energyType];
}

// Effective card type for weakness/effects. Venomoth's Shift stores
// (type + 1) in slotTypeOverride; zero means the printed card type.
u8 TcgSlotEffectiveType(u8 side, u8 slot)
{
    struct Pokemon *party;
    const struct TcgCardInfo *info;

    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return NUM_ENERGY_TYPES;
    if (gTcgBattleState.slotTypeOverride[side][slot] != 0)
        return gTcgBattleState.slotTypeOverride[side][slot] - 1;
    party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER]
                                    : gParties[B_TRAINER_OPPONENT_A];
    info = GetTcgCardInfo(GetMonCardId(&party[slot]));
    return (info != NULL) ? TcgChallenges_GetCardEnergyType(info) : NUM_ENERGY_TYPES;
}

// H3.92a: Energy Burn is a continuous Power, not a manual activation. While
// the card is in play and Powers are not blocked, every attached Energy counts
// as Fire. This is the single query used by cost checks, FIGHT usability and
// Fire Spin's discard.
// H3.93/H3.94: player-driven Bench sniper. The player chooses the rival Bench
// slot from FIGHT, before the "used move" line and its animation. The chosen
// slot survives the animation and the post-animation effect applies the damage
// to it. The AI keeps its deterministic first-legal-target rule.
bool8 TcgBenchSniper_IsPending(void)
{
    return gTcgBattleState.pendingBenchSniperSide != 0xFF;
}

bool8 TcgBenchSniper_IsValidTarget(u8 side, u8 slot)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER)
        ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    const struct TcgCardInfo *info;

    if (side >= NUM_BATTLE_SIDES || slot < 1 || slot >= MAX_FIELD_POKEMON)
        return FALSE;
    if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[slot], MON_DATA_HP) == 0)
        return FALSE;

    info = GetTcgCardInfo(GetMonCardId(&party[slot]));
    if (info != NULL && TcgChallenges_GetCardPowerId(info) == 28)
        return FALSE; // Go Underground
    if (TcgSideActiveHasPower(side, 24))
        return FALSE; // Aurora Veil
    return TRUE;
}

u8 TcgBenchSniper_FindFirstTarget(u8 side)
{
    for (u8 slot = 1; slot < MAX_FIELD_POKEMON; slot++)
    {
        if (TcgBenchSniper_IsValidTarget(side, slot))
            return slot;
    }
    return 0xFF;
}

bool8 TcgBenchSniper_HasLegalTarget(u8 side)
{
    return TcgBenchSniper_FindFirstTarget(side) != 0xFF;
}

void TcgBenchSniper_Clear(void)
{
    gTcgBattleState.pendingBenchSniperSide = 0xFF;
    gTcgBattleState.pendingBenchSniperDamage = 0;
    gTcgBattleState.pendingBenchSniperTarget = 0xFF;
    gTcgBattleState.pendingBenchSniperConfirmed = FALSE;
}

bool8 TcgBenchSniper_IsConfirmed(void)
{
    return gTcgBattleState.pendingBenchSniperConfirmed;
}

u8 TcgBenchSniper_GetTarget(void)
{
    return gTcgBattleState.pendingBenchSniperTarget;
}

// Pre-attack phase: remember the attacker and damage while the FIGHT selector
// is open. No target is confirmed yet, so B can still cancel the attack.
void TcgBenchSniper_Begin(u8 attackerSide, u8 damage)
{
    gTcgBattleState.pendingBenchSniperSide = attackerSide;
    gTcgBattleState.pendingBenchSniperDamage = damage;
    gTcgBattleState.pendingBenchSniperTarget = 0xFF;
    gTcgBattleState.pendingBenchSniperConfirmed = FALSE;
}

void TcgBenchSniper_SetTarget(u8 slot)
{
    gTcgBattleState.pendingBenchSniperTarget = slot;
    gTcgBattleState.pendingBenchSniperConfirmed = TRUE;
}

void TcgBenchSniper_Apply(u8 side, u8 slot)
{
    u16 hp;
    u16 damage = gTcgBattleState.pendingBenchSniperDamage;
    struct Pokemon *party = (side == B_SIDE_PLAYER)
        ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];

    if (!TcgBenchSniper_IsValidTarget(side, slot) || damage == 0)
    {
        TcgBenchSniper_Clear();
        return;
    }

    hp = GetMonData(&party[slot], MON_DATA_HP);
    TcgCard_SetHp(&party[slot], (hp > damage) ? hp - damage : 0);
    TcgEffect_ShowBenchDamage(side, slot, damage, TRUE);
    TcgEffect_FlushMessages();
    TcgBenchSniper_Clear();
}

bool8 TcgSlotHasEnergyBurn(u8 side, u8 slot)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER)
        ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    const struct TcgCardInfo *info;

    if (side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE)
        return FALSE;

    info = GetTcgCardInfo(GetMonCardId(&party[slot]));
    if (info == NULL || TcgChallenges_GetCardPowerId(info) != 15)
        return FALSE;

    // Goop Gas Attack and Toxic Gas suppress every other Power.
    if (gTcgBattleState.goopGasActive[side] || gTcgBattleState.goopGasActive[side ^ 1])
        return FALSE;

    if (slot == 0)
    {
        enum BattlerId active = GetBattlerAtPosition(side == B_SIDE_PLAYER
            ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);

        if (gBattleMons[active].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS)
         || gBattleMons[active].volatiles.confusionTurns > 0)
            return FALSE;
    }

    return TRUE;
}

// Discard count units of one specific Energy type. Returns TRUE only when the
// full amount was present; otherwise nothing is discarded. Cards that require a
// typed Energy (Recover asks for Water, Ember for Fire, Thunderbolt for
// Lightning) must never silently consume an unrelated Energy.
bool8 DiscardEnergyTypeFromSlot(u8 side, u8 slot, u8 energyType, u8 count)
{
    u8 discarded = 0;

    if (side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE || count == 0)
        return FALSE;
    if (energyType >= NUM_ENERGY_TYPES)
    {
        DiscardEnergyFromSlot(side, slot, count);
        return TRUE;
    }
    if (gTcgBattleState.slotEnergyByType[side][slot][energyType] < count)
        return FALSE;

    while (discarded < count)
    {
        gTcgBattleState.slotEnergyByType[side][slot][energyType]--;
        gTcgBattleState.slotEnergyCount[side][slot]--;
        discarded++;
    }


    return TRUE;
}

void TcgSetFieldCardStack(u8 side, u8 slot, u16 cardId)
{
    u8 index;

    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return;
    memset(gTcgBattleState.fieldCardStack[side][slot], 0, sizeof(gTcgBattleState.fieldCardStack[side][slot]));
    gTcgBattleState.fieldCardStack[side][slot][0] = cardId;
    gTcgBattleState.fieldCardDepth[side][slot] = (cardId != 0) ? 1 : 0;
    gTcgBattleState.slotTypeOverride[side][slot] = 0;
    if (cardId != 0)
        TcgPokedex_MarkSeenCard(cardId);

    // A new card stack is a new in-play Pokémon: it has not evolved yet and
    // its Pokémon Power has not been used, even if it reuses a slot that was
    // vacated earlier in the same turn (KO, Scoop Up, Mr. Fuji).
    index = side * PARTY_SIZE + slot;
    gTcgBattleState.turnMonEvolved[index] = 0;
    gTcgBattleState.powerUsedThisTurn[index] = FALSE;
}

void TcgPushFieldCard(u8 side, u8 slot, u16 cardId)
{
    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON || cardId == 0)
        return;
    u8 depth = gTcgBattleState.fieldCardDepth[side][slot];
    if (depth == 0)
    {
        TcgSetFieldCardStack(side, slot, cardId);
        return;
    }
    if (depth >= 3)
        depth = 2;
    gTcgBattleState.fieldCardStack[side][slot][depth] = cardId;
    gTcgBattleState.fieldCardDepth[side][slot] = depth + 1;
    gTcgBattleState.slotTypeOverride[side][slot] = 0;
    TcgPokedex_MarkSeenCard(cardId);
}

u16 TcgPopFieldCard(u8 side, u8 slot)
{
    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return 0;
    u8 depth = gTcgBattleState.fieldCardDepth[side][slot];
    if (depth == 0)
        return 0;
    u16 cardId = gTcgBattleState.fieldCardStack[side][slot][depth - 1];
    gTcgBattleState.fieldCardDepth[side][slot] = depth - 1;
    return cardId;
}

u16 TcgPeekFieldUnderCard(u8 side, u8 slot)
{
    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return 0;
    u8 depth = gTcgBattleState.fieldCardDepth[side][slot];
    if (depth < 2)
        return 0;
    return gTcgBattleState.fieldCardStack[side][slot][depth - 2];
}

void TcgClearFieldCardStack(u8 side, u8 slot)
{
    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return;
    memset(gTcgBattleState.fieldCardStack[side][slot], 0, sizeof(gTcgBattleState.fieldCardStack[side][slot]));
    gTcgBattleState.fieldCardDepth[side][slot] = 0;
    gTcgBattleState.slotTypeOverride[side][slot] = 0;
}

void SwapSlotEnergies(u8 side, u8 slotA, u8 slotB)
{
    if (side >= NUM_BATTLE_SIDES || slotA >= PARTY_SIZE || slotB >= PARTY_SIZE || slotA == slotB)
        return;

    u8 tmpCount = gTcgBattleState.slotEnergyCount[side][slotA];
    gTcgBattleState.slotEnergyCount[side][slotA] = gTcgBattleState.slotEnergyCount[side][slotB];
    gTcgBattleState.slotEnergyCount[side][slotB] = tmpCount;

    for (u8 t = 0; t < NUM_ENERGY_TYPES; t++)
    {
        u8 tmpType = gTcgBattleState.slotEnergyByType[side][slotA][t];
        gTcgBattleState.slotEnergyByType[side][slotA][t] = gTcgBattleState.slotEnergyByType[side][slotB][t];
        gTcgBattleState.slotEnergyByType[side][slotB][t] = tmpType;
    }

    for (u8 c = 0; c < 3; c++)
    {
        u16 tmpCard = gTcgBattleState.fieldCardStack[side][slotA][c];
        gTcgBattleState.fieldCardStack[side][slotA][c] = gTcgBattleState.fieldCardStack[side][slotB][c];
        gTcgBattleState.fieldCardStack[side][slotB][c] = tmpCard;
    }
    u8 tmpDepth = gTcgBattleState.fieldCardDepth[side][slotA];
    gTcgBattleState.fieldCardDepth[side][slotA] = gTcgBattleState.fieldCardDepth[side][slotB];
    gTcgBattleState.fieldCardDepth[side][slotB] = tmpDepth;

    u8 tmpBattleType = gTcgBattleState.slotTypeOverride[side][slotA];
    gTcgBattleState.slotTypeOverride[side][slotA] = gTcgBattleState.slotTypeOverride[side][slotB];
    gTcgBattleState.slotTypeOverride[side][slotB] = tmpBattleType;

    u8 indexA = side * PARTY_SIZE + slotA;
    u8 indexB = side * PARTY_SIZE + slotB;
    u8 tmpPlaced = gTcgBattleState.turnMonPlaced[indexA];
    gTcgBattleState.turnMonPlaced[indexA] = gTcgBattleState.turnMonPlaced[indexB];
    gTcgBattleState.turnMonPlaced[indexB] = tmpPlaced;

    u8 tmpEvolved = gTcgBattleState.turnMonEvolved[indexA];
    gTcgBattleState.turnMonEvolved[indexA] = gTcgBattleState.turnMonEvolved[indexB];
    gTcgBattleState.turnMonEvolved[indexB] = tmpEvolved;

    // Per-Pokémon Power usage must travel with the card. Without this swap the
    // incoming Active inherits the outgoing Active's used-Power flag and the
    // Bench card incorrectly becomes usable again.
    bool8 tmpPowerUsed = gTcgBattleState.powerUsedThisTurn[indexA];
    gTcgBattleState.powerUsedThisTurn[indexA] = gTcgBattleState.powerUsedThisTurn[indexB];
    gTcgBattleState.powerUsedThisTurn[indexB] = tmpPowerUsed;

}

// Single visual completion for every direct Active change (Switch, Gust,
// Cowardice, Step In, Vine Pull, Scoop Up of the Active, opponent retreat).
// The data swap is done by TcgForceSwitchSide() / TcgReturnSlotToHand(); this
// function reloads the existing battler sprite's tiles and palette in place,
// the same path that evolution already uses successfully.
void TcgField_CompleteSwitch(u8 side)
{
    enum BattlerId battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);

    // TCG invariant: the Active Pokémon always lives in party[0]. Enforce it
    // before GetBattlerMon() is used to load the new sprite; a stale index
    // would read the outgoing Pokémon and explain an unchanged sprite.
    if (battler < gBattlersCount)
    {
        gBattlerPartyIndexes[battler] = 0;
        gBattleStruct->monToSwitchIntoId[battler] = 0;
    }

    // Keep the battle state in sync immediately so the next action sees the
    // incoming Pokémon, but let the smoke cover the visual change. The smoke
    // task commits the tiles/palette when the script ends and forces the new
    // sprite visible; TcgAnim_Reset() commits any pending side if interrupted.
    if (battler < gBattlersCount)
    {
        SyncBattlerStructFromPartyMon(battler);
        TcgClearBattlerEffects(battler);
        gBattleStruct->battlerState[battler].hpOnSwitchout = gBattleMons[battler].hp;
    }
    TcgBattlerVisual_PlaySwitchTransition(side);
}

bool8 TcgForceSwitchSide(u8 side, u8 benchSlot)
{
    struct Pokemon *party;
    u32 zeroStatus = 0;
    struct Pokemon temp;

    if (side >= NUM_BATTLE_SIDES || benchSlot == 0 || benchSlot >= MAX_FIELD_POKEMON)
        return FALSE;
    party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    if (GetMonData(&party[0], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[0], MON_DATA_HP) == 0
     || GetMonData(&party[benchSlot], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[benchSlot], MON_DATA_HP) == 0)
        return FALSE;

    // Switching (retreat, forced switch, Step In) cures Special Conditions.
    SetMonData(&party[0], MON_DATA_STATUS, &zeroStatus);
    SetMonData(&party[benchSlot], MON_DATA_STATUS, &zeroStatus);
    temp = party[0];
    party[0] = party[benchSlot];
    party[benchSlot] = temp;
    // This also swaps Energy, fieldCardStack/Depth and turnMonPlaced/Evolved.
    SwapSlotEnergies(side, 0, benchSlot);
    {
        u8 tmpFood = gTcgBattleState.slotFoodCounters[side][0];
        gTcgBattleState.slotFoodCounters[side][0] = gTcgBattleState.slotFoodCounters[side][benchSlot];
        gTcgBattleState.slotFoodCounters[side][benchSlot] = tmpFood;
    }
    {
        enum BattlerId activeBattler = GetBattlerAtPosition(side == B_SIDE_PLAYER
            ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
        if (activeBattler < MAX_BATTLERS_COUNT)
        {
            gTcgBattleState.mirrorShellActive[activeBattler] = 0;
            gTcgBattleState.mirrorShellReflectDamage[activeBattler] = 0;
        }
    }
    TcgField_SyncAllFromParty();
    TcgField_CompleteSwitch(side);
    return TRUE;
}

bool8 TcgReturnSlotToHand(u8 side, u8 slot)
{
    struct Pokemon *party;
    u16 cardId;
    u16 cards[3];
    u8 cardCount = 0;
    u8 benchSlot = 0xFF;
    u32 zeroStatus = 0;

    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return FALSE;
    party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[slot], MON_DATA_HP) == 0)
        return FALSE;

    if (gTcgBattleState.fieldCardDepth[side][slot] > 0)
    {
        cardCount = gTcgBattleState.fieldCardDepth[side][slot];
        if (cardCount > 3)
            cardCount = 3;
        for (u8 i = 0; i < cardCount; i++)
            cards[i] = gTcgBattleState.fieldCardStack[side][slot][i];
    }
    else
    {
        cardId = GetMonCardId(&party[slot]);
        if (cardId != 0)
            cards[cardCount++] = cardId;
    }
    if (cardCount == 0)
        return FALSE;
    if (side == B_SIDE_PLAYER && TcgHand_GetCount() + cardCount > TCG_HAND_MAX)
        return FALSE;
    if (side == B_SIDE_OPPONENT && gTcgBattleState.opponentHandCount + cardCount > 10)
        return FALSE;

    if (slot == 0)
    {
        for (u8 s = 1; s < MAX_FIELD_POKEMON; s++)
        {
            if (GetMonData(&party[s], MON_DATA_SPECIES) != SPECIES_NONE
             && GetMonData(&party[s], MON_DATA_HP) > 0)
            {
                benchSlot = s;
                break;
            }
        }
        // Returning the Active without a replacement would be an invalid
        // Bench Out; refuse the Power instead of corrupting the field.
        if (benchSlot == 0xFF)
            return FALSE;
    }

    for (u8 i = 0; i < cardCount; i++)
    {
        if (side == B_SIDE_PLAYER)
            TcgHand_AddCard(cards[i]);
        else
            TcgOpponentHandAdd(cards[i]);
    }

    // Energy attached to a Pokémon returned to hand is discarded.
    DiscardEnergyFromSlot(side, slot, 99);
    TcgClearFieldCardStack(side, slot);

    if (slot == 0)
    {
        struct Pokemon promoted = party[benchSlot];

        ZeroMonData(&party[benchSlot]);
        party[0] = promoted;
        SetMonData(&party[0], MON_DATA_STATUS, &zeroStatus);

        gTcgBattleState.slotEnergyCount[side][0] = gTcgBattleState.slotEnergyCount[side][benchSlot];
        for (u8 t = 0; t < NUM_ENERGY_TYPES; t++)
            gTcgBattleState.slotEnergyByType[side][0][t] = gTcgBattleState.slotEnergyByType[side][benchSlot][t];
        gTcgBattleState.slotEnergyCount[side][benchSlot] = 0;
        memset(gTcgBattleState.slotEnergyByType[side][benchSlot], 0,
            sizeof(gTcgBattleState.slotEnergyByType[side][benchSlot]));
        gTcgBattleState.slotFoodCounters[side][0] = gTcgBattleState.slotFoodCounters[side][benchSlot];
        gTcgBattleState.slotFoodCounters[side][benchSlot] = 0;

        for (u8 c = 0; c < 3; c++)
            gTcgBattleState.fieldCardStack[side][0][c] = gTcgBattleState.fieldCardStack[side][benchSlot][c];
        gTcgBattleState.fieldCardDepth[side][0] = gTcgBattleState.fieldCardDepth[side][benchSlot];
        memset(gTcgBattleState.fieldCardStack[side][benchSlot], 0,
            sizeof(gTcgBattleState.fieldCardStack[side][benchSlot]));
        gTcgBattleState.fieldCardDepth[side][benchSlot] = 0;
        gTcgBattleState.slotTypeOverride[side][0] = gTcgBattleState.slotTypeOverride[side][benchSlot];
        gTcgBattleState.slotTypeOverride[side][benchSlot] = 0;
        gTcgBattleState.turnMonPlaced[side * PARTY_SIZE] =
            gTcgBattleState.turnMonPlaced[side * PARTY_SIZE + benchSlot];
        gTcgBattleState.turnMonEvolved[side * PARTY_SIZE] =
            gTcgBattleState.turnMonEvolved[side * PARTY_SIZE + benchSlot];
        gTcgBattleState.powerUsedThisTurn[side * PARTY_SIZE] =
            gTcgBattleState.powerUsedThisTurn[side * PARTY_SIZE + benchSlot];
        gTcgBattleState.turnMonPlaced[side * PARTY_SIZE + benchSlot] = 0;
        gTcgBattleState.turnMonEvolved[side * PARTY_SIZE + benchSlot] = 0;
        gTcgBattleState.powerUsedThisTurn[side * PARTY_SIZE + benchSlot] = FALSE;
    }
    else
    {
        ZeroMonData(&party[slot]);
        gTcgBattleState.slotFoodCounters[side][slot] = 0;
        gTcgBattleState.turnMonPlaced[side * PARTY_SIZE + slot] = 0;
        gTcgBattleState.turnMonEvolved[side * PARTY_SIZE + slot] = 0;
        gTcgBattleState.powerUsedThisTurn[side * PARTY_SIZE + slot] = FALSE;
    }

    TcgField_SyncAllFromParty();
    gPartiesCount[(side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A] = TcgField_GetCount(side);
    {
        enum BattlerId battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
            ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
        if (slot == 0)
            TcgField_CompleteSwitch(side);
        else
            SyncBattlerStructFromPartyMon(battler);
    }
    return TRUE;
}

bool8 HasEnoughEnergyForAttack(u8 side, u8 slot, const struct TcgAttackCost *cost)
{
    if (!cost || side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE)
        return TRUE;

    u8 totalRequired = 0;
    bool8 energyBurn = TcgSlotHasEnergyBurn(side, slot);

    for (u32 t = 0; t < NUM_ENERGY_TYPES; t++)
    {
        u8 req = cost->energyCount[t];
        totalRequired += req;
        if (t != ENERGY_COLORLESS && req > 0 && !energyBurn)
        {
            if (gTcgBattleState.slotEnergyByType[side][slot][t] < req)
                return FALSE;
        }
    }

    return (gTcgBattleState.slotEnergyCount[side][slot] >= totalRequired);
}

const struct TcgAttackCost *GetTcgMoveCost(const struct TcgCardInfo *info, u8 moveSlot)
{
    u8 cardSlot;

    if (info == NULL)
        return NULL;

    if (TcgChallenges_GetCardPowerId(info) != 0)
    {
        if (moveSlot == 1)
            cardSlot = 0;
        else if (moveSlot == 2)
            cardSlot = 1;
        else
            return NULL;
    }
    else
    {
        if (moveSlot == 0)
            cardSlot = 0;
        else if (moveSlot == 1)
            cardSlot = 1;
        else
            return NULL;
    }
    if (TcgChallenges_GetAttackMove(info, cardSlot) == MOVE_NONE)
        return NULL;
    return TcgChallenges_GetAttackCost(info, cardSlot);
}

// Effect-level move precondition. Damage attacks remain usable even when
// their secondary effect has no target; only 0-damage attacks whose entire
// result depends on a resource/target are blocked.
bool8 TcgMove_CanUse(u8 side, const struct TcgCardInfo *info, u8 moveSlot)
{
    struct Pokemon *own = TcgPowerParty(side);
    struct Pokemon *foe = TcgPowerParty(side ^ 1);
    u16 effect = 0;
    u8 damage = 0;
    u8 cardSlot = 0;
    const struct TcgAttackRule *rule;

    if (info == NULL)
        return TRUE;
    if (side < NUM_BATTLE_SIDES && gTcgBattleState.attackLockedSide[side])
        return FALSE;

    if (TcgChallenges_GetCardPowerId(info) != 0)
    {
        if (moveSlot == 1) cardSlot = 0;
        else if (moveSlot == 2) cardSlot = 1;
        else return TRUE;
    }
    else
    {
        if (moveSlot == 0) cardSlot = 0;
        else if (moveSlot == 1) cardSlot = 1;
        else return TRUE;
    }
    effect = TcgChallenges_GetAttackEffect(info, cardSlot);
    damage = TcgChallenges_GetAttackDamage(info, cardSlot);

    rule = TcgChallenges_GetAttackRule(info, cardSlot);
    if (rule != NULL)
        return TcgAttackRules_CanUse(rule, side, 0);

    if (damage > 0)
        return TRUE;

    switch (effect)
    {
    case EFFECT_TCG_HEAL_USER:
        return GetMonData(&own[0], MON_DATA_HP) < GetMonData(&own[0], MON_DATA_MAX_HP);
    case EFFECT_TCG_DISCARD_USER_ENERGY:
        if (gTcgBattleState.slotEnergyCount[side][0] == 0)
            return FALSE;
        if (TcgSlotHasEnergyBurn(side, 0))
            return TRUE;
        if (TcgChallenges_GetCardEnergyType(info) < NUM_ENERGY_TYPES)
            return TcgSlotEnergyCountOfType(side, 0, TcgChallenges_GetCardEnergyType(info)) > 0;
        return TRUE;
    case EFFECT_TCG_DISCARD_TARGET_ENERGY:
        return gTcgBattleState.slotEnergyCount[side ^ 1][0] > 0;
    case EFFECT_TCG_BENCH_SNIPER:
        return TcgPowerBenchAlive(side ^ 1);
    case EFFECT_TCG_INFLICT_POISON:
    case EFFECT_TCG_INFLICT_SLEEP:
    case EFFECT_TCG_INFLICT_PARALYSIS:
    case EFFECT_TCG_INFLICT_CONFUSION:
        return TcgSideCanReceiveStatus(side ^ 1, 0);
    case EFFECT_TCG_SCALING_ENERGY:
        return gTcgBattleState.slotEnergyCount[side][0] > 0;
        return TcgPowerBenchAlive(side);
    case EFFECT_TCG_SCALING_DAMAGE_SELF:
        return GetMonData(&own[0], MON_DATA_HP) < GetMonData(&own[0], MON_DATA_MAX_HP);
        return GetMonData(&foe[0], MON_DATA_HP) < GetMonData(&foe[0], MON_DATA_MAX_HP);
    default:
        return TRUE;
    }
}

u8 GetTcgBestAffordableMove(u8 side, u8 slot, u16 *outDamage)
{
    if (outDamage != NULL)
        *outDamage = 0;
    if (side >= NUM_BATTLE_SIDES || slot >= PARTY_SIZE)
        return 0xFF;

    struct Pokemon *mon = (side == B_SIDE_PLAYER) ? &gParties[B_TRAINER_PLAYER][slot] : &gParties[B_TRAINER_OPPONENT_A][slot];
    u16 cardId = GetMonCardId(mon);
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    if (info == NULL)
        return 0xFF;

    u8 bestSlot = 0xFF;
    u16 bestDamage = 0;
    for (u8 moveSlot = 0; moveSlot < MAX_MON_MOVES; moveSlot++)
    {
        const struct TcgAttackCost *cost = GetTcgMoveCost(info, moveSlot);
        if (cost == NULL)
            continue;
        if (!TcgMove_CanUse(side, info, moveSlot))
            continue;
        if (!HasEnoughEnergyForAttack(side, slot, cost))
            continue;

        u8 cardSlot;
        u16 damage;
        if (TcgChallenges_GetCardPowerId(info) != 0)
            cardSlot = (moveSlot == 1) ? 0 : 1;
        else
            cardSlot = (moveSlot == 0) ? 0 : 1;
        damage = TcgChallenges_GetAttackDamage(info, cardSlot);

        if (bestSlot == 0xFF || damage > bestDamage)
        {
            bestSlot = moveSlot;
            bestDamage = damage;
        }
    }

    if (outDamage != NULL)
        *outDamage = bestDamage;
    return bestSlot;
}

void RecordDiscardedCard(u8 side, u16 cardId)
{
    if (cardId == 0)
        return;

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

void Tcg_ShowWildVictory(void)
{
    u8 line[64];
    u8 *ptr;

    if (sTcgWildVictoryShown)
        return;
    sTcgWildVictoryShown = TRUE;

    ptr = StringCopy(line, COMPOUND_STRING("You defeated the wild\n"));
    if (sTcgDefeatedWildName[0] != EOS)
        ptr = StringCopy(ptr, sTcgDefeatedWildName);
    else
        ptr = StringCopy(ptr, COMPOUND_STRING("Pokémon"));
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
    TcgUi_ShowMessage(B_WIN_MSG, line);
}

static void TcgDiscardFaintedSlot(u8 side, u8 slot, struct Pokemon *party)
{
    u16 cardId = GetMonCardId(&party[slot]);
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    u8 points = (cardId == CARD_CLEFAIRY_DOLL || cardId == CARD_MYSTERIOUS_FOSSIL)
        ? 0 : 1;
    u8 nickname[POKEMON_NAME_LENGTH + 1];
    u8 line[64];
    u8 name[TCG_SLOT_NAME_BUFFER_LEN];
    u8 *ptr;
    bool8 enginePrinted = FALSE;
    u8 finalBeamWater = (side < NUM_BATTLE_SIDES && slot < PARTY_SIZE)
        ? gTcgBattleState.slotEnergyByType[side][slot][ENERGY_WATER] : 0;

    GetMonData(&party[slot], MON_DATA_NICKNAME, nickname);
    StringGet_Nickname(nickname);

    // The engine's faint script prints "<name> fainted!" for an Active battler
    // in TCG battles too. Only emit the fallback KO line when that script did
    // not run (Bench KOs and direct Trainer/Power KOs), so the duel never shows
    // both "fainted!" and a second KO sentence.
    if (slot == 0)
    {
        u8 sideBit = 1u << side;
        enginePrinted = (gTcgBattleState.faintMessageMask & sideBit) != 0;
        gTcgBattleState.faintMessageMask &= ~sideBit;
    }
    if (side == B_SIDE_PLAYER && cardId != 0)
    {
        // Record every KO instance so Nuzlocke can remove one collection copy
        // per fainted card. The array is bounded by the 20-card deck size;
        // duplicate entries also remain harmless for the FNT summary check.
        if (gTcgBattleState.knockedOutPlayerCardCount < DECK_SIZE)
            gTcgBattleState.knockedOutPlayerCards[gTcgBattleState.knockedOutPlayerCardCount++] = cardId;
    }
    if (side == B_SIDE_OPPONENT && slot == 0 && Tcg_IsWildBattle())
    {
        // Keep the name for the wild victory line; the engine already printed
        // "The wild <name> fainted!" once.
        StringCopy(sTcgDefeatedWildName, nickname);
    }
    else if (!enginePrinted)
    {
        TcgMessage_GetSlotName(side, slot, name);
        ptr = StringCopy(line, name);
        ptr = StringCopy(ptr, TCG_TEXT_FAINTED);
        *ptr = EOS;
        TcgUi_ShowMessageManual(B_WIN_MSG, line);
    }
    TCG_LOG("[TCG-FAINT] knockedOut side=%d slot=%d card=%d nick=%s ending=%d outcome=%d",
            side, slot, cardId, nickname, TcgMessage_BattleIsEnding(), gBattleOutcome);

    // Discard the whole evolution stack, not only the top card.
    u8 depth = gTcgBattleState.fieldCardDepth[side][slot];
    if (depth > 0)
    {
        for (u8 i = 0; i < depth; i++)
            RecordDiscardedCard(side, gTcgBattleState.fieldCardStack[side][slot][i]);
    }
    else
    {
        RecordDiscardedCard(side, cardId);
    }
    TcgClearFieldCardStack(side, slot);
    DiscardEnergyFromSlot(side, slot, 99);
    gTcgBattleState.slotFoodCounters[side][slot] = 0;

    if (points > 0)
    {
        if (side == B_SIDE_PLAYER)
        {
            gTcgBattleState.opponentPrizePoints += points;
            gTcgBattleState.pendingOpponentPrizes = (gTcgBattleState.pendingOpponentPrizes + points > 99)
                ? 99 : gTcgBattleState.pendingOpponentPrizes + points;
        }
        else
        {
            gTcgBattleState.playerPrizePoints += points;
            gTcgBattleState.pendingPlayerPrizes = (gTcgBattleState.pendingPlayerPrizes + points > 99)
                ? 99 : gTcgBattleState.pendingPlayerPrizes + points;
        }
    }

    // Dark Gyarados: Final Beam. The damage is queued and applied after the
    // current faint pass, so it can KO the foe Active without re-entering the
    // resolver from inside the discard step.
    if (info != NULL && TcgChallenges_GetCardPowerId(info) == 20 && finalBeamWater > 0
     && TcgCoinFlip())
    {
        u8 foeSide = side ^ 1;
        struct Pokemon *foe = (foeSide == B_SIDE_PLAYER)
            ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
        if (GetMonData(&foe[0], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&foe[0], MON_DATA_HP) > 0)
        {
            u16 amount = finalBeamWater * 20;
            if (amount > 255)
                amount = 255;
            gTcgBattleState.pendingFinalBeamSide = foeSide;
            gTcgBattleState.pendingFinalBeamSlot = 0;
            gTcgBattleState.pendingFinalBeamAmount = amount;
        }
    }

    ZeroMonData(&party[slot]);
    TcgField_SyncSlotFromMon(side, slot);
}

static bool8 TcgSideHasLivingPokemon(u8 side)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER)
        ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];

    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        if (GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&party[slot], MON_DATA_HP) > 0)
            return TRUE;
    }
    return FALSE;
}

static u8 TcgChoosePromotionSlot(u8 side)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER)
        ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    u8 best = 0xFF;
    s32 bestScore = -1;

    for (u8 bench = 1; bench < MAX_FIELD_POKEMON; bench++)
    {
        u16 hp, maxHp;
        s32 score;

        if (GetMonData(&party[bench], MON_DATA_SPECIES) == SPECIES_NONE
         || GetMonData(&party[bench], MON_DATA_HP) == 0)
            continue;

        hp = GetMonData(&party[bench], MON_DATA_HP);
        maxHp = GetMonData(&party[bench], MON_DATA_MAX_HP);
        score = (s32)hp * 4 + maxHp;
        score += gTcgBattleState.slotEnergyCount[side][bench] * 12;
        score += gTcgBattleState.fieldCardDepth[side][bench] * 24;

        if (score > bestScore)
        {
            bestScore = score;
            best = bench;
        }
    }

    return best;
}

static void TcgPromoteBenchToActive(u8 side, u8 benchSlot)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER)
        ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    enum BattlerId activeBattler = (side == B_SIDE_PLAYER)
        ? GetBattlerAtPosition(B_POSITION_PLAYER_LEFT)
        : GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
    struct Pokemon promoted = party[benchSlot];

    ZeroMonData(&party[benchSlot]);
    party[0] = promoted;
    SwapSlotEnergies(side, 0, benchSlot);
    TcgField_SyncSlotFromMon(side, 0);
    TcgField_SyncSlotFromMon(side, benchSlot);

    if (activeBattler < gBattlersCount)
    {
        PokemonToBattleMon(&party[0], &gBattleMons[activeBattler]);
        gBattleStruct->battlerState[activeBattler].hpOnSwitchout = gBattleMons[activeBattler].hp;
        gBattleStruct->monToSwitchIntoId[activeBattler] = 0;
        gBattlerPartyIndexes[activeBattler] = 0;
        gAbsentBattlerFlags &= ~(1u << activeBattler);
        TcgClearBattlerEffects(activeBattler);
    }
}

bool8 TcgPromotion_IsPending(void)
{
    return gTcgBattleState.pendingPromotionSide != 0xFF;
}

bool8 TcgPromotion_SelectBenchSlot(u8 slot)
{
    u8 side = gTcgBattleState.pendingPromotionSide;
    struct Pokemon *party;
    enum BattlerId activeBattler;

    TCG_LOG("[TCG-PROMO] select slot=%d side=%d outcome=%d", slot, side, gBattleOutcome);

    if (side != B_SIDE_PLAYER || slot < 1 || slot >= MAX_FIELD_POKEMON)
    {
        TCG_LOG("[TCG-PROMO] select-reject-side slot=%d side=%d", slot, side);
        return FALSE;
    }

    party = gParties[B_TRAINER_PLAYER];
    if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[slot], MON_DATA_HP) == 0)
    {
        TCG_LOG("[TCG-PROMO] select-reject-mon slot=%d species=%d hp=%d", slot,
                GetMonData(&party[slot], MON_DATA_SPECIES),
                GetMonData(&party[slot], MON_DATA_HP));
        return FALSE;
    }

    TcgPromoteBenchToActive(side, slot);
    gTcgBattleState.pendingPromotionSide = 0xFF;
    gPartiesCount[B_TRAINER_PLAYER] = TcgField_GetCount(B_SIDE_PLAYER);

    activeBattler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
    if (gBattleOutcome == 0 && activeBattler < gBattlersCount)
        gTcgBattleState.pendingFaintAnimMask |= (1u << activeBattler);

    return TRUE;
}

bool8 TcgPromotion_ContinueFaint(void)
{
    TCG_LOG("[TCG-PROMO] continue outcome=%d mask=%02X pending=%d",
            gBattleOutcome, gTcgBattleState.pendingFaintAnimMask,
            gTcgBattleState.pendingPromotionSide);

    if (gBattleOutcome != 0)
    {
        gTcgBattleState.pendingFaintAnimMask = 0;
        return FALSE;
    }

    for (u8 battler = 0; battler < gBattlersCount; battler++)
    {
        if (gTcgBattleState.pendingFaintAnimMask & (1u << battler))
        {
            gTcgBattleState.pendingFaintAnimMask &= ~(1u << battler);
            gBattlerFainted = gBattlerTarget = battler;
            // party[0] already holds the promoted card. Mark the battler as
            // not yet occupying party slot 0 so getswitchedmondata accepts the
            // promotion without swapping the Bench again.
            gBattlerPartyIndexes[battler] = PARTY_SIZE;
            // The faint script emits getswitchedmondata/switchinanim commands.
            // Make sure the player controller owns them even when the selector
            // was opened outside the normal faint poll.
            if (GetBattlerSide(battler) == B_SIDE_PLAYER)
                TcgPlayer_ResumeController(battler);
            BattleScriptExecute(BattleScript_TcgFaintedMon);
            return TRUE;
        }
    }

    return FALSE;
}

// Resolve one fainted field slot exactly once. The species/HP test makes this
// idempotent: the slot is cleared before any later faint pass can see it again.
static bool8 TcgResolveFaintSlot(u8 side, u8 slot, bool8 queueAnimation)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    struct Pokemon *mon = &party[slot];
    u8 promote = 0xFF;

    if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(mon, MON_DATA_HP) != 0)
        return FALSE;

    TCG_LOG("[TCG-FAINT] resolveSlot side=%d slot=%d card=%d queue=%d",
            side, slot, GetMonCardId(mon), queueAnimation);

    if (slot == 0)
        promote = TcgChoosePromotionSlot(side);

    TcgDiscardFaintedSlot(side, slot, party);

    if (slot != 0)
        return TRUE;

    enum BattlerId activeBattler = (side == B_SIDE_PLAYER)
        ? GetBattlerAtPosition(B_POSITION_PLAYER_LEFT)
        : GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);

    // Victory/defeat is evaluated before any replacement. If this KO took the
    // last Prize (or completed the opponent's prize race), the duel is over:
    // do not pull a Bench Pok�mon into the empty Active first (H3.66).
    bool32 gameDecided = FALSE;
    if (side == B_SIDE_OPPONENT
     && gTcgBattleState.playerPrizePoints >= gTcgBattleState.playerPrizeTarget)
        gameDecided = TRUE;
    if (side == B_SIDE_PLAYER
     && gTcgBattleState.opponentPrizePoints >= gTcgBattleState.opponentPrizeTarget)
        gameDecided = TRUE;

    if (gameDecided)
    {
        TCG_LOG("[TCG-FAINT] gameDecided side=%d slot=%d pp=%d/%d op=%d/%d active=%d",
                side, slot, gTcgBattleState.playerPrizePoints,
                gTcgBattleState.playerPrizeTarget,
                gTcgBattleState.opponentPrizePoints,
                gTcgBattleState.opponentPrizeTarget, activeBattler);
        if (activeBattler < gBattlersCount)
        {
            gBattleMons[activeBattler].species = SPECIES_NONE;
            gBattleMons[activeBattler].hp = 0;
            gBattleStruct->monToSwitchIntoId[activeBattler] = PARTY_SIZE;
            gAbsentBattlerFlags |= (1u << activeBattler);
        }
        return TRUE;
    }

    if (promote != 0xFF)
    {
        // The player chooses the new Active manually. Keep the faint slot
        // empty until TcgPromotion_SelectBenchSlot() confirms a Bench target.
        if (side == B_SIDE_PLAYER && gTcgBattleState.phase == TCG_PHASE_BATTLE)
        {
            gTcgBattleState.pendingPromotionSide = side;
                    return TRUE;
        }

        TcgPromoteBenchToActive(side, promote);

        // Keep the engine battler in sync so a later faint pass cannot replay
        // the same KO. The switch-in animation is queued only when the caller
        // owns a battle script context.
        if (activeBattler < gBattlersCount && queueAnimation && gBattleOutcome == 0)
            gTcgBattleState.pendingFaintAnimMask |= (1u << activeBattler);
    }
    else
    {
        // No Benched Pokémon: this side is "Bench Out". The outcome is decided
        // after both sides have resolved every faint so a simultaneous KO
        // cannot turn a Bench Out into a draw merely because the other side
        // also reached its prize target in the same pass.
        if (side == B_SIDE_PLAYER)
        {
            TCG_LOG("[TCG-FAINT] benchOut side=%d active=%d", side, activeBattler);
            TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_PLAYER_BENCH_OUT);
        }
        else if (!Tcg_IsWildBattle())
        {
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSideName(B_SIDE_OPPONENT, line);
            ptr = line + StringLength(line);
            ptr = StringCopy(ptr, COMPOUND_STRING(" has no\nBenched Pokémon!"));
            *ptr = EOS;
            TCG_LOG("[TCG-FAINT] benchOut side=%d active=%d text=%s", side, activeBattler, line);
            TcgUi_ShowMessage(B_WIN_MSG, line);
        }
        else
        {
            TCG_LOG("[TCG-FAINT] benchOutSuppressedWild side=%d active=%d", side, activeBattler);
        }
        if (activeBattler < gBattlersCount)
        {
            gBattleMons[activeBattler].species = SPECIES_NONE;
            gBattleMons[activeBattler].hp = 0;
            gBattleStruct->monToSwitchIntoId[activeBattler] = PARTY_SIZE;
            gAbsentBattlerFlags |= (1u << activeBattler);
        }
    }

    return TRUE;
}

// Single TCG-owned faint resolver. Direct Trainer/Power damage calls this with
// queueAnimation = FALSE and refreshes its own graphics; the normal end-turn
// faint handler calls it with TRUE so the switch-in script can run.
bool8 Tcg_ResolveFaints(bool8 queueAnimation)
{
    bool8 resolved = FALSE;

    if (gBattleOutcome != 0)
        return FALSE;

    // Do not evaluate Bench Out/prizes before both Actives exist. Trainer
    // cards can be used while the intro/opening-turn tasks are still moving
    // the rival's Active into party[0]; resolving an empty field there was
    // reported as an instant "player won" after a first-turn Supporter.
    if (!gTcgBattleState.activeMonPlaced
     || GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES) == SPECIES_NONE)
        return FALSE;

    for (u8 side = 0; side < NUM_BATTLE_SIDES; side++)
    {
        struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
        u8 *partyCount = (side == B_SIDE_PLAYER) ? &gPartiesCount[B_TRAINER_PLAYER] : &gPartiesCount[B_TRAINER_OPPONENT_A];

        for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
        {
            if (TcgResolveFaintSlot(side, slot, queueAnimation))
                resolved = TRUE;
        }

        u8 count = 0;
        for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
        {
            if (GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE)
                count = slot + 1;
        }
        *partyCount = count;
    }

    // Bench Out has priority over the prize count. If both sides are out the
    // duel is a draw; if only one side is out, the other side wins. Prize
    // completion is only evaluated while both sides still have a Pokémon.
    bool8 playerOut = !TcgSideHasLivingPokemon(B_SIDE_PLAYER);
    bool8 opponentOut = !TcgSideHasLivingPokemon(B_SIDE_OPPONENT);

    if (playerOut || opponentOut)
    {
        if (playerOut && opponentOut)
            gBattleOutcome |= B_OUTCOME_DREW;
        else if (playerOut)
            gBattleOutcome |= B_OUTCOME_LOST;
        else
            gBattleOutcome |= B_OUTCOME_WON;
    }
    else if (resolved)
    {
        // Prizes are only awarded by an actual knockout. Checking the target
        // after a non-damaging Trainer card made stale/zero targets look like
        // a completed prize race.
        if (gTcgBattleState.playerPrizePoints >= gTcgBattleState.playerPrizeTarget)
        {
            gTcgBattleState.pendingPlayerAllPrizes = TRUE;
            gBattleOutcome |= B_OUTCOME_WON;
        }
        if (gTcgBattleState.opponentPrizePoints >= gTcgBattleState.opponentPrizeTarget)
        {
            gTcgBattleState.pendingOpponentAllPrizes = TRUE;
            gBattleOutcome |= B_OUTCOME_LOST;
        }
    }
    TCG_LOG("[TCG-FAINT] resolveDone resolved=%d outcome=%d playerOut=%d opponentOut=%d",
            resolved, gBattleOutcome, playerOut, opponentOut);

    // Dark Gyarados: Final Beam pending damage is applied only after the main
    // faint pass so its own KO can safely start a new, finite pass.
    if (gTcgBattleState.pendingFinalBeamAmount > 0)
    {
        u8 side = gTcgBattleState.pendingFinalBeamSide;
        u8 slot = gTcgBattleState.pendingFinalBeamSlot;
        u8 amount = gTcgBattleState.pendingFinalBeamAmount;
        struct Pokemon *party = (side == B_SIDE_PLAYER)
            ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];

        gTcgBattleState.pendingFinalBeamAmount = 0;
        if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
            return resolved;

        u16 hp = GetMonData(&party[slot], MON_DATA_HP);
        if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE || hp == 0)
            return resolved;

        hp = (hp > amount) ? (hp - amount) : 0;
        TcgCard_SetHp(&party[slot], hp);
        if (slot == 0)
        {
            enum BattlerId battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
                ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
            if (battler < gBattlersCount)
                gBattleMons[battler].hp = hp;
        }
        TcgUi_ShowMessageEx(B_WIN_MSG, COMPOUND_STRING("Final Beam dealt\n20 damage!"), 60);
        if (hp == 0)
            return Tcg_ResolveFaints(queueAnimation);
        resolved = TRUE;
    }

    return resolved;
}

void TcgHandleDirectFaints(void)
{
    Tcg_ResolveFaints(FALSE);
}

// TCG faint handler for the normal battle script loop. Promotion is already
// resolved by Tcg_ResolveFaints, so this never opens the vanilla party screen.
static bool32 TcgHandlePendingPromotion(void)
{
    u8 fallback;

    if (gTcgBattleState.pendingPromotionSide == 0xFF)
        return FALSE;

    // Do not open a second UI while a battle message or the intro screen owns
    // the frame. Tcg_HandleFaintedMonActions() is polled again next frame.
    if (gMain.callback2 != BattleMainCB2 || TcgMessage_IsBusy())
        return TRUE;

    if (!TcgPlayer_StartFaintPromotionSelection())
    {
        // Failsafe if the selector cannot be created: promote the best Bench
        // candidate rather than softlocking the faint handler.
        fallback = TcgChoosePromotionSlot(B_SIDE_PLAYER);
        if (fallback == 0xFF || !TcgPromotion_SelectBenchSlot(fallback))
        {
            gTcgBattleState.pendingPromotionSide = 0xFF;
                }
    }

    return TRUE;
}

bool32 Tcg_HandleFaintedMonActions(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
        return FALSE;

    if (gBattleOutcome != 0)
    {
        gTcgBattleState.pendingFaintAnimMask = 0;
        gTcgBattleState.pendingPromotionSide = 0xFF;
            return FALSE;
    }

    // H3.94: the player Bench target is chosen in FIGHT, before the attack.
    // Nothing here opens a post-animation selector; a stale request from a
    // scripted path is cleared so it can never block promotion.
    if (TcgBenchSniper_IsPending())
        TcgBenchSniper_Clear();

    if (TcgHandlePendingPromotion())
        return TRUE;

    if (gTcgBattleState.pendingFaintAnimMask == 0)
    {
        if (!Tcg_ResolveFaints(TRUE))
            return FALSE;
        if (gBattleOutcome != 0)
        {
            gTcgBattleState.pendingFaintAnimMask = 0;
            gTcgBattleState.pendingPromotionSide = 0xFF;
                    return FALSE;
        }
        if (TcgHandlePendingPromotion())
            return TRUE;
        if (gTcgBattleState.pendingFaintAnimMask == 0)
            return FALSE;
    }

    if (TcgPromotion_ContinueFaint())
        return TRUE;

    return FALSE;
}

void TcgApplyPendingSwitchDamage(void)
{
    u8 side = gTcgBattleState.pendingSwitchDamageSide;
    u8 slot = gTcgBattleState.pendingSwitchDamageSlot;
    u8 amount = gTcgBattleState.pendingSwitchDamageAmount;

    if (amount == 0)
        return;

    gTcgBattleState.pendingSwitchDamageSide = 0;
    gTcgBattleState.pendingSwitchDamageSlot = 0;
    gTcgBattleState.pendingSwitchDamageAmount = 0;

    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return;

    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    u16 hp = GetMonData(&party[slot], MON_DATA_HP);
    if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE || hp == 0)
        return;

    hp = (hp > amount) ? (hp - amount) : 0;
    TcgCard_SetHp(&party[slot], hp);
    if (slot == 0)
    {
        enum BattlerId battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
            ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
        if (battler < gBattlersCount)
            gBattleMons[battler].hp = hp;
    }

    TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_SINKHOLE);
    Tcg_ResolveFaints(TRUE);
}

bool8 DrawCardForPlayer(void)
{
    if (gTcgBattleState.playerDeckRemainingCount == 0)
        return FALSE; // TCG Pocket: no deck-out loss
    if (TcgHand_GetCount() >= TCG_HAND_MAX)
        return FALSE; // Cards stay in the deck when the hand is full

    u16 drawn = gTcgBattleState.playerDeckRemaining[0];
    for (u32 i = 0; i + 1 < gTcgBattleState.playerDeckRemainingCount; i++)
        gTcgBattleState.playerDeckRemaining[i] = gTcgBattleState.playerDeckRemaining[i + 1];
    gTcgBattleState.playerDeckRemaining[gTcgBattleState.playerDeckRemainingCount - 1] = 0;
    gTcgBattleState.playerDeckRemainingCount--;

    TcgHand_AddCard(drawn);
    return TRUE;
}

bool8 DrawCardForOpponent(void)
{
    if (gTcgBattleState.opponentDeckRemainingCount == 0)
        return FALSE;
    if (gTcgBattleState.opponentHandCount >= 10)
        return FALSE;

    u16 drawn = gTcgBattleState.opponentDeckRemaining[0];
    for (u32 i = 0; i + 1 < gTcgBattleState.opponentDeckRemainingCount; i++)
        gTcgBattleState.opponentDeckRemaining[i] = gTcgBattleState.opponentDeckRemaining[i + 1];
    gTcgBattleState.opponentDeckRemaining[gTcgBattleState.opponentDeckRemainingCount - 1] = 0;
    gTcgBattleState.opponentDeckRemainingCount--;

    TcgOpponentHandAdd(drawn);
    return TRUE;
}

bool8 TcgOpponentHandAdd(u16 cardId)
{
    if (cardId == 0 || gTcgBattleState.opponentHandCount >= 10)
        return FALSE;

    gTcgBattleState.opponentHand[gTcgBattleState.opponentHandCount] = cardId;
    gTcgBattleState.opponentHandCount++;
    return TRUE;
}

// One fail-safe boundary for every hand/deck mutation. Trainer cards and
// Powers can add cards through several paths; a stale count must never turn
// into an out-of-bounds write that poisons gParties or the animation cache.
void TcgClampHandState(void)
{
    if (gTcgBattleState.opponentHandCount > 10)
        gTcgBattleState.opponentHandCount = 10;
    if (TcgHand_GetCount() > TCG_HAND_MAX)
        gTcgHand.count = TCG_HAND_MAX;
    if (gTcgBattleState.playerDeckRemainingCount > DECK_SIZE)
        gTcgBattleState.playerDeckRemainingCount = DECK_SIZE;
    if (gTcgBattleState.opponentDeckRemainingCount > DECK_SIZE)
        gTcgBattleState.opponentDeckRemainingCount = DECK_SIZE;
    if (gTcgBattleState.playerDiscardCount > DECK_SIZE)
        gTcgBattleState.playerDiscardCount = DECK_SIZE;
    if (gTcgBattleState.opponentDiscardCount > DECK_SIZE)
        gTcgBattleState.opponentDiscardCount = DECK_SIZE;

    for (u8 i = gTcgBattleState.opponentHandCount; i < 10; i++)
        gTcgBattleState.opponentHand[i] = 0;
}

// A corrupt/absent party slot must never reach the animation or species
// tables. This is a last line of defence; the writers are fixed at source.
void TcgSanitizeBattleSpecies(void)
{
    for (u8 b = 0; b < gBattlersCount; b++)
    {
        u32 index = gBattlerPartyIndexes[b];
        struct Pokemon *mon;
        u16 species;

        if (index >= PARTY_SIZE)
            continue;
        mon = &GetBattlerParty(b)[index];
        species = GetMonData(mon, MON_DATA_SPECIES);
        if (species >= NUM_SPECIES)
        {
            ZeroMonData(mon);
            gBattleMons[b].species = SPECIES_NONE;
            gBattleMons[b].hp = 0;
            gAbsentBattlerFlags |= (1u << b);
        }
        else if (gBattleMons[b].species >= NUM_SPECIES)
        {
            gBattleMons[b].species = SPECIES_NONE;
            gBattleMons[b].hp = 0;
            gAbsentBattlerFlags |= (1u << b);
        }
    }
}

static void TcgPowerHealSlot(u8 side, u8 slot, u16 amount)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    u16 hp = GetMonData(&party[slot], MON_DATA_HP);
    u16 maxHp = GetMonData(&party[slot], MON_DATA_MAX_HP);

    if (hp == 0 || hp >= maxHp)
        return;
    hp += amount;
    if (hp > maxHp)
        hp = maxHp;
    TcgCard_SetHp(&party[slot], hp);
    if (slot == 0)
    {
        enum BattlerId b = (side == B_SIDE_PLAYER) ? GetBattlerAtPosition(B_POSITION_PLAYER_LEFT) : GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        gBattleMons[b].hp = hp;
    }
}

static void TcgPowerDamageSlot(u8 side, u8 slot, u16 amount)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    u16 hp = GetMonData(&party[slot], MON_DATA_HP);

    // Go Underground prevents attack damage only; Pokemon Power damage and
    // damage-counter movement still reach a Benched Diglett/Dugtrio.
    if (hp == 0)
        return;
    hp = (hp > amount) ? (hp - amount) : 0;
    TcgCard_SetHp(&party[slot], hp);
    if (slot == 0)
    {
        enum BattlerId b = (side == B_SIDE_PLAYER) ? GetBattlerAtPosition(B_POSITION_PLAYER_LEFT) : GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        gBattleMons[b].hp = hp;
    }
}

static EWRAM_DATA u8 sTcgParalysisAppliedSide[MAX_BATTLERS_COUNT];
// Status feedback is queued behind coin-flip/effect lines. Keep the model
// update immediate for battle rules, but defer the healthbox icon pixels until
// the matching message queue drains so the condition never appears before the
// narration that announces it.
static EWRAM_DATA u32 sTcgStatusIconDirtyMask;

void TcgStatus_Reset(void)
{
    for (u8 i = 0; i < MAX_BATTLERS_COUNT; i++)
        sTcgParalysisAppliedSide[i] = 0xFF;
    sTcgStatusIconDirtyMask = 0;
}

static void TcgStatus_RefreshIcon(enum BattlerId battler)
{
    if (battler < MAX_BATTLERS_COUNT)
        sTcgStatusIconDirtyMask &= ~(1u << battler);
    if (battler < gBattlersCount
     && gHealthboxSpriteIds[battler] < MAX_SPRITES
     && gSprites[gHealthboxSpriteIds[battler]].inUse)
        UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_STATUS_ICON);
}

void TcgStatus_FlushPendingIcons(void)
{
    u32 mask = sTcgStatusIconDirtyMask;

    if (mask == 0)
        return;
    for (enum BattlerId b = 0; b < MAX_BATTLERS_COUNT; b++)
    {
        if (mask & (1u << b))
            TcgStatus_RefreshIcon(b);
    }
}

void TcgStatus_ClearPendingIcons(void)
{
    sTcgStatusIconDirtyMask = 0;
}

bool32 TcgStatus_IsIconRefreshPending(enum BattlerId battler)
{
    return battler < MAX_BATTLERS_COUNT
        && (sTcgStatusIconDirtyMask & (1u << battler)) != 0;
}

void TcgStatus_Set(enum BattlerId battler, u32 status)
{
    if (battler >= gBattlersCount)
        return;
    if (!TcgSideCanReceiveStatus(GetBattlerSide(battler), 0))
        return;

    if (status & STATUS1_PARALYSIS)
        sTcgParalysisAppliedSide[battler] = gTcgBattleState.currentTurnSide;
    gBattleMons[battler].status1 = status;
    SetMonData(GetBattlerMon(battler), MON_DATA_STATUS, &gBattleMons[battler].status1);
    sTcgStatusIconDirtyMask |= (1u << battler);
}

void TcgStatus_Clear(enum BattlerId battler, u32 status)
{
    if (battler >= gBattlersCount)
        return;

    gBattleMons[battler].status1 &= ~status;
    SetMonData(GetBattlerMon(battler), MON_DATA_STATUS, &gBattleMons[battler].status1);
    TcgStatus_RefreshIcon(battler);
}

void TcgStatus_ClearAll(enum BattlerId battler)
{
    if (battler >= gBattlersCount)
        return;

    gBattleMons[battler].status1 = STATUS1_NONE;
    gBattleMons[battler].volatiles.confusionTurns = 0;
    SetMonData(GetBattlerMon(battler), MON_DATA_STATUS, &gBattleMons[battler].status1);
    TcgStatus_RefreshIcon(battler);
}

void TcgStatus_SyncFromParty(enum BattlerId battler)
{
    if (battler >= gBattlersCount)
        return;

    // A menu rebuild or a field refresh can rewrite gBattleMons from the
    // party. Re-read the authoritative status before the next action so a
    // condition applied by the previous move cannot be lost. While a status
    // message is still queued, keep the healthbox icon pending for the
    // message drain instead of exposing it early.
    gBattleMons[battler].status1 = GetMonData(GetBattlerMon(battler), MON_DATA_STATUS);
    if (!TcgStatus_IsIconRefreshPending(battler))
        TcgStatus_RefreshIcon(battler);
}

void TcgStatus_SetConfusion(enum BattlerId battler, u8 turns)
{
    if (battler >= gBattlersCount)
        return;
    if (!TcgSideCanReceiveStatus(GetBattlerSide(battler), 0))
        return;

    gBattleMons[battler].volatiles.confusionTurns = turns;
}

void TcgClearBattlerEffects(enum BattlerId battler)
{
    if (battler >= gBattlersCount)
        return;

    // Clear the conditions and the card-attack residuals tied to this Active.
    // The TCG engine has no Baton Pass: switching, evolving or promoting a
    // replacement never carries these effects to the incoming Pokémon.
    TcgStatus_ClearAll(battler);
    gBattleMons[battler].volatiles.disabledMove = MOVE_NONE;
    gBattleMons[battler].volatiles.disableTimer = 0;
    // Substitute is not a TCG mechanic. A stale volatile/behindSubstitute flag
    // made a retreated/evolved card render as the Substitute doll.
    gBattleMons[battler].volatiles.substitute = 0;
    gBattleMons[battler].volatiles.substituteHP = 0;
    if (gBattleSpritesDataPtr != NULL)
    {
        gBattleSpritesDataPtr->battlerData[battler].behindSubstitute = FALSE;
        gBattleSpritesDataPtr->battlerData[battler].transformSpecies = SPECIES_NONE;
    }
    gTcgBattleState.blindTarget[battler] = 0;
    gTcgBattleState.defenderBonus[battler] = 0;
    gTcgBattleState.attackShield[battler] = 0;
    gTcgBattleState.plusPowerBonus[battler] = 0;
    gTcgBattleState.nextAttackBoost[battler] = 0;
    gTcgBattleState.nextAttackBoostTurn[battler] = 0;
    gTcgBattleState.halveNextDamage[battler] = 0;
    gTcgBattleState.mirrorShellActive[battler] = 0;
    gTcgBattleState.mirrorShellReflectDamage[battler] = 0;
    // Paralysis bookkeeping is scoped to the condition owner. The condition
    // itself is gone, so a stale "applied this turn" marker must not leak into
    // the next Pokémon that occupies this battler.
    sTcgParalysisAppliedSide[battler] = 0xFF;
}

static void TcgPowerSetStatus(u8 side, u32 status)
{
    enum BattlerId b = (side == B_SIDE_PLAYER) ? GetBattlerAtPosition(B_POSITION_PLAYER_LEFT) : GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
    TcgStatus_Set(b, status);
}

static bool8 TcgPowerDrawMatching(u8 side, u8 cardType, u16 species)
{
    u16 *deck = (side == B_SIDE_PLAYER)
        ? gTcgBattleState.playerDeckRemaining : gTcgBattleState.opponentDeckRemaining;
    u8 *deckCount = (side == B_SIDE_PLAYER)
        ? &gTcgBattleState.playerDeckRemainingCount : &gTcgBattleState.opponentDeckRemainingCount;

    for (u32 i = 0; i < *deckCount; i++)
    {
        u16 cid = deck[i];
        const struct TcgCardInfo *info = GetTcgCardInfo(cid);
        if (info == NULL)
            continue;
        if (cardType != 0xFF && info->cardType != cardType)
            continue;
        if (species != SPECIES_NONE && info->species != species)
            continue;
        if (side == B_SIDE_PLAYER && TcgHand_GetCount() >= TCG_HAND_MAX)
            return FALSE;
        if (side == B_SIDE_OPPONENT && gTcgBattleState.opponentHandCount >= 10)
            return FALSE;
        for (u32 j = i; j + 1 < *deckCount; j++)
            deck[j] = deck[j + 1];
        deck[*deckCount - 1] = 0;
        (*deckCount)--;
        if (side == B_SIDE_PLAYER)
            TcgHand_AddCard(cid);
        else
            TcgOpponentHandAdd(cid);
        return TRUE;
    }
    return FALSE;
}


bool8 TcgToxicGasActive(void)
{
    // Toxic Gas is a passive Power on the base Muk card. It stops working
    // while Goop Gas nullifies all Powers.
    if (gTcgBattleState.goopGasActive[B_SIDE_PLAYER]
     || gTcgBattleState.goopGasActive[B_SIDE_OPPONENT])
        return FALSE;

    for (u8 battler = 0; battler < gBattlersCount; battler++)
    {
        if (!IsBattlerAlive(battler)
         || GetMonCardId(GetBattlerMon(battler)) != CARD_MUK)
            continue;
        // Muk's Toxic Gas stops while Muk is Asleep, Confused or Paralyzed.
        if (gBattleMons[battler].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
            continue;
        if (gBattleMons[battler].volatiles.confusionTurns > 0)
            continue;
        return TRUE;
    }
    return FALSE;
}

bool8 TcgSideActiveHasPower(u8 side, u16 powerId)
{
    enum BattlerId battler;
    struct Pokemon *party;
    const struct TcgCardInfo *info;

    if (side >= NUM_BATTLE_SIDES)
        return FALSE;
    if (gTcgBattleState.powerBlockedSide[side])
        return FALSE;

    // Goop Gas Attack nullifies every Pokémon Power while it is active.
    if (gTcgBattleState.goopGasActive[side] || gTcgBattleState.goopGasActive[side ^ 1])
        return FALSE;
    // Toxic Gas nullifies every other Pokémon Power while Muk is Active.
    if (powerId != 11 && TcgToxicGasActive())
        return FALSE;

    battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
    if (battler >= gBattlersCount)
        return FALSE;
    party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    // A fainted Active is no longer a Pokémon in play and cannot keep a
    // passive Power running while the promotion is pending.
    if (GetMonData(&party[0], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[0], MON_DATA_HP) == 0)
        return FALSE;
    // Active Powers stop working while their owner is Asleep, Paralyzed or
    // Confused.
    if ((gBattleMons[battler].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
     || gBattleMons[battler].volatiles.confusionTurns > 0)
        return FALSE;

    info = GetTcgCardInfo(GetMonCardId(&party[0]));
    return info != NULL && TcgChallenges_GetCardPowerId(info) == powerId;
}

bool8 TcgSideHasPowerOnField(u8 side, u16 powerId)
{
    struct Pokemon *party;

    if (side >= NUM_BATTLE_SIDES)
        return FALSE;
    if (gTcgBattleState.powerBlockedSide[side])
        return FALSE;
    // Goop Gas Attack and Toxic Gas nullify every other Pokémon Power while
    // they are active.
    if (gTcgBattleState.goopGasActive[side] || gTcgBattleState.goopGasActive[side ^ 1])
        return FALSE;
    if (TcgToxicGasActive())
        return FALSE;
    party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];

    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        const struct TcgCardInfo *info;
        if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
         || GetMonData(&party[slot], MON_DATA_HP) == 0)
            continue;
        info = GetTcgCardInfo(GetMonCardId(&party[slot]));
        if (info != NULL && TcgChallenges_GetCardPowerId(info) == powerId)
        {
            if (slot == 0)
            {
                enum BattlerId b = GetBattlerAtPosition(side == B_SIDE_PLAYER
                    ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
                if ((gBattleMons[b].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
                 || gBattleMons[b].volatiles.confusionTurns > 0)
                    continue;
            }
            return TRUE;
        }
    }
    return FALSE;
}

bool8 TcgSideCanReceiveStatus(u8 side, u8 slot)
{
    struct Pokemon *party;
    const struct TcgCardInfo *info;

    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return FALSE;
    party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[slot], MON_DATA_HP) == 0)
        return FALSE;
    info = GetTcgCardInfo(GetMonCardId(&party[slot]));
    // Goop Gas Attack / Toxic Gas nullify Thick Skinned like any other Power.
    if (gTcgBattleState.goopGasActive[side] || gTcgBattleState.goopGasActive[side ^ 1]
     || TcgToxicGasActive())
        return TRUE;
    // Snorlax/Ursaring: Thick Skinned.
    return info == NULL || TcgChallenges_GetCardPowerId(info) != 54;
}

#if TESTING
// Zero-initialized so the test linker script (which does not map .data for
// src/*.o) keeps this in .bss. 0 = real RNG, 1 = tails, 2 = heads.
static u8 sTcgTestCoinOverride;

void TcgTest_SetCoinOverride(s8 value)
{
    sTcgTestCoinOverride = (value < 0) ? 0 : (value != 0 ? 2 : 1);
}

static bool32 TcgCoinRoll(void)
{
    if (sTcgTestCoinOverride != 0)
        return sTcgTestCoinOverride == 2;
    return (Random() % 2) == 0;
}
#else
static bool32 TcgCoinRoll(void)
{
    return (Random() % 2) == 0;
}
#endif

bool32 TcgCoinFlip(void)
{
    bool32 heads = TcgCoinRoll();

    TcgUi_ShowMessageAuto(B_WIN_MSG, heads ? TCG_TEXT_COIN_HEADS : TCG_TEXT_COIN_TAILS);
    return heads;
}

void TcgHandleManualRetreatTriggers(u8 side, u8 retreatedSlot)
{
    u8 foeSide;
    struct Pokemon *ownParty;
    struct Pokemon *foeParty;
    const struct TcgCardInfo *retreatedInfo;

    if (side >= NUM_BATTLE_SIDES || retreatedSlot >= MAX_FIELD_POKEMON)
        return;

    foeSide = side ^ 1;
    ownParty = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];

    // Dark Dugtrio: Sinkhole. Tails damages the Pokémon that just retreated.
    // This is Power damage, not attack damage, so Go Underground does not
    // prevent it.
    if (TcgSideActiveHasPower(foeSide, 29) && !TcgCoinFlip())
    {
        u16 hp = GetMonData(&ownParty[retreatedSlot], MON_DATA_HP);
        if (hp > 0)
        {
            hp = (hp > 20) ? hp - 20 : 0;
            TcgCard_SetHp(&ownParty[retreatedSlot], hp);
            TcgUi_ShowMessage(B_WIN_MSG, TCG_TEXT_SINKHOLE);
            Tcg_ResolveFaints(FALSE);
        }
    }

    // Dark Ivysaur: Vine Pull. The Power belongs to the Pokémon that retreated
    // and is therefore read from its new Bench slot. It is still a Pokémon
    // Power, so Goop Gas/Toxic Gas nullify it.
    if (gTcgBattleState.goopGasActive[side] || gTcgBattleState.goopGasActive[foeSide]
     || TcgToxicGasActive())
        return;
    retreatedInfo = GetTcgCardInfo(GetMonCardId(&ownParty[retreatedSlot]));
    if (retreatedInfo == NULL || TcgChallenges_GetCardPowerId(retreatedInfo) != 1)
        return;

    foeParty = (foeSide == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    for (u8 s = 1; s < MAX_FIELD_POKEMON; s++)
    {
        if (GetMonData(&foeParty[s], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&foeParty[s], MON_DATA_HP) > 0)
        {
            if (TcgForceSwitchSide(foeSide, s))
            {
                u8 line[64];
                u8 name[TCG_SLOT_NAME_BUFFER_LEN];
                u8 *ptr = StringCopy(line, COMPOUND_STRING("Vine Pull dragged out\n"));
                TcgMessage_GetSlotName(foeSide, 0, name);
                ptr = StringCopy(ptr, name);
                *ptr++ = CHAR_EXCL_MARK;
                *ptr = EOS;
                TcgUi_ShowMessageEx(B_WIN_MSG, line, 60);
            }
            break;
        }
    }
}

u8 GetTcgRetreatCost(u8 side)
{
    const struct TcgCardInfo *info;
    s16 cost;

    if (side >= NUM_BATTLE_SIDES)
        return 0;
    info = GetTcgCardInfo(GetMonCardId(&gParties[side == B_SIDE_PLAYER
        ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A][0]));
    if (info == NULL)
        return 0;

    cost = info->retreatCost;
    if (TcgSideActiveHasPower(side ^ 1, 12)) // Dark Muk: Sticky Goo
        cost += 2;
    if (TcgSideHasPowerOnField(side, 53)) // Dodrio: Retreat Aid
        cost -= 1;
    if (cost < 0)
        cost = 0;
    return cost;
}

u8 GetTcgPlayerRetreatCost(void)
{
    return GetTcgRetreatCost(B_SIDE_PLAYER);
}

s8 GetTcgPuppetMasterHypnoSlot(u8 side)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
         || GetMonData(&party[slot], MON_DATA_HP) == 0)
            continue;
        const struct TcgCardInfo *info = GetTcgCardInfo(GetMonCardId(&party[slot]));
        if (info != NULL && TcgChallenges_GetCardPowerId(info) == 45)
            return slot;
    }
    return -1;
}

const struct TcgCardInfo *GetTcgEffectiveBattleCard(u8 battler)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(GetMonCardId(GetBattlerMon(battler)));
    if (info == NULL || info->cardId != CARD_CLEFAIRY_DOLL)
        return info;

    u8 side = GetBattlerSide(battler);
    s8 hypnoSlot = GetTcgPuppetMasterHypnoSlot(side);
    if (hypnoSlot < 0)
        return info;

    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    const struct TcgCardInfo *hypno = GetTcgCardInfo(GetMonCardId(&party[hypnoSlot]));
    return (hypno != NULL) ? hypno : info;
}

// TCG damage and effects are card properties, not vanilla move categories.
// Several cards intentionally share a STATUS move from moves_info.h while the
// card itself deals damage (for example Leech Seed) or has a TCG effect with
// zero printed damage. These helpers are the authoritative check for the move
// resolution pipeline.
// Authoritative card-slot resolution. A card can share one vanilla move ID
// between its two attacks; the move ID alone is then ambiguous. When that
// happens, fall back to the submitted move position, removing the Pokemon
// Power offset used by the four-slot menus (Power, move 1, move 2, Retreat).
u8 TcgMove_GetCardMoveSlot(enum BattlerId battler, enum Move move)
{
    const struct TcgCardInfo *info = GetTcgEffectiveBattleCard(battler);

    u16 move1, move2;

    if (info == NULL)
        return 0xFF;
    move1 = TcgChallenges_GetAttackMove(info, 0);
    move2 = TcgChallenges_GetAttackMove(info, 1);
    if (move1 != move && move2 != move)
        return 0xFF;

    if (move1 == move2)
    {
        u8 pos = 0;

        if (gBattleStruct != NULL && battler < MAX_BATTLERS_COUNT)
            pos = gBattleStruct->chosenMovePositions[battler];
        if (TcgChallenges_GetCardPowerId(info) != 0 && pos > 0)
            pos--;
        return (pos == 0) ? 0 : 1;
    }

    return (move == move2) ? 1 : 0;
}

// Full printed TCG attack name. The vanilla gMoveNames table is truncated to
// MOVE_NAME_LENGTH, which cut card names such as "Mysterious Powder" in the
// "<Pokemon> used <move>!" line.
const u8 *TcgMove_GetCardMoveName(enum BattlerId battler, enum Move move)
{
    const struct TcgCardInfo *info = GetTcgEffectiveBattleCard(battler);
    u8 slot = TcgMove_GetCardMoveSlot(battler, move);

    const u8 *name;

    if (info == NULL || slot == 0xFF)
        return NULL;
    name = TcgChallenges_GetAttackName(info, slot);
    return (name != NULL && name[0] != EOS) ? name : NULL;
}

bool8 TcgMove_GetCardEffect(enum BattlerId battler, enum Move move, u16 *effect, u16 *damage)
{
    const struct TcgCardInfo *info = GetTcgEffectiveBattleCard(battler);
    u8 slot = TcgMove_GetCardMoveSlot(battler, move);

    if (info == NULL || slot == 0xFF)
        return FALSE;
    if (effect != NULL)
        *effect = TcgChallenges_GetAttackEffect(info, slot);
    if (damage != NULL)
        *damage = TcgChallenges_GetAttackDamage(info, slot);
    return TRUE;
}

bool8 TcgMove_IsDamaging(enum BattlerId battler, enum Move move)
{
    u16 damage = 0;

    return TcgMove_GetCardEffect(battler, move, NULL, &damage) && damage > 0;
}

bool8 TcgMove_HasTcgEffect(enum BattlerId battler, enum Move move)
{
    u16 effect = EFFECT_HIT;

    return TcgMove_GetCardEffect(battler, move, &effect, NULL) && effect != EFFECT_HIT;
}

bool8 TcgMove_IsCardMove(enum BattlerId battler, enum Move move)
{
    return TcgMove_GetCardMoveSlot(battler, move) != 0xFF;
}

bool8 TcgMove_UsesCardEffect(enum BattlerId battler, enum Move move)
{
    return TcgMove_IsDamaging(battler, move) || TcgMove_HasTcgEffect(battler, move);
}

const u8 *TcgMove_GetBattleScript(enum BattlerId battler, enum Move move)
{
    // Card attacks own their damage, coin flips and Special Conditions through
    // the TCG effect switch. Never let a shared vanilla move id select a
    // vanilla status/stat-change/trap script for a card attack: those scripts
    // re-apply the effect, duplicate the message, or expect a state transition
    // that the TCG pipeline never entered.
    if ((gBattleTypeFlags & BATTLE_TYPE_TCG)
     && TcgMove_IsCardMove(battler, move))
        return BattleScript_EffectHit;

    return GetMoveBattleScript(move);
}

void TcgRefreshPuppetMasterMoves(void)
{
    enum BattlerId battler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
    if (battler >= gBattlersCount)
        return;

    struct Pokemon *active = &gParties[B_TRAINER_PLAYER][0];
    for (u8 i = 0; i < MAX_MON_MOVES; i++)
        gBattleMons[battler].moves[i] = GetMonData(active, MON_DATA_MOVE1 + i);

    const struct TcgCardInfo *doll = GetTcgCardInfo(GetMonCardId(active));
    if (doll == NULL || doll->cardId != CARD_CLEFAIRY_DOLL)
        return;

    s8 hypnoSlot = GetTcgPuppetMasterHypnoSlot(B_SIDE_PLAYER);
    if (hypnoSlot < 0)
        return;

    const struct TcgCardInfo *hypno = GetTcgCardInfo(GetMonCardId(&gParties[B_TRAINER_PLAYER][hypnoSlot]));
    if (hypno == NULL)
        return;

    gBattleMons[battler].moves[0] = TcgChallenges_GetAttackMove(hypno, 0);
    gBattleMons[battler].moves[1] = TcgChallenges_GetAttackMove(hypno, 1);
    gBattleMons[battler].moves[2] = MOVE_RETREAT;
    gBattleMons[battler].moves[3] = MOVE_NONE;
}

static void TcgApplyCardPreservingDamage(struct Pokemon *mon, u16 cardId, u8 side)
{
    u16 hp = GetMonData(mon, MON_DATA_HP);
    u16 maxHp = GetMonData(mon, MON_DATA_MAX_HP);
    u16 damage = (maxHp > hp) ? (maxHp - hp) : 0;

    if (side == B_SIDE_PLAYER)
        CreateTempMonFromCardId(mon, cardId);
    else
        CreateTempMonFromCardIdNoShiny(mon, cardId);

    u16 newMaxHp = GetMonData(mon, MON_DATA_MAX_HP);
    u16 newHp = (newMaxHp > damage) ? (newMaxHp - damage) : 0;
    TcgCard_SetHp(mon, newHp);
    u32 zeroStatus = 0;
    SetMonData(mon, MON_DATA_STATUS, &zeroStatus);
}

u8 TcgPowerAnimation(u16 powerId)
{
    // Thematic general-animation table. Repeats are intentional only within
    // the same visual family (heal, damage, search, switch, protection).
    static const u8 sAnimations[61] = {
        [1] = B_ANIM_SLIDE_OFFSCREEN,
        [2] = B_ANIM_SIMPLE_HEAL,
        [3] = B_ANIM_AQUA_RING_HEAL,
        [4] = B_ANIM_PROTECTED_ITSELF,
        [5] = B_ANIM_LEECH_SEED_DRAIN,
        [6] = B_ANIM_MON_HIT,
        [7] = B_ANIM_FOG_CONTINUES,
        [8] = B_ANIM_WISH_HEAL,
        [9] = B_ANIM_MAGIC_ROOM,
        [10] = B_ANIM_FORM_CHANGE,
        [11] = B_ANIM_SEA_OF_FIRE,
        [12] = B_ANIM_SYRUP_BOMB_SPEED_DROP,
        [13] = B_ANIM_SALT_CURE_DAMAGE,
        [14] = B_ANIM_TOTEM_FLARE,
        [15] = B_ANIM_MEGA_EVOLUTION,
        [16] = B_ANIM_TOTEM_FLARE, // Firegiver: fire-themed, no Safari Pokeblock
        [17] = B_ANIM_RAIN_CONTINUES,
        [18] = B_ANIM_SMOKEBALL_ESCAPE,
        [19] = B_ANIM_HELD_ITEM_BERRY,
        [20] = B_ANIM_ULTRA_BURST,
        [21] = B_ANIM_SILPH_SCOPED,
        [22] = B_ANIM_PRIMAL_REVERSION,
        [23] = B_ANIM_ROCK_THROW,
        [24] = B_ANIM_AFFECTION_HANGED_ON,
        [25] = B_ANIM_SNOW_CONTINUES,
        [26] = B_ANIM_ITEM_STEAL,
        [27] = B_ANIM_ZMOVE_ACTIVATE,
        [28] = B_ANIM_FOG_CONTINUES,
        [29] = B_ANIM_TURN_TRAP,
        [30] = B_ANIM_GHOST_GET_OUT,
        [31] = B_ANIM_STATS_CHANGE,
        [32] = B_ANIM_SHELL_TRAP_SETUP,
        [33] = B_ANIM_HANGED_ON,
        [34] = B_ANIM_FORM_CHANGE_INSTANT,
        [35] = B_ANIM_STRONG_WINDS,
        [36] = B_ANIM_ITEM_KNOCKOFF,
        [37] = B_ANIM_INGRAIN_HEAL,
        [38] = B_ANIM_LEECH_SEED_DRAIN,
        [39] = B_ANIM_SNATCH_MOVE,
        [40] = B_ANIM_ILLUSION_OFF,
        [41] = B_ANIM_SALT_CURE_DAMAGE,
        [42] = B_ANIM_ULTRA_BURST,
        [43] = B_ANIM_SYRUP_BOMB_SPEED_DROP,
        [44] = B_ANIM_FOG_CONTINUES,
        [45] = B_ANIM_TRICK_ROOM,
        [46] = B_ANIM_PROTECTED_ITSELF,
        [47] = B_ANIM_HANGED_ON,
        [48] = B_ANIM_SEA_OF_FIRE,
        [49] = B_ANIM_PROTECTED_ITSELF,
        [50] = B_ANIM_WISH_HEAL,
        [51] = B_ANIM_PROTECTED_ITSELF,
        [52] = B_ANIM_INGRAIN_HEAL,
        [53] = B_ANIM_TAILWIND,
        [54] = B_ANIM_PROTECTED_ITSELF,
        [55] = B_ANIM_PROTECTED_ITSELF,
        [56] = B_ANIM_FOCUS_PUNCH_SETUP,
        [57] = B_ANIM_HELD_ITEM_BERRY,
        [58] = B_ANIM_ITEM_KNOCKOFF,
        [59] = B_ANIM_SLIDE_OFFSCREEN,
        [60] = B_ANIM_GHOST_GET_OUT,
    };

    if (powerId == 0 || powerId > 60)
        return B_ANIM_STATS_CHANGE;
    return sAnimations[powerId];
}

bool8 TcgPowerIsManuallyActivatable(u16 powerId)
{
    switch (powerId)
    {
    case 2:  // Solar Power
    case 3:  // Energy Trans
    case 7:  // Pollen Stench
    case 8:  // Heal
    case 10: // Shift
    case 13: // Poison Mist
    case 14: // Gather Fire
    case 17: // Rain Dance
    case 18: // Cowardice
    case 19: // Rebirth
    case 22: // Prehistoric Dream
    case 23: // Fossil Guidance
    case 26: // Magnet
    case 30: // Peek
    case 34: // Fossilize
    case 36: // Matter Exchange
    case 43: // Play Tricks
    case 37: // Damage Swap
    case 38: // Strange Behavior
    case 41: // Curse
    case 44: // Long-Distance Hypnosis
    case 50: // Trickery
    case 52: // Helping Hand
    case 56: // Evolutionary Light
    case 58: // Special Delivery
    case 59: // Step In
        return TRUE;
    default:
        return FALSE;
    }
}

// H3.85: Powers whose card text lets the player choose the field target. The
// selector runs before the Power animation/resolution; the chosen slot is
// stored in pendingPowerTargetSlot. The AI and any scripted path leave it at
// 0xFF and keep their deterministic fallback.
bool8 TcgPower_NeedsFieldTarget(u16 powerId)
{
    if (powerId == 10)
        return TRUE;
    switch (powerId)
    {
    case 8:  // Heal: choose which of your Pokémon recovers 10 HP
    case 17: // Rain Dance: choose the Water Pokémon
        return TRUE;
    default:
        return FALSE;
    }
}

bool8 TcgPower_IsValidTarget(u8 side, u8 slot, u16 powerId)
{
    struct Pokemon *party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    const struct TcgCardInfo *info;

    if (side >= NUM_BATTLE_SIDES || slot >= MAX_FIELD_POKEMON)
        return FALSE;
    if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[slot], MON_DATA_HP) == 0)
        return FALSE;

    if (powerId == 10)
        return slot != gTcgBattleState.pendingPowerSourceSlot
            && TcgSlotEffectiveType(side, slot) != ENERGY_COLORLESS;

    info = GetTcgCardInfo(GetMonCardId(&party[slot]));
    switch (powerId)
    {
    case 8: // Heal: any of your living Pokémon with damage
        return GetMonData(&party[slot], MON_DATA_HP)
             < GetMonData(&party[slot], MON_DATA_MAX_HP);
    case 17:
        return info != NULL && TcgChallenges_GetCardEnergyType(info) == ENERGY_WATER
            && gTcgBattleState.slotEnergyCount[side][slot] < 4;
    default:
        return TRUE;
    }
}

static struct Pokemon *TcgPowerParty(u8 side)
{
    return (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
}

static bool8 TcgPowerSlotAlive(u8 side, u8 slot)
{
    struct Pokemon *party = TcgPowerParty(side);

    return slot < MAX_FIELD_POKEMON
        && GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE
        && GetMonData(&party[slot], MON_DATA_HP) > 0;
}

static bool8 TcgPowerBenchAlive(u8 side)
{
    for (u8 s = 1; s < MAX_FIELD_POKEMON; s++)
        if (TcgPowerSlotAlive(side, s))
            return TRUE;
    return FALSE;
}

static bool8 TcgPowerBenchSpace(u8 side)
{
    for (u8 s = 1; s < MAX_FIELD_POKEMON; s++)
        if (!TcgPowerSlotAlive(side, s))
            return TRUE;
    return FALSE;
}

static u8 TcgPowerHandCount(u8 side)
{
    return (side == B_SIDE_PLAYER) ? TcgHand_GetCount() : gTcgBattleState.opponentHandCount;
}

static u8 TcgPowerDeckCount(u8 side)
{
    return (side == B_SIDE_PLAYER) ? gTcgBattleState.playerDeckRemainingCount
                                   : gTcgBattleState.opponentDeckRemainingCount;
}

static u8 TcgPowerDiscardCount(u8 side)
{
    return (side == B_SIDE_PLAYER) ? gTcgBattleState.playerDiscardCount
                                   : gTcgBattleState.opponentDiscardCount;
}

static bool8 TcgPowerDeckHasType(u8 side, u8 cardType)
{
    u8 count = TcgPowerDeckCount(side);
    u16 *deck = (side == B_SIDE_PLAYER) ? gTcgBattleState.playerDeckRemaining
                                        : gTcgBattleState.opponentDeckRemaining;

    for (u8 i = 0; i < count; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(deck[i]);
        if (info != NULL && (cardType == 0xFF || info->cardType == cardType))
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgPowerDeckHasSpecies(u8 side, u16 species)
{
    u8 count = TcgPowerDeckCount(side);
    u16 *deck = (side == B_SIDE_PLAYER) ? gTcgBattleState.playerDeckRemaining
                                        : gTcgBattleState.opponentDeckRemaining;

    for (u8 i = 0; i < count; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(deck[i]);
        if (info != NULL && info->species == species)
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgPowerDiscardHasType(u8 side, u8 cardType)
{
    u8 count = TcgPowerDiscardCount(side);
    u16 *discard = (side == B_SIDE_PLAYER) ? gTcgBattleState.playerDiscardPile
                                           : gTcgBattleState.opponentDiscardPile;

    for (u8 i = 0; i < count; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(discard[i]);
        if (info != NULL && (cardType == 0xFF || info->cardType == cardType))
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgPowerFieldHasDamage(u8 side)
{
    struct Pokemon *party = TcgPowerParty(side);

    for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
    {
        u16 hp, maxHp;
        if (!TcgPowerSlotAlive(side, s))
            continue;
        hp = GetMonData(&party[s], MON_DATA_HP);
        maxHp = GetMonData(&party[s], MON_DATA_MAX_HP);
        if (hp < maxHp)
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgPowerFieldHasFossilEvolution(u8 side)
{
    struct Pokemon *party = TcgPowerParty(side);

    for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
    {
        const struct TcgCardInfo *info;
        u16 bottom;

        if (!TcgPowerSlotAlive(side, s))
            continue;
        info = GetTcgCardInfo(GetMonCardId(&party[s]));
        bottom = gTcgBattleState.fieldCardStack[side][s][0];
        if (bottom == CARD_MYSTERIOUS_FOSSIL)
            return TRUE;
        if (info != NULL
         && (info->species == SPECIES_OMANYTE || info->species == SPECIES_OMASTAR
          || info->species == SPECIES_KABUTO || info->species == SPECIES_KABUTOPS
          || info->species == SPECIES_AERODACTYL))
            return TRUE;
    }
    return FALSE;
}

// Central effect precondition for every manually activatable Pokémon Power.
// Both the player UI (FIGHT gray state) and the rival AI call this predicate;
// ExecutePokemonPower() uses it as the final guard.
bool8 TcgPower_SelectionRequired(u16 powerId)
{
    return powerId == 36 || powerId == 39 || powerId == 58;
}

u8 TcgPower_GetSelectionStageCount(u16 powerId)
{
    if (powerId == 39)
        return TCG_TRAINER_MAX_SELECTIONS;
    if (powerId == 36 || powerId == 58)
        return 1;
    return 0;
}

static void TcgPowerAppendSelection(u16 *out, u8 *count, u8 max,
                                    const u16 *zone, u8 zoneCount, u8 filterSpecies,
                                    const u16 *chosen, u8 chosenCount)
{
    for (u8 i = 0; i < zoneCount && *count < max; i++)
    {
        u16 cid = zone[i];
        const struct TcgCardInfo *info = GetTcgCardInfo(cid);
        u8 before = 0;
        u8 used = 0;

        if (cid == 0 || info == NULL)
            continue;
        if (filterSpecies && info->species == SPECIES_NONE)
            continue;
        for (u8 j = 0; j < i; j++)
            if (zone[j] == cid)
                before++;
        for (u8 j = 0; j < chosenCount; j++)
            if (chosen[j] == cid)
                used++;
        if (before < used)
            continue;
        out[(*count)++] = cid;
    }
}

u8 TcgPower_BuildSelectionList(u16 powerId, u8 side, u8 stage,
                               const u16 *chosen, u8 chosenCount,
                               u16 *out, u8 max)
{
    u16 hand[TCG_HAND_MAX];
    u8 handCount = 0;
    u8 count = 0;

    (void)stage;
    if (side >= NUM_BATTLE_SIDES || out == NULL || max == 0)
        return 0;
    if (side == B_SIDE_PLAYER)
    {
        handCount = TcgHand_GetCount();
        for (u8 i = 0; i < handCount && i < TCG_HAND_MAX; i++)
            hand[i] = TcgHand_GetCard(i);
    }
    else
    {
        handCount = gTcgBattleState.opponentHandCount;
        for (u8 i = 0; i < handCount && i < TCG_HAND_MAX; i++)
            hand[i] = gTcgBattleState.opponentHand[i];
    }

    if (powerId == 36 || powerId == 58)
    {
        TcgPowerAppendSelection(out, &count, max, hand, handCount, FALSE,
                                chosen, chosenCount);
    }
    else if (powerId == 39)
    {
        const u16 *discard = (side == B_SIDE_PLAYER)
            ? gTcgBattleState.playerDiscardPile : gTcgBattleState.opponentDiscardPile;
        u8 discardCount = (side == B_SIDE_PLAYER)
            ? gTcgBattleState.playerDiscardCount : gTcgBattleState.opponentDiscardCount;
        TcgPowerAppendSelection(out, &count, max, discard, discardCount, TRUE,
                                chosen, chosenCount);
    }
    return count;
}

void TcgPower_CancelPendingUse(u8 side)
{
    memset(gTcgBattleState.pendingPowerSelections, 0,
           sizeof(gTcgBattleState.pendingPowerSelections));
    gTcgBattleState.pendingPowerSelectionCount = 0;
    gTcgBattleState.pendingPowerTargetSlot = 0xFF;
    gTcgBattleState.pendingPowerId = 0;
    gTcgBattleState.pendingPowerSourceSlot = 0;
    if (side == B_SIDE_PLAYER)
        TcgTurn_SetBusy(FALSE);
}

bool8 TcgPower_CanActivate(u8 side, u8 slot, u16 powerId)
{
    struct Pokemon *party = TcgPowerParty(side);
    struct Pokemon *foe = TcgPowerParty(side ^ 1);
    enum BattlerId active = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
    enum BattlerId foeActive = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_OPPONENT_LEFT : B_POSITION_PLAYER_LEFT);

    if (!TcgPowerSlotAlive(side, slot))
        return FALSE;

    switch (powerId)
    {
    case 2: // Solar Power: both Actives must have a condition to clear
        return gBattleMons[active].status1 != 0
            || gBattleMons[active].volatiles.confusionTurns > 0
            || gBattleMons[foeActive].status1 != 0
            || gBattleMons[foeActive].volatiles.confusionTurns > 0;

    case 3: // Energy Trans: needs Grass Energy on the Bench
        for (u8 s = 1; s < MAX_FIELD_POKEMON; s++)
            if (gTcgBattleState.slotEnergyByType[side][s][ENERGY_GRASS] > 0)
                return TRUE;
        return FALSE;

    case 6: // Sneak Attack
    case 27: // Peal of Thunder
        return TcgSideHasLivingPokemon(side ^ 1);

    case 7: // Pollen Stench always has a target while the foe Active lives
        return TcgPowerSlotAlive(side ^ 1, 0);

    case 8: // Heal: any of your Pokémon with damage
        for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
        {
            if (TcgPowerSlotAlive(side, s)
             && GetMonData(&party[s], MON_DATA_HP) < GetMonData(&party[s], MON_DATA_MAX_HP))
                return TRUE;
        }
        return FALSE;

    case 10: // Shift: another living non-Colorless Pok mon in play
        for (u8 s2 = 0; s2 < MAX_FIELD_POKEMON; s2++)
        {
            if (!TcgPowerSlotAlive(side, s2) || s2 == slot)
                continue;
            if (TcgSlotEffectiveType(side, s2) != ENERGY_COLORLESS)
                return TRUE;
        }
        for (u8 s2 = 0; s2 < MAX_FIELD_POKEMON; s2++)
        {
            if (TcgPowerSlotAlive(side ^ 1, s2)
             && TcgSlotEffectiveType(side ^ 1, s2) != ENERGY_COLORLESS)
                return TRUE;
        }
        return FALSE;

    case 13: // Poison Mist: raises Poison damage, no target required
        return TRUE;
    case 25: // Quickfreeze
    case 44: // Long-Distance Hypnosis
        return TcgPowerSlotAlive(side ^ 1, 0) && TcgSideCanReceiveStatus(side ^ 1, 0);

    case 14: // Gather Fire: needs Fire Energy on another of your Pokémon
        for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            if (s != slot && gTcgBattleState.slotEnergyByType[side][s][ENERGY_FIRE] > 0)
                return TRUE;
        return FALSE;

    case 15: // Energy Burn: needs non-Fire Energy on this card
        for (u8 t = 0; t < NUM_ENERGY_TYPES; t++)
            if (t != ENERGY_FIRE && gTcgBattleState.slotEnergyByType[side][slot][t] > 0)
                return TRUE;
        return FALSE;

    case 16: // Firegiver always attaches one Fire Energy to itself
        return TRUE;

    case 17: // Rain Dance: needs a living Water Pokémon with room
        for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
        {
            const struct TcgCardInfo *info;
            if (!TcgPowerSlotAlive(side, s))
                continue;
            info = GetTcgCardInfo(GetMonCardId(&party[s]));
            if (info != NULL && TcgChallenges_GetCardEnergyType(info) == ENERGY_WATER
             && gTcgBattleState.slotEnergyCount[side][s] < 4)
                return TRUE;
        }
        return FALSE;

    case 18: // Cowardice is Active-only, needs a replacement and was not just played
        return slot == 0 && TcgPowerBenchAlive(side)
            && !gTcgBattleState.turnMonPlaced[side * PARTY_SIZE + slot];

    case 19: // Rebirth: needs a Staryu in the deck to replace Dark Starmie
        return TcgPowerDeckHasSpecies(side, SPECIES_STARYU);

    case 22: // Prehistoric Dream is only meaningful on a Fossil Pokémon
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(GetMonCardId(&party[slot]));
            return info != NULL
                && (info->species == SPECIES_OMANYTE || info->species == SPECIES_OMASTAR
                 || info->species == SPECIES_KABUTO || info->species == SPECIES_KABUTOPS
                 || info->species == SPECIES_AERODACTYL);
        }

    case 23: // Fossil Guidance needs a Fossil in the discard and hand room
        for (u8 i = 0; i < TcgPowerDiscardCount(side); i++)
        {
            u16 *discard = (side == B_SIDE_PLAYER) ? gTcgBattleState.playerDiscardPile
                                                   : gTcgBattleState.opponentDiscardPile;
            if (discard[i] == CARD_MYSTERIOUS_FOSSIL)
                return TcgPowerHandCount(side) < TCG_HAND_MAX;
        }
        return FALSE;

    case 26: // Magnet: Basic Magnemite from deck onto the Bench
        return TcgPowerBenchSpace(side) && TcgPowerDeckHasSpecies(side, SPECIES_MAGNEMITE);

    case 34: // Fossilize
        return TcgPowerFieldHasFossilEvolution(side);

    case 36: // Matter Exchange
        return TcgPowerHandCount(side) > 0 && TcgPowerDeckCount(side) > 0;

    case 37: // Damage Swap
        return TcgPowerFieldHasDamage(side) && TcgPowerBenchAlive(side);

    case 38: // Strange Behavior: a damaged Pokémon other than Slowbro is the source
        for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
        {
            u16 hp = GetMonData(&party[s], MON_DATA_HP);
            u16 maxHp = GetMonData(&party[s], MON_DATA_MAX_HP);
            if (s != slot && TcgPowerSlotAlive(side, s) && hp < maxHp)
                return TRUE;
        }
        return FALSE;

    case 39: // Reel In needs a Pokémon in the discard and hand room
        return TcgPowerDiscardHasType(side, 0xFF)
            && TcgPowerHandCount(side) < TCG_HAND_MAX;

    case 41: // Curse needs a damaged foe and another foe target
        return GetMonData(&foe[0], MON_DATA_HP) < GetMonData(&foe[0], MON_DATA_MAX_HP)
            && TcgPowerBenchAlive(side ^ 1);

    case 42: // Power of Darkness
        return TcgSideHasLivingPokemon(side ^ 1);

    case 43: // Play Tricks
        return TcgPowerFieldHasDamage(side ^ 1);

    case 30: // Peek: reveal the top deck card, needing Bench room for a Basic
        return TcgPowerDeckCount(side) > 0 && TcgPowerBenchSpace(side);

    case 50: // Trickery: reveal the top 2 cards and keep a Trainer
        return TcgPowerDeckCount(side) > 0 && TcgPowerHandCount(side) < TCG_HAND_MAX;

    case 52: // Helping Hand clears the user's own Active conditions
        return gBattleMons[active].status1 != 0
            || gBattleMons[active].volatiles.confusionTurns > 0;

    case 56: // Evolutionary Light
        return TcgPowerDeckHasType(side, CARD_TYPE_POKEMON_STAGE1)
            || TcgPowerDeckHasType(side, CARD_TYPE_POKEMON_STAGE2);

    case 57: // Healing Wind
        return TcgPowerFieldHasDamage(side);

    case 58: // Special Delivery: needs a hand card and deck room to deliver
        return TcgPowerDeckCount(side) > 0 && TcgPowerDeckCount(side) < DECK_SIZE
            && TcgPowerHandCount(side) > 0;

    case 59: // Step In is Bench-only and needs a living Active
        return slot > 0 && TcgPowerSlotAlive(side, 0);

    case 60: // Summon Minions
        return TcgPowerBenchSpace(side)
            && TcgPowerDeckHasType(side, CARD_TYPE_POKEMON_BASIC);

    default:
        return TRUE;
    }
}

const u8 *TcgPower_GetBlockText(u16 powerId)
{
    switch (powerId)
    {
    case 3:
    case 14:
    case 15:
    case 17:
    case 19:
        return TCG_TEXT_NOT_ENOUGH_ENERGY;
    case 8:
    case 37:
    case 38:
    case 41:
    case 57:
        return TCG_TEXT_TRAINER_NO_DAMAGE;
    case 18:
    case 59:
    case 60:
        return TCG_TEXT_NO_BENCH;
    case 23:
    case 26:
    case 34:
    case 39:
    case 50:
    case 56:
    case 58:
        return TCG_TEXT_TRAINER_DECK_EMPTY;
    default:
        return TCG_TEXT_POWER_NO_TARGET;
    }
}

void TcgTriggerOnPlayPower(u8 side, u8 slot, u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    enum BattlerId battler;

    if (info == NULL || TcgChallenges_GetCardPowerId(info) == 0 || slot >= MAX_FIELD_POKEMON)
        return;
    // Goop Gas Attack and Toxic Gas nullify on-play triggers as well as
    // manually activated Pokémon Powers.
    if (gTcgBattleState.goopGasActive[side] || gTcgBattleState.goopGasActive[side ^ 1])
        return;
    if (TcgToxicGasActive())
        return;

    // Only these Powers have an on-play trigger. Do not announce passive
    // Powers that happen to be printed on the same card.
    switch (TcgChallenges_GetCardPowerId(info))
    {
    case 6:  // Dark Golbat: Sneak Attack
    case 16: // Moltres: Firegiver
    case 25: // Articuno: Quickfreeze
    case 27: // Zapdos: Peal of Thunder
    case 39: // Dark Slowbro: Reel In
    case 42: // Gengar: Power of Darkness
    case 57: // Dragonite: Healing Wind
    case 60: // Dark Dragonite: Summon Minions
        break;
    default:
        return;
    }

    battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);

    // Announce on-play Powers with the same owner -> Power -> result order as
    // manually activated Powers.
    {
        u8 nickname[POKEMON_NAME_LENGTH + 1];
        u8 line[48];
        u8 *ptr;

        GetMonData(&gParties[(side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A][slot],
            MON_DATA_NICKNAME, nickname);
        StringGet_Nickname(nickname);
        ptr = StringCopy(line, nickname);
        ptr = StringCopy(ptr, TCG_TEXT_POWER_POSSESSIVE);
        if (TcgChallenges_GetCardPowerName(info) != NULL)
            ptr = StringCopy(ptr, TcgChallenges_GetCardPowerName(info));
        ptr = StringCopy(ptr, TCG_TEXT_POWER_SUFFIX);
        *ptr = EOS;
        TcgUi_ShowMessage(B_WIN_MSG, line);
    }

    switch (TcgChallenges_GetCardPowerId(info))
    {
    case 57: // Dragonite: Healing Wind heals 20 from each of your Pokémon
        for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            TcgPowerHealSlot(side, s, 20);
        SyncBattlerStructFromPartyMon(battler);
        TcgEffect_ShowText(COMPOUND_STRING("Healing Wind healed\n20 HP from each Pokémon!"), FALSE);
        return;
    case 6:  // Dark Golbat: Sneak Attack
    case 16: // Moltres: Firegiver
    case 25: // Articuno: Quickfreeze
    case 27: // Zapdos: Peal of Thunder
    case 39: // Dark Slowbro: Reel In
    case 60: // Dark Dragonite: Summon Minions
        ExecutePokemonPower(cardId, slot, battler);
        return;
    case 42: // Gengar: Power of Darkness
        if (TcgCoinFlip())
        {
            u8 foeSide = side ^ 1;
            struct Pokemon *foe = (foeSide == B_SIDE_PLAYER)
                ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
            u8 foeSlots[MAX_FIELD_POKEMON];
            u8 count = 0;

            for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            {
                if (GetMonData(&foe[s], MON_DATA_SPECIES) != SPECIES_NONE
                 && GetMonData(&foe[s], MON_DATA_HP) > 0)
                    foeSlots[count++] = s;
            }
            if (count > 0)
            {
                u8 start = Random() % count;
                u8 target = 0xFF;
                u8 name[TCG_SLOT_NAME_BUFFER_LEN];

                for (u8 i = 0; i < count; i++)
                {
                    u8 t = foeSlots[(start + i) % count];
                    TcgMessage_GetSlotName(foeSide, t, name);
                    if (TcgReturnSlotToHand(foeSide, t))
                    {
                        target = t;
                        break;
                    }
                }
                if (target != 0xFF)
                {
                    u8 line[64];
                    u8 *ptr = StringCopy(line, COMPOUND_STRING("Power of Darkness returned\n"));
                    ptr = StringCopy(ptr, name);
                    ptr = StringCopy(ptr, COMPOUND_STRING(" to hand!"));
                    *ptr = EOS;
                    TcgEffect_ShowText(line, FALSE);
                }
                else
                {
                    TcgEffect_ShowText(COMPOUND_STRING("Power of Darkness failed!"), FALSE);
                }
            }
            else
            {
                TcgEffect_ShowText(COMPOUND_STRING("Power of Darkness failed!"), FALSE);
            }
        }
        else
        {
            TcgEffect_ShowText(COMPOUND_STRING("Power of Darkness failed!"), FALSE);
        }
        return;
    default:
        return;
    }
}

static u8 sTcgMovedDamageFrom[TCG_SLOT_NAME_BUFFER_LEN];
static u8 sTcgMovedDamageTo[TCG_SLOT_NAME_BUFFER_LEN];
static bool8 sTcgMovedDamageReady;
static u8 sTcgSummonedNames[2][TCG_SLOT_NAME_BUFFER_LEN];
static u8 sTcgSummonedCount;

static bool8 ExecutePokemonPowerInternal(u16 cardId, u8 slot, u8 battler)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    if (!info || TcgChallenges_GetCardPowerId(info) == 0 || slot >= PARTY_SIZE)
        return FALSE;

    u8 side = GetBattlerSide(battler);
    u8 otherSide = side ^ 1;
    enum BattleTrainer ownTrainer = (side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
    enum BattleTrainer foeTrainer = (side == B_SIDE_PLAYER) ? B_TRAINER_OPPONENT_A : B_TRAINER_PLAYER;
    struct Pokemon *ownParty = gParties[ownTrainer];
    struct Pokemon *foeParty = gParties[foeTrainer];
    enum BattlerId foeBattler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_OPPONENT_LEFT : B_POSITION_PLAYER_LEFT);

    // Wigglytuff: Helping Hand is explicitly a Bench Power.
    if (TcgChallenges_GetCardPowerId(info) == 52 && slot == 0)
        return FALSE;

    if (gTcgBattleState.goopGasActive[side] || gTcgBattleState.goopGasActive[side ^ 1])
        return FALSE;

    // Check Muk's Toxic Gas on either Active Pokémon.
    if (TcgToxicGasActive())
        return FALSE;

    // Active Pokémon cannot use Pokémon Powers while Asleep, Paralyzed, or Confused
    if (slot == 0)
    {
        if ((gBattleMons[battler].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
         || gBattleMons[battler].volatiles.confusionTurns > 0)
            return FALSE;
    }

    if (gTcgBattleState.powerUsedThisTurn[side * PARTY_SIZE + slot])
        return FALSE;

    gTcgBattleState.powerUsedThisTurn[side * PARTY_SIZE + slot] = TRUE;
    u8 oppBattler = foeBattler;
    u16 powerChoice0 = gTcgBattleState.pendingPowerSelections[0];
    u16 powerChoice1 = gTcgBattleState.pendingPowerSelections[1];
    u16 powerChoice2 = gTcgBattleState.pendingPowerSelections[2];
    u8 powerChoiceCount = gTcgBattleState.pendingPowerSelectionCount;
    memset(gTcgBattleState.pendingPowerSelections, 0,
           sizeof(gTcgBattleState.pendingPowerSelections));
    gTcgBattleState.pendingPowerSelectionCount = 0;

    switch (TcgChallenges_GetCardPowerId(info))
    {
    case 2: // Solar Power: clear Sleep/Confusion/Paralysis/Poison on both Actives
        for (u8 b = 0; b < gBattlersCount; b++)
        {
            TcgStatus_Clear(b, STATUS1_SLEEP | STATUS1_PARALYSIS
                             | STATUS1_POISON | STATUS1_TOXIC_POISON);
            gBattleMons[b].volatiles.confusionTurns = 0;
            TcgStatus_RefreshIcon(b);
        }
        return TRUE;
    case 3: // Energy Trans: move 1 Grass Energy from the Bench to the Active
        for (u8 b = 1; b < MAX_FIELD_POKEMON; b++)
        {
            if (gTcgBattleState.slotEnergyByType[side][b][ENERGY_GRASS] > 0)
            {
                gTcgBattleState.slotEnergyByType[side][b][ENERGY_GRASS]--;
                gTcgBattleState.slotEnergyCount[side][b]--;
                gTcgBattleState.slotEnergyByType[side][0][ENERGY_GRASS]++;
                gTcgBattleState.slotEnergyCount[side][0]++;
                if (slot == 0)
                TcgEnergy_PlayAttachAnimation(side, 0, ENERGY_GRASS);
                return TRUE;
            }
        }
        return FALSE;
    case 6: // Sneak Attack: 10 damage to 1 foe Pokémon
        {
            u8 best = 0xFF;
            u16 bestHp = 0xFFFF;
            for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            {
                u16 hp = GetMonData(&foeParty[s], MON_DATA_HP);
                if (GetMonData(&foeParty[s], MON_DATA_SPECIES) != SPECIES_NONE
                 && hp > 0 && hp < bestHp)
                {
                    bestHp = hp;
                    best = s;
                }
            }
            if (best != 0xFF)
                TcgPowerDamageSlot(otherSide, best, 10);
        }
        return TRUE;
    case 7: // Pollen Stench: heads confuses the foe, tails confuses this Pokémon
        if (TcgCoinFlip())
        {
            if (TcgSideCanReceiveStatus(otherSide, 0))
                TcgStatus_SetConfusion(oppBattler, 3);
        }
        else if (TcgSideCanReceiveStatus(side, slot))
        {
            TcgStatus_SetConfusion(battler, 3);
        }
        return TRUE;
    case 8: // Heal: heads removes 1 damage counter from the chosen Pokémon
        if (TcgCoinFlip())
        {
            u8 target = gTcgBattleState.pendingPowerTargetSlot;

            if (target == 0xFF || !TcgPower_IsValidTarget(side, target, 8))
            {
                target = 0xFF;
                for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
                {
                    if (TcgPower_IsValidTarget(side, s, 8))
                    {
                        target = s;
                        break;
                    }
                }
            }
            gTcgBattleState.pendingPowerTargetSlot = 0xFF;
            if (target != 0xFF)
                TcgPowerHealSlot(side, target, 10);
        }
        return TRUE;
    case 10: // Shift: change this card's type to another type in play
        {
            u8 targetSide = side;
            u8 target = gTcgBattleState.pendingPowerTargetSlot;
            u8 newType;
            u8 line[64];
            u8 *ptr;

            if (target == 0xFF || !TcgPower_IsValidTarget(side, target, 10))
            {
                target = 0xFF;
                for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
                {
                    if (TcgPower_IsValidTarget(side, s, 10))
                    {
                        target = s;
                        break;
                    }
                }
                if (target == 0xFF)
                {
                    targetSide = otherSide;
                    for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
                    {
                        if (TcgPowerSlotAlive(otherSide, s)
                         && TcgSlotEffectiveType(otherSide, s) != ENERGY_COLORLESS)
                        {
                            target = s;
                            break;
                        }
                    }
                }
            }
            gTcgBattleState.pendingPowerTargetSlot = 0xFF;
            if (target == 0xFF)
                return FALSE;
            newType = TcgSlotEffectiveType(targetSide, target);
            if (newType >= NUM_ENERGY_TYPES || newType == ENERGY_COLORLESS)
                return FALSE;
            gTcgBattleState.slotTypeOverride[side][slot] = newType + 1;
            ptr = StringCopy(line, TcgCard_GetName(info));
            ptr = StringCopy(ptr, COMPOUND_STRING("'s type\nchanged!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        return TRUE;
    case 13: // Poison Mist: heads, Poisoned Pokémon take 20 HP instead of 10
        if (TcgCoinFlip())
            gTcgBattleState.poisonMistTurns = 2;
        return TRUE;
    case 14: // Gather Fire: move 1 Fire Energy from another Pokémon to Charmander
        for (u8 b = 0; b < MAX_FIELD_POKEMON; b++)
        {
            if (b == slot)
                continue;
            if (gTcgBattleState.slotEnergyByType[side][b][ENERGY_FIRE] > 0)
            {
                gTcgBattleState.slotEnergyByType[side][b][ENERGY_FIRE]--;
                gTcgBattleState.slotEnergyCount[side][b]--;
                gTcgBattleState.slotEnergyByType[side][slot][ENERGY_FIRE]++;
                gTcgBattleState.slotEnergyCount[side][slot]++;
                if (slot == 0)
                    TcgEnergy_PlayAttachAnimation(side, 0, ENERGY_FIRE);
                return TRUE;
            }
        }
        return FALSE;
    case 16: // Firegiver: heads Burns the foe Active and attaches 1 Fire Energy
        if (TcgCoinFlip())
            TcgPowerSetStatus(otherSide, STATUS1_BURN);
        gTcgBattleState.slotEnergyByType[side][slot][ENERGY_FIRE]++;
        gTcgBattleState.slotEnergyCount[side][slot]++;
        if (slot == 0)
            TcgEnergy_PlayAttachAnimation(side, slot, ENERGY_FIRE);
        return TRUE;
    case 17: // Rain Dance: attach 1 Water Energy to a Water Pokémon
        {
            u8 target = gTcgBattleState.pendingPowerTargetSlot;

            if (target == 0xFF || !TcgPower_IsValidTarget(side, target, 17))
            {
                target = 0xFF;
                for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
                {
                    if (TcgPower_IsValidTarget(side, s, 17))
                    {
                        target = s;
                        break;
                    }
                }
            }
            gTcgBattleState.pendingPowerTargetSlot = 0xFF;
            if (target == 0xFF)
                return FALSE;
            gTcgBattleState.slotEnergyByType[side][target][ENERGY_WATER]++;
            gTcgBattleState.slotEnergyCount[side][target]++;
            if (target == 0)
                TcgEnergy_PlayAttachAnimation(side, target, ENERGY_WATER);
        }
        return TRUE;
    case 18: // Cowardice: return this Active Pokémon to hand
        if (slot != 0)
            return FALSE;
        return TcgReturnSlotToHand(side, slot);
    case 19: // Rebirth: discard Dark Starmie, then put a random Staryu in its place
        {
            u16 *deck = (side == B_SIDE_PLAYER)
                ? gTcgBattleState.playerDeckRemaining : gTcgBattleState.opponentDeckRemaining;
            u8 *deckCount = (side == B_SIDE_PLAYER)
                ? &gTcgBattleState.playerDeckRemainingCount : &gTcgBattleState.opponentDeckRemainingCount;
            u8 deckIndex = 0xFF;

            for (u32 i = 0; i < *deckCount; i++)
            {
                const struct TcgCardInfo *deckInfo = GetTcgCardInfo(deck[i]);
                if (deckInfo != NULL && deckInfo->species == SPECIES_STARYU
                 && deckInfo->cardType == CARD_TYPE_POKEMON_BASIC)
                {
                    deckIndex = i;
                    break;
                }
            }
            if (deckIndex == 0xFF)
                return FALSE;

            u16 cid = deck[deckIndex];
            for (u32 i = deckIndex; i + 1 < *deckCount; i++)
                deck[i] = deck[i + 1];
            (*deckCount)--;

            RecordDiscardedCard(side, GetMonCardId(&ownParty[slot]));
            DiscardEnergyFromSlot(side, slot, 99);
            if (side == B_SIDE_PLAYER)
                CreateTempMonFromCardId(&ownParty[slot], cid);
            else
                CreateTempMonFromCardIdNoShiny(&ownParty[slot], cid);
            TcgSetFieldCardStack(side, slot, cid);
            MarkMonPlaced(side, slot);
            TcgField_SyncSlotFromMon(side, slot);
            if (slot == 0)
                SyncBattlerStructFromPartyMon(battler);
            UpdateTcgBenchHealthboxes();
        }
        return TRUE;
    case 22: // Prehistoric Dream: heads gives your Fossil Pokémon +10
        if (TcgCoinFlip())
            gTcgBattleState.fossilBonus[side] += 10;
        return TRUE;
    case 23: // Fossil Guidance: heads recovers a Fossil card from the discard
        if (TcgCoinFlip())
        {
            u16 *discard = (side == B_SIDE_PLAYER)
                ? gTcgBattleState.playerDiscardPile : gTcgBattleState.opponentDiscardPile;
            u8 *discardCount = (side == B_SIDE_PLAYER)
                ? &gTcgBattleState.playerDiscardCount : &gTcgBattleState.opponentDiscardCount;
            for (u32 i = *discardCount; i > 0; i--)
            {
                if (discard[i - 1] == CARD_MYSTERIOUS_FOSSIL)
                {
                    for (u32 j = i - 1; j + 1 < *discardCount; j++)
                        discard[j] = discard[j + 1];
                    (*discardCount)--;
                    if (side == B_SIDE_PLAYER)
                    {
                        if (TcgHand_GetCount() < TCG_HAND_MAX)
                            TcgHand_AddCard(CARD_MYSTERIOUS_FOSSIL);
                    }
                    else if (gTcgBattleState.opponentHandCount < 10)
                    {
                        TcgOpponentHandAdd(CARD_MYSTERIOUS_FOSSIL);
                    }
                    break;
                }
            }
        }
        return TRUE;
    case 25: // Quickfreeze: heads paralyzes the Defending Pokémon
        if (TcgCoinFlip() && TcgSideCanReceiveStatus(otherSide, 0))
            TcgPowerSetStatus(otherSide, STATUS1_PARALYSIS);
        return TRUE;
    case 26: // Magnet: heads puts a Basic Magnemite from the deck onto the Bench
        if (TcgCoinFlip())
        {
            u8 benchSlot = 0xFF;
            u16 *deck = (side == B_SIDE_PLAYER)
                ? gTcgBattleState.playerDeckRemaining : gTcgBattleState.opponentDeckRemaining;
            u8 *deckCount = (side == B_SIDE_PLAYER)
                ? &gTcgBattleState.playerDeckRemainingCount : &gTcgBattleState.opponentDeckRemainingCount;
            u8 deckIndex = 0xFF;

            for (u8 s = 1; s < MAX_FIELD_POKEMON; s++)
            {
                if (GetMonData(&ownParty[s], MON_DATA_SPECIES) == SPECIES_NONE
                 || GetMonData(&ownParty[s], MON_DATA_HP) == 0)
                {
                    benchSlot = s;
                    break;
                }
            }
            for (u32 i = 0; i < *deckCount && benchSlot != 0xFF; i++)
            {
                const struct TcgCardInfo *deckInfo = GetTcgCardInfo(deck[i]);
                if (deckInfo != NULL && deckInfo->species == SPECIES_MAGNEMITE
                 && deckInfo->cardType == CARD_TYPE_POKEMON_BASIC)
                {
                    deckIndex = i;
                    break;
                }
            }
            if (benchSlot != 0xFF && deckIndex != 0xFF)
            {
                u16 cid = deck[deckIndex];
                for (u32 i = deckIndex; i + 1 < *deckCount; i++)
                    deck[i] = deck[i + 1];
                (*deckCount)--;
                DiscardEnergyFromSlot(side, benchSlot, 99);
                if (side == B_SIDE_PLAYER)
                    CreateTempMonFromCardId(&ownParty[benchSlot], cid);
                else
                    CreateTempMonFromCardIdNoShiny(&ownParty[benchSlot], cid);
                TcgSetFieldCardStack(side, benchSlot, cid);
                MarkMonPlaced(side, benchSlot);
                TcgField_SyncSlotFromMon(side, benchSlot);
                UpdateTcgBenchHealthboxes();
                if (benchSlot >= gPartiesCount[ownTrainer])
                    gPartiesCount[ownTrainer] = benchSlot + 1;
            }
        }
        return TRUE;
    case 30: // Peek: reveal top card; a Basic goes to the Bench, else bottom
        {
            u16 *deck = (side == B_SIDE_PLAYER)
                ? gTcgBattleState.playerDeckRemaining : gTcgBattleState.opponentDeckRemaining;
            u8 *deckCount = (side == B_SIDE_PLAYER)
                ? &gTcgBattleState.playerDeckRemainingCount : &gTcgBattleState.opponentDeckRemainingCount;
            u16 cid;
            const struct TcgCardInfo *seen;
            u8 benchSlot = 0xFF;

            if (*deckCount == 0)
                return FALSE;
            cid = deck[0];
            seen = GetTcgCardInfo(cid);
            if (seen == NULL)
                return FALSE;
            if (seen->cardType == CARD_TYPE_POKEMON_BASIC && seen->species != SPECIES_NONE)
            {
                for (u8 s = 1; s < MAX_FIELD_POKEMON; s++)
                {
                    if (GetMonData(&ownParty[s], MON_DATA_SPECIES) == SPECIES_NONE
                     || GetMonData(&ownParty[s], MON_DATA_HP) == 0)
                    {
                        benchSlot = s;
                        break;
                    }
                }
            }
            if (benchSlot != 0xFF)
            {
                for (u32 i = 0; i + 1 < *deckCount; i++)
                    deck[i] = deck[i + 1];
                (*deckCount)--;
                DiscardEnergyFromSlot(side, benchSlot, 99);
                if (side == B_SIDE_PLAYER)
                    CreateTempMonFromCardId(&ownParty[benchSlot], cid);
                else
                    CreateTempMonFromCardIdNoShiny(&ownParty[benchSlot], cid);
                TcgSetFieldCardStack(side, benchSlot, cid);
                MarkMonPlaced(side, benchSlot);
                TcgField_SyncSlotFromMon(side, benchSlot);
                UpdateTcgBenchHealthboxes();
                if (benchSlot >= gPartiesCount[ownTrainer])
                    gPartiesCount[ownTrainer] = benchSlot + 1;
                TcgEffect_ShowText(COMPOUND_STRING("Basic Pokémon placed\non the Bench!"), FALSE);
            }
            else
            {
                for (u32 i = 0; i + 1 < *deckCount; i++)
                    deck[i] = deck[i + 1];
                deck[*deckCount - 1] = cid;
                TcgEffect_ShowText(COMPOUND_STRING("Top card sent to\nthe bottom!"), FALSE);
            }
        }
        return TRUE;
    case 27: // Peal of Thunder: 30 damage to a random foe Pokémon
        {
            u8 slotSides[MAX_FIELD_POKEMON * NUM_BATTLE_SIDES];
            u8 slots[MAX_FIELD_POKEMON * NUM_BATTLE_SIDES];
            u8 count = 0;

            for (u8 sSide = 0; sSide < NUM_BATTLE_SIDES; sSide++)
            {
                struct Pokemon *party = TcgPowerParty(sSide);
                for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
                {
                    if (sSide == side && s == slot)
                        continue;
                    if (GetMonData(&party[s], MON_DATA_SPECIES) == SPECIES_NONE
                     || GetMonData(&party[s], MON_DATA_HP) == 0)
                        continue;
                    slotSides[count] = sSide;
                    slots[count] = s;
                    count++;
                }
            }
            if (count > 0)
            {
                u8 index = Random() % count;
                TcgPowerDamageSlot(slotSides[index], slots[index], 30);
            }
        }
        return TRUE;
    case 34: // Fossilize: heads returns all Fossil evolution cards to hand
        if (TcgCoinFlip())
        {
            for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            {
                if (GetMonData(&ownParty[s], MON_DATA_SPECIES) == SPECIES_NONE)
                    continue;

                u16 topCard = GetMonCardId(&ownParty[s]);
                const struct TcgCardInfo *topInfo = GetTcgCardInfo(topCard);
                u16 bottomCard = gTcgBattleState.fieldCardStack[side][s][0];
                bool8 fossil = (bottomCard == CARD_MYSTERIOUS_FOSSIL);

                if (!fossil && topInfo != NULL)
                {
                    switch (topInfo->species)
                    {
                    case SPECIES_OMANYTE:
                    case SPECIES_OMASTAR:
                    case SPECIES_KABUTO:
                    case SPECIES_KABUTOPS:
                    case SPECIES_AERODACTYL:
                        fossil = TRUE;
                        break;
                    default:
                        break;
                    }
                }

                u8 depth = gTcgBattleState.fieldCardDepth[side][s];
                if (!fossil || depth < 2)
                    continue;
                if (side == B_SIDE_PLAYER
                 && TcgHand_GetCount() + (depth - 1) > TCG_HAND_MAX)
                    continue;
                if (side == B_SIDE_OPPONENT
                 && gTcgBattleState.opponentHandCount + (depth - 1) > 10)
                    continue;

                while (gTcgBattleState.fieldCardDepth[side][s] > 1)
                {
                    u16 curCard = GetMonCardId(&ownParty[s]);
                    u16 preCard = TcgPeekFieldUnderCard(side, s);
                    TcgPopFieldCard(side, s);
                    TcgApplyCardPreservingDamage(&ownParty[s], preCard, side);
                    if (side == B_SIDE_PLAYER)
                        TcgHand_AddCard(curCard);
                    else
                        TcgOpponentHandAdd(curCard);
                }
                if (s == 0)
                    SyncBattlerStructFromPartyMon(GetBattlerAtPosition(side == B_SIDE_PLAYER
                        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT));
                break;
            }
        }
        return TRUE;
    case 36: // Matter Exchange: discard 1; draw 2 if it was a Pokemon card
        {
            u8 draws;
            if (side == B_SIDE_PLAYER && TcgHand_GetCount() > 0)
            {
                u8 count = TcgHand_GetCount();
                s8 index = (s8)count - 1;
                u16 discarded;
                const struct TcgCardInfo *discInfo;
                if (powerChoice0 != 0)
                {
                    for (u8 i = 0; i < count; i++)
                        if (TcgHand_GetCard(i) == powerChoice0) { index = (s8)i; break; }
                }
                discarded = TcgHand_GetCard(index);
                discInfo = GetTcgCardInfo(discarded);
                RecordDiscardedCard(side, discarded);
                TcgHand_RemoveAt(index);
                draws = (discInfo != NULL
                    && (discInfo->cardType == CARD_TYPE_POKEMON_BASIC
                     || discInfo->cardType == CARD_TYPE_POKEMON_STAGE1
                     || discInfo->cardType == CARD_TYPE_POKEMON_STAGE2)) ? 2 : 1;
                for (u8 i = 0; i < draws; i++)
                    if (!DrawCardForPlayer())
                        break;
            }
            else if (side == B_SIDE_OPPONENT && gTcgBattleState.opponentHandCount > 0)
            {
                u8 count = gTcgBattleState.opponentHandCount;
                s8 index = (s8)count - 1;
                u16 discarded;
                const struct TcgCardInfo *discInfo;
                if (powerChoice0 != 0)
                {
                    for (u8 i = 0; i < count; i++)
                        if (gTcgBattleState.opponentHand[i] == powerChoice0) { index = (s8)i; break; }
                }
                discarded = gTcgBattleState.opponentHand[index];
                discInfo = GetTcgCardInfo(discarded);
                RecordDiscardedCard(side, discarded);
                for (u8 i = (u8)index; i + 1 < count; i++)
                    gTcgBattleState.opponentHand[i] = gTcgBattleState.opponentHand[i + 1];
                gTcgBattleState.opponentHand[--gTcgBattleState.opponentHandCount] = 0;
                draws = (discInfo != NULL
                    && (discInfo->cardType == CARD_TYPE_POKEMON_BASIC
                     || discInfo->cardType == CARD_TYPE_POKEMON_STAGE1
                     || discInfo->cardType == CARD_TYPE_POKEMON_STAGE2)) ? 2 : 1;
                for (u8 i = 0; i < draws; i++)
                    if (!DrawCardForOpponent())
                        break;
            }
        }
        return TRUE;
    case 37: // Damage Swap: move 10 damage between your Pokémon
        {
            u8 source = 0xFF;
            sTcgMovedDamageReady = FALSE;
            for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            {
                u16 hp = GetMonData(&ownParty[s], MON_DATA_HP);
                u16 maxHp = GetMonData(&ownParty[s], MON_DATA_MAX_HP);
                if (GetMonData(&ownParty[s], MON_DATA_SPECIES) != SPECIES_NONE
                 && hp > 0 && hp < maxHp)
                {
                    source = s;
                    break;
                }
            }
            if (source != 0xFF)
            {
                for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
                {
                    if (s == source || GetMonData(&ownParty[s], MON_DATA_SPECIES) == SPECIES_NONE
                     || GetMonData(&ownParty[s], MON_DATA_HP) == 0)
                        continue;
                    TcgMessage_GetSlotNameMid(side, source, sTcgMovedDamageFrom);
                    TcgMessage_GetSlotNameMid(side, s, sTcgMovedDamageTo);
                    sTcgMovedDamageReady = TRUE;
                    TcgPowerHealSlot(side, source, 10);
                    TcgPowerDamageSlot(side, s, 10);
                    return TRUE;
                }
            }
        }
        return FALSE;
    case 38: // Strange Behavior: transfer 10 damage from another Pokémon to this one
        sTcgMovedDamageReady = FALSE;
        for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
        {
            u16 hp;
            if (s == slot)
                continue;
            hp = GetMonData(&ownParty[s], MON_DATA_HP);
            u16 maxHp = GetMonData(&ownParty[s], MON_DATA_MAX_HP);
            if (GetMonData(&ownParty[s], MON_DATA_SPECIES) != SPECIES_NONE && hp > 0 && hp < maxHp)
            {
                TcgMessage_GetSlotNameMid(side, s, sTcgMovedDamageFrom);
                TcgMessage_GetSlotNameMid(side, slot, sTcgMovedDamageTo);
                sTcgMovedDamageReady = TRUE;
                TcgPowerHealSlot(side, s, 10);
                TcgPowerDamageSlot(side, slot, 10);
                break;
            }
        }
        return TRUE;
    case 39: // Reel In: recover up to 3 Pokémon from the discard
        {
            u16 *discard = (side == B_SIDE_PLAYER)
                ? gTcgBattleState.playerDiscardPile : gTcgBattleState.opponentDiscardPile;
            u8 *discardCount = (side == B_SIDE_PLAYER)
                ? &gTcgBattleState.playerDiscardCount : &gTcgBattleState.opponentDiscardCount;
            u8 recovered = 0;

            if (powerChoiceCount > 0)
            {
                const u16 chosen[3] = { powerChoice0, powerChoice1, powerChoice2 };
                for (u8 c = 0; c < powerChoiceCount && c < 3 && recovered < 3; c++)
                {
                    if (chosen[c] == 0)
                        continue;
                    if (side == B_SIDE_PLAYER && TcgHand_GetCount() >= TCG_HAND_MAX)
                        break;
                    if (side == B_SIDE_OPPONENT && gTcgBattleState.opponentHandCount >= 10)
                        break;
                    for (u32 i = *discardCount; i > 0; i--)
                    {
                        u16 cid = discard[i - 1];
                        const struct TcgCardInfo *discInfo = GetTcgCardInfo(cid);
                        if (cid != chosen[c] || discInfo == NULL
                         || discInfo->species == SPECIES_NONE)
                            continue;
                        for (u32 j = i - 1; j + 1 < *discardCount; j++)
                            discard[j] = discard[j + 1];
                        (*discardCount)--;
                        if (side == B_SIDE_PLAYER)
                            TcgHand_AddCard(cid);
                        else
                            TcgOpponentHandAdd(cid);
                        recovered++;
                        break;
                    }
                }
            }
            else
            {
                for (u32 i = *discardCount; i > 0 && recovered < 3;)
                {
                    u16 cid = discard[i - 1];
                    const struct TcgCardInfo *discInfo = GetTcgCardInfo(cid);
                    if (discInfo == NULL || discInfo->species == SPECIES_NONE)
                    {
                        i--;
                        continue;
                    }
                    if (side == B_SIDE_PLAYER && TcgHand_GetCount() >= TCG_HAND_MAX)
                        break;
                    if (side == B_SIDE_OPPONENT && gTcgBattleState.opponentHandCount >= 10)
                        break;
                    for (u32 j = i - 1; j + 1 < *discardCount; j++)
                        discard[j] = discard[j + 1];
                    (*discardCount)--;
                    if (side == B_SIDE_PLAYER)
                        TcgHand_AddCard(cid);
                    else
                        TcgOpponentHandAdd(cid);
                    recovered++;
                    i = *discardCount;
                }
            }
        }
        return TRUE;
    case 41: // Curse: move 10 damage between 2 foe Pokémon
        {
            u8 source = 0xFF;
            sTcgMovedDamageReady = FALSE;
            for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            {
                u16 hp = GetMonData(&foeParty[s], MON_DATA_HP);
                u16 maxHp = GetMonData(&foeParty[s], MON_DATA_MAX_HP);
                if (GetMonData(&foeParty[s], MON_DATA_SPECIES) != SPECIES_NONE
                 && hp > 0 && hp < maxHp)
                {
                    source = s;
                    break;
                }
            }
            if (source != 0xFF)
            {
                for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
                {
                    if (s == source || GetMonData(&foeParty[s], MON_DATA_SPECIES) == SPECIES_NONE
                     || GetMonData(&foeParty[s], MON_DATA_HP) == 0)
                        continue;
                    TcgMessage_GetSlotNameMid(otherSide, source, sTcgMovedDamageFrom);
                    TcgMessage_GetSlotNameMid(otherSide, s, sTcgMovedDamageTo);
                    sTcgMovedDamageReady = TRUE;
                    TcgPowerHealSlot(otherSide, source, 10);
                    TcgPowerDamageSlot(otherSide, s, 10);
                    return TRUE;
                }
            }
        }
        return FALSE;
    case 43: // Play Tricks: randomly redistribute damage on the foe's field
        {
            u8 slots[MAX_FIELD_POKEMON];
            u8 count = 0;
            u32 totalDamage = 0;
            for (u8 s = 0; s < MAX_FIELD_POKEMON; s++)
            {
                u16 hp = GetMonData(&foeParty[s], MON_DATA_HP);
                if (GetMonData(&foeParty[s], MON_DATA_SPECIES) == SPECIES_NONE || hp == 0)
                    continue;
                u16 maxHp = GetMonData(&foeParty[s], MON_DATA_MAX_HP);
                totalDamage += (maxHp > hp) ? (maxHp - hp) : 0;
                slots[count++] = s;
            }

            if (count > 0 && totalDamage > 0)
            {
                for (u8 i = 0; i < count; i++)
                {
                    u16 maxHp = GetMonData(&foeParty[slots[i]], MON_DATA_MAX_HP);
                    TcgCard_SetHp(&foeParty[slots[i]], maxHp);
                }

                for (u8 i = 0; i < count && totalDamage > 0; i++)
                {
                    u16 maxHp = GetMonData(&foeParty[slots[i]], MON_DATA_MAX_HP);
                    u16 maxDamage = (maxHp > 0) ? (maxHp - 1) : 0;
                    u16 assign = 0;
                    if (maxDamage > 0)
                    {
                        u16 room = (totalDamage < maxDamage) ? totalDamage : maxDamage;
                        assign = (i == count - 1) ? room : (Random() % (room + 1));
                    }
                    u16 newHp = maxHp - assign;
                    TcgCard_SetHp(&foeParty[slots[i]], newHp);
                    totalDamage -= assign;
                }

                if (foeBattler < gBattlersCount)
                    gBattleMons[foeBattler].hp = GetMonData(&foeParty[0], MON_DATA_HP);
            }
        }
        return TRUE;
    case 44: // Long-Distance Hypnosis: heads sleeps the foe, tails sleeps this Pokémon
        if (TcgCoinFlip())
        {
            if (TcgSideCanReceiveStatus(otherSide, 0))
                TcgPowerSetStatus(otherSide, STATUS1_SLEEP);
        }
        else if (TcgSideCanReceiveStatus(side, slot))
        {
            TcgPowerSetStatus(side, STATUS1_SLEEP);
        }
        return TRUE;
    case 50: // Trickery: reveal top 2; take a Trainer to hand and bottom the rest
        {
            u16 *deck = (side == B_SIDE_PLAYER)
                ? gTcgBattleState.playerDeckRemaining : gTcgBattleState.opponentDeckRemaining;
            u8 *deckCount = (side == B_SIDE_PLAYER)
                ? &gTcgBattleState.playerDeckRemainingCount : &gTcgBattleState.opponentDeckRemainingCount;
            u8 reveal = (*deckCount > 2) ? 2 : *deckCount;
            u8 chosen = 0xFF;

            if (reveal == 0)
                return FALSE;
            for (u8 i = 0; i < reveal; i++)
            {
                const struct TcgCardInfo *cardInfo = GetTcgCardInfo(deck[i]);
                if (cardInfo != NULL
                 && (cardInfo->cardType == CARD_TYPE_TRAINER_ITEM
                  || cardInfo->cardType == CARD_TYPE_TRAINER_SUPPORTER))
                {
                    chosen = i;
                    break;
                }
            }
            if (chosen == 0xFF)
            {
                TcgEffect_ShowText(COMPOUND_STRING("No Trainer among\nthe top 2 cards!"), FALSE);
                return TRUE;
            }
            {
                u16 cid = deck[chosen];
                for (u8 i = chosen; i + 1 < *deckCount; i++)
                    deck[i] = deck[i + 1];
                (*deckCount)--;
                for (u8 i = 0; i + 1 < reveal && *deckCount > 0; i++)
                {
                    u16 top = deck[0];
                    for (u32 j = 0; j + 1 < *deckCount; j++)
                        deck[j] = deck[j + 1];
                    deck[*deckCount - 1] = top;
                }
                if (side == B_SIDE_PLAYER)
                    TcgHand_AddCard(cid);
                else
                    TcgOpponentHandAdd(cid);
                TcgEffect_ShowText(COMPOUND_STRING("Trickery found\na Trainer card!"), FALSE);
            }
        }
        return TRUE;
    case 52: // Helping Hand: heads cures the Active Pokémon's status
        if (TcgCoinFlip())
        {
            enum BattlerId active = GetBattlerAtPosition(side == B_SIDE_PLAYER
                ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);

            TcgStatus_ClearAll(active);
        }
        return TRUE;
    case 56: // Evolutionary Light: search the deck for 1 Evolution card
        if (!TcgPowerDrawMatching(side, CARD_TYPE_POKEMON_STAGE1, SPECIES_NONE))
            TcgPowerDrawMatching(side, CARD_TYPE_POKEMON_STAGE2, SPECIES_NONE);
        return TRUE;
    case 59: // Step In: switch this Benched Pokémon into the Active spot
        if (slot == 0)
            return FALSE;
        return TcgForceSwitchSide(side, slot);
    case 58: // Special Delivery: put 1 hand card on top of deck, then draw 2
        if (side == B_SIDE_PLAYER && TcgHand_GetCount() > 0)
        {
            u8 count = TcgHand_GetCount();
            s8 index = (s8)count - 1;
            u16 cid;
            if (powerChoice0 != 0)
            {
                for (u8 i = 0; i < count; i++)
                    if (TcgHand_GetCard(i) == powerChoice0) { index = (s8)i; break; }
            }
            cid = TcgHand_GetCard(index);
            TcgHand_RemoveAt(index);
            if (gTcgBattleState.playerDeckRemainingCount < DECK_SIZE)
            {
                for (u32 i = gTcgBattleState.playerDeckRemainingCount; i > 0; i--)
                    gTcgBattleState.playerDeckRemaining[i] = gTcgBattleState.playerDeckRemaining[i - 1];
                gTcgBattleState.playerDeckRemaining[0] = cid;
                gTcgBattleState.playerDeckRemainingCount++;
            }
            for (u8 i = 0; i < 2; i++)
                if (!DrawCardForPlayer())
                    break;
        }
        else if (side == B_SIDE_OPPONENT && gTcgBattleState.opponentHandCount > 0)
        {
            u8 count = gTcgBattleState.opponentHandCount;
            s8 index = (s8)count - 1;
            u16 cid;
            if (powerChoice0 != 0)
            {
                for (u8 i = 0; i < count; i++)
                    if (gTcgBattleState.opponentHand[i] == powerChoice0) { index = (s8)i; break; }
            }
            cid = gTcgBattleState.opponentHand[index];
            for (u8 i = (u8)index; i + 1 < count; i++)
                gTcgBattleState.opponentHand[i] = gTcgBattleState.opponentHand[i + 1];
            gTcgBattleState.opponentHand[--gTcgBattleState.opponentHandCount] = 0;
            if (gTcgBattleState.opponentDeckRemainingCount < DECK_SIZE)
            {
                for (u32 i = gTcgBattleState.opponentDeckRemainingCount; i > 0; i--)
                    gTcgBattleState.opponentDeckRemaining[i] = gTcgBattleState.opponentDeckRemaining[i - 1];
                gTcgBattleState.opponentDeckRemaining[0] = cid;
                gTcgBattleState.opponentDeckRemainingCount++;
            }
            for (u8 i = 0; i < 2; i++)
                if (!DrawCardForOpponent())
                    break;
        }
        return TRUE;
    case 60: // Summon Minions: put up to 2 Basic Pokémon from the deck onto the Bench
        sTcgSummonedCount = 0;
        for (u8 placed = 0; placed < 2; placed++)
        {
            u8 benchSlot = 0xFF;
            u16 *deck = (side == B_SIDE_PLAYER)
                ? gTcgBattleState.playerDeckRemaining : gTcgBattleState.opponentDeckRemaining;
            u8 *deckCount = (side == B_SIDE_PLAYER)
                ? &gTcgBattleState.playerDeckRemainingCount : &gTcgBattleState.opponentDeckRemainingCount;

            for (u8 s = 1; s < MAX_FIELD_POKEMON; s++)
            {
                if (GetMonData(&ownParty[s], MON_DATA_SPECIES) == SPECIES_NONE
                 || GetMonData(&ownParty[s], MON_DATA_HP) == 0)
                {
                    benchSlot = s;
                    break;
                }
            }
            if (benchSlot == 0xFF)
                break;

            u8 deckIndex = 0xFF;
            for (u32 i = 0; i < *deckCount; i++)
            {
                const struct TcgCardInfo *deckInfo = GetTcgCardInfo(deck[i]);
                if (deckInfo != NULL && deckInfo->cardType == CARD_TYPE_POKEMON_BASIC && deckInfo->species != SPECIES_NONE)
                {
                    deckIndex = i;
                    break;
                }
            }
            if (deckIndex == 0xFF)
                break;

            u16 cid = deck[deckIndex];
            for (u32 i = deckIndex; i + 1 < *deckCount; i++)
                deck[i] = deck[i + 1];
            (*deckCount)--;
            DiscardEnergyFromSlot(side, benchSlot, 99);
            if (side == B_SIDE_PLAYER)
                CreateTempMonFromCardId(&ownParty[benchSlot], cid);
            else
                CreateTempMonFromCardIdNoShiny(&ownParty[benchSlot], cid);
            TcgSetFieldCardStack(side, benchSlot, cid);
            MarkMonPlaced(side, benchSlot);
            TcgField_SyncSlotFromMon(side, benchSlot);
            if (sTcgSummonedCount < 2)
                TcgMessage_GetSlotName(side, benchSlot, sTcgSummonedNames[sTcgSummonedCount++]);
            UpdateTcgBenchHealthboxes();
            if (benchSlot >= gPartiesCount[ownTrainer])
                gPartiesCount[ownTrainer] = benchSlot + 1;
        }
        return TRUE;
    default:
        // All 60 Power ids are classified and handled above.
        return FALSE;
    }
}

bool8 ExecutePokemonPower(u16 cardId, u8 slot, u8 battler)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    u8 side = GetBattlerSide(battler);
    bool8 result;

    if (info == NULL)
        return FALSE;

    if (!TcgPower_CanActivate(side, slot, TcgChallenges_GetCardPowerId(info)))
    {
        TcgEffect_ShowText(TcgPower_GetBlockText(TcgChallenges_GetCardPowerId(info)), FALSE);
        return FALSE;
    }

    result = ExecutePokemonPowerInternal(cardId, slot, battler);
    if (!result)
    {
        u8 name[TCG_SLOT_NAME_BUFFER_LEN];
        u8 line[64];
        u8 *ptr;
        TcgMessage_GetSlotName(side, slot, name);
        ptr = StringCopy(line, name);
        ptr = StringCopy(ptr, COMPOUND_STRING("'s Ability had\nno effect!"));
        *ptr = EOS;
        TcgEffect_ShowText(line, FALSE);
        return FALSE;
    }

    switch (TcgChallenges_GetCardPowerId(info))
    {
    case 3:
    case 14:
        TcgEffect_ShowEnergyAttach(side, 0, 1, FALSE);
        break;
    case 8:
        TcgEffect_ShowHeal(side, slot, 10, FALSE);
        break;
    case 10:
    case 30:
    case 50:
        break;
    case 16:
        TcgEffect_ShowEnergyAttach(side, slot, 1, FALSE);
        break;
    case 17:
        TcgEffect_ShowEnergyAttach(side, slot, 1, FALSE);
        break;
    case 6:
    case 27:
        {
            u8 line[64];
            u8 *ptr = StringCopy(line, TcgCard_GetName(info));
            ptr = StringCopy(ptr, COMPOUND_STRING(" dealt\ndamage!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 7:
    case 13:
    case 25:
    case 44:
        {
            u8 line[64];
            u8 *ptr = StringCopy(line, TcgCard_GetName(info));
            ptr = StringCopy(ptr, COMPOUND_STRING(" applied\na Special Condition!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 18:
        {
            u8 line[64];
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" returned\nto hand!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 19:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" became\nStaryu!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 22:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" added\n10 damage!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 23:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" recovered\na Fossil!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 26:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" searched\nfor Magnemite!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 34:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" recovered\nFossil evolutions!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 36:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" exchanged\na card!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 37:
    case 38:
    case 41:
        if (sTcgMovedDamageReady)
        {
            u8 line[64];
            u8 *ptr = StringCopy(line, COMPOUND_STRING("Moved 10 damage from\n"));
            ptr = StringCopy(ptr, sTcgMovedDamageFrom);
            ptr = StringCopy(ptr, COMPOUND_STRING(" to "));
            ptr = StringCopy(ptr, sTcgMovedDamageTo);
            *ptr++ = CHAR_EXCL_MARK;
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
            sTcgMovedDamageReady = FALSE;
        }
        else
        {
            u8 line[64];
            const u8 *powerName = (TcgChallenges_GetCardPowerName(info) != NULL) ? TcgChallenges_GetCardPowerName(info) : TcgCard_GetName(info);
            u8 *ptr = StringCopy(line, powerName);
            ptr = StringCopy(ptr, COMPOUND_STRING(" had no\neffect!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 39:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" recovered\nPokémon!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 43:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" redistributed\ndamage!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 52:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" cleared\nSpecial Conditions!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 56:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" searched\nfor an Evolution!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 58:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, slot, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" delivered 1\nand drew 2!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 59:
        {
            u8 name[TCG_SLOT_NAME_BUFFER_LEN];
            u8 line[64];
            u8 *ptr;
            TcgMessage_GetSlotName(side, 0, name);
            ptr = StringCopy(line, name);
            ptr = StringCopy(ptr, COMPOUND_STRING(" stepped\nin!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    case 60:
        if (sTcgSummonedCount == 2)
        {
            u8 line[64];
            u8 *ptr = StringCopy(line, COMPOUND_STRING("Placed "));
            ptr = StringCopy(ptr, sTcgSummonedNames[0]);
            ptr = StringCopy(ptr, COMPOUND_STRING(" and\n"));
            ptr = StringCopy(ptr, sTcgSummonedNames[1]);
            ptr = StringCopy(ptr, COMPOUND_STRING(" on the Bench!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        else if (sTcgSummonedCount == 1)
        {
            u8 line[64];
            u8 *ptr = StringCopy(line, sTcgSummonedNames[0]);
            ptr = StringCopy(ptr, COMPOUND_STRING(" was placed\non the Bench!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        else
        {
            TcgEffect_ShowText(COMPOUND_STRING("Placed a Pokémon\non the Bench!"), FALSE);
        }
        sTcgSummonedCount = 0;
        break;
    default:
        {
            u8 line[64];
            u8 *ptr = StringCopy(line, TcgCard_GetName(info));
            ptr = StringCopy(ptr, COMPOUND_STRING(" took\neffect!"));
            *ptr = EOS;
            TcgEffect_ShowText(line, FALSE);
        }
        break;
    }

    return TRUE;
}

void Tcg_ShowBattlerText(enum BattlerId battler, const u8 *suffix)
{
    u8 nickname[TCG_SLOT_NAME_BUFFER_LEN];
    u8 line[64];
    u8 *ptr;

    TcgMessage_GetBattlerName(battler, nickname);

    ptr = StringCopy(line, nickname);
    ptr = StringCopy(ptr, suffix);
    *ptr = EOS;
    TcgUi_ShowMessage(B_WIN_MSG, line);
}

bool32 TcgCoinFlipDeferred(void)
{
    bool32 heads = TcgCoinRoll();
    TcgEffect_QueueMessageAuto(heads ? TCG_TEXT_COIN_HEADS : TCG_TEXT_COIN_TAILS);
    return heads;
}

void TcgEffect_ShowText(const u8 *text, bool8 deferred)
{
    if (text == NULL || text[0] == EOS)
        return;
    if (deferred)
        TcgEffect_QueueMessage(text);
    else
        TcgUi_ShowMessage(B_WIN_MSG, text);
}

void TcgEffect_ShowTextAuto(const u8 *text, bool8 deferred)
{
    if (text == NULL || text[0] == EOS)
        return;
    if (deferred)
        TcgEffect_QueueMessageAuto(text);
    else
        TcgUi_ShowMessageAuto(B_WIN_MSG, text);
}

static void TcgEffect_GetSideName(u8 side, u8 *out)
{
    TcgMessage_GetSideName(side, out);
}

static void TcgEffect_GetSlotNickname(u8 side, u8 slot, u8 *out)
{
    TcgMessage_GetSlotName(side, slot, out);
}

static u8 *TcgEffect_AppendNumber(u8 *ptr, u32 value)
{
    ptr = ConvertIntToDecimalStringN(ptr, value, STR_CONV_MODE_LEFT_ALIGN, 3);
    return ptr;
}

static void TcgEffect_BuildDrawLine(u8 side, u8 count, u8 *line)
{
    u8 *ptr = line;

    TcgEffect_GetSideName(side, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING(" drew "));
    ptr = TcgEffect_AppendNumber(ptr, count);
    ptr = StringCopy(ptr, (count == 1) ? COMPOUND_STRING(" card!") : COMPOUND_STRING(" cards!"));
    *ptr = EOS;
}

void TcgEffect_ShowDraw(u8 side, u8 count, bool8 deferred)
{
    u8 line[64];

    TcgEffect_BuildDrawLine(side, count, line);
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowDrawAuto(u8 side, u8 count, bool8 deferred)
{
    u8 line[64];

    TcgEffect_BuildDrawLine(side, count, line);
    TcgEffect_ShowTextAuto(line, deferred);
}

void TcgEffect_ShowHeal(u8 side, u8 slot, u16 amount, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    // Match HnS battle wording ("<name>'s HP was restored!") instead of the
    // FireRed-style "recovered N HP!" line.
    (void)amount;
    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING("'s HP\nwas restored!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowEnergyDiscard(u8 side, u8 slot, u8 count, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING(" discarded\n"));
    ptr = TcgEffect_AppendNumber(ptr, count);
    ptr = StringCopy(ptr, COMPOUND_STRING(" Energy!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowEnergyAttach(u8 side, u8 slot, u8 count, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING(" attached\n"));
    ptr = TcgEffect_AppendNumber(ptr, count);
    ptr = StringCopy(ptr, COMPOUND_STRING(" Energy!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowBenchDamage(u8 side, u8 slot, u16 amount, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING(" took\n"));
    ptr = TcgEffect_AppendNumber(ptr, amount);
    ptr = StringCopy(ptr, COMPOUND_STRING(" damage!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowSwitch(u8 side, u8 slot, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING(" was\ndragged out!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowProtection(u8 side, u8 slot, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING(" is\nprotected from attacks!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowDisable(u8 side, u8 slot, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING("'s attack\nwas disabled!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowBlind(u8 side, u8 slot, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING(" was blinded!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowSelfDamage(u8 side, u8 slot, u16 amount, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING(" took\n"));
    ptr = TcgEffect_AppendNumber(ptr, amount);
    ptr = StringCopy(ptr, COMPOUND_STRING(" recoil damage!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowBoost(u8 side, u8 slot, u16 amount, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, COMPOUND_STRING("'s attack\nwas boosted by "));
    ptr = TcgEffect_AppendNumber(ptr, amount);
    ptr = StringCopy(ptr, COMPOUND_STRING("!"));
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowStatus(u8 side, u8 slot, const u8 *suffix, bool8 deferred)
{
    u8 line[64];
    u8 *ptr = line;

    TcgEffect_GetSlotNickname(side, slot, line);
    ptr = line + StringLength(line);
    ptr = StringCopy(ptr, suffix);
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

void TcgEffect_ShowNoEffect(u8 side, u8 slot, bool8 deferred)
{
    u8 line[64];
    u8 name[TCG_SLOT_NAME_BUFFER_LEN];
    u8 *ptr;

    // H3.82: FireRed-style narrative line instead of the telegraphic
    // "<name>: no effect!" form. The name is mid-sentence, so it uses the
    // lowercase foe/wild prefix.
    TcgMessage_GetSlotNameMid(side, slot, name);
    if (name[0] == EOS)
    {
        TcgEffect_ShowText(COMPOUND_STRING("But it had no effect!"), deferred);
        return;
    }

    // Match non-TCG STRINGID_NOEFFECTONTARGET wording and wrap it under the
    // 26-tile battle message width so the final '!' and the A-press down
    // arrow are not clipped off the right edge.
    ptr = StringCopy(line, COMPOUND_STRING("It won't have any effect\non "));
    ptr = StringCopy(ptr, name);
    *ptr++ = CHAR_EXCL_MARK;
    *ptr = EOS;
    TcgEffect_ShowText(line, deferred);
}

static bool32 TcgHasBetweenTurnEffects(void)
{
    for (u8 battler = 0; battler < gBattlersCount; battler++)
    {
        u32 status;

        if (!IsBattlerAlive(battler))
            continue;
        status = gBattleMons[battler].status1;
        // Only conditions/effects that actually produce a checkup message
        // count: Poison/Burn damage, Sleep wake/still asleep, and Paralysis
        // curing at the end of its owner's turn. Disabled Move and timed
        // modifiers expire silently, so they must not print an empty
        // "Between Turns." page. Paralysis applied during the owner's current
        // turn is deferred silently to the next owner checkup.
        if (status & (STATUS1_POISON | STATUS1_TOXIC_POISON | STATUS1_BURN | STATUS1_SLEEP))
            return TRUE;
        if ((status & STATUS1_PARALYSIS)
         && GetBattlerSide(battler) == gTcgBattleState.currentTurnSide
         && sTcgParalysisAppliedSide[battler] != gTcgBattleState.currentTurnSide)
            return TRUE;
    }
    return FALSE;
}

void RunPokemonCheckup(void)
{
    for (u8 battler = 0; battler < gBattlersCount; battler++)
        TcgStatus_SyncFromParty(battler);

    if (TcgHasBetweenTurnEffects())
        TcgUi_ShowMessageAuto(B_WIN_MSG, TCG_TEXT_BETWEEN_TURNS);

    for (u8 battler = 0; battler < gBattlersCount; battler++)
    {
        if (!IsBattlerAlive(battler))
            continue;

        // Poison (10 HP) and Burn (20 HP + coin flip cure) are executed via
        // HandleEndTurnPoison and HandleEndTurnBurn so healthbar animations and faint scripts run properly.

        // 3. Asleep: coin flip (Heads wakes up)
        if (gBattleMons[battler].status1 & STATUS1_SLEEP)
        {
            if (TcgCoinFlip())
            {
                TcgStatus_Clear(battler, STATUS1_SLEEP);
                Tcg_ShowBattlerText(battler, TCG_TEXT_CURED_SLEEP);
            }
            else
            {
                Tcg_ShowBattlerText(battler, TCG_TEXT_STILL_ASLEEP);
            }
        }

        // 4. Paralyzed: lasts through the owner's next turn, then cures at the end of that turn.
        // If it was applied during the owner's own turn, give it the full next
        // owner turn instead of curing it on the same checkup.
        if ((gBattleMons[battler].status1 & STATUS1_PARALYSIS)
         && GetBattlerSide(battler) == gTcgBattleState.currentTurnSide)
        {
            if (sTcgParalysisAppliedSide[battler] == gTcgBattleState.currentTurnSide)
            {
                sTcgParalysisAppliedSide[battler] = 0xFF;
            }
            else
            {
                TcgStatus_Clear(battler, STATUS1_PARALYSIS);
                Tcg_ShowBattlerText(battler, TCG_TEXT_CURED_PARALYSIS);
            }
        }

        TcgCard_SetHp(GetBattlerMon(battler), gBattleMons[battler].hp);
        SetMonData(GetBattlerMon(battler), MON_DATA_STATUS, &gBattleMons[battler].status1);

        // Disable Move lasts through the affected side's next turn.
        if (GetBattlerSide(battler) == gTcgBattleState.currentTurnSide)
        {
            gBattleMons[battler].volatiles.disabledMove = MOVE_NONE;
            gBattleMons[battler].volatiles.disableTimer = 0;
        }

        // Defender and attack shields reduce/protect during the opponent's
        // next turn, then expire.
        if (GetBattlerSide(battler) != gTcgBattleState.currentTurnSide)
        {
            gTcgBattleState.defenderBonus[battler] = 0;
            gTcgBattleState.attackShield[battler] = 0;
            gTcgBattleState.halveNextDamage[battler] = 0;
            gTcgBattleState.mirrorShellActive[battler] = 0;
            gTcgBattleState.mirrorShellReflectDamage[battler] = 0;
        }

        // PlusPower only applies to an attack made during the same turn. A
        // next-attack boost lasts until the owner's following turn.
        if (GetBattlerSide(battler) == gTcgBattleState.currentTurnSide)
        {
            gTcgBattleState.plusPowerBonus[battler] = 0;
            gTcgBattleState.blindTarget[battler] = 0;
            if (gTcgBattleState.nextAttackBoost[battler] != 0
             && gTcgBattleState.nextAttackBoostTurn[battler] + 1 < gBattleTurnCounter)
            {
                gTcgBattleState.nextAttackBoost[battler] = 0;
                gTcgBattleState.nextAttackBoostTurn[battler] = 0;
            }
        }
    }

    gTcgBattleState.fossilBonus[gTcgBattleState.currentTurnSide] = 0;
    gTcgBattleState.attackLockedSide[gTcgBattleState.currentTurnSide] = 0;
    gTcgBattleState.trainerLockedSide[gTcgBattleState.currentTurnSide] = 0;
    gTcgBattleState.powerBlockedSide[gTcgBattleState.currentTurnSide] = 0;

    for (u8 i = 0; i < PARTY_SIZE * 2; i++)
        gTcgBattleState.powerUsedThisTurn[i] = FALSE;

    gTcgBattleState.supporterUsedBySide[B_SIDE_PLAYER] = 0;
    gTcgBattleState.supporterUsedBySide[B_SIDE_OPPONENT] = 0;
    gTcgBattleState.retreatedThisTurn = 0;
}

bool8 CanMonEvolveThisTurn(u8 side, u8 slot)
{
    return TcgEvolveTurnFailureReason(side, slot) == TCG_EVOLVE_OK;
}

void MarkMonEvolved(u8 side, u8 slot)
{
    u8 index = side * PARTY_SIZE + slot;
    if (index < ARRAY_COUNT(gTcgBattleState.turnMonEvolved))
        gTcgBattleState.turnMonEvolved[index] = (u8)gBattleTurnCounter;
}

void MarkMonPlaced(u8 side, u8 slot)
{
    u8 index = side * PARTY_SIZE + slot;
    if (index < ARRAY_COUNT(gTcgBattleState.turnMonPlaced))
        gTcgBattleState.turnMonPlaced[index] = (u8)gBattleTurnCounter;
}

bool8 CanSideRetreatThisTurn(u8 side)
{
    struct Pokemon *party;

    if (side >= NUM_BATTLE_SIDES)
        return FALSE;
    if (gTcgBattleState.retreatedThisTurn)
        return FALSE;

    // Snorlax: Guard prevents the opponent's Active from retreating.
    if (TcgSideActiveHasPower(side ^ 1, 55))
        return FALSE;

    // Must have at least 1 alive Bench Pokémon.
    party = (side == B_SIDE_PLAYER) ? gParties[B_TRAINER_PLAYER] : gParties[B_TRAINER_OPPONENT_A];
    for (u32 i = 1; i < MAX_FIELD_POKEMON; i++)
    {
        if (GetMonData(&party[i], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&party[i], MON_DATA_HP) > 0)
        {
            return TRUE;
        }
    }

    return FALSE;
}

bool8 CanPlayerRetreatThisTurn(void)
{
    return CanSideRetreatThisTurn(B_SIDE_PLAYER);
}

#if IS_HNS
#define TCG_TRAINER_VARIANT_COUNT TRAINERS_COUNT_HNS
#else
#define TCG_TRAINER_VARIANT_COUNT 624
#endif

static u16 TcgRandomDeckPoolCount(void)
{
#if IS_HNS
    return MAX_DEFAULT_DECKS + TCG_TRAINER_VARIANT_COUNT;
#else
    return MAX_DEFAULT_DECKS + gThematicDeckCount + TCG_TRAINER_VARIANT_COUNT;
#endif
}

static void TcgCopyPoolDeckToTemp(u16 poolIndex, struct TcgDeck *dest)
{
    if (poolIndex < MAX_DEFAULT_DECKS)
    {
        const struct TcgDefaultDeck *src = &gDefaultDecks[poolIndex];
        memcpy(dest->cards, src->cards, sizeof(dest->cards));
        memcpy(dest->name, src->name, sizeof(dest->name));
        dest->wallpaper = src->wallpaper;
        return;
    }
    poolIndex -= MAX_DEFAULT_DECKS;
#if !IS_HNS
    if (poolIndex < gThematicDeckCount)
    {
        *dest = gThematicDecks[poolIndex];
        return;
    }
    poolIndex -= gThematicDeckCount;
#endif
#if IS_HNS
    *dest = gTrainerVariantDecksHns[poolIndex];
#else
    *dest = gTrainerVariantDecks[poolIndex];
#endif
}

static bool8 TcgRandomDeckAllowed(const struct TcgDeck *deck, bool8 applyRandomizerFilters)
{
    struct ChallengeSettings *cs = &gSaveBlock3Ptr->challengeSettings;
    bool8 hasBasic = FALSE;

    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        u16 cid = deck->cards[i];
        const struct TcgCardInfo *info = GetTcgCardInfo(cid);

        if (info == NULL)
            return FALSE;
        if (!TcgChallengeCardAllowedInDeck(info))
            return FALSE;
        if (info->cardType == CARD_TYPE_POKEMON_BASIC
         && info->species != SPECIES_NONE
         && cid != CARD_MYSTERIOUS_FOSSIL
         && cid != CARD_CLEFAIRY_DOLL)
            hasBasic = TRUE;
        if (applyRandomizerFilters && info->species != SPECIES_NONE)
        {
            u16 base = GET_BASE_SPECIES_ID(info->species);
            if (!cs->tx_Random_IncludeLegendaries
             && (gSpeciesInfo[base].isRestrictedLegendary
              || gSpeciesInfo[base].isSubLegendary
              || gSpeciesInfo[base].isMythical))
                return FALSE;
            if (cs->tx_Random_GenScope && !IsSpeciesInGenScope(info->species))
                return FALSE;
        }
    }
    return hasBasic;
}

static bool8 TcgBuildRandomPoolDeck(u32 salt, struct TcgDeck *dest, bool8 applyRandomizerFilters)
{
    u16 total = TcgRandomDeckPoolCount();
    u32 start;
    struct TcgDeck candidate;

    if (total == 0)
        return FALSE;
    start = TcgChallenges_Hash(TcgChallenges_GetRandomizerSeed(),
                               salt, TCG_CHALLENGE_DOMAIN_DECK) % total;
    for (u16 step = 0; step < total; step++)
    {
        u16 index = (start + step) % total;
        TcgCopyPoolDeckToTemp(index, &candidate);
        if (TcgRandomDeckAllowed(&candidate, applyRandomizerFilters))
        {
            *dest = candidate;
            return TRUE;
        }
    }
    return FALSE;
}

static u16 TcgDeckLeadSpecies(const struct TcgDeck *deck)
{
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(deck->cards[i]);
        if (info != NULL
         && info->species != SPECIES_NONE
         && info->cardType == CARD_TYPE_POKEMON_BASIC)
            return info->species;
    }
    for (u32 i = 0; i < DECK_SIZE; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(deck->cards[i]);
        if (info != NULL && info->species != SPECIES_NONE)
            return info->species;
    }
    return SPECIES_NONE;
}

void BuildTemporaryTrainerDeck(u16 trainerId, struct TcgDeck *destDeck)
{
    if (!destDeck)
        return;

    if (Tcg_IsModeEnabled()
     && gSaveBlock3Ptr->challengeSettings.tx_Random_Trainer
     && TcgBuildRandomPoolDeck((u32)trainerId + 1, destDeck, TRUE))
        return;

    const struct TcgDeck *chosen = NULL;
#if IS_HNS
    // HnS uses the generated per-trainer decks built from the thematic pool
    // with each trainer's missing species substituted by their own surrogate
    // cards. All 653 IDs (including TRAINER_NONE and retired 330) are covered.
    if (trainerId < TRAINERS_COUNT_HNS)
        chosen = &gTrainerVariantDecksHns[trainerId];
#else
    // Every FRLG trainer has its own unique 20-card variant deck. Keep the
    // thematic pool as a fallback for out-of-range/debug trainers.
    if (trainerId < 624)
        chosen = &gTrainerVariantDecks[gTrainerToDeckMap[trainerId]];
    else
        chosen = &gThematicDecks[0];
#endif
    if (chosen == NULL)
    {
        for (u32 i = 0; i < DECK_SIZE; i++)
            destDeck->cards[i] = gDefaultDecks[0].cards[i];
        for (u32 i = 0; i < 16; i++)
            destDeck->name[i] = gDefaultDecks[0].name[i];
        destDeck->wallpaper = gDefaultDecks[0].wallpaper;
        return;
    }
    for (u32 i = 0; i < DECK_SIZE; i++)
        destDeck->cards[i] = chosen->cards[i];
    for (u32 i = 0; i < 16; i++)
        destDeck->name[i] = chosen->name[i];
    destDeck->wallpaper = chosen->wallpaper;
}

void UnlockGymLeaderDeck(u16 trainerId)
{
    u8 deckIndex = 0xFF;
#if IS_HNS
    switch (trainerId)
    {
    case TRAINER_FALKNER_1_HNS:
    case TRAINER_FALKNER_2_HNS:
    case TRAINER_FALKNER_POSTOBC_HNS:
        deckIndex = 30; // Legendary Birds
        break;
    case TRAINER_BUGSY_1_HNS:
    case TRAINER_BUGSY_2_HNS:
    case TRAINER_BUGSY_POSTOBC_HNS:
        deckIndex = 1;  // Jungle Deck
        break;
    case TRAINER_WHITNEY_1_HNS:
    case TRAINER_WHITNEY_2_HNS:
    case TRAINER_WHITNEY_POSTOBC_HNS:
        deckIndex = 30; // Legendary Birds
        break;
    case TRAINER_MORTY_1_HNS:
    case TRAINER_MORTY_2_HNS:
    case TRAINER_MORTY_POSTOBC_HNS:
        deckIndex = 26; // Ghost Deck
        break;
    case TRAINER_PRYCE_1_HNS:
    case TRAINER_PRYCE_2_HNS:
    case TRAINER_PRYCE_1_2_HNS:
    case TRAINER_PRYCE_1_3_HNS:
    case TRAINER_PRYCE_POSTOBC_HNS:
        deckIndex = 22; // Antarctic Deck
        break;
    case TRAINER_JASMINE_1_HNS:
    case TRAINER_JASMINE_2_HNS:
    case TRAINER_JASMINE_1_2_HNS:
    case TRAINER_JASMINE_1_3_HNS:
    case TRAINER_JASMINE_POSTOBC_HNS:
        deckIndex = 10; // Rock Crusher
        break;
    case TRAINER_CHUCK_1_HNS:
    case TRAINER_CHUCK_2_HNS:
    case TRAINER_CHUCK_1_2_HNS:
    case TRAINER_CHUCK_1_3_HNS:
    case TRAINER_CHUCK_POSTOBC_HNS:
        deckIndex = 11; // All Fighting
        break;
    case TRAINER_CLAIR_1_HNS:
    case TRAINER_CLAIR_2_HNS:
    case TRAINER_CLAIR_3_HNS:
    case TRAINER_CLAIR_POSTOBC_HNS:
    case TRAINER_LANCE_1_HNS:
    case TRAINER_LANCE_2_HNS:
    case TRAINER_LANCE_3_HNS:
    case TRAINER_LANCE_POSTOBC_HNS:
        deckIndex = 28; // Legendary Dragon
        break;
    case TRAINER_BROCK_HNS:
    case TRAINER_BROCK_POSTOBC_HNS:
        deckIndex = 10; // Rock Crusher
        break;
    case TRAINER_MISTY_HNS:
    case TRAINER_MISTY_POSTOBC_HNS:
        deckIndex = 5;  // Blue Water
        break;
    case TRAINER_LTSURGE_HNS:
    case TRAINER_LTSURGE_POSTOBC_HNS:
        deckIndex = 8;  // Yellow Flash
        break;
    case TRAINER_ERIKA_HNS:
    case TRAINER_ERIKA_POSTOBC_HNS:
        deckIndex = 6;  // Flower Garden
        break;
    case TRAINER_SABRINA_HNS:
    case TRAINER_SABRINA_POSTOBC_HNS:
    case TRAINER_WILL_1_HNS:
    case TRAINER_WILL_2_HNS:
    case TRAINER_WILL_POSTOBC_HNS:
        deckIndex = 14; // Psychic Power
        break;
    case TRAINER_JANINE_HNS:
    case TRAINER_JANINE_POSTOBC_HNS:
    case TRAINER_KOGA_1_HNS:
    case TRAINER_KOGA_2_HNS:
    case TRAINER_KOGA_POSTOBC_HNS:
        deckIndex = 12; // Poison Deck
        break;
    case TRAINER_BLAINE_HNS:
    case TRAINER_BLAINE_POSTOBC_HNS:
        deckIndex = 3;  // Fire Charge
        break;
    case TRAINER_BLUE_HNS:
    case TRAINER_BLUE_2_HNS:
    case TRAINER_BLUE_POSTOBC_HNS:
        deckIndex = 21; // Champion Blue
        break;
    case TRAINER_BRUNO_1_HNS:
    case TRAINER_BRUNO_2_HNS:
    case TRAINER_BRUNO_POSTOBC_HNS:
        deckIndex = 25; // Full Strength
        break;
    case TRAINER_KAREN_1_HNS:
    case TRAINER_KAREN_2_HNS:
    case TRAINER_KAREN_POSTOBC_HNS:
        deckIndex = 17; // Bad Guys
        break;
    case TRAINER_RED_HNS:
    case TRAINER_RED_POSTOBC_HNS:
        deckIndex = 21; // Champion Blue
        break;
    case TRAINER_RIVAL_CHIKORITA_1_HNS:
    case TRAINER_RIVAL_CHIKORITA_2_HNS:
    case TRAINER_RIVAL_CHIKORITA_3_HNS:
    case TRAINER_RIVAL_CYNDAQUIL_1_HNS:
    case TRAINER_RIVAL_CYNDAQUIL_2_HNS:
    case TRAINER_RIVAL_CYNDAQUIL_3_HNS:
    case TRAINER_RIVAL_TOTODILE_1_HNS:
    case TRAINER_RIVAL_TOTODILE_2_HNS:
    case TRAINER_RIVAL_TOTODILE_3_HNS:
        deckIndex = 18; // Rival's Pallet
        break;
    case TRAINER_RIVAL_CHIKORITA_4_HNS:
    case TRAINER_RIVAL_CHIKORITA_5_HNS:
    case TRAINER_RIVAL_CYNDAQUIL_4_HNS:
    case TRAINER_RIVAL_CYNDAQUIL_5_HNS:
    case TRAINER_RIVAL_TOTODILE_4_HNS:
    case TRAINER_RIVAL_TOTODILE_5_HNS:
        deckIndex = 19; // Rival's Cerulean
        break;
    case TRAINER_RIVAL_CHIKORITA_6_HNS:
    case TRAINER_RIVAL_CHIKORITA_7_HNS:
    case TRAINER_RIVAL_CYNDAQUIL_6_HNS:
    case TRAINER_RIVAL_CYNDAQUIL_7_HNS:
    case TRAINER_RIVAL_TOTODILE_6_HNS:
    case TRAINER_RIVAL_TOTODILE_7_HNS:
        deckIndex = 20; // Rival at Silph
        break;
    default:
        break;
    }
#else
    switch (trainerId)
    {
    case TRAINER_LEADER_BROCK:
        deckIndex = 10; // Brock's Geodude / Onix deck
        break;
    case TRAINER_LEADER_MISTY:
        deckIndex = 4;  // Misty's Staryu / Starmie deck
        break;
    case TRAINER_LEADER_LT_SURGE:
        deckIndex = 8;  // Surge's Pikachu / Electabuzz deck
        break;
    case TRAINER_LEADER_ERIKA:
        deckIndex = 6;  // Erika's Oddish / Tangela deck
        break;
    case TRAINER_LEADER_KOGA:
        deckIndex = 12; // Koga's Koffing / Grimer deck
        break;
    case TRAINER_LEADER_SABRINA:
        deckIndex = 14; // Sabrina's Abra / Mr. Mime deck
        break;
    case TRAINER_LEADER_BLAINE:
        deckIndex = 3;  // Blaine's Vulpix / Magmar deck
        break;
    case TRAINER_LEADER_GIOVANNI:
    case TRAINER_BOSS_GIOVANNI:
    case TRAINER_BOSS_GIOVANNI_2:
        deckIndex = 16; // Giovanni's Rhyhorn /Kangaskhan deck
        break;
    case TRAINER_ELITE_FOUR_LORELEI:
    case TRAINER_ELITE_FOUR_LORELEI_2:
        deckIndex = 22;
        break;
    case TRAINER_ELITE_FOUR_BRUNO:
    case TRAINER_ELITE_FOUR_BRUNO_2:
        deckIndex = 24;
        break;
    case TRAINER_ELITE_FOUR_AGATHA:
    case TRAINER_ELITE_FOUR_AGATHA_2:
        deckIndex = 26;
        break;
    case TRAINER_ELITE_FOUR_LANCE:
    case TRAINER_ELITE_FOUR_LANCE_2:
        deckIndex = 28;
        break;
    case TRAINER_RIVAL_OAKS_LAB_SQUIRTLE:
    case TRAINER_RIVAL_OAKS_LAB_BULBASAUR:
    case TRAINER_RIVAL_OAKS_LAB_CHARMANDER:
    case TRAINER_RIVAL_ROUTE22_EARLY_SQUIRTLE:
    case TRAINER_RIVAL_ROUTE22_EARLY_BULBASAUR:
    case TRAINER_RIVAL_ROUTE22_EARLY_CHARMANDER:
        deckIndex = 18; // Rival's Pallet recipe
        break;
    case TRAINER_RIVAL_CERULEAN_SQUIRTLE:
    case TRAINER_RIVAL_CERULEAN_BULBASAUR:
    case TRAINER_RIVAL_CERULEAN_CHARMANDER:
    case TRAINER_RIVAL_SS_ANNE_SQUIRTLE:
    case TRAINER_RIVAL_SS_ANNE_BULBASAUR:
    case TRAINER_RIVAL_SS_ANNE_CHARMANDER:
    case TRAINER_RIVAL_POKEMON_TOWER_SQUIRTLE:
    case TRAINER_RIVAL_POKEMON_TOWER_BULBASAUR:
    case TRAINER_RIVAL_POKEMON_TOWER_CHARMANDER:
        deckIndex = 19; // Rival's Cerulean recipe
        break;
    case TRAINER_RIVAL_SILPH_SQUIRTLE:
    case TRAINER_RIVAL_SILPH_BULBASAUR:
    case TRAINER_RIVAL_SILPH_CHARMANDER:
    case TRAINER_RIVAL_ROUTE22_LATE_SQUIRTLE:
    case TRAINER_RIVAL_ROUTE22_LATE_BULBASAUR:
    case TRAINER_RIVAL_ROUTE22_LATE_CHARMANDER:
        deckIndex = 20; // Rival at Silph recipe
        break;
    case TRAINER_CHAMPION_FIRST_SQUIRTLE:
    case TRAINER_CHAMPION_FIRST_BULBASAUR:
    case TRAINER_CHAMPION_FIRST_CHARMANDER:
    case TRAINER_CHAMPION_REMATCH_SQUIRTLE:
    case TRAINER_CHAMPION_REMATCH_BULBASAUR:
    case TRAINER_CHAMPION_REMATCH_CHARMANDER:
        deckIndex = 21; // Champion Blue recipe
        break;
    default:
        return;
    }
#endif // IS_HNS

    if (deckIndex < MAX_DEFAULT_DECKS)
        TcgSave_Get()->unlockedDefaultDecksMask |= (1u << deckIndex);
}

void SyncBattlerStructFromPartyMon(u8 battler)
{
    if (battler >= MAX_BATTLERS_COUNT)
        return;

    // A promotion sentinel means this battler has no party slot yet. Never
    // read/index a party array through it.
    if (gBattlerPartyIndexes[battler] >= PARTY_SIZE)
    {
        gBattleMons[battler].species = SPECIES_NONE;
        gBattleMons[battler].hp = 0;
        gAbsentBattlerFlags |= (1u << battler);
        return;
    }

    struct Pokemon *mon = GetBattlerMon(battler);
    if (mon == NULL)
        return;

    u16 species = GetMonData(mon, MON_DATA_SPECIES);
    gBattleMons[battler].species = species;
    gBattleMons[battler].item = GetMonData(mon, MON_DATA_HELD_ITEM);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        gBattleMons[battler].moves[i] = GetMonData(mon, MON_DATA_MOVE1 + i);
        gBattleMons[battler].pp[i] = GetMonData(mon, MON_DATA_PP1 + i);
    }
    gBattleMons[battler].ppBonuses = GetMonData(mon, MON_DATA_PP_BONUSES);
    gBattleMons[battler].friendship = GetMonData(mon, MON_DATA_FRIENDSHIP);
    gBattleMons[battler].experience = GetMonData(mon, MON_DATA_EXP);
    gBattleMons[battler].hpIV = GetMonData(mon, MON_DATA_HP_IV);
    gBattleMons[battler].attackIV = GetMonData(mon, MON_DATA_ATK_IV);
    gBattleMons[battler].defenseIV = GetMonData(mon, MON_DATA_DEF_IV);
    gBattleMons[battler].speedIV = GetMonData(mon, MON_DATA_SPEED_IV);
    gBattleMons[battler].spAttackIV = GetMonData(mon, MON_DATA_SPATK_IV);
    gBattleMons[battler].spDefenseIV = GetMonData(mon, MON_DATA_SPDEF_IV);
    gBattleMons[battler].personality = GetMonData(mon, MON_DATA_PERSONALITY);
    gBattleMons[battler].status1 = GetMonData(mon, MON_DATA_STATUS);
    gBattleMons[battler].level = GetMonData(mon, MON_DATA_LEVEL);
    gBattleMons[battler].hp = GetMonData(mon, MON_DATA_HP);
    gBattleMons[battler].maxHP = GetMonData(mon, MON_DATA_MAX_HP);
    gBattleMons[battler].attack = GetMonData(mon, MON_DATA_ATK);
    gBattleMons[battler].defense = GetMonData(mon, MON_DATA_DEF);
    gBattleMons[battler].speed = GetMonData(mon, MON_DATA_SPEED);
    gBattleMons[battler].spAttack = GetMonData(mon, MON_DATA_SPATK);
    gBattleMons[battler].spDefense = GetMonData(mon, MON_DATA_SPDEF);
    gBattleMons[battler].abilityNum = GetMonData(mon, MON_DATA_ABILITY_NUM);
    gBattleMons[battler].otId = GetMonData(mon, MON_DATA_OT_ID);
    GetMonData(mon, MON_DATA_NICKNAME, gBattleMons[battler].nickname);
    gBattleMons[battler].types[0] = GetSpeciesType(species, 0);
    gBattleMons[battler].types[1] = GetSpeciesType(species, 1);
    gBattleMons[battler].types[2] = TYPE_MYSTERY;
    gBattleMons[battler].ability = GetAbilityBySpecies(species, gBattleMons[battler].abilityNum);
    if (TcgMon_IsCardMon(mon))
    {
        gBattleMons[battler].ability = ABILITY_NONE;
        gBattleMons[battler].item = ITEM_NONE;
    }
    if (species != SPECIES_NONE && gBattleMons[battler].hp > 0)
        gAbsentBattlerFlags &= ~(1u << battler);
}
