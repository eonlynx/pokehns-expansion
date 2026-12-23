#include "global.h"
#include "tcg.h"
#include "tcg_world.h"
#include "constants/characters.h"

struct TcgSaveData *TcgSave_Get(void)
{
    return (gSaveBlock3Ptr != NULL) ? &gSaveBlock3Ptr->tcg : NULL;
}

void Tcg_EnsureSaveData(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL || save->magic == TCG_SAVE_MAGIC)
        return;

    memset(save, 0, sizeof(*save));
    save->magic = TCG_SAVE_MAGIC;
    save->isCurrentDeckDefault = TRUE;
    save->currentDeckIndex = 0;
    save->unlockedDefaultDecksMask = 0;
    save->tcgFollowerSpecies = SPECIES_NONE;
    save->modeEnabled = FALSE;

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
        save->customDecks[i].wallpaper = 0;
        for (u32 j = 0; j < TCG_DECK_SIZE; j++)
            save->customDecks[i].cards[j] = 0;
    }
}

bool8 Tcg_IsModeEnabled(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    return save != NULL && save->magic == TCG_SAVE_MAGIC && save->modeEnabled;
}

void TcgMode_SetEnabled(bool8 enabled)
{
    Tcg_EnsureSaveData();
    struct TcgSaveData *save = TcgSave_Get();
    if (save != NULL)
    {
#if IS_HNS
        // The HnS intro locks the player's yes/no choice once per save.
        if (save->progressFlags & TCG_PROGRESS_MODE_CHOSEN)
            return;
#endif
        save->modeEnabled = enabled ? TRUE : FALSE;
    }
}

static u8 TcgSave_ReadCardCount(const struct TcgSaveData *save, u16 cardId)
{
    if (cardId < TCG_SAVE_CARD_CAPACITY)
        return save->cardCounts[cardId];

    u32 index = cardId - TCG_SAVE_CARD_CAPACITY;
    u32 bit = index * TCG_SAVE_EXTENDED_CARD_BITS;
    u32 byte = bit / 8;
    u32 shift = bit % 8;
    u32 packed = save->extendedCardCounts[byte];

    if (shift + TCG_SAVE_EXTENDED_CARD_BITS > 8)
        packed |= save->extendedCardCounts[byte + 1] << 8;
    return (packed >> shift) & TCG_SAVE_EXTENDED_CARD_MAX;
}

static void TcgSave_WriteCardCount(struct TcgSaveData *save, u16 cardId, u8 count)
{
    if (cardId < TCG_SAVE_CARD_CAPACITY)
    {
        save->cardCounts[cardId] = count;
        return;
    }

    u32 index = cardId - TCG_SAVE_CARD_CAPACITY;
    u32 bit = index * TCG_SAVE_EXTENDED_CARD_BITS;
    u32 byte = bit / 8;
    u32 shift = bit % 8;
    u32 packed = save->extendedCardCounts[byte];

    if (shift + TCG_SAVE_EXTENDED_CARD_BITS > 8)
        packed |= save->extendedCardCounts[byte + 1] << 8;
    packed = (packed & ~(TCG_SAVE_EXTENDED_CARD_MAX << shift))
           | (((u32)count & TCG_SAVE_EXTENDED_CARD_MAX) << shift);
    save->extendedCardCounts[byte] = packed & 0xFF;
    if (shift + TCG_SAVE_EXTENDED_CARD_BITS > 8)
        save->extendedCardCounts[byte + 1] = (packed >> 8) & 0xFF;
}

void TcgSave_ClearCardCounts(void)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL)
        return;
    memset(save->cardCounts, 0, sizeof(save->cardCounts));
    memset(save->extendedCardCounts, 0, sizeof(save->extendedCardCounts));
}

u16 TcgSave_GetCardCount(u16 cardId)
{
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL || save->magic != TCG_SAVE_MAGIC
     || cardId == 0 || cardId > gTcgCardCount
     || cardId >= TCG_SAVE_CARD_CAPACITY + TCG_SAVE_EXTENDED_CARD_COUNT)
        return 0;
    return TcgSave_ReadCardCount(save, cardId);
}

bool32 TcgSave_SetCardCount(u16 cardId, u16 count)
{
    Tcg_EnsureSaveData();
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL || cardId == 0 || cardId > gTcgCardCount
     || cardId >= TCG_SAVE_CARD_CAPACITY + TCG_SAVE_EXTENDED_CARD_COUNT)
        return FALSE;
    if (cardId >= TCG_SAVE_CARD_CAPACITY && count > TCG_SAVE_EXTENDED_CARD_MAX)
        count = TCG_SAVE_EXTENDED_CARD_MAX;
    TcgSave_WriteCardCount(save, cardId, (count > 255) ? 255 : (u8)count);
    return TRUE;
}

bool32 TcgSave_AddCard(u16 cardId, u16 count)
{
    Tcg_EnsureSaveData();
    struct TcgSaveData *save = TcgSave_Get();
    if (save == NULL || cardId == 0 || cardId > gTcgCardCount
     || cardId >= TCG_SAVE_CARD_CAPACITY + TCG_SAVE_EXTENDED_CARD_COUNT)
        return FALSE;
    u32 max = (cardId < TCG_SAVE_CARD_CAPACITY) ? 255 : TCG_SAVE_EXTENDED_CARD_MAX;
    u32 total = TcgSave_ReadCardCount(save, cardId) + count;
    TcgSave_WriteCardCount(save, cardId, (total > max) ? (u8)max : (u8)total);
    return TRUE;
}

bool32 AddCardToBag(u16 cardId, u16 count)
{
    bool32 added = TcgSave_AddCard(cardId, count);
    if (added)
        TcgPokedex_MarkOwnedCard(cardId);
    return added;
}
