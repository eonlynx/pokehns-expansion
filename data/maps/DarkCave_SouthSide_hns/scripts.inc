DarkCave_SouthSide_hns_MapScripts::
	.byte 0

DarkCave1_EventScript_Item_Revive::
#if IS_HNS
	tcg_finditem ITEM_REVIVE, ITEM_MAX_POTION
#else
	finditem ITEM_REVIVE
#endif
	end

DarkCave1_EventScript_Item_Potion::
	finditem ITEM_POTION
	end

DarkCave1_EventScript_Item_Elixir::
#if IS_HNS
	tcg_finditem ITEM_ELIXIR, ITEM_ENERGY_POWDER
#else
	finditem ITEM_ELIXIR
#endif
	end

DarkCave1_EventScript_Item_MaxRevive::
#if IS_HNS
	tcg_finditem ITEM_MAX_REVIVE, ITEM_HP_UP
#else
	finditem ITEM_MAX_REVIVE
#endif
	end
