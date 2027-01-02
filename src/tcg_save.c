#include "global.h"
#include "tcg.h"
#include "tcg_world.h"
#include "constants/characters.h"

struct TcgSaveData *TcgSave_Get(void)
{
    return (gSaveBlock3Ptr != NULL) ? &gSaveBlock3Ptr->tcg : NULL;
}

// Called once when a new save is created. There is no lazy initialization for
// pre-TCG saves: the TCG/vanilla mode is chosen during new-game setup and
// cannot change later.
void InitTcgSaveData(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL)
        return;

    memset(save, 0, sizeof(*save));
    save->magic = TCG_SAVE_MAGIC;
    save->isCurrentDeckDefault = TRUE;
    save->currentDeckIndex = 0;
    save->tcgFollowerSpecies = SPECIES_NONE;

    for (u32 i = 0; i < MAX_CUSTOM_DECKS; i++)
    {
        save->customDecks[i].name[0] = CHAR_D;
        save->customDecks[i].name[1] = CHAR_E;
        save->customDecks[i].name[2] = CHAR_C;
        save->customDecks[i].name[3] = CHAR_K;
        save->customDecks[i].name[4] = CHAR_SPACE;
        if (i < 9)
        {
            save->customDecks[i].name[5] = CHAR_1 + i;
            save->customDecks[i].name[6] = EOS;
        }
        else
        {
            save->customDecks[i].name[5] = CHAR_1;
            save->customDecks[i].name[6] = CHAR_0 + (i - 9);
            save->customDecks[i].name[7] = EOS;
        }
        save->customDecks[i].wallpaper = i % TCG_BOX_DEFAULT_WALLPAPER_COUNT;
    }
}

bool8 Tcg_IsModeEnabled(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    return save != NULL && save->magic == TCG_SAVE_MAGIC && save->modeEnabled;
}

void TcgMode_SetEnabled(bool8 enabled)
{
    struct TcgSaveData *save = TcgSave_Get();

    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
#if IS_HNS
    // The new-game mode selector locks the chosen mode once per save.
    if (save->progressFlags & TCG_PROGRESS_MODE_CHOSEN)
        return;
#endif
    save->modeEnabled = enabled ? TRUE : FALSE;
}

static u8 TcgSave_GetPackedCardCount(const struct TcgSaveData *save, u16 cardId)
{
    u8 packed = save->cardCounts[cardId >> 1];

    return (cardId & 1) ? (packed >> 4) : (packed & 0xF);
}

static void TcgSave_SetPackedCardCount(struct TcgSaveData *save, u16 cardId, u8 count)
{
    u8 *packed = &save->cardCounts[cardId >> 1];

    if (cardId & 1)
        *packed = (*packed & 0x0F) | ((count & 0x0F) << 4);
    else
        *packed = (*packed & 0xF0) | (count & 0x0F);
}

static u16 TcgSave_CountDistinctOwnedCards(const struct TcgSaveData *save)
{
    u16 count = 0;
    u16 cardId;
    u16 limit = (gTcgCardCount < NUM_TCG_CARDS) ? gTcgCardCount : NUM_TCG_CARDS;

    for (cardId = 1; cardId <= limit; cardId++)
        if (TcgSave_GetPackedCardCount(save, cardId) != 0)
            count++;
    return count;
}

void TcgSave_ClearCardCounts(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL)
        return;
    memset(save->cardCounts, 0, sizeof(save->cardCounts));
}

u16 TcgSave_GetCardCount(u16 cardId)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL || save->magic != TCG_SAVE_MAGIC
     || cardId == 0 || cardId > gTcgCardCount || cardId >= TCG_SAVE_CARD_CAPACITY)
        return 0;
    return TcgSave_GetPackedCardCount(save, cardId);
}

bool32 TcgSave_SetCardCount(u16 cardId, u16 count)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL || save->magic != TCG_SAVE_MAGIC
     || cardId == 0 || cardId > gTcgCardCount
     || cardId >= TCG_SAVE_CARD_CAPACITY)
        return FALSE;
    if (count > TCG_SAVE_MAX_CARD_COUNT)
        count = TCG_SAVE_MAX_CARD_COUNT;
    TcgSave_SetPackedCardCount(save, cardId, (u8)count);
    return TRUE;
}

bool32 TcgSave_AddCard(u16 cardId, u16 count)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL || save->magic != TCG_SAVE_MAGIC
     || cardId == 0 || cardId > gTcgCardCount
     || cardId >= TCG_SAVE_CARD_CAPACITY)
        return FALSE;
    u32 current = TcgSave_GetPackedCardCount(save, cardId);
    if (current == 0 && count != 0
     && TcgSave_CountDistinctOwnedCards(save) >= TCG_SAVE_MAX_OWNED_DISTINCT)
        return FALSE;
    u32 total = current + count;
    if (total > TCG_SAVE_MAX_CARD_COUNT)
        return FALSE;
    TcgSave_SetPackedCardCount(save, cardId, (u8)total);
    return TRUE;
}

#define TCG_SAVE_BATTLE_ID_MASK      0x3FFu
#define TCG_SAVE_BATTLE_USED_MASK    0x7Fu
#define TCG_SAVE_BATTLE_WINS_MASK    0x3FFFu
#define TCG_SAVE_BATTLE_USED_SHIFT   10
#define TCG_SAVE_BATTLE_WINS_SHIFT   17
#define TCG_SAVE_BATTLE_RAW_MASK     0x7FFFFFFFu

static u32 TcgSave_ReadBattleStatRaw(const struct TcgSaveData *save, u16 index)
{
    u32 bitPos = (u32)index * TCG_SAVE_BATTLE_STAT_BITS;
    u32 bytePos = bitPos >> 3;
    u8 shift = bitPos & 7;
    u32 value = 0;
    u32 i;

    for (i = 0; i < 4 && bytePos + i < TCG_SAVE_BATTLE_STATS_BYTES; i++)
        value |= (u32)save->battleStats[bytePos + i] << (i * 8);
    value >>= shift;
    if (shift > 1)
        value |= (u32)save->battleStats[bytePos + 4] << (32 - shift);
    return value & TCG_SAVE_BATTLE_RAW_MASK;
}

static void TcgSave_WriteBattleStatRaw(struct TcgSaveData *save, u16 index, u32 value)
{
    u32 bitPos = (u32)index * TCG_SAVE_BATTLE_STAT_BITS;
    u32 bit;

    for (bit = 0; bit < TCG_SAVE_BATTLE_STAT_BITS; bit++)
    {
        u32 pos = bitPos + bit;
        u8 *byte = &save->battleStats[pos >> 3];
        u8 mask = (u8)(1u << (pos & 7));

        if (value & (1u << bit))
            *byte |= mask;
        else
            *byte &= ~mask;
    }
}

static void TcgSave_ReadBattleStat(const struct TcgSaveData *save, u16 index,
                                   u16 *cardId, u8 *used, u16 *won)
{
    u32 value = TcgSave_ReadBattleStatRaw(save, index);

    *cardId = value & TCG_SAVE_BATTLE_ID_MASK;
    *used = (value >> TCG_SAVE_BATTLE_USED_SHIFT) & TCG_SAVE_BATTLE_USED_MASK;
    *won = (value >> TCG_SAVE_BATTLE_WINS_SHIFT) & TCG_SAVE_BATTLE_WINS_MASK;
}

static void TcgSave_WriteBattleStat(struct TcgSaveData *save, u16 index,
                                    u16 cardId, u8 used, u16 won)
{
    u32 value = ((u32)cardId & TCG_SAVE_BATTLE_ID_MASK)
              | (((u32)used & TCG_SAVE_BATTLE_USED_MASK) << TCG_SAVE_BATTLE_USED_SHIFT)
              | (((u32)won & TCG_SAVE_BATTLE_WINS_MASK) << TCG_SAVE_BATTLE_WINS_SHIFT);

    TcgSave_WriteBattleStatRaw(save, index, value);
}

void TcgSave_AddBattleStat(u16 cardId, bool8 won)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 slot = TCG_SAVE_BATTLE_STATS_CAP;
    u16 lowestUsedSlot = 0;
    u8 lowestUsed = 0xFF;
    u16 i;

    if (save == NULL || save->magic != TCG_SAVE_MAGIC
     || cardId == 0 || cardId > gTcgCardCount)
        return;

    for (i = 0; i < TCG_SAVE_BATTLE_STATS_CAP; i++)
    {
        u16 entryId;
        u8 used;
        u16 wins;

        TcgSave_ReadBattleStat(save, i, &entryId, &used, &wins);
        if (entryId == 0)
        {
            slot = i;
            break;
        }
        if (entryId == cardId)
        {
            slot = i;
            if (used < TCG_SAVE_MAX_BATTLE_COUNT)
                used++;
            if (won && wins < TCG_SAVE_MAX_BATTLE_WINS)
                wins++;
            TcgSave_WriteBattleStat(save, i, cardId, used, wins);
            return;
        }
        if (used < lowestUsed)
        {
            lowestUsed = used;
            lowestUsedSlot = i;
        }
    }

    if (slot >= TCG_SAVE_BATTLE_STATS_CAP)
        slot = lowestUsedSlot;
    TcgSave_WriteBattleStat(save, slot, cardId, 1, won ? 1 : 0);
}

// Debug helper: set one card's win counter without changing its used count.
// A missing entry is inserted with used=1 so the entry remains a valid battle
// stat record.
void TcgSave_SetCardWonCount(u16 cardId, u16 wins)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 slot = TCG_SAVE_BATTLE_STATS_CAP;
    u16 lowestUsedSlot = 0;
    u8 lowestUsed = 0xFF;
    u16 i;

    if (save == NULL || save->magic != TCG_SAVE_MAGIC
     || cardId == 0 || cardId > gTcgCardCount)
        return;
    if (wins > TCG_SAVE_MAX_BATTLE_WINS)
        wins = TCG_SAVE_MAX_BATTLE_WINS;

    for (i = 0; i < TCG_SAVE_BATTLE_STATS_CAP; i++)
    {
        u16 entryId;
        u8 used;
        u16 oldWins;

        TcgSave_ReadBattleStat(save, i, &entryId, &used, &oldWins);
        if (entryId == 0)
        {
            slot = i;
            break;
        }
        if (entryId == cardId)
        {
            TcgSave_WriteBattleStat(save, i, cardId, used == 0 ? 1 : used, wins);
            return;
        }
        if (used < lowestUsed)
        {
            lowestUsed = used;
            lowestUsedSlot = i;
        }
    }

    if (slot >= TCG_SAVE_BATTLE_STATS_CAP)
        slot = lowestUsedSlot;
    TcgSave_WriteBattleStat(save, slot, cardId, 1, wins);
}

u16 TcgSave_GetCardUsedCount(u16 cardId)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 i;

    if (save == NULL || save->magic != TCG_SAVE_MAGIC || cardId == 0)
        return 0;
    for (i = 0; i < TCG_SAVE_BATTLE_STATS_CAP; i++)
    {
        u16 entryId;
        u8 used;
        u16 wins;

        TcgSave_ReadBattleStat(save, i, &entryId, &used, &wins);
        if (entryId == 0)
            break;
        if (entryId == cardId)
            return used;
    }
    return 0;
}

u16 TcgSave_GetCardWonCount(u16 cardId)
{
    struct TcgSaveData *save = TcgSave_Get();
    u16 i;

    if (save == NULL || save->magic != TCG_SAVE_MAGIC || cardId == 0)
        return 0;
    for (i = 0; i < TCG_SAVE_BATTLE_STATS_CAP; i++)
    {
        u16 entryId;
        u8 used;
        u16 wins;

        TcgSave_ReadBattleStat(save, i, &entryId, &used, &wins);
        if (entryId == 0)
            break;
        if (entryId == cardId)
            return wins;
    }
    return 0;
}

bool32 AddCardToBag(u16 cardId, u16 count)
{
    bool32 added = TcgSave_AddCard(cardId, count);
    if (added)
        TcgPokedex_MarkOwnedCard(cardId);
    return added;
}
