WhirlIslands_B1F_hns_MapScripts::
	.byte 0

WhirlIslands_B1F_Trigger_Sunlight::
	setweather WEATHER_SUNNY
	doweather
	end

WhirlIslands_B1F_Trigger_Shade::
	setweather WEATHER_SHADE
	doweather
	end

WhirlIslands_B1F_Trigger_Rain::
	setweather WEATHER_RAIN
	doweather
	end

WhirlIslands_B1F_EventScript_Item_Big_Nugget::
	finditem ITEM_BIG_NUGGET
	end

WhirlIslands_B1F_EventScript_Item_Full_Restore::
	finditem ITEM_FULL_RESTORE
	end

WhirlIslands_B1F_EventScript_Item_Carbos::
#if IS_HNS
	tcg_finditem ITEM_CARBOS, ITEM_ETHER
#else
	finditem ITEM_CARBOS
#endif
	end

WhirlIslands_B1F_EventScript_Item_Calcium::
#if IS_HNS
	tcg_finditem ITEM_CALCIUM, ITEM_ENERGY_ROOT
#else
	finditem ITEM_CALCIUM
#endif
	end

WhirlIslands_B1F_EventScript_Item_Escape_Rope::
	finditem ITEM_ESCAPE_ROPE
	end
