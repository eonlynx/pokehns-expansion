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
typedef uint16_t bool16;
typedef uint32_t bool32;

#include "config/game_mode.h"

bool8 Tcg_IsModeEnabled(void);

#if GAME_MODE_SUPPORT == MODE_TCG_ONLY
static inline bool8 GameMode_IsTcg(void) { return TRUE; }
static inline bool8 GameMode_IsClassic(void) { return FALSE; }
#elif GAME_MODE_SUPPORT == MODE_CLASSIC_ONLY
static inline bool8 GameMode_IsTcg(void) { return FALSE; }
static inline bool8 GameMode_IsClassic(void) { return TRUE; }
#else
static inline bool8 GameMode_IsTcg(void) { return Tcg_IsModeEnabled(); }
static inline bool8 GameMode_IsClassic(void) { return !Tcg_IsModeEnabled(); }
#endif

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
#define TCG_SAVE_BATTLE_STATS_CAP 172
#define TCG_SAVE_BATTLE_STAT_BITS 31
#define TCG_SAVE_BATTLE_STATS_BYTES ((TCG_SAVE_BATTLE_STATS_CAP * TCG_SAVE_BATTLE_STAT_BITS + 7) / 8)
#define TCG_SAVE_MAX_BATTLE_COUNT 127
#define TCG_SAVE_MAX_BATTLE_WINS 9999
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
    u32 shinySeed;
    u8 shinyRatioMode;
};

struct ChallengeSettings
{
    u8 followerEnable:1;
    u8 followerLargeEnable:1;
    u8 autorunSurf:1;
    u8 autorunDive:1;
    u8 fishing:1;
    u8 evenFasterJoy:1;
    u8 unitSystem:1;
    u8 fastIntro:1;
    u8 fastBattle:1;
    u8 autoBattles:1;
    u8 optionStyle:1;
    u8 lrToRun:1;
    u8 ballPrompt:1;
    u8 newBackgrounds:1;
    u8 newBattleUI:1;
    u8 genOneRecharge:1;
    u8 musicOnOff:1;
    u8 runType:3;
    u8 disableMatchCall:1;
    u8 bikeMusic:1;
    u8 surfMusic:1;
    bool8 autoRun;
    u8 tx_Random_Chaos:1;
    u8 tx_Random_WildPokemon:1;
    u8 tx_Random_Similar:1;
    u8 tx_Random_MapBased:1;
    u8 tx_Random_IncludeLegendaries:1;
    u8 tx_Random_Type:1;
    u8 tx_Random_TypeEffectiveness:1;
    u8 tx_Random_Abilities:1;
    u8 tx_Random_Moves:1;
    u8 tx_Random_Trainer:1;
    u8 tx_Random_Evolutions:1;
    u8 tx_Random_EvolutionMethods:1;
    u8 tx_Random_Items:1;
    u8 tx_Random_Static:1;
    u8 tx_Random_Starter:1;
    u8 tx_Random_GenScope:1;
    u8 tx_Challenges_EvoLimit:2;
    u8 tx_Challenges_Nuzlocke:1;
    u8 tx_Challenges_NuzlockeHardcore:1;
    u8 tx_Challenges_PartyLimit:3;
    u8 tx_Challenges_OneTypeChallenge:5;
    u8 tx_Challenges_NoItemPlayer:1;
    u8 tx_Challenges_NoItemTrainer:1;
    u8 tx_Challenges_PkmnCenter:2;
    u8 tx_Challenges_LessEscapes:1;
    u8 tx_Challenges_BaseStatEqualizer:2;
    u8 tx_Challenges_LevelCap:2;
    u8 tx_Challenges_ExpMultiplier:2;
    u8 tx_Challenges_Mirror:1;
    u8 tx_Challenges_Mirror_Thief:1;
    u8 tx_Challenges_NoEVs:1;
    u8 tx_Challenges_PCHeal:1;
    u8 tx_Challenges_Expensive:3;
    u8 tx_Challenges_TrainerScalingIVs:2;
    u8 tx_Challenges_TrainerScalingEVs:2;
    u8 tx_Challenges_MaxPartyIVs:2;
    u8 tx_Nuzlocke_SpeciesClause:1;
    u8 tx_Nuzlocke_ShinyClause:1;
    u8 tx_Nuzlocke_Nicknaming:1;
    u8 tx_Nuzlocke_Deletion:1;
    u8 tx_Nuzlocke_EasyMode:1;
    u8 tx_Nuzlocke_RareCandy:1;
    u8 nuzlockeEncounterFlags[16];
    u8 tx_Mode_InfiniteTMs:1;
    u8 tx_Mode_PoisonSurvive:1;
    u8 tx_Mode_AlternateSpawns:1;
    u8 tx_Mode_Synchronize:1;
    u8 tx_Mode_Mints:1;
    u8 tx_Mode_New_Citrus:1;
    u8 tx_Mode_Fairy_Types:1;
    u8 tx_Mode_Sturdy:1;
    u8 tx_Mode_Modern_Moves:1;
    u8 tx_Mode_Legendary_Abilities:1;
    u8 tx_Features_ShinyColors:1;
    u8 tx_Features_RTCType:1;
    u8 tx_Features_LimitDifficulty:1;
    u8 tx_Features_WildMonDropItems:1;
    u8 tx_Features_FrontierBans:1;
    u8 tx_Difficulty_EscapeRopeDig:1;
    u8 tx_Features_ShinyChance:4;
    u8 tx_Features_RuleEditing:1;
    u8 tx_Tcg_TrainerAiTier:2;
    u8 tx_Tcg_WinMultiplier:2;
};

struct SaveBlock3
{
    struct TcgSaveData tcg;
    struct ChallengeSettings challengeSettings;
};

extern struct SaveBlock3 *gSaveBlock3Ptr;

#endif // GUARD_GLOBAL_H
