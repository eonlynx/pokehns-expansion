// Generated from fbb366d26c^:src/data/items.h (the pre-TCG HnS baseline).
// Used by GetItemInfo() only while TCG mode is disabled so vanilla bags and
// item data keep their original names, descriptions, pockets and prices.
// Include after data/items.h: entries reuse its static description strings.

#define ITEM_NAME(str) COMPOUND_STRING_SIZE_LIMIT(str, ITEM_NAME_LENGTH)
#define ITEM_PLURAL_NAME(str) COMPOUND_STRING_SIZE_LIMIT(str, ITEM_NAME_PLURAL_LENGTH)

const struct ItemInfo gVanillaItemsInfo[ITEMS_COUNT] =
{
    [ITEM_POTION] =
        {
            .name = ITEM_NAME("POTION"),
            .price = (I_PRICE >= GEN_7) ? 200 : 300,
            .holdEffectParam = 20,
            .description = COMPOUND_STRING(
                "Restores the HP of\n"
                "a Pokémon by\n"
                "20 points."),
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_HEALTH_RECOVERY,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Medicine,
            .battleUsage = EFFECT_ITEM_RESTORE_HP,
            .effect = gItemEffect_Potion,
            .flingPower = 30,
            .iconPic = gItemIcon_Potion,
            .iconPalette = gItemIconPalette_Potion,
        },

    [ITEM_SUPER_POTION] =
        {
            .name = ITEM_NAME("SUPER POTION"),
            .price = 700,
            .holdEffectParam = 60,
            .description = COMPOUND_STRING(
                "Restores the HP of\n"
                "a Pokémon by\n"
            #if I_HEALTH_RECOVERY >= GEN_7
                "60 points."),
            #else
                "50 points."),
            #endif
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_HEALTH_RECOVERY,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Medicine,
            .battleUsage = EFFECT_ITEM_RESTORE_HP,
            .effect = gItemEffect_SuperPotion,
            .flingPower = 30,
            .iconPic = gItemIcon_Potion,
            .iconPalette = gItemIconPalette_SuperPotion,
        },

    [ITEM_FULL_RESTORE] =
        {
            .name = ITEM_NAME("FULL RESTORE"),
            .price = 3000,
            .holdEffectParam = 255,
            .description = COMPOUND_STRING(
                "Fully restores the\n"
                "HP and status of a\n"
                "Pokémon."),
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_HEALTH_RECOVERY,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Medicine,
            .battleUsage = EFFECT_ITEM_HEAL_AND_CURE_STATUS,
            .effect = gItemEffect_FullRestore,
            .flingPower = 30,
            .iconPic = gItemIcon_LargePotion,
            .iconPalette = gItemIconPalette_FullRestore,
        },

    [ITEM_REVIVE] =
        {
            .name = ITEM_NAME("REVIVE"),
            .price = (I_PRICE >= GEN_7) ? 2000 : 1500,
            .description = COMPOUND_STRING(
                "Revives a fainted\n"
                "Pokémon with half\n"
                "its HP."),
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_HEALTH_RECOVERY,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Medicine,
            .battleUsage = EFFECT_ITEM_REVIVE,
            .effect = gItemEffect_Revive,
            .flingPower = 30,
            .iconPic = gItemIcon_Revive,
            .iconPalette = gItemIconPalette_Revive,
        },

    [ITEM_MAX_REVIVE] =
        {
            .name = ITEM_NAME("MAX REVIVE"),
            .price = 4000,
            .description = sMaxReviveDesc,
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_HEALTH_RECOVERY,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Medicine,
            .battleUsage = EFFECT_ITEM_REVIVE,
            .effect = gItemEffect_MaxRevive,
            .flingPower = 30,
            .iconPic = gItemIcon_MaxRevive,
            .iconPalette = gItemIconPalette_Revive,
        },

    [ITEM_AWAKENING] =
        {
            .name = ITEM_NAME("AWAKENING"),
        #if (I_PRICE >= GEN_8 || I_PRICE == GEN_1)
            .price = 200,
        #elif I_PRICE == GEN_7
            .price = 100,
        #else
            .price = 250,
        #endif
            .description = COMPOUND_STRING(
                "Awakens a sleeping\n"
                "Pokémon."),
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_STATUS_RECOVERY,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Medicine,
            .battleUsage = EFFECT_ITEM_CURE_STATUS,
            .effect = gItemEffect_Awakening,
            .flingPower = 30,
            .iconPic = gItemIcon_StatusHeal,
            .iconPalette = gItemIconPalette_Awakening,
        },

    [ITEM_FULL_HEAL] =
        {
            .name = ITEM_NAME("FULL HEAL"),
            .price = (I_PRICE >= GEN_7) ? 400 : 600,
            .description = sFullHealDesc,
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_STATUS_RECOVERY,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Medicine,
            .battleUsage = EFFECT_ITEM_CURE_STATUS,
            .effect = gItemEffect_FullHeal,
            .flingPower = 30,
            .iconPic = gItemIcon_FullHeal,
            .iconPalette = gItemIconPalette_FullHeal,
        },

    [ITEM_ETHER] =
        {
            .name = ITEM_NAME("ETHER"),
            .price = (I_PRICE >= GEN_2) ? 1200 : 1,
            .holdEffectParam = 10,
            .description = COMPOUND_STRING(
                "Restores the PP\n"
                "of a selected move\n"
                "by 10."),
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_PP_RECOVERY,
            .type = ITEM_USE_PARTY_MENU_MOVES,
            .fieldUseFunc = ItemUseOutOfBattle_PPRecovery,
            .battleUsage = EFFECT_ITEM_RESTORE_PP,
            .effect = gItemEffect_Ether,
            .flingPower = 30,
            .iconPic = gItemIcon_Ether,
            .iconPalette = gItemIconPalette_Ether,
        },

    [ITEM_SACRED_ASH] =
        {
            .name = ITEM_NAME("SACRED ASH"),
            .pluralName = ITEM_PLURAL_NAME("Sacred Ashes"),
            .price = (I_PRICE >= GEN_7) ? 50000 : 200,
            .description = COMPOUND_STRING(
                "Fully revives and\n"
                "restores all\n"
                "fainted Pokémon."),
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_HEALTH_RECOVERY,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_SacredAsh,
            .effect = gItemEffect_SacredAsh,
            .flingPower = 30,
            .iconPic = gItemIcon_DittoPowder,
            .iconPalette = gItemIconPalette_SacredAsh,
        },

    [ITEM_RARE_CANDY] =
        {
            .name = ITEM_NAME("RARE CANDY"),
            .pluralName = ITEM_PLURAL_NAME("Rare Candies"),
            .price = (I_PRICE >= GEN_7) ? 10000 : 4800,
            .description = COMPOUND_STRING(
                "Raises the level\n"
                "of a Pokémon by\n"
                "one."),
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_LEVEL_UP_ITEM,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_RareCandy,
            .effect = gItemEffect_RareCandy,
            .flingPower = 30,
            .iconPic = gItemIcon_RareCandy,
            .iconPalette = gItemIconPalette_RareCandy,
        },

    [ITEM_BLUE_FLUTE] =
        {
            .name = ITEM_NAME("BLUE FLUTE"),
            .price = (I_PRICE >= GEN_7) ? 20 : 100,
            .description = COMPOUND_STRING(
                "A glass flute that\n"
                "awakens sleeping\n"
                "Pokémon."),
            .notConsumed = TRUE,
            .pocket = POCKET_MEDICINE,
            .sortType = ITEM_TYPE_FLUTE,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Medicine,
            .battleUsage = EFFECT_ITEM_CURE_STATUS,
            .effect = gItemEffect_Awakening,
            .flingPower = 30,
            .iconPic = gItemIcon_Flute,
            .iconPalette = gItemIconPalette_BlueFlute,
        },

    [ITEM_REPEL] =
        {
            .name = ITEM_NAME("REPEL"),
            .price = (I_PRICE >= GEN_7) ? 400 : 350,
            .holdEffectParam = 100,
            .description = COMPOUND_STRING(
                "Repels weak wild\n"
                "Pokémon for 100\n"
                "steps."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_FIELD_USE,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Repel,
            .flingPower = 30,
            .iconPic = gItemIcon_Repel,
            .iconPalette = gItemIconPalette_Repel,
        },

    [ITEM_SUPER_REPEL] =
        {
            .name = ITEM_NAME("SUPER REPEL"),
            .price = (I_PRICE >= GEN_7) ? 700 : 500,
            .holdEffectParam = 200,
            .description = COMPOUND_STRING(
                "Repels weak wild\n"
                "Pokémon for 200\n"
                "steps."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_FIELD_USE,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_Repel,
            .flingPower = 30,
            .iconPic = gItemIcon_Repel,
            .iconPalette = gItemIconPalette_SuperRepel,
        },

    [ITEM_ESCAPE_ROPE] =
        {
            .name = ITEM_NAME("ESCAPE ROPE"),
            .description = COMPOUND_STRING(
                "Use to escape\n"
                "instantly from a\n"
                "cave or a dungeon."),
        #if I_KEY_ESCAPE_ROPE >= GEN_8
            .price = 0,
            .importance = 1,
            .pocket = POCKET_KEY_ITEMS,
        #else
            //.price = (I_PRICE >= GEN_7) ? 1000 : 550,
            .price = 100,
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_FIELD_USE,
        #endif
            .type = ITEM_USE_FIELD,
            .fieldUseFunc = ItemUseOutOfBattle_EscapeRope,
            .flingPower = 30,
            .iconPic = gItemIcon_EscapeRope,
            .iconPalette = gItemIconPalette_EscapeRope,
        },

    [ITEM_X_ATTACK] =
        {
            .name = ITEM_NAME("X ATTACK"),
            .price = (I_PRICE >= GEN_7) ? 1000 : 500,
            .holdEffectParam = X_ITEM_STAGES,
            .description = COMPOUND_STRING(
            #if B_X_ITEMS_BUFF >= GEN_7
                "Sharply raises stat\n"
                "Attack during\n"
                "one battle."),
            #else
                "Raises the stat\n"
                "Attack during one\n"
                "battle."),
            #endif
            .pocket = POCKET_BATTLE_ITEMS,
            .sortType = ITEM_TYPE_X_ITEM,
            .type = B_X_ITEMS_CROSSUSE ? ITEM_USE_BATTLER : ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .battleUsage = EFFECT_ITEM_INCREASE_STAT,
            .effect = gItemEffect_XAttack,
            .flingPower = 30,
            .iconPic = gItemIcon_BattleStatItem,
            .iconPalette = gItemIconPalette_XAttack,
        },

    [ITEM_X_DEFENSE] =
        {
            .name = ITEM_NAME("X DEFENSE"),
            .price = (I_PRICE >= GEN_7) ? 2000 : 550,
            .holdEffectParam = X_ITEM_STAGES,
            .description = COMPOUND_STRING(
            #if B_X_ITEMS_BUFF >= GEN_7
                "Sharply raises stat\n"
                "Defense during\n"
                "one battle."),
            #else
                "Raises the stat\n"
                "Defense during one\n"
                "battle."),
            #endif
            .pocket = POCKET_BATTLE_ITEMS,
            .sortType = ITEM_TYPE_X_ITEM,
            .type = B_X_ITEMS_CROSSUSE ? ITEM_USE_BATTLER : ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .battleUsage = EFFECT_ITEM_INCREASE_STAT,
            .effect = gItemEffect_XDefense,
            .flingPower = 30,
            .iconPic = gItemIcon_BattleStatItem,
            .iconPalette = gItemIconPalette_XDefend,
        },

    [ITEM_POKE_DOLL] =
        {
            .name = ITEM_NAME("POKé DOLL"),
        #if I_PRICE >= GEN_8
            .price = 300,
        #elif I_PRICE == GEN_7
            .price = 100,
        #else
            .price = 1000,
        #endif
            .description = sPokeDollDesc,
            .pocket = POCKET_BATTLE_ITEMS,
            .sortType = ITEM_TYPE_BATTLE_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .battleUsage = EFFECT_ITEM_ESCAPE,
            .flingPower = 30,
            .iconPic = gItemIcon_PokeDoll,
            .iconPalette = gItemIconPalette_PokeDoll,
        },

    [ITEM_RELIC_VASE] =
        {
            .name = ITEM_NAME("RELIC VASE"),
            .price = 0,
            .description = COMPOUND_STRING(
                "A vase made long\n"
                "ago. It sells at\n"
                "a high price."),
            .pocket = POCKET_TREASURES,
            .sortType = ITEM_TYPE_RELIC,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_RelicVase,
            .iconPalette = gItemIconPalette_Relics,
        },

    [ITEM_ROOT_FOSSIL] =
        {
            .name = ITEM_NAME("ROOT FOSSIL"),
            .description = sRootFossilDesc,
        #if I_KEY_FOSSILS >= GEN_4
            .price = (I_PRICE >= GEN_7) ? 7000: 1000,
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_FOSSIL,
        #else
            .price = 0,
            .importance = 1,
            .pocket = POCKET_KEY_ITEMS,
        #endif
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 100,
            .iconPic = gItemIcon_RootFossil,
            .iconPalette = gItemIconPalette_HoennFossil,
        },

    [ITEM_CLAW_FOSSIL] =
        {
            .name = ITEM_NAME("CLAW FOSSIL"),
            .description = sRootFossilDesc,
        #if I_KEY_FOSSILS >= GEN_4
            .price = (I_PRICE >= GEN_7) ? 7000: 1000,
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_FOSSIL,
        #else
            .price = 0,
            .importance = 1,
            .pocket = POCKET_KEY_ITEMS,
        #endif
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 100,
            .iconPic = gItemIcon_ClawFossil,
            .iconPalette = gItemIconPalette_HoennFossil,
        },

    [ITEM_MOON_STONE] =
        {
            .name = ITEM_NAME("MOON STONE"),
        #if I_PRICE >= GEN_7
            .price = 3000,
        #elif I_PRICE >= GEN_4
            .price = 2100,
        #elif I_PRICE == GEN_3
            .price = 0,
        #else
            .price = 10000,
        #endif
            .description = sEvolutionStoneDesc,
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_EVOLUTION_STONE,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_EvolutionStone,
            .effect = gItemEffect_EvoItem,
            .flingPower = 30,
            .iconPic = gItemIcon_MoonStone,
            .iconPalette = gItemIconPalette_MoonStone,
        },

    [ITEM_UPGRADE] =
        {
            .name = ITEM_NAME("UPGRADE"),
            .price = 20000,
            .description = COMPOUND_STRING(
                "A peculiar box made\n"
                "by Silph Co."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_EVOLUTION_ITEM,
            .type = EVO_HELD_ITEM_TYPE,
            .fieldUseFunc = EVO_HELD_ITEM_FIELD_FUNC,
            .effect = gItemEffect_EvoItem,
            .flingPower = 30,
            .iconPic = gItemIcon_Upgrade,
            .iconPalette = gItemIconPalette_Upgrade,
        },

    [ITEM_DUBIOUS_DISC] =
        {
            .name = ITEM_NAME("DUBIOUS DISC"),
            .price = 20000,
            .description = COMPOUND_STRING(
                "A clear device\n"
                "overflowing with\n"
                "dubious data."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_EVOLUTION_ITEM,
            .type = EVO_HELD_ITEM_TYPE,
            .fieldUseFunc = EVO_HELD_ITEM_FIELD_FUNC,
            .effect = gItemEffect_EvoItem,
            .flingPower = 50,
            .iconPic = gItemIcon_DubiousDisc,
            .iconPalette = gItemIconPalette_DubiousDisc,
        },

    [ITEM_EVERSTONE] =
        {
            .name = ITEM_NAME("EVERSTONE"),
            .price = (I_PRICE >= GEN_7) ? 3000 : 200,
            .holdEffect = HOLD_EFFECT_PREVENT_EVOLVE,
            .description = COMPOUND_STRING(
                "A wondrous hold\n"
                "item that prevents\n"
                "evolution."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_EVOLUTION_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_Everstone,
            .iconPalette = gItemIconPalette_Everstone,
        },

    [ITEM_DARK_MEMORY] =
        {
            .name = ITEM_NAME("DARK MEMORY"),
            .pluralName = ITEM_PLURAL_NAME("Dark Memories"),
            .price = 1000,
            .holdEffect = HOLD_EFFECT_MEMORY,
            .holdEffectParam = 0,
            .description = COMPOUND_STRING(
                "A disc with Dark\n"
                "type data. It swaps\n"
                "Silvally's type."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_MEMORY,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .secondaryId = TYPE_DARK,
            .flingPower = 50,
            .iconPic = gItemIcon_DarkMemory,
            .iconPalette = gItemIconPalette_DarkMemory,
        },

    [ITEM_LIGHT_BALL] =
        {
            .name = ITEM_NAME("LIGHT BALL"),
            .price = (I_PRICE >= GEN_7) ? 1000 : 100,
            .holdEffect = HOLD_EFFECT_LIGHT_BALL,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "raises the Atk and\n"
                "Sp. Atk of Pikachu."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_LightBall,
            .iconPalette = gItemIconPalette_LightBall,
        },

    [ITEM_DEEP_SEA_SCALE] =
        {
            .name = ITEM_NAME("DEEP SEA SCALE"),
            .price = (I_PRICE >= GEN_7) ? 2000 : 200,
            .holdEffect = HOLD_EFFECT_DEEP_SEA_SCALE,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "raises the Sp. Def\n"
                "of Clamperl."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = EVO_HELD_ITEM_TYPE,
            .fieldUseFunc = EVO_HELD_ITEM_FIELD_FUNC,
            .effect = gItemEffect_EvoItem,
            .flingPower = 30,
            .iconPic = gItemIcon_DeepSeaScale,
            .iconPalette = gItemIconPalette_DeepSeaScale,
        },

    [ITEM_DEEP_SEA_TOOTH] =
        {
            .name = ITEM_NAME("DEEP SEA TOOTH"),
            .pluralName = ITEM_PLURAL_NAME("Deep Sea Teeth"),
            .price = (I_PRICE >= GEN_7) ? 2000 : 200,
            .holdEffect = HOLD_EFFECT_DEEP_SEA_TOOTH,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "raises the Sp. Atk\n"
                "of Clamperl."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = EVO_HELD_ITEM_TYPE,
            .fieldUseFunc = EVO_HELD_ITEM_FIELD_FUNC,
            .effect = gItemEffect_EvoItem,
            .flingPower = 90,
            .iconPic = gItemIcon_DeepSeaTooth,
            .iconPalette = gItemIconPalette_DeepSeaTooth,
        },

    [ITEM_ODD_INCENSE] =
        {
            .name = ITEM_NAME("ODD INCENSE"),
            .price = (I_PRICE >= GEN_7) ? 2000 : 9600,
            .holdEffect = HOLD_EFFECT_TYPE_POWER,
            .holdEffectParam = 20,
            .description = sOddIncenseDesc,
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_INCENSE,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .secondaryId = TYPE_PSYCHIC,
            .flingPower = 10,
            .iconPic = gItemIcon_OddIncense,
            .iconPalette = gItemIconPalette_OddIncense,
        },

    [ITEM_BLACK_BELT] =
        {
            .name = ITEM_NAME("BLACK BELT"),
            .price = TYPE_BOOSTING_PRICE,
            .holdEffect = HOLD_EFFECT_TYPE_POWER,
            .holdEffectParam = TYPE_BOOST_PARAM,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "boosts Fighting-\n"
                "type moves."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_TYPE_BOOST_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .secondaryId = TYPE_FIGHTING,
            .flingPower = 30,
            .iconPic = gItemIcon_BlackBelt,
            .iconPalette = gItemIconPalette_BlackTypeEnhancingItem,
        },

    [ITEM_SOFT_SAND] =
        {
            .name = ITEM_NAME("SOFT SAND"),
            .pluralName = ITEM_PLURAL_NAME("Soft Sand"),
            .price = TYPE_BOOSTING_PRICE,
            .holdEffect = HOLD_EFFECT_TYPE_POWER,
            .holdEffectParam = TYPE_BOOST_PARAM,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "raises the power of\n"
                "Ground-type moves."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_TYPE_BOOST_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .secondaryId = TYPE_GROUND,
            .flingPower = 10,
            .iconPic = gItemIcon_Sand,
            .iconPalette = gItemIconPalette_SoftSand,
        },

    [ITEM_BLACK_GLASSES] =
        {
            .name = ITEM_NAME("BLACK GLASSES"),
            .pluralName = ITEM_PLURAL_NAME("Black Glasses"),
            .price = TYPE_BOOSTING_PRICE,
            .holdEffect = HOLD_EFFECT_TYPE_POWER,
            .holdEffectParam = TYPE_BOOST_PARAM,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "raises the power of\n"
                "Dark-type moves."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_TYPE_BOOST_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .secondaryId = TYPE_DARK,
            .flingPower = 30,
            .iconPic = gItemIcon_BlackGlasses,
            .iconPalette = gItemIconPalette_BlackTypeEnhancingItem,
        },

    [ITEM_METAL_COAT] =
        {
            .name = ITEM_NAME("METAL COAT"),
            //#if I_PRICE >= GEN_9
            //    .price = 3000,
            //#elif I_PRICE >= GEN_7
            //    .price = 2000,
            //#else
            //    .price = 100,
            //#endif
            .price = 20000,
            .holdEffect = HOLD_EFFECT_TYPE_POWER,
            .holdEffectParam = TYPE_BOOST_PARAM,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "raises the power of\n"
                "Steel-type moves."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_TYPE_BOOST_HELD_ITEM,
            .type = EVO_HELD_ITEM_TYPE,
            .fieldUseFunc = EVO_HELD_ITEM_FIELD_FUNC,
            .effect = gItemEffect_EvoItem,
            .secondaryId = TYPE_STEEL,
            .flingPower = 30,
            .iconPic = gItemIcon_MetalCoat,
            .iconPalette = gItemIconPalette_MetalCoat,
        },

    [ITEM_TOXIC_ORB] =
        {
            .name = ITEM_NAME("TOXIC ORB"),
        #if I_PRICE >= GEN_9
            .price = 15000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_TOXIC_ORB,
            .description = COMPOUND_STRING(
                "A bizarre orb that\n"
                "badly poisons the\n"
                "holder in battle."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_ToxicOrb,
            .iconPalette = gItemIconPalette_ToxicOrb,
        },

    [ITEM_EXP_SHARE] =
        {
            .name = ITEM_NAME("EXP. SHARE"),
            .holdEffect = HOLD_EFFECT_EXP_SHARE,
        #if I_EXP_SHARE_ITEM >= GEN_6
            .price = 0,
            .importance = 1,
            .description = COMPOUND_STRING(
                "This device gives\n"
                "exp. to other\n"
                "party members."),
            .pocket = POCKET_KEY_ITEMS,
        #else
            .price = (I_PRICE == GEN_1) ? 1 : 3000,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "gets Exp. points\n"
                "from battles."),
            .pocket = POCKET_ITEMS,
        #endif
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_FIELD,
            .fieldUseFunc = ItemUseOutOfBattle_ExpShare,
            .flingPower = 30,
            .iconPic = gItemIcon_ExpShare,
            .iconPalette = gItemIconPalette_ExpShare,
        },

    [ITEM_AMULET_COIN] =
        {
            .name = ITEM_NAME("AMULET COIN"),
        #if I_PRICE >= GEN_9
            .price = 30000,
        #elif I_PRICE >= GEN_7
            .price = 10000,
        #else
            .price = 100,
        #endif
            .holdEffect = HOLD_EFFECT_DOUBLE_PRIZE,
            .description = sLuckIncenseDesc,
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_AmuletCoin,
            .iconPalette = gItemIconPalette_AmuletCoin,
        },

    [ITEM_CLEANSE_TAG] =
        {
            .name = ITEM_NAME("CLEANSE TAG"),
            .price = (I_PRICE >= GEN_7) ? 5000 : 200,
            .holdEffect = HOLD_EFFECT_REPEL,
            .description = sPureIncenseDesc,
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_CleanseTag,
            .iconPalette = gItemIconPalette_CleanseTag,
        },

    [ITEM_SMOKE_BALL] =
        {
            .name = ITEM_NAME("SMOKE BALL"),
        #if I_PRICE >= GEN_9
            .price = 15000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_CAN_ALWAYS_RUN,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "assures fleeing\n"
                "from wild Pokémon."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_SmokeBall,
            .iconPalette = gItemIconPalette_SmokeBall,
        },

    [ITEM_FOCUS_BAND] =
        {
            .name = ITEM_NAME("FOCUS BAND"),
        #if I_PRICE >= GEN_9
            .price = 10000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_FOCUS_BAND,
            .holdEffectParam = 10,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "occasionally\n"
                "prevents fainting."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 10,
            .iconPic = gItemIcon_FocusBand,
            .iconPalette = gItemIconPalette_FocusBand,
        },

    [ITEM_LUCKY_EGG] =
        {
            .name = ITEM_NAME("LUCKY EGG"),
            .price = (I_PRICE >= GEN_7) ? 10000 : 200,
            .holdEffect = HOLD_EFFECT_LUCKY_EGG,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "boosts Exp. points\n"
                "earned in battle."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_LuckyEgg,
            .iconPalette = gItemIconPalette_LuckyEgg,
        },

    [ITEM_SCOPE_LENS] =
        {
            .name = ITEM_NAME("SCOPE LENS"),
            .pluralName = ITEM_PLURAL_NAME("Scope Lenses"),
        #if I_PRICE >= GEN_9
            .price = 15000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 100,
        #endif
            .holdEffect = HOLD_EFFECT_SCOPE_LENS,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "improves the\n"
                "critical-hit rate."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_ScopeLens,
            .iconPalette = gItemIconPalette_ScopeLens,
        },

    [ITEM_LEFTOVERS] =
        {
            .name = ITEM_NAME("LEFTOVERS"),
            .pluralName = ITEM_PLURAL_NAME("Leftovers"),
        #if I_PRICE >= GEN_9
            .price = 20000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_LEFTOVERS,
            .holdEffectParam = 10,
            .description = COMPOUND_STRING(
                "A hold item that\n"
                "gradually restores\n"
                "HP in battle."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 10,
            .iconPic = gItemIcon_Leftovers,
            .iconPalette = gItemIconPalette_Leftovers,
        },

    [ITEM_IRON_BALL] =
        {
            .name = ITEM_NAME("IRON BALL"),
        #if I_PRICE >= GEN_9
            .price = 20000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_IRON_BALL,
            .description = COMPOUND_STRING(
                "Cuts Speed and\n"
                "becomes vulnerable\n"
                "to Ground moves."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 130,
            .iconPic = gItemIcon_IronBall,
            .iconPalette = gItemIconPalette_IronBall,
        },

    [ITEM_DESTINY_KNOT] =
        {
            .name = ITEM_NAME("DESTINY KNOT"),
        #if I_PRICE >= GEN_9
            .price = 20000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_DESTINY_KNOT,
            .description = COMPOUND_STRING(
                "If the holder falls\n"
                "in love, the foe\n"
                "does too."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 10,
            .iconPic = gItemIcon_DestinyKnot,
            .iconPalette = gItemIconPalette_DestinyKnot,
        },

    [ITEM_RAZOR_CLAW] =
        {
            .name = ITEM_NAME("RAZOR CLAW"),
        #if I_PRICE >= GEN_9
            .price = 15000,
        #elif I_PRICE >= GEN_7
            .price = 5000,
        #else
            .price = 2100,
        #endif
            .holdEffect = HOLD_EFFECT_SCOPE_LENS,
            .description = COMPOUND_STRING(
                "A hooked claw that\n"
                "ups the holder's\n"
                "critical-hit ratio."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = EVO_HELD_ITEM_TYPE,
            .fieldUseFunc = EVO_HELD_ITEM_FIELD_FUNC,
            .effect = gItemEffect_EvoItem,
            .flingPower = 80,
            .iconPic = gItemIcon_RazorClaw,
            .iconPalette = gItemIconPalette_RazorClaw,
        },

    [ITEM_AIR_BALLOON] =
        {
            .name = ITEM_NAME("AIR BALLOON"),
        #if I_PRICE >= GEN_9
            .price = 15000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_AIR_BALLOON,
            .holdEffectParam = 0,
            .description = COMPOUND_STRING(
                "Makes the holder\n"
                "float but bursts\n"
                "if hit by Attack."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 10,
            .iconPic = gItemIcon_AirBalloon,
            .iconPalette = gItemIconPalette_AirBalloon,
        },

    [ITEM_RED_CARD] =
        {
            .name = ITEM_NAME("RED CARD"),
        #if I_PRICE >= GEN_9
            .price = 3000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_RED_CARD,
            .holdEffectParam = 0,
            .description = COMPOUND_STRING(
                "Switches out the\n"
                "foe if they hit the\n"
                "holder."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 10,
            .iconPic = gItemIcon_RedCard,
            .iconPalette = gItemIconPalette_RedCard,
        },

    [ITEM_EJECT_BUTTON] =
        {
            .name = ITEM_NAME("EJECT BUTTON"),
        #if I_PRICE >= GEN_9
            .price = 30000,
        #elif I_PRICE >= GEN_7
            .price = 4000,
        #else
            .price = 200,
        #endif
            .holdEffect = HOLD_EFFECT_EJECT_BUTTON,
            .holdEffectParam = 0,
            .description = COMPOUND_STRING(
                "Switches out the\n"
                "user if they're hit\n"
                "by the foe."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 30,
            .iconPic = gItemIcon_EjectButton,
            .iconPalette = gItemIconPalette_EjectButton,
        },

    [ITEM_EJECT_PACK] =
        {
            .name = ITEM_NAME("EJECT PACK"),
            .price = (I_PRICE >= GEN_9) ? 30000 : 4000,
            .holdEffect = HOLD_EFFECT_EJECT_PACK,
            .description = COMPOUND_STRING(
                "Forces the user to\n"
                "switch if its stats\n"
                "are lowered."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_HELD_ITEM,
            .type = ITEM_USE_BAG_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_CannotUse,
            .flingPower = 50,
            .iconPic = gItemIcon_EjectPack,
            .iconPalette = gItemIconPalette_EjectPack,
        },

    [ITEM_LINKING_CORD] =
        {
            .name = ITEM_NAME("LINKING CORD"),
            .price = 8000,
            .description = COMPOUND_STRING(
                "A mysterious string\n"
                "that makes some\n"
                "Pokémon evolve."),
            .pocket = POCKET_ITEMS,
            .sortType = ITEM_TYPE_EVOLUTION_ITEM,
            .type = ITEM_USE_PARTY_MENU,
            .fieldUseFunc = ItemUseOutOfBattle_EvolutionStone,
            .effect = gItemEffect_EvoItem,
            .flingPower = 30,
            .iconPic = gItemIcon_LinkingCord,
            .iconPalette = gItemIconPalette_LinkingCord,
        },

};

#undef ITEM_NAME
#undef ITEM_PLURAL_NAME
