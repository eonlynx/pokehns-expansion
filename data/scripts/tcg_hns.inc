@ Phase 6 HnS-only TCG story, shop, pack and deck helpers.
@ Included from data/event_scripts.s only under #if IS_HNS.

@ Unique TCG-mode selector: the lab starter flow calls this once in both modes.
@ YES enables TCG mode through TcgHns_Script_StartAdventure; NO records the choice
@ and leaves vanilla/HnS mode off. Keep this reachable so TCG mode can be entered.
TcgHns_EventScript_OfferStarterDeck::
	msgbox TcgHns_Text_StarterDeckOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, TcgHns_EventScript_OfferStarterDeck_No
	callnative TcgHns_Script_StartAdventure
	goto_if_eq VAR_RESULT, TRUE, TcgHns_EventScript_OfferStarterDeck_Yes
	return

TcgHns_EventScript_OfferStarterDeck_No::
	callnative TcgHns_Script_DeclineAdventure
	return

TcgHns_EventScript_OfferStarterDeck_Yes::
	setvar VAR_RESULT, TRUE
	return

TcgHns_EventScript_OpenDeckPc::
	lock
	faceplayer
	msgbox TcgHns_Text_DeckPcIntro, MSGBOX_DEFAULT
	closemessage
	callnative TcgHns_Script_OpenDeckPc
	waitstate
	release
	end

TcgHns_EventScript_PackVendor::
	lock
	faceplayer
	callnative TcgHns_Script_DescribePack
	msgbox TcgHns_Text_PackVendorOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, TcgHns_EventScript_PackVendor_Decline
	callnative TcgHns_Script_BuyPack
	goto_if_eq VAR_RESULT, FALSE, TcgHns_EventScript_PackVendor_Fail
	playfanfare MUS_OBTAIN_ITEM
	waitfanfare
	msgbox TcgHns_Text_PackVendorResult, MSGBOX_DEFAULT
	closemessage
	release
	end

TcgHns_EventScript_PackVendor_Decline::
	msgbox TcgHns_Text_PackVendorDecline, MSGBOX_DEFAULT
	closemessage
	release
	end

TcgHns_EventScript_PackVendor_Fail::
	msgbox TcgHns_Text_PackVendorFail, MSGBOX_DEFAULT
	closemessage
	release
	end

TcgHns_EventScript_LabAidePack::
	lock
	faceplayer
	callnative TcgHns_Script_ClaimStarterPack
	goto_if_eq VAR_RESULT, FALSE, TcgHns_EventScript_LabAidePack_Already
	playfanfare MUS_OBTAIN_ITEM
	waitfanfare
	msgbox TcgHns_Text_PackVendorResult, MSGBOX_DEFAULT
	closemessage
	release
	end

TcgHns_EventScript_LabAidePack_Already::
	msgbox TcgHns_Text_LabAideAlready, MSGBOX_DEFAULT
	closemessage
	release
	end

TcgHns_EventScript_GymReward::
	msgbox TcgHns_Text_GymReward, MSGBOX_DEFAULT
	closemessage
	return

TcgHns_EventScript_RivalReward::
	msgbox TcgHns_Text_RivalReward, MSGBOX_DEFAULT
	closemessage
	return

TcgHns_EventScript_PkmnCenterNurse::
	callnative TcgHns_Script_IsPokecenterBlocked
	goto_if_eq VAR_RESULT, TRUE, TcgHns_EventScript_PkmnCenterNurse_Blocked
TcgHns_EventScript_PkmnCenterNurse_Ask::
	goto_if_set FLAG_EVEN_FASTER_JOY, TcgHns_EventScript_PkmnCenterNurse_AskFast
	message TcgHns_Text_NurseQuickSwapAsk
	waitmessage
	goto TcgHns_EventScript_PkmnCenterNurse_OpenMenu

TcgHns_EventScript_PkmnCenterNurse_AskFast::
	message TcgHns_Text_NurseQuickSwapAskFast
	waitmessage

TcgHns_EventScript_PkmnCenterNurse_OpenMenu::
	callnative TcgHns_Script_OpenNurseQuickSwapMenu
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, TcgHns_EventScript_PkmnCenterNurse_Goodbye
	copyvar VAR_0x8004, VAR_RESULT
	callnative TcgHns_Script_SetQuickSwapCurrent
	goto_if_eq VAR_RESULT, FALSE, TcgHns_EventScript_PkmnCenterNurse_Empty
	goto TcgHns_EventScript_PkmnCenterNurse_Heal

TcgHns_EventScript_PkmnCenterNurse_Empty::
	msgbox TcgHns_Text_NurseQuickSwapEmpty, MSGBOX_DEFAULT
	goto TcgHns_EventScript_PkmnCenterNurse_Ask
	end

TcgHns_EventScript_PkmnCenterNurse_Heal::
	goto_if_set FLAG_EVEN_FASTER_JOY, TcgHns_EventScript_PkmnCenterNurse_HealFast
	message TcgHns_Text_NurseQuickSwapTake
	waitmessage
	incrementgamestat GAME_STAT_USED_POKECENTER
	hidefollower 0
	applymovement VAR_0x800B, Movement_PkmnCenterNurse_Turn
	waitmovement 0
	dofieldeffect FLDEFF_POKECENTER_HEAL
	waitfieldeffect FLDEFF_POKECENTER_HEAL
	applymovement VAR_0x800B, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	message TcgHns_Text_NurseQuickSwapDone
	waitmessage
	applymovement VAR_0x800B, Movement_PkmnCenterNurse_Bow
	waitmovement 0
	message gText_WeHopeToSeeYouAgain
	goto EventScript_PkmnCenterNurse_PlayerTurn
	end

TcgHns_EventScript_PkmnCenterNurse_HealFast::
	incrementgamestat GAME_STAT_USED_POKECENTER
	playse SE_FASTER_JOY_HEAL
	message TcgHns_Text_NurseQuickSwapFastDone
	waitmessage
	applymovement VAR_0x800B, Movement_PkmnCenterNurse_Bow
	waitmovement 0
	message gText_WeHopeToSeeYouAgain
	goto EventScript_PkmnCenterNurse_PlayerTurn
	end

TcgHns_EventScript_PkmnCenterNurse_Blocked::
	msgbox TcgHns_Text_NurseBlocked, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_0x800B, Movement_PkmnCenterNurse_Bow
	waitmovement 0
	message gText_WeHopeToSeeYouAgain
	goto EventScript_PkmnCenterNurse_PlayerTurn
	end

TcgHns_EventScript_PkmnCenterNurse_Goodbye::
	applymovement VAR_0x800B, Movement_PkmnCenterNurse_Bow
	waitmovement 0
	message gText_WeHopeToSeeYouAgain
	goto EventScript_PkmnCenterNurse_PlayerTurn
	end

TcgHns_Text_StarterDeckOffer:
	.string "A new way to battle is spreading:\n"
	.string "the POKéMON TRADING CARD GAME!\p"
	.string "Would you like to start your\n"
	.string "adventure as a TCG duelist?$"

TcgHns_Text_ReceivedStarterDeck:
	.string "{PLAYER} received the {STR_VAR_1}\n"
	.string "thematic starter deck!$"

TcgHns_Text_DeckPcIntro:
	.string "This PC manages your TCG decks.\p"
	.string "You can edit custom decks, manage\l"
	.string "QUICK SWAP decks, and swap unlocked\l"
	.string "default decks here.$"

TcgHns_Text_PackVendorOffer:
	.string "The {STR_VAR_1} costs ¥{STR_VAR_2}.\p"
	.string "Would you like to buy one?$"

TcgHns_Text_PackVendorResult:
	.string "You opened the {STR_VAR_1}!\p"
	.string "You got {STR_VAR_2}, {STR_VAR_3},\l"
	.string "and more cards for your collection!$"

TcgHns_Text_PackVendorDecline:
	.string "Come back whenever you want to\n"
	.string "open more booster packs!$"

TcgHns_Text_PackVendorFail:
	.string "You don't have enough money, or\n"
	.string "that pack isn't available yet.$"

TcgHns_Text_LabAideAlready:
	.string "Your TCG collection is growing.\p"
	.string "Win more GYM BADGES to unlock\n"
	.string "more booster packs and decks!$"

TcgHns_Text_GymReward:
	.string "Your TCG GYM victory unlocked the\n"
	.string "{STR_VAR_1} deck!\p"
	.string "You also opened a booster pack and\l"
	.string "got {STR_VAR_2} and {STR_VAR_3}!$"

TcgHns_Text_RivalReward:
	.string "Your rival sparked your TCG spirit!\p"
	.string "You unlocked the {STR_VAR_1} deck and\l"
	.string "got {STR_VAR_2} and {STR_VAR_3}!$"

TcgHns_Text_NurseBlocked:
	.string "I'm sorry, we can't offer any\n"
	.string "services while the POKéMON CENTER\l"
	.string "challenge is active.$"

TcgHns_Text_NurseQuickSwapAsk:
	.string "Hello, and welcome to\n"
	.string "the POKéMON CENTER.\p"
	.string "We can switch your current deck\n"
	.string "to a QUICK SWAP deck for you.\p"
	.string "Which QUICK SWAP deck should be\n"
	.string "your current deck?$"

TcgHns_Text_NurseQuickSwapAskFast:
	.string "Which QUICK SWAP deck should be\n"
	.string "your current deck?$"

TcgHns_Text_NurseQuickSwapEmpty:
	.string "There's no deck in that\n"
	.string "QUICK SWAP slot.$"

TcgHns_Text_NurseQuickSwapTake:
	.string "Okay, I'll switch your deck\n"
	.string "for a few seconds.$"

TcgHns_Text_NurseQuickSwapDone:
	.string "Thank you for waiting.\p"
	.string "Your current deck is now\n"
	.string "{STR_VAR_1}!$"

TcgHns_Text_NurseQuickSwapFastDone:
	.string "Your current deck is now\n"
	.string "{STR_VAR_1}!$"
