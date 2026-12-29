CeruleanCave_B1F_hns_MapScripts::
	.byte 0

CeruleanCave2_EventScript_Zinc::
#if IS_HNS
    tcg_finditem ITEM_ZINC, ITEM_EXP_SHARE_SMALL
#else
    finditem ITEM_ZINC
#endif
    end

CeruleanCave2_EventScript_Protein::
#if IS_HNS
    tcg_finditem ITEM_PROTEIN, ITEM_CARBOS
#else
    finditem ITEM_PROTEIN
#endif
    end

CeruleanCave2_EventScript_BigPearl::
    finditem ITEM_BIG_PEARL
    end
