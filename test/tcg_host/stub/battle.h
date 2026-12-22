#ifndef GUARD_BATTLE_H
#define GUARD_BATTLE_H

#include "global.h"
#include "constants/moves.h"
#include "pokemon.h"

#define B_WIN_MSG 0
#define B_WIN_ACTION_PROMPT 1
#define B_WIN_ACTION_MENU 2
#define STATUS1_SLEEP (1u << 0)
#define STATUS1_POISON (1u << 1)
#define STATUS1_BURN (1u << 2)
#define STATUS1_PARALYSIS (1u << 3)
#define STATUS1_FREEZE (1u << 4)
#define STATUS1_FROSTBITE (1u << 5)
#define STATUS1_ANY 0xFFu
#define STATUS1_SLEEP_TURN(n) ((n) << 8)

struct BattleVolatiles
{
    u8 confusionTurns;
    u16 disabledMove;
    u8 disableTimer;
};

struct BattlePokemon
{
    u16 species;
    u16 hp;
    u16 maxHP;
    u32 status1;
    struct BattleVolatiles volatiles;
};

enum BattleSide
{
    B_SIDE_PLAYER = 0,
    B_SIDE_OPPONENT,
};

enum BattleTrainer
{
    B_TRAINER_PLAYER = 0,
    B_TRAINER_OPPONENT_A,
    B_TRAINER_PARTNER,
    B_TRAINER_OPPONENT_B,
};

enum BattlerPosition
{
    B_POSITION_PLAYER_LEFT = 0,
    B_POSITION_PLAYER_RIGHT,
    B_POSITION_OPPONENT_LEFT,
    B_POSITION_OPPONENT_RIGHT,
};

enum BattlerId
{
    B_BATTLER_0 = 0,
    B_BATTLER_1,
    B_BATTLER_2,
    B_BATTLER_3,
};

enum BattlerId GetBattlerAtPosition(enum BattlerPosition position);
extern struct BattlePokemon gBattleMons[MAX_BATTLERS_COUNT];

#endif // GUARD_BATTLE_H
