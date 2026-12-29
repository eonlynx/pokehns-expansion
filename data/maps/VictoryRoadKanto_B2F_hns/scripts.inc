VictoryRoadKanto_B2F_hns_MapScripts::
	.byte 0

VictoryRoadKanto_B2F_EventScript_Item_MaxRevive::
#if IS_HNS
	tcg_finditem ITEM_MAX_REVIVE, ITEM_HP_UP
#else
	finditem ITEM_MAX_REVIVE
#endif
	end
VictoryRoadKanto_B2F_EventScript_Item_Earthquake::
	finditem ITEM_TM_EARTHQUAKE
	end
VictoryRoadKanto_B2F_EventScript_Item_Potion::
	finditem ITEM_POTION
	end
