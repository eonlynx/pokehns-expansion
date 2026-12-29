#ifndef GUARD_TCG_ITEM_SOURCES_H
#define GUARD_TCG_ITEM_SOURCES_H

#include "global.h"

#if IS_HNS
u16 TcgSource_GetMappedItemForFlag(u16 flagId);
u16 TcgSource_GetTrainerHillPrizeItem(u8 setIdx, u8 listIdx, u8 prizeSlot);
u16 TcgSource_GetArenaPrizeItem(u8 isLong, u8 index);
u16 TcgSource_GetPalacePrizeItem(u8 isLate, u8 index);
u16 TcgSource_GetPyramidPrizeItem(u8 isLong, u8 index);
u16 TcgSource_GetTentPrizeItem(u8 tentId, u8 index);
u16 TcgSource_GetLotteryPrizeItem(u8 index);
u16 TcgSource_GetBugContestPrizeItem(u8 placement, u8 index);
u16 TcgSource_GetRadioRewardItem(u8 index);
u16 TcgSource_GetQuizPrizeItem(u8 questionId);
u16 TcgSource_GetFavorPrizeItem(u8 favorId);
u16 TcgSource_GetMomGiftItem(u8 index);
u16 TcgSource_GetMatchCallGiftItem(u8 trainerIndex, u8 itemIndex);
u16 TcgSource_GetStartPCItem(u8 index);
u16 TcgSource_GetBPShopItem(u8 mapGroup, u8 mapNum, u8 shopKind, u8 index);
u32 TcgSource_BuildShopCardList(u16 sourceId, u16 *out, u32 max);
extern u16 gTcgShopSourceId;
#define TCG_SHOP_CARD_FLAG 0x8000u
#define TCG_SHOP_ENTRY_IS_CARD(entry) (((u16)(entry) & TCG_SHOP_CARD_FLAG) != 0)
#define TCG_SHOP_ENTRY_ID(entry) ((u16)((u16)(entry) & ~TCG_SHOP_CARD_FLAG))
#endif

#endif // GUARD_TCG_ITEM_SOURCES_H
