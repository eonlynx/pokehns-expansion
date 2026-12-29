IcePath_B2F_hns_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, IcePath_B2F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, SetTimeEncounters
	.byte 0

IcePath_B2F_OnTransition: 
	callnative SetTimeBasedEncounters
	end

IcePath_B2F_EventScript_Item_FullHeal::
	finditem ITEM_FULL_HEAL
	end

IcePath_B2F_EventScript_Item_MaxPotion::
#if IS_HNS
	tcg_finditem ITEM_MAX_POTION, ITEM_X_ATTACK
#else
	finditem ITEM_MAX_POTION
#endif
	end

IcePath_B2F_EventScript_Item_Carbos::
#if IS_HNS
	tcg_finditem ITEM_CARBOS, ITEM_HP_UP
#else
	finditem ITEM_CARBOS
#endif
	end
