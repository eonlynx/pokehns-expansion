WhirlIslands_1F_hns_MapScripts::
	.byte 0

WhirlIslands_1F_EventScript_Item_Ultra_Ball::
	finditem ITEM_ULTRA_BALL
	end

WhirlIslands_1F_EventScript_Item_Rare_Candy::
	finditem ITEM_RARE_CANDY
	end

WhirlIslands_1F_EventScript_Item_Full_Restore::
#if IS_HNS
	tcg_finditem ITEM_FULL_RESTORE, ITEM_ZINC
#else
	finditem ITEM_FULL_RESTORE
#endif
	end

WhirlIslands_1F_EventScript_Item_Guard_Spec::
#if IS_HNS
	tcg_finditem ITEM_GUARD_SPEC, ITEM_X_DEFENSE
#else
	finditem ITEM_GUARD_SPEC
#endif
	end

