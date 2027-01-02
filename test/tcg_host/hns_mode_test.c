#include <stdio.h>
#include <string.h>

#include "global.h"
#include "tcg.h"
#include "tcg_world.h"

static struct SaveBlock3 sSaveBlock3;
struct SaveBlock3 *gSaveBlock3Ptr = &sSaveBlock3;
const u16 gTcgCardCount = NUM_TCG_CARDS;

/* tcg_save.c links AddCardToBag against this Pokedex helper. */
void TcgPokedex_MarkOwnedCard(u16 cardId)
{
    (void)cardId;
}

static int sChecks;
static int sFailures;

static void Check(bool condition, const char *message)
{
    sChecks++;
    if (!condition)
    {
        printf("  FAIL: %s\n", message);
        sFailures++;
    }
}

static void InitHostHnsTcgSave(void)
{
    memset(&sSaveBlock3, 0, sizeof(sSaveBlock3));
    sSaveBlock3.tcg.magic = TCG_SAVE_MAGIC;
    sSaveBlock3.tcg.isCurrentDeckDefault = TRUE;
}

int main(void)
{
    InitHostHnsTcgSave();
    Check(sSaveBlock3.tcg.magic == TCG_SAVE_MAGIC
       && sSaveBlock3.tcg.isCurrentDeckDefault == TRUE,
          "fresh TCG save data has a magic marker and default deck selection");
    Check(!Tcg_IsModeEnabled(), "a fresh HnS save with TCG data stays vanilla until new-game mode selection");
    TcgMode_SetEnabled(TRUE);
    Check(Tcg_IsModeEnabled(), "an unlocked save can enable TCG mode");
    TcgMode_SetEnabled(FALSE);
    Check(!Tcg_IsModeEnabled(), "an unlocked save can disable TCG mode again");

    /* Declining the offer: mode is written off and the choice bit locks it. */
    TcgMode_SetEnabled(FALSE);
    sSaveBlock3.tcg.progressFlags |= TCG_PROGRESS_MODE_CHOSEN;
    TcgMode_SetEnabled(TRUE);
    Check(!Tcg_IsModeEnabled(), "once declined, TCG mode cannot be enabled later");

    /* Accepting the offer: mode is written on and the choice bit locks it. */
    InitHostHnsTcgSave();
    TcgMode_SetEnabled(TRUE);
    sSaveBlock3.tcg.progressFlags |= TCG_PROGRESS_MODE_CHOSEN;
    TcgMode_SetEnabled(FALSE);
    Check(Tcg_IsModeEnabled(), "once accepted, TCG mode cannot be disabled later");

    printf("HNS MODE baseline: %d checks, %d failures\n", sChecks, sFailures);
    return sFailures != 0;
}
