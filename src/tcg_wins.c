#include "global.h"
#include "tcg_wins.h"
#include "tcg_message.h"
#include "string_util.h"
#include "constants/characters.h"

static const u16 sWinMilestones[TCG_WIN_MILESTONE_COUNT] = {
    1, 3, 5, 7, 10, 12, 15, 20, 25, 30, 40, 50, 75,
    100, 150, 200, 250, 300, 400, 500, 750, 1000, 1500, 2000
};

u8 TcgWins_GetMultiplierSetting(void)
{
    if (gSaveBlock3Ptr == NULL)
        return 0;
    return gSaveBlock3Ptr->challengeSettings.tx_Challenges_ExpMultiplier;
}

// The classic EXP MULTIPLIER row is reused in TCG as a Battles Won multiplier:
// x1.0, x1.5, x2.0 or x0.0. Effective wins are kept whole for milestone checks.
u16 TcgWins_GetEffectiveWins(u16 rawWins)
{
    switch (TcgWins_GetMultiplierSetting())
    {
    case 1:
        return (u16)((rawWins * 3u) / 2u);
    case 2:
        return (u16)(rawWins * 2u);
    case 3:
        return 0;
    default:
        return rawWins;
    }
}

// Extra wins shown next to the base count, measured in half-wins so x1.5 can
// display values like 5+2.5.
u16 TcgWins_GetBonusHalfWins(u16 rawWins)
{
    switch (TcgWins_GetMultiplierSetting())
    {
    case 1:
        return rawWins;
    case 2:
        return (u16)(rawWins * 2u);
    default:
        return 0;
    }
}

bool8 TcgWins_IsWinMilestone(u16 wins)
{
    u32 i;

    for (i = 0; i < TCG_WIN_MILESTONE_COUNT; i++)
    {
        if (sWinMilestones[i] == wins)
            return TRUE;
    }
    return FALSE;
}

u16 TcgWins_GetCrossedMilestone(u16 previousWins, u16 newWins)
{
    u32 i;
    u16 highest = 0;

    if (newWins <= previousWins)
        return 0;
    for (i = 0; i < TCG_WIN_MILESTONE_COUNT; i++)
    {
        if (previousWins < sWinMilestones[i] && newWins >= sWinMilestones[i])
            highest = sWinMilestones[i];
    }
    return highest;
}

bool8 TcgWins_Evaluate(const struct TcgWinMilestoneCard *cards, u8 cardCount,
                       struct TcgWinMilestoneResult *out)
{
    u16 maxMilestone = 0;
    u16 milestone;
    u16 cardId = 0;
    u8 hitCount = 0;
    u8 i;

    if (cards == NULL || cardCount == 0 || out == NULL)
        return FALSE;
    out->kind = TCG_WIN_MILESTONE_NONE;
    out->milestone = 0;
    out->cardId = 0;

    for (i = 0; i < cardCount; i++)
    {
        milestone = TcgWins_GetCrossedMilestone(cards[i].previousWins, cards[i].newWins);
        if (milestone > maxMilestone)
            maxMilestone = milestone;
    }
    if (maxMilestone == 0)
        return FALSE;

    for (i = 0; i < cardCount; i++)
    {
        milestone = TcgWins_GetCrossedMilestone(cards[i].previousWins, cards[i].newWins);
        if (milestone == maxMilestone)
        {
            if (hitCount == 0)
                cardId = cards[i].cardId;
            hitCount++;
        }
    }
    if (hitCount == 0)
        return FALSE;

    out->milestone = maxMilestone;
    if (hitCount == cardCount)
    {
        out->kind = TCG_WIN_MILESTONE_DECK;
    }
    else if (hitCount == 1)
    {
        out->kind = TCG_WIN_MILESTONE_CARD;
        out->cardId = cardId;
    }
    else
    {
        out->kind = TCG_WIN_MILESTONE_SEVERAL;
    }
    return TRUE;
}

u8 *TcgWins_BuildMessage(const struct TcgWinMilestoneResult *result,
                         const u8 *deckName, const u8 *cardName,
                         u8 *out, u32 outSize)
{
    u8 nameBuf[TCG_WIN_MILESTONE_NAME_MAX + 1];
    u8 digits[8];
    const u8 *name;
    u32 nameLen;

    if (out == NULL || outSize < TCG_WIN_MILESTONE_MSG_LEN)
    {
        if (out != NULL && outSize > 0)
            out[0] = EOS;
        return out;
    }
    out[0] = EOS;
    if (result == NULL || result->kind == TCG_WIN_MILESTONE_NONE)
        return out;

    if (result->kind == TCG_WIN_MILESTONE_SEVERAL)
    {
        StringCopy(out, TCG_TEXT_WIN_MILESTONE_SEVERAL);
    }
    else
    {
        name = (result->kind == TCG_WIN_MILESTONE_DECK) ? deckName : cardName;
        nameLen = (name != NULL) ? StringLength(name) : 0;
        if (nameLen == 0)
        {
            name = (result->kind == TCG_WIN_MILESTONE_DECK)
                ? COMPOUND_STRING("Deck") : COMPOUND_STRING("Card");
            nameLen = StringLength(name);
        }
        if (nameLen > TCG_WIN_MILESTONE_NAME_MAX)
        {
            StringCopyN(nameBuf, name, TCG_WIN_MILESTONE_NAME_MAX);
            StringCopy(nameBuf + TCG_WIN_MILESTONE_NAME_MAX, COMPOUND_STRING(""));
        }
        else
        {
            StringCopy(nameBuf, name);
        }
        StringCopy(out, nameBuf);
        StringAppend(out, COMPOUND_STRING("\n"));
        StringAppend(out, TCG_TEXT_WIN_MILESTONE_REACHED);
    }
    ConvertIntToDecimalStringN(digits, result->milestone, STR_CONV_MODE_LEFT_ALIGN, 4);
    StringAppend(out, digits);
    StringAppend(out, TCG_TEXT_WIN_MILESTONE_SUFFIX);
    return out;
}
