TinTower_3F_hns_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, TinTower_OnTransition
	.byte 0

TinTower_3F_EvetScript_Item_FullHeal::
	finditem ITEM_FULL_HEAL
	end

TinTower_4F_EventScript_Item_UltraBall::
	finditem ITEM_ULTRA_BALL
	end

TinTower_4F_EventScript_Item_EscapeRope::
    finditem ITEM_ESCAPE_ROPE
    end

TinTower_4F_EventScript_Item_MaxPotion::
#if IS_HNS
    tcg_finditem ITEM_MAX_POTION, ITEM_PROTEIN
#else
    finditem ITEM_MAX_POTION
#endif
    end

TinTower_5F_EventScript_Item_RareCandy::
    finditem ITEM_RARE_CANDY
    end

TinTower_5F_EventScript_Item_MaxPotion::
    finditem ITEM_MAX_POTION
    end

TinTower_5F_EventScript_Item_Carbos::
#if IS_HNS
    tcg_finditem ITEM_CARBOS, ITEM_ETHER
#else
    finditem ITEM_CARBOS
#endif
    end

TinTower_7F_EventScript_Item_MaxRevive::
#if IS_HNS
    tcg_finditem ITEM_MAX_REVIVE, ITEM_CARBOS
#else
    finditem ITEM_MAX_REVIVE
#endif
    end

TinTower_8F_EventScript_Item_FullRestore::
    finditem ITEM_FULL_RESTORE
    end

TinTower_8F_EventScript_Item_MaxElixir::
#if IS_HNS
    tcg_finditem ITEM_MAX_ELIXIR, ITEM_WHITE_HERB
#else
    finditem ITEM_MAX_ELIXIR
#endif
    end

TinTower_8F_EventScript_Item_BigNugget::
    finditem ITEM_BIG_NUGGET
    end
