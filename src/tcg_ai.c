#include "global.h"
#include "battle.h"
#include "battle_ai_main.h"
#include "battle_setup.h"
#include "challenge_menu.h"
#include "data.h"
#include "pokemon.h"
#include "tcg.h"
#include "tcg_ai.h"
#include "tcg_challenges.h"
#include "tcg_field.h"
#include "tcg_hand.h"
#include "tcg_trainer_rules.h"
#include "constants/battle_ai.h"
#include "constants/tcg_cards.h"

static struct Pokemon *TcgAiParty(u8 side)
{
    return gParties[(side == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A];
}

static enum BattlerId TcgAiActiveBattler(u8 side)
{
    return GetBattlerAtPosition((side == B_SIDE_PLAYER) ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
}

static enum TcgAiTier TcgAiTierFromFlags(u64 flags)
{
    if ((flags & AI_FLAG_SMART_TRAINER) == AI_FLAG_SMART_TRAINER)
    {
        if (flags & AI_FLAG_PREDICTION)
            return TCG_AI_PREDICTIVE;
        return TCG_AI_SMART;
    }
    if ((flags & AI_FLAG_BASIC_TRAINER) == AI_FLAG_BASIC_TRAINER)
        return TCG_AI_STANDARD;
    if ((flags & (AI_FLAG_TRY_TO_2HKO | AI_FLAG_HP_AWARE)) != 0)
        return TCG_AI_SMART;
    if ((flags & AI_FLAG_CHECK_VIABILITY) != 0)
        return TCG_AI_STANDARD;
    return TCG_AI_BASIC;
}

static enum TcgAiTier TcgAiApplyConfiguredTier(enum TcgAiTier tier)
{
    u8 setting = GetCurrentTcgTrainerAiTier();

    if (setting == 3)
        return TCG_AI_PREDICTIVE;
    if (setting == 2)
        return (tier < TCG_AI_SMART) ? TCG_AI_SMART : tier;
    if (setting == 1)
    {
        u8 badges = GetChallengesBadgeCount();

        if (badges >= 8)
            return (tier < TCG_AI_SMART) ? TCG_AI_SMART : tier;
        if (badges >= 3)
            return (tier < TCG_AI_STANDARD) ? TCG_AI_STANDARD : tier;
    }
    return tier;
}

enum TcgAiTier TcgAI_GetTier(u8 side)
{
    // The player's auto-battle uses the same heuristics as the strongest
    // rival tier so it never falls back to the deliberately weak Basic tier.
    if (side == B_SIDE_PLAYER)
        return TCG_AI_PREDICTIVE;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
    {
        if (!IsWildMonSmart())
            return TCG_AI_BASIC;
        return TcgAiTierFromFlags(GetWildAiFlags());
    }
    return TcgAiApplyConfiguredTier(
        TcgAiTierFromFlags(GetTrainerAIFlagsFromId(TRAINER_BATTLE_PARAM.opponentA)));
}

u8 TcgAI_HandCount(u8 side)
{
    if (side == B_SIDE_PLAYER)
        return TcgHand_GetCount();
    return gTcgBattleState.opponentHandCount;
}

u16 TcgAI_HandCard(u8 side, u8 index)
{
    if (side == B_SIDE_PLAYER)
        return TcgHand_GetCard(index);
    if (index >= gTcgBattleState.opponentHandCount)
        return 0;
    return gTcgBattleState.opponentHand[index];
}

void TcgAI_RemoveHandAt(u8 side, u8 index)
{
    if (side == B_SIDE_PLAYER)
    {
        TcgHand_RemoveAt(index);
        return;
    }
    if (index >= gTcgBattleState.opponentHandCount)
        return;
    for (u8 j = index; j + 1 < gTcgBattleState.opponentHandCount; j++)
        gTcgBattleState.opponentHand[j] = gTcgBattleState.opponentHand[j + 1];
    gTcgBattleState.opponentHand[--gTcgBattleState.opponentHandCount] = 0;
}

static u8 TcgAiCountFieldPokemon(u8 side)
{
    struct Pokemon *party = TcgAiParty(side);
    u8 count = 0;

    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        if (GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&party[slot], MON_DATA_HP) > 0)
            count++;
    }
    return count;
}

static u8 TcgAiCountBenchPokemon(u8 side)
{
    struct Pokemon *party = TcgAiParty(side);
    u8 count = 0;

    for (u8 slot = 1; slot < MAX_FIELD_POKEMON; slot++)
    {
        if (GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&party[slot], MON_DATA_HP) > 0)
            count++;
    }
    return count;
}

static bool8 TcgAiHandHasEvolutionFor(u8 side, u16 species)
{
    const struct TcgCardInfo *current = GetTcgCardInfo(GetCardIdFromSpecies(species));
    u8 count = TcgAI_HandCount(side);

    if (current == NULL)
        return FALSE;
    for (u8 i = 0; i < count; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(TcgAI_HandCard(side, i));

        if (info != NULL
         && TcgChallenges_IsEvolutionMatch(current, info)
         && TcgChallenges_CanEvolveCard(info))
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgAiDeckHasEvolutionFor(u8 side, u16 species)
{
    const struct TcgCardInfo *current = GetTcgCardInfo(GetCardIdFromSpecies(species));
    const u16 *deck = (side == B_SIDE_PLAYER)
        ? gTcgBattleState.playerDeckRemaining : gTcgBattleState.opponentDeckRemaining;
    u8 count = (side == B_SIDE_PLAYER)
        ? gTcgBattleState.playerDeckRemainingCount : gTcgBattleState.opponentDeckRemainingCount;

    if (current == NULL)
        return FALSE;
    for (u8 i = 0; i < count; i++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(deck[i]);

        if (info != NULL
         && TcgChallenges_IsEvolutionMatch(current, info)
         && TcgChallenges_CanEvolveCard(info))
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgAiSideHasPower(u8 side)
{
    struct Pokemon *party = TcgAiParty(side);

    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        const struct TcgCardInfo *info;

        if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
         || GetMonData(&party[slot], MON_DATA_HP) == 0)
            continue;
        info = GetTcgCardInfo(GetMonCardId(&party[slot]));
        if (info != NULL && TcgChallenges_GetCardPowerId(info) != 0)
            return TRUE;
    }
    return FALSE;
}

static bool8 TcgAiCardUsesEnergyType(const struct TcgCardInfo *info, u8 type)
{
    const struct TcgAttackCost *move1 = TcgChallenges_GetAttackCost(info, 0);
    const struct TcgAttackCost *move2 = TcgChallenges_GetAttackCost(info, 1);

    return (move1 != NULL && move1->energyCount[type] > 0)
        || (move2 != NULL && move2->energyCount[type] > 0);
}

static bool8 TcgAiEnergyUnlocksAttack(u8 side, u8 slot, u8 type)
{
    struct Pokemon *party = TcgAiParty(side);
    const struct TcgCardInfo *info;

    if (slot >= MAX_FIELD_POKEMON
     || GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
     || GetMonData(&party[slot], MON_DATA_HP) == 0)
        return FALSE;
    info = GetTcgCardInfo(GetMonCardId(&party[slot]));
    if (info == NULL)
        return FALSE;

    for (u8 moveSlot = 0; moveSlot < MAX_MON_MOVES; moveSlot++)
    {
        const struct TcgAttackCost *cost = GetTcgMoveCost(info, moveSlot);
        bool8 canPay = TRUE;

        if (cost == NULL
         || !TcgMove_CanUse(side, info, moveSlot)
         || HasEnoughEnergyForAttack(side, slot, cost))
            continue;

        for (u8 energy = 0; energy < NUM_ENERGY_TYPES; energy++)
        {
            u8 have = gTcgBattleState.slotEnergyByType[side][slot][energy];

            if (energy == type)
                have++;
            if (have < cost->energyCount[energy])
            {
                canPay = FALSE;
                break;
            }
        }
        if (canPay)
            return TRUE;
    }
    return FALSE;
}

u8 TcgAI_FindAttackSlot(u8 side, u16 *outDamage)
{
    struct Pokemon *party = TcgAiParty(side);
    enum BattlerId active = TcgAiActiveBattler(side);
    const struct TcgCardInfo *info;
    u8 costEnergySlot = 0;
    u8 bestSlot = 0xFF;
    u16 bestDamage = 0;

    if (outDamage != NULL)
        *outDamage = 0;
    if (gBattleTurnCounter == 0
     && gTcgBattleState.firstTurnFirstPlayer == (side == B_SIDE_PLAYER))
        return 0xFF;
    if ((gBattleMons[active].status1 | GetMonData(GetBattlerMon(active), MON_DATA_STATUS))
        & (STATUS1_SLEEP | STATUS1_PARALYSIS))
        return 0xFF;

    info = GetTcgCardInfo(GetMonCardId(&party[0]));
    if (info != NULL && info->cardId == CARD_CLEFAIRY_DOLL)
    {
        s8 hypnoSlot = GetTcgPuppetMasterHypnoSlot(side);

        if (hypnoSlot >= 0)
        {
            const struct TcgCardInfo *hypno = GetTcgCardInfo(GetMonCardId(&party[hypnoSlot]));

            if (hypno != NULL)
            {
                info = hypno;
                costEnergySlot = hypnoSlot;
            }
        }
    }
    if (info == NULL)
        return 0xFF;

    for (u8 moveSlot = 0; moveSlot < MAX_MON_MOVES; moveSlot++)
    {
        const struct TcgAttackCost *cost = GetTcgMoveCost(info, moveSlot);
        u8 cardSlot;
        u16 damage;

        if (cost == NULL || !TcgMove_CanUse(side, info, moveSlot))
            continue;
        if (!HasEnoughEnergyForAttack(side, costEnergySlot, cost))
            continue;
        cardSlot = (TcgChallenges_GetCardPowerId(info) != 0)
            ? ((moveSlot == 1) ? 0 : 1)
            : ((moveSlot == 0) ? 0 : 1);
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

static bool8 TcgAiHasLethalAttack(u8 side)
{
    u8 foeSide = side ^ 1;
    u16 damage = 0;
    enum BattlerId foe = TcgAiActiveBattler(foeSide);

    if (TcgAI_FindAttackSlot(side, &damage) == 0xFF || gTcgBattleState.attackShield[foe] != 0)
        return FALSE;
    return damage >= GetMonData(&TcgAiParty(foeSide)[0], MON_DATA_HP);
}

static u16 TcgAiScoreTrainer(u8 side, u16 cardId)
{
    u8 foeSide = side ^ 1;
    struct Pokemon *party = TcgAiParty(side);
    struct Pokemon *foe = TcgAiParty(foeSide);
    u16 hp = GetMonData(&party[0], MON_DATA_HP);
    u16 maxHp = GetMonData(&party[0], MON_DATA_MAX_HP);
    u16 missing = (maxHp > hp) ? maxHp - hp : 0;
    u16 foeHp = GetMonData(&foe[0], MON_DATA_HP);
    u16 damage = 0;
    u8 move = TcgAI_FindAttackSlot(side, &damage);
    bool8 canAttack = (move != 0xFF);
    u8 hand = TcgAI_HandCount(side);
    u8 foeHand = TcgAI_HandCount(foeSide);
    u8 bench = TcgAiCountBenchPokemon(side);
    u8 field = TcgAiCountFieldPokemon(side);
    u16 totalDamage = 0;
    enum BattlerId active = TcgAiActiveBattler(side);

    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        u16 monHp = GetMonData(&party[slot], MON_DATA_HP);
        u16 monMax = GetMonData(&party[slot], MON_DATA_MAX_HP);
        if (GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE && monMax > monHp)
            totalDamage += monMax - monHp;
    }

    switch (cardId)
    {
    case CARD_PROFESSOR_OAK:
        return (hand <= 3) ? 95 : ((hand <= 5) ? 65 : 20);
    case CARD_BILL:
    case CARD_BILLS_TELEPORTER:
        return (hand <= 4) ? 85 : 50;
    case CARD_HERE_COMES_TEAM_ROCKET:
        return 35;
    case CARD_CHALLENGE:
        return 45;
    case CARD_POTION:
        return (missing >= 20) ? 65 : 0;
    case CARD_SUPER_POTION:
        return (missing >= 30) ? 70 : 0;
    case CARD_FULL_HEAL:
        return (gBattleMons[active].status1 != 0
             || gBattleMons[active].volatiles.confusionTurns > 0) ? 80 : 0;
    case CARD_POKEMON_CENTER:
        return (totalDamage >= 40) ? 80 : 0;
    case CARD_SWITCH:
        return (bench > 0 && maxHp > 0 && hp * 100 / maxHp <= 45) ? 75 : 0;
    case CARD_GUST_OF_WIND:
        if (bench == 0 || !canAttack)
            return 0;
        for (u8 slot = 1; slot < MAX_FIELD_POKEMON; slot++)
        {
            u16 benchHp = GetMonData(&foe[slot], MON_DATA_HP);
            if (GetMonData(&foe[slot], MON_DATA_SPECIES) != SPECIES_NONE && benchHp > 0 && damage >= benchHp)
                return 95;
        }
        return 25;
    case CARD_PLUS_POWER:
        if (!canAttack)
            return 0;
        return (damage < foeHp && damage + 10 >= foeHp) ? 95 : 30;
    case CARD_DEFENDER:
        return (maxHp > 0 && hp * 100 / maxHp <= 60) ? 65 : 20;
    case CARD_ENERGY_REMOVAL:
        return (gTcgBattleState.slotEnergyCount[foeSide][0] > 0) ? 60 : 0;
    case CARD_SUPER_ENERGY_REMOVAL:
        return (gTcgBattleState.slotEnergyCount[foeSide][0] >= 2) ? 75 : 0;
    case CARD_SLEEP:
        return 55;
    case CARD_IMAKUNI_CARD:
        return 45;
    case CARD_GOOP_GAS_ATTACK:
        return TcgAiSideHasPower(foeSide) ? 85 : 0;
    case CARD_COMPUTER_ERROR:
        return (foeHand >= 6) ? 55 : 0;
    case CARD_LASS:
        return 60;
    case CARD_ROCKETS_SNEAK_ATTACK:
        return 60;
    case CARD_THE_ROCKETS_TRAP:
        return (foeHand >= 3) ? 55 : 20;
    case CARD_IMPOSTER_PROFESSOR_OAK:
        return (foeHand <= 3) ? 60 : 15;
    case CARD_IMPOSTER_OAKS_REVENGE:
        return (foeHand >= 5) ? 55 : 20;
    case CARD_MASTER_BALL:
        return 85;
    case CARD_COMPUTER_SEARCH:
        return 70;
    case CARD_POKE_RECEIVER:
        return 65;
    case CARD_BILLS_COMPUTER:
    case CARD_THE_BOSSS_WAY:
    case CARD_MOON_STONE:
        return 60;
    case CARD_POKEMON_BREEDER:
        return TcgTrainerRules_CanUseBreeder(side) ? 75 : 0;
    case CARD_REVIVE:
    case CARD_MAX_REVIVE:
        return (field < MAX_FIELD_POKEMON) ? 85 : 0;
    case CARD_MR_FUJI:
        return (bench > 0 && totalDamage >= 20) ? 60 : 0;
    case CARD_SCOOP_UP:
    case CARD_SUPER_SCOOP_UP:
        return (bench > 0 && maxHp > 0 && hp * 100 / maxHp <= 50) ? 30 : 0;
    case CARD_POKEMON_FLUTE:
        return 55;
    case CARD_ITEM_FINDER:
        return 45;
    case CARD_POKEMON_TRADER:
        return 50;
    case CARD_DEVOLUTION_SPRAY:
        return 25;
    case CARD_POKEMON_RECALL:
        return 35;
    case CARD_NIGHTLY_GARBAGE_RUN:
        return 35;
    case CARD_RECYCLE:
        return 20;
    case CARD_FOSSIL_EXCAVATION:
        return 50;
    case CARD_MAINTENANCE:
        return 20;
    case CARD_GAMBLER:
        return (hand <= 2) ? 35 : 0;
    case CARD_POKEDEX:
        return 25;
    case CARD_DIGGER:
        return 20;
    default:
        return 15;
    }
}

static bool8 TcgAiIsSupportedTrainer(u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

    if (info == NULL)
        return FALSE;
    return info->cardType == CARD_TYPE_TRAINER_ITEM || info->cardType == CARD_TYPE_TRAINER_SUPPORTER;
}

s8 TcgAI_FindTrainerCard(u8 side)
{
    enum TcgAiTier tier = TcgAI_GetTier(side);
    s8 bestIndex = -1;
    u16 bestScore = 0;
    u8 playable[10];
    u8 playableCount = 0;
    u8 handCount = TcgAI_HandCount(side);

    if (tier == TCG_AI_PREDICTIVE && TcgAiHasLethalAttack(side))
        return -1;

    for (u8 i = 0; i < handCount; i++)
    {
        u16 cardId = TcgAI_HandCard(side, i);
        u16 score;

        if (!TcgAiIsSupportedTrainer(cardId))
            continue;
        if (!TcgTrainerRules_CanUse(cardId, side))
            continue;

        if (tier == TCG_AI_BASIC)
        {
            if (playableCount < ARRAY_COUNT(playable))
                playable[playableCount++] = i;
            continue;
        }

        score = TcgAiScoreTrainer(side, cardId);
        if (score > bestScore)
        {
            bestScore = score;
            bestIndex = i;
        }
    }

    if (tier == TCG_AI_BASIC)
    {
        if (playableCount == 0 || (Random() % 100) >= 40)
            return -1;
        return (s8)playable[Random() % playableCount];
    }
    if (tier == TCG_AI_STANDARD)
        return (bestScore >= 35) ? bestIndex : -1;
    if (tier == TCG_AI_SMART)
        return (bestScore >= 25) ? bestIndex : -1;
    return (bestScore >= 20) ? bestIndex : -1;
}

bool32 TcgAI_FindEvolution(u8 side, u16 *outCardId, u8 *outSlot)
{
    s16 bestScore = -1;
    u16 bestCard = 0;
    u8 bestSlot = 0xFF;
    u8 handCount = TcgAI_HandCount(side);

    if (TcgAI_GetTier(side) == TCG_AI_BASIC
     && (Random() % 100) < 50)
        return FALSE;

    for (u8 i = 0; i < handCount; i++)
    {
        u16 cardId = TcgAI_HandCard(side, i);
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
        u8 slot;
        s16 score;

        if (info == NULL
         || (info->cardType != CARD_TYPE_POKEMON_STAGE1 && info->cardType != CARD_TYPE_POKEMON_STAGE2))
            continue;

        slot = TcgField_FindEvolveSlot(side, info);
        if (slot == 0xFF)
            continue;

        score = info->maxHp + TcgChallenges_GetAttackDamage(info, 0)
              + TcgChallenges_GetAttackDamage(info, 1) * 2;
        if (info->cardType == CARD_TYPE_POKEMON_STAGE2)
            score += 40;
        if (slot == 0)
            score += 25;

        if (score > bestScore)
        {
            bestScore = score;
            bestCard = cardId;
            bestSlot = slot;
        }
    }

    if (bestSlot == 0xFF)
        return FALSE;
    *outCardId = bestCard;
    *outSlot = bestSlot;
    return TRUE;
}

bool32 TcgAI_FindBasic(u8 side, u16 *outCardId, u8 *outSlot)
{
    struct Pokemon *party = TcgAiParty(side);
    enum TcgAiTier tier = TcgAI_GetTier(side);
    s16 bestScore = -1;
    u16 bestCard = 0;
    u8 bestSlot = 0xFF;
    u8 bench = TcgAiCountBenchPokemon(side);
    u8 field = TcgAiCountFieldPokemon(side);
    u8 handCount = TcgAI_HandCount(side);

    if (side == B_SIDE_OPPONENT
     && gTcgBattleState.opponentBasicsPlayedThisTurn >= 2 && field > 0)
        return FALSE;

    if (GetMonData(&party[0], MON_DATA_SPECIES) == SPECIES_NONE)
        bestSlot = 0;
    else
        bestSlot = TcgField_FindBenchSlot(side);
    if (bestSlot == 0xFF)
        return FALSE;

    if (tier == TCG_AI_BASIC)
    {
        u16 playable[10];
        u8 count = 0;

        if (bestSlot != 0 && bench >= 1)
            return FALSE;
        for (u8 i = 0; i < handCount; i++)
        {
            u16 cardId = TcgAI_HandCard(side, i);
            const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

            if (info != NULL && info->cardType == CARD_TYPE_POKEMON_BASIC
             && info->species != SPECIES_NONE)
                playable[count++] = cardId;
        }
        if (count == 0)
            return FALSE;
        *outCardId = playable[Random() % count];
        *outSlot = bestSlot;
        return TRUE;
    }

    for (u8 i = 0; i < handCount; i++)
    {
        u16 cardId = TcgAI_HandCard(side, i);
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
        bool8 evolves;
        s16 score;

        if (info == NULL || info->cardType != CARD_TYPE_POKEMON_BASIC || info->species == SPECIES_NONE)
            continue;

        evolves = TcgAiHandHasEvolutionFor(side, info->species)
               || TcgAiDeckHasEvolutionFor(side, info->species);
        // Do not blindly dump every Basic. With a developed Bench only keep
        // playing Basics that are part of an evolution line or rebuild a
        // depleted board.
        if (bench >= 2 && !evolves && field >= 2)
            continue;

        score = info->maxHp + TcgChallenges_GetAttackDamage(info, 0)
              + TcgChallenges_GetAttackDamage(info, 1) + (evolves ? 80 : 0);
        if (score > bestScore)
        {
            bestScore = score;
            bestCard = cardId;
        }
    }

    if (bestCard == 0)
        return FALSE;
    *outCardId = bestCard;
    *outSlot = bestSlot;
    return TRUE;
}

u8 TcgAI_ChooseEnergySlot(u8 side)
{
    struct Pokemon *party = TcgAiParty(side);
    enum TcgAiTier tier = TcgAI_GetTier(side);
    u8 type = gTcgBattleState.lastGeneratedEnergyType[side];
    s16 bestScore = -1000;
    u8 bestSlot = 0;

    if (type >= NUM_ENERGY_TYPES)
        type = ENERGY_COLORLESS;

    if (tier == TCG_AI_BASIC)
    {
        for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
        {
            if (GetMonData(&party[slot], MON_DATA_SPECIES) != SPECIES_NONE
             && GetMonData(&party[slot], MON_DATA_HP) > 0)
                return slot;
        }
        return 0;
    }

    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        const struct TcgCardInfo *info;
        s16 score = 0;
        u8 energy;

        if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
         || GetMonData(&party[slot], MON_DATA_HP) == 0)
            continue;

        info = GetTcgCardInfo(GetMonCardId(&party[slot]));
        if (info == NULL)
            continue;
        energy = gTcgBattleState.slotEnergyCount[side][slot];

        if (slot == 0)
            score += (tier >= TCG_AI_SMART) ? 55 : 35;
        if (tier >= TCG_AI_SMART && TcgAiHandHasEvolutionFor(side, info->species))
            score += 45;
        if (TcgAiCardUsesEnergyType(info, type))
            score += (tier >= TCG_AI_SMART) ? 30 : 15;
        if (tier >= TCG_AI_SMART
         && TcgChallenges_GetCardEnergyType(info) == type)
            score += 10;
        if (tier >= TCG_AI_STANDARD)
        {
            score += TcgChallenges_GetAttackDamage(info, 0) / 10
                   + TcgChallenges_GetAttackDamage(info, 1) / 10;
        }
        if (energy >= 4)
            score -= (tier >= TCG_AI_SMART) ? 50 : 25;

        if (tier >= TCG_AI_STANDARD
         && (slot == 0 ? TcgAI_FindAttackSlot(side, NULL) : GetTcgBestAffordableMove(side, slot, NULL)) != 0xFF)
            score += 20;
        if (tier == TCG_AI_PREDICTIVE
         && TcgAiEnergyUnlocksAttack(side, slot, type))
            score += 35;

        if (score > bestScore)
        {
            bestScore = score;
            bestSlot = slot;
        }
    }

    return bestSlot;
}

s8 TcgAI_ChooseRetreatSlot(u8 side)
{
    struct Pokemon *party = TcgAiParty(side);
    enum BattlerId active = TcgAiActiveBattler(side);
    u16 hp = GetMonData(&party[0], MON_DATA_HP);
    u16 maxHp = GetMonData(&party[0], MON_DATA_MAX_HP);
    u8 cost = GetTcgRetreatCost(side);
    s16 activeScore;
    s16 bestScore = -1000;
    s8 bestSlot = -1;

    // Only smart trainers (SMART_TRAINER) plan voluntary mid-battle retreats.
    if (TcgAI_GetTier(side) < TCG_AI_SMART)
        return -1;
    if (!CanSideRetreatThisTurn(side))
        return -1;
    if ((gBattleMons[active].status1
       | GetMonData(&party[0], MON_DATA_STATUS)) & (STATUS1_SLEEP | STATUS1_PARALYSIS))
        return -1;
    if (gTcgBattleState.slotEnergyCount[side][0] < cost)
        return -1;

    activeScore = (TcgAI_FindAttackSlot(side, NULL) != 0xFF) ? 60 : 0;
    activeScore += (maxHp > 0) ? (hp * 100 / maxHp) : 0;

    // Keep a healthy attacker in front unless it cannot attack at all.
    if (TcgAI_FindAttackSlot(side, NULL) != 0xFF
     && maxHp > 0 && hp * 100 / maxHp > 45)
        return -1;

    for (u8 slot = 1; slot < MAX_FIELD_POKEMON; slot++)
    {
        const struct TcgCardInfo *info;
        s16 score = 0;

        if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
         || GetMonData(&party[slot], MON_DATA_HP) == 0)
            continue;

        info = GetTcgCardInfo(GetMonCardId(&party[slot]));
        if (info == NULL)
            continue;

        score += GetMonData(&party[slot], MON_DATA_HP);
        score += TcgChallenges_GetAttackDamage(info, 0)
               + TcgChallenges_GetAttackDamage(info, 1);
        if (GetTcgBestAffordableMove(side, slot, NULL) != 0xFF)
            score += 70;
        if (TcgAiHandHasEvolutionFor(side, info->species))
            score += 30;

        if (score > bestScore)
        {
            bestScore = score;
            bestSlot = slot;
        }
    }

    return (bestScore > activeScore + 20) ? bestSlot : -1;
}

static bool8 TcgAiShouldUsePower(u8 side, u8 slot, u16 powerId)
{
    struct Pokemon *own = TcgAiParty(side);

    if (!TcgPower_CanActivate(side, slot, powerId))
        return FALSE;

    switch (powerId)
    {
    case 18: // Cowardice: only when the Active is low enough to justify it
        {
            u16 hp = GetMonData(&own[0], MON_DATA_HP);
            u16 maxHp = GetMonData(&own[0], MON_DATA_MAX_HP);
            return maxHp > 0 && hp * 100 / maxHp <= 40;
        }
    default:
        return TRUE;
    }
}

bool32 TcgAI_TryPower(u8 side, u8 *outSlot, u16 *outCard)
{
    struct Pokemon *party = TcgAiParty(side);
    enum BattlerId active = TcgAiActiveBattler(side);

    if (TcgAI_GetTier(side) == TCG_AI_BASIC
     && (Random() % 100) < 50)
        return FALSE;
    if (gTcgBattleState.goopGasActive[B_SIDE_PLAYER]
     || gTcgBattleState.goopGasActive[B_SIDE_OPPONENT])
        return FALSE;

    // Muk: Toxic Gas nullifies every other Power while either Active is Muk.
    if (TcgToxicGasActive())
        return FALSE;

    for (u8 slot = 0; slot < MAX_FIELD_POKEMON; slot++)
    {
        const struct TcgCardInfo *info;
        u16 cardId;
        u16 powerId;

        if (GetMonData(&party[slot], MON_DATA_SPECIES) == SPECIES_NONE
         || GetMonData(&party[slot], MON_DATA_HP) == 0)
            continue;
        cardId = GetMonCardId(&party[slot]);
        info = GetTcgCardInfo(cardId);
        if (info == NULL || TcgChallenges_GetCardPowerId(info) == 0)
            continue;
        powerId = TcgChallenges_GetCardPowerId(info);
        if (!TcgPowerIsManuallyActivatable(powerId))
            continue;
        if ((powerId == 52 || powerId == 59) && slot == 0)
            continue; // Helping Hand / Step In are Bench-only
        if (powerId == 18 && slot != 0)
            continue; // Cowardice is Active-only
        if (slot == 0
         && ((gBattleMons[active].status1 & (STATUS1_SLEEP | STATUS1_PARALYSIS))
          || gBattleMons[active].volatiles.confusionTurns > 0))
            continue;
        if (gTcgBattleState.powerUsedThisTurn[side * PARTY_SIZE + slot])
            continue;
        if (!TcgPower_CanActivate(side, slot, powerId))
            continue;
        if (!TcgAiShouldUsePower(side, slot, powerId))
            continue;

        *outSlot = slot;
        *outCard = cardId;
        return TRUE;
    }
    return FALSE;
}
