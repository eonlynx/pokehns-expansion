CeruleanCave_1F_hns_MapScripts::
	.byte 0


CeruleanCave1_EventScript_MaxElixir::
#if IS_HNS
    tcg_finditem ITEM_MAX_ELIXIR, ITEM_QUICK_CLAW
#else
    finditem ITEM_MAX_ELIXIR
#endif
    end

CeruleanCave1_EventScript_RareCandy::
#if IS_HNS
    tcg_finditem ITEM_RARE_CANDY, ITEM_CARBOS
#else
    finditem ITEM_RARE_CANDY
#endif
    end

CeruleanCave1_EventScript_PpUp::
#if IS_HNS
    tcg_finditem ITEM_PP_UP, ITEM_LEAF_STONE
#else
    finditem ITEM_PP_UP
#endif
    end

