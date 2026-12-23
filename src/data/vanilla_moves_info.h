// Generated from fbb366d26c^:src/data/moves_info.h (the pre-TCG HnS baseline).
// Used by GetMoveInfo() only while TCG mode is disabled so vanilla battles
// keep their original names, descriptions, effects and stats.
// Include after data/moves_info.h: entries reuse its static description strings.

const struct MoveInfo gVanillaMovesInfo[MOVES_COUNT_ALL] =
{
    [MOVE_POUND] =
        {
            .name = COMPOUND_STRING("POUND"),
            .description = COMPOUND_STRING(
                "Pounds the foe with\n"
                "forelegs or tail."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS == GEN_4,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_POUND,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Pound,
        },

    [MOVE_KARATE_CHOP] =
        {
            .name = COMPOUND_STRING("KARATE CHOP"),
            .description = COMPOUND_STRING(
                "A chopping attack with a\n"
                "high critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = B_UPDATED_MOVE_TYPES >= GEN_2 ? TYPE_FIGHTING : TYPE_NORMAL,
            .accuracy = 100,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_KarateChop,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DOUBLE_SLAP] =
        {
            .name = COMPOUND_STRING("DOUBLE SLAP"),
            .description = COMPOUND_STRING(
                "Repeatedly slaps the foe\n"
                "2 to 5 times."),
            .effect = EFFECT_HIT,
            .power = 15,
            .type = TYPE_NORMAL,
            .accuracy = 85,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_POUND},
            .battleAnimScript = gBattleAnimMove_DoubleSlap,
            .validApprenticeMove = TRUE,
        },

    [MOVE_COMET_PUNCH] =
        {
            .name = COMPOUND_STRING("COMET PUNCH"),
            .description = COMPOUND_STRING(
                "Repeatedly punches the foe\n"
                "2 to 5 times."),
            .effect = EFFECT_HIT,
            .power = 18,
            .type = TYPE_NORMAL,
            .accuracy = 85,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_CometPunch,
        },

    [MOVE_MEGA_PUNCH] =
        {
            .name = COMPOUND_STRING("MEGA PUNCH"),
            .description = COMPOUND_STRING(
                "A strong punch thrown with\n"
                "incredible power."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_NORMAL,
            .accuracy = 85,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY, COMBO_STARTER_MIND_READER},
            .battleAnimScript = gBattleAnimMove_MegaPunch,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PAY_DAY] =
        {
            .name = COMPOUND_STRING("PAY DAY"),
            .description = COMPOUND_STRING(
                "Throws coins at the foe.\n"
                "Money is recovered after."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PAYDAY,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST : CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PayDay,
        },

    [MOVE_FIRE_PUNCH] =
        {
            .name = COMPOUND_STRING("FIRE PUNCH"),
            .description = COMPOUND_STRING(
                "A fiery punch that may burn\n"
                "the foe."),
            .effect = EFFECT_HIT,
            .power = 75,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_FIRE_PUNCH,
            .contestComboMoves = {COMBO_STARTER_ICE_PUNCH, COMBO_STARTER_SUNNY_DAY, COMBO_STARTER_THUNDER_PUNCH},
            .battleAnimScript = gBattleAnimMove_FirePunch,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ICE_PUNCH] =
        {
            .name = COMPOUND_STRING("ICE PUNCH"),
            .description = COMPOUND_STRING(
                "An icy punch that may\n"
            #if B_USE_FROSTBITE == TRUE
                "leave the foe with frostbite."),
            #else
                "freeze the foe."),
            #endif
            .effect = EFFECT_HIT,
            .power = 75,
            .type = TYPE_ICE,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FREEZE_OR_FROSTBITE,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_ICE_PUNCH,
            .contestComboMoves = {COMBO_STARTER_FIRE_PUNCH, COMBO_STARTER_THUNDER_PUNCH},
            .battleAnimScript = gBattleAnimMove_IcePunch,
            .validApprenticeMove = TRUE,
        },

    [MOVE_THUNDER_PUNCH] =
        {
            .name = COMPOUND_STRING("THUNDER PUNCH"),
            .description = COMPOUND_STRING(
                "An electrified punch that\n"
                "may paralyze the foe."),
            .effect = EFFECT_HIT,
            .power = 75,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_THUNDER_PUNCH,
            .contestComboMoves = {COMBO_STARTER_CHARGE, COMBO_STARTER_FIRE_PUNCH, COMBO_STARTER_ICE_PUNCH},
            .battleAnimScript = gBattleAnimMove_ThunderPunch,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SCRATCH] =
        {
            .name = COMPOUND_STRING("SCRATCH"),
            .description = COMPOUND_STRING(
                "Scratches the foe with\n"
                "sharp claws."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_SCRATCH,
            .contestComboMoves = {COMBO_STARTER_LEER},
            .battleAnimScript = gBattleAnimMove_Scratch,
        },

    [MOVE_VISE_GRIP] =
        {
            .name = COMPOUND_STRING("VISE GRIP"),
            .description = COMPOUND_STRING(
                "Grips the foe with large and\n"
                "powerful pincers."),
            .effect = EFFECT_HIT,
            .power = 55,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_VICE_GRIP,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_ViseGrip,
        },

    [MOVE_GUILLOTINE] =
        {
            .name = COMPOUND_STRING("GUILLOTINE"),
            .description = COMPOUND_STRING(
                "A powerful pincer attack\n"
                "that KOs if it hits."),
            .effect = EFFECT_OHKO,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 30,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_VICE_GRIP},
            .battleAnimScript = gBattleAnimMove_Guillotine,
            .validApprenticeMove = TRUE,
        },

    [MOVE_RAZOR_WIND] =
        {
            .name = COMPOUND_STRING("RAZOR WIND"),
            #if B_UPDATED_MOVE_DATA == GEN_3 || B_UPDATED_MOVE_DATA == GEN_1
                .description = COMPOUND_STRING(
                    "A 2-turn move that strikes\n"
                    "the foe on the 2nd turn."),
            #else
                .description = COMPOUND_STRING(
                    "A 2-turn move with a high\n"
                    "critical-hit ratio."),
            #endif
            .effect = EFFECT_TWO_TURNS_ATTACK,
            .power = 80,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_3 ? 100 : 75,
            #if B_UPDATED_MOVE_DATA >= GEN_4
                .criticalHitStage = 1,
            #elif B_UPDATED_MOVE_DATA == GEN_2
                .criticalHitStage = 2,
            #else
                .criticalHitStage = 0,
            #endif
            .pp = 10,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .windMove = B_EXTRAPOLATED_MOVE_FLAGS,
            .argument.twoTurnAttack = { .stringId =  STRINGID_PKMNWHIPPEDWHIRLWIND },
            .contestEffect = CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RazorWind,
        },

    [MOVE_SWORDS_DANCE] =
        {
            .name = COMPOUND_STRING("SWORDS DANCE"),
            .description = COMPOUND_STRING(
                "A fighting dance that\n"
                "sharply raises Attack."),
            .effect = EFFECT_ATTACK_UP_2,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = B_UPDATED_MOVE_DATA >= GEN_6 ? 20 : 30,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .danceMove = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_SWORDS_DANCE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SwordsDance,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CUT] =
        {
            .name = COMPOUND_STRING("CUT"),
            .description = COMPOUND_STRING(
                "Cuts the foe with sharp\n"
                "scythes, claws, etc."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = TYPE_NORMAL,
            .accuracy = 95,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .slicingMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SWORDS_DANCE},
            .battleAnimScript = gBattleAnimMove_Cut,
        },

    [MOVE_GUST] =
        {
            .name = COMPOUND_STRING("GUST"),
            .description = COMPOUND_STRING(
                "Strikes the foe with a gust\n"
                "of wind whipped up by wings."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = B_UPDATED_MOVE_TYPES >= GEN_2 ? TYPE_FLYING : TYPE_NORMAL,
            .accuracy = 100,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_4) || (B_UPDATED_MOVE_FLAGS < GEN_3),
            .damagesAirborneDoubleDamage = B_UPDATED_MOVE_FLAGS >= GEN_2,
            .windMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Gust,
        },

    [MOVE_WING_ATTACK] =
        {
            .name = COMPOUND_STRING("WING ATTACK"),
            .description = COMPOUND_STRING(
                "Strikes the foe with wings\n"
                "spread wide."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_2 ? 60 : 35,
            .type = TYPE_FLYING,
            .accuracy = 100,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_WingAttack,
        },

    [MOVE_WHIRLWIND] =
        {
            .name = COMPOUND_STRING("WHIRLWIND"),
            .description = COMPOUND_STRING(
                "Blows away the foe, switches\n"
                "it out or ends wild battle."),
            .effect = EFFECT_ROAR,
            .power = 0,
            .type = TYPE_NORMAL,
            #if B_UPDATED_MOVE_DATA >= GEN_6
                .accuracy = 0,
                .priority = -6,
            #elif B_UPDATED_MOVE_DATA >= GEN_3
                .accuracy = 100,
                .priority = -6,
            #elif B_UPDATED_MOVE_DATA == GEN_2
                .accuracy = 100,
                .priority = -1,
            #else
                .accuracy = 85,
                .priority = 0,
            #endif
            .pp = 20,
            .target = TARGET_SELECTED,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .windMove = TRUE,
            .ignoresProtect = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .ignoresSubstitute = TRUE,
            .magicCoatAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .copycatBanned = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .assistBanned = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_NEXT_APPEAL_LATER : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_STEALTH_ROCK, COMBO_STARTER_SPIKES, COMBO_STARTER_TOXIC_SPIKES},
            .battleAnimScript = gBattleAnimMove_Whirlwind,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FLY] =
        {
            .name = COMPOUND_STRING("FLY"),
            .description = COMPOUND_STRING(
                "Flies up on the first turn,\n"
                "then strikes the next turn."),
            .effect = EFFECT_SEMI_INVULNERABLE,
            .power = B_UPDATED_MOVE_DATA >= GEN_4 ? 90 : 70,
            .type = TYPE_FLYING,
            .accuracy = 95,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .gravityBanned = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .assistBanned = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .argument.twoTurnAttack = { .stringId =  STRINGID_PKMNFLEWHIGH, .status = STATE_ON_AIR },
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Fly,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BIND] =
        {
            .name = COMPOUND_STRING("BIND"),
            .description = COMPOUND_STRING(
                "Binds and squeezes the foe\n"
                "for "BINDING_TURNS" turns."),
            .effect = EFFECT_HIT,
            .power = 15,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 85 : 75,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_WRAP,
                .multistring.wrapped = B_MSG_WRAPPED_BIND,
            }),
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_VICE_GRIP},
            .battleAnimScript = gBattleAnimMove_Bind,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SLAM] =
        {
            .name = COMPOUND_STRING("SLAM"),
            .description = COMPOUND_STRING(
                "Slams the foe with a long\n"
                "tail, vine, etc."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_NORMAL,
            .accuracy = 75,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_POUND},
            .battleAnimScript = gBattleAnimMove_Slam,
            .validApprenticeMove = TRUE,
        },

    [MOVE_VINE_WHIP] =
        {
            .name = COMPOUND_STRING("VINE WHIP"),
            .description = COMPOUND_STRING(
                "Strikes the foe with\n"
                "slender, whiplike vines."),
            #if B_UPDATED_MOVE_DATA >= GEN_6
                .pp = 25,
            #elif B_UPDATED_MOVE_DATA >= GEN_4
                .pp = 15,
            #else
                .pp = 10,
            #endif
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 45 : 35,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_VineWhip,
        },

    [MOVE_STOMP] =
        {
            .name = COMPOUND_STRING("STOMP"),
            .description = COMPOUND_STRING(
                "Stomps the enemy with a big\n"
                "foot. May cause flinching."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .minimizeDoubleDamage = B_UPDATED_MOVE_FLAGS >= GEN_2,
            .skyBattleBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_LEER},
            .battleAnimScript = gBattleAnimMove_Stomp,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DOUBLE_KICK] =
        {
            .name = COMPOUND_STRING("DOUBLE KICK"),
            .description = COMPOUND_STRING(
                "A double-kicking attack\n"
                "that strikes the foe twice."),
            .effect = EFFECT_HIT,
            .power = 30,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .strikeCount = 2,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_DoubleKick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MEGA_KICK] =
        {
            .name = COMPOUND_STRING("MEGA KICK"),
            .description = COMPOUND_STRING(
                "An extremely powerful kick\n"
                "with intense force."),
            .effect = EFFECT_HIT,
            .power = 120,
            .type = TYPE_NORMAL,
            .accuracy = 75,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY, COMBO_STARTER_MIND_READER},
            .battleAnimScript = gBattleAnimMove_MegaKick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_JUMP_KICK] =
        {
            .name = COMPOUND_STRING("JUMP KICK"),
            .description = COMPOUND_STRING(
                "A strong jumping kick. May\n"
                "miss and hurt the kicker."),
            #if B_UPDATED_MOVE_DATA >= GEN_5
                .power = 100,
            #elif B_UPDATED_MOVE_DATA == GEN_4
                .power = 85,
            #else
                .power = 70,
            #endif
            .effect = EFFECT_RECOIL_IF_MISS,
            .type = TYPE_FIGHTING,
            .accuracy = 95,
            .pp = B_UPDATED_MOVE_DATA >= GEN_5 ? 10 : 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .gravityBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_MIND_READER},
            .battleAnimScript = gBattleAnimMove_JumpKick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ROLLING_KICK] =
        {
            .name = COMPOUND_STRING("ROLLING KICK"),
            .description = COMPOUND_STRING(
                "A fast kick delivered from\n"
                "a rapid spin. May flinch."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_FIGHTING,
            .accuracy = 85,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RollingKick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SAND_ATTACK] =
        {
            .name = COMPOUND_STRING("SAND ATTACK"),
            .description = COMPOUND_STRING(
                "Reduces the foe's accuracy\n"
                "by hurling sand in its face."),
            .effect = EFFECT_ACCURACY_DOWN,
            .power = 0,
            .type = B_UPDATED_MOVE_TYPES >= GEN_2 ? TYPE_GROUND : TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_EVSN_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_SAND_ATTACK,
            .contestComboMoves = {COMBO_STARTER_MUD_SLAP, COMBO_STARTER_SANDSTORM},
            .battleAnimScript = gBattleAnimMove_SandAttack,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HEADBUTT] =
        {
            .name = COMPOUND_STRING("HEADBUTT"),
            .description = COMPOUND_STRING(
                "A ramming attack that may\n"
                "cause flinching."),
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_Headbutt,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HORN_ATTACK] =
        {
            .name = COMPOUND_STRING("HORN ATTACK"),
            .description = COMPOUND_STRING(
                "Jabs the foe with sharp\n"
                "horns."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_HORN_ATTACK,
            .contestComboMoves = {COMBO_STARTER_LEER},
            .battleAnimScript = gBattleAnimMove_HornAttack,
        },

    [MOVE_FURY_ATTACK] =
        {
            .name = COMPOUND_STRING("FURY ATTACK"),
            .description = COMPOUND_STRING(
                "Jabs the foe 2 to 5 times\n"
                "with sharp horns, etc."),
            .effect = EFFECT_HIT,
            .power = 15,
            .type = TYPE_NORMAL,
            .accuracy = 85,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_HORN_ATTACK, COMBO_STARTER_PECK},
            .battleAnimScript = gBattleAnimMove_FuryAttack,
        },

    [MOVE_HORN_DRILL] =
        {
            .name = COMPOUND_STRING("HORN DRILL"),
            .description = COMPOUND_STRING(
                "A one-hit KO attack that\n"
                "uses a horn like a drill."),
            .effect = EFFECT_OHKO,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 30,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_HORN_ATTACK},
            .battleAnimScript = gBattleAnimMove_HornDrill,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TACKLE] =
        {
            .name = COMPOUND_STRING("TACKLE"),
            .description = COMPOUND_STRING(
                "Charges the foe with a full-\n"
                "body tackle."),
            #if B_UPDATED_MOVE_DATA >= GEN_7
                .power = 40,
            #elif B_UPDATED_MOVE_DATA >= GEN_5
                .power = 50,
            #else
                .power = 35,
            #endif
            .effect = EFFECT_HIT,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 100 : 95,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_DEFENSE_CURL, COMBO_STARTER_HARDEN, COMBO_STARTER_LEER},
            .battleAnimScript = gBattleAnimMove_Tackle,
        },

    [MOVE_BODY_SLAM] =
        {
            .name = COMPOUND_STRING("BODY SLAM"),
            .description = COMPOUND_STRING(
                "A full-body slam that may\n"
                "cause paralysis."),
            .effect = EFFECT_HIT,
            .power = 85,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .minimizeDoubleDamage = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .skyBattleBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_BodySlam,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WRAP] =
        {
            .name = COMPOUND_STRING("WRAP"),
            .description = COMPOUND_STRING(
                "Wraps and squeezes the foe\n"
                BINDING_TURNS" times with vines, etc."),
            .effect = EFFECT_HIT,
            .power = 15,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 90 : 85,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_WRAP,
                .multistring.wrapped = B_MSG_WRAPPED_WRAP,
            }),
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Wrap,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TAKE_DOWN] =
        {
            .name = COMPOUND_STRING("TAKE DOWN"),
            .description = COMPOUND_STRING(
                "A reckless charge attack\n"
                "that also hurts the user."),
            .effect = EFFECT_RECOIL,
            .power = 90,
            .type = TYPE_NORMAL,
            .accuracy = 85,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .recoilPercentage = 25 },
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY, COMBO_STARTER_HARDEN},
            .battleAnimScript = gBattleAnimMove_TakeDown,
            .validApprenticeMove = TRUE,
        },

    [MOVE_THRASH] =
        {
            .name = COMPOUND_STRING("THRASH"),
            .description = COMPOUND_STRING(
                "A rampage of 2 to 3 turns\n"
                "that confuses the user."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_5 ? 120 : 90,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_5 ? 10 : 20,
            .target = TARGET_RANDOM,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .instructBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_THRASH,
                .self = TRUE,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_USER_MORE_EASILY_STARTLED : CONTEST_EFFECT_JAMS_OTHERS_BUT_MISS_ONE_TURN,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAGE},
            .battleAnimScript = gBattleAnimMove_Thrash,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DOUBLE_EDGE] =
        {
            .name = COMPOUND_STRING("DOUBLE-EDGE"),
            .description = COMPOUND_STRING(
                "A life-risking tackle that\n"
                "also hurts the user."),
            .effect = EFFECT_RECOIL,
            .power = B_UPDATED_MOVE_DATA >= GEN_2 ? 120 : 100,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .recoilPercentage = B_UPDATED_MOVE_DATA >= GEN_3 ? 33 : 25 },
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY, COMBO_STARTER_HARDEN},
            .battleAnimScript = gBattleAnimMove_DoubleEdge,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TAIL_WHIP] =
        {
            .name = COMPOUND_STRING("TAIL WHIP"),
            .description = COMPOUND_STRING(
                "Wags the tail to lower the\n"
                "foe's Defense."),
            .effect = EFFECT_DEFENSE_DOWN,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARM},
            .battleAnimScript = gBattleAnimMove_TailWhip,
        },

    [MOVE_POISON_STING] =
        {
            .name = COMPOUND_STRING("POISON STING"),
            .description = COMPOUND_STRING(
                "A toxic attack with barbs,\n"
                "etc., that may poison."),
            .effect = EFFECT_HIT,
            .power = 30,
            .type = TYPE_POISON,
            .accuracy = 100,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_POISON,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 30 : 20,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PoisonSting,
        },

    [MOVE_TWINEEDLE] =
        {
            .name = COMPOUND_STRING("TWINEEDLE"),
            .description = COMPOUND_STRING(
                "Foreleg stingers jab foe\n"
                "twice. May poison."),
            .effect = EFFECT_HIT,
            .power = 25,
            .type = TYPE_BUG,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_3 || B_UPDATED_MOVE_FLAGS == GEN_4),
            .strikeCount = 2,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_POISON,
                .chance = 20,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_SAME_TYPE : CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Twineedle,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PIN_MISSILE] =
        {
            .name = COMPOUND_STRING("PIN MISSILE"),
            .description = COMPOUND_STRING(
                "Sharp pins are fired to\n"
                "strike 2 to 5 times."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 25 : 14,
            .type = TYPE_BUG,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_6 ? 95 : 85,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PinMissile,
        },

    [MOVE_LEER] =
        {
            .name = COMPOUND_STRING("LEER"),
            .description = COMPOUND_STRING(
                "Frightens the foes with a\n"
                "leer to lower Defense."),
            .effect = EFFECT_DEFENSE_DOWN,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION : CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_LEER,
            .contestComboMoves = {COMBO_STARTER_RAGE, COMBO_STARTER_SCARY_FACE},
            .battleAnimScript = gBattleAnimMove_Leer,
        },

    [MOVE_BITE] =
        {
            .name = COMPOUND_STRING("BITE"),
            .description = COMPOUND_STRING(
                "Bites with vicious fangs.\n"
                "May cause flinching."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = B_UPDATED_MOVE_TYPES >= GEN_2 ? TYPE_DARK : TYPE_NORMAL,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .bitingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 30 : 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_LEER, COMBO_STARTER_SCARY_FACE},
            .battleAnimScript = gBattleAnimMove_Bite,
            .validApprenticeMove = TRUE,
        },

    [MOVE_GROWL] =
        {
            .name = COMPOUND_STRING("GROWL"),
            .description = COMPOUND_STRING(
                "Growls cutely to reduce the\n"
                "foe's Attack."),
            .effect = EFFECT_ATTACK_DOWN,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 40,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .magicCoatAffected = TRUE,
            .soundMove = TRUE,
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARM},
            .battleAnimScript = gBattleAnimMove_Growl,
        },

    [MOVE_ROAR] =
        {
            .name = COMPOUND_STRING("ROAR"),
            .description = COMPOUND_STRING(
                "Switches the foe out\n"
                "or ends wild battle."),
            .effect = EFFECT_ROAR,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_6 ? 0 : 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            #if B_UPDATED_MOVE_DATA >= GEN_3
                .priority = -6,
            #elif B_UPDATED_MOVE_DATA == GEN_2
                .priority = -1,
            #else
                .priority = 0,
            #endif
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .ignoresProtect = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .magicCoatAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .soundMove = TRUE,
            .copycatBanned = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .assistBanned = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_NEXT_APPEAL_LATER : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_STEALTH_ROCK, COMBO_STARTER_ENTRAINMENT, COMBO_STARTER_PLAY_NICE, COMBO_STARTER_SPIKES, COMBO_STARTER_TOXIC_SPIKES},
            .battleAnimScript = gBattleAnimMove_Roar,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SING] =
        {
            .name = COMPOUND_STRING("SING"),
            .description = COMPOUND_STRING(
                "A soothing song lulls the\n"
                "foe into a deep slumber."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 55,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_SLEEP },
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .magicCoatAffected = TRUE,
            .soundMove = TRUE,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_SING,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Sing,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SUPERSONIC] =
        {
            .name = COMPOUND_STRING("SUPERSONIC"),
            .description = COMPOUND_STRING(
                "Emits bizarre sound waves\n"
                "that may confuse the foe."),
            .effect = EFFECT_CONFUSE,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 55,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .magicCoatAffected = TRUE,
            .soundMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Supersonic,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SONIC_BOOM] =
        {
            .name = COMPOUND_STRING("SONIC BOOM"),
            .description = COMPOUND_STRING(
                "Launches shock waves that\n"
                "always inflict 20 HP damage."),
            .effect = EFFECT_FIXED_HP_DAMAGE,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 90,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .fixedDamage = 20 },
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SonicBoom,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DISABLE] =
        {
            .name = COMPOUND_STRING("DISABLE"),
            .description = COMPOUND_STRING(
            #if B_DISABLE_TURNS >= GEN_5
                "For 4 turns, prevents foe\n"
            #elif B_DISABLE_TURNS == GEN_4
                "For 4-7 turns, prevents foe\n"
            #else
                "For 2-5 turns, prevents foe\n"
            #endif
                "from using last used move."),
            #if B_UPDATED_MOVE_DATA >= GEN_5
                .accuracy = 100,
            #elif B_UPDATED_MOVE_DATA == GEN_4
                .accuracy = 80,
            #else
                .accuracy = 55,
            #endif
            .effect = EFFECT_DISABLE,
            .power = 0,
            .type = TYPE_NORMAL,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresSubstitute = TRUE,
            .magicCoatAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Disable,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ACID] =
        {
            .name = COMPOUND_STRING("ACID"),
            .description = COMPOUND_STRING(
                "Sprays a hide-melting acid.\n"
            #if B_UPDATED_MOVE_DATA >= GEN_4
                "May lower Sp. Def."),
            #else
                "May lower Defense."),
            #endif
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_POISON,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
                .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = B_UPDATED_MOVE_DATA >= GEN_4 ? MOVE_EFFECT_SP_DEF_MINUS_1 : MOVE_EFFECT_DEF_MINUS_1,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 10 : 33,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Acid,
        },

    [MOVE_EMBER] =
        {
            .name = COMPOUND_STRING("EMBER"),
            .description = COMPOUND_STRING(
                "A weak fire attack that may\n"
                "inflict a burn."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_Ember,
        },

    [MOVE_FLAMETHROWER] =
        {
            .name = COMPOUND_STRING("FLAMETHROWER"),
            .description = COMPOUND_STRING(
                "A powerful fire attack that\n"
                "may inflict a burn."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 90 : 95,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_Flamethrower,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WATER_GUN] =
        {
            .name = COMPOUND_STRING("WATER GUN"),
            .description = COMPOUND_STRING(
                "Squirts water to attack\n"
                "the foe."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_MUD_SPORT, COMBO_STARTER_RAIN_DANCE, COMBO_STARTER_WATER_SPORT},
            .battleAnimScript = gBattleAnimMove_WaterGun,
        },

    [MOVE_HYDRO_PUMP] =
        {
            .name = COMPOUND_STRING("HYDRO PUMP"),
            .description = COMPOUND_STRING(
                "Blasts water at high power\n"
                "to strike the foe."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 110 : 120,
            .type = TYPE_WATER,
            .accuracy = 80,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_HydroPump,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SURF] =
        {
            .name = COMPOUND_STRING("SURF"),
            .description = COMPOUND_STRING(
                "Creates a huge wave, then\n"
            #if B_UPDATED_MOVE_DATA >= GEN_4
                "crashes it down on the field."),
            #else
                "crashes it down on the foes."),
            #endif
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 90 : 95,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 15,
            .target = B_UPDATED_MOVE_DATA >= GEN_4 ? TARGET_FOES_AND_ALLY : TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .damagesUnderwater = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MONS : CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_SURF,
            .contestComboMoves = {COMBO_STARTER_DIVE, COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Surf,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ICE_BEAM] =
        {
            .name = COMPOUND_STRING("ICE BEAM"),
            .description = COMPOUND_STRING(
                "Blasts the foe with an icy\n"
            #if B_USE_FROSTBITE == TRUE
                "beam. May cause frostbite."),
            #else
                "beam that may freeze it."),
            #endif
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 90 : 95,
            .type = TYPE_ICE,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                // The following effect is also relevant in battle_Pike.c
                // If you cherry-pick this to use something other than the config, make sure to update it there too
                .moveEffect = MOVE_EFFECT_FREEZE_OR_FROSTBITE,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON : CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_HAIL},
            .battleAnimScript = gBattleAnimMove_IceBeam,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BLIZZARD] =
        {
            .name = COMPOUND_STRING("BLIZZARD"),
            .description = COMPOUND_STRING(
                "Hits the foes with an icy\n"
            #if B_USE_FROSTBITE == TRUE
                "storm. May cause frostbite."),
            #else
                "storm that may freeze it."),
            #endif
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 110 : 120,
            .type = TYPE_ICE,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_2 ? 70 : 90,
            .pp = 5,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .windMove = TRUE,
            .alwaysHitsInHailSnow = B_BLIZZARD_HAIL >= GEN_4,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FREEZE_OR_FROSTBITE,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_HAIL, COMBO_STARTER_POWDER_SNOW},
            .battleAnimScript = gBattleAnimMove_Blizzard,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PSYBEAM] =
        {
            .name = COMPOUND_STRING("PSYBEAM"),
            .description = COMPOUND_STRING(
                "Fires a peculiar ray that\n"
                "may confuse the foe."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_CONFUSION,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND},
            .battleAnimScript = gBattleAnimMove_Psybeam,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BUBBLE_BEAM] =
        {
            .name = COMPOUND_STRING("BUBBLE BEAM"),
            .description = COMPOUND_STRING(
                "Forcefully sprays bubbles\n"
                "that may lower Speed."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_MINUS_1,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 10 : 33,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_BubbleBeam,
        },

    [MOVE_AURORA_BEAM] =
        {
            .name = COMPOUND_STRING("AURORA BEAM"),
            .description = COMPOUND_STRING(
                "Fires a rainbow-colored\n"
                "beam that may lower Attack."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_ICE,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ATK_MINUS_1,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 10 : 33,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_HAIL},
            .battleAnimScript = gBattleAnimMove_AuroraBeam,
        },

    [MOVE_HYPER_BEAM] =
        {
            .name = COMPOUND_STRING("HYPER BEAM"),
            .description = sHyperBeamDescription,
            .effect = EFFECT_HIT,
            .power = 150,
            .type = TYPE_NORMAL,
            .accuracy = 90,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_RECHARGE,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_JAMS_OTHERS_BUT_MISS_ONE_TURN,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HyperBeam,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PECK] =
        {
            .name = COMPOUND_STRING("PECK"),
            .description = COMPOUND_STRING(
                "Attacks the foe with a\n"
                "jabbing beak, etc."),
            .effect = EFFECT_HIT,
            .power = 35,
            .type = TYPE_FLYING,
            .accuracy = 100,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_PECK,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Peck,
        },

    [MOVE_DRILL_PECK] =
        {
            .name = COMPOUND_STRING("DRILL PECK"),
            .description = COMPOUND_STRING(
                "A corkscrewing attack with\n"
                "the beak acting as a drill."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_FLYING,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_PECK},
            .battleAnimScript = gBattleAnimMove_DrillPeck,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SUBMISSION] =
        {
            .name = COMPOUND_STRING("SUBMISSION"),
            .description = COMPOUND_STRING(
                "A reckless body slam that\n"
                "also hurts the user."),
            .effect = EFFECT_RECOIL,
            .power = 80,
            .type = TYPE_FIGHTING,
            .accuracy = 80,
            .pp = B_UPDATED_MOVE_DATA >= GEN_6 ? 20 : 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .argument = { .recoilPercentage = 25 },
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_MIND_READER},
            .battleAnimScript = gBattleAnimMove_Submission,
            .validApprenticeMove = TRUE,
        },

    [MOVE_LOW_KICK] =
        {
            .name = COMPOUND_STRING("LOW KICK"),
            #if B_UPDATED_MOVE_DATA >= GEN_3
                .description = COMPOUND_STRING(
                    "A kick that inflicts more\n"
                    "damage on heavier foes."),
                .effect = EFFECT_LOW_KICK,
            #else
                .description = COMPOUND_STRING(
                    "A low, tripping kick that\n"
                    "may cause flinching."),
                .effect = EFFECT_HIT,
                .additionalEffects = ADDITIONAL_EFFECTS({
                    .moveEffect = MOVE_EFFECT_FLINCH,
                    .chance = 30,
                }),
            #endif
            .power = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 50,
            .type = TYPE_FIGHTING,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_3 ? 100 : 90,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WHEN_LATER : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LowKick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_COUNTER] =
        {
            .name = COMPOUND_STRING("COUNTER"),
            .description = COMPOUND_STRING(
                "Retaliates any physical hit\n"
                "with double the power."),
            .effect = EFFECT_REFLECT_DAMAGE,
            .power = 1,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_DEPENDS,
            .priority = -5,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .argument = {
                .reflectDamage.damagePercent = 200,
                .reflectDamage.damageCategories = 1u << DAMAGE_CATEGORY_PHYSICAL,
            },
            .ignoresProtect = B_UPDATED_MOVE_FLAGS < GEN_5,
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_3 || B_UPDATED_MOVE_FLAGS == GEN_4),
            .mirrorMoveBanned = B_UPDATED_MOVE_FLAGS >= GEN_4,
            .meFirstBanned = TRUE,
            .metronomeBanned = B_UPDATED_MOVE_FLAGS >= GEN_2,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_LAST : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_TAUNT, COMBO_STARTER_ENCORE, COMBO_STARTER_TORMENT},
            .battleAnimScript = gBattleAnimMove_Counter,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SEISMIC_TOSS] =
        {
            .name = COMPOUND_STRING("SEISMIC TOSS"),
            .description = COMPOUND_STRING(
                "Inflicts damage identical\n"
                "to the user's level."),
            .effect = EFFECT_LEVEL_DAMAGE,
            .power = 1,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FAKE_OUT, COMBO_STARTER_ENTRAINMENT, COMBO_STARTER_PLAY_NICE},
            .battleAnimScript = gBattleAnimMove_SeismicToss,
            .validApprenticeMove = TRUE,
        },

    [MOVE_STRENGTH] =
        {
            .name = COMPOUND_STRING("STRENGTH"),
            .description = COMPOUND_STRING(
                "Builds enormous power,\n"
                "then slams the foe."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Strength,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ABSORB] =
        {
            .name = COMPOUND_STRING("ABSORB"),
            .description = COMPOUND_STRING(
                "Attack that absorbs\n"
                "half the damage inflicted."),
            .effect = EFFECT_ABSORB,
            .power = 20,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_4 ? 25 : 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .absorbPercentage = 50 },
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_3 || B_UPDATED_MOVE_FLAGS == GEN_4),
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_Absorb,
        },

    [MOVE_MEGA_DRAIN] =
        {
            .name = COMPOUND_STRING("MEGA DRAIN"),
            .description = sMegaDrainDescription,
            .effect = EFFECT_ABSORB,
            .power = 40,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .absorbPercentage = 50 },
            .zMove = { .powerOverride = 120 },
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_3 || B_UPDATED_MOVE_FLAGS == GEN_4),
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_MegaDrain,
        },

    [MOVE_LEECH_SEED] =
        {
            .name = COMPOUND_STRING("LEECH SEED"),
            .description = COMPOUND_STRING(
                "Plants a seed on the foe to\n"
                "steal HP on every turn."),
            .effect = EFFECT_LEECH_SEED,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS : CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_LEECH_SEED,
            .contestComboMoves = {COMBO_STARTER_GROWTH, COMBO_STARTER_WORRY_SEED, COMBO_STARTER_ROTOTILLER},
            .battleAnimScript = gBattleAnimMove_LeechSeed,
            .validApprenticeMove = TRUE,
        },

    [MOVE_RAZOR_LEAF] =
        {
            .name = COMPOUND_STRING("RAZOR LEAF"),
            .description = COMPOUND_STRING(
                "Cuts enemies with leaves.\n"
                "High critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = 55,
            .type = TYPE_GRASS,
            .accuracy = 95,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 25,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .slicingMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_RazorLeaf,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SOLAR_BEAM] =
        {
            .name = COMPOUND_STRING("SOLAR BEAM"),
            .description = COMPOUND_STRING(
                "Absorbs light in one turn,\n"
                "then attacks next turn."),
            .effect = EFFECT_SOLAR_BEAM,
            .power = 120,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .argument.twoTurnAttack = { .stringId =  STRINGID_PKMNTOOKSUNLIGHT, .weather = B_WEATHER_SUN },
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH, COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_SolarBeam,
            .validApprenticeMove = TRUE,
        },

    [MOVE_POISON_POWDER] =
        {
            .name = COMPOUND_STRING("POISON POWDER"),
            .description = COMPOUND_STRING(
                "Scatters a toxic powder\n"
                "that may poison the foe."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_POISON,
            .accuracy = 75,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_POISON },
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .magicCoatAffected = TRUE,
            .powderMove = TRUE,
            .contestEffect = CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_POISON_POWDER,
            .contestComboMoves = {COMBO_STARTER_SWEET_SCENT},
            .battleAnimScript = gBattleAnimMove_PoisonPowder,
            .validApprenticeMove = TRUE,
        },

    [MOVE_STUN_SPORE] =
        {
            .name = COMPOUND_STRING("STUN SPORE"),
            .description = COMPOUND_STRING(
                "Scatters a powder that may\n"
                "paralyze the foe."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 75,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .magicCoatAffected = TRUE,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_PARALYSIS },
            .powderMove = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SWEET_SCENT},
            .battleAnimScript = gBattleAnimMove_StunSpore,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SLEEP_POWDER] =
        {
            .name = COMPOUND_STRING("SLEEP POWDER"),
            .description = COMPOUND_STRING(
                "Scatters a powder that may\n"
                "cause the foe to sleep."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 75,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_SLEEP },
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .magicCoatAffected = TRUE,
            .powderMove = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_SLEEP_POWDER,
            .contestComboMoves = {COMBO_STARTER_SWEET_SCENT},
            .battleAnimScript = gBattleAnimMove_SleepPowder,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PETAL_DANCE] =
        {
            .name = COMPOUND_STRING("PETAL DANCE"),
            .description = COMPOUND_STRING(
                "A rampage of 2 to 3 turns\n"
                "that confuses the user."),
            #if B_UPDATED_MOVE_DATA >= GEN_5
                .power = 120,
            #elif B_UPDATED_MOVE_DATA == GEN_4
                .power = 90,
            #else
                .power = 70,
            #endif
            .effect = EFFECT_HIT,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_5 ? 10 : 20,
            .target = TARGET_RANDOM,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .makesContact = TRUE,
            .danceMove = TRUE,
            .instructBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_THRASH,
                .self = TRUE,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_USER_MORE_EASILY_STARTLED : CONTEST_EFFECT_JAMS_OTHERS_BUT_MISS_ONE_TURN,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_PetalDance,
            .validApprenticeMove = TRUE,
        },

    [MOVE_STRING_SHOT] =
        {
            .name = COMPOUND_STRING("STRING SHOT"),
            .description = COMPOUND_STRING(
                "Binds the foe with string\n"
                "to reduce its Speed."),
            .effect = B_UPDATED_MOVE_DATA >= GEN_6 ? EFFECT_SPEED_DOWN_2 : EFFECT_SPEED_DOWN,
            .power = 0,
            .type = TYPE_BUG,
            .accuracy = 95,
            .pp = 40,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_STRING_SHOT,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_StringShot,
        },

    [MOVE_DRAGON_RAGE] =
        {
            .name = COMPOUND_STRING("DRAGON RAGE"),
            .description = COMPOUND_STRING(
                "Launches shock waves that\n"
                "always inflict 40 HP damage."),
            .effect = EFFECT_FIXED_HP_DAMAGE,
            .power = 1,
            .type = TYPE_DRAGON,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_4) || (B_UPDATED_MOVE_FLAGS < GEN_3),
            .argument = { .fixedDamage = 40 },
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_BETTER_WHEN_LATER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_DRAGON_RAGE,
            .contestComboMoves = {COMBO_STARTER_DRAGON_BREATH, COMBO_STARTER_DRAGON_DANCE, COMBO_STARTER_DRAGON_RUSH, COMBO_STARTER_DRAGON_TAIL},
            .battleAnimScript = gBattleAnimMove_DragonRage,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FIRE_SPIN] =
        {
            .name = COMPOUND_STRING("FIRE SPIN"),
            .description = COMPOUND_STRING(
                "Traps the foe in a ring of\n"
                "fire for "BINDING_TURNS" turns."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_5 ? 35 : 15,
            .type = TYPE_FIRE,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 85 : 70,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_WRAP,
                .multistring.wrapped = B_MSG_WRAPPED_FIRE_SPIN,
            }),
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_FireSpin,
            .validApprenticeMove = TRUE,
        },

    [MOVE_THUNDER_SHOCK] =
        {
            .name = COMPOUND_STRING("THUNDER SHOCK"),
            .description = COMPOUND_STRING(
                "An electrical attack that\n"
                "may paralyze the foe."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_ThunderShock,
        },

    [MOVE_THUNDERBOLT] =
        {
            .name = COMPOUND_STRING("THUNDERBOLT"),
            .description = COMPOUND_STRING(
                "A strong electrical attack\n"
                "that may paralyze the foe."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 90 : 95,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_Thunderbolt,
            .validApprenticeMove = TRUE,
        },

    [MOVE_THUNDER_WAVE] =
        {
            .name = COMPOUND_STRING("THUNDER WAVE"),
            .description = COMPOUND_STRING(
                "A weak jolt of electricity\n"
                "that paralyzes the foe."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_ELECTRIC,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_7 ? 90 : 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_PARALYSIS },
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS : CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_THUNDER_WAVE,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_ThunderWave,
            .validApprenticeMove = TRUE,
        },

    [MOVE_THUNDER] =
        {
            .name = COMPOUND_STRING("THUNDER"),
            .description = COMPOUND_STRING(
                "A lightning attack that may\n"
                "cause paralysis."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 110 : 120,
            .type = TYPE_ELECTRIC,
            .accuracy = 70,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .damagesAirborne = B_UPDATED_MOVE_FLAGS >= GEN_2,
            .alwaysHitsInRain = TRUE,
            .accuracy50InSun = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 30 : 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED : CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE, COMBO_STARTER_LOCK_ON, COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Thunder,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ROCK_THROW] =
        {
            .name = COMPOUND_STRING("ROCK THROW"),
            .description = COMPOUND_STRING(
                "Throws small rocks to\n"
                "strike the foe."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = TYPE_ROCK,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_2 ? 90 : 65,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_ROCK_THROW,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RockThrow,
        },

    [MOVE_EARTHQUAKE] =
        {
            .name = COMPOUND_STRING("EARTHQUAKE"),
            .description = COMPOUND_STRING(
                "A powerful quake that\n"
                "hits all other POKéMON."),
            .effect = EFFECT_EARTHQUAKE,
            .power = 100,
            .type = TYPE_GROUND,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .damagesUnderground = B_UPDATED_MOVE_FLAGS >= GEN_2,
            .skyBattleBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_EARTHQUAKE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Earthquake,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DIG] =
        {
            .name = COMPOUND_STRING("DIG"),
            .description = COMPOUND_STRING(
                "Digs underground the first\n"
                "turn and strikes next turn."),
            .effect = EFFECT_SEMI_INVULNERABLE,
            #if B_UPDATED_MOVE_DATA >= GEN_4
                .power = 80,
            #elif B_UPDATED_MOVE_DATA >= GEN_2
                .power = 60,
            #else
                .power = 100,
            #endif
            .type = TYPE_GROUND,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .assistBanned = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .skyBattleBanned = TRUE,
            .argument.twoTurnAttack = { .stringId = STRINGID_PKMNDUGHOLE, .status = STATE_UNDERGROUND },
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Dig,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TOXIC] =
        {
            .name = COMPOUND_STRING("TOXIC"),
            .description = COMPOUND_STRING(
                "Poisons the foe with an\n"
                "intensifying toxin."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_POISON,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 90 : 85,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_TOXIC },
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .magicCoatAffected = TRUE,
            .alwaysHitsOnSameType = B_TOXIC_NEVER_MISS >= GEN_6,
            .contestEffect = CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_TOXIC,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Toxic,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CONFUSION] =
        {
            .name = COMPOUND_STRING("CONFUSION"),
            .description = COMPOUND_STRING(
                "A psychic attack that may\n"
                "cause confusion."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_CONFUSION,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_CONFUSION,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND, COMBO_STARTER_KINESIS, COMBO_STARTER_PSYCHIC},
            .battleAnimScript = gBattleAnimMove_Confusion,
        },

    [MOVE_PSYCHIC] =
        {
            .name = COMPOUND_STRING("PSYCHIC"),
            .description = COMPOUND_STRING(
                "A powerful psychic attack\n"
                "that may lower Sp. Def."),
            .effect = EFFECT_HIT,
            .power = 90,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_DEF_MINUS_1,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 10 : 33,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_PSYCHIC,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND, COMBO_STARTER_CONFUSION, COMBO_STARTER_KINESIS},
            .battleAnimScript = gBattleAnimMove_Psychic,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HYPNOSIS] =
        {
            .name = COMPOUND_STRING("HYPNOSIS"),
            .description = COMPOUND_STRING(
                "A hypnotizing move that\n"
                "may induce sleep."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 60,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_SLEEP },
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_HYPNOSIS,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Hypnosis,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MEDITATE] =
        {
            .name = COMPOUND_STRING("MEDITATE"),
            .description = COMPOUND_STRING(
                "Meditates in a peaceful\n"
                "fashion to raise Attack."),
            .effect = EFFECT_ATTACK_UP,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 40,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND},
            .battleAnimScript = gBattleAnimMove_Meditate,
            .validApprenticeMove = TRUE,
        },

    [MOVE_AGILITY] =
        {
            .name = COMPOUND_STRING("AGILITY"),
            .description = COMPOUND_STRING(
                "Relaxes the body to sharply\n"
                "boost Speed."),
            .effect = EFFECT_SPEED_UP_2,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 30,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_EARLIER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_AGILITY,
            .contestComboMoves = {COMBO_STARTER_DOUBLE_TEAM},
            .battleAnimScript = gBattleAnimMove_Agility,
            .validApprenticeMove = TRUE,
        },

    [MOVE_QUICK_ATTACK] =
        {
            .name = COMPOUND_STRING("QUICK ATTACK"),
            .description = COMPOUND_STRING(
                "An extremely fast attack\n"
                "that always strikes first."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 1,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_EARLIER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_DOUBLE_TEAM},
            .battleAnimScript = gBattleAnimMove_QuickAttack,
            .validApprenticeMove = TRUE,
        },

    [MOVE_RAGE] =
        {
            .name = COMPOUND_STRING("RAGE"),
            .description = COMPOUND_STRING(
                "Raises the user's Attack\n"
                "every time it is hit."),
            .effect = EFFECT_HIT,
            .power = 20,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_RAGE,
            }),
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS : CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_RAGE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Rage,
        },

    [MOVE_TELEPORT] =
        {
            .name = COMPOUND_STRING("TELEPORT"),
            #if B_TELEPORT_BEHAVIOR >= GEN_8
            .description = COMPOUND_STRING(
                "Switches the user out last.\n"
                "Flees when used by wild {PKMN}."),
            #else
            .description = COMPOUND_STRING(
                "A psychic move for fleeing\n"
                "from battle instantly."),
            #endif
            .effect = EFFECT_TELEPORT,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = B_UPDATED_MOVE_DATA >= GEN_8 ? -6 : 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RECOVER_HP },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CONFUSION, COMBO_STARTER_DOUBLE_TEAM, COMBO_STARTER_KINESIS, COMBO_STARTER_PSYCHIC},
            .battleAnimScript = gBattleAnimMove_Teleport,
        },

    [MOVE_MIMIC] =
        {
            .name = COMPOUND_STRING("MIMIC"),
            .description = COMPOUND_STRING(
                "Copies last move used by the\n"
                "foe during one battle."),
            .effect = EFFECT_MIMIC,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_3 ? 0 : 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ACC_UP_1 },
            .ignoresSubstitute = TRUE,
            .mimicBanned = TRUE,
            .metronomeBanned = B_UPDATED_MOVE_FLAGS >= GEN_2,
            .copycatBanned = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .encoreBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Mimic,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SCREECH] =
        {
            .name = COMPOUND_STRING("SCREECH"),
            .description = COMPOUND_STRING(
                "Emits a screech to sharply\n"
                "reduce the foe's Defense."),
            .effect = EFFECT_DEFENSE_DOWN_2,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 85,
            .pp = 40,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_1 },
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .magicCoatAffected = TRUE,
            .soundMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Screech,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DOUBLE_TEAM] =
        {
            .name = COMPOUND_STRING("DOUBLE TEAM"),
            .description = COMPOUND_STRING(
                "Creates illusory copies to\n"
                "raise evasiveness."),
            .effect = EFFECT_EVASION_UP,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 15,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_DOUBLE_TEAM,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_DoubleTeam,
            .validApprenticeMove = TRUE,
        },

    [MOVE_RECOVER] =
        {
            .name = COMPOUND_STRING("RECOVER"),
            .description = COMPOUND_STRING(
                "Recovers up to half the\n"
                "user's maximum HP."),
            #if B_UPDATED_MOVE_DATA >= GEN_9
                .pp = 5,
            #elif B_UPDATED_MOVE_DATA >= GEN_4
                .pp = 10,
            #else
                .pp = 20,
            #endif
            .effect = EFFECT_RESTORE_HP,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .healingMove = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_SAME_TYPE : CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Recover,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HARDEN] =
        {
            .name = COMPOUND_STRING("HARDEN"),
            .description = COMPOUND_STRING(
                "Stiffens the body's \n"
                "muscles to raise Defense."),
            .effect = EFFECT_DEFENSE_UP,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 30,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_HARDEN,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Harden,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MINIMIZE] =
        {
            .name = COMPOUND_STRING("MINIMIZE"),
            .description = COMPOUND_STRING(
                "Minimizes the user's size to\n"
            #if B_MINIMIZE_EVASION >= GEN_5
                "sharply raise evasiveness."),
            #else
                "raise evasiveness."),
            #endif
            .effect = EFFECT_MINIMIZE,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = B_UPDATED_MOVE_DATA >= GEN_6 ? 10 : 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Minimize,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SMOKESCREEN] =
        {
            .name = COMPOUND_STRING("SMOKESCREEN"),
            .description = COMPOUND_STRING(
                "Lowers the foe's accuracy\n"
                "using smoke, ink, etc."),
            .effect = EFFECT_ACCURACY_DOWN,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_EVSN_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SMOG},
            .battleAnimScript = gBattleAnimMove_Smokescreen,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CONFUSE_RAY] =
        {
            .name = COMPOUND_STRING("CONFUSE RAY"),
            .description = COMPOUND_STRING(
                "A sinister ray that\n"
                "confuses the foe."),
            .effect = EFFECT_CONFUSE,
            .power = 0,
            .type = TYPE_GHOST,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_ConfuseRay,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WITHDRAW] =
        {
            .name = COMPOUND_STRING("WITHDRAW"),
            .description = COMPOUND_STRING(
                "Withdraws the body into its\n"
                "hard shell to raise Defense."),
            .effect = EFFECT_DEFENSE_UP,
            .power = 0,
            .type = TYPE_WATER,
            .accuracy = 0,
            .pp = 40,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Withdraw,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DEFENSE_CURL] =
        {
            .name = COMPOUND_STRING("DEFENSE CURL"),
            .description = COMPOUND_STRING(
                "Curls up to conceal weak\n"
                "spots and raise Defense."),
            .effect = EFFECT_DEFENSE_CURL,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 40,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ACC_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_DEFENSE_CURL,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_DefenseCurl,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BARRIER] =
        {
            .name = COMPOUND_STRING("BARRIER"),
            .description = COMPOUND_STRING(
                "Creates a barrier that\n"
                "sharply raises Defense."),
            .effect = EFFECT_DEFENSE_UP_2,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = B_UPDATED_MOVE_DATA >= GEN_6 ? 20 : 30,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Barrier,
            .validApprenticeMove = TRUE,
        },

    [MOVE_LIGHT_SCREEN] =
        {
            .name = COMPOUND_STRING("LIGHT SCREEN"),
            .description = COMPOUND_STRING(
                "Wall of light cuts special\n"
                "damage for 5 turns."),
            .effect = EFFECT_LIGHT_SCREEN,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 30,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND},
            .battleAnimScript = gBattleAnimMove_LightScreen,
            .validApprenticeMove = TRUE,
        },

    [MOVE_REFLECT] =
        {
            .name = COMPOUND_STRING("REFLECT"),
            .description = COMPOUND_STRING(
                "Wall of light cuts physical\n"
                "damage for 5 turns."),
            .effect = EFFECT_REFLECT,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND},
            .battleAnimScript = gBattleAnimMove_Reflect,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FOCUS_ENERGY] =
        {
            .name = COMPOUND_STRING("FOCUS ENERGY"),
            .description = COMPOUND_STRING(
                "Focuses power to raise the\n"
                "critical-hit ratio."),
            .effect = EFFECT_FOCUS_ENERGY,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 30,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ACC_UP_1 },
            .argument = { .status = VOLATILE_FOCUS_ENERGY },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_FOCUS_ENERGY,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FocusEnergy,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BIDE] =
        {
            .name = COMPOUND_STRING("BIDE"),
            .description = COMPOUND_STRING(
                "Endures attack for 2\n"
                "turns to retaliate double."),
            .effect = EFFECT_BIDE,
            .power = 1,
            .type = TYPE_NORMAL,
            #if B_UPDATED_MOVE_DATA >= GEN_4
                .accuracy = 0,
                .priority = 1,
            #elif B_UPDATED_MOVE_DATA >= GEN_2
                .accuracy = 100,
                .priority = 0,
            #else
                .accuracy = 0,
                .priority = 0,
            #endif
            .pp = 10,
            .target = TARGET_USER,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_NEXT_APPEAL_LATER : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Bide,
        },

    [MOVE_METRONOME] =
        {
            .name = COMPOUND_STRING("METRONOME"),
            .description = COMPOUND_STRING(
                "Waggles a finger to use any\n"
                "Pokémon move at random."),
            .effect = EFFECT_METRONOME,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_DEPENDS,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .mimicBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .sleepTalkBanned = B_UPDATED_MOVE_FLAGS >= GEN_3,
            .instructBanned = TRUE,
            .encoreBanned = (B_UPDATED_MOVE_FLAGS >= GEN_7 || B_UPDATED_MOVE_FLAGS < GEN_3),
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Metronome,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MIRROR_MOVE] =
        {
            .name = COMPOUND_STRING("MIRROR MOVE"),
            .description = COMPOUND_STRING(
                "Counters the foe's attack\n"
                "with the same move."),
            .effect = EFFECT_MIRROR_MOVE,
            .power = 0,
            .type = TYPE_FLYING,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_DEPENDS,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_2 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .mimicBanned = TRUE,
            .metronomeBanned = B_UPDATED_MOVE_FLAGS >= GEN_4,
            .copycatBanned = TRUE,
            .sleepTalkBanned = B_UPDATED_MOVE_FLAGS >= GEN_3,
            .instructBanned = TRUE,
            .encoreBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MirrorMove,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SELF_DESTRUCT] =
        {
            .name = COMPOUND_STRING("SELF-DESTRUCT"),
            .description = COMPOUND_STRING(
                "Inflicts severe damage but\n"
                "makes the user faint."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_2 ? 200 : 130,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .explosion = TRUE,
            .parentalBondBanned = TRUE,
            .dampBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_GREAT_APPEAL_BUT_NO_MORE_MOVES,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_MEAN_LOOK, COMBO_STARTER_BLOCK},
            .battleAnimScript = gBattleAnimMove_SelfDestruct,
            .validApprenticeMove = TRUE,
        },

    [MOVE_EGG_BOMB] =
        {
            .name = COMPOUND_STRING("EGG BOMB"),
            .description = COMPOUND_STRING(
                "An egg is forcibly hurled at\n"
                "the foe."),
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_NORMAL,
            .accuracy = 75,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .ballisticMove = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SOFT_BOILED},
            .battleAnimScript = gBattleAnimMove_EggBomb,
            .validApprenticeMove = TRUE,
        },

    [MOVE_LICK] =
        {
            .name = COMPOUND_STRING("LICK"),
            .description = COMPOUND_STRING(
                "Licks with a long tongue to\n"
                "injure. May also paralyze."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 30 : 20,
            .type = TYPE_GHOST,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Lick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SMOG] =
        {
            .name = COMPOUND_STRING("SMOG"),
            .description = COMPOUND_STRING(
                "An exhaust-gas attack\n"
                "that may also poison."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 30 : 20,
            .type = TYPE_POISON,
            .accuracy = 70,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_POISON,
                .chance = 40,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_SMOG,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Smog,
        },

    [MOVE_SLUDGE] =
        {
            .name = COMPOUND_STRING("SLUDGE"),
            .description = COMPOUND_STRING(
                "Sludge is hurled to inflict\n"
                "damage. May also poison."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_POISON,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_POISON,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 30 : 40,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_SLUDGE,
            .contestComboMoves = {COMBO_STARTER_SLUDGE_BOMB},
            .battleAnimScript = gBattleAnimMove_Sludge,
        },

    [MOVE_FIRE_BLAST] =
        {
            .name = COMPOUND_STRING("FIRE BLAST"),
            .description = COMPOUND_STRING(
                "Incinerates everything it\n"
                "strikes. May cause a burn."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 110 : 120,
            .type = TYPE_FIRE,
            .accuracy = 85,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 10 : 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_FireBlast,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WATERFALL] =
        {
            .name = COMPOUND_STRING("WATERFALL"),
            .description = COMPOUND_STRING(
                "Charges with speed to climb\n"
                "waterfalls. May flinch."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            #if B_UPDATED_MOVE_DATA >= GEN_4
                .additionalEffects = ADDITIONAL_EFFECTS({
                    .moveEffect = MOVE_EFFECT_FLINCH,
                    .chance = 20,
                }),
            #endif
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Waterfall,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CLAMP] =
        {
            .name = COMPOUND_STRING("CLAMP"),
            .description = COMPOUND_STRING(
                "Traps and squeezes the\n"
                "foe for "BINDING_TURNS" turns."),
            .effect = EFFECT_HIT,
            .power = 35,
            .type = TYPE_WATER,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 85 : 75,
            .pp = B_UPDATED_MOVE_DATA >= GEN_5 ? 15 : 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_WRAP,
                .multistring.wrapped = B_MSG_WRAPPED_CLAMP,
            }),
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Clamp,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SWIFT] =
        {
            .name = COMPOUND_STRING("SWIFT"),
            .description = COMPOUND_STRING(
                "Sprays star-shaped rays\n"
                "that never miss."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Swift,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SKULL_BASH] =
        {
            .name = COMPOUND_STRING("SKULL BASH"),
            .description = COMPOUND_STRING(
                "Tucks in the head, then\n"
                "attacks on the next turn."),
            .effect = EFFECT_TWO_TURNS_ATTACK,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 130 : 100,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_6 ? 10 : 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .argument.twoTurnAttack = { .stringId = STRINGID_PKMNLOWEREDHEAD },
            #if B_UPDATED_MOVE_DATA >= GEN_2
                .additionalEffects = ADDITIONAL_EFFECTS({
                    .moveEffect = MOVE_EFFECT_DEF_PLUS_1,
                    .self = TRUE,
                    .onChargeTurnOnly = TRUE,
                }),
            #endif
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SkullBash,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SPIKE_CANNON] =
        {
            .name = COMPOUND_STRING("SPIKE CANNON"),
            .description = COMPOUND_STRING(
                "Launches sharp spikes that\n"
                "strike 2 to 5 times."),
            .effect = EFFECT_HIT,
            .power = 20,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SpikeCannon,
        },

    [MOVE_CONSTRICT] =
        {
            .name = COMPOUND_STRING("CONSTRICT"),
            .description = COMPOUND_STRING(
                "Constricts to inflict pain.\n"
                "May lower Speed."),
            .effect = EFFECT_HIT,
            .power = 10,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 35,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_MINUS_1,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 10 : 33,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS : CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Constrict,
        },

    [MOVE_AMNESIA] =
        {
            .name = COMPOUND_STRING("AMNESIA"),
            .description = COMPOUND_STRING(
                "Forgets about something\n"
                "and sharply raises Sp. Def."),
            .effect = EFFECT_SPECIAL_DEFENSE_UP_2,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE : CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_AMNESIA,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Amnesia,
            .validApprenticeMove = TRUE,
        },

    [MOVE_KINESIS] =
        {
            .name = COMPOUND_STRING("KINESIS"),
            .description = COMPOUND_STRING(
                "Distracts the foe.\n"
                "May lower accuracy."),
            .effect = EFFECT_ACCURACY_DOWN,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 80,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_EVSN_UP_1 },
            .magicCoatAffected = B_UPDATED_MOVE_FLAGS >= GEN_4,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_KINESIS,
            .contestComboMoves = {COMBO_STARTER_CONFUSION, COMBO_STARTER_PSYCHIC},
            .battleAnimScript = gBattleAnimMove_Kinesis,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SOFT_BOILED] =
        {
            .name = COMPOUND_STRING("SOFT-BOILED"),
            .description = COMPOUND_STRING(
                "Recovers up to half the\n"
                "user's maximum HP."),
            .effect = EFFECT_SOFTBOILED,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = B_UPDATED_MOVE_DATA >= GEN_9 ? 5 : 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .healingMove = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_FIRST : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_SOFT_BOILED,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SoftBoiled,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HIGH_JUMP_KICK] =
        {
            .name = COMPOUND_STRING("HIGH JUMP KICK"),
            .description = COMPOUND_STRING(
                "A jumping knee kick. If it\n"
                "misses, the user is hurt."),
            #if B_UPDATED_MOVE_DATA >= GEN_5
                .power = 130,
            #elif B_UPDATED_MOVE_DATA == GEN_4
                .power = 100,
            #else
                .power = 85,
            #endif
            .effect = EFFECT_RECOIL_IF_MISS,
            .type = TYPE_FIGHTING,
            .accuracy = 90,
            .pp = B_UPDATED_MOVE_DATA >= GEN_5 ? 10 : 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .gravityBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_MIND_READER},
            .battleAnimScript = gBattleAnimMove_HighJumpKick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_GLARE] =
        {
            .name = COMPOUND_STRING("GLARE"),
            .description = COMPOUND_STRING(
                "Intimidates and frightens\n"
                "the foe into paralysis."),
            #if B_UPDATED_MOVE_DATA >= GEN_6
                .accuracy = 100,
            #elif B_UPDATED_MOVE_DATA == GEN_5
                .accuracy = 90,
            #else
                .accuracy = 75,
            #endif
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_NORMAL,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_PARALYSIS },
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_SAME_TYPE : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_GLARE,
            .contestComboMoves = {COMBO_STARTER_LEER},
            .battleAnimScript = gBattleAnimMove_Glare,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DREAM_EATER] =
        {
            .name = COMPOUND_STRING("DREAM EATER"),
            .description = COMPOUND_STRING(
                "Takes one half the damage\n"
                "inflicted on a sleeping foe."),
            .effect = EFFECT_DREAM_EATER,
            .power = 100,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .absorbPercentage = 50 },
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND, COMBO_STARTER_HYPNOSIS, COMBO_STARTER_LOVELY_KISS, COMBO_STARTER_SPORE, COMBO_STARTER_SING, COMBO_STARTER_YAWN, COMBO_STARTER_DARK_VOID, COMBO_STARTER_GRASS_WHISTLE, COMBO_STARTER_SLEEP_POWDER},
            .battleAnimScript = gBattleAnimMove_DreamEater,
            .validApprenticeMove = TRUE,
        },

    [MOVE_POISON_GAS] =
        {
            .name = COMPOUND_STRING("POISON GAS"),
            .description = COMPOUND_STRING(
            #if B_UPDATED_MOVE_DATA >= GEN_5
                "Envelops the foes in a toxic\n"
            #else
                "Envelops the foe in a toxic\n"
            #endif
                "gas that may poison."),
            #if B_UPDATED_MOVE_DATA >= GEN_6
                .accuracy = 90,
            #elif B_UPDATED_MOVE_DATA == GEN_5
                .accuracy = 80,
            #else
                .accuracy = 55,
            #endif
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_POISON,
            .pp = 40,
            .target = B_UPDATED_MOVE_DATA >= GEN_5 ? TARGET_BOTH : TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_POISON },
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION : CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_POISON_GAS,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PoisonGas,
        },

    [MOVE_BARRAGE] =
        {
            .name = COMPOUND_STRING("BARRAGE"),
            .description = COMPOUND_STRING(
                "Hurls round objects at the\n"
                "foe 2 to 5 times."),
            .effect = EFFECT_HIT,
            .power = 15,
            .type = TYPE_NORMAL,
            .accuracy = 85,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .ballisticMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Barrage,
        },

    [MOVE_LEECH_LIFE] =
        {
            .name = COMPOUND_STRING("LEECH LIFE"),
            .description = COMPOUND_STRING(
                "Attack that steals half\n"
                "the damage inflicted."),
            .effect = EFFECT_ABSORB,
            .power = 60,
            .type = TYPE_BUG,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .absorbPercentage = 50 },
            .makesContact = TRUE,
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_3 || B_UPDATED_MOVE_FLAGS == GEN_4),
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONE : CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LeechLife,
        },

    [MOVE_LOVELY_KISS] =
        {
            .name = COMPOUND_STRING("LOVELY KISS"),
            .description = COMPOUND_STRING(
                "Demands a kiss with a scary\n"
                "face that induces sleep."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 75,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_SLEEP },
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS, //C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUICKLY_GROW_BORED :
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_LOVELY_KISS,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LovelyKiss,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TRANSFORM] =
        {
            .name = COMPOUND_STRING("TRANSFORM"),
            .description = COMPOUND_STRING(
                "Alters the user's cells to\n"
                "become a copy of the foe."),
            .effect = EFFECT_TRANSFORM,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RECOVER_HP },
            .ignoresProtect = TRUE,
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS < GEN_5,
            .mirrorMoveBanned = TRUE,
            .mimicBanned = TRUE,
            .metronomeBanned = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .copycatBanned = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .instructBanned = TRUE,
            .encoreBanned = TRUE,
            .assistBanned = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Transform,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BUBBLE] =
        {
            .name = COMPOUND_STRING("BUBBLE"),
            .description = COMPOUND_STRING(
                "Attack using bubbles.\n"
                "May lower the foe's Speed."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 40 : 20,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_MINUS_1,
                .chance = B_UPDATED_MOVE_DATA >= GEN_2 ? 10 : 33,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Bubble,
        },

    [MOVE_DIZZY_PUNCH] =
        {
            .name = COMPOUND_STRING("DIZZY PUNCH"),
            #if B_UPDATED_MOVE_DATA >= GEN_2
                .description = COMPOUND_STRING(
                    "A rhythmic punch that may\n"
                    "confuse the target."),
            #else
                .description = COMPOUND_STRING(
                    "The target is hit with\n"
                    "rhythmic punches."),
            #endif
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            #if B_UPDATED_MOVE_DATA >= GEN_2
                .additionalEffects = ADDITIONAL_EFFECTS({
                    .moveEffect = MOVE_EFFECT_CONFUSION,
                    .chance = 20,
                }),
            #endif
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_DizzyPunch,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SPORE] =
        {
            .name = COMPOUND_STRING("SPORE"),
            .description = COMPOUND_STRING(
                "Scatters a cloud of spores\n"
                "that always induce sleep."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_SLEEP },
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .magicCoatAffected = TRUE,
            .powderMove = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_SPORE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Spore,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FLASH] =
        {
            .name = COMPOUND_STRING("FLASH"),
            .description = COMPOUND_STRING(
                "Looses a powerful blast of\n"
                "light that cuts accuracy."),
            .effect = EFFECT_ACCURACY_DOWN,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_4 ? 100 : 70,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_EVSN_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Flash,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PSYWAVE] =
        {
            .name = COMPOUND_STRING("PSYWAVE"),
            .description = COMPOUND_STRING(
                "Attacks with a psychic\n"
                "wave of varying intensity."),
            .effect = EFFECT_PSYWAVE,
            .power = 1,
            .type = TYPE_PSYCHIC,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_6 ? 100 : 80,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND},
            .battleAnimScript = gBattleAnimMove_Psywave,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SPLASH] =
        {
            .name = COMPOUND_STRING("SPLASH"),
            .description = COMPOUND_STRING(
                "It's just a splash...\n"
                "Has no effect whatsoever."),
            .effect = EFFECT_DO_NOTHING,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 40,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_3 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .gravityBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_LAST, //C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUICKLY_GROW_BORED :
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Splash,
        },

    [MOVE_CRABHAMMER] =
        {
            .name = COMPOUND_STRING("CRABHAMMER"),
            .description = COMPOUND_STRING(
                "Hammers with a pincer. Has a\n"
                "high critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 100 : 90,
            .type = TYPE_WATER,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 90 : 85,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE, COMBO_STARTER_SWORDS_DANCE},
            .battleAnimScript = gBattleAnimMove_Crabhammer,
            .validApprenticeMove = TRUE,
        },

    [MOVE_EXPLOSION] =
        {
            .name = COMPOUND_STRING("EXPLOSION"),
            .description = COMPOUND_STRING(
                "Inflicts severe damage but\n"
                "makes the user faint."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_2 ? 250 : 170,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .explosion = TRUE,
            .parentalBondBanned = TRUE,
            .dampBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_GREAT_APPEAL_BUT_NO_MORE_MOVES,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_MEAN_LOOK, COMBO_STARTER_BLOCK},
            .battleAnimScript = gBattleAnimMove_Explosion,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FURY_SWIPES] =
        {
            .name = COMPOUND_STRING("FURY SWIPES"),
            .description = COMPOUND_STRING(
                "Rakes the foe with sharp\n"
                "claws, etc., 2 to 5 times."),
            .effect = EFFECT_HIT,
            .power = 18,
            .type = TYPE_NORMAL,
            .accuracy = 80,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SCRATCH},
            .battleAnimScript = gBattleAnimMove_FurySwipes,
        },

    [MOVE_BONEMERANG] =
        {
            .name = COMPOUND_STRING("BONEMERANG"),
            .description = COMPOUND_STRING(
                "Throws a bone boomerang\n"
                "that strikes twice."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = TYPE_GROUND,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .strikeCount = 2,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_BONEMERANG,
            .contestComboMoves = {COMBO_STARTER_BONE_CLUB, COMBO_STARTER_BONE_RUSH, COMBO_STARTER_SHADOW_BONE},
            .battleAnimScript = gBattleAnimMove_Bonemerang,
            .validApprenticeMove = TRUE,
        },

    [MOVE_REST] =
        {
            .name = COMPOUND_STRING("REST"),
            .description = COMPOUND_STRING(
                "The user sleeps for 2 turns,\n"
                "restoring HP and status."),
            .effect = EFFECT_REST,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = B_UPDATED_MOVE_DATA >= GEN_9 ? 5 : 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .healingMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_REST,
            .contestComboMoves = {COMBO_STARTER_BELLY_DRUM, COMBO_STARTER_CHARM, COMBO_STARTER_YAWN},
            .battleAnimScript = gBattleAnimMove_Rest,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HYPER_FANG] =
        {
            .name = COMPOUND_STRING("HYPER FANG"),
            .description = COMPOUND_STRING(
                "Attacks with sharp fangs.\n"
                "May cause flinching."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_NORMAL,
            .accuracy = 90,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .bitingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HyperFang,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SHARPEN] =
        {
            .name = COMPOUND_STRING("SHARPEN"),
            .description = COMPOUND_STRING(
                "Reduces the polygon count\n"
                "and raises Attack."),
            .effect = EFFECT_ATTACK_UP,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 30,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Sharpen,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CONVERSION] =
        {
            .name = COMPOUND_STRING("CONVERSION"),
            .description = COMPOUND_STRING(
                "Changes the user's type\n"
            #if B_UPDATED_CONVERSION >= GEN_6
                "into first known move's type."),
            #else
                "into a known move's type."),
            #endif
            .effect = EFFECT_CONVERSION,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 30,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ALL_STATS_UP_1 },
            .snatchAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Conversion,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TRI_ATTACK] =
        {
            .name = COMPOUND_STRING("TRI ATTACK"),
            #if B_UPDATED_MOVE_DATA >= GEN_2
                .description = COMPOUND_STRING(
                    "Fires three types of beams.\n"
                    #if B_USE_FROSTBITE == TRUE
                        "May burn/para/frostbite."),
                    #else
                        "May burn/paralyze/freeze."),
                    #endif
            #else
                .description = COMPOUND_STRING(
                    "A triangular field of energy\n"
                    "is created and launched."),
            #endif
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            #if B_UPDATED_MOVE_DATA >= GEN_2
                .additionalEffects = ADDITIONAL_EFFECTS({
                    .moveEffect = MOVE_EFFECT_TRI_ATTACK,
                    .chance = 20,
                }),
            #endif
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_LOCK_ON},
            .battleAnimScript = gBattleAnimMove_TriAttack,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SUPER_FANG] =
        {
            .name = COMPOUND_STRING("SUPER FANG"),
            .description = COMPOUND_STRING(
                "Attacks with sharp fangs\n"
                "and cuts half the foe's HP."),
            .effect = EFFECT_FIXED_PERCENT_DAMAGE,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .damagePercentage = 50 },
            .makesContact = TRUE,
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_3 || B_UPDATED_MOVE_FLAGS == GEN_4),
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SCARY_FACE},
            .battleAnimScript = gBattleAnimMove_SuperFang,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SLASH] =
        {
            .name = COMPOUND_STRING("SLASH"),
            .description = COMPOUND_STRING(
                "Slashes with claws, etc. Has\n"
                "a high critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .slicingMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SCRATCH, COMBO_STARTER_SWORDS_DANCE},
            .battleAnimScript = gBattleAnimMove_Slash,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SUBSTITUTE] =
        {
            .name = COMPOUND_STRING("SUBSTITUTE"),
            .description = COMPOUND_STRING(
                "Creates a decoy using 1/4\n"
                "of the user's maximum HP."),
            .effect = EFFECT_SUBSTITUTE,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Substitute,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TRIPLE_KICK] =
        {
            .name = COMPOUND_STRING("TRIPLE KICK"),
            .description = COMPOUND_STRING(
                "Kicks the foe 3 times in a\n"
                "row with rising intensity."),
            .effect = EFFECT_TRIPLE_KICK,
            .power = 10,
            .type = TYPE_FIGHTING,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .strikeCount = 3,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_TripleKick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MIND_READER] =
        {
            .name = COMPOUND_STRING("MIND READER"),
            .description = COMPOUND_STRING(
                "Senses the foe's action to\n"
                "ensure the next move's hit."),
            .effect = EFFECT_LOCK_ON,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_4 ? 0 : 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_NEXT_APPEAL_EARLIER : CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_MIND_READER,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MindReader,
            .validApprenticeMove = TRUE,
        },

    [MOVE_NIGHTMARE] =
        {
            .name = COMPOUND_STRING("NIGHTMARE"),
            .description = COMPOUND_STRING(
                "Inflicts 1/4 damage on a\n"
                "sleeping foe every turn."),
            .effect = EFFECT_NIGHTMARE,
            .power = 0,
            .type = TYPE_GHOST,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_4 ? 100 : 0,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .ignoresProtect = B_UPDATED_MOVE_FLAGS < GEN_3,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_LOVELY_KISS, COMBO_STARTER_SPORE, COMBO_STARTER_SING, COMBO_STARTER_YAWN, COMBO_STARTER_HYPNOSIS, COMBO_STARTER_DARK_VOID, COMBO_STARTER_GRASS_WHISTLE, COMBO_STARTER_SLEEP_POWDER},
            .battleAnimScript = gBattleAnimMove_Nightmare,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FLAME_WHEEL] =
        {
            .name = COMPOUND_STRING("FLAME WHEEL"),
            .description = COMPOUND_STRING(
                "A fiery charge attack that\n"
                "may inflict a burn."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .thawsUser = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_FlameWheel,
        },

    [MOVE_SNORE] =
        {
            .name = COMPOUND_STRING("SNORE"),
            .description = COMPOUND_STRING(
                "A loud attack that can only\n"
                "be used asleep. May flinch."),
            .effect = EFFECT_SNORE,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 50 : 40,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .soundMove = TRUE,
            .metronomeBanned = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING, //C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUICKLY_GROW_BORED :
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_REST},
            .battleAnimScript = gBattleAnimMove_Snore,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FLAIL] =
        {
            .name = COMPOUND_STRING("FLAIL"),
            .description = COMPOUND_STRING(
                "Inflicts more damage when\n"
                "the user's HP is down."),
            .effect = EFFECT_FLAIL,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_LATER,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_ENDURE},
            .battleAnimScript = gBattleAnimMove_Flail,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CONVERSION_2] =
        {
            .name = COMPOUND_STRING("CONVERSION 2"),
            .description = COMPOUND_STRING(
                "Makes the user resistant\n"
                "to the last attack's type."),
            .effect = EFFECT_CONVERSION_2,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 30,
            .target = B_UPDATED_MOVE_DATA >= GEN_5 ? TARGET_SELECTED : TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RECOVER_HP },
            .ignoresProtect = TRUE,
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Conversion2,
            .validApprenticeMove = TRUE,
        },

    [MOVE_AEROBLAST] =
        {
            .name = COMPOUND_STRING("AEROBLAST"),
            .description = COMPOUND_STRING(
                "Launches a vacuumed blast.\n"
                "High critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_FLYING,
            .accuracy = 95,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .windMove = TRUE,
            .contestEffect = CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL, //C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_EXCITES_AUDIENCE_MORE_IF_LAST :
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Aeroblast,
            .validApprenticeMove = TRUE,
        },

    [MOVE_COTTON_SPORE] =
        {
            .name = COMPOUND_STRING("COTTON SPORE"),
            .description = COMPOUND_STRING(
            #if B_UPDATED_MOVE_DATA >= GEN_6
                "Spores cling to the foes,\n"
            #else
                "Spores cling to the foe,\n"
            #endif
                "sharply reducing Speed."),
            .effect = EFFECT_SPEED_DOWN_2,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 100 : 85,
            .pp = 40,
            .target = B_UPDATED_MOVE_DATA >= GEN_6 ? TARGET_BOTH : TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .magicCoatAffected = TRUE,
            .powderMove = TRUE,
            .contestEffect = CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_CottonSpore,
            .validApprenticeMove = TRUE,
        },

    [MOVE_REVERSAL] =
        {
            .name = COMPOUND_STRING("REVERSAL"),
            .description = COMPOUND_STRING(
                "Inflicts more damage when\n"
                "the user's HP is down."),
            .effect = EFFECT_FLAIL,
            .power = 1,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WHEN_LATER : CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_ENDURE},
            .battleAnimScript = gBattleAnimMove_Reversal,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PROTECT] =
        {
            .name = COMPOUND_STRING("PROTECT"),
            .description = sProtectDescription,
            .effect = EFFECT_PROTECT,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            #if B_UPDATED_MOVE_DATA >= GEN_5
                .priority = 4,
            #elif B_UPDATED_MOVE_DATA >= GEN_3
                .priority = 3,
            #else
                .priority = 2,
            #endif
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .protectMethod = PROTECT_NORMAL },
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_HARDEN},
            .battleAnimScript = gBattleAnimMove_Protect,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MACH_PUNCH] =
        {
            .name = COMPOUND_STRING("MACH PUNCH"),
            .description = COMPOUND_STRING(
                "A punch is thrown at wicked\n"
                "speed to strike first."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 1,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_EARLIER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MachPunch,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SCARY_FACE] =
        {
            .name = COMPOUND_STRING("SCARY FACE"),
            .description = COMPOUND_STRING(
                "Frightens with a scary face\n"
                "to sharply reduce Speed."),
            .effect = EFFECT_SPEED_DOWN_2,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 100 : 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_SCARY_FACE,
            .contestComboMoves = {COMBO_STARTER_LEER, COMBO_STARTER_RAGE},
            .battleAnimScript = gBattleAnimMove_ScaryFace,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BELLY_DRUM] =
        {
            .name = COMPOUND_STRING("BELLY DRUM"),
            .description = COMPOUND_STRING(
                "Maximizes Attack while\n"
                "sacrificing half of max HP."),
            .effect = EFFECT_BELLY_DRUM,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RECOVER_HP },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_USER_MORE_EASILY_STARTLED : CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_BELLY_DRUM,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_BellyDrum,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MUD_SLAP] =
        {
            .name = COMPOUND_STRING("MUD-SLAP"),
            .description = COMPOUND_STRING(
                "Hurls mud in the foe's face\n"
                "to reduce its accuracy."),
            .effect = EFFECT_HIT,
            .power = 20,
            .type = TYPE_GROUND,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ACC_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_MUD_SLAP,
            .contestComboMoves = {COMBO_STARTER_MUD_SPORT, COMBO_STARTER_SAND_ATTACK, COMBO_STARTER_SANDSTORM},
            .battleAnimScript = gBattleAnimMove_MudSlap,
            .validApprenticeMove = TRUE,
        },

    [MOVE_OCTAZOOKA] =
        {
            .name = COMPOUND_STRING("OCTAZOOKA"),
            .description = COMPOUND_STRING(
                "Fires a lump of ink to\n"
                "damage and cut accuracy."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_WATER,
            .accuracy = 85,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ballisticMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ACC_MINUS_1,
                .chance = 50,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_LOCK_ON, COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Octazooka,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ZAP_CANNON] =
        {
            .name = COMPOUND_STRING("ZAP CANNON"),
            .description = COMPOUND_STRING(
                "Powerful and sure to cause\n"
                "paralysis, but inaccurate."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_4 ? 120 : 100,
            .type = TYPE_ELECTRIC,
            .accuracy = 50,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ballisticMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 100,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE, COMBO_STARTER_LOCK_ON},
            .battleAnimScript = gBattleAnimMove_ZapCannon,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FORESIGHT] =
        {
            .name = COMPOUND_STRING("FORESIGHT"),
            .description = COMPOUND_STRING(
                "Negates the foe's efforts\n"
                "to heighten evasiveness."),
            .effect = EFFECT_FORESIGHT,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 0 : 100,
            .pp = 40,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_BOOST_CRITS },
            .magicCoatAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresSubstitute = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL : CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Foresight,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DESTINY_BOND] =
        {
            .name = COMPOUND_STRING("DESTINY BOND"),
            .description = COMPOUND_STRING(
                "If the user faints, the foe\n"
                "is also made to faint."),
            .effect = EFFECT_DESTINY_BOND,
            .power = 0,
            .type = TYPE_GHOST,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_FOLLOW_ME },
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_GREAT_APPEAL_BUT_NO_MORE_MOVES, //C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUICKLY_GROW_BORED :
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CURSE, COMBO_STARTER_ENDURE, COMBO_STARTER_MEAN_LOOK, COMBO_STARTER_ENCORE, COMBO_STARTER_TAUNT, COMBO_STARTER_TORMENT},
            .battleAnimScript = gBattleAnimMove_DestinyBond,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PERISH_SONG] =
        {
            .name = COMPOUND_STRING("PERISH SONG"),
            .description = COMPOUND_STRING(
                "Any Pokémon hearing this\n"
                "song faints in 3 turns."),
            .effect = EFFECT_PERISH_SONG,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_ALL_BATTLERS,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .soundMove = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS, //C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUICKLY_GROW_BORED :
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_MEAN_LOOK, COMBO_STARTER_SING, COMBO_STARTER_BLOCK},
            .battleAnimScript = gBattleAnimMove_PerishSong,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DETECT] =
        {
            .name = COMPOUND_STRING("DETECT"),
            .description = sProtectDescription,
            .effect = EFFECT_PROTECT,
            .power = 0,
            .type = TYPE_FIGHTING,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_USER,
            #if B_UPDATED_MOVE_DATA >= GEN_5
                .priority = 4,
            #elif B_UPDATED_MOVE_DATA >= GEN_3
                .priority = 3,
            #else
                .priority = 2,
            #endif
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .protectMethod = PROTECT_NORMAL },
            .zMove = { .effect = Z_EFFECT_EVSN_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_TAUNT},
            .battleAnimScript = gBattleAnimMove_Detect,
            .validApprenticeMove = TRUE,
        },

    [MOVE_LOCK_ON] =
        {
            .name = COMPOUND_STRING("LOCK-ON"),
            .description = COMPOUND_STRING(
                "Locks on to the foe to\n"
                "ensure the next move hits."),
            .effect = EFFECT_LOCK_ON,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_4 ? 0 : 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_NEXT_APPEAL_EARLIER : CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_LOCK_ON,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LockOn,
            .validApprenticeMove = TRUE,
        },

    [MOVE_GIGA_DRAIN] =
        {
            .name = COMPOUND_STRING("GIGA DRAIN"),
            .description = COMPOUND_STRING(
                "Attack that steals half\n"
                "the damage inflicted."),
            .effect = EFFECT_ABSORB,
            .power = B_UPDATED_MOVE_DATA >= GEN_5 ? 75 : 60,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .absorbPercentage = 50 },
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_3 || B_UPDATED_MOVE_FLAGS == GEN_4),
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_GigaDrain,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ENDURE] =
        {
            .name = COMPOUND_STRING("ENDURE"),
            .description = COMPOUND_STRING(
                "Endures any attack for\n"
                "1 turn, leaving at least 1HP."),
            .effect = EFFECT_ENDURE,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            #if B_UPDATED_MOVE_DATA >= GEN_5
                .priority = 4,
            #elif B_UPDATED_MOVE_DATA >= GEN_3
                .priority = 3,
            #else
                .priority = 2,
            #endif
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .protectMethod = PROTECT_NONE },
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_NEXT_APPEAL_LATER : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_ENDURE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Endure,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ROLLOUT] =
        {
            .name = COMPOUND_STRING("ROLLOUT"),
            .description = COMPOUND_STRING(
                "Attack lasting 5 turns\n"
                "with rising intensity."),
            .effect = EFFECT_ROLLOUT,
            .power = 30,
            .type = TYPE_ROCK,
            .accuracy = 90,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .instructBanned = TRUE,
            .parentalBondBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_DEFENSE_CURL, COMBO_STARTER_HARDEN},
            .battleAnimScript = gBattleAnimMove_Rollout,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FALSE_SWIPE] =
        {
            .name = COMPOUND_STRING("FALSE SWIPE"),
            .description = sFalseSwipeDescription,
            .effect = EFFECT_FALSE_SWIPE,
            .power = 40,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 40,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS, //C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUICKLY_GROW_BORED :
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SWORDS_DANCE},
            .battleAnimScript = gBattleAnimMove_FalseSwipe,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SWAGGER] =
        {
            .name = COMPOUND_STRING("SWAGGER"),
            .description = COMPOUND_STRING(
                "Confuses the foe, but also\n"
                "sharply raises its Attack."),
            .effect = EFFECT_SWAGGER,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_7 ? 85 : 90,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            //.ignoresSubstitute = TRUE, In Gen4+, the attack raise will no longer bypass Substitute. However, this is tricky to code
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS : CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Swagger,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MILK_DRINK] =
        {
            .name = COMPOUND_STRING("MILK DRINK"),
            .description = COMPOUND_STRING(
                "Recovers up to half the\n"
                "user's maximum HP."),
            .effect = EFFECT_SOFTBOILED,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = B_UPDATED_MOVE_DATA >= GEN_9 ? 5 : 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .healingMove = TRUE,
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_FIRST : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MilkDrink,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SPARK] =
        {
            .name = COMPOUND_STRING("SPARK"),
            .description = COMPOUND_STRING(
                "An electrified tackle that\n"
                "may paralyze the foe."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_Spark,
        },

    [MOVE_MEAN_LOOK] =
        {
            .name = COMPOUND_STRING("MEAN LOOK"),
            .description = COMPOUND_STRING(
                "Fixes the foe with a mean\n"
                "look that prevents escape."),
            .effect = EFFECT_MEAN_LOOK,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .ignoresProtect = (B_UPDATED_MOVE_FLAGS >= GEN_6) || (B_UPDATED_MOVE_FLAGS < GEN_3),
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_MEAN_LOOK,
            .contestComboMoves = {COMBO_STARTER_CURSE},
            .battleAnimScript = gBattleAnimMove_MeanLook,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ATTRACT] =
        {
            .name = COMPOUND_STRING("ATTRACT"),
            .description = COMPOUND_STRING(
                "Makes the opposite gender\n"
                "less likely to attack."),
            .effect = EFFECT_ATTRACT,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .magicCoatAffected = TRUE,
            .ignoresSubstitute = TRUE,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Attract,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SLEEP_TALK] =
        {
            .name = COMPOUND_STRING("SLEEP TALK"),
            .description = COMPOUND_STRING(
                "Uses an available move\n"
                "randomly while asleep."),
            .effect = EFFECT_SLEEP_TALK,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_DEPENDS,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_BOOST_CRITS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .mimicBanned = TRUE,
            .encoreBanned = (B_UPDATED_MOVE_FLAGS >= GEN_7 || B_UPDATED_MOVE_FLAGS < GEN_3),
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_REST},
            .battleAnimScript = gBattleAnimMove_SleepTalk,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HEAL_BELL] =
        {
            .name = COMPOUND_STRING("HEAL BELL"),
            .description = COMPOUND_STRING(
                "Chimes soothingly to heal\n"
                "all status abnormalities."),
            .effect = EFFECT_HEAL_BELL,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RECOVER_HP },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .soundMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE : CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_HEAL_BELL,
            .contestComboMoves = {COMBO_STARTER_LUCKY_CHANT},
            .battleAnimScript = gBattleAnimMove_HealBell,
            .validApprenticeMove = TRUE,
        },

    [MOVE_RETURN] =
        {
            .name = COMPOUND_STRING("RETURN"),
            .description = COMPOUND_STRING(
                "Attack that increases\n"
                "in power with friendship."),
            .effect = EFFECT_RETURN,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Return,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PRESENT] =
        {
            .name = COMPOUND_STRING("PRESENT"),
            .description = COMPOUND_STRING(
                "A gift in the form of a\n"
                "bomb. May restore HP."),
            .effect = EFFECT_PRESENT,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 90,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .ignoresKingsRock = (B_UPDATED_MOVE_FLAGS == GEN_3 || B_UPDATED_MOVE_FLAGS == GEN_4),
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CELEBRATE, COMBO_STARTER_COVET, COMBO_STARTER_HAPPY_HOUR, COMBO_STARTER_WISH},
            .battleAnimScript = gBattleAnimMove_Present,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FRUSTRATION] =
        {
            .name = COMPOUND_STRING("FRUSTRATION"),
            .description = COMPOUND_STRING(
                "Attack that is stronger\n"
                "if the Trainer is disliked."),
            .effect = EFFECT_FRUSTRATION,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MON : CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Frustration,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SAFEGUARD] =
        {
            .name = COMPOUND_STRING("SAFEGUARD"),
            .description = COMPOUND_STRING(
                "Protects allies from status\n"
                "problems for 5 turns."),
            .effect = EFFECT_SAFEGUARD,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 25,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Safeguard,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PAIN_SPLIT] =
        {
            .name = COMPOUND_STRING("PAIN SPLIT"),
            .description = COMPOUND_STRING(
                "Adds the user and foe's HP,\n"
                "then shares them equally."),
            .effect = EFFECT_PAIN_SPLIT,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_3 ? 0 : 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_ENDURE},
            .battleAnimScript = gBattleAnimMove_PainSplit,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SACRED_FIRE] =
        {
            .name = COMPOUND_STRING("SACRED FIRE"),
            .description = COMPOUND_STRING(
                "A mystical fire attack that\n"
                "may inflict a burn."),
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_FIRE,
            .accuracy = 95,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .thawsUser = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 50,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_LAST : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_SacredFire,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DYNAMIC_PUNCH] =
        {
            .name = COMPOUND_STRING("DYNAMIC PUNCH"),
            .description = COMPOUND_STRING(
                "Powerful and sure to cause\n"
                "confusion, but inaccurate."),
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_FIGHTING,
            .accuracy = 50,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_CONFUSION,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY, COMBO_STARTER_MIND_READER},
            .battleAnimScript = gBattleAnimMove_DynamicPunch,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BATON_PASS] =
        {
            .name = COMPOUND_STRING("BATON PASS"),
            .description = COMPOUND_STRING(
                "Switches out the user while\n"
                "keeping effects in play."),
            .effect = EFFECT_BATON_PASS,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 40,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WITH_GOOD_CONDITION : CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_AGILITY, COMBO_STARTER_AMNESIA, COMBO_STARTER_HONE_CLAWS, COMBO_STARTER_CALM_MIND, COMBO_STARTER_NASTY_PLOT, COMBO_STARTER_ROCK_POLISH},
            .battleAnimScript = gBattleAnimMove_BatonPass,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ENCORE] =
        {
            .name = COMPOUND_STRING("ENCORE"),
            .description = COMPOUND_STRING(
                "Makes the foe repeat its\n"
                "last move over 3 turns."),
            .effect = EFFECT_ENCORE,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .magicCoatAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .encoreBanned = TRUE,
            .ignoresSubstitute = TRUE,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_ENCORE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Encore,
            .validApprenticeMove = TRUE,
        },

    [MOVE_RAPID_SPIN] =
        {
            .name = COMPOUND_STRING("RAPID SPIN"),
            .description = COMPOUND_STRING(
                "User spins and removes some\n"
            #if B_SPEED_BUFFING_RAPID_SPIN >= GEN_8
                "effects, while upping speed."),
            #else
                "effects."),
            #endif
            .effect = EFFECT_RAPID_SPIN,
            .power = B_UPDATED_MOVE_DATA >= GEN_8 ? 50 : 20,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 40,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            #if B_SPEED_BUFFING_RAPID_SPIN >= GEN_8
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_PLUS_1,
                .self = TRUE,
                .chance = 100,
            }),
            #endif
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RapidSpin,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SWEET_SCENT] =
        {
            .name = COMPOUND_STRING("SWEET SCENT"),
            .description = COMPOUND_STRING(
            #if B_UPDATED_MOVE_DATA >= GEN_6
                "Allures the foes to harshly\n"
                "reduce evasiveness."),
            #else
                "Allures the foes to reduce\n"
                "evasiveness."),
            #endif
            .effect = B_UPDATED_MOVE_DATA >= GEN_6 ? EFFECT_EVASION_DOWN_2 : EFFECT_EVASION_DOWN,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ACC_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_SWEET_SCENT,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SweetScent,
            .validApprenticeMove = TRUE,
        },

    [MOVE_VITAL_THROW] =
        {
            .name = COMPOUND_STRING("VITAL THROW"),
            .description = COMPOUND_STRING(
                "Makes the user's move last,\n"
                "but it never misses."),
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_FIGHTING,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = -1,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_LAST : CONTEST_EFFECT_NEXT_APPEAL_LATER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FAKE_OUT, COMBO_STARTER_ENTRAINMENT, COMBO_STARTER_PLAY_NICE},
            .battleAnimScript = gBattleAnimMove_VitalThrow,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MORNING_SUN] =
        {
            .name = COMPOUND_STRING("MORNING SUN"),
            .description = COMPOUND_STRING(
                "Restores HP. The amount\n"
                "varies with the weather."),
            .effect = EFFECT_MORNING_SUN,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .healingMove = TRUE,
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_MorningSun,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SYNTHESIS] =
        {
            .name = COMPOUND_STRING("SYNTHESIS"),
            .description = COMPOUND_STRING(
                "Restores HP. The amount\n"
                "varies with the weather."),
            .effect = EFFECT_SYNTHESIS,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .healingMove = TRUE,
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_Synthesis,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HIDDEN_POWER] =
        {
            .name = COMPOUND_STRING("HIDDEN POWER"),
            .description = COMPOUND_STRING(
            #if B_HIDDEN_POWER_DMG >= GEN_6
                "The type varies\n"
                "with the user."),
            #else
                "The type and effectiveness\n"
                "vary with the user."),
            #endif
            .power = B_HIDDEN_POWER_DMG >= GEN_6 ? 60 : 1,
            .effect = EFFECT_HIDDEN_POWER,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HiddenPower,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CROSS_CHOP] =
        {
            .name = COMPOUND_STRING("CROSS CHOP"),
            .description = COMPOUND_STRING(
                "A double-chopping attack.\n"
                "High critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_FIGHTING,
            .accuracy = 80,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_CrossChop,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TWISTER] =
        {
            .name = COMPOUND_STRING("TWISTER"),
            .description = COMPOUND_STRING(
                "Whips up a vicious twister\n"
                "to tear at foes. May flinch."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_DRAGON,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .damagesAirborneDoubleDamage = TRUE,
            .windMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 20,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Twister,
        },

    [MOVE_RAIN_DANCE] =
        {
            .name = COMPOUND_STRING("RAIN DANCE"),
            .description = COMPOUND_STRING(
                "Boosts the power of Water-\n"
                "type moves for 5 turns."),
            .effect = EFFECT_WEATHER,
            .power = 0,
            .type = TYPE_WATER,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_FIELD,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .argument = { .weatherType =  BATTLE_WEATHER_RAIN },
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_BEAUTY : CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_RAIN_DANCE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RainDance,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SUNNY_DAY] =
        {
            .name = COMPOUND_STRING("SUNNY DAY"),
            .description = COMPOUND_STRING(
                "Boosts the power of Fire-\n"
                "type moves for 5 turns."),
            .effect = EFFECT_WEATHER,
            .power = 0,
            .type = TYPE_FIRE,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_FIELD,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .argument = { .weatherType = BATTLE_WEATHER_SUN },
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_SUNNY_DAY,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SunnyDay,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MIRROR_COAT] =
        {
            .name = COMPOUND_STRING("MIRROR COAT"),
            .description = COMPOUND_STRING(
                "Counters the foe's special\n"
                "attack at double the power."),
            .effect = EFFECT_REFLECT_DAMAGE,
            .power = 1,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_DEPENDS,
            .priority = -5,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = {
                .reflectDamage.damagePercent = 200,
                .reflectDamage.damageCategories = 1u << DAMAGE_CATEGORY_SPECIAL,
            },
            .ignoresProtect = B_UPDATED_MOVE_FLAGS < GEN_5,
            .mirrorMoveBanned = B_UPDATED_MOVE_FLAGS >= GEN_4,
            .meFirstBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = B_UPDATED_MOVE_FLAGS <= GEN_8,
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_LAST : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_TAUNT, COMBO_STARTER_ENCORE, COMBO_STARTER_TORMENT},
            .battleAnimScript = gBattleAnimMove_MirrorCoat,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PSYCH_UP] =
        {
            .name = COMPOUND_STRING("PSYCH UP"),
            .description = COMPOUND_STRING(
                "Copies foe's stat changes\n"
                "and gives to the user."),
            .effect = EFFECT_PSYCH_UP,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RECOVER_HP },
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .snatchAffected = B_UPDATED_MOVE_FLAGS < GEN_5,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PsychUp,
            .validApprenticeMove = TRUE,
        },

    [MOVE_EXTREME_SPEED] =
        {
            .name = COMPOUND_STRING("EXTREME SPEED"),
            .description = COMPOUND_STRING(
                "An extremely fast and\n"
                "powerful attack."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = B_UPDATED_MOVE_DATA >= GEN_5 ? 2 : 1,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_EARLIER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_ExtremeSpeed,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FUTURE_SIGHT] =
        {
            .name = COMPOUND_STRING("FUTURE SIGHT"),
            .description = COMPOUND_STRING(
                "Heightens inner power to\n"
                "strike 2 turns later."),
            #if B_UPDATED_MOVE_DATA >= GEN_6
                .power = 120,
            #elif B_UPDATED_MOVE_DATA == GEN_5
                .power = 100,
            #else
                .power = 80,
            #endif
            .effect = EFFECT_FUTURE_SIGHT,
            .type = TYPE_PSYCHIC,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 100 : 90,
            .pp = B_UPDATED_MOVE_DATA >= GEN_5 ? 10 : 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_SAME_TYPE : CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND, COMBO_STARTER_CONFUSION, COMBO_STARTER_KINESIS, COMBO_STARTER_PSYCHIC},
            .battleAnimScript = gBattleAnimMove_FutureSight,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ROCK_SMASH] =
        {
            .name = COMPOUND_STRING("ROCK SMASH"),
            .description = COMPOUND_STRING(
                "A rock-crushing attack\n"
                "that may lower Defense."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_4 ? 40 : 20,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_DEF_MINUS_1,
                .chance = 50,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BETTER_WITH_GOOD_CONDITION,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RockSmash,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WHIRLPOOL] =
        {
            .name = COMPOUND_STRING("WHIRLPOOL"),
            .description = COMPOUND_STRING(
                "Traps and hurts the foe in\n"
                "a whirlpool for "BINDING_TURNS" turns."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_5 ? 35 : 15,
            .type = TYPE_WATER,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 85 : 70,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresKingsRock = B_UPDATED_MOVE_FLAGS < GEN_3,
            .damagesUnderwater = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_WRAP,
                .multistring.wrapped = B_MSG_WRAPPED_WHIRLPOOL,
            }),
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Whirlpool,
            .validApprenticeMove = TRUE,
        },

    [MOVE_UPROAR] =
        {
            .name = COMPOUND_STRING("UPROAR"),
            .description = COMPOUND_STRING(
            #if B_UPROAR_TURNS >= GEN_5
                "Causes an uproar for 3\n"
            #else
                "Causes an uproar for 2 to 5\n"
            #endif
                "turns and prevents sleep."),
            .effect = EFFECT_UPROAR,
            .power = B_UPDATED_MOVE_DATA >= GEN_5 ? 90 : 50,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_RANDOM,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .soundMove = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .parentalBondBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_UPROAR,
                .self = TRUE,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Uproar,
            .validApprenticeMove = TRUE,
        },

    [MOVE_STOCKPILE] =
        {
            .name = COMPOUND_STRING("STOCKPILE"),
            .description = COMPOUND_STRING(
                "Charges up power for up to\n"
                "3 turns."),
            .effect = EFFECT_STOCKPILE,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = B_UPDATED_MOVE_DATA >= GEN_4 ? 20 : 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RECOVER_HP },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_STOCKPILE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Stockpile,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SPIT_UP] =
        {
            .name = COMPOUND_STRING("SPIT UP"),
            .description = COMPOUND_STRING(
                "Releases stockpiled power\n"
                "(the more the better)."),
            .effect = EFFECT_SPIT_UP,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_WITH_GOOD_CONDITION : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_STOCKPILE},
            .battleAnimScript = gBattleAnimMove_SpitUp,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SWALLOW] =
        {
            .name = COMPOUND_STRING("SWALLOW"),
            .description = COMPOUND_STRING(
                "Absorbs stockpiled power\n"
                "and restores HP."),
            .effect = EFFECT_SWALLOW,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .healingMove = TRUE,
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_STOCKPILE},
            .battleAnimScript = gBattleAnimMove_Swallow,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HEAT_WAVE] =
        {
            .name = COMPOUND_STRING("HEAT WAVE"),
            .description = COMPOUND_STRING(
                "Exhales a hot breath on the\n"
                "foes. May inflict a burn."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 95 : 100,
            .type = TYPE_FIRE,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .windMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MONS : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_HeatWave,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WILL_O_WISP] =
        {
            .name = COMPOUND_STRING("WILL-O-WISP"),
            .description = COMPOUND_STRING(
                "Inflicts a burn on the foe\n"
                "with intense fire."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_FIRE,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_6 ? 85 : 75,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_BURN },
            .zMove = { .effect = Z_EFFECT_ATK_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_WILL_O_WISP,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_WillOWisp,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MEMENTO] =
        {
            .name = COMPOUND_STRING("MEMENTO"),
            .description = COMPOUND_STRING(
                "The user faints and harshly\n"
                "lowers foes Atk and Sp.Atk."),
            .effect = EFFECT_MEMENTO,
            .power = 0,
            .type = TYPE_DARK,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_4 ? 100 : 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESTORE_REPLACEMENT_HP },
            .contestEffect = CONTEST_EFFECT_GREAT_APPEAL_BUT_NO_MORE_MOVES,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_MEAN_LOOK, COMBO_STARTER_BLOCK},
            .battleAnimScript = gBattleAnimMove_Memento,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FACADE] =
        {
            .name = COMPOUND_STRING("FACADE"),
            .description = COMPOUND_STRING(
                "Boosts power when burned,\n"
                "paralyzed, or poisoned."),
            .effect = EFFECT_FACADE,
            .power = 70,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Facade,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FOCUS_PUNCH] =
        {
            .name = COMPOUND_STRING("FOCUS PUNCH"),
            .description = COMPOUND_STRING(
                "Powerful attack, moves last.\n"
                "The user flinches if hit."),
            .effect = EFFECT_FOCUS_PUNCH,
            .power = 150,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = -3,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .mirrorMoveBanned = TRUE,
            .punchingMove = TRUE,
            .meFirstBanned = TRUE,
            .sleepTalkBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .instructBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_LAST : CONTEST_EFFECT_NEXT_APPEAL_LATER,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_FocusPunch,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SMELLING_SALTS] =
        {
            .name = COMPOUND_STRING("SMELLING SALTS"),
            .description = COMPOUND_STRING(
                "Powerful against paralyzed\n"
                "foes, but also heals them."),
            .effect = EFFECT_DOUBLE_POWER_ON_ARG_STATUS,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 70 : 60,
            .type = TYPE_NORMAL,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .status = STATUS1_PARALYSIS },
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_REMOVE_STATUS,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL : CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FORCE_PALM, COMBO_STARTER_THUNDER_WAVE, COMBO_STARTER_GLARE},
            .battleAnimScript = gBattleAnimMove_SmellingSalts,
            .validApprenticeMove = TRUE,
        },

    [MOVE_FOLLOW_ME] =
        {
            .name = COMPOUND_STRING("FOLLOW ME"),
            .description = COMPOUND_STRING(
                "Draws attention to make\n"
                "foes attack only the user."),
            .effect = EFFECT_FOLLOW_ME,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = B_UPDATED_MOVE_DATA >= GEN_6 ? 2 : 3,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FollowMe,
            .validApprenticeMove = TRUE,
        },

    [MOVE_NATURE_POWER] =
        {
            .name = COMPOUND_STRING("NATURE POWER"),
            .description = COMPOUND_STRING(
                "The type of attack varies\n"
                "depending on the location."),
            .effect = EFFECT_NATURE_POWER,
            .power = 1,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 20,
            .target = B_UPDATED_MOVE_FLAGS >= GEN_6 ? TARGET_SELECTED : TARGET_DEPENDS,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .copycatBanned = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .encoreBanned = (B_UPDATED_MOVE_FLAGS >= GEN_7 || B_UPDATED_MOVE_FLAGS < GEN_3),
            .assistBanned = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .mimicBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_NaturePower,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CHARGE] =
        {
            .name = COMPOUND_STRING("CHARGE"),
            .description = COMPOUND_STRING(
                "Charges power to boost the\n"
                "Electric move used next."),
            .effect = EFFECT_CHARGE,
            .power = 0,
            .type = TYPE_ELECTRIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_CHARGE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Charge,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HELPING_HAND] =
        {
            .name = COMPOUND_STRING("HELPING HAND"),
            .description = COMPOUND_STRING(
                "Boosts the power of ally\n"
                "recipient's moves."),
            .effect = EFFECT_HELPING_HAND,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 20,
            .target = B_UPDATED_MOVE_DATA >= GEN_4 ? TARGET_ALLY : TARGET_USER,
            .priority = 5,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HelpingHand,
            .validApprenticeMove = TRUE,
        },

    [MOVE_TRICK] =
        {
            .name = COMPOUND_STRING("TRICK"),
            .description = COMPOUND_STRING(
                "Tricks the foe into trading\n"
                "held items."),
            .effect = EFFECT_TRICK,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_2 },
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Trick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ROLE_PLAY] =
        {
            .name = COMPOUND_STRING("ROLE PLAY"),
            .description = COMPOUND_STRING(
                "Mimics the target and\n"
                "copies its Ability."),
            .effect = EFFECT_ROLE_PLAY,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RolePlay,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WISH] =
        {
            .name = COMPOUND_STRING("WISH"),
            .description = COMPOUND_STRING(
                "A wish that restores HP.\n"
                "It takes time to work."),
            .effect = EFFECT_WISH,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .healingMove = TRUE,
            .snatchAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_LAST : CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_WISH,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Wish,
            .validApprenticeMove = TRUE,
        },

    [MOVE_INGRAIN] =
        {
            .name = COMPOUND_STRING("INGRAIN"),
            .description = COMPOUND_STRING(
                "Lays roots that restore HP.\n"
                "The user can't switch out."),
            .effect = EFFECT_INGRAIN,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Ingrain,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SUPERPOWER] =
        {
            .name = COMPOUND_STRING("SUPERPOWER"),
            .description = COMPOUND_STRING(
                "Boosts strength sharply,\n"
                "but lowers abilities."),
            .effect = EFFECT_HIT,
            .power = 120,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ATK_DEF_DOWN,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_LOCK_ON, COMBO_STARTER_MIND_READER},
            .battleAnimScript = gBattleAnimMove_Superpower,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MAGIC_COAT] =
        {
            .name = COMPOUND_STRING("MAGIC COAT"),
            .description = COMPOUND_STRING(
                "Reflects special effects\n"
                "back to the attacker."),
            .effect = EFFECT_MAGIC_COAT,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 15,
            .target = TARGET_DEPENDS,
            .priority = 4,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_2 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_LAST : CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MagicCoat,
            .validApprenticeMove = TRUE,
        },

    [MOVE_REVENGE] =
        {
            .name = COMPOUND_STRING("REVENGE"),
            .description = sRevengeDescription,
            .effect = EFFECT_REVENGE,
            .power = 60,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = -4,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BETTER_IF_LAST : CONTEST_EFFECT_NEXT_APPEAL_LATER,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_REVENGE,
            .contestComboMoves = {COMBO_STARTER_PAYBACK},
            .battleAnimScript = gBattleAnimMove_Revenge,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BRICK_BREAK] =
        {
            .name = COMPOUND_STRING("BRICK BREAK"),
            .description = COMPOUND_STRING(
                "Destroys barriers such as\n"
                "REFLECT and causes damage."),
            .effect = EFFECT_HIT,
            .power = 75,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BREAK_SCREEN,
                .preAttackEffect = TRUE,
            }),
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_BrickBreak,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ERUPTION] =
        {
            .name = COMPOUND_STRING("ERUPTION"),
            .description = COMPOUND_STRING(
                "The higher the user's HP,\n"
                "the more damage caused."),
            .effect = EFFECT_POWER_BASED_ON_USER_HP,
            .power = 150,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_USER_MORE_EASILY_STARTLED : CONTEST_EFFECT_BETTER_WHEN_LATER,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_EARTHQUAKE, COMBO_STARTER_ENDURE, COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_Eruption,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SKILL_SWAP] =
        {
            .name = COMPOUND_STRING("SKILL SWAP"),
            .description = COMPOUND_STRING(
                "The user swaps special\n"
                "abilities with the target."),
            .effect = EFFECT_SKILL_SWAP,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresSubstitute = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SkillSwap,
            .validApprenticeMove = TRUE,
        },

    [MOVE_IMPRISON] =
        {
            .name = COMPOUND_STRING("IMPRISON"),
            .description = COMPOUND_STRING(
                "Prevents foes from using\n"
                "moves known by the user."),
            .effect = EFFECT_IMPRISON,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_2 },
            .snatchAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .forcePressure = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_DONT_EXCITE_AUDIENCE : CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Imprison,
            .validApprenticeMove = TRUE,
        },

    [MOVE_GRUDGE] =
        {
            .name = COMPOUND_STRING("GRUDGE"),
            .description = COMPOUND_STRING(
                "If the user faints, deletes\n"
                "all PP of foe's last move."),
            .effect = EFFECT_GRUDGE,
            .power = 0,
            .type = TYPE_GHOST,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_FOLLOW_ME },
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_JAMS_OTHERS_BUT_MISS_ONE_TURN : CONTEST_EFFECT_BETTER_WHEN_LATER,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CURSE, COMBO_STARTER_ENCORE, COMBO_STARTER_TAUNT, COMBO_STARTER_TORMENT},
            .battleAnimScript = gBattleAnimMove_Grudge,
            .validApprenticeMove = TRUE,
        },

    [MOVE_DIVE] =
        {
            .name = COMPOUND_STRING("DIVE"),
            .description = COMPOUND_STRING(
                "Dives underwater the first\n"
                "turn and strikes next turn."),
            .effect = EFFECT_SEMI_INVULNERABLE,
            .power = B_UPDATED_MOVE_DATA >= GEN_4 ? 80 : 60,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .assistBanned = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .skyBattleBanned = TRUE,
            .argument.twoTurnAttack = { .stringId =  STRINGID_PKMNHIDUNDERWATER, .status = STATE_UNDERWATER },
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_DIVE,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE, COMBO_STARTER_SURF},
            .battleAnimScript = gBattleAnimMove_Dive,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ARM_THRUST] =
        {
            .name = COMPOUND_STRING("ARM THRUST"),
            .description = COMPOUND_STRING(
                "Straight-arm punches that\n"
                "strike the foe 2 to 5 times."),
            .effect = EFFECT_HIT,
            .power = 15,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .makesContact = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FAKE_OUT, COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_ArmThrust,
        },

    [MOVE_LUSTER_PURGE] =
        {
            .name = COMPOUND_STRING("LUSTER PURGE"),
            .description = COMPOUND_STRING(
                "Attacks with a burst of\n"
                "light. May lower Sp. Def."),
            .effect = EFFECT_HIT,
            .power = (B_UPDATED_MOVE_DATA >= GEN_9) ? 95 : 70,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_DEF_MINUS_1,
                .chance = 50,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL : CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND},
            .battleAnimScript = gBattleAnimMove_LusterPurge,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MIST_BALL] =
        {
            .name = COMPOUND_STRING("MIST BALL"),
            .description = COMPOUND_STRING(
                "Attacks with a flurry of\n"
                "down. May lower Sp. Atk."),
            .effect = EFFECT_HIT,
            .power = (B_UPDATED_MOVE_DATA >= GEN_9) ? 95 : 70,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ballisticMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_ATK_MINUS_1,
                .chance = 50,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND},
            .battleAnimScript = gBattleAnimMove_MistBall,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BLAZE_KICK] =
        {
            .name = COMPOUND_STRING("BLAZE KICK"),
            .description = COMPOUND_STRING(
                "A kick with a high critical-\n"
                "hit ratio. May cause a burn."),
            .effect = EFFECT_HIT,
            .power = 85,
            .type = TYPE_FIRE,
            .accuracy = 90,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY, COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_BlazeKick,
            .validApprenticeMove = TRUE,
        },

    [MOVE_NEEDLE_ARM] =
        {
            .name = COMPOUND_STRING("NEEDLE ARM"),
            .description = COMPOUND_STRING(
                "Attacks with thorny arms.\n"
                "May cause flinching."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .minimizeDoubleDamage = B_UPDATED_MOVE_FLAGS < GEN_4,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_NeedleArm,
            .validApprenticeMove = TRUE,
        },

    [MOVE_POISON_FANG] =
        {
            .name = COMPOUND_STRING("POISON FANG"),
            .description = COMPOUND_STRING(
                "A sharp-fanged attack.\n"
                "May badly poison the foe."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = TYPE_POISON,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .bitingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_TOXIC,
                .chance = B_UPDATED_MOVE_DATA >= GEN_6 ? 50 : 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_HIGHLY_APPEALING : CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PoisonFang,
        },

    [MOVE_BLAST_BURN] =
        {
            .name = COMPOUND_STRING("BLAST BURN"),
            .description = COMPOUND_STRING(
                "Powerful, but leaves the\n"
                "user immobile the next turn."),
            .effect = EFFECT_HIT,
            .power = 150,
            .type = TYPE_FIRE,
            .accuracy = 90,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_RECHARGE,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_JAMS_OTHERS_BUT_MISS_ONE_TURN,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_BlastBurn,
            .validApprenticeMove = TRUE,
        },

    [MOVE_HYDRO_CANNON] =
        {
            .name = COMPOUND_STRING("HYDRO CANNON"),
            .description = COMPOUND_STRING(
                "Powerful, but leaves the\n"
                "user immobile the next turn."),
            .effect = EFFECT_HIT,
            .power = 150,
            .type = TYPE_WATER,
            .accuracy = 90,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_RECHARGE,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_JAMS_OTHERS_BUT_MISS_ONE_TURN,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_HydroCannon,
            .validApprenticeMove = TRUE,
        },

    [MOVE_AROMATHERAPY] =
        {
            .name = COMPOUND_STRING("AROMATHERAPY"),
            .description = COMPOUND_STRING(
                "Heals all status problems\n"
                "with a soothing scent."),
            .effect = EFFECT_HEAL_BELL,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RECOVER_HP },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS < GEN_6,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE : CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Aromatherapy,
            .validApprenticeMove = TRUE,
        },

    [MOVE_OVERHEAT] =
        {
            .name = COMPOUND_STRING("OVERHEAT"),
            .description = COMPOUND_STRING(
                "Allows a full-power attack,\n"
                "but sharply lowers Sp. Atk."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 130 : 140,
            .type = TYPE_FIRE,
            .accuracy = 90,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .makesContact = B_UPDATED_MOVE_DATA < GEN_4,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_ATK_MINUS_2,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_Overheat,
            .validApprenticeMove = TRUE,
        },

    [MOVE_GRASS_WHISTLE] =
        {
            .name = COMPOUND_STRING("GRASS WHISTLE"),
            .description = COMPOUND_STRING(
                "Lulls the foe into sleep\n"
                "with a pleasant melody."),
            .effect = EFFECT_NON_VOLATILE_STATUS,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 55,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .nonVolatileStatus = MOVE_EFFECT_SLEEP },
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .magicCoatAffected = TRUE,
            .soundMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_AVOID_STARTLE_ONCE : CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_GRASS_WHISTLE,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_GrassWhistle,
            .validApprenticeMove = TRUE,
        },

    [MOVE_COSMIC_POWER] =
        {
            .name = COMPOUND_STRING("COSMIC POWER"),
            .description = COMPOUND_STRING(
                "Raises Defense and Sp. Def\n"
                "with a mystic power."),
            .effect = EFFECT_COSMIC_POWER,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_BEAUTY : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_CosmicPower,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WATER_SPOUT] =
        {
            .name = COMPOUND_STRING("WATER SPOUT"),
            .description = COMPOUND_STRING(
                "Inflicts more damage if the\n"
                "user's HP is high."),
            .effect = EFFECT_POWER_BASED_ON_USER_HP,
            .power = 150,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_USER_MORE_EASILY_STARTLED : CONTEST_EFFECT_BETTER_WHEN_LATER,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_WaterSpout,
            .validApprenticeMove = TRUE,
        },

    [MOVE_EXTRASENSORY] =
        {
            .name = COMPOUND_STRING("EXTRASENSORY"),
            .description = COMPOUND_STRING(
                "Attacks with a peculiar\n"
                "power. May cause flinching."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_6 ? 20 : 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .minimizeDoubleDamage = B_UPDATED_MOVE_FLAGS < GEN_4,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 10,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL : CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Extrasensory,
            .validApprenticeMove = TRUE,
        },

    [MOVE_SKY_UPPERCUT] =
        {
            .name = COMPOUND_STRING("SKY UPPERCUT"),
            .description = COMPOUND_STRING(
                "An uppercut thrown as if\n"
                "leaping into the sky."),
            .effect = EFFECT_HIT,
            .power = 85,
            .type = TYPE_FIGHTING,
            .accuracy = 90,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .damagesAirborne = TRUE,
            .contestEffect = CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_SkyUppercut,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MUDDY_WATER] =
        {
            .name = COMPOUND_STRING("MUDDY WATER"),
            .description = COMPOUND_STRING(
                "Attacks with muddy water.\n"
                "May lower accuracy."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 90 : 95,
            .type = TYPE_WATER,
            .accuracy = 85,
            .pp = 10,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .skyBattleBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ACC_MINUS_1,
                .chance = 30,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_STARTLE_PREV_MONS : CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_MuddyWater,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BULLET_SEED] =
        {
            .name = COMPOUND_STRING("BULLET SEED"),
            .description = COMPOUND_STRING(
                "Shoots 2 to 5 seeds in a row\n"
                "to strike the foe."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_5 ? 25 : 10,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .ballisticMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH, COMBO_STARTER_ROTOTILLER},
            .battleAnimScript = gBattleAnimMove_BulletSeed,
        },

    [MOVE_FRENZY_PLANT] =
        {
            .name = COMPOUND_STRING("FRENZY PLANT"),
            .description = COMPOUND_STRING(
                "Powerful, but leaves the\n"
                "user immobile the next turn."),
            .effect = EFFECT_HIT,
            .power = 150,
            .type = TYPE_GRASS,
            .accuracy = 90,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .skyBattleBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_RECHARGE,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_JAMS_OTHERS_BUT_MISS_ONE_TURN,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_FrenzyPlant,
            .validApprenticeMove = TRUE,
        },

    [MOVE_BULK_UP] =
        {
            .name = COMPOUND_STRING("BULK UP"),
            .description = COMPOUND_STRING(
                "Bulks up the body to boost\n"
                "both Attack and Defense."),
            .effect = EFFECT_BULK_UP,
            .power = 0,
            .type = TYPE_FIGHTING,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_BulkUp,
            .validApprenticeMove = TRUE,
        },

    [MOVE_VOLT_TACKLE] =
        {
            .name = COMPOUND_STRING("VOLT TACKLE"),
            #if B_UPDATED_MOVE_DATA >= GEN_4
            .description = COMPOUND_STRING(
                "A life-risking tackle that\n"
                "hurts the user. May paralyze."),
            #else
            .description = COMPOUND_STRING(
                "A life-risking tackle that\n"
                "slightly hurts the user."),
            #endif
            .effect = EFFECT_RECOIL,
            .power = 120,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .recoilPercentage = 33 },
            .makesContact = TRUE,
            #if B_UPDATED_MOVE_DATA >= GEN_4
                .additionalEffects = ADDITIONAL_EFFECTS({
                    .moveEffect = MOVE_EFFECT_PARALYSIS,
                    .chance = 10,
                }),
            #endif
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_VoltTackle,
            .validApprenticeMove = TRUE,
        },

    [MOVE_MAGICAL_LEAF] =
        {
            .name = COMPOUND_STRING("MAGICAL LEAF"),
            .description = COMPOUND_STRING(
                "Attacks with a strange leaf\n"
                "that cannot be evaded."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_MagicalLeaf,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WATER_SPORT] =
        {
            .name = COMPOUND_STRING("WATER SPORT"),
            .description = COMPOUND_STRING(
                "The user becomes soaked to\n"
                "weaken all Fire moves."),
            // in theory this should mention 5 turns (gen6+)
            .effect = EFFECT_WATER_SPORT,
            .power = 0,
            .type = TYPE_WATER,
            .accuracy = 0,
            .pp = 15,
            .target = TARGET_FIELD,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST : CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = COMBO_STARTER_WATER_SPORT,
            .contestComboMoves = {COMBO_STARTER_MUD_SPORT, COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_WaterSport,
            .validApprenticeMove = TRUE,
        },

    [MOVE_CALM_MIND] =
        {
            .name = COMPOUND_STRING("CALM MIND"),
            .description = COMPOUND_STRING(
                "Raises Sp. Atk and Sp. Def\n"
                "by focusing the mind."),
            .effect = EFFECT_CALM_MIND,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS : CONTEST_EFFECT_AVOID_STARTLE_ONCE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_CALM_MIND,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_CalmMind,
            .validApprenticeMove = TRUE,
        },

    [MOVE_LEAF_BLADE] =
        {
            .name = COMPOUND_STRING("LEAF BLADE"),
            .description = COMPOUND_STRING(
                "Slashes with a sharp leaf.\n"
                "High critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_4 ? 90 : 70,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .slicingMove = TRUE,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_REPETITION_NOT_BORING : CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LeafBlade,
            .validApprenticeMove = TRUE,
        },

    [MOVE_ROCK_BLAST] =
        {
            .name = COMPOUND_STRING("ROCK BLAST"),
            .description = COMPOUND_STRING(
                "Hurls boulders at the foe\n"
                "2 to 5 times in a row."),
            .effect = EFFECT_HIT,
            .power = 25,
            .type = TYPE_ROCK,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 90 : 80,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .ballisticMove = B_UPDATED_MOVE_FLAGS >= GEN_7,
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING : CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RockBlast,
        },

    [MOVE_SHOCK_WAVE] =
        {
            .name = COMPOUND_STRING("SHOCK WAVE"),
            .description = COMPOUND_STRING(
                "A fast and unavoidable\n"
                "electric attack."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_ELECTRIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_ShockWave,
            .validApprenticeMove = TRUE,
        },

    [MOVE_WATER_PULSE] =
        {
            .name = COMPOUND_STRING("WATER PULSE"),
            .description = COMPOUND_STRING(
                "Attacks with ultrasonic\n"
                "waves. May confuse the foe."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .pulseMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_CONFUSION,
                .chance = 20,
            }),
            .contestEffect = C_UPDATED_MOVE_EFFECTS >= GEN_6 ? CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION : CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_WaterPulse,
            .validApprenticeMove = TRUE,
        },

    [MOVE_PSYCHO_BOOST] =
        {
            .name = COMPOUND_STRING("PSYCHO BOOST"),
            .description = COMPOUND_STRING(
                "Allows a full-power attack,\n"
                "but sharply lowers Sp. Atk."),
            .effect = EFFECT_HIT,
            .power = 140,
            .type = TYPE_PSYCHIC,
            .accuracy = 90,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_ATK_MINUS_2,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CALM_MIND},
            .battleAnimScript = gBattleAnimMove_PsychoBoost,
            .validApprenticeMove = TRUE,
        },

    [MOVE_GRAVITY] =
        {
            .name = COMPOUND_STRING("GRAVITY"),
            .description = COMPOUND_STRING(
                "Gravity is intensified\n"
                "negating levitation."),
            .effect = EFFECT_GRAVITY,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_FIELD,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Gravity,
        },

    [MOVE_MIRACLE_EYE] =
        {
            .name = COMPOUND_STRING("MIRACLE EYE"),
            .description = COMPOUND_STRING(
                "Negate evasiveness and\n"
                "Dark type's immunities."),
            .effect = EFFECT_MIRACLE_EYE,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 40,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .ignoresSubstitute = TRUE,
            .magicCoatAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MiracleEye,
        },

    [MOVE_WAKE_UP_SLAP] =
        {
            .name = COMPOUND_STRING("WAKE-UP SLAP"),
            .description = COMPOUND_STRING(
                "Powerful against sleeping\n"
                "foes, but also wakes them."),
            .effect = EFFECT_DOUBLE_POWER_ON_ARG_STATUS,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 70 : 60,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .status = STATUS1_SLEEP },
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_REMOVE_STATUS,
            }),
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_LOVELY_KISS, COMBO_STARTER_SPORE, COMBO_STARTER_ENTRAINMENT, COMBO_STARTER_PLAY_NICE, COMBO_STARTER_SING, COMBO_STARTER_YAWN, COMBO_STARTER_HYPNOSIS, COMBO_STARTER_DARK_VOID, COMBO_STARTER_GRASS_WHISTLE, COMBO_STARTER_SLEEP_POWDER},
            .battleAnimScript = gBattleAnimMove_WakeUpSlap,
        },

    [MOVE_HAMMER_ARM] =
        {
            .name = COMPOUND_STRING("HAMMER ARM"),
            .description = COMPOUND_STRING(
                "A swinging fist attack\n"
                "that also lowers Speed."),
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_FIGHTING,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_MINUS_1,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_HammerArm,
        },

    [MOVE_HEALING_WISH] =
        {
            .name = COMPOUND_STRING("HEALING WISH"),
            .description = sHealingWishDescription,
            .effect = EFFECT_HEALING_WISH,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .healingMove = TRUE,
            .snatchAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_GREAT_APPEAL_BUT_NO_MORE_MOVES,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_BEAUTY : CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HealingWish,
        },

    [MOVE_BRINE] =
        {
            .name = COMPOUND_STRING("BRINE"),
            .description = COMPOUND_STRING(
                "Does double damage to foes\n"
                "with half HP or less."),
            .effect = EFFECT_BRINE,
            .power = 65,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Brine,
        },

    [MOVE_CLOSE_COMBAT] =
        {
            .name = COMPOUND_STRING("CLOSE COMBAT"),
            .description = sCloseCombatDescription,
            .effect = EFFECT_HIT,
            .power = 120,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_DEF_SPDEF_DOWN,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY, COMBO_STARTER_MIND_READER},
            .battleAnimScript = gBattleAnimMove_CloseCombat,
        },

    [MOVE_FLING] =
        {
            .name = COMPOUND_STRING("FLING"),
            .description = COMPOUND_STRING(
                "The effectiveness varies\n"
                "with the held item."),
            .effect = EFFECT_FLING,
            .power = 1,
            .type = TYPE_DARK,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .parentalBondBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CELEBRATE, COMBO_STARTER_COVET, COMBO_STARTER_HAPPY_HOUR, COMBO_STARTER_WISH},
            .battleAnimScript = gBattleAnimMove_Fling,
        },

    [MOVE_PSYCHO_SHIFT] =
        {
            .name = COMPOUND_STRING("PSYCHO SHIFT"),
            .description = COMPOUND_STRING(
                "Transfers status problems\n"
                "to the foe."),
            .effect = EFFECT_PSYCHO_SHIFT,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_6 ? 100 : 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_2 },
            .contestEffect = CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PsychoShift,
        },

    [MOVE_HEAL_BLOCK] =
        {
            .name = COMPOUND_STRING("HEAL BLOCK"),
            .description = COMPOUND_STRING(
                "Prevents the foes from\n"
                "recovering HP for 5 turns."),
            .effect = EFFECT_HEAL_BLOCK,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_2 },
            .magicCoatAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HealBlock,
        },

    [MOVE_POWER_TRICK] =
        {
            .name = COMPOUND_STRING("POWER TRICK"),
            .description = COMPOUND_STRING(
                "The user swaps its Attack\n"
                "and Defense stats."),
            .effect = EFFECT_POWER_TRICK,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ATK_UP_1 },
            .snatchAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PowerTrick,
        },

    [MOVE_POWER_SWAP] =
        {
            .name = COMPOUND_STRING("POWER SWAP"),
            .description = COMPOUND_STRING(
                "Swaps changes to Attack\n"
                "and Sp. Atk with the foe."),
            .effect = EFFECT_POWER_SWAP,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresSubstitute = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PowerSwap,
        },

    [MOVE_GUARD_SWAP] =
        {
            .name = COMPOUND_STRING("GUARD SWAP"),
            .description = COMPOUND_STRING(
                "Swaps changes to Defense\n"
                "and Sp. Def with the foe."),
            .effect = EFFECT_GUARD_SWAP,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresSubstitute = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_GuardSwap,
        },

    [MOVE_WORRY_SEED] =
        {
            .name = COMPOUND_STRING("WORRY SEED"),
            .description = COMPOUND_STRING(
                "Plants a seed on the foe\n"
                "giving it Insomnia."),
            .effect = EFFECT_OVERWRITE_ABILITY,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .overwriteAbility = ABILITY_INSOMNIA },
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_WORRY_SEED,
            .contestComboMoves = {COMBO_STARTER_LEECH_SEED, COMBO_STARTER_ROTOTILLER},
            .battleAnimScript = gBattleAnimMove_WorrySeed,
        },

    [MOVE_HEART_SWAP] =
        {
            .name = COMPOUND_STRING("HEART SWAP"),
            .description = COMPOUND_STRING(
                "Swaps any stat changes\n"
                "with the foe."),
            .effect = EFFECT_HEART_SWAP,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_BOOST_CRITS },
            .ignoresSubstitute = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HeartSwap,
        },

    [MOVE_AQUA_RING] =
        {
            .name = COMPOUND_STRING("AQUA RING"),
            .description = COMPOUND_STRING(
                "Forms a veil of water\n"
                "that restores HP."),
            .effect = EFFECT_AQUA_RING,
            .power = 0,
            .type = TYPE_WATER,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .snatchAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_AquaRing,
        },

    [MOVE_MAGNET_RISE] =
        {
            .name = COMPOUND_STRING("MAGNET RISE"),
            .description = COMPOUND_STRING(
                "The user levitates with\n"
                "electromagnetism."),
            .effect = EFFECT_MAGNET_RISE,
            .power = 0,
            .type = TYPE_ELECTRIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_EVSN_UP_1 },
            .snatchAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .gravityBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MagnetRise,
        },

    [MOVE_FLARE_BLITZ] =
        {
            .name = COMPOUND_STRING("FLARE BLITZ"),
            .description = COMPOUND_STRING(
                "A charge that may burn the\n"
                "foe. Also hurts the user."),
            .effect = EFFECT_RECOIL,
            .power = 120,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .recoilPercentage = 33 },
            .makesContact = TRUE,
            .thawsUser = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_FlareBlitz,
        },

    [MOVE_FORCE_PALM] =
        {
            .name = COMPOUND_STRING("FORCE PALM"),
            .description = COMPOUND_STRING(
                "A shock wave attack that\n"
                "may paralyze the foe."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = COMBO_STARTER_FORCE_PALM,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_ForcePalm,
        },

    [MOVE_AURA_SPHERE] =
        {
            .name = COMPOUND_STRING("AURA SPHERE"),
            .description = COMPOUND_STRING(
                "Attacks with an aura blast\n"
                "that cannot be evaded."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 80 : 90,
            .type = TYPE_FIGHTING,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .pulseMove = TRUE,
            .ballisticMove = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_AuraSphere,
        },

    [MOVE_NIGHT_SLASH] =
        {
            .name = COMPOUND_STRING("NIGHT SLASH"),
            .description = COMPOUND_STRING(
                "Hits as soon as possible.\n"
                "High critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_DARK,
            .accuracy = 100,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .slicingMove = TRUE,
            .contestEffect = CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_NightSlash,
        },

    [MOVE_AQUA_TAIL] =
        {
            .name = COMPOUND_STRING("AQUA TAIL"),
            .description = COMPOUND_STRING(
                "The user swings its tail\n"
                "like a wave to attack."),
            .effect = EFFECT_HIT,
            .power = 90,
            .type = TYPE_WATER,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_BEAUTY : CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_AquaTail,
        },

    [MOVE_SEED_BOMB] =
        {
            .name = COMPOUND_STRING("SEED BOMB"),
            .description = COMPOUND_STRING(
                "A barrage of hard seeds\n"
                "is fired at the foe."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .ballisticMove = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_ROTOTILLER},
            .battleAnimScript = gBattleAnimMove_SeedBomb,
        },

    [MOVE_DRAIN_PUNCH] =
        {
            .name = COMPOUND_STRING("DRAIN PUNCH"),
            .description = sMegaDrainDescription,
            .effect = EFFECT_ABSORB,
            .power = B_UPDATED_MOVE_DATA >= GEN_5 ? 75 : 60,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_5 ? 10 : 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .absorbPercentage = 50 },
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONE,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_DrainPunch,
        },

    [MOVE_VACUUM_WAVE] =
        {
            .name = COMPOUND_STRING("VACUUM WAVE"),
            .description = COMPOUND_STRING(
                "Whirls its fists to send\n"
                "a wave that strikes first."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 30,
            .target = TARGET_SELECTED,
            .priority = 1,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_EARLIER,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_VacuumWave,
        },

    [MOVE_FOCUS_BLAST] =
        {
            .name = COMPOUND_STRING("FOCUS BLAST"),
            .description = COMPOUND_STRING(
                "Attacks at full power.\n"
                "May lower Sp. Def."),
            .effect = EFFECT_HIT,
            .power = 120,
            .type = TYPE_FIGHTING,
            .accuracy = 70,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ballisticMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_DEF_MINUS_1,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_FOCUS_ENERGY},
            .battleAnimScript = gBattleAnimMove_FocusBlast,
        },

    [MOVE_ENERGY_BALL] =
        {
            .name = COMPOUND_STRING("ENERGY BALL"),
            .description = COMPOUND_STRING(
                "Draws power from nature to\n"
                "attack. May lower Sp. Def."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 90 : 80,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ballisticMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_DEF_MINUS_1,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_EnergyBall,
        },

    [MOVE_AVALANCHE] =
        {
            .name = COMPOUND_STRING("AVALANCHE"),
            .description = sRevengeDescription,
            .effect = EFFECT_REVENGE,
            .power = 60,
            .type = TYPE_ICE,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = -4,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_AFFECTED_BY_PREV_APPEAL,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_BEAUTY : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Avalanche,
        },

    [MOVE_THUNDER_FANG] =
        {
            .name = COMPOUND_STRING("THUNDER FANG"),
            .description = COMPOUND_STRING(
                "May cause flinching or\n"
                "leave the foe paralyzed."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_ELECTRIC,
            .accuracy = 95,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .bitingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 10,
            },
            {
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_THUNDER_FANG,
            .contestComboMoves = {COMBO_STARTER_CHARGE, COMBO_STARTER_FIRE_FANG, COMBO_STARTER_ICE_FANG},
            .battleAnimScript = gBattleAnimMove_ThunderFang,
        },

    [MOVE_FIRE_FANG] =
        {
            .name = COMPOUND_STRING("FIRE FANG"),
            .description = COMPOUND_STRING(
                "May cause flinching or\n"
                "leave the foe with a burn."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_FIRE,
            .accuracy = 95,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .bitingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 10,
            },
            {
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_FIRE_FANG,
            .contestComboMoves = {COMBO_STARTER_ICE_FANG, COMBO_STARTER_THUNDER_FANG},
            .battleAnimScript = gBattleAnimMove_FireFang,
        },

    [MOVE_PSYCHO_CUT] =
        {
            .name = COMPOUND_STRING("PSYCHO CUT"),
            .description = COMPOUND_STRING(
                "Tears with psychic blades.\n"
                "High critical-hit ratio."),
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .slicingMove = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PsychoCut,
        },

    [MOVE_ZEN_HEADBUTT] =
        {
            .name = COMPOUND_STRING("ZEN HEADBUTT"),
            .description = COMPOUND_STRING(
                "Hits with a strong head-\n"
                "butt. May cause flinching."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_PSYCHIC,
            .accuracy = 90,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 20,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_ZenHeadbutt,
        },

    [MOVE_TRICK_ROOM] =
        {
            .name = COMPOUND_STRING("TRICK ROOM"),
            .description = COMPOUND_STRING(
                "Slower Pokémon get to move\n"
                "first for 5 turns."),
            .effect = EFFECT_TRICK_ROOM,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 5,
            .target = TARGET_FIELD,
            .priority = -7,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_ACC_UP_1 },
            .ignoresProtect = TRUE,
            .contestEffect = CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_SMART : CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_TrickRoom,
        },

    [MOVE_DISCHARGE] =
        {
            .name = COMPOUND_STRING("DISCHARGE"),
            .description = COMPOUND_STRING(
                "Zaps all other {PKMN} with\n"
                "electricity. May paralyze."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_BEAUTY : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_Discharge,
        },

    [MOVE_LAVA_PLUME] =
        {
            .name = COMPOUND_STRING("LAVA PLUME"),
            .description = sLavaPlumeDescription,
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_LavaPlume,
        },

    [MOVE_LEAF_STORM] =
        {
            .name = COMPOUND_STRING("LEAF STORM"),
            .description = COMPOUND_STRING(
                "Whips up a storm of leaves.\n"
                "Harshly lowers the Sp. Atk."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 130 : 140,
            .type = TYPE_GRASS,
            .accuracy = 90,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_ATK_MINUS_2,
                .self = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_BEAUTY : CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LeafStorm,
        },

    [MOVE_POWER_WHIP] =
        {
            .name = COMPOUND_STRING("POWER WHIP"),
            .description = COMPOUND_STRING(
                "Violently lashes the foe\n"
                "with vines or tentacles."),
            .effect = EFFECT_HIT,
            .power = 120,
            .type = TYPE_GRASS,
            .accuracy = 85,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_TOUGH : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_PowerWhip,
        },

    [MOVE_GRASS_KNOT] =
        {
            .name = COMPOUND_STRING("GRASS KNOT"),
            .description = COMPOUND_STRING(
                "A snare attack that does\n"
                "more damage to heavier foes."),
            .effect = EFFECT_LOW_KICK,
            .power = 1,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .makesContact = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_LATER,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_CUTE : CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_GrassKnot,
        },

    [MOVE_CHARGE_BEAM] =
        {
            .name = COMPOUND_STRING("CHARGE BEAM"),
            .description = COMPOUND_STRING(
                "Fires a beam of electricity.\n"
                "May raise Sp. Atk."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = TYPE_ELECTRIC,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_ATK_PLUS_1,
                .self = TRUE,
                .chance = 70,
            }),
            .contestEffect = CONTEST_EFFECT_BETTER_WITH_GOOD_CONDITION,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_ChargeBeam,
        },

    [MOVE_WOOD_HAMMER] =
        {
            .name = COMPOUND_STRING("WOOD HAMMER"),
            .description = COMPOUND_STRING(
                "Slams the body into a foe.\n"
                "The user gets hurt too."),
            .effect = EFFECT_RECOIL,
            .power = 120,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .recoilPercentage = 33 },
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_WoodHammer,
        },

    [MOVE_AQUA_JET] =
        {
            .name = COMPOUND_STRING("AQUA JET"),
            .description = COMPOUND_STRING(
                "Strikes first by dashing\n"
                "at the foe at a high speed."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 1,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_EARLIER,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_COOL : CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_AquaJet,
        },

    [MOVE_LUNAR_DANCE] =
        {
            .name = COMPOUND_STRING("LUNAR DANCE"),
            .description = sHealingWishDescription,
            .effect = EFFECT_LUNAR_DANCE,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .snatchAffected = B_UPDATED_MOVE_FLAGS >= GEN_5,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .healingMove = TRUE,
            .danceMove = TRUE,
            .contestEffect = CONTEST_EFFECT_GREAT_APPEAL_BUT_NO_MORE_MOVES,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LunarDance,
        },

    [MOVE_MAGMA_STORM] =
        {
            .name = COMPOUND_STRING("MAGMA STORM"),
            .description = COMPOUND_STRING(
                "Traps the foe in a vortex\n"
                "of fire for "BINDING_TURNS" turns."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 100 : 120,
            .type = TYPE_FIRE,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_5 ? 75 : 70,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_WRAP,
                .multistring.wrapped = B_MSG_WRAPPED_MAGMA_STORM,
            }),
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_MagmaStorm,
        },

    [MOVE_SEED_FLARE] =
        {
            .name = COMPOUND_STRING("SEED FLARE"),
            .description = COMPOUND_STRING(
                "Generates a shock wave that\n"
                "sharply reduces Sp. Def."),
            .effect = EFFECT_HIT,
            .power = 120,
            .type = TYPE_GRASS,
            .accuracy = 85,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_DEF_MINUS_2,
                .chance = 40,
            }),
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = C_UPDATED_MOVE_CATEGORIES >= GEN_6 ? CONTEST_CATEGORY_BEAUTY : CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SeedFlare,
        },

    [MOVE_GUARD_SPLIT] =
        {
            .name = COMPOUND_STRING("GUARD SPLIT"),
            .description = COMPOUND_STRING(
                "Averages changes to Defense\n"
                "and Sp. Def with the foe."),
            .effect = EFFECT_GUARD_SPLIT,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_GuardSplit,
        },

    [MOVE_POWER_SPLIT] =
        {
            .name = COMPOUND_STRING("POWER SPLIT"),
            .description = COMPOUND_STRING(
                "Averages changes to Attack\n"
                "and Sp. Atk with the foe."),
            .effect = EFFECT_POWER_SPLIT,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PowerSplit,
        },

    [MOVE_WONDER_ROOM] =
        {
            .name = COMPOUND_STRING("WONDER ROOM"),
            .description = COMPOUND_STRING(
                "Defense and Sp. Def stats\n"
                "are swapped for 5 turns."),
            .effect = EFFECT_WONDER_ROOM,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_FIELD,
            .priority = B_UPDATED_MOVE_DATA >= GEN_6 ? 0 : -7,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .ignoresProtect = TRUE,
            .contestEffect = CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_WonderRoom,
        },

    [MOVE_PSYSHOCK] =
        {
            .name = COMPOUND_STRING("PSYSHOCK"),
            .description = sPsyshockDescription,
            .effect = EFFECT_PSYSHOCK,
            .power = 80,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Psyshock,
        },

    [MOVE_TELEKINESIS] =
        {
            .name = COMPOUND_STRING("TELEKINESIS"),
            .description = COMPOUND_STRING(
                "Makes the foe float. It is\n"
                "easier to hit for 3 turns."),
            .effect = EFFECT_TELEKINESIS,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .magicCoatAffected = TRUE,
            .gravityBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Telekinesis,
        },

    [MOVE_MAGIC_ROOM] =
        {
            .name = COMPOUND_STRING("MAGIC ROOM"),
            .description = COMPOUND_STRING(
                "Hold items lose their\n"
                "effects for 5 turns."),
            .effect = EFFECT_MAGIC_ROOM,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_FIELD,
            .priority = B_UPDATED_MOVE_DATA >= GEN_6 ? 0 : -7,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .ignoresProtect = TRUE,
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MagicRoom,
        },

    [MOVE_STORM_THROW] =
        {
            .name = COMPOUND_STRING("STORM THROW"),
            .description = sStormThrowDescription,
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 60 : 40,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .alwaysCriticalHit = TRUE,
            .contestEffect = CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_ENTRAINMENT, COMBO_STARTER_PLAY_NICE},
            .battleAnimScript = gBattleAnimMove_StormThrow,
        },

    [MOVE_FLAME_BURST] =
        {
            .name = COMPOUND_STRING("FLAME BURST"),
            .description = COMPOUND_STRING(
                "A bursting flame that does\n"
                "damage to all foes."),
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLAME_BURST,
            }),
            .contestEffect = CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FlameBurst,
        },

    [MOVE_SYNCHRONOISE] =
        {
            .name = COMPOUND_STRING("SYNCHRONOISE"),
            .description = COMPOUND_STRING(
                "An odd shock wave that only\n"
                "damages same-type {PKMN}."),
            .effect = EFFECT_SYNCHRONOISE,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 120 : 70,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_6 ? 10 : 15,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_SAME_TYPE,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Synchronoise,
        },

    [MOVE_ELECTRO_BALL] =
        {
            .name = COMPOUND_STRING("ELECTRO BALL"),
            .description = COMPOUND_STRING(
                "Hurls an orb that does more\n"
                "damage to slower foes."),
            .effect = EFFECT_ELECTRO_BALL,
            .power = 1,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ballisticMove = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON, //CONTEST_EFFECT_EXCITES_AUDIENCE_MORE_IF_FIRST
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_AGILITY, COMBO_STARTER_CHARGE, COMBO_STARTER_ROCK_POLISH},
            .battleAnimScript = gBattleAnimMove_ElectroBall,
        },

    [MOVE_SOAK] =
        {
            .name = COMPOUND_STRING("SOAK"),
            .description = COMPOUND_STRING(
                "Sprays water at the foe,\n"
                "changing it to Water type."),
            .effect = EFFECT_SOAK,
            .power = 0,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .type = TYPE_WATER },
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Soak,
        },

    [MOVE_FLAME_CHARGE] =
        {
            .name = COMPOUND_STRING("FLAME CHARGE"),
            .description = COMPOUND_STRING(
                "Attacks in a cloak of\n"
                "flames. Raises Speed."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_PLUS_1,
                .self = TRUE,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_BETTER_WITH_GOOD_CONDITION,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FlameCharge,
        },

    [MOVE_LOW_SWEEP] =
        {
            .name = COMPOUND_STRING("LOW SWEEP"),
            .description = COMPOUND_STRING(
                "Attacks the foe's legs\n"
                "lowering its Speed."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 65 : 60,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LowSweep,
        },

    [MOVE_STORED_POWER] =
        {
            .name = COMPOUND_STRING("STORED POWER"),
            .description = COMPOUND_STRING(
                "The higher the user's stats\n"
                "the more damage caused."),
            .effect = EFFECT_STORED_POWER,
            .power = 20,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_BETTER_WITH_GOOD_CONDITION,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_AMNESIA, COMBO_STARTER_HONE_CLAWS, COMBO_STARTER_CALM_MIND, COMBO_STARTER_NASTY_PLOT},
            .battleAnimScript = gBattleAnimMove_StoredPower,
        },

    [MOVE_QUICK_GUARD] =
        {
            .name = COMPOUND_STRING("QUICK GUARD"),
            .description = COMPOUND_STRING(
                "Evades priority attacks\n"
                "for one turn."),
            .effect = EFFECT_PROTECT,
            .power = 0,
            .type = TYPE_FIGHTING,
            .accuracy = 0,
            .pp = 15,
            .target = TARGET_USER,
            .priority = 3,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .protectMethod = PROTECT_QUICK_GUARD, },
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_QuickGuard,
        },

    [MOVE_ALLY_SWITCH] =
        {
            .name = COMPOUND_STRING("ALLY SWITCH"),
            .description = COMPOUND_STRING(
                "The user switches places\n"
                "with its partner."),
            .effect = EFFECT_ALLY_SWITCH,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 15,
            .target = TARGET_USER,
            .priority = B_UPDATED_MOVE_DATA >= GEN_7 ? 2 : 1,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_2 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_SCRAMBLE_NEXT_TURN_ORDER,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_AllySwitch,
        },

    [MOVE_SCALD] =
        {
            .name = COMPOUND_STRING("SCALD"),
            .description = COMPOUND_STRING(
                "Shoots boiling water at the\n"
                "foe. May inflict a burn."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .thawsUser = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_MAKE_FOLLOWING_MONS_NERVOUS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = COMBO_STARTER_SCALD,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Scald,
        },

    [MOVE_HEAL_PULSE] =
        {
            .name = COMPOUND_STRING("HEAL PULSE"),
            .description = COMPOUND_STRING(
                "Recovers up to half the\n"
                "target's maximum HP."),
            .effect = EFFECT_HEAL_PULSE,
            .power = 0,
            .type = TYPE_PSYCHIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .magicCoatAffected = TRUE,
            .mirrorMoveBanned = TRUE,
            .healingMove = TRUE,
            .pulseMove = TRUE,
            .contestEffect = CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HealPulse,
        },

    [MOVE_CIRCLE_THROW] =
        {
            .name = COMPOUND_STRING("CIRCLE THROW"),
            .description = sCircleThrowDescription,
            .effect = EFFECT_HIT_SWITCH_TARGET,
            .power = 60,
            .type = TYPE_FIGHTING,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = -6,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_LATER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_ENTRAINMENT, COMBO_STARTER_PLAY_NICE},
            .battleAnimScript = gBattleAnimMove_CircleThrow,
        },

    [MOVE_INCINERATE] =
        {
            .name = COMPOUND_STRING("INCINERATE"),
            .description = COMPOUND_STRING(
                "Burns up Berries and Gems\n"
                "preventing their use."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 60 : 30,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_INCINERATE,
            }),
            .contestEffect = CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Incinerate,
        },

    [MOVE_FINAL_GAMBIT] =
        {
            .name = COMPOUND_STRING("FINAL GAMBIT"),
            .description = COMPOUND_STRING(
                "The user faints to damage\n"
                "the foe equal to its HP."),
            .effect = EFFECT_FINAL_GAMBIT,
            .power = 1,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .explosion = B_UPDATED_MOVE_FLAGS <= GEN_5,
            .mirrorMoveBanned = TRUE,
            .parentalBondBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_GREAT_APPEAL_BUT_NO_MORE_MOVES,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FinalGambit,
        },

    [MOVE_INFERNO] =
        {
            .name = COMPOUND_STRING("INFERNO"),
            .description = COMPOUND_STRING(
                "Powerful and sure to inflict\n"
                "a burn, but inaccurate."),
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_FIRE,
            .accuracy = 50,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_INFERNO,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Inferno,
        },

    [MOVE_WATER_PLEDGE] =
        {
            .name = COMPOUND_STRING("WATER PLEDGE"),
            .description = COMPOUND_STRING(
                "Attacks with a column of\n"
                "water. May make a rainbow."),
            .effect = EFFECT_PLEDGE,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 80 : 50,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_WaterPledge,
        },

    [MOVE_FIRE_PLEDGE] =
        {
            .name = COMPOUND_STRING("FIRE PLEDGE"),
            .description = COMPOUND_STRING(
                "Attacks with a column of\n"
                "fire. May burn the grass."),
            .effect = EFFECT_PLEDGE,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 80 : 50,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FirePledge,
        },

    [MOVE_GRASS_PLEDGE] =
        {
            .name = COMPOUND_STRING("GRASS PLEDGE"),
            .description = COMPOUND_STRING(
                "Attacks with a column of\n"
                "grass. May create a swamp."),
            .effect = EFFECT_PLEDGE,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 80 : 50,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_GrassPledge,
        },

    [MOVE_VOLT_SWITCH] =
        {
            .name = COMPOUND_STRING("VOLT SWITCH"),
            .description = sUTurnDescription,
            .effect = EFFECT_HIT_ESCAPE,
            .power = 70,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE, //CONTEST_EFFECT_QUICKLY_GROW_BORED
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_VoltSwitch,
        },

    [MOVE_ELECTROWEB] =
        {
            .name = COMPOUND_STRING("ELECTROWEB"),
            .description = COMPOUND_STRING(
                "Snares the foes with an\n"
                "electric net. Lowers Speed."),
            .effect = EFFECT_HIT,
            .power = 55,
            .type = TYPE_ELECTRIC,
            .accuracy = 95,
            .pp = 15,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_MON_WITH_JUDGES_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_STRING_SHOT},
            .battleAnimScript = gBattleAnimMove_Electroweb,
        },

    [MOVE_WILD_CHARGE] =
        {
            .name = COMPOUND_STRING("WILD CHARGE"),
            .description = COMPOUND_STRING(
                "An electrical tackle that\n"
                "also hurts the user."),
            .effect = EFFECT_RECOIL,
            .power = 90,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .recoilPercentage = 25 },
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_USER_MORE_EASILY_STARTLED,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_WildCharge,
        },

    [MOVE_HEART_STAMP] =
        {
            .name = COMPOUND_STRING("HEART STAMP"),
            .description = COMPOUND_STRING(
                "A sudden blow after a cute\n"
                "act. May cause flinching."),
            .effect = EFFECT_HIT,
            .power = 60,
            .type = TYPE_PSYCHIC,
            .accuracy = 100,
            .pp = 25,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HeartStamp,
        },

    [MOVE_HORN_LEECH] =
        {
            .name = COMPOUND_STRING("HORN LEECH"),
            .description = sMegaDrainDescription,
            .effect = EFFECT_ABSORB,
            .power = 75,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .argument = { .absorbPercentage = 50 },
            .makesContact = TRUE,
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HornLeech,
        },

    [MOVE_SACRED_SWORD] =
        {
            .name = COMPOUND_STRING("SACRED SWORD"),
            .description = sChipAwayDescription,
            .effect = EFFECT_HIT,
            .power = 90,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_6 ? 15 : 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .ignoresTargetDefenseEvasionStages = TRUE,
            .slicingMove = TRUE,
            .contestEffect = CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SacredSword,
        },

    [MOVE_RAZOR_SHELL] =
        {
            .name = COMPOUND_STRING("RAZOR SHELL"),
            .description = COMPOUND_STRING(
                "Tears at the foe with sharp\n"
                "shells. May lower Defense."),
            .effect = EFFECT_HIT,
            .power = 75,
            .type = TYPE_WATER,
            .accuracy = 95,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .slicingMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_DEF_MINUS_1,
                .chance = 50,
            }),
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_RazorShell,
        },

    [MOVE_HEAT_CRASH] =
        {
            .name = COMPOUND_STRING("HEAT CRASH"),
            .description = sHeavySlamDescription,
            .effect = EFFECT_HEAT_CRASH,
            .power = 1,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .minimizeDoubleDamage = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_HeatCrash,
        },

    [MOVE_LEAF_TORNADO] =
        {
            .name = COMPOUND_STRING("LEAF TORNADO"),
            .description = COMPOUND_STRING(
                "Circles the foe with leaves\n"
                "to damage and cut accuracy."),
            .effect = EFFECT_HIT,
            .power = 65,
            .type = TYPE_GRASS,
            .accuracy = 90,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ACC_MINUS_1,
                .chance = 50,
            }),
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LeafTornado,
        },

    [MOVE_COTTON_GUARD] =
        {
            .name = COMPOUND_STRING("COTTON GUARD"),
            .description = COMPOUND_STRING(
                "Wraps its body in cotton.\n"
                "Drastically raises Defense."),
            .effect = EFFECT_DEFENSE_UP_3,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_RESET_STATS },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_CottonGuard,
        },

    [MOVE_TAIL_SLAP] =
        {
            .name = COMPOUND_STRING("TAIL SLAP"),
            .description = COMPOUND_STRING(
                "Strikes the foe with its\n"
                "tail 2 to 5 times."),
            .effect = EFFECT_HIT,
            .power = 25,
            .type = TYPE_NORMAL,
            .accuracy = 85,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .multiHit = TRUE,
            .makesContact = TRUE,
            .contestEffect = CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_TailSlap,
        },

    [MOVE_HURRICANE] =
        {
            .name = COMPOUND_STRING("HURRICANE"),
            .description = COMPOUND_STRING(
                "Traps the foe in a fierce\n"
                "wind. May cause confusion."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_6 ? 110 : 120,
            .type = TYPE_FLYING,
            .accuracy = 70,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .windMove = TRUE,
            .damagesAirborne = TRUE,
            .alwaysHitsInRain = TRUE,
            .accuracy50InSun = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_CONFUSION,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Hurricane,
        },

    [MOVE_SEARING_SHOT] =
        {
            .name = COMPOUND_STRING("SEARING SHOT"),
            .description = sLavaPlumeDescription,
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_FIRE,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .ballisticMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SearingShot,
        },

    [MOVE_SECRET_SWORD] =
        {
            .name = COMPOUND_STRING("SECRET SWORD"),
            .description = COMPOUND_STRING(
                "Cuts with a long horn that\n"
                "does physical damage."),
            .effect = EFFECT_PSYSHOCK,
            .power = 85,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .slicingMove = TRUE,
            .metronomeBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_BEAUTIFUL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SecretSword,
        },

    [MOVE_BOLT_STRIKE] =
        {
            .name = COMPOUND_STRING("BOLT STRIKE"),
            .description = COMPOUND_STRING(
                "Strikes with a great amount\n"
                "of lightning. May paralyze."),
            .effect = EFFECT_HIT,
            .power = 130,
            .type = TYPE_ELECTRIC,
            .accuracy = 85,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 20,
            }),
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_BoltStrike,
        },

    [MOVE_BLUE_FLARE] =
        {
            .name = COMPOUND_STRING("BLUE FLARE"),
            .description = COMPOUND_STRING(
                "Engulfs the foe in a blue\n"
                "flame. May inflict a burn."),
            .effect = EFFECT_HIT,
            .power = 130,
            .type = TYPE_FIRE,
            .accuracy = 85,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 20,
            }),
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_BlueFlare,
        },

    [MOVE_FUSION_BOLT] =
        {
            .name = COMPOUND_STRING("FUSION BOLT"),
            .description = COMPOUND_STRING(
                "Summons a thunderbolt.\n"
                "Works well with a fireball."),
            .effect = EFFECT_FUSION_COMBO,
            .power = 100,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_LATER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FusionBolt,
        },

    [MOVE_MAT_BLOCK] =
        {
            .name = COMPOUND_STRING("MAT BLOCK"),
            .description = COMPOUND_STRING(
                "Evades damaging moves.\n"
                "Only works on 1st turn."),
            .effect = EFFECT_MAT_BLOCK,
            .power = 0,
            .type = TYPE_FIGHTING,
            .accuracy = 0,
            .pp = 15,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .protectMethod = PROTECT_MAT_BLOCK, },
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MatBlock,
        },

    [MOVE_ION_DELUGE] =
        {
            .name = COMPOUND_STRING("ION DELUGE"),
            .description = COMPOUND_STRING(
                "Electrifies Normal-type\n"
                "moves with charged atoms."),
            .effect = EFFECT_ION_DELUGE,
            .power = 0,
            .type = TYPE_ELECTRIC,
            .accuracy = 0,
            .pp = 25,
            .target = TARGET_FIELD,
            .priority = 1,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_DONT_EXCITE_AUDIENCE,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_IonDeluge,
        },

    [MOVE_PARABOLIC_CHARGE] =
        {
            .name = COMPOUND_STRING("PARABOLIC CHARGE"),
            .description = COMPOUND_STRING(
                "Damages adjacent Pokémon\n"
                "and heals up by half of it."),
            .effect = EFFECT_ABSORB,
            .power = B_UPDATED_MOVE_DATA >= GEN_7 ? 65 : 50,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .absorbPercentage = 50 },
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_PARABOLIC_CHARGE,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_ParabolicCharge,
        },

    [MOVE_FORESTS_CURSE] =
        {
            .name = COMPOUND_STRING("FOREST'S CURSE"),
            .description = COMPOUND_STRING(
                "Puts a curse on the foe,\n"
                "adding the Grass type."),
            .effect = EFFECT_THIRD_TYPE,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .type = TYPE_GRASS },
            .zMove = { .effect = Z_EFFECT_ALL_STATS_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_MONS_WITH_GOOD_APPEALS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_ForestsCurse,
        },

    [MOVE_PETAL_BLIZZARD] =
        {
            .name = COMPOUND_STRING("PETAL BLIZZARD"),
            .description = COMPOUND_STRING(
                "Stirs up a violent storm\n"
                "of petals to attack all."),
            .effect = EFFECT_HIT,
            .power = 90,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .windMove = TRUE,
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_PetalBlizzard,
        },

    [MOVE_FREEZE_DRY] =
        {
            .name = COMPOUND_STRING("FREEZE-DRY"),
            .description = COMPOUND_STRING(
                "Super effective on Water-\n"
            #if B_USE_FROSTBITE == TRUE
                "types. May cause frostbite."),
            #else
                "types. May cause freezing."),
            #endif
            .effect = EFFECT_SUPER_EFFECTIVE_ON_ARG,
            .power = 70,
            .type = TYPE_ICE,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .type = TYPE_WATER },
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FREEZE_OR_FROSTBITE,
                .chance = 10,
            }),
            .contestEffect = CONTEST_EFFECT_REPETITION_NOT_BORING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FreezeDry,
        },

    [MOVE_GRASSY_TERRAIN] =
        {
            .name = COMPOUND_STRING("GRASSY TERRAIN"),
            .description = COMPOUND_STRING(
                "The ground turns to grass\n"
                "for 5 turns. Restores HP."),
            .effect = EFFECT_GRASSY_TERRAIN,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_FIELD,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED, //CONTEST_EFFECT_EXCITES_AUDIENCE_MORE_IF_FIRST
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = COMBO_STARTER_GRASSY_TERRAIN,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_GrassyTerrain,
        },

    [MOVE_ELECTRIFY] =
        {
            .name = COMPOUND_STRING("ELECTRIFY"),
            .description = COMPOUND_STRING(
                "Electrifies the foe, making\n"
                "its next move Electric-type."),
            .effect = EFFECT_ELECTRIFY,
            .power = 0,
            .type = TYPE_ELECTRIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPATK_UP_1 },
            .contestEffect = CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_PARABOLIC_CHARGE},
            .battleAnimScript = gBattleAnimMove_Electrify,
        },

    [MOVE_STEAM_ERUPTION] =
        {
            .name = COMPOUND_STRING("STEAM ERUPTION"),
            .description = COMPOUND_STRING(
                "Immerses the foe in heated\n"
                "steam. May inflict a burn."),
            .effect = EFFECT_HIT,
            .power = 110,
            .type = TYPE_WATER,
            .accuracy = 95,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .thawsUser = TRUE,
            .metronomeBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_BURN,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING, //CONTEST_EFFECT_EXCITES_AUDIENCE_MORE_IF_LAST
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SCALD},
            .battleAnimScript = gBattleAnimMove_SteamEruption,
        },

    [MOVE_WATER_SHURIKEN] =
        {
            .name = COMPOUND_STRING("WATER SHURIKEN"),
            .description = COMPOUND_STRING(
                "Throws 2 to 5 stars that\n"
                "are sure to strike first."),
            .effect = EFFECT_SPECIES_POWER_OVERRIDE,
            .power = 15,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 1,
            .category = B_UPDATED_MOVE_DATA >= GEN_7 ? DAMAGE_CATEGORY_SPECIAL : DAMAGE_CATEGORY_PHYSICAL,
            .argument = {
                .speciesPowerOverride.species = SPECIES_GRENINJA_ASH,
                .speciesPowerOverride.power = 20,
                .speciesPowerOverride.numOfHits = 3
            },
            .multiHit = TRUE,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_EARLIER,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_WaterShuriken,
        },

    [MOVE_SPIKY_SHIELD] =
        {
            .name = COMPOUND_STRING("SPIKY SHIELD"),
            .description = COMPOUND_STRING(
                "Evades attack, and damages\n"
                "the foe if struck."),
            .effect = EFFECT_PROTECT,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 4,
            .category = DAMAGE_CATEGORY_STATUS,
            .argument = { .protectMethod = PROTECT_SPIKY_SHIELD },
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .metronomeBanned = TRUE,
            .copycatBanned = TRUE,
            .assistBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_AVOID_STARTLE,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SpikyShield,
        },

    [MOVE_EERIE_IMPULSE] =
        {
            .name = COMPOUND_STRING("EERIE IMPULSE"),
            .description = COMPOUND_STRING(
                "Exposes the foe to a pulse\n"
                "that sharply cuts Sp. Atk."),
            .effect = EFFECT_SPECIAL_ATTACK_DOWN_2,
            .power = 0,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_FRONT_MON,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_EerieImpulse,
        },

    [MOVE_MAGNETIC_FLUX] =
        {
            .name = COMPOUND_STRING("MAGNETIC FLUX"),
            .description = COMPOUND_STRING(
                "Boosts the defenses of\n"
                "those with Plus or Minus."),
            .effect = EFFECT_MAGNETIC_FLUX,
            .power = 0,
            .type = TYPE_ELECTRIC,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPDEF_UP_1 },
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_IMPROVE_CONDITION_PREVENT_NERVOUSNESS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_MagneticFlux,
        },

    [MOVE_ELECTRIC_TERRAIN] =
        {
            .name = COMPOUND_STRING("ELECTRIC TERRAIN"),
            .description = COMPOUND_STRING(
                "Electrifies the ground for\n"
                "5 turns. Prevents sleep."),
            .effect = EFFECT_ELECTRIC_TERRAIN,
            .power = 0,
            .type = TYPE_ELECTRIC,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_FIELD,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_SPD_UP_1 },
            .ignoresProtect = TRUE,
            .mirrorMoveBanned = TRUE,
            .skyBattleBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED, //CONTEST_EFFECT_EXCITES_AUDIENCE_MORE_IF_FIRST
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = COMBO_STARTER_ELECTRIC_TERRAIN,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_ElectricTerrain,
        },

    [MOVE_NUZZLE] =
        {
            .name = COMPOUND_STRING("NUZZLE"),
            .description = COMPOUND_STRING(
                "Rubs its cheeks against\n"
                "the foe, paralyzing it."),
            .effect = EFFECT_HIT,
            .power = 20,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_Nuzzle,
        },

    [MOVE_ORIGIN_PULSE] =
        {
            .name = COMPOUND_STRING("ORIGIN PULSE"),
            .description = COMPOUND_STRING(
                "Beams of glowing blue light\n"
                "blast both foes."),
            .effect = EFFECT_HIT,
            .power = 110,
            .type = TYPE_WATER,
            .accuracy = 85,
            .pp = 10,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .pulseMove = TRUE,
            .metronomeBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST, //CONTEST_EFFECT_EXCITES_AUDIENCE_MORE_IF_FIRST
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_OriginPulse,
        },

    [MOVE_SPARKLING_ARIA] =
        {
            .name = COMPOUND_STRING("SPARKLING ARIA"),
            .description = COMPOUND_STRING(
                "Sings with bubbles. Cures\n"
                "burns on contact."),
            .effect = EFFECT_HIT,
            .power = 90,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_FOES_AND_ALLY,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .status = STATUS1_BURN },
            .ignoresSubstitute = B_UPDATED_MOVE_FLAGS >= GEN_6,
            .soundMove = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_REMOVE_STATUS,
                .sheerForceOverride = TRUE,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SCALD},
            .battleAnimScript = gBattleAnimMove_SparklingAria,
        },

    [MOVE_STRENGTH_SAP] =
        {
            .name = COMPOUND_STRING("STRENGTH SAP"),
            .description = COMPOUND_STRING(
                "Saps the foe's Attack to\n"
                "heal HP, then drops Attack."),
            .effect = EFFECT_STRENGTH_SAP,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .magicCoatAffected = TRUE,
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .contestEffect = CONTEST_EFFECT_APPEAL_AS_GOOD_AS_PREV_ONES,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_StrengthSap,
        },

    [MOVE_SOLAR_BLADE] =
        {
            .name = COMPOUND_STRING("SOLAR BLADE"),
            .description = COMPOUND_STRING(
                "Charges first turn, then\n"
                "chops with a blade of light."),
            .effect = EFFECT_SOLAR_BEAM,
            .power = 125,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .slicingMove = TRUE,
            .sleepTalkBanned = TRUE,
            .instructBanned = TRUE,
            .argument.twoTurnAttack = { .stringId = STRINGID_PKMNTOOKSUNLIGHT, .weather = B_WEATHER_SUN },
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_SUNNY_DAY},
            .battleAnimScript = gBattleAnimMove_SolarBlade,
        },

    [MOVE_LEAFAGE] =
        {
            .name = COMPOUND_STRING("LEAFAGE"),
            .description = COMPOUND_STRING(
                "Attacks with a flurry of\n"
                "small leaves."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 40,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GROWTH},
            .battleAnimScript = gBattleAnimMove_Leafage,
        },

    [MOVE_LUNGE] =
        {
            .name = COMPOUND_STRING("LUNGE"),
            .description = COMPOUND_STRING(
                "Lunges at the foe to lower\n"
                "its Attack stat."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_BUG,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ATK_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Lunge,
        },

    [MOVE_TROP_KICK] =
        {
            .name = COMPOUND_STRING("TROP KICK"),
            .description = COMPOUND_STRING(
                "An intense kick from the\n"
                "tropics. Lowers Attack."),
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ATK_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_TropKick,
        },

    [MOVE_LIQUIDATION] =
        {
            .name = COMPOUND_STRING("LIQUIDATION"),
            .description = COMPOUND_STRING(
                "Slams the foe with water.\n"
                "Can lower Defense."),
            .effect = EFFECT_HIT,
            .power = 85,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_DEF_MINUS_1,
                .chance = 20,
            }),
            .contestEffect = CONTEST_EFFECT_SHIFT_JUDGE_ATTENTION,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_RAIN_DANCE},
            .battleAnimScript = gBattleAnimMove_Liquidation,
        },

    [MOVE_TEARFUL_LOOK] =
        {
            .name = COMPOUND_STRING("TEARFUL LOOK"),
            .description = COMPOUND_STRING(
                "The user tears up, dropping\n"
                "Attack and Sp. Attack."),
            .effect = EFFECT_NOBLE_ROAR,
            .power = 0,
            .type = TYPE_NORMAL,
            .accuracy = 0,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .zMove = { .effect = Z_EFFECT_DEF_UP_1 },
            .ignoresProtect = TRUE,
            .magicCoatAffected = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_LAST,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_TearfulLook,
        },

    [MOVE_ZING_ZAP] =
        {
            .name = COMPOUND_STRING("ZING ZAP"),
            .description = COMPOUND_STRING(
                "An electrified impact that\n"
                "can cause flinching."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_FLINCH,
                .chance = 30,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_CHARGE},
            .battleAnimScript = gBattleAnimMove_ZingZap,
        },

    [MOVE_PLASMA_FISTS] =
        {
            .name = COMPOUND_STRING("PLASMA FISTS"),
            .description = COMPOUND_STRING(
                "Hits with electrical fists.\n"
                "Normal moves turn Electric."),
            .effect = EFFECT_HIT,
            .power = 100,
            .type = TYPE_ELECTRIC,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .punchingMove = TRUE,
            .metronomeBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_WORSEN_CONDITION_OF_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_ION_DELUGE,
            }),
            .battleAnimScript = gBattleAnimMove_PlasmaFists,
        },

    [MOVE_SPLISHY_SPLASH] =
        {
            .name = COMPOUND_STRING("SPLISHY SPLASH"),
            .description = COMPOUND_STRING(
                "A huge electrified wave that\n"
                "may paralyze the foes."),
            .effect = EFFECT_HIT,
            .power = 90,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 15,
            .target = TARGET_BOTH,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .mirrorMoveBanned = B_UPDATED_MOVE_FLAGS < GEN_8,
            .metronomeBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_PARALYSIS,
                .chance = 30,
            }),
            .battleAnimScript = gBattleAnimMove_SplishySplash,
        },

    [MOVE_BOUNCY_BUBBLE] =
        {
            .name = COMPOUND_STRING("BOUNCY BUBBLE"),
            .description = COMPOUND_STRING(
                "Attack that absorbs\n"
            #if B_UPDATED_MOVE_DATA >= GEN_8
                "all the damage inflicted."),
            #else
                "half the damage inflicted."),
            #endif
            .effect = EFFECT_ABSORB,
            .power = B_UPDATED_MOVE_DATA >= GEN_8 ? 60 : 90,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_8 ? 20 : 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .argument = { .absorbPercentage = B_UPDATED_MOVE_DATA >= GEN_8 ? 100 : 50 },
            .mirrorMoveBanned = B_UPDATED_MOVE_FLAGS < GEN_8,
            .metronomeBanned = TRUE,
            .healingMove = B_HEAL_BLOCKING >= GEN_6,
            .battleAnimScript = gBattleAnimMove_BouncyBubble,
        },

    [MOVE_SAPPY_SEED] =
        {
            .name = COMPOUND_STRING("SAPPY SEED"),
            .description = COMPOUND_STRING(
                "Giant stalk scatters seeds\n"
                "that drain HP every turn."),
            .effect = EFFECT_HIT,
            .power = B_UPDATED_MOVE_DATA >= GEN_8 ? 100 : 90,
            .type = TYPE_GRASS,
            .accuracy = B_UPDATED_MOVE_DATA >= GEN_8 ? 90 : 100,
            .pp = B_UPDATED_MOVE_DATA >= GEN_8 ? 10 : 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .mirrorMoveBanned = B_UPDATED_MOVE_FLAGS < GEN_8,
            .magicCoatAffected = TRUE,
            .metronomeBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_LEECH_SEED,
            }),
            .battleAnimScript = gBattleAnimMove_SappySeed,
        },

    [MOVE_SNIPE_SHOT] =
        {
            .name = COMPOUND_STRING("SNIPE SHOT"),
            .description = COMPOUND_STRING(
                "The user ignores effects\n"
                "that draw in moves."),
            .effect = EFFECT_SNIPE_SHOT,
            .power = 80,
            .type = TYPE_WATER,
            .accuracy = 100,
            .criticalHitStage = B_UPDATED_MOVE_DATA >= GEN_3 ? 1 : 2,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .contestEffect = CONTEST_EFFECT_STARTLE_MONS_SAME_TYPE_APPEAL,
            .contestCategory = CONTEST_CATEGORY_BEAUTY,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_SnipeShot,
        },

    [MOVE_FISHIOUS_REND] =
        {
            .name = COMPOUND_STRING("FISHIOUS REND"),
            .description = COMPOUND_STRING(
                "Double power if the user\n"
                "moves before the target."),
            .effect = EFFECT_BOLT_BEAK,
            .power = 85,
            .type = TYPE_WATER,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .bitingMove = TRUE,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_FishiousRend,
        },

    [MOVE_DRUM_BEATING] =
        {
            .name = COMPOUND_STRING("DRUM BEATING"),
            .description = COMPOUND_STRING(
                "Plays a drum to attack.\n"
                "The foe's Speed is lowered."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .metronomeBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_BADLY_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_DrumBeating,
        },

    [MOVE_BRANCH_POKE] =
        {
            .name = COMPOUND_STRING("BRANCH POKE"),
            .description = COMPOUND_STRING(
                "The user pokes the target\n"
                "with a pointed branch."),
            .effect = EFFECT_HIT,
            .power = 40,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 40,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .metronomeBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_COOL,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_BranchPoke,
        },

    [MOVE_APPLE_ACID] =
        {
            .name = COMPOUND_STRING("APPLE ACID"),
            .description = COMPOUND_STRING(
                "Attacks with tart apple acid\n"
                "to lower the foe's Sp. Def."),
            .effect = EFFECT_HIT,
            .power = 80,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .metronomeBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SP_DEF_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_AppleAcid,
        },

    [MOVE_GRAV_APPLE] =
        {
            .name = COMPOUND_STRING("GRAV APPLE"),
            .description = COMPOUND_STRING(
                "Drops an apple from above.\n"
                "Lowers the foe's Defense."),
            .effect = EFFECT_GRAV_APPLE,
            .power = 80,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .metronomeBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_DEF_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_STARTLE_PREV_MONS,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_GravApple,
        },

    [MOVE_LIFE_DEW] =
        {
            .name = COMPOUND_STRING("LIFE DEW"),
            .description = COMPOUND_STRING(
                "Scatters water to restore\n"
                "the HP of itself and allies."),
            .effect = EFFECT_LIFE_DEW,
            .power = 0,
            .type = TYPE_WATER,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .snatchAffected = TRUE,
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .healingMove = TRUE,
            .metronomeBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING,
            .contestCategory = CONTEST_CATEGORY_CUTE,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_LifeDew,
        },

    [MOVE_GRASSY_GLIDE] =
        {
            .name = COMPOUND_STRING("GRASSY GLIDE"),
            .description = COMPOUND_STRING(
                "Gliding on ground, hits. Goes\n"
                "first on Grassy Terrain."),
            .effect = EFFECT_GRASSY_GLIDE,
            .power = B_UPDATED_MOVE_DATA >= GEN_9 ? 55 : 70,
            .type = TYPE_GRASS,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .skyBattleBanned = B_EXTRAPOLATED_MOVE_FLAGS,
            .contestEffect = CONTEST_EFFECT_NEXT_APPEAL_EARLIER,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {COMBO_STARTER_GRASSY_TERRAIN},
            .battleAnimScript = gBattleAnimMove_GrassyGlide,
        },

    [MOVE_POLTERGEIST] =
        {
            .name = COMPOUND_STRING("POLTERGEIST"),
            .description = COMPOUND_STRING(
                "Control foe's item to attack.\n"
                "Fails if foe has no item."),
            .effect = EFFECT_POLTERGEIST,
            .power = 110,
            .type = TYPE_GHOST,
            .accuracy = 90,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .contestEffect = CONTEST_EFFECT_BETTER_IF_FIRST,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_Poltergeist,
        },

    [MOVE_JUNGLE_HEALING] =
        {
            .name = COMPOUND_STRING("JUNGLE HEALING"),
            .description = COMPOUND_STRING(
                "Heals HP and status of\n"
                "itself and allies in battle."),
            .effect = EFFECT_JUNGLE_HEALING,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_USER,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .ignoresProtect = TRUE,
            .ignoresSubstitute = TRUE,
            .mirrorMoveBanned = TRUE,
            .healingMove = TRUE,
            .metronomeBanned = TRUE,
            .contestEffect = CONTEST_EFFECT_QUALITY_DEPENDS_ON_TIMING,
            .contestCategory = CONTEST_CATEGORY_SMART,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_JungleHealing,
        },

    [MOVE_THUNDEROUS_KICK] =
        {
            .name = COMPOUND_STRING("THUNDEROUS KICK"),
            .description = COMPOUND_STRING(
                "Uses a lightning-like kick\n"
                "to hit. Lowers foe's Defense."),
            .effect = EFFECT_HIT,
            .power = 90,
            .type = TYPE_FIGHTING,
            .accuracy = 100,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .metronomeBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_DEF_MINUS_1,
                .chance = 100,
            }),
            .contestEffect = CONTEST_EFFECT_HIGHLY_APPEALING,
            .contestCategory = CONTEST_CATEGORY_TOUGH,
            .contestComboStarterId = 0,
            .contestComboMoves = {0},
            .battleAnimScript = gBattleAnimMove_ThunderousKick,
        },

    [MOVE_CHLOROBLAST] =
        {
            .name = COMPOUND_STRING("CHLOROBLAST"),
            .description = COMPOUND_STRING(
                "A user-hurting blast of\n"
                "amassed chlorophyll."),
            .effect = EFFECT_CHLOROBLAST,
            .power = B_UPDATED_MOVE_DATA >= GEN_9 ? 150 : 120,
            .type = TYPE_GRASS,
            .accuracy = 95,
            .pp = 5,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_SPECIAL,
            .battleAnimScript = gBattleAnimMove_Chloroblast,
        },

    [MOVE_SPICY_EXTRACT] =
        {
            .name = COMPOUND_STRING("SPICY EXTRACT"),
            .description = COMPOUND_STRING(
                "Sharply ups target's Attack,\n"
                "harshly lowers its Defense."),
            .effect = EFFECT_SPICY_EXTRACT,
            .power = 0,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 15,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_STATUS,
            .magicCoatAffected = TRUE,
            .metronomeBanned = TRUE,
            .battleAnimScript = gBattleAnimMove_SpicyExtract,
        },

    [MOVE_FLOWER_TRICK] =
        {
            .name = COMPOUND_STRING("FLOWER TRICK"),
            .description = COMPOUND_STRING(
                "Rigged bouquet. Always gets\n"
                "a critical hit, never missing."),
            .effect = EFFECT_HIT,
            .power = 70,
            .type = TYPE_GRASS,
            .accuracy = 0,
            .pp = 10,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .alwaysCriticalHit = TRUE,
            .battleAnimScript = gBattleAnimMove_FlowerTrick,
        },

    [MOVE_POUNCE] =
        {
            .name = COMPOUND_STRING("POUNCE"),
            .description = COMPOUND_STRING(
                "The user pounces on the foe,\n"
                "lowering its Speed."),
            .effect = EFFECT_HIT,
            .power = 50,
            .type = TYPE_BUG,
            .accuracy = 100,
            .pp = 20,
            .target = TARGET_SELECTED,
            .priority = 0,
            .category = DAMAGE_CATEGORY_PHYSICAL,
            .makesContact = TRUE,
            .metronomeBanned = TRUE,
            .additionalEffects = ADDITIONAL_EFFECTS({
                .moveEffect = MOVE_EFFECT_SPD_MINUS_1,
                .chance = 100,
            }),
            .battleAnimScript = gBattleAnimMove_Pounce,
        },

};
