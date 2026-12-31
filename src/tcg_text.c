#include "global.h"
#include "tcg.h"
#include "tcg_message.h"
#include "pokemon.h"
#include "item.h"
#include "constants/characters.h"

// Defined in src/text.c. Declared here so the host harness can link tcg_text.c
// without pulling in the full engine text renderer.
s32 GetStringWidth(u8 fontId, const u8 *str, s16 letterSpacing);

// Cards that only show their species name or their mapped item name keep
// .name = NULL in the catalog. Return the canonical uppercase species/item
// text directly, matching the HnS non-TCG tables so no name is stored twice.
const u8 *TcgCard_GetName(const struct TcgCardInfo *info)
{
    if (info == NULL)
        return NULL;
    if (info->name != NULL)
        return info->name;
    if (info->species == SPECIES_NONE)
    {
        if (info->equivItemId != ITEM_NONE)
            return GetItemName((enum Item)info->equivItemId);
        return NULL;
    }
    return GetSpeciesName(info->species);
}

// Trainer cards whose text exactly matches their mapped item row keep
// .description = NULL and read the canonical item description at runtime.
const u8 *TcgCard_GetDescription(const struct TcgCardInfo *info)
{
    if (info == NULL)
        return NULL;
    if (info->description != NULL)
        return info->description;
    if (info->equivItemId != ITEM_NONE)
        return GetItemDescription((enum Item)info->equivItemId);
    return NULL;
}

static bool8 TcgIsPokemonWord(const u8 *text)
{
    return text[0] == CHAR_P
        && text[1] == CHAR_o
        && text[2] == CHAR_k
        && text[3] == CHAR_e_ACUTE
        && text[4] == CHAR_m
        && text[5] == CHAR_o
        && text[6] == CHAR_n;
}

// Replace the rightmost remaining "Pokémon" in [lineStart, *out) with the
// two-glyph PKMN form until the line fits maxWidthPx.
static bool8 TcgCompactRightmostPokemon(u8 *dst, u32 *out, u32 lineStart)
{
    u32 i;
    s32 match = -1;

    for (i = lineStart; i + 7 <= *out; i++)
    {
        if (TcgIsPokemonWord(&dst[i]))
            match = (s32)i;
    }
    if (match < 0)
        return FALSE;

    dst[match] = CHAR_PK;
    dst[match + 1] = CHAR_MN;
    memmove(&dst[match + 2], &dst[match + 7], (*out - (u32)(match + 7)) + 1);
    *out -= 5;
    return TRUE;
}

// TCG card/move descriptions keep the full word "Pokémon" whenever the line
// fits the caller's text box. Only lines that would overflow fall back to the
// compact PKMN glyph pair, one occurrence at a time. maxWidthPx == 0 disables
// compaction entirely. The replacement happens at display time: bag, summary,
// shop and battle all call this helper on the shared description source, so
// there is only one copy of each description in ROM and every screen stays in
// sync.
u8 *TcgFormatCardText(const u8 *src, u8 *dst, u32 dstSize, u32 fontId, u32 maxWidthPx)
{
    u32 in = 0;
    u32 out = 0;
    u32 lineStart = 0;

    if (dst == NULL || dstSize == 0)
        return dst;
    if (src == NULL)
    {
        dst[0] = EOS;
        return dst;
    }

    while (src[in] != EOS && out + 1 < dstSize)
    {
        u8 ch = src[in++];

        if (ch == CHAR_NEWLINE)
        {
            dst[out] = EOS;
            if (maxWidthPx != 0)
            {
                while (GetStringWidth((u8)fontId, &dst[lineStart], 0) > maxWidthPx)
                {
                    if (!TcgCompactRightmostPokemon(dst, &out, lineStart))
                        break;
                    dst[out] = EOS;
                }
            }
            if (out + 1 < dstSize)
                dst[out++] = CHAR_NEWLINE;
            lineStart = out;
        }
        else
        {
            dst[out++] = ch;
        }
    }

    dst[out] = EOS;
    if (maxWidthPx != 0)
    {
        while (GetStringWidth((u8)fontId, &dst[lineStart], 0) > maxWidthPx)
        {
            if (!TcgCompactRightmostPokemon(dst, &out, lineStart))
                break;
            dst[out] = EOS;
        }
    }
    return dst;
}

const u8 *TcgCard_GetDescriptionText(const struct TcgCardInfo *info, u8 *dst, u32 dstSize, u32 fontId, u32 maxWidthPx)
{
    const u8 *src = TcgCard_GetDescription(info);

    if (src == NULL)
        return NULL;
    return TcgFormatCardText(src, dst, dstSize, fontId, maxWidthPx);
}

// Static-lifetime TCG message strings. Keeping these as real arrays (rather
// than COMPOUND_STRING temporaries) lets callers return or retain pointers safely.

const u8 TCG_TEXT_POWER_POSSESSIVE[] = _("'s\n");
const u8 TCG_TEXT_POWER_SUFFIX[] = _("!");
const u8 TCG_TEXT_EFFECT_RESOLVED[] = _("'s\neffect resolved!");
const u8 TCG_TEXT_NO_EFFECT[] = _("But it had no effect!");
const u8 TCG_TEXT_DREW_CARDS[] = _(" drew\ncards!");
const u8 TCG_TEXT_COMPUTER_ERROR_RESULT[] = _("Both players drew\n5 cards; turn ends!");
const u8 TCG_TEXT_LASS_RESULT[] = _("Both players shuffled\nTrainer cards!");
const u8 TCG_TEXT_RECOVERED_CARD[] = _(" recovered\na card!");
const u8 TCG_TEXT_SHUFFLED_HAND[] = _(" shuffled their\nhand into the deck!");
const u8 TCG_TEXT_RESTORED[] = _(" restored\n");
const u8 TCG_TEXT_HP_SUFFIX[] = _("'s HP!");
const u8 TCG_TEXT_CURED[] = _(" cured\n");
const u8 TCG_TEXT_CURED_SUFFIX[] = _("!");
const u8 TCG_TEXT_CURED_SLEEP[] = _(" woke up!");
const u8 TCG_TEXT_STILL_ASLEEP[] = _(" is fast\nasleep.");
const u8 TCG_TEXT_CURED_PARALYSIS[] = _(" was cured\nof paralysis!");
const u8 TCG_TEXT_BETWEEN_TURNS[] = _("Between Turns.");
const u8 TCG_TEXT_FAINTED[] = _(" fainted!");
const u8 TCG_TEXT_CONFUSED[] = _(" became\nconfused!");
const u8 TCG_TEXT_ASLEEP[] = _(" fell\nasleep!");
const u8 TCG_TEXT_PARALYZED[] = _(" is now\nparalyzed!");
const u8 TCG_TEXT_POISONED[] = _(" was\npoisoned!");
const u8 TCG_TEXT_BURNED[] = _(" was\nburned!");
const u8 TCG_TEXT_CURED_BURN[] = _(" was healed\nof its burn!");
const u8 TCG_TEXT_POWERS_BLOCKED[] = _("Abilities are\nblocked!");
const u8 TCG_TEXT_PASSIVE_POWER[] = _("This Ability is\npassive.");
const u8 TCG_TEXT_RETURNED_TO_HAND[] = _(" returned\nto your hand!");
const u8 TCG_TEXT_SHUFFLED_INTO_DECK[] = _(" shuffled\ninto the deck!");
const u8 TCG_TEXT_CANNOT_RETREAT[] = _("It can't retreat\nright now!");
const u8 TCG_TEXT_NO_BENCH[] = _("There's no one\non the Bench.");
const u8 TCG_TEXT_RETREAT_CHOOSE_BENCH[] = _("Choose a Benched\nPokémon to switch with!");
const u8 TCG_TEXT_NOT_ENOUGH_ENERGY[] = _("Not enough\nEnergy!");
const u8 TCG_TEXT_MOVE_BLOCKED[] = _("This move can't\nbe used now!");
const u8 TCG_TEXT_ATTACK_ASLEEP[] = _("It can't move because\nit's fast asleep!");
const u8 TCG_TEXT_ATTACK_PARALYZED[] = _("It can't move because\nit's paralyzed!");
const u8 TCG_TEXT_BENCH_CANNOT_ATTACK[] = _("This move can't be used\nfrom the Bench!");
const u8 TCG_TEXT_BENCH_CANNOT_RETREAT[] = _("A Benched Pokémon\ncan't retreat!");
const u8 TCG_TEXT_RETREAT_ALREADY[] = _("It already\nretreated!");
const u8 TCG_TEXT_END_TURN_CONFIRM[] = _("Actions still available.\nEnd the turn?");
const u8 TCG_TEXT_WHERE_SHOULD_PREFIX[] = _("Where should\n");
const u8 TCG_TEXT_WHERE_SHOULD_SUFFIX[] = _(" go?");
const u8 TCG_TEXT_WHO_EVOLVE_PREFIX[] = _("Who should evolve\ninto ");
const u8 TCG_TEXT_WHO_EVOLVE_SUFFIX[] = _("?");
const u8 TCG_TEXT_NO_PKMN_EVOLVE[] = _("There is no Pokémon\nhere to evolve!");
const u8 TCG_TEXT_CANNOT_EVOLVE_INTO_SUFFIX[] = _(" can't evolve\ninto ");
const u8 TCG_TEXT_GOT_BASIC[] = _(" got a Basic\nPokémon!");
const u8 TCG_TEXT_TRAINER_NO_SWITCH_BENCH[] = _("No benched Pokémon\navailable to switch!");
const u8 TCG_TEXT_CHOOSE_NEW_ACTIVE[] = _("Choose your new\nActive Pokémon!");
const u8 TCG_TEXT_MUST_CHOOSE_ACTIVE[] = _("You must choose a\nnew Active Pokémon!");
const u8 TCG_TEXT_PROMOTE_CONFIRM_PREFIX[] = _("Put ");
const u8 TCG_TEXT_PROMOTE_CONFIRM_SUFFIX[] = _(" as your\nnew Active Pokémon?");
const u8 TCG_TEXT_BENCH_SNIPER_PROMPT[] = _("Choose a Benched\nPokémon!");
const u8 TCG_TEXT_HEAL_TARGET_PROMPT[] = _("Choose a Pokémon\nto heal!");
const u8 TCG_TEXT_POWER_TARGET_PROMPT[] = _("Choose a Water\nPokémon!");
const u8 TCG_TEXT_POWER_TARGET_INVALID[] = _("Choose a Water\nPokémon!");
const u8 TCG_TEXT_DRAGGED_OUT[] = _(" was dragged\nout!");
const u8 TCG_TEXT_DEVOLVED[] = _(" devolved!");
const u8 TCG_TEXT_EVOLVED[] = _(" evolved!");
const u8 TCG_TEXT_EVOLVED_INTO[] = _(" evolved into\n");
const u8 TCG_TEXT_ATTACK_ROSE[] = _("'s Attack\nrose!");
const u8 TCG_TEXT_DEFENSE_ROSE[] = _("'s Defense\nrose!");
const u8 TCG_TEXT_EXCLAMATION[] = _("!");
const u8 TCG_TEXT_THE_CARD[] = _("The card");
const u8 TCG_TEXT_A_CARD[] = _("a card");
const u8 TCG_TEXT_ATTACHED[] = _("Attached ");
const u8 TCG_TEXT_ENERGY_ALREADY[] = _("You already attached\nEnergy this turn!");
const u8 TCG_TEXT_TURN1_NO_ATTACK[] = _("You can't attack\non the first turn!");
const u8 TCG_TEXT_TURN1_NO_ENERGY[] = _("No Energy is\navailable this turn!");
const u8 TCG_TEXT_ENERGY_REMOVED[] = _("'s Energy\nwas removed");
const u8 TCG_TEXT_ENERGY_GENERATED[] = _("Generated a\n");
const u8 TCG_TEXT_ENERGY_GENERATED_SUFFIX[] = _(" Energy!");
const u8 TCG_TEXT_TURN1_NO_ENERGY_MSG[] = _("No Energy this turn.");
const u8 TCG_TEXT_TURN1_NO_SUPPORTER[] = _("You can't use a Supporter\non the first turn!");
const u8 TCG_TEXT_SUPPORTER_ALREADY[] = _("You can only use one\nSupporter per turn!");
const u8 TCG_TEXT_TRAINER_GENERIC[] = _("This card can't be used\nright now!");
const u8 TCG_TEXT_TRAINER_HAY_FEVER[] = _("Hay Fever prevents\nItem cards!");
const u8 TCG_TEXT_TRAINER_NO_TARGET[] = _("No valid target for\nthis card!");
const u8 TCG_TEXT_TRAINER_BENCH_FULL[] = _("The Bench is full!");
const u8 TCG_TEXT_TRAINER_NO_DAMAGE[] = _("That Pokémon has no\ndamage to heal!");
const u8 TCG_TEXT_TRAINER_NO_STATUS[] = _("That Pokémon has no\nSpecial Condition!");
const u8 TCG_TEXT_TRAINER_NO_ENERGY[] = _("Not enough Energy to\ndiscard!");
const u8 TCG_TEXT_TRAINER_DECK_EMPTY[] = _("Your deck is empty!");
const u8 TCG_TEXT_TRAINER_NO_EVOLUTION[] = _("No valid evolution\ntarget!");
const u8 TCG_TEXT_NO_ACTIVE[] = _("There's no Active\nPokémon!");
const u8 TCG_TEXT_POWER_BLOCKED_STATUS[] = _("This Pokémon can't\nuse its Ability!");
const u8 TCG_TEXT_POWER_ALREADY[] = _("This Ability was already\nused this turn!");
const u8 TCG_TEXT_POWER_BLOCKED_GLOBAL[] = _("Abilities are\nblocked this turn!");
const u8 TCG_TEXT_POWER_NO_TARGET[] = _("No valid target for\nthis Ability!");
const u8 TCG_TEXT_CARD_PLAY_FAILED[] = _("That card can't be\nplayed here!");
const u8 TCG_TEXT_FOE_FIELD[] = _("You can't use the\nopposing side's field!");
const u8 TCG_TEXT_FOE_MOVES[] = _("You can't use the\nopposing side's moves!");
const u8 TCG_TEXT_HAND_MOVES[] = _("You can't use moves\nfrom your hand!");
// Unavailable commands keep the normal window font/shadow styling and only
// lose contrast: palette 5 index 11 is a light gray, shadow 15 is the same
// highlight used by available FIGHT/ENERGY and move names (foreground 13).
const u8 TCG_TEXT_DISABLED_PREFIX[] = _("{COLOR 11}{SHADOW 15}");
// Ability moves use the TCG battle text palette's cyan pair: index 8 is the
// usable tone, index 9 the lighter tone for a currently non-activatable Power.
const u8 TCG_TEXT_ABILITY_PREFIX[] = _("{COLOR 8}{SHADOW 15}");
const u8 TCG_TEXT_ABILITY_DISABLED_PREFIX[] = _("{COLOR 9}{SHADOW 15}");
const u8 TCG_TEXT_ENERGY_TO[] = _(" Energy\nto ");
const u8 TCG_TEXT_WHAT_WILL[] = _("What will ");
const u8 TCG_TEXT_DO[] = _(" do?");
const u8 TCG_TEXT_FOE_IN_PLAY[] = _("An opposing Pokémon\nis in play. {FONT_SMALL}{B_BUTTON}BACK");
const u8 TCG_TEXT_DO_WHAT_WITH[] = _("Do what with\nthis Pokémon?");
const u8 TCG_TEXT_SELECT_PKMN[] = _("Select a Pokémon.\n{FONT_SMALL}{B_BUTTON}CANCEL");
const u8 TCG_TEXT_ACTION_MENU_MAIN[] = _("PLAY{CLEAR_TO 56}DECK\nHAND{CLEAR_TO 56}END TURN");
const u8 TCG_TEXT_BENCH_EMPTY[] = _("That Bench slot is\nempty!");
const u8 TCG_TEXT_BENCH_OCCUPIED[] = _("That Bench slot is\nalready occupied!");
const u8 TCG_TEXT_BENCH_FULL[] = _("The Bench is full!");
const u8 TCG_TEXT_ACTION_MENU_ACTIVE[] = _("FIGHT{CLEAR_TO 56}ENERGY\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_ACTION_MENU_BENCH[] = _("FIGHT{CLEAR_TO 56}ENERGY\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_ACTION_MENU_ACTIVE_GRAY[] = _("FIGHT{CLEAR_TO 56}{COLOR 11}{SHADOW 15}ENERGY{COLOR 13}{SHADOW 15}\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_ACTION_MENU_BENCH_GRAY[] = _("FIGHT{CLEAR_TO 56}{COLOR 11}{SHADOW 15}ENERGY{COLOR 13}{SHADOW 15}\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_ACTION_MENU_ACTIVE_FIGHT_GRAY[] = _("{COLOR 11}{SHADOW 15}FIGHT{CLEAR_TO 56}{COLOR 13}{SHADOW 15}ENERGY\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_ACTION_MENU_BENCH_FIGHT_GRAY[] = _("{COLOR 11}{SHADOW 15}FIGHT{CLEAR_TO 56}{COLOR 13}{SHADOW 15}ENERGY\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_ACTION_MENU_ACTIVE_BOTH_GRAY[] = _("{COLOR 11}{SHADOW 15}FIGHT{CLEAR_TO 56}ENERGY{COLOR 13}{SHADOW 15}\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_ACTION_MENU_BENCH_BOTH_GRAY[] = _("{COLOR 11}{SHADOW 15}FIGHT{CLEAR_TO 56}ENERGY{COLOR 13}{SHADOW 15}\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_ACTION_MENU_FOE[] = _("-----{CLEAR_TO 56}-----\nSUMMARY{CLEAR_TO 56}DONE");
const u8 TCG_TEXT_RETREAT_LABEL[] = _("RETREAT");
const u8 TCG_TEXT_RETREAT_DESCRIPTION[] = _("Switch Active Pokémon with\na Bench Pokémon.");
const u8 TCG_TEXT_COST_PREFIX[] = _("COST/");
const u8 TCG_TEXT_DAMAGE_PREFIX[] = _("DAMAGE/");
const u8 TCG_TEXT_PARTNER_PREFIX[] = _("Partner will use:\n");
const u8 TCG_TEXT_CHOOSE_PKMN[] = _("Choose a Pokémon\nfor ");
const u8 TCG_TEXT_CHOOSE_FOE_PKMN[] = _("Choose the target\nPokémon for ");
const u8 TCG_TEXT_COIN_HEADS[] = _("Coin flip: Heads!");
const u8 TCG_TEXT_COIN_TAILS[] = _("Coin flip: Tails!");
const u8 TCG_TEXT_COIN_FLIP_PREFIX[] = _("Coin flip: ");
const u8 TCG_TEXT_COIN_MULTI_SUFFIX[] = _("/3 heads!");
const u8 TCG_TEXT_SINKHOLE[] = _("Sinkhole: 20 damage!");
const u8 TCG_TEXT_PLAYER_BENCH_OUT[] = _("No Benched Pokémon!\nYou lose!");
const u8 TCG_TEXT_BATTLE_DRAW[] = _("The battle ended\nin a draw!");
const u8 TCG_TEXT_WIN_MILESTONE_REACHED[] = _("reached ");
const u8 TCG_TEXT_WIN_MILESTONE_SUFFIX[] = _(" wins!");
const u8 TCG_TEXT_WIN_MILESTONE_SEVERAL[] = _("Several cards reached\n");
const u8 TCG_TEXT_TURN_PLAYER_SUFFIX[] = _("'s turn!");
const u8 TCG_TEXT_NO_ENERGY_AVAILABLE[] = _("No Energy is available\nthis turn!");
const u8 TCG_TEXT_WILD_CONFIRM_PREFIX[] = _("Do you want to battle\nthe wild ");
const u8 TCG_TEXT_WILD_CONFIRM_SUFFIX[] = _("?");
const u8 TCG_TEXT_INTRO_DRAW_TRAINER[] = _("{B_PLAYER_NAME} and {B_TRAINER1_NAME_WITH_CLASS}\ndrew 5 cards!");
const u8 TCG_TEXT_INTRO_DRAW_WILD[] = _("{B_PLAYER_NAME} drew 5 cards!");
const u8 TCG_TEXT_INTRO_FIRST_PLAYER[] = _("Coin flip: Heads!\n{B_PLAYER_NAME} takes the 1st turn!\p");
const u8 TCG_TEXT_INTRO_FIRST_OPPONENT[] = _("Coin flip: Tails!\n{B_TRAINER1_NAME_WITH_CLASS} takes the 1st turn!\p");
const u8 TCG_TEXT_INTRO_FIRST_WILD[] = _("Coin flip: Tails! The wild\n{B_OPPONENT_MON1_NAME} takes the 1st turn!\p");
const u8 TCG_TEXT_INTRO_CHOOSE_BASIC[] = _("Choose a Basic Pokémon\nto place in the Arena.\p");
const u8 TCG_TEXT_MUST_PLACE_ACTIVE[] = _("You must place an\nActive Pokémon first!");
const u8 TCG_TEXT_CANNOT_EVOLVE_TARGET[] = _("That Pokémon can't\nevolve!");
const u8 TCG_TEXT_EVOLVE_FIRST_TURN[] = _("You can't evolve\non the first turn!");
const u8 TCG_TEXT_EVOLVE_SAME_TURN[] = _("This Pokémon can't evolve\non the turn it was placed!");
const u8 TCG_TEXT_EVOLVE_ALREADY[] = _("This Pokémon already\nevolved this turn!");
const u8 TCG_TEXT_EVOLVE_POWER_BLOCKED[] = _("Prehistoric Power\nprevents evolution!");
const u8 TCG_TEXT_EVOLVE_LIMIT_BLOCKED[] = _("The EVO LIMIT rule\nprevents evolution!");
