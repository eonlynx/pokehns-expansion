WhirlIslands_Descent_hns_MapScripts::
	.byte 0

WhirlIslands_Descent_EventScript_Item_Max_Revive::
#if IS_HNS
	tcg_finditem ITEM_MAX_REVIVE, ITEM_HP_UP
#else
	finditem ITEM_MAX_REVIVE
#endif
	end

WhirlIslands_Descent_EventScript_Item_Full_Restore::
	finditem ITEM_FULL_RESTORE
	end

WhirlIslands_Descent_EventScript_Item_PP_Max::
#if IS_HNS
	tcg_finditem ITEM_PP_MAX, ITEM_LEFTOVERS
#else
	finditem ITEM_PP_MAX
#endif
	end

WhirlIslands_B2F_Trigger_Fog::
	setweather WEATHER_FOG_HORIZONTAL
	doweather
	end
