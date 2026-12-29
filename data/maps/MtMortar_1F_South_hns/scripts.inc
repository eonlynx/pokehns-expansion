MtMortar_1F_South_hns_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, MtMortar_1F_South_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, SetTimeEncounters
	.byte 0

MtMortar_1F_South_OnTransition: 
	callnative SetTimeBasedEncounters
	end



MtMortar_1F_South_EventScript_Item_Aerial_Ace::
    finditem ITEM_TM_AERIAL_ACE
    end

MtMortar_1F_South_EventScript_Item_Elixir::
#if IS_HNS
    tcg_finditem ITEM_ELIXIR, ITEM_LEMONADE
#else
    finditem ITEM_ELIXIR
#endif
    end
