CeruleanCave_1F_hns_MapScripts::
	.byte 0


CeruleanCave1_EventScript_MaxElixir::
#if IS_HNS
    tcg_finditem ITEM_MAX_ELIXIR, ITEM_WHITE_HERB
#else
    finditem ITEM_MAX_ELIXIR
#endif
    end

CeruleanCave1_EventScript_RareCandy::
    finditem ITEM_RARE_CANDY
    end

CeruleanCave1_EventScript_PpUp::
#if IS_HNS
    tcg_finditem ITEM_PP_UP, ITEM_REVIVAL_HERB
#else
    finditem ITEM_PP_UP
#endif
    end

