#ifndef GUARD_POKEMON_H
#define GUARD_POKEMON_H

#include "global.h"
#include "constants/pokedex.h"

struct Pokemon
{
    u16 cardId;
    u16 species;
    u16 hp;
    u16 maxHp;
    u32 status;
    u32 personality;
};

enum MonDataField
{
    MON_DATA_SPECIES = 0,
    MON_DATA_HP,
    MON_DATA_MAX_HP,
    MON_DATA_STATUS,
    MON_DATA_NICKNAME,
    MON_DATA_PERSONALITY,
    MON_DATA_IS_EGG,
    MON_DATA_EXP,
};

u32 GetMonData(const struct Pokemon *mon, u8 field, ...);
void SetMonData(struct Pokemon *mon, u8 field, const void *value);
void ZeroMonData(struct Pokemon *mon);
struct Pokemon *GetBattlerMon(int battler);
const u8 *GetSpeciesName(u16 species);
enum NationalDexOrder SpeciesToNationalPokedexNum(u16 species);

extern struct Pokemon gParties[4][PARTY_SIZE];
extern u8 gPartiesCount[4];
extern u8 gBattlersCount;
extern u32 gBattleTypeFlags;
extern u32 gBattleTurnCounter;

#endif // GUARD_POKEMON_H
