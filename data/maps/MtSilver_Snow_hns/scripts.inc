MtSilver_Snow_hns_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, MtSilver_Snow_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, SetTimeEncounters
	.byte 0

MtSilver_Snow_OnTransition: 
	callnative SetTimeBasedEncounters
	end

MtSilver_Snow_EventScript_RareCandy::
#if IS_HNS
	tcg_finditem ITEM_RARE_CANDY, ITEM_PROTEIN
#else
	finditem ITEM_RARE_CANDY
#endif
	end
MtSilver_Snow_EventScript_NevermeltIce::	
	finditem ITEM_NEVER_MELT_ICE
	end
