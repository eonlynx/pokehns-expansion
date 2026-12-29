VictoryRoadKanto_B1F_hns_MapScripts::
	.byte 0

VictoryRoadKanto_B1F_EventScript_Item_FullRestore::
	finditem ITEM_FULL_RESTORE
	end
VictoryRoadKanto_B1F_EventScript_Item_HpUp::
#if IS_HNS
	tcg_finditem ITEM_HP_UP, ITEM_HYPER_POTION
#else
	finditem ITEM_HP_UP
#endif
	end
VictoryRoadKanto_B1F_EventScript_Item_MaxRevive::
#if IS_HNS
	tcg_finditem ITEM_MAX_REVIVE, ITEM_HP_UP
#else
	finditem ITEM_MAX_REVIVE
#endif
	end
