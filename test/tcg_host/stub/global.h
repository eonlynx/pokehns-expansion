#ifndef GUARD_GLOBAL_H
#define GUARD_GLOBAL_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "constants/species.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef bool bool8;
typedef uint32_t bool32;

#define EWRAM_DATA
#define COMMON_DATA
#define ALIGNED(x)
#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))
#define STATIC_ASSERT(expr, name) _Static_assert(expr, #name)
#define UNUSED
#define _(x) x
#define COMPOUND_STRING(str) ((const u8 *)(str))
#define FALSE 0
#define TRUE 1
#define PARTY_SIZE 6
#define NUM_BATTLE_SIDES 2
#define MAX_BATTLERS_COUNT 4
#define DECK_SIZE 20
#define TCG_DECK_SIZE DECK_SIZE
#define MAX_CUSTOM_DECKS 14
#define MAX_DEFAULT_DECKS 32
#define MAX_FIELD_POKEMON 4
#define NUM_TCG_CARDS 723
#define POKEMON_NAME_LENGTH 10

struct Pokemon;
struct BattlePokemon;

struct TcgDeck
{
    u8 name[16];
    u8 wallpaper;
    u16 cards[DECK_SIZE];
};

#define TCG_DECK_NAME_LENGTH 8
#define TCG_QUICK_SWAP_SLOTS 4
#define TCG_QUICK_SWAP_DEFAULT_FLAG 0x8000
#define TCG_QUICK_SWAP_CUSTOM_FLAG 0x4000
#define TCG_QUICK_SWAP_INDEX_MASK 0x00FF

#define TCG_SAVE_MAGIC 0x54434731
#define TCG_SAVE_CARD_CAPACITY (NUM_TCG_CARDS + 1)
#define TCG_SAVE_CARD_COUNT_BYTES ((TCG_SAVE_CARD_CAPACITY + 1) / 2)
#define TCG_SAVE_MAX_CARD_COUNT 15
#define TCG_SAVE_MAX_OWNED_DISTINCT 546
#define TCG_SAVE_BATTLE_STATS_CAP 210
#define TCG_SAVE_BATTLE_STATS_BYTES (TCG_SAVE_BATTLE_STATS_CAP * 3)
#define TCG_SAVE_MAX_BATTLE_COUNT 127
#define TCG_SAVE_DECK_CARD_BITS 10
#define TCG_SAVE_DECK_CARD_BYTES ((TCG_DECK_SIZE * TCG_SAVE_DECK_CARD_BITS + 7) / 8)

struct TcgCustomDeck
{
    u8 name[TCG_DECK_NAME_LENGTH + 1];
    u8 wallpaper;
    u8 cardBytes[TCG_SAVE_DECK_CARD_BYTES];
};

static inline u16 TcgCustomDeck_GetCard(const struct TcgCustomDeck *deck, u32 index)
{
    u32 bitPos;
    u16 word;

    if (deck == (const struct TcgCustomDeck *)0 || index >= TCG_DECK_SIZE)
        return 0;
    bitPos = index * TCG_SAVE_DECK_CARD_BITS;
    word = deck->cardBytes[bitPos >> 3]
         | (deck->cardBytes[(bitPos >> 3) + 1] << 8);
    return (word >> (bitPos & 7)) & 0x3FF;
}

static inline void TcgCustomDeck_SetCard(struct TcgCustomDeck *deck, u32 index, u16 cardId)
{
    u32 bitPos;
    u32 shift;
    u16 word;

    if (deck == (struct TcgCustomDeck *)0 || index >= TCG_DECK_SIZE)
        return;
    bitPos = index * TCG_SAVE_DECK_CARD_BITS;
    shift = bitPos & 7;
    word = deck->cardBytes[bitPos >> 3]
         | (deck->cardBytes[(bitPos >> 3) + 1] << 8);
    word = (word & ~(u16)(0x3FF << shift))
         | (u16)((cardId & 0x3FF) << shift);
    deck->cardBytes[bitPos >> 3] = word & 0xFF;
    deck->cardBytes[(bitPos >> 3) + 1] = word >> 8;
}

struct TcgSaveData
{
    u32 magic;
    u32 unlockedDefaultDecksMask;
    u32 progressFlags;
    struct TcgCustomDeck customDecks[MAX_CUSTOM_DECKS];
    u16 tcgFollowerSpecies;
    u8 modeEnabled;
    u8 isCurrentDeckDefault;
    u8 currentDeckIndex;
    u8 cardCounts[TCG_SAVE_CARD_COUNT_BYTES];
    u8 battleStats[TCG_SAVE_BATTLE_STATS_BYTES];
    u16 quickSwapDecks[TCG_QUICK_SWAP_SLOTS];
};

struct SaveBlock3
{
    struct TcgSaveData tcg;
};

extern struct SaveBlock3 *gSaveBlock3Ptr;

#endif // GUARD_GLOBAL_H
