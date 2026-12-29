#include "global.h"
#include "item.h"
#include "berry.h"
#include "pokeball.h"
#include "string_util.h"
#include "text.h"
#include "event_data.h"
#include "malloc.h"
#include "secret_base.h"
#include "item_menu.h"
#include "party_menu.h"
#include "strings.h"
#include "load_save.h"
#include "item_use.h"
#include "battle_pyramid.h"
#include "battle_pyramid_bag.h"
#include "graphics.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/item_effects.h"
#include "constants/hold_effects.h"
#include "tcg.h"
#include "tcg_challenges.h"

#define DUMMY_PC_BAG_POCKET                 \
{                                           \
    .id = POCKET_DUMMY,                     \
    .capacity = PC_ITEMS_COUNT,             \
    .itemSlots = gSaveBlock1Ptr->pcItems,   \
}

static bool32 CheckPyramidBagHasItem(enum Item itemId, u16 count);
static bool32 CheckPyramidBagHasSpace(enum Item itemId, u16 count);
static const u8 *GetItemPluralName(enum Item);
static bool32 DoesItemHavePluralName(enum Item);
static void NONNULL BagPocket_CompactItems(struct BagPocket *pocket);

EWRAM_DATA struct BagPocket gBagPockets[POCKETS_COUNT] = {0};

#include "data/pokemon/item_effects.h"
#include "data/items.h"
#include "data/vanilla_items.h"

#define UNPACK_TM_ITEM_ID(_tm) [CAT(ENUM_TM_HM_, _tm) + 1] = { CAT(ITEM_TM_, _tm), CAT(MOVE_, _tm) },
#define UNPACK_HM_ITEM_ID(_hm) [CAT(ENUM_TM_HM_, _hm) + 1] = { CAT(ITEM_HM_, _hm), CAT(MOVE_, _hm) },

const struct TmHmIndexKey gTMHMItemMoveIds[NUM_ALL_MACHINES + 1] =
{
    [0] = { ITEM_NONE, MOVE_NONE }, // Failsafe
    FOREACH_TM(UNPACK_TM_ITEM_ID)
    FOREACH_HM(UNPACK_HM_ITEM_ID)
    /*
     * Expands to the following:
     *
     * [1] = { ITEM_TM_FOCUS_PUNCH, MOVE_FOCUS_PUNCH },
     * [2] = { ITEM_TM_DRAGON_CLAW, MOVE_DRAGON_CLAW },
     * [3] = { ITEM_TM_WATER_PULSE, MOVE_WATER_PULSE },
     * etc etc
    */
};

#undef UNPACK_TM_ITEM_ID
#undef UNPACK_HM_ITEM_ID

static bool8 IsTcgBagPocket(enum Pocket pocketId)
{
    return IsBinderBagPocket(pocketId);
}

// These vanilla pockets are preserved as real items in TCG mode (Key Items,
// Poké Balls and TMs/HMs); they must never be routed through card ownership.
static bool8 TcgPocketStoresRealItems(enum Pocket pocket)
{
    return pocket == POCKET_KEY_ITEMS
        || pocket == POCKET_POKE_BALLS
        || pocket == POCKET_TM_HM;
}

// Returns the TCG card that a legacy item is converted into when added to the
// Bag in TCG mode. Real-item pockets and unmapped items return 0 so callers can
// keep their vanilla name/pocket/description behavior.
u16 Tcg_GetCardIdForItemDisplay(enum Item itemId)
{
    if (!Tcg_IsModeEnabled() || itemId == ITEM_NONE || (u32)itemId >= ITEMS_COUNT)
        return 0;
    if (TcgPocketStoresRealItems(GetItemPocket(itemId)))
        return 0;
    return GetCardIdFromItemId(itemId);
}

static enum Pocket TcgEnergyTypeToBinderPocket(u8 energyType)
{
    switch (energyType)
    {
    case ENERGY_GRASS:
        return POCKET_BINDER_GRASS;
    case ENERGY_FIRE:
        return POCKET_BINDER_FIRE;
    case ENERGY_WATER:
        return POCKET_BINDER_WATER;
    case ENERGY_LIGHTNING:
        return POCKET_BINDER_LIGHTNING;
    case ENERGY_FIGHTING:
        return POCKET_BINDER_FIGHTING;
    case ENERGY_PSYCHIC:
        return POCKET_BINDER_PSYCHIC;
    case ENERGY_COLORLESS:
    default:
        // Metal/Darkness and unknown energies fall back to Colorless.
        return POCKET_BINDER_COLORLESS;
    }
}

static bool8 TcgCardMatchesBagPocket(u16 cardId, enum Pocket pocketId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

    if (info == NULL)
        return FALSE;
    if (pocketId == POCKET_BINDER_TRAINER)
        return info->cardType == CARD_TYPE_TRAINER_ITEM
            || info->cardType == CARD_TYPE_TRAINER_SUPPORTER;
    if (pocketId >= POCKET_BINDER_GRASS && pocketId <= POCKET_BINDER_COLORLESS)
        return (info->cardType == CARD_TYPE_POKEMON_BASIC
             || info->cardType == CARD_TYPE_POKEMON_STAGE1
             || info->cardType == CARD_TYPE_POKEMON_STAGE2)
            && TcgEnergyTypeToBinderPocket(TcgChallenges_GetCardEnergyType(info)) == pocketId;
    return FALSE;
}

enum Pocket GetTcgCardBagPocket(u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

    if (info == NULL)
        return POCKETS_COUNT;
    if (info->cardType == CARD_TYPE_TRAINER_ITEM
     || info->cardType == CARD_TYPE_TRAINER_SUPPORTER)
        return POCKET_BINDER_TRAINER;
    if (info->cardType == CARD_TYPE_POKEMON_BASIC
     || info->cardType == CARD_TYPE_POKEMON_STAGE1
     || info->cardType == CARD_TYPE_POKEMON_STAGE2)
        return TcgEnergyTypeToBinderPocket(TcgChallenges_GetCardEnergyType(info));
    return POCKET_BINDER_COLORLESS;
}

#define TCG_BINDER_ORDER_BITS 10
#define TCG_BINDER_ORDER_BYTES ((NUM_TCG_CARDS * TCG_BINDER_ORDER_BITS + 7) / 8)
#define TCG_BINDER_ORDER_MAGIC 0x54424F31

static EWRAM_DATA u8 sTcgBinderOrder[TCG_BINDER_ORDER_BYTES];
static EWRAM_DATA u32 sTcgBinderOrderMagic;

static u16 TcgBinderOrder_Get(u32 index)
{
    u32 bitPos = index * TCG_BINDER_ORDER_BITS;
    u32 bytePos = bitPos >> 3;
    u32 shift = bitPos & 7;
    u16 word = sTcgBinderOrder[bytePos] | (sTcgBinderOrder[bytePos + 1] << 8);

    return (word >> shift) & 0x3FF;
}

static void TcgBinderOrder_Set(u32 index, u16 cardId)
{
    u32 bitPos = index * TCG_BINDER_ORDER_BITS;
    u32 bytePos = bitPos >> 3;
    u32 shift = bitPos & 7;
    u16 word = sTcgBinderOrder[bytePos] | (sTcgBinderOrder[bytePos + 1] << 8);

    word = (word & ~(u16)(0x3FF << shift)) | (u16)((cardId & 0x3FF) << shift);
    sTcgBinderOrder[bytePos] = word & 0xFF;
    sTcgBinderOrder[bytePos + 1] = word >> 8;
}

static void TcgBinderOrder_Init(void)
{
    u32 i;

    if (sTcgBinderOrderMagic == TCG_BINDER_ORDER_MAGIC)
        return;
    for (i = 0; i < gTcgCardCount && i < NUM_TCG_CARDS; i++)
        TcgBinderOrder_Set(i, i + 1);
    sTcgBinderOrderMagic = TCG_BINDER_ORDER_MAGIC;
}

static u16 TcgBinderOrder_TotalCards(void)
{
    return (gTcgCardCount < NUM_TCG_CARDS) ? gTcgCardCount : NUM_TCG_CARDS;
}

static struct ItemSlot BagPocket_GetTcgSlotData(enum Pocket pocketId, u32 pocketPos)
{
    struct TcgSaveData *save = TcgSave_Get();
    u32 seen = 0;
    u32 i;
    u16 limit;

    if (!Tcg_IsModeEnabled() || save == NULL || save->magic != TCG_SAVE_MAGIC)
        return (struct ItemSlot){ ITEM_NONE, 0 };

    TcgBinderOrder_Init();
    limit = TcgBinderOrder_TotalCards();
    for (i = 0; i < limit; i++)
    {
        u16 cardId = TcgBinderOrder_Get(i);

        if (cardId == 0 || cardId > gTcgCardCount || !TcgCardMatchesBagPocket(cardId, pocketId))
            continue;
        u16 count = TcgSave_GetCardCount(cardId);
        if (count == 0)
            continue;
        if (seen == pocketPos)
            return (struct ItemSlot){ .itemId = (enum Item)cardId, .quantity = count };
        seen++;
    }
    return (struct ItemSlot){ ITEM_NONE, 0 };
}

static const u8 sTcgBinderEmptyName[] = _("");

static const u8 *TcgBinder_GetCardName(u16 cardId)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    const u8 *name = (info != NULL) ? TcgCard_GetName(info) : NULL;

    return (name != NULL) ? name : sTcgBinderEmptyName;
}

static u16 TcgBinder_GetCodePrefix(u8 setCode)
{
    switch (setCode)
    {
    case 'A': return (u16)(('A' << 8) | 'M'); // Ambition
    case 'B': return (u16)(('B' << 8) | 'E'); // Beginning
    case 'F': return (u16)(('F' << 8) | 'O'); // Fossil
    case 'L': return (u16)(('L' << 8) | 'E'); // Legendary
    case 'P': return (u16)(('P' << 8) | 'S'); // Psychic
    case 'R': return (u16)(('R' << 8) | 'O'); // Rocket
    case 'S': return (u16)(('S' << 8) | 'K'); // Sky Flying
    case 'M': return (u16)(('M' << 8) | 'P'); // Promo
    case 'X': return (u16)(('X' << 8) | 'S');
    case 'Y': return (u16)(('Y' << 8) | 'S');
    case 'Z': return (u16)(('Z' << 8) | 'S');
    default:  return 0;
    }
}

static s32 TcgBinder_CompareByIndex(u16 a, u16 b)
{
    const struct TcgCardInfo *infoA = GetTcgCardInfo(a);
    const struct TcgCardInfo *infoB = GetTcgCardInfo(b);
    u16 prefixA = (infoA != NULL) ? TcgBinder_GetCodePrefix(infoA->setCode) : 0;
    u16 prefixB = (infoB != NULL) ? TcgBinder_GetCodePrefix(infoB->setCode) : 0;
    u8 numberA = (infoA != NULL) ? infoA->setNumber : 0;
    u8 numberB = (infoB != NULL) ? infoB->setNumber : 0;

    if (prefixA < prefixB)
        return -1;
    if (prefixA > prefixB)
        return 1;
    if (numberA < numberB)
        return -1;
    if (numberA > numberB)
        return 1;
    if (a < b)
        return -1;
    if (a > b)
        return 1;
    return 0;
}

static s32 TcgBinder_CompareByName(u16 a, u16 b)
{
    s32 cmp = StringCompare(TcgBinder_GetCardName(a), TcgBinder_GetCardName(b));

    if (cmp != 0)
        return cmp;
    return TcgBinder_CompareByIndex(a, b);
}

static s32 TcgBinder_CompareByAmount(u16 a, u16 b)
{
    u16 countA = TcgSave_GetCardCount(a);
    u16 countB = TcgSave_GetCardCount(b);

    if (countA > countB)
        return -1;
    if (countA < countB)
        return 1;
    return TcgBinder_CompareByName(a, b);
}

static s32 TcgBinder_CompareCards(u16 a, u16 b, enum BagSortOptions type)
{
    switch (type)
    {
    case SORT_BY_AMOUNT:
        return TcgBinder_CompareByAmount(a, b);
    case SORT_BY_INDEX:
        return TcgBinder_CompareByIndex(a, b);
    case SORT_ALPHABETICALLY:
    default:
        return TcgBinder_CompareByName(a, b);
    }
}

void SortTcgBinderPocket(enum Pocket pocketId, enum BagSortOptions type)
{
    u16 cards[BAG_TCG_POCKET_CAPACITY];
    u32 count = 0;
    u32 i;
    u32 limit;

    if (!IsBinderBagPocket(pocketId))
        return;
    TcgBinderOrder_Init();
    limit = TcgBinderOrder_TotalCards();
    for (i = 0; i < limit; i++)
    {
        u16 cardId = TcgBinderOrder_Get(i);

        if (!TcgCardMatchesBagPocket(cardId, pocketId))
            continue;
        if (count >= ARRAY_COUNT(cards))
            return;
        cards[count++] = cardId;
    }

    for (i = 1; i < count; i++)
    {
        u16 key = cards[i];
        u32 j = i;

        while (j > 0 && TcgBinder_CompareCards(cards[j - 1], key, type) > 0)
        {
            cards[j] = cards[j - 1];
            j--;
        }
        cards[j] = key;
    }

    count = 0;
    for (i = 0; i < limit; i++)
    {
        u16 cardId = TcgBinderOrder_Get(i);

        if (TcgCardMatchesBagPocket(cardId, pocketId))
            TcgBinderOrder_Set(i, cards[count++]);
    }
}

static bool8 TcgBinder_OwnedListContains(const u16 *owned, u32 count, u16 cardId)
{
    u32 i;

    for (i = 0; i < count; i++)
    {
        if (owned[i] == cardId)
            return TRUE;
    }
    return FALSE;
}

void MoveTcgBinderCardInPocket(enum Pocket pocketId, u32 from, u32 to)
{
    u16 owned[BAG_TCG_POCKET_CAPACITY];
    u32 count = 0;
    u32 i;
    u32 limit;
    u32 ownedPos = 0;
    u16 nextCandidate = 1;

    if (!IsBinderBagPocket(pocketId))
        return;
    TcgBinderOrder_Init();
    limit = TcgBinderOrder_TotalCards();
    for (i = 0; i < limit; i++)
    {
        u16 cardId = TcgBinderOrder_Get(i);

        if (!TcgCardMatchesBagPocket(cardId, pocketId)
         || TcgSave_GetCardCount(cardId) == 0)
            continue;
        if (count >= ARRAY_COUNT(owned))
            return;
        owned[count++] = cardId;
    }
    if (from >= count)
        return;
    if (to > count)
        to = count;

    if (from != to)
    {
        s8 shift = (to > from) ? 1 : -1;
        u16 moved = owned[from];

        if (to > from)
            to--;
        for (i = from; i != to; i += shift)
            owned[i] = owned[i + shift];
        owned[to] = moved;
    }

    // Keep owned cards together at the front of the pocket order; hidden
    // unowned cards fill the remaining positions.
    for (i = 0; i < limit; i++)
    {
        u16 cardId = TcgBinderOrder_Get(i);

        if (!TcgCardMatchesBagPocket(cardId, pocketId))
            continue;
        if (ownedPos < count)
        {
            TcgBinderOrder_Set(i, owned[ownedPos++]);
        }
        else
        {
            while (nextCandidate <= limit)
            {
                u16 candidate = nextCandidate++;

                if (TcgCardMatchesBagPocket(candidate, pocketId)
                 && !TcgBinder_OwnedListContains(owned, count, candidate))
                    break;
            }
            TcgBinderOrder_Set(i, nextCandidate - 1);
        }
    }
}

static void BagPocket_SetTcgSlotData(enum Pocket pocketId, u32 pocketPos, struct ItemSlot newSlot)
{
    struct ItemSlot oldSlot = BagPocket_GetTcgSlotData(pocketId, pocketPos);
    struct TcgSaveData *save = TcgSave_Get();

    if (save == NULL || save->magic != TCG_SAVE_MAGIC)
        return;
    if (newSlot.itemId == ITEM_NONE || newSlot.quantity == 0)
    {
        newSlot.itemId = ITEM_NONE;
        newSlot.quantity = 0;
    }

    if (oldSlot.itemId != ITEM_NONE
     && (newSlot.itemId == ITEM_NONE || newSlot.itemId == oldSlot.itemId))
    {
        TcgSave_SetCardCount((u16)oldSlot.itemId, (newSlot.itemId == ITEM_NONE) ? 0 : newSlot.quantity);
        return;
    }

    if (oldSlot.itemId != ITEM_NONE)
        TcgSave_SetCardCount((u16)oldSlot.itemId, 0);

    if (newSlot.itemId != ITEM_NONE
     && TcgCardMatchesBagPocket((u16)newSlot.itemId, pocketId))
    {
        TcgSave_SetCardCount((u16)newSlot.itemId, newSlot.quantity);
        TcgPokedex_MarkOwnedCard((u16)newSlot.itemId);
    }
}

static inline struct ItemSlot NONNULL BagPocket_GetSlotDataGeneric(struct BagPocket *pocket, u32 pocketPos)
{
    return (struct ItemSlot) {
        .itemId = pocket->itemSlots[pocketPos].itemId,
        .quantity = pocket->itemSlots[pocketPos].quantity ^ gSaveBlock2Ptr->encryptionKey,
    };
}

static inline struct ItemSlot NONNULL BagPocket_GetSlotDataPC(struct BagPocket *pocket, u32 pocketPos)
{
    return (struct ItemSlot) {
        .itemId = pocket->itemSlots[pocketPos].itemId,
        .quantity = pocket->itemSlots[pocketPos].quantity,
    };
}

static inline void NONNULL BagPocket_SetSlotDataGeneric(struct BagPocket *pocket, u32 pocketPos, struct ItemSlot newSlot)
{
    pocket->itemSlots[pocketPos].itemId = newSlot.itemId;
    pocket->itemSlots[pocketPos].quantity = newSlot.quantity ^ gSaveBlock2Ptr->encryptionKey;
}

static inline void NONNULL BagPocket_SetSlotDataPC(struct BagPocket *pocket, u32 pocketPos, struct ItemSlot newSlot)
{
    pocket->itemSlots[pocketPos].itemId = newSlot.itemId;
    pocket->itemSlots[pocketPos].quantity = newSlot.quantity;
}

struct ItemSlot NONNULL BagPocket_GetSlotData(struct BagPocket *pocket, u32 pocketPos)
{
    switch (pocket->id)
    {
    case POCKET_BINDER_GRASS:
    case POCKET_BINDER_FIRE:
    case POCKET_BINDER_WATER:
    case POCKET_BINDER_LIGHTNING:
    case POCKET_BINDER_FIGHTING:
    case POCKET_BINDER_PSYCHIC:
    case POCKET_BINDER_COLORLESS:
    case POCKET_BINDER_TRAINER:
        return (pocketPos < pocket->capacity)
            ? BagPocket_GetTcgSlotData(pocket->id, pocketPos)
            : (struct ItemSlot){ ITEM_NONE, 0 };
    case POCKET_ITEMS:
    case POCKET_KEY_ITEMS:
    case POCKET_POKE_BALLS:
    case POCKET_TM_HM:
    case POCKET_BERRIES:
    case POCKET_MEDICINE:
#if I_COMBINE_BAG_POCKETS == FALSE
    case POCKET_BATTLE_ITEMS:
    case POCKET_TREASURES:
#endif
        return BagPocket_GetSlotDataGeneric(pocket, pocketPos);
    case POCKET_DUMMY:
        return BagPocket_GetSlotDataPC(pocket, pocketPos);
    }

    return (struct ItemSlot) {0}; // Because compiler complains
}

void NONNULL BagPocket_SetSlotData(struct BagPocket *pocket, u32 pocketPos, struct ItemSlot newSlot)
{
    if (newSlot.itemId == ITEM_NONE || newSlot.quantity == 0) // Sets to zero if quantity or itemId is zero
    {
        newSlot.itemId = ITEM_NONE;
        newSlot.quantity = 0;
    }

    switch (pocket->id)
    {
    case POCKET_BINDER_GRASS:
    case POCKET_BINDER_FIRE:
    case POCKET_BINDER_WATER:
    case POCKET_BINDER_LIGHTNING:
    case POCKET_BINDER_FIGHTING:
    case POCKET_BINDER_PSYCHIC:
    case POCKET_BINDER_COLORLESS:
    case POCKET_BINDER_TRAINER:
        if (pocketPos < pocket->capacity)
            BagPocket_SetTcgSlotData(pocket->id, pocketPos, newSlot);
        break;
    case POCKET_ITEMS:
    case POCKET_KEY_ITEMS:
    case POCKET_POKE_BALLS:
    case POCKET_TM_HM:
    case POCKET_BERRIES:
    case POCKET_MEDICINE:
#if I_COMBINE_BAG_POCKETS == FALSE
    case POCKET_BATTLE_ITEMS:
    case POCKET_TREASURES:
#endif
        BagPocket_SetSlotDataGeneric(pocket, pocketPos, newSlot);
        break;
    case POCKET_DUMMY:
        BagPocket_SetSlotDataPC(pocket, pocketPos, newSlot);
        break;
    }
}

void ApplyNewEncryptionKeyToBagItems(u32 newKey)
{
    enum Pocket pocketId;
    enum Item item;
    for (pocketId = 0; pocketId < POCKETS_COUNT; pocketId++)
    {
        if (IsTcgBagPocket(pocketId) || gBagPockets[pocketId].itemSlots == NULL)
            continue;
        for (item = 0; item < gBagPockets[pocketId].capacity; item++)
            ApplyNewEncryptionKeyToHword(&(gBagPockets[pocketId].itemSlots[item].quantity), newKey);
    }
}

void SetBagItemsPointers(void)
{
    // Binder pockets are virtual views over TcgSaveData.cardCounts; their
    // itemSlots stay NULL and BagPocket_*Data route through the TCG helpers.
    gBagPockets[POCKET_BINDER_GRASS].itemSlots = NULL;
    gBagPockets[POCKET_BINDER_GRASS].capacity = BAG_TCG_POCKET_CAPACITY;
    gBagPockets[POCKET_BINDER_GRASS].id = POCKET_BINDER_GRASS;

    gBagPockets[POCKET_BINDER_FIRE].itemSlots = NULL;
    gBagPockets[POCKET_BINDER_FIRE].capacity = BAG_TCG_POCKET_CAPACITY;
    gBagPockets[POCKET_BINDER_FIRE].id = POCKET_BINDER_FIRE;

    gBagPockets[POCKET_BINDER_WATER].itemSlots = NULL;
    gBagPockets[POCKET_BINDER_WATER].capacity = BAG_TCG_POCKET_CAPACITY;
    gBagPockets[POCKET_BINDER_WATER].id = POCKET_BINDER_WATER;

    gBagPockets[POCKET_BINDER_LIGHTNING].itemSlots = NULL;
    gBagPockets[POCKET_BINDER_LIGHTNING].capacity = BAG_TCG_POCKET_CAPACITY;
    gBagPockets[POCKET_BINDER_LIGHTNING].id = POCKET_BINDER_LIGHTNING;

    gBagPockets[POCKET_BINDER_FIGHTING].itemSlots = NULL;
    gBagPockets[POCKET_BINDER_FIGHTING].capacity = BAG_TCG_POCKET_CAPACITY;
    gBagPockets[POCKET_BINDER_FIGHTING].id = POCKET_BINDER_FIGHTING;

    gBagPockets[POCKET_BINDER_PSYCHIC].itemSlots = NULL;
    gBagPockets[POCKET_BINDER_PSYCHIC].capacity = BAG_TCG_POCKET_CAPACITY;
    gBagPockets[POCKET_BINDER_PSYCHIC].id = POCKET_BINDER_PSYCHIC;

    gBagPockets[POCKET_BINDER_COLORLESS].itemSlots = NULL;
    gBagPockets[POCKET_BINDER_COLORLESS].capacity = BAG_TCG_POCKET_CAPACITY;
    gBagPockets[POCKET_BINDER_COLORLESS].id = POCKET_BINDER_COLORLESS;

    gBagPockets[POCKET_BINDER_TRAINER].itemSlots = NULL;
    gBagPockets[POCKET_BINDER_TRAINER].capacity = BAG_TCG_POCKET_CAPACITY;
    gBagPockets[POCKET_BINDER_TRAINER].id = POCKET_BINDER_TRAINER;

    gBagPockets[POCKET_ITEMS].itemSlots = gSaveBlock1Ptr->bag.items;
    gBagPockets[POCKET_ITEMS].capacity = BAG_ITEMS_COUNT;
    gBagPockets[POCKET_ITEMS].id = POCKET_ITEMS;

    gBagPockets[POCKET_KEY_ITEMS].itemSlots = gSaveBlock1Ptr->bag.keyItems;
    gBagPockets[POCKET_KEY_ITEMS].capacity = BAG_KEYITEMS_COUNT;
    gBagPockets[POCKET_KEY_ITEMS].id = POCKET_KEY_ITEMS;

    gBagPockets[POCKET_POKE_BALLS].itemSlots = gSaveBlock1Ptr->bag.pokeBalls;
    gBagPockets[POCKET_POKE_BALLS].capacity = BAG_POKEBALLS_COUNT;
    gBagPockets[POCKET_POKE_BALLS].id = POCKET_POKE_BALLS;

    gBagPockets[POCKET_TM_HM].itemSlots = gSaveBlock1Ptr->bag.TMsHMs;
    gBagPockets[POCKET_TM_HM].capacity = BAG_TMHM_COUNT;
    gBagPockets[POCKET_TM_HM].id = POCKET_TM_HM;

    gBagPockets[POCKET_BERRIES].itemSlots = gSaveBlock1Ptr->bag.berries;
    gBagPockets[POCKET_BERRIES].capacity = BAG_BERRIES_COUNT;
    gBagPockets[POCKET_BERRIES].id = POCKET_BERRIES;

    gBagPockets[POCKET_MEDICINE].itemSlots = gSaveBlock1Ptr->bag.medicine;
    gBagPockets[POCKET_MEDICINE].capacity = BAG_MEDICINE_COUNT;
    gBagPockets[POCKET_MEDICINE].id = POCKET_MEDICINE;

#if I_COMBINE_BAG_POCKETS == FALSE
    gBagPockets[POCKET_TREASURES].itemSlots = gSaveBlock1Ptr->bag.treasures;
    gBagPockets[POCKET_TREASURES].capacity = BAG_TREASURES_COUNT;
    gBagPockets[POCKET_TREASURES].id = POCKET_TREASURES;

    gBagPockets[POCKET_BATTLE_ITEMS].itemSlots = gSaveBlock1Ptr->bag.battleItems;
    gBagPockets[POCKET_BATTLE_ITEMS].capacity = BAG_BATTLE_ITEMS_COUNT;
    gBagPockets[POCKET_BATTLE_ITEMS].id = POCKET_BATTLE_ITEMS;
#endif
}

u8 *CopyItemName(enum Item itemId, u8 *dst)
{
    return StringCopy(dst, GetItemName(itemId));
}

const u8 sText_s[] =_("s");

u8 *CopyItemNameHandlePlural(enum Item itemId, u8 *dst, u32 quantity)
{
    if (quantity == 1)
    {
        return StringCopy(dst, GetItemName(itemId));
    }
    else if (DoesItemHavePluralName(itemId))
    {
        return StringCopy(dst, GetItemPluralName(itemId));
    }
    else
    {
        u8 *end = StringCopy(dst, GetItemName(itemId));
        return StringCopy(end, sText_s);
    }
}

// Script-visible name for an item after any TCG conversion. Converted legacy
// items show the full card identity ("BE53 POTION", "BE?? PLUSPOWER", ...)
// instead of the pre-conversion item name, while real items keep vanilla names.
u8 *Tcg_CopyItemDisplayName(enum Item itemId, u8 *dst, u16 quantity)
{
    u16 cardId = Tcg_GetCardIdForItemDisplay(itemId);

    if (cardId != 0)
    {
        u8 *end = TcgFormatCardCodeName(cardId, dst);

        if (quantity != 1)
            end = StringCopy(end, sText_s);
        return end;
    }
    if (quantity == 1)
        return CopyItemName(itemId, dst);
    return CopyItemNameHandlePlural(itemId, dst, quantity);
}

bool32 IsBagPocketNonEmpty(enum Pocket pocketId)
{
    u8 i;

    for (i = 0; i < gBagPockets[pocketId].capacity; i++)
    {
        if (GetBagItemId(pocketId, i) != ITEM_NONE)
            return TRUE;
    }
    return FALSE;
}

static bool32 NONNULL BagPocket_CheckHasItem(struct BagPocket *pocket, enum Item itemId, u16 count)
{
    struct ItemSlot tempItem;

    // Check for item slots that contain the item
    for (u32 i = 0; i < pocket->capacity && count > 0; i++)
    {
        tempItem = BagPocket_GetSlotData(pocket, i);
        if (tempItem.itemId == itemId)
            count -= min(count, tempItem.quantity);
    }

    return count == 0;
}

bool32 CheckBagHasItem(enum Item itemId, u16 count)
{
    if (GetItemPocket(itemId) >= POCKETS_COUNT)
        return FALSE;
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || FlagGet(FLAG_STORING_ITEMS_IN_PYRAMID_BAG) == TRUE)
        return CheckPyramidBagHasItem(itemId, count);

    if (Tcg_IsModeEnabled() && !TcgPocketStoresRealItems(GetItemPocket(itemId)))
    {
        u16 cardId = GetCardIdFromItemId(itemId);
        if (cardId != 0)
            return TcgSave_GetCardCount(cardId) >= count;
    }

    return BagPocket_CheckHasItem(&gBagPockets[GetItemPocket(itemId)], itemId, count);
}

bool32 HasAtLeastOneBerry(void)
{
    gSpecialVar_Result = FALSE;

    for (u32 i = FIRST_BERRY_INDEX; i <= LAST_BERRY_INDEX && gSpecialVar_Result == FALSE; i++)
        gSpecialVar_Result = CheckBagHasItem(i, 1);

    return gSpecialVar_Result;
}

bool32 HasAtLeastOnePokeBall(void)
{
    for (enum PokeBall ballId = BALL_STRANGE; ballId < POKEBALL_COUNT; ballId++)
    {
        if (CheckBagHasItem(gPokeBalls[ballId].itemId, 1) == TRUE)
            return TRUE;
    }
    return FALSE;
}

bool32 CheckBagHasSpace(enum Item itemId, u16 count)
{
    if (GetItemPocket(itemId) >= POCKETS_COUNT)
        return FALSE;

    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || FlagGet(FLAG_STORING_ITEMS_IN_PYRAMID_BAG) == TRUE)
        return CheckPyramidBagHasSpace(itemId, count);

    return GetFreeSpaceForItemInBag(itemId) >= count;
}

static u32 NONNULL BagPocket_GetFreeSpaceForItem(struct BagPocket *pocket, enum Item itemId)
{
    u32 spaceForItem = 0;
    struct ItemSlot tempItem;

    // Check space in any existing item slots that already contain this item
    for (u32 i = 0; i < pocket->capacity; i++)
    {
        tempItem = BagPocket_GetSlotData(pocket, i);
        if (tempItem.itemId == ITEM_NONE || tempItem.itemId == itemId)
            spaceForItem += (tempItem.itemId ? (MAX_BAG_ITEM_CAPACITY - tempItem.quantity) : MAX_BAG_ITEM_CAPACITY);
    }

    return spaceForItem;
}

u32 GetFreeSpaceForItemInBag(enum Item itemId)
{
    if (GetItemPocket(itemId) >= POCKETS_COUNT)
        return 0;

    if (Tcg_IsModeEnabled())
    {
        u16 cardId = Tcg_GetCardIdForItemDisplay(itemId);

        if (cardId != 0)
            return BagPocket_GetFreeSpaceForItem(&gBagPockets[GetTcgCardBagPocket(cardId)], (enum Item)cardId);
    }
    return BagPocket_GetFreeSpaceForItem(&gBagPockets[GetItemPocket(itemId)], itemId);
}

static inline bool32 NONNULL CheckSlotAndUpdateCount(struct BagPocket *pocket, enum Item itemId, u32 pocketPos, u32 *nextPocketPos, u16 *count, u16 *tempPocketSlotQuantities)
{
    struct ItemSlot tempItem = BagPocket_GetSlotData(pocket, pocketPos);
    if (tempItem.itemId == ITEM_NONE || tempItem.itemId == itemId)
    {
        // The quantity already at the slot - zero if an empty slot
        if (tempItem.itemId == ITEM_NONE)
            tempItem.quantity = 0;

        // Record slot quantity in tempPocketSlotQuantities, adjust count
        tempPocketSlotQuantities[pocketPos] = min(MAX_BAG_ITEM_CAPACITY, *count + tempItem.quantity);
        *count -= min(*count, MAX_BAG_ITEM_CAPACITY - tempItem.quantity);

        // Set the starting index for the next loop to set items (shifted by one)
        if (!*nextPocketPos)
            *nextPocketPos = pocketPos + 1;

        return TRUE;
    }

    return FALSE;
}

static bool32 NONNULL BagPocket_AddItem(struct BagPocket *pocket, enum Item itemId, u16 count)
{
    u32 itemLookupIndex, itemAddIndex = 0;

    // First, check that there is a free slot for this item
    u16 *tempPocketSlotQuantities = AllocZeroed(sizeof(u16) * pocket->capacity);

    switch (pocket->id)
    {
    case POCKET_TM_HM:
    case POCKET_BERRIES:
        for (itemLookupIndex = 0; itemLookupIndex < pocket->capacity && count > 0; itemLookupIndex++)
        {
            // Check if we found a slot to store the item but weren't able to reduce count to 0
            // This means that we have more than one stack's worth, which isn't allowed in these pockets
            if (CheckSlotAndUpdateCount(pocket, itemId, itemLookupIndex, &itemAddIndex, &count, tempPocketSlotQuantities) && count > 0)
            {
                Free(tempPocketSlotQuantities);
                return FALSE;
            }
        }
        break;
    default:
        for (itemLookupIndex = 0; itemLookupIndex < pocket->capacity && count > 0; itemLookupIndex++)
            CheckSlotAndUpdateCount(pocket, itemId, itemLookupIndex, &itemAddIndex, &count, tempPocketSlotQuantities);
    }

    // If the count is still greater than zero, clearly we have not found enough slots for this...
    // Otherwise, we have found slots - update the actual pockets with the updated quantities
    if (count == 0)
    {
        for (--itemAddIndex; itemAddIndex < itemLookupIndex; itemAddIndex++)
        {
            if (tempPocketSlotQuantities[itemAddIndex] > 0)
                BagPocket_SetSlotItemIdAndCount(pocket, itemAddIndex, itemId, tempPocketSlotQuantities[itemAddIndex]);
        }
    }

    Free(tempPocketSlotQuantities);
    return count == 0;
}

bool32 AddBagItem(enum Item itemId, u16 count)
{
    if (GetItemPocket(itemId) >= POCKETS_COUNT)
        return FALSE;

    // check Battle Pyramid Bag
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || FlagGet(FLAG_STORING_ITEMS_IN_PYRAMID_BAG) == TRUE)
        return AddPyramidBagItem(itemId, count);

    if (Tcg_IsModeEnabled())
    {
        enum Pocket itemPocket = GetItemPocket(itemId);
        const struct TcgCardInfo *cardInfo;
        u16 tcgCardId;

        // Keep Key Items, real Poké Balls and TMs/HMs untouched: they are still
        // required for overworld progression and catching.
        if (TcgPocketStoresRealItems(itemPocket))
            return BagPocket_AddItem(&gBagPockets[itemPocket], itemId, count);

        // TCG Pocket auto-conversion of map items to Trainer cards.
        tcgCardId = GetCardIdFromItemId(itemId);
        if (tcgCardId != 0)
        {
            cardInfo = GetTcgCardInfo(tcgCardId);
            if (cardInfo != NULL)
            {
                enum Pocket tcgPocket = GetTcgCardBagPocket(tcgCardId);
                bool32 added = BagPocket_AddItem(&gBagPockets[tcgPocket], (enum Item)tcgCardId, count);
                if (added)
                    TcgPokedex_MarkOwnedCard(tcgCardId);
                return added;
            }
        }
    }

    return BagPocket_AddItem(&gBagPockets[GetItemPocket(itemId)], itemId, count);
}

static bool32 NONNULL BagPocket_RemoveItem(struct BagPocket *pocket, enum Item itemId, u16 count)
{
    u32 itemLookupIndex, itemRemoveIndex = 0, totalQuantity = 0;
    struct ItemSlot tempItem;
    u16 *tempPocketSlotQuantities = AllocZeroed(sizeof(u16) * pocket->capacity);

    for (itemLookupIndex = 0; itemLookupIndex < pocket->capacity && totalQuantity < count; itemLookupIndex++)
    {
        tempItem = BagPocket_GetSlotData(pocket, itemLookupIndex);
        if (tempItem.itemId == itemId)
        {
            // Index for the next loop - where we should start removing items
            if (!itemRemoveIndex)
                itemRemoveIndex = itemLookupIndex + 1;

            // Gather quantities (+ 1 to tempPocketSlotQuantities so that even if setting to 0 we know which indices to target)
            totalQuantity += tempItem.quantity;
            tempPocketSlotQuantities[itemLookupIndex] = (tempItem.quantity <= count ? 0 : tempItem.quantity - count) + 1;
        }
    }

    if (totalQuantity >= count) // We have enough of the item
    {
        if (CurMapIsSecretBase() == TRUE)
        {
            VarSet(VAR_SECRET_BASE_LOW_TV_FLAGS, VarGet(VAR_SECRET_BASE_LOW_TV_FLAGS) | SECRET_BASE_USED_BAG);
            VarSet(VAR_SECRET_BASE_LAST_ITEM_USED, itemId);
        }

        // Update the quantities correctly with the items removed
        for (--itemRemoveIndex; itemRemoveIndex < itemLookupIndex; itemRemoveIndex++)
        {
            if (tempPocketSlotQuantities[itemRemoveIndex] > 0)
                BagPocket_SetSlotItemIdAndCount(pocket, itemRemoveIndex, itemId, tempPocketSlotQuantities[itemRemoveIndex] - 1);
        }
    }

    if (totalQuantity == count)
        BagPocket_CompactItems(pocket);

    Free(tempPocketSlotQuantities);
    return totalQuantity >= count;
}

bool32 RemoveBagItem(enum Item itemId, u16 count)
{
    if (GetItemPocket(itemId) >= POCKETS_COUNT || itemId == ITEM_NONE)
        return FALSE;

    // check Battle Pyramid Bag
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || FlagGet(FLAG_STORING_ITEMS_IN_PYRAMID_BAG) == TRUE)
        return RemovePyramidBagItem(itemId, count);

    if (Tcg_IsModeEnabled() && !TcgPocketStoresRealItems(GetItemPocket(itemId)))
    {
        u16 cardId = GetCardIdFromItemId(itemId);
        if (cardId != 0)
        {
            enum Pocket tcgPocket = GetTcgCardBagPocket(cardId);
            if (tcgPocket < POCKETS_COUNT)
                return BagPocket_RemoveItem(&gBagPockets[tcgPocket], (enum Item)cardId, count);
        }
    }

    return BagPocket_RemoveItem(&gBagPockets[GetItemPocket(itemId)], itemId, count);
}

// Unsafe function: Only use with functions that already check the slot and count are valid
void RemoveBagItemFromSlot(struct BagPocket *pocket, u16 slotId, u16 count)
{
    struct ItemSlot itemSlot = BagPocket_GetSlotData(pocket, slotId);
    BagPocket_SetSlotItemIdAndCount(pocket, slotId, itemSlot.itemId, itemSlot.quantity - count);
}

static u8 NONNULL BagPocket_CountUsedItemSlots(struct BagPocket *pocket)
{
    u8 usedSlots = 0;

    for (u32 i = 0; i < pocket->capacity; i++)
    {
        if (BagPocket_GetSlotData(pocket, i).itemId != ITEM_NONE)
            usedSlots++;
    }
    return usedSlots;
}

u8 CountUsedPCItemSlots(void)
{
    struct BagPocket dummyPocket = DUMMY_PC_BAG_POCKET;
    return BagPocket_CountUsedItemSlots(&dummyPocket);
}

static bool32 NONNULL BagPocket_CheckPocketForItemCount(struct BagPocket *pocket, enum Item itemId, u16 count)
{
    struct ItemSlot tempItem;

    for (u32 i = 0; i < pocket->capacity; i++)
    {
        tempItem = BagPocket_GetSlotData(pocket, i);
        if (tempItem.itemId == itemId && tempItem.quantity >= count)
            return TRUE;
    }
    return FALSE;
}

bool32 CheckPCHasItem(enum Item itemId, u16 count)
{
    struct BagPocket dummyPocket = DUMMY_PC_BAG_POCKET;
    return BagPocket_CheckPocketForItemCount(&dummyPocket, itemId, count);
}

bool32 AddPCItem(enum Item itemId, u16 count)
{
    struct BagPocket dummyPocket = DUMMY_PC_BAG_POCKET;
    return BagPocket_AddItem(&dummyPocket, itemId, count);
}

static void NONNULL BagPocket_CompactItems(struct BagPocket *pocket)
{
    struct ItemSlot tempItem;
    u32 slotCursor = 0;
    for (u32 i = 0; i < pocket->capacity; i++)
    {
        tempItem = BagPocket_GetSlotData(pocket, i);
        if (tempItem.itemId == ITEM_NONE)
        {
            if (!slotCursor)
                slotCursor = i + 1;
        }
        else if (slotCursor > 0)
        {
            BagPocket_SetSlotData(pocket, slotCursor++ - 1, tempItem);
            BagPocket_SetSlotItemIdAndCount(pocket, i, ITEM_NONE, 0);
        }
    }
}

void RemovePCItem(u8 index, u16 count)
{
    struct BagPocket dummyPocket = DUMMY_PC_BAG_POCKET;

    // Get id, quantity at slot
    struct ItemSlot tempItem = BagPocket_GetSlotData(&dummyPocket, index);

    // Remove quantity
    BagPocket_SetSlotItemIdAndCount(&dummyPocket, index, tempItem.itemId, tempItem.quantity - count);

    // Compact if necessary
    if (tempItem.quantity == 0)
        BagPocket_CompactItems(&dummyPocket);
}

void CompactPCItems(void)
{
    struct BagPocket dummyPocket = DUMMY_PC_BAG_POCKET;
    BagPocket_CompactItems(&dummyPocket);
}

void SwapRegisteredBike(void)
{
    switch (gSaveBlock1Ptr->registeredItem)
    {
    case ITEM_MACH_BIKE:
        gSaveBlock1Ptr->registeredItem = ITEM_ACRO_BIKE;
        break;
    case ITEM_ACRO_BIKE:
        gSaveBlock1Ptr->registeredItem = ITEM_MACH_BIKE;
        break;
    }
    switch (gSaveBlock3Ptr->registeredItemHold)
    {
    case ITEM_MACH_BIKE:
        gSaveBlock3Ptr->registeredItemHold = ITEM_ACRO_BIKE;
        break;
    case ITEM_ACRO_BIKE:
        gSaveBlock3Ptr->registeredItemHold = ITEM_MACH_BIKE;
        break;
    }
}

void CompactItemsInBagPocket(enum Pocket pocketId)
{
    if (IsTcgBagPocket(pocketId))
        return; // virtual binder pockets compact automatically
    BagPocket_CompactItems(&gBagPockets[pocketId]);
}

static inline void NONNULL BagPocket_MoveItemSlot(struct BagPocket *pocket, u32 from, u32 to)
{
    if (from != to)
    {
        s8 shift = (to > from) ? 1 : -1;
        if (to > from)
            to--;

        // Record the values at "from"
        struct ItemSlot fromSlot = BagPocket_GetSlotData(pocket, from);

        // Shuffle items between "to" and "from"
        for (u32 i = from; i != to; i += shift)
            BagPocket_SetSlotData(pocket, i, BagPocket_GetSlotData(pocket, i + shift));

        // Move the saved "from" to "to"
        BagPocket_SetSlotData(pocket, to, fromSlot);
    }
}

void MoveItemSlotInPocket(enum Pocket pocketId, u32 from, u32 to)
{
    if (IsTcgBagPocket(pocketId))
    {
        MoveTcgBinderCardInPocket(pocketId, from, to);
        return;
    }
    BagPocket_MoveItemSlot(&gBagPockets[pocketId], from, to);
}

void MoveItemSlotInPC(struct ItemSlot *itemSlots, u32 from, u32 to)
{
    struct BagPocket dummyPocket = DUMMY_PC_BAG_POCKET;
    return BagPocket_MoveItemSlot(&dummyPocket, from, to);
}

void ClearBag(void)
{
    CpuFastFill(0, &gSaveBlock1Ptr->bag, sizeof(struct Bag));
    if (Tcg_IsModeEnabled())
    {
        struct TcgSaveData *save = TcgSave_Get();
        if (save != NULL && save->magic == TCG_SAVE_MAGIC)
            TcgSave_ClearCardCounts();
    }
}

static inline u16 NONNULL BagPocket_CountTotalItemQuantity(struct BagPocket *pocket, enum Item itemId)
{
    u32 ownedCount = 0;
    struct ItemSlot tempItem;

    for (u32 i = 0; i < pocket->capacity; i++)
    {
        tempItem = BagPocket_GetSlotData(pocket, i);
        if (tempItem.itemId == itemId)
            ownedCount += tempItem.quantity;
    }

    return ownedCount;
}

u16 CountTotalItemQuantityInBag(enum Item itemId)
{
    if (Tcg_IsModeEnabled() && !TcgPocketStoresRealItems(GetItemPocket(itemId)))
    {
        u16 cardId = GetCardIdFromItemId(itemId);
        if (cardId != 0)
            return TcgSave_GetCardCount(cardId);
    }
    return BagPocket_CountTotalItemQuantity(&gBagPockets[GetItemPocket(itemId)], itemId);
}

static bool32 CheckPyramidBagHasItem(enum Item itemId, u16 count)
{
    u8 i;
    u16 *items = gSaveBlock2Ptr->frontier.pyramidBag.itemId[gSaveBlock2Ptr->frontier.lvlMode];
#if MAX_PYRAMID_BAG_ITEM_CAPACITY > 255
    u16 *quantities = gSaveBlock2Ptr->frontier.pyramidBag.quantity[gSaveBlock2Ptr->frontier.lvlMode];
#else
    u8 *quantities = gSaveBlock2Ptr->frontier.pyramidBag.quantity[gSaveBlock2Ptr->frontier.lvlMode];
#endif

    for (i = 0; i < PYRAMID_BAG_ITEMS_COUNT; i++)
    {
        if (items[i] == itemId)
        {
            if (quantities[i] >= count)
                return TRUE;

            count -= quantities[i];
            if (count == 0)
                return TRUE;
        }
    }

    return FALSE;
}

static bool32 CheckPyramidBagHasSpace(enum Item itemId, u16 count)
{
    u8 i;
    u16 *items = gSaveBlock2Ptr->frontier.pyramidBag.itemId[gSaveBlock2Ptr->frontier.lvlMode];
#if MAX_PYRAMID_BAG_ITEM_CAPACITY > 255
    u16 *quantities = gSaveBlock2Ptr->frontier.pyramidBag.quantity[gSaveBlock2Ptr->frontier.lvlMode];
#else
    u8 *quantities = gSaveBlock2Ptr->frontier.pyramidBag.quantity[gSaveBlock2Ptr->frontier.lvlMode];
#endif

    for (i = 0; i < PYRAMID_BAG_ITEMS_COUNT; i++)
    {
        if (items[i] == itemId || items[i] == ITEM_NONE)
        {
            if (quantities[i] + count <= MAX_PYRAMID_BAG_ITEM_CAPACITY)
                return TRUE;

            count = (quantities[i] + count) - MAX_PYRAMID_BAG_ITEM_CAPACITY;
            if (count == 0)
                return TRUE;
        }
    }

    return FALSE;
}

bool32 AddPyramidBagItem(enum Item itemId, u16 count)
{
    u16 i;

    u16 *items = gSaveBlock2Ptr->frontier.pyramidBag.itemId[gSaveBlock2Ptr->frontier.lvlMode];
    u16 *newItems = Alloc(PYRAMID_BAG_ITEMS_COUNT * sizeof(*newItems));

#if MAX_PYRAMID_BAG_ITEM_CAPACITY > 255
    u16 *quantities = gSaveBlock2Ptr->frontier.pyramidBag.quantity[gSaveBlock2Ptr->frontier.lvlMode];
    u16 *newQuantities = Alloc(PYRAMID_BAG_ITEMS_COUNT * sizeof(*newQuantities));
#else
    u8 *quantities = gSaveBlock2Ptr->frontier.pyramidBag.quantity[gSaveBlock2Ptr->frontier.lvlMode];
    u8 *newQuantities = Alloc(PYRAMID_BAG_ITEMS_COUNT * sizeof(*newQuantities));
#endif

    memcpy(newItems, items, PYRAMID_BAG_ITEMS_COUNT * sizeof(*newItems));
    memcpy(newQuantities, quantities, PYRAMID_BAG_ITEMS_COUNT * sizeof(*newQuantities));

    for (i = 0; i < PYRAMID_BAG_ITEMS_COUNT; i++)
    {
        if (newItems[i] == itemId && newQuantities[i] < MAX_PYRAMID_BAG_ITEM_CAPACITY)
        {
            newQuantities[i] += count;
            if (newQuantities[i] > MAX_PYRAMID_BAG_ITEM_CAPACITY)
            {
                count = newQuantities[i] - MAX_PYRAMID_BAG_ITEM_CAPACITY;
                newQuantities[i] = MAX_PYRAMID_BAG_ITEM_CAPACITY;
            }
            else
            {
                count = 0;
            }

            if (count == 0)
                break;
        }
    }

    if (count > 0)
    {
        for (i = 0; i < PYRAMID_BAG_ITEMS_COUNT; i++)
        {
            if (newItems[i] == ITEM_NONE)
            {
                newItems[i] = itemId;
                newQuantities[i] = count;
                if (newQuantities[i] > MAX_PYRAMID_BAG_ITEM_CAPACITY)
                {
                    count = newQuantities[i] - MAX_PYRAMID_BAG_ITEM_CAPACITY;
                    newQuantities[i] = MAX_PYRAMID_BAG_ITEM_CAPACITY;
                }
                else
                {
                    count = 0;
                }

                if (count == 0)
                    break;
            }
        }
    }

    if (count == 0)
    {
        memcpy(items, newItems, PYRAMID_BAG_ITEMS_COUNT * sizeof(*items));
        memcpy(quantities, newQuantities, PYRAMID_BAG_ITEMS_COUNT * sizeof(*quantities));
        Free(newItems);
        Free(newQuantities);
        return TRUE;
    }
    else
    {
        Free(newItems);
        Free(newQuantities);
        return FALSE;
    }
}

bool32 RemovePyramidBagItem(enum Item itemId, u16 count)
{
    u16 i;

    u16 *items = gSaveBlock2Ptr->frontier.pyramidBag.itemId[gSaveBlock2Ptr->frontier.lvlMode];
#if MAX_PYRAMID_BAG_ITEM_CAPACITY > 255
    u16 *quantities = gSaveBlock2Ptr->frontier.pyramidBag.quantity[gSaveBlock2Ptr->frontier.lvlMode];
#else
    u8 *quantities = gSaveBlock2Ptr->frontier.pyramidBag.quantity[gSaveBlock2Ptr->frontier.lvlMode];
#endif

    i = gPyramidBagMenuState.cursorPosition + gPyramidBagMenuState.scrollPosition;
    if (items[i] == itemId && quantities[i] >= count)
    {
        quantities[i] -= count;
        if (quantities[i] == 0)
            items[i] = ITEM_NONE;
        return TRUE;
    }
    else
    {
        u16 *newItems = Alloc(PYRAMID_BAG_ITEMS_COUNT * sizeof(*newItems));
    #if MAX_PYRAMID_BAG_ITEM_CAPACITY > 255
        u16 *newQuantities = Alloc(PYRAMID_BAG_ITEMS_COUNT * sizeof(*newQuantities));
    #else
        u8 *newQuantities = Alloc(PYRAMID_BAG_ITEMS_COUNT * sizeof(*newQuantities));
    #endif

        memcpy(newItems, items, PYRAMID_BAG_ITEMS_COUNT * sizeof(*newItems));
        memcpy(newQuantities, quantities, PYRAMID_BAG_ITEMS_COUNT * sizeof(*newQuantities));

        for (i = 0; i < PYRAMID_BAG_ITEMS_COUNT; i++)
        {
            if (newItems[i] == itemId)
            {
                if (newQuantities[i] >= count)
                {
                    newQuantities[i] -= count;
                    count = 0;
                    if (newQuantities[i] == 0)
                        newItems[i] = ITEM_NONE;
                }
                else
                {
                    count -= newQuantities[i];
                    newQuantities[i] = 0;
                    newItems[i] = ITEM_NONE;
                }

                if (count == 0)
                    break;
            }
        }

        if (count == 0)
        {
            memcpy(items, newItems, PYRAMID_BAG_ITEMS_COUNT * sizeof(*items));
            memcpy(quantities, newQuantities, PYRAMID_BAG_ITEMS_COUNT * sizeof(*quantities));
            Free(newItems);
            Free(newQuantities);
            return TRUE;
        }
        else
        {
            Free(newItems);
            Free(newQuantities);
            return FALSE;
        }
    }
}

static u16 SanitizeItemId(enum Item itemId)
{
    assertf(itemId < ITEMS_COUNT, "invalid item: %d", itemId)
    {
        return ITEM_NONE;
    }

    return itemId;
}

// Non-TCG bags and item menus must keep the original item metadata that the
// TCG card/items merge reused for card names, descriptions and pockets.
const struct ItemInfo *GetItemInfo(enum Item itemId)
{
    itemId = SanitizeItemId(itemId);
    if (!Tcg_IsModeEnabled() && gVanillaItemsInfo[itemId].name != NULL)
        return &gVanillaItemsInfo[itemId];
    return &gItemsInfo[itemId];
}

const u8 *GetItemName(enum Item itemId)
{
    const u8 *name = GetItemInfo(itemId)->name;

    return name == NULL ? gQuestionMarksItemName : name;
}

u32 GetItemPrice(enum Item itemId)
{
    static const u8 sExpensiveMultipliers[] = { 1, 5, 10, 50 };
    u8 setting = gSaveBlock3Ptr->challengeSettings.tx_Challenges_Expensive;
    u8 multiplier = sExpensiveMultipliers[setting < ARRAY_COUNT(sExpensiveMultipliers) ? setting : 0];
    return GetItemInfo(itemId)->price * multiplier;
}

static bool32 DoesItemHavePluralName(enum Item itemId)
{
    return GetItemInfo(itemId)->pluralName != NULL;
}

static const u8 *GetItemPluralName(enum Item itemId)
{
    return GetItemInfo(itemId)->pluralName;
}

const u8 *GetItemEffect(enum Item itemId)
{
    if (itemId == ITEM_ENIGMA_BERRY_E_READER)
    #if FREE_ENIGMA_BERRY == FALSE
        return gSaveBlock1Ptr->enigmaBerry.itemEffect;
    #else
        return 0;
    #endif //FREE_ENIGMA_BERRY
    else
        return GetItemInfo(itemId)->effect;
}

enum HoldEffect GetItemHoldEffect(enum Item itemId)
{
    return GetItemInfo(itemId)->holdEffect;
}

u32 GetItemHoldEffectParam(enum Item itemId)
{
    return GetItemInfo(itemId)->holdEffectParam;
}

const u8 *GetItemDescription(enum Item itemId)
{
    return GetItemInfo(itemId)->description;
}

u8 GetItemImportance(enum Item itemId)
{
    if (gSaveBlock3Ptr->challengeSettings.tx_Mode_InfiniteTMs == 1
     && GetItemInfo(itemId)->pocket == POCKET_TM_HM)
        return TRUE;
    return GetItemInfo(itemId)->importance;
}

u8 GetItemConsumability(enum Item itemId)
{
    return !GetItemInfo(itemId)->notConsumed;
}

enum Pocket GetItemPocket(enum Item itemId)
{
    return GetItemInfo(itemId)->pocket;
}

enum ItemType GetItemType(enum Item itemId)
{
    return GetItemInfo(itemId)->type;
}

ItemUseFunc GetItemFieldFunc(enum Item itemId)
{
    return GetItemInfo(itemId)->fieldUseFunc;
}

// Returns an item's battle effect script ID.
enum EffectItem GetItemBattleUsage(enum Item itemId)
{
    enum Item item = SanitizeItemId(itemId);
    // Handle E-Reader berries.
    if (item == ITEM_ENIGMA_BERRY_E_READER)
    {
        switch (GetItemEffectType(gSpecialVar_ItemId))
        {
        case ITEM_EFFECT_X_ITEM:
            return EFFECT_ITEM_INCREASE_STAT;
        case ITEM_EFFECT_HEAL_HP:
            return EFFECT_ITEM_RESTORE_HP;
        case ITEM_EFFECT_CURE_POISON:
        case ITEM_EFFECT_CURE_SLEEP:
        case ITEM_EFFECT_CURE_BURN:
        case ITEM_EFFECT_CURE_FREEZE_FROSTBITE:
        case ITEM_EFFECT_CURE_PARALYSIS:
        case ITEM_EFFECT_CURE_ALL_STATUS:
        case ITEM_EFFECT_CURE_CONFUSION:
        case ITEM_EFFECT_CURE_INFATUATION:
            return EFFECT_ITEM_CURE_STATUS;
        case ITEM_EFFECT_HEAL_PP:
            return EFFECT_ITEM_RESTORE_PP;
        default:
            return 0;
        }
    }
    else
        return GetItemInfo(item)->battleUsage;
}

u32 GetItemSecondaryId(enum Item itemId)
{
    return GetItemInfo(itemId)->secondaryId;
}

u32 GetItemFlingPower(enum Item itemId)
{
    return GetItemInfo(itemId)->flingPower;
}


u32 GetItemStatus1Mask(enum Item itemId)
{
    const u8 *effect = GetItemEffect(itemId);
    switch (effect[3])
    {
    case ITEM3_PARALYSIS:
        return STATUS1_PARALYSIS;
    case ITEM3_FREEZE:
        return STATUS1_ICY_ANY;
    case ITEM3_BURN:
        return STATUS1_BURN;
    case ITEM3_POISON:
        return STATUS1_PSN_ANY | STATUS1_TOXIC_COUNTER;
    case ITEM3_SLEEP:
        return STATUS1_SLEEP;
    case ITEM3_STATUS_ALL:
        return STATUS1_ANY | STATUS1_TOXIC_COUNTER;
    }
    return 0;
}

bool32 ItemHasVolatileFlag(enum Item itemId, enum Volatile _volatile)
{
    const u8 *effect = GetItemEffect(itemId);
    switch (_volatile)
    {
    case VOLATILE_CONFUSION:
        return (effect[3] & ITEM3_STATUS_ALL) || (effect[3] & ITEM3_CONFUSION);
    case VOLATILE_INFATUATION:
        return (effect[3] & ITEM3_STATUS_ALL) || (effect[0] & ITEM0_INFATUATION);
    default:
        return FALSE;
    }
}

u32 GetItemSellPrice(enum Item itemId)
{
    return GetItemPrice(itemId) / ITEM_SELL_FACTOR;
}

bool32 IsHoldEffectChoice(enum HoldEffect holdEffect)
{
    return holdEffect == HOLD_EFFECT_CHOICE_BAND
        || holdEffect == HOLD_EFFECT_CHOICE_SCARF
        || holdEffect == HOLD_EFFECT_CHOICE_SPECS;
}
