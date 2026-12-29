#include "global.h"
#include "item_ball.h"
#include "event_data.h"
#include "tcg.h"
#include "tcg_item_sources.h"
#include "constants/event_objects.h"
#include "constants/items.h"

static u32 GetItemBallAmountFromTemplate(u32);
static u32 GetItemBallIdFromTemplate(u32);

static u32 GetItemBallAmountFromTemplate(u32 itemBallId)
{
    u32 amount = gMapHeader.events->objectEvents[itemBallId].movementRangeX;

    if (amount > MAX_BAG_ITEM_CAPACITY)
        return MAX_BAG_ITEM_CAPACITY;

    return (amount == 0) ? 1 : amount;
}

static u32 GetItemBallIdFromTemplate(u32 itemBallId)
{
    enum Item itemId = gMapHeader.events->objectEvents[itemBallId].trainerRange_berryTreeId;

    return (itemId >= ITEMS_COUNT) ? (ITEM_NONE + 1) : itemId;
}

void GetItemBallIdAndAmountFromTemplate(void)
{
    u32 itemBallId = (gSpecialVar_LastTalked - 1);
    gSpecialVar_Result = GetItemBallIdFromTemplate(itemBallId);
#if IS_HNS
    if (Tcg_IsModeEnabled())
    {
        u16 mappedItem = TcgSource_GetMappedItemForFlag(gMapHeader.events->objectEvents[itemBallId].flagId);
        if (mappedItem != ITEM_NONE)
            gSpecialVar_Result = mappedItem;
    }
#endif
    gSpecialVar_0x8009 = GetItemBallAmountFromTemplate(itemBallId);
}
