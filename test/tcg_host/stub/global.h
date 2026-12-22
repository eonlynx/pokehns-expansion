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
#define NUM_TCG_CARDS 463
#define POKEMON_NAME_LENGTH 10

struct Pokemon;
struct BattlePokemon;

struct TcgDeck
{
    u8 name[16];
    u8 wallpaper;
    u16 cards[DECK_SIZE];
};

#endif // GUARD_GLOBAL_H
