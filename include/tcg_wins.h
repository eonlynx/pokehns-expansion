#ifndef GUARD_TCG_WINS_H
#define GUARD_TCG_WINS_H

#include "global.h"

#define TCG_WIN_MILESTONE_COUNT 24
#define TCG_WIN_MILESTONE_MSG_LEN 64
#define TCG_WIN_MILESTONE_NAME_MAX 24

enum TcgWinMilestoneKind
{
    TCG_WIN_MILESTONE_NONE = 0,
    TCG_WIN_MILESTONE_DECK,
    TCG_WIN_MILESTONE_CARD,
    TCG_WIN_MILESTONE_SEVERAL,
};

struct TcgWinMilestoneCard
{
    u16 cardId;
    u16 previousWins;
    u16 newWins;
};

struct TcgWinMilestoneResult
{
    u8 kind;
    u16 milestone;
    u16 cardId;
};

u8 TcgWins_GetMultiplierSetting(void);
u16 TcgWins_GetEffectiveWins(u16 rawWins);
u16 TcgWins_GetBonusHalfWins(u16 rawWins);
bool8 TcgWins_IsWinMilestone(u16 wins);
u16 TcgWins_GetCrossedMilestone(u16 previousWins, u16 newWins);
bool8 TcgWins_Evaluate(const struct TcgWinMilestoneCard *cards, u8 cardCount,
                       struct TcgWinMilestoneResult *out);
u8 *TcgWins_BuildMessage(const struct TcgWinMilestoneResult *result,
                         const u8 *deckName, const u8 *cardName,
                         u8 *out, u32 outSize);

#endif // GUARD_TCG_WINS_H
