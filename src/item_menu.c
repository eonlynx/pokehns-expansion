#include "global.h"
#include "tcg.h"
#include "item_menu.h"
#include "battle.h"
#include "challenge_menu.h"
#include "battle_controllers.h"
#include "battle_pyramid.h"
#include "frontier_util.h"
#include "battle_pyramid_bag.h"
#include "berry_tag_screen.h"
#include "bg.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "field_player_avatar.h"
#include "field_specials.h"
#include "graphics.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "item.h"
#include "item_menu_icons.h"
#include "item_use.h"
#include "lilycove_lady.h"
#include "list_menu.h"
#include "link.h"
#include "mail.h"
#include "malloc.h"
#include "map_name_popup.h"
#include "menu.h"
#include "money.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "player_pc.h"
#include "pokemon.h"
#include "pokemon_summary_screen.h"
#include "scanline_effect.h"
#include "script.h"
#include "shop.h"
#include "sound.h"
#include "sprite.h"
#include "strings.h"
#include "string_util.h"
#include "task.h"
#include "text_window.h"
#include "menu_helpers.h"
#include "window.h"
#include "apprentice.h"
#include "battle_pike.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define TAG_POCKET_SCROLL_ARROW 110
#define TAG_BAG_SCROLL_ARROW    111

// The buffer for the bag item list needs to be large enough to hold the maximum
// number of item slots that could fit in a single pocket, + 1 for Cancel.
// The TCG pockets are larger than the vanilla pockets, so they must be included
// here or the list buffers overflow.
#define MAX_POCKET_ITEMS  ((max(BAG_TCG_POCKET_CAPACITY,     \
                            max(BAG_ITEMS_COUNT,           \
                            max(BAG_TMHM_COUNT,            \
                            max(BAG_KEYITEMS_COUNT,        \
                            max(BAG_BERRIES_COUNT,         \
                                BAG_POKEBALLS_COUNT)))))) + 1)

#define TCG_COMBINED_BINDER_COUNT (POCKET_BINDER_TRAINER - POCKET_BINDER_GRASS + 1)
#define TCG_COMBINED_BAG_COUNT    (POCKET_KEY_ITEMS - POCKET_ITEMS + 1)
#define TCG_COMBINED_POCKET_COUNT (TCG_COMBINED_BINDER_COUNT + TCG_COMBINED_BAG_COUNT)

static u8 DefaultBagPocketForGame(void)
{
    return Tcg_IsModeEnabled() ? POCKET_BINDER_GRASS : POCKET_ITEMS;
}

static u8 CombinedBagSlotForPocket(u8 pocketId)
{
    if (pocketId >= POCKET_BINDER_GRASS && pocketId <= POCKET_BINDER_TRAINER)
        return pocketId - POCKET_BINDER_GRASS;
    if (pocketId >= POCKET_ITEMS && pocketId <= POCKET_KEY_ITEMS)
        return TCG_COMBINED_BINDER_COUNT + (pocketId - POCKET_ITEMS);
    return 0;
}

static u8 CombinedBagPocketForSlot(u8 slot)
{
    if (slot >= TCG_COMBINED_POCKET_COUNT)
        slot %= TCG_COMBINED_POCKET_COUNT;
    if (slot < TCG_COMBINED_BINDER_COUNT)
        return POCKET_BINDER_GRASS + slot;
    return POCKET_ITEMS + (slot - TCG_COMBINED_BINDER_COUNT);
}

static s16 CombinedBagSwitchDirection(u8 currentPocket, u8 targetPocket)
{
    return (CombinedBagSlotForPocket(targetPocket) > CombinedBagSlotForPocket(currentPocket))
        ? MENU_CURSOR_DELTA_RIGHT : MENU_CURSOR_DELTA_LEFT;
}

// Up to 8 item slots can be visible at a time
#define MAX_ITEMS_SHOWN 8

enum {
    SWITCH_POCKET_NONE,
    SWITCH_POCKET_LEFT,
    SWITCH_POCKET_RIGHT
};

enum {
    ACTION_USE,
    ACTION_TOSS,
    ACTION_REGISTER,
    ACTION_GIVE,
    ACTION_CANCEL,
    ACTION_BATTLE_USE,
    ACTION_CHECK,
    ACTION_WALK,
    ACTION_DESELECT,
    ACTION_CHECK_TAG,
    ACTION_CONFIRM,
    ACTION_SHOW,
    ACTION_GIVE_FAVOR_LADY,
    ACTION_CONFIRM_QUIZ_LADY,
    ACTION_BY_NAME,
    ACTION_BY_TYPE,
    ACTION_BY_AMOUNT,
    ACTION_BY_INDEX,
    ACTION_SUMMARY,
    ACTION_SELECT_CARD,
    ACTION_DESELECT_CARD,
    ACTION_REGISTER_TAP,
    ACTION_REGISTER_HOLD,
    ACTION_DUMMY,
};

enum {
    WIN_ITEM_LIST,
    WIN_DESCRIPTION,
    WIN_POCKET_NAME,
    WIN_TMHM_INFO_ICONS,
    WIN_TMHM_INFO,
    WIN_MESSAGE, // Identical to ITEMWIN_MESSAGE. Unused?
    WIN_BAG_MODE,
    WIN_TCG_POCKET_DOTS,
};

// Item list ID for toSwapPos to indicate an item is not currently being swapped
#define NOT_SWAPPING 0xFF

#define BAG_LIST_NAME_WIDTH (max(ITEM_NAME_LENGTH, MOVE_NAME_LENGTH) + 15)

struct ListBuffer1 {
    struct ListMenuItem subBuffers[MAX_POCKET_ITEMS];
};

struct TempWallyBag {
    struct ItemSlot bagPocket_Medicine[BAG_MEDICINE_COUNT];
    struct ItemSlot bagPocket_PokeBalls[BAG_POKEBALLS_COUNT];
    u8 bagPocket_TcgCounts[TCG_SAVE_CARD_COUNT_BYTES];
    u16 cursorPosition[POCKETS_COUNT];
    u16 scrollPosition[POCKETS_COUNT];
    u16 unused;
    u16 pocket;
};

static void CB2_Bag(void);
static bool8 SetupBagMenu(void);
static void BagMenu_InitBGs(void);
static bool8 LoadBagMenu_Graphics(void);
static void LoadBagMenuTextWindows(void);
static void AllocateBagItemListBuffers(void);
static void LoadBagItemListBuffers(u8);
static void PrintPocketNames(const u8 *, const u8 *);
static void CopyPocketNameToWindow(u32);
static void PrintBagModeHeader(void);
static void DrawPocketIndicators(u8);
static bool8 IsBinderPocketName(const u8 *);
static void LoadBagPocketHeaderPalette(u8 pocketId);
static void PatchBagPocketHeaderTilemap(void);
static void CreatePocketScrollArrowPair(void);
static void CreatePocketSwitchArrowPair(void);
static void DestroyPocketSwitchArrowPair(void);
static void PrepareTMHMMoveWindow(void);
static bool8 IsWallysBag(void);
static void Task_WallyTutorialBagMenu(u8);
static void Task_BagMenu_HandleInput(u8);
static void GetItemNameFromPocket(u8 *dest, enum Item itemId);
static void PrintItemDescription(int);
static void BagMenu_PrintCursorAtPos(u8, u8);
static void BagMenu_Print(u8, u8, const u8 *, u8, u8, u8, u8, u8, u8);
static void Task_CloseBagMenu(u8);
static u8 AddItemMessageWindow(u8);
static void RemoveItemMessageWindow(u8);
static void ReturnToItemList(u8);
static void PrintItemQuantity(u8, s16);
static u8 BagMenu_AddWindow(u8);
static u8 GetSwitchBagPocketDirection(void);
static void SwitchBagPocket(u8, s16, bool16);
static void SwitchBagPocketTo(u8, u8, s16, bool16);
static bool8 CanSwapItems(void);
static void StartItemSwap(u8 taskId);
static void Task_SwitchBagPocket(u8);
static void Task_HandleSwappingItemsInput(u8);
static void DoItemSwap(u8);
static void CancelItemSwap(u8);
static void PrintTMHMMoveData(enum Item itemId);
static void PrintContextMenuItems(u8);
static void PrintContextMenuItemGrid(u8, u8, u8);
static void Task_ItemContext_SingleRow(u8);
static void Task_ItemContext_MultipleRows(u8);
static bool8 IsValidContextMenuPos(s8);
static void BagMenu_RemoveWindow(u8);
static void PrintThereIsNoPokemon(u8);
static void Task_ChooseHowManyToToss(u8);
static void AskTossItems(u8);
static void Task_ChooseHowManyToAddCard(u8);
static bool8 AdjustTcgCardQuantity(s16 *quantity, s16 max);
static void RestoreTcgPcBinderList(u8, bool8);
static bool8 IsTcgPcBinderCardList(void);
static bool8 IsTcgPcCardFullySelected(u16 cardId);
static const u8 *GetTcgAddCardFailureText(u8);
static void Task_RemoveItemFromBag(u8);
static void Task_TossItemFromBag(u8 taskId);
static void ItemMenu_Cancel(u8);
static void ItemMenu_RegisterHold(u8);
static void ItemMenu_CheckWhichRegister(u8);
static void Task_LoadRegisterOptions(u8);
static void HandleErrorMessage(u8);
static void PrintItemCantBeHeld(u8);
static void DisplayCurrentMoneyWindow(void);
static void DisplaySellItemPriceAndConfirm(u8);
static void InitSellHowManyInput(u8);
static void AskSellItems(u8);
static void RemoveMoneyWindow(void);
static void Task_ChooseHowManyToSell(u8);
static void SellItem(u8);
static void WaitAfterItemSell(u8);
static void TryDepositItem(u8);
static void Task_ChooseHowManyToDeposit(u8 taskId);
static void WaitDepositErrorMessage(u8);
static void CB2_ApprenticeExitBagMenu(void);
static void CB2_FavorLadyExitBagMenu(void);
static void CB2_QuizLadyExitBagMenu(void);
static void UpdatePocketItemLists(void);
static void InitPocketListPositions(void);
static void InitPocketScrollPositions(void);
static u8 CreateBagInputHandlerTask(u8);
static void DrawItemListBgRow(u8);
static void BagMenu_MoveCursorCallback(s32, bool8, struct ListMenu *);
static void BagMenu_ItemPrintCallback(u8, u32, u8);
static void ItemMenu_UseOutOfBattle(u8);
static void ItemMenu_Toss(u8);
static void ItemMenu_Register(u8);
static void ItemMenu_Give(u8);
static void ItemMenu_Cancel(u8);
static void ItemMenu_UseInBattle(u8);
static void ItemMenu_CheckTag(u8);
static void ItemMenu_Show(u8);
static void ItemMenu_GiveFavorLady(u8);
static void ItemMenu_ConfirmQuizLady(u8);
static void Task_ItemContext_Normal(u8);
static void Task_ItemContext_GiveToParty(u8);
static void Task_ItemContext_Sell(u8);
static void Task_ItemContext_Deposit(u8);
static void Task_ItemContext_GiveToPC(u8);
static void ItemMenu_Summary(u8);
static void ItemMenu_SelectCard(u8);
static void CB2_ShowBagCardSummary(void);
static void ConfirmToss(u8);
static void CancelToss(u8);
static void ConfirmSell(u8);
static void CancelSell(u8);
static void Task_FadeAndCloseBagMenuIfMulch(u8 taskId);

static const u8 sText_Var1CantBeHeldHere[] = _("The {STR_VAR_1} can't be held\nhere.");
static const u8 sText_DepositHowManyVar1[] = _("Deposit how many\n{STR_VAR_1}?");
static const u8 sText_DepositedVar2Var1s[] = _("Deposited {STR_VAR_2}\n{STR_VAR_1}.");
static const u8 sText_AddCardHowManyVar1[] = _("Add how many\n{STR_VAR_1}?");
static const u8 sText_AlreadyAddedThisCard[] = _("You already added\nthis card!");
static const u8 sText_MaxTwoCopiesOrDeckFull[] = _("Max 2 copies or\n20 cards!");
static const u8 sText_DeckHas20Cards[] = _("This DECK has\n20 cards!");
static const u8 sText_NoRoomForItems[] = _("There's no room to\nstore items.");
static const u8 sText_CantStoreImportantItems[] = _("Important items\ncan't be stored in\nthe PC!");
static const u8 sText_BagModeHeader[] = _("{L_BUTTON} BINDER {R_BUTTON} BAG");
static const u16 sBagModeHeaderPalette[] = INCBIN_U16("graphics/interface/option_menu_text_custom.gbapal");

static void Task_LoadBagSortOptions(u8 taskId);
static void ItemMenu_SortByName(u8 taskId);
static void ItemMenu_SortByType(u8 taskId);
static void ItemMenu_SortByAmount(u8 taskId);
static void ItemMenu_SortByIndex(u8 taskId);
static void SortBagItems(u8 taskId);
static void Task_SortFinish(u8 taskId);
static void MergeSort(struct BagPocket *pocket, s32 (*comparator)(enum Pocket, struct ItemSlot, struct ItemSlot));
static s32 CompareItemsAlphabetically(enum Pocket pocketId, struct ItemSlot item1, struct ItemSlot item2);
static s32 CompareItemsByMost(enum Pocket pocketId, struct ItemSlot item1, struct ItemSlot item2);
static s32 CompareItemsByType(enum Pocket pocketId, struct ItemSlot item1, struct ItemSlot item2);
static s32 CompareItemsByIndex(enum Pocket pocketId, struct ItemSlot item1, struct ItemSlot item2);

static const struct BgTemplate sBgTemplates_ItemMenu[] =
{
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0,
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
    {
        .bg = 2,
        .charBaseIndex = 3,
        .mapBaseIndex = 29,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0,
    },
};

static const struct ListMenuTemplate sItemListMenu =
{
    .items = NULL,
    .moveCursorFunc = BagMenu_MoveCursorCallback,
    .itemPrintFunc = BagMenu_ItemPrintCallback,
    .totalItems = 0,
    .maxShowed = 0,
    .windowId = WIN_ITEM_LIST,
    .header_X = 0,
    .item_X = 8,
    .cursor_X = 0,
    .upText_Y = 1,
    .cursorPal = 1,
    .fillValue = 0,
    .cursorShadowPal = 3,
    .lettersSpacing = 0,
    .itemVerticalPadding = 0,
    .scrollMultiple = LIST_NO_MULTIPLE_SCROLL,
    .fontId = FONT_NARROW,
    .cursorKind = CURSOR_BLACK_ARROW
};

static const u8 sText_NothingToSort[] = _("There's nothing to sort!");
static const struct MenuAction sItemMenuActions[] = {
    [ACTION_USE]               = {gMenuText_Use,                {ItemMenu_UseOutOfBattle}},
    [ACTION_TOSS]              = {gMenuText_Toss,               {ItemMenu_Toss}},
    [ACTION_REGISTER]          = {gMenuText_Register,           {ItemMenu_CheckWhichRegister}},
    [ACTION_GIVE]              = {gMenuText_Give,               {ItemMenu_Give}},
    [ACTION_CANCEL]            = {gText_Cancel2,                {ItemMenu_Cancel}},
    [ACTION_BATTLE_USE]        = {gMenuText_Use,                {ItemMenu_UseInBattle}},
    [ACTION_CHECK]             = {COMPOUND_STRING("CHECK"),     {ItemMenu_UseOutOfBattle}},
    [ACTION_WALK]              = {COMPOUND_STRING("WALK"),      {ItemMenu_UseOutOfBattle}},
    [ACTION_DESELECT]          = {COMPOUND_STRING("DESELECT"),  {ItemMenu_CheckWhichRegister}},
    [ACTION_CHECK_TAG]         = {COMPOUND_STRING("CHECK TAG"), {ItemMenu_CheckTag}},
    [ACTION_CONFIRM]           = {gMenuText_Confirm,            {Task_FadeAndCloseBagMenu}},
    [ACTION_SHOW]              = {COMPOUND_STRING("SHOW"),      {ItemMenu_Show}},
    [ACTION_GIVE_FAVOR_LADY]   = {gMenuText_Give2,              {ItemMenu_GiveFavorLady}},
    [ACTION_CONFIRM_QUIZ_LADY] = {gMenuText_Confirm,            {ItemMenu_ConfirmQuizLady}},
    [ACTION_BY_NAME]           = {COMPOUND_STRING("NAME"),      {ItemMenu_SortByName}},
    [ACTION_BY_TYPE]           = {COMPOUND_STRING("TYPE"),      {ItemMenu_SortByType}},
    [ACTION_BY_AMOUNT]         = {COMPOUND_STRING("AMOUNT"),    {ItemMenu_SortByAmount}},
    [ACTION_BY_INDEX]          = {COMPOUND_STRING("INDEX"),     {ItemMenu_SortByIndex}},
    [ACTION_SUMMARY]           = {COMPOUND_STRING("SUMMARY"),   {ItemMenu_Summary}},
    [ACTION_SELECT_CARD]       = {COMPOUND_STRING("SELECT"),    {ItemMenu_SelectCard}},
    [ACTION_DESELECT_CARD]     = {COMPOUND_STRING("DESELECT"),  {ItemMenu_SelectCard}},
    [ACTION_REGISTER_TAP]      = {COMPOUND_STRING("TAP"),      {ItemMenu_Register}},
    [ACTION_REGISTER_HOLD]     = {COMPOUND_STRING("HOLD"),     {ItemMenu_RegisterHold}},
    [ACTION_DUMMY]             = {gText_EmptyString2, {NULL}}
};

// these are all 2D arrays with a width of 2 but are represented as 1D arrays
// ACTION_DUMMY is used to represent blank spaces
static const u8 sContextMenuItems_ItemsPocket[] = {
    ACTION_USE,         ACTION_GIVE,
    ACTION_TOSS,        ACTION_CANCEL
};

static const u8 sContextMenuItems_KeyItemsPocket[] = {
    ACTION_USE,         ACTION_REGISTER,
    ACTION_DUMMY,       ACTION_CANCEL
};

static const u8 sRegisterOptions[] = {
    ACTION_REGISTER_TAP, ACTION_REGISTER_HOLD,
};

static const u8 sText_RegisterHow[] = _("Register this\nitem by tapping or\nholding SELECT?");

static const u8 sContextMenuItems_BallsPocket[] = {
    ACTION_USE,         ACTION_GIVE,
    ACTION_TOSS,        ACTION_CANCEL
};

static const u8 sContextMenuItems_TmHmPocket[] = {
    ACTION_USE,         ACTION_GIVE,
    ACTION_DUMMY,       ACTION_CANCEL
};

static const u8 sContextMenuItems_BerriesPocket[] = {
    ACTION_USE,         ACTION_DUMMY,
    ACTION_GIVE,        ACTION_TOSS,
    ACTION_CHECK_TAG,   ACTION_CANCEL
};

static const u8 sContextMenuItems_MedicinePocket[] = {
    ACTION_USE,         ACTION_GIVE,
    ACTION_TOSS,        ACTION_CANCEL
};

// TCG mode has no RPG party, so GIVE is never available. Pockets whose
// actions cannot target a party also drop USE. Remaining entries keep the
// usual reading order with any empty cell at bottom-left.
static const u8 sContextMenuItems_ItemsPocket_Tcg[] = {
    ACTION_USE,         ACTION_TOSS,
    ACTION_DUMMY,       ACTION_CANCEL
};

static const u8 sContextMenuItems_BallsPocket_Tcg[] = {
    ACTION_TOSS,        ACTION_CANCEL
};

static const u8 sContextMenuItems_TmHmPocket_Tcg[] = {
    ACTION_CANCEL
};

static const u8 sContextMenuItems_BerriesPocket_Tcg[] = {
    ACTION_TOSS,        ACTION_CHECK_TAG,
    ACTION_DUMMY,       ACTION_CANCEL
};

static const u8 sContextMenuItems_MedicinePocket_Tcg[] = {
    ACTION_TOSS,        ACTION_CANCEL
};

#if I_COMBINE_BAG_POCKETS == FALSE
static const u8 sContextMenuItems_BattleItemsPocket[] = {
    ACTION_USE,         ACTION_GIVE,
    ACTION_TOSS,        ACTION_CANCEL
};

static const u8 sContextMenuItems_TreasuresPocket[] = {
    ACTION_GIVE,        ACTION_DUMMY,
    ACTION_TOSS,        ACTION_CANCEL
};

static const u8 sContextMenuItems_BattleItemsPocket_Tcg[] = {
    ACTION_USE,         ACTION_TOSS,
    ACTION_DUMMY,       ACTION_CANCEL
};

static const u8 sContextMenuItems_TreasuresPocket_Tcg[] = {
    ACTION_TOSS,        ACTION_CANCEL
};
#endif

static const u8 sContextMenuItems_BattleUse[] = {
    ACTION_BATTLE_USE,  ACTION_CANCEL
};

static const u8 sContextMenuItems_Give[] = {
    ACTION_GIVE,        ACTION_CANCEL
};

static const u8 sContextMenuItems_TcgCardsPocket[] = {
    ACTION_SUMMARY,     ACTION_TOSS,
    ACTION_DUMMY,       ACTION_CANCEL,
};

// In battle the Bag only displays card summaries for TCG pockets; cards are
// played from HAND, never as vanilla items.
static const u8 sContextMenuItems_TcgCardsBattle[] = {
    ACTION_SUMMARY,     ACTION_CANCEL
};

static const u8 sContextMenuItems_TcgCardsPcBox[] = {
    ACTION_SELECT_CARD, ACTION_SUMMARY,
    ACTION_DUMMY,       ACTION_CANCEL,
};

static const u8 sContextMenuItems_Cancel[] = {
    ACTION_CANCEL
};

static const u8 sContextMenuItems_BerryBlenderCrush[] = {
    ACTION_CONFIRM,     ACTION_CHECK_TAG,
    ACTION_DUMMY,       ACTION_CANCEL
};

static const u8 sContextMenuItems_Apprentice[] = {
    ACTION_SHOW,        ACTION_CANCEL
};

static const u8 sContextMenuItems_FavorLady[] = {
    ACTION_GIVE_FAVOR_LADY, ACTION_CANCEL
};

static const u8 sContextMenuItems_QuizLady[] = {
    ACTION_CONFIRM_QUIZ_LADY, ACTION_CANCEL
};

static const TaskFunc sContextMenuFuncs[] = {
    [ITEMMENULOCATION_FIELD] =                  Task_ItemContext_Normal,
    [ITEMMENULOCATION_BATTLE] =                 Task_ItemContext_Normal,
    [ITEMMENULOCATION_PARTY] =                  Task_ItemContext_GiveToParty,
    [ITEMMENULOCATION_SHOP] =                   Task_ItemContext_Sell,
    [ITEMMENULOCATION_BERRY_TREE] =             Task_FadeAndCloseBagMenu,
    [ITEMMENULOCATION_BERRY_BLENDER_CRUSH] =    Task_ItemContext_Normal,
    [ITEMMENULOCATION_ITEMPC] =                 Task_ItemContext_Deposit,
    [ITEMMENULOCATION_FAVOR_LADY] =             Task_ItemContext_Normal,
    [ITEMMENULOCATION_QUIZ_LADY] =              Task_ItemContext_Normal,
    [ITEMMENULOCATION_APPRENTICE] =             Task_ItemContext_Normal,
    [ITEMMENULOCATION_WALLY] =                  NULL,
    [ITEMMENULOCATION_PCBOX] =                  Task_ItemContext_GiveToPC,
    [ITEMMENULOCATION_BERRY_TREE_MULCH] =       Task_FadeAndCloseBagMenuIfMulch,
};

static const struct YesNoFuncTable sYesNoTossFunctions = {ConfirmToss, CancelToss};

static const struct YesNoFuncTable sYesNoSellItemFunctions = {ConfirmSell, CancelSell};

static const struct ScrollArrowsTemplate sBagScrollArrowsTemplate = {
    .firstArrowType = SCROLL_ARROW_LEFT,
    .firstX = 28,
    .firstY = 16,
    .secondArrowType = SCROLL_ARROW_RIGHT,
    .secondX = 100,
    .secondY = 16,
    .fullyUpThreshold = -1,
    .fullyDownThreshold = -1,
    .tileTag = TAG_BAG_SCROLL_ARROW,
    .palTag = TAG_BAG_SCROLL_ARROW,
    .palNum = 0,
};

static const u8 sRegisteredSelect_Gfx[] = INCBIN_U8("graphics/bag/select_button.4bpp");
static const u8 sRegisteredSelectHold_Gfx[] = INCBIN_U8("graphics/bag/select_button_hold.4bpp");
// TCG Add Cards quantity badges are pre-rendered for 1 or 2 selected copies
// (the deck copy limit) so the multiplication sign and its shadow stay pixel
// aligned. All-selected badges are red; partial-selection badges use the
// vanilla hold (gray) background.
static const u8 sTcgCardBadgeAll1_Gfx[] = INCBIN_U8("graphics/bag/select_badge_1.4bpp");
static const u8 sTcgCardBadgeAll2_Gfx[] = INCBIN_U8("graphics/bag/select_badge_2.4bpp");
static const u8 sTcgCardBadgeSome1_Gfx[] = INCBIN_U8("graphics/bag/select_badge_hold_1.4bpp");
static const u8 sTcgCardBadgeSome2_Gfx[] = INCBIN_U8("graphics/bag/select_badge_hold_2.4bpp");

// BG palette 1 slots used only by the TCG Add Cards quantity badge image
// shadows. They are populated in TCG mode so each badge shadow is a darker
// shade of its fill color.
enum {
    TCG_BADGE_SHADOW_RED = 7,
    TCG_BADGE_SHADOW_GREEN = 8,
    TCG_BADGE_SHADOW_GRAY = 9,
};
static const u16 sTcgBadgeShadowPalette[] =
{
    RGB(20, 0, 0),
    RGB(0, 20, 0),
    RGB(12, 12, 12),
};

// Palette bank 3 slot reserved for Colorless's black-on-white pocket name
// shadow, kept lighter than the shadow used on colored ribbons.
#define TCG_BINDER_COLORLESS_SHADOW_IDX 5

enum {
    COLORID_NORMAL,
    COLORID_POCKET_NAME,
    COLORID_GRAY_CURSOR,
    COLORID_UNUSED,
    COLORID_TMHM_INFO,
    COLORID_BAG_MODE,
    COLORID_TCG_BINDER_NAME, // Bank 3: white foreground, medium gray shadow
    COLORID_TCG_BINDER_DARK_NAME, // Bank 3: black foreground, lighter gray shadow (white pocket)
    COLORID_NONE = 0xFF
};
static const u8 sFontColorTable[][3] = {
                            // bgColor, textColor, shadowColor
    [COLORID_NORMAL]      = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE,      TEXT_COLOR_LIGHT_GRAY},
    [COLORID_POCKET_NAME] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE,      TEXT_COLOR_RED},
    [COLORID_GRAY_CURSOR] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_LIGHT_GRAY, TEXT_COLOR_GREEN},
    [COLORID_UNUSED]      = {TEXT_COLOR_DARK_GRAY,   TEXT_COLOR_WHITE,      TEXT_COLOR_LIGHT_GRAY},
    [COLORID_TMHM_INFO]   = {TEXT_COLOR_TRANSPARENT, TEXT_DYNAMIC_COLOR_5,  TEXT_DYNAMIC_COLOR_1},
    [COLORID_BAG_MODE]    = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE,      TEXT_COLOR_DARK_GRAY},
    [COLORID_TCG_BINDER_NAME] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY},
    [COLORID_TCG_BINDER_DARK_NAME] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE, TCG_BINDER_COLORLESS_SHADOW_IDX}
};

static const struct WindowTemplate sDefaultBagWindows[] =
{
    [WIN_ITEM_LIST] = {
        .bg = 0,
        .tilemapLeft = 14,
        .tilemapTop = 2,
        .width = 15,
        .height = 16,
        .paletteNum = 1,
        .baseBlock = 0x27,
    },
    [WIN_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 13,
        .width = 14,
        .height = 6,
        .paletteNum = 1,
        .baseBlock = 0x117,
    },
    [WIN_POCKET_NAME] = {
        .bg = 0,
        .tilemapLeft = 4,
        .tilemapTop = 1,
        .width = 8,
        .height = 2,
        .paletteNum = 3,
        .baseBlock = 0x1A1,
    },
    [WIN_TMHM_INFO_ICONS] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 13,
        .width = 5,
        .height = 6,
        .paletteNum = 12,
        .baseBlock = 0x16B,
    },
    [WIN_TMHM_INFO] = {
        .bg = 0,
        .tilemapLeft = 7,
        .tilemapTop = 13,
        .width = 4,
        .height = 6,
        .paletteNum = 12,
        .baseBlock = 0x189,
    },
    [WIN_MESSAGE] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 27,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x1B1,
    },
    [WIN_BAG_MODE] = {
        .bg = 1,
        .tilemapLeft = 0,
        .tilemapTop = 2,
        .width = 14,
        .height = 3,
        .paletteNum = 2,
        .baseBlock = 0x280,
    },
    [WIN_TCG_POCKET_DOTS] = {
        .bg = 1,
        .tilemapLeft = 0,
        .tilemapTop = 5,
        .width = 5,
        .height = 4,
        .paletteNum = 1,
        .baseBlock = 0x2B0,
    },
    DUMMY_WIN_TEMPLATE,
};

static const struct WindowTemplate sContextMenuWindowTemplates[] =
{
    [ITEMWIN_1x1] = {
        .bg = 1,
        .tilemapLeft = 22,
        .tilemapTop = 17,
        .width = 7,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x21D,
    },
    [ITEMWIN_1x2] = {
        .bg = 1,
        .tilemapLeft = 22,
        .tilemapTop = 15,
        .width = 7,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x21D,
    },
    [ITEMWIN_2x2] = {
        .bg = 1,
        .tilemapLeft = 15,
        .tilemapTop = 15,
        .width = 14,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x21D,
    },
    [ITEMWIN_2x3] = {
        .bg = 1,
        .tilemapLeft = 15,
        .tilemapTop = 13,
        .width = 14,
        .height = 6,
        .paletteNum = 15,
        .baseBlock = 0x21D,
    },
    [ITEMWIN_MESSAGE] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 27,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x1B1,
    },
    [ITEMWIN_YESNO_LOW] = { // Yes/No tucked in corner, for toss confirm
        .bg = 1,
        .tilemapLeft = 24,
        .tilemapTop = 15,
        .width = 5,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x21D,
    },
    [ITEMWIN_YESNO_HIGH] = { // Yes/No higher up, positioned above a lower message box
        .bg = 1,
        .tilemapLeft = 21,
        .tilemapTop = 9,
        .width = 5,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x21D,
    },
    [ITEMWIN_QUANTITY] = { // Used for quantity of items to Toss/Deposit
        .bg = 1,
        .tilemapLeft = 24,
        .tilemapTop = 17,
        .width = 5,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x21D,
    },
    [ITEMWIN_QUANTITY_WIDE] = { // Used for quantity and price of items to Sell
        .bg = 1,
        .tilemapLeft = 18,
        .tilemapTop = 11,
        .width = 10,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x245,
    },
    [ITEMWIN_MONEY] = {
        .bg = 1,
        .tilemapLeft = 1,
        .tilemapTop = 1,
        .width = 10,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x231,
    },
};

EWRAM_DATA struct BagMenu *gBagMenu = 0;
EWRAM_DATA struct BagPosition gBagPosition = {0};
static EWRAM_DATA struct ListBuffer1 *sListBuffer1 = 0;
static EWRAM_DATA u8 *sListBuffer2 = 0;
EWRAM_DATA u16 gSpecialVar_ItemId = 0;
static EWRAM_DATA struct TempWallyBag *sTempWallyBag = 0;

void ResetBagScrollPositions(void)
{
    gBagPosition.pocket = DefaultBagPocketForGame();
    memset(gBagPosition.cursorPosition, 0, sizeof(gBagPosition.cursorPosition));
    memset(gBagPosition.scrollPosition, 0, sizeof(gBagPosition.scrollPosition));
}

void CB2_BagMenuFromStartMenu(void)
{
    GoToBagMenu(ITEMMENULOCATION_FIELD, DefaultBagPocketForGame(), CB2_ReturnToFieldWithOpenMenu);
}

void CB2_BagMenuFromBattle(void)
{
    if (CurrentBattlePyramidLocation() == PYRAMID_LOCATION_NONE)
        GoToBagMenu(ITEMMENULOCATION_BATTLE, POCKETS_COUNT, CB2_SetUpReshowBattleScreenAfterMenu2);
    else
        GoToBattlePyramidBagMenu(PYRAMIDBAG_LOC_BATTLE, CB2_SetUpReshowBattleScreenAfterMenu2);
}

// Choosing berry to plant
void CB2_ChooseBerry(void)
{
    GoToBagMenu(ITEMMENULOCATION_BERRY_TREE, POCKET_BERRIES, CB2_ReturnToFieldContinueScript);
}

// Choosing mulch to use
void CB2_ChooseMulch(void)
{
    GoToBagMenu(ITEMMENULOCATION_BERRY_TREE_MULCH, POCKET_ITEMS, CB2_ReturnToFieldContinueScript);
}

// Choosing berry for Berry Blender or Berry Crush
void ChooseBerryForMachine(MainCallback exitCallback)
{
    GoToBagMenu(ITEMMENULOCATION_BERRY_BLENDER_CRUSH, POCKET_BERRIES, exitCallback);
}

void CB2_GoToSellMenu(void)
{
    GoToBagMenu(ITEMMENULOCATION_SHOP, POCKETS_COUNT, CB2_ExitSellMenu);
}

void CB2_GoToItemDepositMenu(void)
{
    GoToBagMenu(ITEMMENULOCATION_ITEMPC, POCKETS_COUNT, CB2_PlayerPCExitBagMenu);
}

void ApprenticeOpenBagMenu(void)
{
    GoToBagMenu(ITEMMENULOCATION_APPRENTICE, POCKETS_COUNT, CB2_ApprenticeExitBagMenu);
    gSpecialVar_0x8005 = ITEM_NONE;
    gSpecialVar_Result = FALSE;
}

void FavorLadyOpenBagMenu(void)
{
    GoToBagMenu(ITEMMENULOCATION_FAVOR_LADY, POCKETS_COUNT, CB2_FavorLadyExitBagMenu);
    gSpecialVar_Result = FALSE;
}

void QuizLadyOpenBagMenu(void)
{
    GoToBagMenu(ITEMMENULOCATION_QUIZ_LADY, POCKETS_COUNT, CB2_QuizLadyExitBagMenu);
    gSpecialVar_Result = FALSE;
}

void GoToBagMenu(u8 location, u8 pocket, MainCallback exitCallback)
{
    if (Tcg_IsModeEnabled())
        SyncTcgPokedexFlags();

    gBagMenu = AllocZeroed(sizeof(*gBagMenu));
    if (gBagMenu == NULL)
    {
        // Alloc failed, exit
        SetMainCallback2(exitCallback);
    }
    else
    {
        if (location != ITEMMENULOCATION_LAST)
            gBagPosition.location = location;
        if (exitCallback)
            gBagPosition.exitCallback = exitCallback;
        if (pocket < POCKETS_COUNT)
            gBagPosition.pocket = pocket;
        if (gBagPosition.pocket >= POCKETS_COUNT)
            gBagPosition.pocket = DefaultBagPocketForGame();
        gBagMenu->pocketSwitchTarget = gBagPosition.pocket;
        if (gBagPosition.location == ITEMMENULOCATION_BERRY_TREE ||
            gBagPosition.location == ITEMMENULOCATION_BERRY_BLENDER_CRUSH ||
            gBagPosition.location == ITEMMENULOCATION_BERRY_TREE_MULCH)
            gBagMenu->pocketSwitchDisabled = TRUE;
        gBagMenu->newScreenCallback = NULL;
        gBagMenu->toSwapPos = NOT_SWAPPING;
        gBagMenu->pocketScrollArrowsTask = TASK_NONE;
        gBagMenu->pocketSwitchArrowsTask = TASK_NONE;
        memset(gBagMenu->spriteIds, SPRITE_NONE, sizeof(gBagMenu->spriteIds));
        memset(gBagMenu->windowIds, WINDOW_NONE, sizeof(gBagMenu->windowIds));
        SetMainCallback2(CB2_Bag);
    }
}

void CB2_BagMenuRun(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

void VBlankCB_BagMenuRun(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

#define tListTaskId        data[0]
#define tListPosition      data[1]
#define tQuantity          data[2]
#define tNeverRead         data[3]
#define tIsRegisterHold    data[5]
#define tItemCount         data[8]
#define tMsgWindowId       data[10]
#define tPocketSwitchDir   data[11]
#define tPocketSwitchTimer data[12]
#define tPocketSwitchState data[13]

static void CB2_Bag(void)
{
    while (MenuHelpers_ShouldWaitForLinkRecv() != TRUE && SetupBagMenu() != TRUE && MenuHelpers_IsLinkActive() != TRUE)
        {};
}

static bool8 SetupBagMenu(void)
{
    u8 taskId;

    switch (gMain.state)
    {
    case 0:
        SetVBlankHBlankCallbacksToNull();
        ClearScheduledBgCopiesToVram();
        gMain.state++;
        break;
    case 1:
        ScanlineEffect_Stop();
        gMain.state++;
        break;
    case 2:
        FreeAllSpritePalettes();
        gMain.state++;
        break;
    case 3:
        ResetPaletteFade();
        gPaletteFade.bufferTransferDisabled = TRUE;
        gMain.state++;
        break;
    case 4:
        ResetSpriteData();
        gMain.state++;
        break;
    case 5:
        gMain.state++;
        break;
    case 6:
        if (!MenuHelpers_IsLinkActive())
            ResetTasks();
        gMain.state++;
        break;
    case 7:
        BagMenu_InitBGs();
        gBagMenu->graphicsLoadState = 0;
        gMain.state++;
        break;
    case 8:
        if (!LoadBagMenu_Graphics())
            break;
        gMain.state++;
        break;
    case 9:
        LoadBagMenuTextWindows();
        gMain.state++;
        break;
    case 10:
        UpdatePocketItemLists();
        InitPocketListPositions();
        InitPocketScrollPositions();
        gMain.state++;
        break;
    case 11:
        AllocateBagItemListBuffers();
        gMain.state++;
        break;
    case 12:
        LoadBagItemListBuffers(gBagPosition.pocket);
        gMain.state++;
        break;
    case 13:
        PrintPocketNames(gPocketNamesStringsTable[gBagPosition.pocket], 0);
        CopyPocketNameToWindow(0);
        PrintBagModeHeader();
        DrawPocketIndicators(gBagPosition.pocket);
        gMain.state++;
        break;
    case 14:
        taskId = CreateBagInputHandlerTask(gBagPosition.location);
        gTasks[taskId].tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, gBagPosition.scrollPosition[gBagPosition.pocket], gBagPosition.cursorPosition[gBagPosition.pocket]);
        gTasks[taskId].tNeverRead = 0;
        gTasks[taskId].tItemCount = 0;
        gMain.state++;
        break;
    case 15:
        AddBagVisualSprite(gBagPosition.pocket);
        gMain.state++;
        break;
    case 16:
        CreateItemMenuSwapLine();
        gMain.state++;
        break;
    case 17:
        CreatePocketScrollArrowPair();
        CreatePocketSwitchArrowPair();
        gMain.state++;
        break;
    case 18:
        PrepareTMHMMoveWindow();
        gMain.state++;
        break;
    case 19:
        BlendPalettes(PALETTES_ALL, 16, 0);
        gMain.state++;
        break;
    case 20:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        gPaletteFade.bufferTransferDisabled = FALSE;
        gMain.state++;
        break;
    default:
        SetVBlankCallback(VBlankCB_BagMenuRun);
        SetMainCallback2(CB2_BagMenuRun);
        return TRUE;
    }
    return FALSE;
}

static void BagMenu_InitBGs(void)
{
    ResetVramOamAndBgCntRegs();
    memset(gBagMenu->tilemapBuffer, 0, sizeof(gBagMenu->tilemapBuffer));
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates_ItemMenu, ARRAY_COUNT(sBgTemplates_ItemMenu));
    SetBgTilemapBuffer(2, gBagMenu->tilemapBuffer);
    ResetAllBgsCoordinates();
    ScheduleBgCopyTilemapToVram(2);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
}

static bool8 LoadBagMenu_Graphics(void)
{
    switch (gBagMenu->graphicsLoadState)
    {
    case 0:
        ResetTempTileDataBuffers();
        DecompressAndCopyTileDataToVram(2, gBagScreen_Gfx, 0, 0, 0);
        gBagMenu->graphicsLoadState++;
        break;
    case 1:
        if (FreeTempTileDataBuffersIfPossible() != TRUE)
        {
            DecompressDataWithHeaderWram(gBagScreen_GfxTileMap, gBagMenu->tilemapBuffer);
            if (Tcg_IsModeEnabled())
                PatchBagPocketHeaderTilemap();
            gBagMenu->graphicsLoadState++;
        }
        break;
    case 2:
        if (!IsWallysBag() && gSaveBlock2Ptr->playerGender != MALE)
            LoadPalette(gBagScreenFemale_Pal, BG_PLTT_ID(0), 2 * PLTT_SIZE_4BPP);
        else
            LoadPalette(gBagScreenMale_Pal, BG_PLTT_ID(0), 2 * PLTT_SIZE_4BPP);
        if (Tcg_IsModeEnabled())
            LoadPalette(sTcgBadgeShadowPalette, BG_PLTT_ID(1) + TCG_BADGE_SHADOW_RED,
                sizeof(sTcgBadgeShadowPalette));
        LoadBagPocketHeaderPalette(gBagPosition.pocket);
        gBagMenu->graphicsLoadState++;
        break;
    case 3:
        if (IsWallysBag() == TRUE || gSaveBlock2Ptr->playerGender == MALE)
            LoadCompressedSpriteSheet(&gBagMaleSpriteSheet);
        else
            LoadCompressedSpriteSheet(&gBagFemaleSpriteSheet);
        gBagMenu->graphicsLoadState++;
        break;
    case 4:
        LoadSpritePalette(&gBagPaletteTable);
        gBagMenu->graphicsLoadState++;
        break;
    default:
        LoadListMenuSwapLineGfx();
        gBagMenu->graphicsLoadState = 0;
        return TRUE;
    }
    return FALSE;
}

static u8 CreateBagInputHandlerTask(u8 location)
{
    u8 taskId;
    if (location == ITEMMENULOCATION_WALLY)
        taskId = CreateTask(Task_WallyTutorialBagMenu, 0);
    else
        taskId = CreateTask(Task_BagMenu_HandleInput, 0);
    return taskId;
}

static void AllocateBagItemListBuffers(void)
{
    sListBuffer1 = Alloc(sizeof(*sListBuffer1));
}

static void LoadBagItemListBuffers(u8 pocketId)
{
    u16 i;
    u16 nameCount;
    u16 totalBytes = 0;
    u16 used = 0;
    u8 name[BAG_LIST_NAME_WIDTH];
    struct ListMenuItem *subBuffer;

    if (gBagMenu->numItemStacks[pocketId] == 0)
        return;

    if (!gBagMenu->hideCloseBagText)
    {
        nameCount = gBagMenu->numItemStacks[pocketId] - 1;
        totalBytes = StringLength(gText_CloseBag) + 1;
    }
    else
    {
        nameCount = gBagMenu->numItemStacks[pocketId];
    }

    // Size the name arena to the current pocket instead of reserving the
    // largest possible pocket on the shared heap. Battle bags are often opened
    // while battle allocations leave only a fragmented slice of the heap free.
    for (i = 0; i < nameCount; i++)
    {
        GetItemNameFromPocket(name, GetBagItemId(pocketId, i));
        totalBytes += StringLength(name) + 1;
    }

    Free(sListBuffer2);
    sListBuffer2 = Alloc(totalBytes);
    if (sListBuffer2 == NULL)
    {
        gBagMenu->numItemStacks[pocketId] = 0;
        gBagMenu->numShownItems[pocketId] = 0;
        gMultiuseListMenuTemplate = sItemListMenu;
        gMultiuseListMenuTemplate.totalItems = 0;
        gMultiuseListMenuTemplate.items = sListBuffer1->subBuffers;
        gMultiuseListMenuTemplate.maxShowed = 0;
        return;
    }

    subBuffer = sListBuffer1->subBuffers;
    for (i = 0; i < nameCount; i++)
    {
        GetItemNameFromPocket(sListBuffer2 + used, GetBagItemId(pocketId, i));
        subBuffer[i].name = sListBuffer2 + used;
        subBuffer[i].id = i;
        used += StringLength(sListBuffer2 + used) + 1;
    }
    if (!gBagMenu->hideCloseBagText)
    {
        StringCopy(sListBuffer2 + used, gText_CloseBag);
        subBuffer[i].name = sListBuffer2 + used;
        subBuffer[i].id = LIST_CANCEL;
    }
    gMultiuseListMenuTemplate = sItemListMenu;
    gMultiuseListMenuTemplate.totalItems = gBagMenu->numItemStacks[pocketId];
    gMultiuseListMenuTemplate.items = sListBuffer1->subBuffers;
    gMultiuseListMenuTemplate.maxShowed = gBagMenu->numShownItems[pocketId];
}

static void GetItemNameFromPocket(u8 *dest, enum Item itemId)
{
    u8 *end;

    if (IsBinderBagPocket(gBagPosition.pocket))
    {
        const struct TcgCardInfo *cardInfo = GetTcgCardInfo(itemId);
        const u8 *cardName = TcgCard_GetName(cardInfo);
        if (cardName != NULL)
        {
            end = TcgFormatCardCode(cardInfo->cardId, dest);
            *end++ = CHAR_SPACE;
            end = StringCopy(end, cardName);
            PrependFontIdToFit(dest, end, FONT_NARROW, 88);
            return;
        }
        end = CopyItemName(itemId, dest);
        PrependFontIdToFit(dest, end, FONT_NARROW, 88);
        return;
    }

    switch (gBagPosition.pocket)
    {
    case POCKET_TM_HM:
        end = StringCopy(gStringVar2, GetMoveName(ItemIdToBattleMoveId(itemId)));
        PrependFontIdToFit(gStringVar2, end, FONT_NARROW, NUM_TECHNICAL_MACHINES >= 100 ? 60 : 65);
        if (GetItemTMHMIndex(itemId) > NUM_TECHNICAL_MACHINES)
        {
            // Get HM number
            ConvertIntToDecimalStringN(gStringVar1, GetItemTMHMIndex(itemId) - NUM_TECHNICAL_MACHINES, STR_CONV_MODE_LEADING_ZEROS, 1);
            StringExpandPlaceholders(dest, gText_NumberItem_HM);
        }
        else
        {
            // Get TM number
            ConvertIntToDecimalStringN(gStringVar1, GetItemTMHMIndex(itemId), STR_CONV_MODE_LEADING_ZEROS, NUM_TECHNICAL_MACHINES >= 100 ? 3 : 2);
            StringExpandPlaceholders(dest, gText_NumberItem_TMBerry);
        }
        break;
    case POCKET_BERRIES:
        ConvertIntToDecimalStringN(gStringVar1, itemId - FIRST_BERRY_INDEX + 1, STR_CONV_MODE_LEADING_ZEROS, 2);
        end = CopyItemName(itemId, gStringVar2);
        PrependFontIdToFit(gStringVar2, end, FONT_NARROW, 61);
        StringExpandPlaceholders(dest, gText_NumberItem_TMBerry);
        break;
    default:
        end = CopyItemName(itemId, dest);
        PrependFontIdToFit(dest, end, FONT_NARROW, 88);
        break;
    }
}

static void BagMenu_MoveCursorCallback(s32 itemIndex, bool8 onInit, struct ListMenu *list)
{
    if (onInit != TRUE)
    {
        PlaySECursorMove(SE_SELECT);
        ShakeBagSprite();
    }
    if (gBagMenu->toSwapPos == NOT_SWAPPING)
    {
        RemoveBagItemIconSprite(gBagMenu->itemIconSlot ^ 1);
        if (itemIndex != LIST_CANCEL)
           AddBagItemIconSprite(GetBagItemId(gBagPosition.pocket, itemIndex), gBagMenu->itemIconSlot);
        else
           AddBagItemIconSprite(ITEM_LIST_END, gBagMenu->itemIconSlot);
        gBagMenu->itemIconSlot ^= 1;
        if (!gBagMenu->inhibitItemDescriptionPrint)
            PrintItemDescription(itemIndex);
    }
}

static bool8 IsTcgPcBinderCardList(void)
{
    return Tcg_IsModeEnabled()
        && gBagPosition.location == ITEMMENULOCATION_PCBOX
        && IsBinderBagPocket(gBagPosition.pocket)
        && gTcgBattleState.pcStorageMode == TCG_PC_MODE_CUSTOM_DECKS;
}

static bool8 IsTcgPcCardFullySelected(u16 cardId)
{
    u16 owned = GetCardQuantityInBag(cardId);
    u8 selected = Tcg_CountCardInCustomDeckBox(gTcgBattleState.pcCustomBox, cardId);

    return selected > 0 && selected >= owned;
}

static const u8 *GetTcgAddCardFailureText(u8 failure)
{
    switch (failure)
    {
    case TCG_ADD_CARD_ALREADY_ADDED:
        return sText_AlreadyAddedThisCard;
    case TCG_ADD_CARD_DECK_FULL:
        return sText_DeckHas20Cards;
    case TCG_ADD_CARD_COPY_LIMIT:
    default:
        return sText_MaxTwoCopiesOrDeckFull;
    }
}

static void BagMenu_ItemPrintCallback(u8 windowId, u32 itemIndex, u8 y)
{
    if (itemIndex != LIST_CANCEL)
    {
        s32 offset;

        if (gBagMenu->toSwapPos != NOT_SWAPPING)
        {
            // Swapping items, draw cursor at original item's location
            if (gBagMenu->toSwapPos == (u8)itemIndex)
                BagMenu_PrintCursorAtPos(y, COLORID_GRAY_CURSOR);
            else
                BagMenu_PrintCursorAtPos(y, COLORID_NONE);
        }

        struct ItemSlot itemSlot = GetBagItemIdAndQuantity(gBagPosition.pocket, itemIndex);

        // Draw HM icon
        if (gBagPosition.pocket == POCKET_TM_HM && GetItemTMHMIndex(itemSlot.itemId) > NUM_TECHNICAL_MACHINES)
            BlitBitmapToWindow(windowId, gBagMenuHMIcon_Gfx, 8, y - 1, 16, 16);

        if (IsBinderBagPocket(gBagPosition.pocket)
         || (gBagPosition.pocket != POCKET_KEY_ITEMS && GetItemImportance(itemSlot.itemId) == FALSE))
        {
            u8 selectedCount = 0;
            bool8 showTcgBadge = FALSE;

            if (IsTcgPcBinderCardList() && itemSlot.itemId != ITEM_NONE)
            {
                selectedCount = Tcg_CountCardInCustomDeckBox(gTcgBattleState.pcCustomBox, itemSlot.itemId);
                showTcgBadge = (selectedCount > 0);
            }

            if (showTcgBadge)
            {
                bool8 allSelected = (selectedCount >= itemSlot.quantity);
                const u8 *badgeGfx;

                if (allSelected)
                    badgeGfx = (selectedCount >= 2) ? sTcgCardBadgeAll2_Gfx : sTcgCardBadgeAll1_Gfx;
                else
                    badgeGfx = (selectedCount >= 2) ? sTcgCardBadgeSome2_Gfx : sTcgCardBadgeSome1_Gfx;
                BlitBitmapToWindow(windowId, badgeGfx, 96, y - 1, 24, 16);
            }
            else
            {
                // Print item quantity
                ConvertIntToDecimalStringN(gStringVar1, itemSlot.quantity, STR_CONV_MODE_RIGHT_ALIGN, MAX_ITEM_DIGITS);
                StringExpandPlaceholders(gStringVar4, gText_xVar1);
                offset = GetStringRightAlignXOffset(FONT_NARROW, gStringVar4, 119);
                BagMenu_Print(windowId, FONT_NARROW, gStringVar4, offset, y, 0, 0, TEXT_SKIP_DRAW, COLORID_NORMAL);
            }
        }
        else
        {
            // Print registered icon
            if (gSaveBlock1Ptr->registeredItem != ITEM_NONE && gSaveBlock1Ptr->registeredItem == itemSlot.itemId)
                BlitBitmapToWindow(windowId, sRegisteredSelect_Gfx, 96, y - 1, 24, 16);
            else if (gSaveBlock3Ptr->registeredItemHold != ITEM_NONE && gSaveBlock3Ptr->registeredItemHold == itemSlot.itemId)
                BlitBitmapToWindow(windowId, sRegisteredSelectHold_Gfx, 96, y - 1, 24, 16);
        }
    }
}

static void PrintItemDescription(int itemIndex)
{
    const u8 *str;
    u8 descBuf[TCG_CARD_DESC_BUFFER_SIZE];

    if (itemIndex != LIST_CANCEL)
    {
        u16 itemId = GetBagItemId(gBagPosition.pocket, itemIndex);
        if (IsBinderBagPocket(gBagPosition.pocket))
        {
            const struct TcgCardInfo *cardInfo = GetTcgCardInfo(itemId);
            if (cardInfo != NULL)
            {
                if (cardInfo->cardType == CARD_TYPE_TRAINER_ITEM
                 || cardInfo->cardType == CARD_TYPE_TRAINER_SUPPORTER)
                {
                    const u8 *description = TcgCard_GetDescriptionText(cardInfo, descBuf, sizeof(descBuf),
                        FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 3);
                    str = (description != NULL) ? description : GetItemDescription(itemId);
                }
                else
                {
                    TcgCard_BuildMemoText(cardInfo, gStringVar4, TCG_CARD_MEMO_WIDTH);
                    str = gStringVar4;
                }
            }
            else
            {
                str = GetItemDescription(itemId);
            }
        }
        else
        {
            str = GetItemDescription(itemId);
        }
    }
    else
    {
        // Print 'Cancel' description
        StringCopy(gStringVar1, gBagMenu_ReturnToStrings[gBagPosition.location]);
        StringExpandPlaceholders(gStringVar4, gText_ReturnToVar1);
        str = gStringVar4;
    }
    FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
    BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, str, 3, 1, 0, 0, 0, COLORID_NORMAL);
}

static void BagMenu_PrintCursor(u8 listTaskId, u8 colorIndex)
{
    BagMenu_PrintCursorAtPos(ListMenuGetYCoordForPrintingArrowCursor(listTaskId), colorIndex);
}

static void BagMenu_PrintCursorAtPos(u8 y, u8 colorIndex)
{
    if (colorIndex == COLORID_NONE)
        FillWindowPixelRect(WIN_ITEM_LIST, PIXEL_FILL(0), 0, y, GetMenuCursorDimensionByFont(FONT_NORMAL, 0), GetMenuCursorDimensionByFont(FONT_NORMAL, 1));
    else
        BagMenu_Print(WIN_ITEM_LIST, FONT_NORMAL, gText_SelectorArrow2, 0, y, 0, 0, 0, colorIndex);

}

static void CreatePocketScrollArrowPair(void)
{
    if (gBagMenu->pocketScrollArrowsTask == TASK_NONE)
        gBagMenu->pocketScrollArrowsTask = AddScrollIndicatorArrowPairParameterized(
            SCROLL_ARROW_UP,
            172,
            12,
            148,
            gBagMenu->numItemStacks[gBagPosition.pocket] - gBagMenu->numShownItems[gBagPosition.pocket],
            TAG_POCKET_SCROLL_ARROW,
            TAG_POCKET_SCROLL_ARROW,
            &gBagPosition.scrollPosition[gBagPosition.pocket]);
}

void BagDestroyPocketScrollArrowPair(void)
{
    if (gBagMenu->pocketScrollArrowsTask != TASK_NONE)
    {
        RemoveScrollIndicatorArrowPair(gBagMenu->pocketScrollArrowsTask);
        gBagMenu->pocketScrollArrowsTask = TASK_NONE;
    }
    DestroyPocketSwitchArrowPair();
}

static void CreatePocketSwitchArrowPair(void)
{
    if (gBagMenu->pocketSwitchDisabled != TRUE && gBagMenu->pocketSwitchArrowsTask == TASK_NONE)
        gBagMenu->pocketSwitchArrowsTask = AddScrollIndicatorArrowPair(&sBagScrollArrowsTemplate, &gBagPosition.pocketSwitchArrowPos);
}

static void DestroyPocketSwitchArrowPair(void)
{
    if (gBagMenu->pocketSwitchArrowsTask != TASK_NONE)
    {
        RemoveScrollIndicatorArrowPair(gBagMenu->pocketSwitchArrowsTask);
        gBagMenu->pocketSwitchArrowsTask = TASK_NONE;
    }
}

static void FreeBagMenu(void)
{
    Free(sListBuffer2);
    Free(sListBuffer1);
    sListBuffer2 = NULL;
    sListBuffer1 = NULL;
    FreeAllWindowBuffers();
    Free(gBagMenu);
}

void Task_FadeAndCloseBagMenu(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_CloseBagMenu;
}

static void Task_FadeAndCloseBagMenuIfMulch(u8 taskId)
{
    if (gSpecialVar_ItemId == ITEM_GROWTH_MULCH ||
        gSpecialVar_ItemId == ITEM_DAMP_MULCH ||
        gSpecialVar_ItemId == ITEM_STABLE_MULCH ||
        gSpecialVar_ItemId == ITEM_GOOEY_MULCH ||
        gSpecialVar_ItemId == ITEM_RICH_MULCH ||
        gSpecialVar_ItemId == ITEM_SURPRISE_MULCH ||
        gSpecialVar_ItemId == ITEM_BOOST_MULCH ||
        gSpecialVar_ItemId == ITEM_AMAZE_MULCH)
    {
        Task_FadeAndCloseBagMenu(taskId);
        return;
    }
    DisplayDadsAdviceCannotUseItemMessage(taskId, FALSE);
}

static void Task_CloseBagMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    if (!gPaletteFade.active)
    {
        // TCG deck PC adds cards directly from the binder SELECT flow; do
        // not let the legacy bag-return path add the last viewed card.
        if (Tcg_IsModeEnabled() && gBagPosition.location == ITEMMENULOCATION_PCBOX)
            gSpecialVar_ItemId = ITEM_NONE;
        DestroyListMenuTask(tListTaskId, &gBagPosition.scrollPosition[gBagPosition.pocket], &gBagPosition.cursorPosition[gBagPosition.pocket]);

        TCG_LOG("[TCG-BAG] close location=%d pocket=%d newScreenCB=%08X exitCB=%08X flags=%08X",
                gBagPosition.location, gBagPosition.pocket,
                (u32)gBagMenu->newScreenCallback, (u32)gBagPosition.exitCallback,
                gBattleTypeFlags);
        // If ready for a new screen (e.g. party menu for giving an item) go to that screen
        // Otherwise exit the bag and use callback set up when the bag was first opened
        if (gBagMenu->newScreenCallback != NULL)
            SetMainCallback2(gBagMenu->newScreenCallback);
        else
            SetMainCallback2(gBagPosition.exitCallback);

        BagDestroyPocketScrollArrowPair();
        ResetSpriteData();
        FreeAllSpritePalettes();
        FreeBagMenu();
        DestroyTask(taskId);
    }
}

void UpdatePocketItemList(enum Pocket pocketId)
{
    if (pocketId >= POCKETS_COUNT)
        return; // shouldn't even get here

    struct BagPocket *pocket = &gBagPockets[pocketId];
    switch (pocketId)
    {
    case POCKET_TM_HM:
    case POCKET_BERRIES:
        SortItemsInBag(pocket, SORT_BY_INDEX);
        break;
    default:
        CompactItemsInBagPocket(pocketId);
        break;
    }

    gBagMenu->numItemStacks[pocketId] = 0;

    for (u32 i = 0; i < pocket->capacity && BagPocket_GetSlotData(pocket, i).itemId; i++)
        gBagMenu->numItemStacks[pocketId]++;

    if (!gBagMenu->hideCloseBagText)
        gBagMenu->numItemStacks[pocketId]++;

    if (gBagMenu->numItemStacks[pocketId] > MAX_ITEMS_SHOWN)
        gBagMenu->numShownItems[pocketId] = MAX_ITEMS_SHOWN;
    else
        gBagMenu->numShownItems[pocketId] = gBagMenu->numItemStacks[pocketId];
}

static void UpdatePocketItemLists(void)
{
    u8 i;
    for (i = 0; i < POCKETS_COUNT; i++)
        UpdatePocketItemList(i);
}

void UpdatePocketListPosition(u8 pocketId)
{
    SetCursorWithinListBounds(&gBagPosition.scrollPosition[pocketId], &gBagPosition.cursorPosition[pocketId], gBagMenu->numShownItems[pocketId], gBagMenu->numItemStacks[pocketId]);
}

static void InitPocketListPositions(void)
{
    u8 i;
    for (i = 0; i < POCKETS_COUNT; i++)
        UpdatePocketListPosition(i);
}

static void InitPocketScrollPositions(void)
{
    u8 i;
    for (i = 0; i < POCKETS_COUNT; i++)
        SetCursorScrollWithinListBounds(&gBagPosition.scrollPosition[i], &gBagPosition.cursorPosition[i], gBagMenu->numShownItems[i], gBagMenu->numItemStacks[i], MAX_ITEMS_SHOWN);
}

u8 GetItemListPosition(u8 pocketId)
{
    return gBagPosition.scrollPosition[pocketId] + gBagPosition.cursorPosition[pocketId];
}

void DisplayItemMessage(u8 taskId, u8 fontId, const u8 *str, TaskFunc callback)
{
    s16 *data = gTasks[taskId].data;

    tMsgWindowId = AddItemMessageWindow(ITEMWIN_MESSAGE);
    FillWindowPixelBuffer(tMsgWindowId, PIXEL_FILL(1));
    DisplayMessageAndContinueTask(taskId, tMsgWindowId, 10, 13, fontId, GetPlayerTextSpeedDelay(), str, callback);
    ScheduleBgCopyTilemapToVram(1);
}

void CloseItemMessage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];
    RemoveItemMessageWindow(ITEMWIN_MESSAGE);
    DestroyListMenuTask(tListTaskId, scrollPos, cursorPos);
    UpdatePocketItemList(gBagPosition.pocket);
    UpdatePocketListPosition(gBagPosition.pocket);
    LoadBagItemListBuffers(gBagPosition.pocket);
    tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
    ScheduleBgCopyTilemapToVram(0);
    ReturnToItemList(taskId);
}

static void AddItemQuantityWindow(u8 windowType)
{
    PrintItemQuantity(BagMenu_AddWindow(windowType), 1);
}

static void PrintItemQuantity(u8 windowId, s16 quantity)
{
    ConvertIntToDecimalStringN(gStringVar1, quantity, STR_CONV_MODE_LEADING_ZEROS, MAX_ITEM_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_xVar1);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, gStringVar4, GetStringCenterAlignXOffset(FONT_NORMAL, gStringVar4, 0x28), 2, 0, 0);
}

// Prints the quantity of items to be sold and the amount that would be earned
static void PrintItemSoldAmount(int windowId, int numSold, int moneyEarned)
{
    ConvertIntToDecimalStringN(gStringVar1, numSold, STR_CONV_MODE_LEADING_ZEROS, MAX_ITEM_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_xVar1);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, 0);
    PrintMoneyAmount(windowId, CalculateMoneyTextHorizontalPosition(moneyEarned), 1, moneyEarned, 0);
}

static void Task_BagMenu_HandleInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];
    s32 listPosition;

    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE && !gPaletteFade.active)
    {
        if (!gBagMenu->pocketSwitchDisabled && Tcg_IsModeEnabled())
        {
            if (JOY_NEW(L_BUTTON))
            {
                if (gBagPosition.pocket != POCKET_BINDER_GRASS)
                {
                    PlaySECursorMove(SE_SELECT);
                    SwitchBagPocketTo(taskId, POCKET_BINDER_GRASS,
                        CombinedBagSwitchDirection(gBagPosition.pocket, POCKET_BINDER_GRASS), FALSE);
                }
                return;
            }
            if (JOY_NEW(R_BUTTON))
            {
                if (gBagPosition.pocket != POCKET_ITEMS)
                {
                    PlaySECursorMove(SE_SELECT);
                    SwitchBagPocketTo(taskId, POCKET_ITEMS,
                        CombinedBagSwitchDirection(gBagPosition.pocket, POCKET_ITEMS), FALSE);
                }
                return;
            }
        }
        switch (GetSwitchBagPocketDirection())
        {
        case SWITCH_POCKET_LEFT:
            SwitchBagPocket(taskId, MENU_CURSOR_DELTA_LEFT, FALSE);
            return;
        case SWITCH_POCKET_RIGHT:
            SwitchBagPocket(taskId, MENU_CURSOR_DELTA_RIGHT, FALSE);
            return;
        default:
            if (JOY_NEW(SELECT_BUTTON))
            {
                if (CanSwapItems() == TRUE)
                {
                    ListMenuGetScrollAndRow(tListTaskId, scrollPos, cursorPos);
                    if ((*scrollPos + *cursorPos) != gBagMenu->numItemStacks[gBagPosition.pocket] - 1)
                    {
                        PlaySE(SE_SELECT);
                        StartItemSwap(taskId);
                    }
                }
                return;
            }
            else if (JOY_NEW(START_BUTTON))
            {
                if ((gBagMenu->numItemStacks[gBagPosition.pocket] - 1) <= 1) //can't sort with 0 or 1 item in bag
                {
                    static const u8 sText_NothingToSort[] = _("There's nothing to sort!");
                    PlaySE(SE_FAILURE);
                    DisplayItemMessage(taskId, 1, sText_NothingToSort, HandleErrorMessage);
                    break;
                }
                else
                {
                    struct ItemSlot tempItem;
                    data[1] = GetItemListPosition(gBagPosition.pocket);
                    tempItem = GetBagItemIdAndQuantity(gBagPosition.pocket, data[1]);
                    data[2] = tempItem.quantity;
                    if (gBagPosition.cursorPosition[gBagPosition.pocket] == gBagMenu->numItemStacks[gBagPosition.pocket])
                        break;
                    else
                        gSpecialVar_ItemId = tempItem.itemId;

                    PlaySE(SE_SELECT);
                    BagDestroyPocketScrollArrowPair();
                    BagMenu_PrintCursor(tListTaskId, COLORID_GRAY_CURSOR);
                    ListMenuGetScrollAndRow(data[0], scrollPos, cursorPos);
                    gTasks[taskId].func = Task_LoadBagSortOptions;
                    return;
                }
            }
            break;
        }

        listPosition = ListMenu_ProcessInput(tListTaskId);
        ListMenuGetScrollAndRow(tListTaskId, scrollPos, cursorPos);
        switch (listPosition)
        {
        case LIST_NOTHING_CHOSEN:
            break;
        case LIST_CANCEL:
            if (gBagPosition.location == ITEMMENULOCATION_BERRY_BLENDER_CRUSH)
            {
                PlaySE(SE_FAILURE);
                break;
            }
            PlaySE(SE_SELECT);
            gSpecialVar_ItemId = ITEM_NONE;
            gTasks[taskId].func = Task_FadeAndCloseBagMenu;
            break;
        default: // A_BUTTON
            {
                struct ItemSlot itemSlot = GetBagItemIdAndQuantity(gBagPosition.pocket, listPosition);
                PlaySE(SE_SELECT);
                BagDestroyPocketScrollArrowPair();
                BagMenu_PrintCursor(tListTaskId, COLORID_GRAY_CURSOR);
                tListPosition = listPosition;
                gSpecialVar_ItemId = itemSlot.itemId;
                tQuantity = itemSlot.quantity;
                sContextMenuFuncs[gBagPosition.location](taskId);
            }
            break;
        }
    }
}

static void ReturnToItemList(u8 taskId)
{
    CreatePocketScrollArrowPair();
    CreatePocketSwitchArrowPair();
    ClearWindowTilemap(WIN_TMHM_INFO_ICONS);
    ClearWindowTilemap(WIN_TMHM_INFO);
    PutWindowTilemap(WIN_DESCRIPTION);
    ScheduleBgCopyTilemapToVram(0);
    gTasks[taskId].func = Task_BagMenu_HandleInput;
}

static u8 GetSwitchBagPocketDirection(void)
{
    u8 LRKeys = 0;

    if (gBagMenu->pocketSwitchDisabled)
        return SWITCH_POCKET_NONE;
    if (!Tcg_IsModeEnabled())
        LRKeys = GetLRKeysPressed();
    if (JOY_NEW(DPAD_LEFT) || LRKeys == MENU_L_PRESSED)
    {
        PlaySECursorMove(SE_SELECT);
        return SWITCH_POCKET_LEFT;
    }
    if (JOY_NEW(DPAD_RIGHT) || LRKeys == MENU_R_PRESSED)
    {
        PlaySECursorMove(SE_SELECT);
        return SWITCH_POCKET_RIGHT;
    }
    return SWITCH_POCKET_NONE;
}

static void ChangeBagPocketId(u8 *bagPocketId, s8 deltaBagPocketId)
{
    if (Tcg_IsModeEnabled())
    {
        s16 slot = CombinedBagSlotForPocket(*bagPocketId) + deltaBagPocketId;

        while (slot < 0)
            slot += TCG_COMBINED_POCKET_COUNT;
        while (slot >= TCG_COMBINED_POCKET_COUNT)
            slot -= TCG_COMBINED_POCKET_COUNT;
        *bagPocketId = CombinedBagPocketForSlot(slot);
    }
    else
    {
        if (*bagPocketId > POCKET_KEY_ITEMS)
            *bagPocketId = POCKET_ITEMS;

        if (deltaBagPocketId > 0)
        {
            if (*bagPocketId >= POCKET_KEY_ITEMS)
                *bagPocketId = POCKET_ITEMS;
            else
                *bagPocketId += deltaBagPocketId;
        }
        else if (deltaBagPocketId < 0)
        {
            if (*bagPocketId <= POCKET_ITEMS)
                *bagPocketId = POCKET_KEY_ITEMS;
            else
                *bagPocketId += deltaBagPocketId;
        }

        if (*bagPocketId > POCKET_KEY_ITEMS)
            *bagPocketId = POCKET_ITEMS;
    }
}

static void SwitchBagPocketTo(u8 taskId, u8 newPocket, s16 direction, bool16 skipEraseList)
{
    s16 *data = gTasks[taskId].data;

    if (newPocket >= POCKETS_COUNT || newPocket == gBagPosition.pocket)
        return;

    tPocketSwitchState = 0;
    tPocketSwitchTimer = 0;
    tPocketSwitchDir = direction;
    gBagMenu->pocketSwitchTarget = newPocket;
    if (!skipEraseList)
    {
        ClearWindowTilemap(WIN_ITEM_LIST);
        ClearWindowTilemap(WIN_DESCRIPTION);
        DestroyListMenuTask(tListTaskId, &gBagPosition.scrollPosition[gBagPosition.pocket], &gBagPosition.cursorPosition[gBagPosition.pocket]);
        ScheduleBgCopyTilemapToVram(0);
        gSprites[gBagMenu->spriteIds[ITEMMENUSPRITE_ITEM + (gBagMenu->itemIconSlot ^ 1)]].invisible = TRUE;
        BagDestroyPocketScrollArrowPair();
    }
    if (direction == MENU_CURSOR_DELTA_RIGHT)
    {
        PrintPocketNames(gPocketNamesStringsTable[gBagPosition.pocket], gPocketNamesStringsTable[newPocket]);
        CopyPocketNameToWindow(0);
    }
    else
    {
        PrintPocketNames(gPocketNamesStringsTable[newPocket], gPocketNamesStringsTable[gBagPosition.pocket]);
        CopyPocketNameToWindow(8);
    }
    DrawPocketIndicators(newPocket);
    FillBgTilemapBufferRect_Palette0(2, 11, 14, 2, 15, 16);
    ScheduleBgCopyTilemapToVram(2);
    SetBagVisualPocketId(newPocket, TRUE);
    RemoveBagSprite(ITEMMENUSPRITE_BALL);
    AddSwitchPocketRotatingBallSprite(direction);
    SetTaskFuncWithFollowupFunc(taskId, Task_SwitchBagPocket, gTasks[taskId].func);
}

static void SwitchBagPocket(u8 taskId, s16 deltaBagPocketId, bool16 skipEraseList)
{
    u8 newPocket = gBagPosition.pocket;
    ChangeBagPocketId(&newPocket, deltaBagPocketId);
    SwitchBagPocketTo(taskId, newPocket, deltaBagPocketId, skipEraseList);
}

static void Task_SwitchBagPocket(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (!MenuHelpers_IsLinkActive() && !IsWallysBag())
    {
        switch (GetSwitchBagPocketDirection())
        {
        case SWITCH_POCKET_LEFT:
        {
            u8 newPocket;
            gBagPosition.pocket = gBagMenu->pocketSwitchTarget;
            newPocket = gBagPosition.pocket;
            ChangeBagPocketId(&newPocket, MENU_CURSOR_DELTA_LEFT);
            SwitchTaskToFollowupFunc(taskId);
            SwitchBagPocketTo(taskId, newPocket, MENU_CURSOR_DELTA_LEFT, TRUE);
            return;
        }
        case SWITCH_POCKET_RIGHT:
        {
            u8 newPocket;
            gBagPosition.pocket = gBagMenu->pocketSwitchTarget;
            newPocket = gBagPosition.pocket;
            ChangeBagPocketId(&newPocket, MENU_CURSOR_DELTA_RIGHT);
            SwitchTaskToFollowupFunc(taskId);
            SwitchBagPocketTo(taskId, newPocket, MENU_CURSOR_DELTA_RIGHT, TRUE);
            return;
        }
        }
    }
    switch (tPocketSwitchState)
    {
    case 0:
        DrawItemListBgRow(tPocketSwitchTimer);
        if (!(++tPocketSwitchTimer & 1))
        {
            if (tPocketSwitchDir == MENU_CURSOR_DELTA_RIGHT)
                CopyPocketNameToWindow((u8)(tPocketSwitchTimer >> 1));
            else
                CopyPocketNameToWindow((u8)(8 - (tPocketSwitchTimer >> 1)));
        }
        if (tPocketSwitchTimer == 8)
            LoadBagPocketHeaderPalette(gBagMenu->pocketSwitchTarget);
        if (tPocketSwitchTimer == 16)
            tPocketSwitchState++;
        break;
    case 1:
        gBagPosition.pocket = gBagMenu->pocketSwitchTarget;
        LoadBagPocketHeaderPalette(gBagPosition.pocket);
        LoadBagItemListBuffers(gBagPosition.pocket);
        tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, gBagPosition.scrollPosition[gBagPosition.pocket], gBagPosition.cursorPosition[gBagPosition.pocket]);
        PutWindowTilemap(WIN_DESCRIPTION);
        PutWindowTilemap(WIN_POCKET_NAME);
        ScheduleBgCopyTilemapToVram(0);
        CreatePocketScrollArrowPair();
        CreatePocketSwitchArrowPair();
        SwitchTaskToFollowupFunc(taskId);
    }
}

// The background of the item list is a lighter color than the surrounding menu
// When the pocket is switched this lighter background is redrawn row by row
static void DrawItemListBgRow(u8 y)
{
    FillBgTilemapBufferRect_Palette0(2, 17, 14, y + 2, 15, 1);
    ScheduleBgCopyTilemapToVram(2);
}

static void DrawTcgPocketDots(u8 selectedSlot)
{
    u8 row, col;

    FillWindowPixelBuffer(WIN_TCG_POCKET_DOTS, PIXEL_FILL(0));
    for (row = 0; row < 4; row++)
    {
        u8 centerY = 2 + row * 8;
        u8 selectedY = centerY - 2;
        u8 unselectedY = centerY - 1;

        if (row < 2)
        {
            u8 baseSlot = row * 4;

            for (col = 0; col < 4; col++)
            {
                u8 centerX = 8 + col * 8;

                if (selectedSlot < TCG_COMBINED_BINDER_COUNT && selectedSlot == baseSlot + col)
                    FillWindowPixelRect(WIN_TCG_POCKET_DOTS, 0x0E, centerX - 2, selectedY, 4, 4);
                else
                    FillWindowPixelRect(WIN_TCG_POCKET_DOTS, 0x0A, centerX - 1, unselectedY, 2, 2);
            }
        }
        else
        {
            u8 baseBag = (row - 2) * 3;

            for (col = 0; col < 3; col++)
            {
                u8 centerX = 12 + col * 8;

                if (selectedSlot >= TCG_COMBINED_BINDER_COUNT
                 && selectedSlot - TCG_COMBINED_BINDER_COUNT == baseBag + col)
                    FillWindowPixelRect(WIN_TCG_POCKET_DOTS, 0x0E, centerX - 2, selectedY, 4, 4);
                else
                    FillWindowPixelRect(WIN_TCG_POCKET_DOTS, 0x0A, centerX - 1, unselectedY, 2, 2);
            }
        }
    }
    CopyWindowToVram(WIN_TCG_POCKET_DOTS, COPYWIN_GFX);
}

static void DrawPocketIndicators(u8 pocketId)
{
    u8 i;
    u16 tile;

    if (Tcg_IsModeEnabled())
    {
        // The single-line BINDER/BAG button hint takes over the old row-3
        // indicator strip. Dots move above the item preview cell as four
        // rows: 4 binder + 4 binder, then 3 bag + 3 bag. Half-pixel offsets
        // place the 3-dot rows in the gaps between the 4-dot columns and
        // center the whole block on the preview cell.
        FillBgTilemapBufferRect_Palette0(2, 0x0002, 3, 3, 8, 1);
        ScheduleBgCopyTilemapToVram(2);
        DrawTcgPocketDots(CombinedBagSlotForPocket(pocketId));
    }
    else
    {
        // Non-TCG keeps the vanilla six-pocket row at cols 5..10, row 3.
        for (i = 0; i < TCG_COMBINED_BAG_COUNT; i++)
        {
            tile = (POCKET_ITEMS + i == pocketId) ? 0x102B : 0x1017;
            FillBgTilemapBufferRect_Palette0(2, tile, 5 + i, 3, 1, 1);
        }
        ScheduleBgCopyTilemapToVram(2);
    }
}

static bool8 CanSwapItems(void)
{
    // Swaps can only be done from the field or in battle (as opposed to while selling items, for example)
    if (gBagPosition.location == ITEMMENULOCATION_FIELD
     || gBagPosition.location == ITEMMENULOCATION_BATTLE)
    {
        // TMHMs/berries are numbered; no swapping.
        if (gBagPosition.pocket != POCKET_TM_HM
         && gBagPosition.pocket != POCKET_BERRIES)
            return TRUE;
    }
    return FALSE;
}

static void StartItemSwap(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    ListMenuSetTemplateField(tListTaskId, LISTFIELD_CURSORKIND, CURSOR_INVISIBLE);
    tListPosition = gBagPosition.scrollPosition[gBagPosition.pocket] + gBagPosition.cursorPosition[gBagPosition.pocket];
    gBagMenu->toSwapPos = tListPosition;
    if (IsBinderBagPocket(gBagPosition.pocket))
        GetItemNameFromPocket(gStringVar1, GetBagItemId(gBagPosition.pocket, tListPosition));
    else
        CopyItemName(GetBagItemId(gBagPosition.pocket, tListPosition), gStringVar1);
    StringExpandPlaceholders(gStringVar4, gText_MoveVar1Where);
    FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
    BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
    UpdateItemMenuSwapLinePos(tListPosition);
    DestroyPocketSwitchArrowPair();
    BagMenu_PrintCursor(tListTaskId, COLORID_GRAY_CURSOR);
    gTasks[taskId].func = Task_HandleSwappingItemsInput;
}

static void Task_HandleSwappingItemsInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE)
    {
        if (JOY_NEW(SELECT_BUTTON))
        {
            PlaySE(SE_SELECT);
            ListMenuGetScrollAndRow(tListTaskId, &gBagPosition.scrollPosition[gBagPosition.pocket], &gBagPosition.cursorPosition[gBagPosition.pocket]);
            DoItemSwap(taskId);
        }
        else
        {
            s32 input = ListMenu_ProcessInput(tListTaskId);
            ListMenuGetScrollAndRow(tListTaskId, &gBagPosition.scrollPosition[gBagPosition.pocket], &gBagPosition.cursorPosition[gBagPosition.pocket]);
            SetItemMenuSwapLineInvisibility(FALSE);
            UpdateItemMenuSwapLinePos(gBagPosition.cursorPosition[gBagPosition.pocket]);
            switch (input)
            {
            case LIST_NOTHING_CHOSEN:
                break;
            case LIST_CANCEL:
                PlaySE(SE_SELECT);
                if (JOY_NEW(A_BUTTON))
                    DoItemSwap(taskId);
                else
                    CancelItemSwap(taskId);
                break;
            default:
                PlaySE(SE_SELECT);
                DoItemSwap(taskId);
                break;
            }
        }
    }
}

static void DoItemSwap(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];
    u16 realPos = (*scrollPos + *cursorPos);

    if (tListPosition == realPos || tListPosition == realPos - 1)
    {
        // Position is the same as the original, cancel
        CancelItemSwap(taskId);
    }
    else
    {
        MoveItemSlotInPocket(gBagPosition.pocket, tListPosition, realPos);
        gBagMenu->toSwapPos = NOT_SWAPPING;
        DestroyListMenuTask(tListTaskId, scrollPos, cursorPos);
        if (tListPosition < realPos)
            gBagPosition.cursorPosition[gBagPosition.pocket]--;
        LoadBagItemListBuffers(gBagPosition.pocket);
        tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
        SetItemMenuSwapLineInvisibility(TRUE);
        CreatePocketSwitchArrowPair();
        gTasks[taskId].func = Task_BagMenu_HandleInput;
    }
}

static void CancelItemSwap(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];

    gBagMenu->toSwapPos = NOT_SWAPPING;
    DestroyListMenuTask(tListTaskId, scrollPos, cursorPos);
    if (tListPosition < *scrollPos + *cursorPos)
        gBagPosition.cursorPosition[gBagPosition.pocket]--;
    LoadBagItemListBuffers(gBagPosition.pocket);
    tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
    SetItemMenuSwapLineInvisibility(TRUE);
    CreatePocketSwitchArrowPair();
    gTasks[taskId].func = Task_BagMenu_HandleInput;
}

static void OpenContextMenu(u8 taskId)
{
    if (IsBinderBagPocket(gBagPosition.pocket))
    {
        if (gBagPosition.location == ITEMMENULOCATION_BATTLE
         || gBagPosition.location == ITEMMENULOCATION_WALLY)
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_TcgCardsBattle;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_TcgCardsBattle);
        }
        else if (gBagPosition.location == ITEMMENULOCATION_PCBOX)
        {
            memcpy(gBagMenu->contextMenuItemsBuffer, sContextMenuItems_TcgCardsPcBox,
                sizeof(sContextMenuItems_TcgCardsPcBox));
            if (IsTcgPcCardFullySelected(gSpecialVar_ItemId))
                gBagMenu->contextMenuItemsBuffer[0] = ACTION_DESELECT_CARD;
            gBagMenu->contextMenuItemsPtr = gBagMenu->contextMenuItemsBuffer;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_TcgCardsPcBox);
        }
        else
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_TcgCardsPocket;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_TcgCardsPocket);
        }
        goto tcg_context_description;
    }

    switch (gBagPosition.location)
    {
    case ITEMMENULOCATION_BATTLE:
    case ITEMMENULOCATION_WALLY:
        if (Tcg_IsModeEnabled()
         && (gBagPosition.pocket == POCKET_MEDICINE
          || gBagPosition.pocket == POCKET_BERRIES
          || gBagPosition.pocket == POCKET_TM_HM
          || gBagPosition.pocket == POCKET_POKE_BALLS))
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_Cancel;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_Cancel);
        }
        else if (GetItemBattleUsage(gSpecialVar_ItemId))
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_BattleUse;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_BattleUse);
        }
        else
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_Cancel;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_Cancel);
        }
        break;
    case ITEMMENULOCATION_BERRY_BLENDER_CRUSH:
        gBagMenu->contextMenuItemsPtr = sContextMenuItems_BerryBlenderCrush;
        gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_BerryBlenderCrush);
        break;
    case ITEMMENULOCATION_APPRENTICE:
        if (!GetItemImportance(gSpecialVar_ItemId) && gSpecialVar_ItemId != ITEM_ENIGMA_BERRY_E_READER)
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_Apprentice;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_Apprentice);
        }
        else
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_Cancel;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_Cancel);
        }
        break;
    case ITEMMENULOCATION_FAVOR_LADY:
        if (!GetItemImportance(gSpecialVar_ItemId) && gSpecialVar_ItemId != ITEM_ENIGMA_BERRY_E_READER)
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_FavorLady;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_FavorLady);
        }
        else
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_Cancel;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_Cancel);
        }
        break;
    case ITEMMENULOCATION_QUIZ_LADY:
        if (!GetItemImportance(gSpecialVar_ItemId) && gSpecialVar_ItemId != ITEM_ENIGMA_BERRY_E_READER)
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_QuizLady;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_QuizLady);
        }
        else
        {
            gBagMenu->contextMenuItemsPtr = sContextMenuItems_Cancel;
            gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_Cancel);
        }
        break;
    case ITEMMENULOCATION_PARTY:
    case ITEMMENULOCATION_SHOP:
    case ITEMMENULOCATION_BERRY_TREE:
    case ITEMMENULOCATION_ITEMPC:
    case ITEMMENULOCATION_BERRY_TREE_MULCH:
    default:
        if (MenuHelpers_IsLinkActive() == TRUE || InUnionRoom() == TRUE)
        {
            if (gBagPosition.pocket == POCKET_KEY_ITEMS || !IsHoldingItemAllowed(gSpecialVar_ItemId))
            {
                gBagMenu->contextMenuItemsPtr = sContextMenuItems_Cancel;
                gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_Cancel);
            }
            else
            {
                gBagMenu->contextMenuItemsPtr = sContextMenuItems_Give;
                gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_Give);
            }
        }
        else
        {
            if (Tcg_IsModeEnabled())
            {
                switch (gBagPosition.pocket)
                {
                case POCKET_ITEMS:
                    gBagMenu->contextMenuItemsPtr = gBagMenu->contextMenuItemsBuffer;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_ItemsPocket_Tcg);
                    memcpy(&gBagMenu->contextMenuItemsBuffer, &sContextMenuItems_ItemsPocket_Tcg, sizeof(sContextMenuItems_ItemsPocket_Tcg));
                    if (ItemIsMail(gSpecialVar_ItemId) == TRUE)
                        gBagMenu->contextMenuItemsBuffer[0] = ACTION_CHECK;
                    break;
                case POCKET_KEY_ITEMS:
                    gBagMenu->contextMenuItemsPtr = gBagMenu->contextMenuItemsBuffer;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_KeyItemsPocket);
                    memcpy(&gBagMenu->contextMenuItemsBuffer, &sContextMenuItems_KeyItemsPocket, sizeof(sContextMenuItems_KeyItemsPocket));
                    if (gSaveBlock1Ptr->registeredItem == gSpecialVar_ItemId || gSaveBlock3Ptr->registeredItemHold == gSpecialVar_ItemId)
                        gBagMenu->contextMenuItemsBuffer[1] = ACTION_DESELECT;
                    if (gSpecialVar_ItemId == ITEM_MACH_BIKE || gSpecialVar_ItemId == ITEM_ACRO_BIKE || gSpecialVar_ItemId == ITEM_BICYCLE)
                    {
                        if (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_MACH_BIKE | PLAYER_AVATAR_FLAG_ACRO_BIKE))
                            gBagMenu->contextMenuItemsBuffer[0] = ACTION_WALK;
                    }
                    break;
                case POCKET_POKE_BALLS:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_BallsPocket_Tcg;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_BallsPocket_Tcg);
                    break;
                case POCKET_TM_HM:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_TmHmPocket_Tcg;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_TmHmPocket_Tcg);
                    break;
                case POCKET_BERRIES:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_BerriesPocket_Tcg;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_BerriesPocket_Tcg);
                    break;
                case POCKET_MEDICINE:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_MedicinePocket_Tcg;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_MedicinePocket_Tcg);
                    break;
#if I_COMBINE_BAG_POCKETS == FALSE
                case POCKET_BATTLE_ITEMS:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_BattleItemsPocket_Tcg;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_BattleItemsPocket_Tcg);
                    break;
                case POCKET_TREASURES:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_TreasuresPocket_Tcg;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_TreasuresPocket_Tcg);
                    break;
#endif
                }
            }
            else
            {
                switch (gBagPosition.pocket)
                {
                case POCKET_ITEMS:
                    gBagMenu->contextMenuItemsPtr = gBagMenu->contextMenuItemsBuffer;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_ItemsPocket);
                    memcpy(&gBagMenu->contextMenuItemsBuffer, &sContextMenuItems_ItemsPocket, sizeof(sContextMenuItems_ItemsPocket));
                    if (ItemIsMail(gSpecialVar_ItemId) == TRUE)
                        gBagMenu->contextMenuItemsBuffer[0] = ACTION_CHECK;
                    break;
                case POCKET_KEY_ITEMS:
                    gBagMenu->contextMenuItemsPtr = gBagMenu->contextMenuItemsBuffer;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_KeyItemsPocket);
                    memcpy(&gBagMenu->contextMenuItemsBuffer, &sContextMenuItems_KeyItemsPocket, sizeof(sContextMenuItems_KeyItemsPocket));
                    if (gSaveBlock1Ptr->registeredItem == gSpecialVar_ItemId || gSaveBlock3Ptr->registeredItemHold == gSpecialVar_ItemId)
                        gBagMenu->contextMenuItemsBuffer[1] = ACTION_DESELECT;
                    if (gSpecialVar_ItemId == ITEM_MACH_BIKE || gSpecialVar_ItemId == ITEM_ACRO_BIKE || gSpecialVar_ItemId == ITEM_BICYCLE)
                    {
                        if (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_MACH_BIKE | PLAYER_AVATAR_FLAG_ACRO_BIKE))
                            gBagMenu->contextMenuItemsBuffer[0] = ACTION_WALK;
                    }
                    break;
                case POCKET_POKE_BALLS:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_BallsPocket;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_BallsPocket);
                    break;
                case POCKET_TM_HM:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_TmHmPocket;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_TmHmPocket);
                    break;
                case POCKET_BERRIES:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_BerriesPocket;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_BerriesPocket);
                    break;
                case POCKET_MEDICINE:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_MedicinePocket;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_MedicinePocket);
                    break;
#if I_COMBINE_BAG_POCKETS == FALSE
                case POCKET_BATTLE_ITEMS:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_BattleItemsPocket;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_BattleItemsPocket);
                    break;
                case POCKET_TREASURES:
                    gBagMenu->contextMenuItemsPtr = sContextMenuItems_TreasuresPocket;
                    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sContextMenuItems_TreasuresPocket);
                    break;
#endif
                }
            }
        }
    }
    if (gBagPosition.pocket == POCKET_TM_HM)
    {
        ClearWindowTilemap(WIN_DESCRIPTION);
        PrintTMHMMoveData(gSpecialVar_ItemId);
        PutWindowTilemap(WIN_TMHM_INFO_ICONS);
        PutWindowTilemap(WIN_TMHM_INFO);
        ScheduleBgCopyTilemapToVram(0);
    }
    else
    {
        u8 *end;
tcg_context_description:
        if (IsBinderBagPocket(gBagPosition.pocket))
        {
            GetItemNameFromPocket(gStringVar1, gSpecialVar_ItemId);
            end = gStringVar1 + StringLength(gStringVar1);
        }
        else
        {
            end = CopyItemName(gSpecialVar_ItemId, gStringVar1);
        }
        WrapFontIdToFit(gStringVar1, end, FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 10 - 6);
        StringExpandPlaceholders(gStringVar4, gText_Var1IsSelected);
        FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
        BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
    }
    if (gBagMenu->contextMenuNumItems == 1)
        PrintContextMenuItems(BagMenu_AddWindow(ITEMWIN_1x1));
    else if (gBagMenu->contextMenuNumItems == 2)
        PrintContextMenuItems(BagMenu_AddWindow(ITEMWIN_1x2));
    else if (gBagMenu->contextMenuNumItems == 4)
        PrintContextMenuItemGrid(BagMenu_AddWindow(ITEMWIN_2x2), 2, 2);
    else
        PrintContextMenuItemGrid(BagMenu_AddWindow(ITEMWIN_2x3), 2, 3);
}

static void PrintContextMenuItems(u8 windowId)
{
    PrintMenuActionTexts(windowId, FONT_NARROW, 8, 1, 0, 16, gBagMenu->contextMenuNumItems, sItemMenuActions, gBagMenu->contextMenuItemsPtr);
    InitMenuInUpperLeftCornerNormal(windowId, gBagMenu->contextMenuNumItems, 0);
}

static void PrintContextMenuItemGrid(u8 windowId, u8 columns, u8 rows)
{
    PrintMenuActionGrid(windowId, FONT_NARROW, 8, 1, 56, columns, rows, sItemMenuActions, gBagMenu->contextMenuItemsPtr);
    InitMenuActionGrid(windowId, 56, columns, rows, 0);
}

static void Task_ItemContext_Normal(u8 taskId)
{
    OpenContextMenu(taskId);

    // Context menu width is never greater than 2 columns, so if
    // there are more than 2 items then there are multiple rows
    if (gBagMenu->contextMenuNumItems <= 2)
        gTasks[taskId].func = Task_ItemContext_SingleRow;
    else
        gTasks[taskId].func = Task_ItemContext_MultipleRows;
}

static void Task_ItemContext_SingleRow(u8 taskId)
{
    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE)
    {
        s8 selection = Menu_ProcessInputNoWrap();
        switch (selection)
        {
        case MENU_NOTHING_CHOSEN:
            break;
        case MENU_B_PRESSED:
            PlaySE(SE_SELECT);
            sItemMenuActions[ACTION_CANCEL].func.void_u8(taskId);
            break;
        default:
            PlaySE(SE_SELECT);
            sItemMenuActions[gBagMenu->contextMenuItemsPtr[selection]].func.void_u8(taskId);
            break;
        }
    }
}

static void Task_ItemContext_MultipleRows(u8 taskId)
{
    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE)
    {
        s8 cursorPos = Menu_GetCursorPos();
        if (JOY_NEW(DPAD_UP))
        {
            if (cursorPos > 0 && IsValidContextMenuPos(cursorPos - 2))
            {
                PlaySECursorMove(SE_SELECT);
                ChangeMenuGridCursorPosition(MENU_CURSOR_DELTA_NONE, MENU_CURSOR_DELTA_UP);
            }
        }
        else if (JOY_NEW(DPAD_DOWN))
        {
            if (cursorPos < (gBagMenu->contextMenuNumItems - 2) && IsValidContextMenuPos(cursorPos + 2))
            {
                PlaySECursorMove(SE_SELECT);
                ChangeMenuGridCursorPosition(MENU_CURSOR_DELTA_NONE, MENU_CURSOR_DELTA_DOWN);
            }
        }
        else if (JOY_NEW(DPAD_LEFT) || GetLRKeysPressed() == MENU_L_PRESSED)
        {
            if ((cursorPos & 1) && IsValidContextMenuPos(cursorPos - 1))
            {
                PlaySECursorMove(SE_SELECT);
                ChangeMenuGridCursorPosition(MENU_CURSOR_DELTA_LEFT, MENU_CURSOR_DELTA_NONE);
            }
        }
        else if (JOY_NEW(DPAD_RIGHT) || GetLRKeysPressed() == MENU_R_PRESSED)
        {
            if (!(cursorPos & 1) && IsValidContextMenuPos(cursorPos + 1))
            {
                PlaySECursorMove(SE_SELECT);
                ChangeMenuGridCursorPosition(MENU_CURSOR_DELTA_RIGHT, MENU_CURSOR_DELTA_NONE);
            }
        }
        else if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            sItemMenuActions[gBagMenu->contextMenuItemsPtr[cursorPos]].func.void_u8(taskId);
        }
        else if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            sItemMenuActions[ACTION_CANCEL].func.void_u8(taskId);
        }
    }
}

static bool8 IsValidContextMenuPos(s8 cursorPos)
{
    if (cursorPos < 0)
        return FALSE;
    if (cursorPos > gBagMenu->contextMenuNumItems)
        return FALSE;
    if (gBagMenu->contextMenuItemsPtr[cursorPos] == ACTION_DUMMY)
        return FALSE;
    return TRUE;
}

static void RemoveContextWindow(void)
{
    if (gBagMenu->contextMenuNumItems == 1)
        BagMenu_RemoveWindow(ITEMWIN_1x1);
    else if (gBagMenu->contextMenuNumItems == 2)
        BagMenu_RemoveWindow(ITEMWIN_1x2);
    else if (gBagMenu->contextMenuNumItems == 4)
        BagMenu_RemoveWindow(ITEMWIN_2x2);
    else
        BagMenu_RemoveWindow(ITEMWIN_2x3);
}

static void ItemMenu_UseOutOfBattle(u8 taskId)
{
    if (GetItemFieldFunc(gSpecialVar_ItemId))
    {
        RemoveContextWindow();
        if (CalculatePlayerPartyCount() == 0 && GetItemType(gSpecialVar_ItemId) == ITEM_USE_PARTY_MENU)
        {
            PrintThereIsNoPokemon(taskId);
        }
        else
        {
            FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
            ScheduleBgCopyTilemapToVram(0);
            if (gBagPosition.pocket != POCKET_BERRIES)
                GetItemFieldFunc(gSpecialVar_ItemId)(taskId);
            else
                ItemUseOutOfBattle_Berry(taskId);
        }
    }
}

static void ItemMenu_Toss(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    RemoveContextWindow();
    tItemCount = 1;
    if (tQuantity == 1)
    {
        AskTossItems(taskId);
    }
    else
    {
        u8 *end;
        if (IsBinderBagPocket(gBagPosition.pocket))
        {
            GetItemNameFromPocket(gStringVar1, gSpecialVar_ItemId);
            end = gStringVar1 + StringLength(gStringVar1);
        }
        else
        {
            end = CopyItemNameHandlePlural(gSpecialVar_ItemId, gStringVar1, 2);
        }
        WrapFontIdToFit(gStringVar1, end, FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 10 - 6);
        StringExpandPlaceholders(gStringVar4, gText_TossHowManyVar1s);
        FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
        BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
        AddItemQuantityWindow(ITEMWIN_QUANTITY);
        gTasks[taskId].func = Task_ChooseHowManyToToss;
    }
}

static void AskTossItems(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 *end;

    if (IsBinderBagPocket(gBagPosition.pocket))
    {
        GetItemNameFromPocket(gStringVar1, gSpecialVar_ItemId);
        end = gStringVar1 + StringLength(gStringVar1);
    }
    else
    {
        end = CopyItemNameHandlePlural(gSpecialVar_ItemId, gStringVar1, tItemCount);
    }
    WrapFontIdToFit(gStringVar1, end, FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 10 - 6);
    ConvertIntToDecimalStringN(gStringVar2, tItemCount, STR_CONV_MODE_LEFT_ALIGN, MAX_ITEM_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_ConfirmTossItems);
    FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
    BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
    BagMenu_YesNo(taskId, ITEMWIN_YESNO_LOW, &sYesNoTossFunctions);
}

static void CancelToss(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    PrintItemDescription(tListPosition);
    BagMenu_PrintCursor(tListTaskId, COLORID_NORMAL);
    ReturnToItemList(taskId);
}

static void Task_ChooseHowManyToToss(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (AdjustQuantityAccordingToDPadInput(&tItemCount, tQuantity) == TRUE)
    {
        PrintItemQuantity(gBagMenu->windowIds[ITEMWIN_QUANTITY], tItemCount);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        BagMenu_RemoveWindow(ITEMWIN_QUANTITY);
        AskTossItems(taskId);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BagMenu_RemoveWindow(ITEMWIN_QUANTITY);
        CancelToss(taskId);
    }
}

static void ConfirmToss(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 *end;

    if (IsBinderBagPocket(gBagPosition.pocket))
    {
        GetItemNameFromPocket(gStringVar1, gSpecialVar_ItemId);
        end = gStringVar1 + StringLength(gStringVar1);
    }
    else
    {
        end = CopyItemNameHandlePlural(gSpecialVar_ItemId, gStringVar1, tItemCount);
    }
    WrapFontIdToFit(gStringVar1, end, FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 10 - 6);
    ConvertIntToDecimalStringN(gStringVar2, tItemCount, STR_CONV_MODE_LEFT_ALIGN, MAX_ITEM_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_ThrewAwayVar2Var1s);
    FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
    BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || FlagGet(FLAG_STORING_ITEMS_IN_PYRAMID_BAG) == TRUE)
        gTasks[taskId].func = Task_RemoveItemFromBag;
    else
        gTasks[taskId].func = Task_TossItemFromBag;
}

static void Task_TossItemFromBag(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        RemoveBagItemFromSlot(&gBagPockets[gBagPosition.pocket], *scrollPos + *cursorPos, tItemCount);
        DestroyListMenuTask(tListTaskId, scrollPos, cursorPos);
        UpdatePocketItemList(gBagPosition.pocket);
        UpdatePocketListPosition(gBagPosition.pocket);
        LoadBagItemListBuffers(gBagPosition.pocket);
        tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
        ScheduleBgCopyTilemapToVram(0);
        ReturnToItemList(taskId);
    }
}

// Remove selected item(s) from the bag and update list
// For when items are deposited
static void Task_RemoveItemFromBag(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        RemoveBagItem(gSpecialVar_ItemId, tItemCount);
        DestroyListMenuTask(tListTaskId, scrollPos, cursorPos);
        UpdatePocketItemList(gBagPosition.pocket);
        UpdatePocketListPosition(gBagPosition.pocket);
        LoadBagItemListBuffers(gBagPosition.pocket);
        tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
        ScheduleBgCopyTilemapToVram(0);
        ReturnToItemList(taskId);
    }
}

static void ItemMenu_Register(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];
    u16 *registerSlot;

    registerSlot = tIsRegisterHold ? &gSaveBlock3Ptr->registeredItemHold : &gSaveBlock1Ptr->registeredItem;
    if (*registerSlot == gSpecialVar_ItemId)
        *registerSlot = ITEM_NONE;
    else
        *registerSlot = gSpecialVar_ItemId;
    tIsRegisterHold = FALSE;
    DestroyListMenuTask(tListTaskId, scrollPos, cursorPos);
    LoadBagItemListBuffers(gBagPosition.pocket);
    tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
    ScheduleBgCopyTilemapToVram(0);
    ItemMenu_Cancel(taskId);
}

static void ItemMenu_RegisterHold(u8 taskId)
{
    gTasks[taskId].tIsRegisterHold = TRUE;
    gTasks[taskId].func = ItemMenu_Register;
}

static void AddRegisterSubMenu(void)
{
    gBagMenu->contextMenuItemsPtr = sRegisterOptions;
    memcpy(&gBagMenu->contextMenuItemsBuffer, &sRegisterOptions, sizeof(sRegisterOptions));
    gBagMenu->contextMenuNumItems = ARRAY_COUNT(sRegisterOptions);
    StringExpandPlaceholders(gStringVar4, sText_RegisterHow);
    FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
    BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
    PrintContextMenuItems(BagMenu_AddWindow(ITEMWIN_1x2));
}

static void Task_LoadRegisterOptions(u8 taskId)
{
    if (gSaveBlock1Ptr->registeredItem == gSpecialVar_ItemId)
    {
        gTasks[taskId].func = ItemMenu_Register;
    }
    else if (gSaveBlock3Ptr->registeredItemHold == gSpecialVar_ItemId)
    {
        gTasks[taskId].func = ItemMenu_RegisterHold;
    }
    else
    {
        BagDestroyPocketScrollArrowPair();
        RemoveContextWindow();
        AddRegisterSubMenu();
        gTasks[taskId].func = Task_ItemContext_SingleRow;
    }
}

static void ItemMenu_CheckWhichRegister(u8 taskId)
{
    gTasks[taskId].func = Task_LoadRegisterOptions;
}

static void ItemMenu_Give(u8 taskId)
{
    RemoveContextWindow();
    if (!IsWritingMailAllowed(gSpecialVar_ItemId))
    {
        DisplayItemMessage(taskId, FONT_NORMAL, gText_CantWriteMail, HandleErrorMessage);
    }
    else if (!GetItemImportance(gSpecialVar_ItemId))
    {
        if (CalculatePlayerPartyCount() == 0)
        {
            PrintThereIsNoPokemon(taskId);
        }
        else
        {
            gBagMenu->newScreenCallback = CB2_ChooseMonToGiveItem;
            Task_FadeAndCloseBagMenu(taskId);
        }
    }
    else
    {
        PrintItemCantBeHeld(taskId);
    }
}

static void PrintThereIsNoPokemon(u8 taskId)
{
    if (Tcg_IsModeEnabled())
        DisplayDadsAdviceCannotUseItemMessage(taskId, FALSE);
    else
        DisplayItemMessage(taskId, FONT_NORMAL, gText_NoPokemon, HandleErrorMessage);
}

static void PrintItemCantBeHeld(u8 taskId)
{
    CopyItemName(gSpecialVar_ItemId, gStringVar1);
    StringExpandPlaceholders(gStringVar4, gText_Var1CantBeHeld);
    DisplayItemMessage(taskId, FONT_NORMAL, gStringVar4, HandleErrorMessage);
}

static void HandleErrorMessage(u8 taskId)
{
    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        CloseItemMessage(taskId);
    }
}

static void ItemMenu_CheckTag(u8 taskId)
{
    gBagMenu->newScreenCallback = DoBerryTagScreen;
    Task_FadeAndCloseBagMenu(taskId);
}

static void ItemMenu_Cancel(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    RemoveContextWindow();
    PrintItemDescription(tListPosition);
    ScheduleBgCopyTilemapToVram(0);
    ScheduleBgCopyTilemapToVram(1);
    BagMenu_PrintCursor(tListTaskId, COLORID_NORMAL);
    ReturnToItemList(taskId);
}

static const u8 sText_NoItemsInBattle[] = _("Battle items are not allowed\nunder current rules!");

static void ItemMenu_UseInBattle(u8 taskId)
{
    if (gSaveBlock3Ptr->challengeSettings.tx_Challenges_NoItemPlayer
        && GetItemPocket(gSpecialVar_ItemId) != POCKET_POKE_BALLS)
    {
        DisplayItemMessage(taskId, FONT_NORMAL, sText_NoItemsInBattle, HandleErrorMessage);
        return;
    }

    // Safety check
    enum ItemType type = GetItemType(gSpecialVar_ItemId);
    if (!GetItemBattleUsage(gSpecialVar_ItemId))
        return;

    RemoveContextWindow();
    if (type == ITEM_USE_BAG_MENU || (type == ITEM_USE_BATTLER && !IsDoubleBattle())
        || GetItemPocket(gSpecialVar_ItemId) == POCKET_POKE_BALLS)
        ItemUseInBattle_BagMenu(taskId);
    else if (type == ITEM_USE_PARTY_MENU || (type == ITEM_USE_BATTLER && IsDoubleBattle()))
        ItemUseInBattle_PartyMenu(taskId);
    else if (type == ITEM_USE_PARTY_MENU_MOVES)
        ItemUseInBattle_PartyMenuChooseMove(taskId);
}

void CB2_ReturnToBagMenuPocket(void)
{
    GoToBagMenu(ITEMMENULOCATION_LAST, POCKETS_COUNT, NULL);
}

static void Task_ItemContext_GiveToParty(u8 taskId)
{
    if (!IsWritingMailAllowed(gSpecialVar_ItemId))
    {
        DisplayItemMessage(taskId, FONT_NORMAL, gText_CantWriteMail, HandleErrorMessage);
    }
    else if (!IsHoldingItemAllowed(gSpecialVar_ItemId))
    {
        CopyItemName(gSpecialVar_ItemId, gStringVar1);
        StringExpandPlaceholders(gStringVar4, sText_Var1CantBeHeldHere);
        DisplayItemMessage(taskId, FONT_NORMAL, gStringVar4, HandleErrorMessage);
    }
    else if (gBagPosition.pocket != POCKET_KEY_ITEMS && !GetItemImportance(gSpecialVar_ItemId))
    {
        Task_FadeAndCloseBagMenu(taskId);
    }
    else
    {
        PrintItemCantBeHeld(taskId);
    }
}

// Selected item to give to a Pokémon in PC storage
static EWRAM_DATA struct Pokemon sBagSummaryMon = {0};

static void CB2_ShowBagCardSummary(void)
{
    ShowPokemonSummaryScreen(SUMMARY_MODE_LOCK_MOVES, &sBagSummaryMon, 0, 0, CB2_ReturnToBagMenuPocket);
}

static void ItemMenu_Summary(u8 taskId)
{
    RemoveContextWindow();
    CreateTempMonFromCardId(&sBagSummaryMon, gSpecialVar_ItemId);
    gBagMenu->newScreenCallback = CB2_ShowBagCardSummary;
    Task_FadeAndCloseBagMenu(taskId);
}

static void ItemMenu_SelectCard(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 failure = TCG_ADD_CARD_INVALID;
    u8 selected;
    u8 maxAdd;
    u8 maxTotal;
    u8 *end;

    RemoveContextWindow();
    if (!IsTcgPcBinderCardList())
    {
        Task_FadeAndCloseBagMenu(taskId);
        return;
    }

    selected = Tcg_CountCardInCustomDeckBox(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId);
    if (IsTcgPcCardFullySelected(gSpecialVar_ItemId))
    {
        Tcg_SetCardCountInCustomDeckBox(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId, 0);
        RestoreTcgPcBinderList(taskId, TRUE);
        return;
    }

    maxAdd = Tcg_GetCustomDeckAddCapacity(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId, &failure);
    maxTotal = selected + maxAdd;
    if (maxTotal == 0)
    {
        PrintItemDescription(tListPosition);
        BagMenu_PrintCursor(tListTaskId, COLORID_NORMAL);
        DisplayItemMessage(taskId, FONT_NORMAL, GetTcgAddCardFailureText(failure), HandleErrorMessage);
        return;
    }

    if (selected == 0 && maxTotal == 1)
    {
        Tcg_SetCardCountInCustomDeckBox(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId, 1);
        RestoreTcgPcBinderList(taskId, TRUE);
        return;
    }

    tItemCount = (selected > 0) ? selected : 1;
    tQuantity = maxTotal;
    GetItemNameFromPocket(gStringVar1, gSpecialVar_ItemId);
    end = gStringVar1 + StringLength(gStringVar1);
    WrapFontIdToFit(gStringVar1, end, FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 10 - 6);
    StringExpandPlaceholders(gStringVar4, sText_AddCardHowManyVar1);
    FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
    BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
    AddItemQuantityWindow(ITEMWIN_QUANTITY);
    gTasks[taskId].func = Task_ChooseHowManyToAddCard;
}

static void RestoreTcgPcBinderList(u8 taskId, bool8 redrawList)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];

    if (redrawList)
    {
        DestroyListMenuTask(tListTaskId, scrollPos, cursorPos);
        LoadBagItemListBuffers(gBagPosition.pocket);
        tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
    }
    PrintItemDescription(tListPosition);
    BagMenu_PrintCursor(tListTaskId, COLORID_NORMAL);
    ScheduleBgCopyTilemapToVram(0);
    ReturnToItemList(taskId);
}

static bool8 AdjustTcgCardQuantity(s16 *quantity, s16 max)
{
    s16 before = *quantity;

    switch (JOY_REPEAT(DPAD_ANY))
    {
    case DPAD_UP:
        (*quantity)++;
        if (*quantity > max)
            *quantity = 0;
        break;
    case DPAD_DOWN:
        (*quantity)--;
        if (*quantity < 0)
            *quantity = max;
        break;
    case DPAD_RIGHT:
        *quantity = max;
        break;
    case DPAD_LEFT:
        *quantity -= 10;
        if (*quantity < 0)
            *quantity = 0;
        break;
    default:
        return FALSE;
    }

    if (*quantity == before)
        return FALSE;
    PlaySE(SE_SELECT);
    return TRUE;
}

static void Task_ChooseHowManyToAddCard(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (AdjustTcgCardQuantity(&tItemCount, tQuantity) == TRUE)
    {
        PrintItemQuantity(gBagMenu->windowIds[ITEMWIN_QUANTITY], tItemCount);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        BagMenu_RemoveWindow(ITEMWIN_QUANTITY);
        Tcg_SetCardCountInCustomDeckBox(gTcgBattleState.pcCustomBox, gSpecialVar_ItemId, tItemCount);
        RestoreTcgPcBinderList(taskId, TRUE);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BagMenu_RemoveWindow(ITEMWIN_QUANTITY);
        RestoreTcgPcBinderList(taskId, FALSE);
    }
}

static void Task_ItemContext_GiveToPC(u8 taskId)
{
    if (IsBinderBagPocket(gBagPosition.pocket))
    {
        Task_ItemContext_Normal(taskId);
        return;
    }

    if (ItemIsMail(gSpecialVar_ItemId) == TRUE)
        DisplayItemMessage(taskId, FONT_NORMAL, gText_CantWriteMail, HandleErrorMessage);
    else if (gBagPosition.pocket != POCKET_KEY_ITEMS && !GetItemImportance(gSpecialVar_ItemId))
        gTasks[taskId].func = Task_FadeAndCloseBagMenu;
    else
        PrintItemCantBeHeld(taskId);
}

#define tUsingRegisteredKeyItem data[3] // See usage in item_use.c

bool8 UseRegisteredKeyItemOnField(bool8 isRegisterHold)
{
    u8 taskId;
    u16 item = isRegisterHold ? gSaveBlock3Ptr->registeredItemHold : gSaveBlock1Ptr->registeredItem;

    if (InUnionRoom() == TRUE || CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || InBattlePike() || InMultiPartnerRoom() == TRUE)
        return FALSE;
    HideMapNamePopUpWindow();
    ChangeBgY_ScreenOff(0, 0, BG_COORD_SET);
    if (item != ITEM_NONE)
    {
        if (CheckBagHasItem(item, 1) == TRUE)
        {
            LockPlayerFieldControls();
            FreezeObjectEvents();
            PlayerFreeze();
            StopPlayerAvatar();
            gSpecialVar_ItemId = item;
            taskId = CreateTask(GetItemFieldFunc(item), 8);
            gTasks[taskId].tUsingRegisteredKeyItem = TRUE;
            return TRUE;
        }
        else
        {
            if (isRegisterHold)
                gSaveBlock3Ptr->registeredItemHold = ITEM_NONE;
            else
                gSaveBlock1Ptr->registeredItem = ITEM_NONE;
        }
    }
    if (isRegisterHold)
        ScriptContext_SetupScript(EventScript_SelectWithoutRegisteredHoldItem);
    else
        ScriptContext_SetupScript(EventScript_SelectWithoutRegisteredItem);
    return TRUE;
}

#undef tUsingRegisteredKeyItem

static void Task_ItemContext_Sell(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (GetItemPrice(gSpecialVar_ItemId) == 0 || GetItemImportance(gSpecialVar_ItemId))
    {
        CopyItemName(gSpecialVar_ItemId, gStringVar2);
        StringExpandPlaceholders(gStringVar4, gText_CantBuyKeyItem);
        DisplayItemMessage(taskId, FONT_NORMAL, gStringVar4, CloseItemMessage);
    }
    else
    {
        tItemCount = 1;
        if (tQuantity == 1)
        {
            DisplayCurrentMoneyWindow();
            DisplaySellItemPriceAndConfirm(taskId);
        }
        else
        {
            u32 maxQuantity = MAX_MONEY / GetItemSellPrice(gSpecialVar_ItemId);

            if (tQuantity > maxQuantity)
                tQuantity = maxQuantity;

            CopyItemName(gSpecialVar_ItemId, gStringVar2);
            StringExpandPlaceholders(gStringVar4, gText_HowManyToSell);
            DisplayItemMessage(taskId, FONT_NORMAL, gStringVar4, InitSellHowManyInput);
        }
    }
}

static void DisplaySellItemPriceAndConfirm(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    ConvertIntToDecimalStringN(gStringVar1, GetItemSellPrice(gSpecialVar_ItemId) * tItemCount, STR_CONV_MODE_LEFT_ALIGN, MAX_MONEY_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_ICanPayVar1);
    DisplayItemMessage(taskId, FONT_NORMAL, gStringVar4, AskSellItems);
}

static void AskSellItems(u8 taskId)
{
    BagMenu_YesNo(taskId, ITEMWIN_YESNO_HIGH, &sYesNoSellItemFunctions);
}

static void CancelSell(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    RemoveMoneyWindow();
    RemoveItemMessageWindow(ITEMWIN_MESSAGE);
    BagMenu_PrintCursor(tListTaskId, COLORID_NORMAL);
    ReturnToItemList(taskId);
}

static void InitSellHowManyInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 windowId = BagMenu_AddWindow(ITEMWIN_QUANTITY_WIDE);

    PrintItemSoldAmount(windowId, 1, GetItemSellPrice(gSpecialVar_ItemId) * tItemCount);
    DisplayCurrentMoneyWindow();
    gTasks[taskId].func = Task_ChooseHowManyToSell;
}

static void Task_ChooseHowManyToSell(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (AdjustQuantityAccordingToDPadInput(&tItemCount, tQuantity) == TRUE)
    {
        PrintItemSoldAmount(gBagMenu->windowIds[ITEMWIN_QUANTITY_WIDE], tItemCount, GetItemSellPrice(gSpecialVar_ItemId) * tItemCount);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        BagMenu_RemoveWindow(ITEMWIN_QUANTITY_WIDE);
        DisplaySellItemPriceAndConfirm(taskId);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BagMenu_PrintCursor(tListTaskId, COLORID_NORMAL);
        RemoveMoneyWindow();
        BagMenu_RemoveWindow(ITEMWIN_QUANTITY_WIDE);
        RemoveItemMessageWindow(ITEMWIN_MESSAGE);
        ReturnToItemList(taskId);
    }
}

static void ConfirmSell(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    CopyItemName(gSpecialVar_ItemId, gStringVar2);
    ConvertIntToDecimalStringN(gStringVar1, GetItemSellPrice(gSpecialVar_ItemId) * tItemCount, STR_CONV_MODE_LEFT_ALIGN, MAX_MONEY_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_TurnedOverVar1ForVar2);
    DisplayItemMessage(taskId, FONT_NORMAL, gStringVar4, SellItem);
}

static void SellItem(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];

    PlaySE(SE_SHOP);
    RemoveBagItem(gSpecialVar_ItemId, tItemCount);
    AddMoney(&gSaveBlock1Ptr->money, GetItemSellPrice(gSpecialVar_ItemId) * tItemCount);
    DestroyListMenuTask(tListTaskId, scrollPos, cursorPos);
    UpdatePocketItemList(gBagPosition.pocket);
    UpdatePocketListPosition(gBagPosition.pocket);
    LoadBagItemListBuffers(gBagPosition.pocket);
    tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
    BagMenu_PrintCursor(tListTaskId, COLORID_GRAY_CURSOR);
    PrintMoneyAmountInMoneyBox(gBagMenu->windowIds[ITEMWIN_MONEY], GetMoney(&gSaveBlock1Ptr->money), 0);
    gTasks[taskId].func = WaitAfterItemSell;
}

static void WaitAfterItemSell(u8 taskId)
{
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        RemoveMoneyWindow();
        CloseItemMessage(taskId);
    }
}

static void Task_ItemContext_Deposit(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    tItemCount = 1;
    if (tQuantity == 1)
    {
        TryDepositItem(taskId);
    }
    else
    {
        u8 *end = CopyItemNameHandlePlural(gSpecialVar_ItemId, gStringVar1, 2);
        WrapFontIdToFit(gStringVar1, end, FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 10 - 6);
        StringExpandPlaceholders(gStringVar4, sText_DepositHowManyVar1);
        FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
        BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
        AddItemQuantityWindow(ITEMWIN_QUANTITY);
        gTasks[taskId].func = Task_ChooseHowManyToDeposit;
    }
}

static void Task_ChooseHowManyToDeposit(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (AdjustQuantityAccordingToDPadInput(&tItemCount, tQuantity) == TRUE)
    {
        PrintItemQuantity(gBagMenu->windowIds[ITEMWIN_QUANTITY], tItemCount);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        BagMenu_RemoveWindow(ITEMWIN_QUANTITY);
        TryDepositItem(taskId);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        PrintItemDescription(tListPosition);
        BagMenu_PrintCursor(tListTaskId, COLORID_NORMAL);
        BagMenu_RemoveWindow(ITEMWIN_QUANTITY);
        ReturnToItemList(taskId);
    }
}

static void TryDepositItem(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(0));
    if (GetItemImportance(gSpecialVar_ItemId))
    {
        // Can't deposit important items
        BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, sText_CantStoreImportantItems, 3, 1, 0, 0, 0, COLORID_NORMAL);
        gTasks[taskId].func = WaitDepositErrorMessage;
    }
    else if (AddPCItem(gSpecialVar_ItemId, tItemCount) == TRUE)
    {
        // Successfully deposited
        u8 *end = CopyItemNameHandlePlural(gSpecialVar_ItemId, gStringVar1, tItemCount);
        WrapFontIdToFit(gStringVar1, end, FONT_NORMAL, WindowWidthPx(WIN_DESCRIPTION) - 10 - 6);
        ConvertIntToDecimalStringN(gStringVar2, tItemCount, STR_CONV_MODE_LEFT_ALIGN, MAX_ITEM_DIGITS);
        StringExpandPlaceholders(gStringVar4, sText_DepositedVar2Var1s);
        BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, gStringVar4, 3, 1, 0, 0, 0, COLORID_NORMAL);
        gTasks[taskId].func = Task_RemoveItemFromBag;
    }
    else
    {
        // No room to deposit
        BagMenu_Print(WIN_DESCRIPTION, FONT_NORMAL, sText_NoRoomForItems, 3, 1, 0, 0, 0, COLORID_NORMAL);
        gTasks[taskId].func = WaitDepositErrorMessage;
    }
}

static void WaitDepositErrorMessage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        PrintItemDescription(tListPosition);
        BagMenu_PrintCursor(tListTaskId, COLORID_NORMAL);
        ReturnToItemList(taskId);
    }
}

static bool8 IsWallysBag(void)
{
    if (gBagPosition.location == ITEMMENULOCATION_WALLY)
        return TRUE;
    return FALSE;
}

static void PrepareBagForWallyTutorial(void)
{
    u32 i;

    sTempWallyBag = AllocZeroed(sizeof(*sTempWallyBag));
    memcpy(sTempWallyBag->bagPocket_Medicine, gSaveBlock1Ptr->bag.medicine, sizeof(gSaveBlock1Ptr->bag.medicine));
    memcpy(sTempWallyBag->bagPocket_PokeBalls, gSaveBlock1Ptr->bag.pokeBalls, sizeof(gSaveBlock1Ptr->bag.pokeBalls));
    if (Tcg_IsModeEnabled() && TcgSave_Get() != NULL)
        memcpy(sTempWallyBag->bagPocket_TcgCounts, TcgSave_Get()->cardCounts, sizeof(sTempWallyBag->bagPocket_TcgCounts));
    sTempWallyBag->pocket = gBagPosition.pocket;
    for (i = 0; i < POCKETS_COUNT; i++)
    {
        sTempWallyBag->cursorPosition[i] = gBagPosition.cursorPosition[i];
        sTempWallyBag->scrollPosition[i] = gBagPosition.scrollPosition[i];
    }
    memset(gSaveBlock1Ptr->bag.medicine, 0, sizeof(gSaveBlock1Ptr->bag.medicine));
    memset(gSaveBlock1Ptr->bag.pokeBalls, 0, sizeof(gSaveBlock1Ptr->bag.pokeBalls));
    ResetBagScrollPositions();
}

static void RestoreBagAfterWallyTutorial(void)
{
    u32 i;

    memcpy(gSaveBlock1Ptr->bag.medicine, sTempWallyBag->bagPocket_Medicine, sizeof(sTempWallyBag->bagPocket_Medicine));
    memcpy(gSaveBlock1Ptr->bag.pokeBalls, sTempWallyBag->bagPocket_PokeBalls, sizeof(sTempWallyBag->bagPocket_PokeBalls));
    if (Tcg_IsModeEnabled() && TcgSave_Get() != NULL)
        memcpy(TcgSave_Get()->cardCounts, sTempWallyBag->bagPocket_TcgCounts, sizeof(sTempWallyBag->bagPocket_TcgCounts));
    gBagPosition.pocket = sTempWallyBag->pocket;
    for (i = 0; i < POCKETS_COUNT; i++)
    {
        gBagPosition.cursorPosition[i] = sTempWallyBag->cursorPosition[i];
        gBagPosition.scrollPosition[i] = sTempWallyBag->scrollPosition[i];
    }
    Free(sTempWallyBag);
}

void DoWallyTutorialBagMenu(void)
{
    PrepareBagForWallyTutorial();
    AddBagItem(ITEM_POTION, 1);
    AddBagItem(ITEM_POKE_BALL, 1);
    GoToBagMenu(ITEMMENULOCATION_WALLY,
        Tcg_IsModeEnabled() ? POCKET_BINDER_TRAINER : POCKET_MEDICINE,
        CB2_SetUpReshowBattleScreenAfterMenu2);
}

void InitOldManBag(void)
{
    PrepareBagForWallyTutorial();
    AddBagItem(ITEM_POTION, 1);
    AddBagItem(ITEM_POKE_BALL, 1);
    GoToBagMenu(ITEMMENULOCATION_WALLY,
        Tcg_IsModeEnabled() ? POCKET_BINDER_TRAINER : POCKET_MEDICINE,
        CB2_SetUpReshowBattleScreenAfterMenu2);
}

#define tTimer data[8]
#define WALLY_BAG_DELAY 102 // The number of frames between each action Wally takes in the bag

static void Task_WallyTutorialBagMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (!gPaletteFade.active)
    {
        switch (tTimer)
        {
        case WALLY_BAG_DELAY * 1:
            PlaySE(SE_SELECT);
            if (Tcg_IsModeEnabled())
                SwitchBagPocketTo(taskId, POCKET_POKE_BALLS, MENU_CURSOR_DELTA_RIGHT, FALSE);
            else
                SwitchBagPocket(taskId, MENU_CURSOR_DELTA_RIGHT, FALSE);
            tTimer++;
            break;
        case WALLY_BAG_DELAY * 2:
            PlaySE(SE_SELECT);
            BagMenu_PrintCursor(tListTaskId, COLORID_GRAY_CURSOR);
            gSpecialVar_ItemId = ITEM_POKE_BALL;
            OpenContextMenu(taskId);
            tTimer++;
            break;
        case WALLY_BAG_DELAY * 3:
            PlaySE(SE_SELECT);
            RemoveContextWindow();
            DestroyListMenuTask(tListTaskId, 0, 0);
            RestoreBagAfterWallyTutorial();
            Task_FadeAndCloseBagMenu(taskId);
            break;
        default:
            tTimer++;
            break;
        }
    }
}

#undef tTimer

// This action is used to show the Apprentice an item when
// they ask what item they should make their Pokémon hold
static void ItemMenu_Show(u8 taskId)
{
    gSpecialVar_0x8005 = gSpecialVar_ItemId;
    gSpecialVar_Result = TRUE;
    RemoveContextWindow();
    Task_FadeAndCloseBagMenu(taskId);
}

static void CB2_ApprenticeExitBagMenu(void)
{
    gFieldCallback = Apprentice_ScriptContext_Enable;
    SetMainCallback2(CB2_ReturnToField);
}

static void ItemMenu_GiveFavorLady(u8 taskId)
{
    RemoveBagItem(gSpecialVar_ItemId, 1);
    gSpecialVar_Result = TRUE;
    RemoveContextWindow();
    Task_FadeAndCloseBagMenu(taskId);
}

static void CB2_FavorLadyExitBagMenu(void)
{
    gFieldCallback = FieldCallback_FavorLadyEnableScriptContexts;
    SetMainCallback2(CB2_ReturnToField);
}

// This action is used to confirm which item to use as
// a prize for a custom quiz with the Lilycove Quiz Lady
static void ItemMenu_ConfirmQuizLady(u8 taskId)
{
    gSpecialVar_Result = TRUE;
    RemoveContextWindow();
    Task_FadeAndCloseBagMenu(taskId);
}

static void CB2_QuizLadyExitBagMenu(void)
{
    gFieldCallback = FieldCallback_QuizLadyEnableScriptContexts;
    SetMainCallback2(CB2_ReturnToField);
}

static bool8 IsBinderPocketName(const u8 *name)
{
    u32 i;

    if (name == NULL)
        return FALSE;
    for (i = POCKET_BINDER_GRASS; i <= POCKET_BINDER_TRAINER; i++)
    {
        if (name == gPocketNamesStringsTable[i])
            return TRUE;
    }
    return FALSE;
}

static void PrintPocketNames(const u8 *pocketName1, const u8 *pocketName2)
{
    struct WindowTemplate window = {0};
    u16 windowId;
    u32 fontId1, fontId2;
    u8 colorId1, colorId2;
    int offset;

    window.width = 16;
    window.height = 2;
    windowId = AddWindow(&window);
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    // Binder pockets draw their names directly on the tinted header ribbon
    // with the same compact height as the battle healthbox names.
    fontId1 = IsBinderPocketName(pocketName1) ? FONT_SMALL : FONT_NORMAL;
    colorId1 = IsBinderPocketName(pocketName1)
        ? ((pocketName1 == gPocketNamesStringsTable[POCKET_BINDER_COLORLESS])
            ? COLORID_TCG_BINDER_DARK_NAME : COLORID_TCG_BINDER_NAME)
        : COLORID_POCKET_NAME;
    offset = GetStringCenterAlignXOffset(fontId1, pocketName1, 0x40);
    BagMenu_Print(windowId, fontId1, pocketName1, offset, 1, 0, 0, TEXT_SKIP_DRAW, colorId1);
    if (pocketName2 != NULL)
    {
        fontId2 = IsBinderPocketName(pocketName2) ? FONT_SMALL : FONT_NORMAL;
        colorId2 = IsBinderPocketName(pocketName2)
            ? ((pocketName2 == gPocketNamesStringsTable[POCKET_BINDER_COLORLESS])
                ? COLORID_TCG_BINDER_DARK_NAME : COLORID_TCG_BINDER_NAME)
            : COLORID_POCKET_NAME;
        offset = GetStringCenterAlignXOffset(fontId2, pocketName2, 0x40);
        BagMenu_Print(windowId, fontId2, pocketName2, offset + 0x40, 1, 0, 0, TEXT_SKIP_DRAW, colorId2);
    }
    CpuCopy32((u8 *)GetWindowAttribute(windowId, WINDOW_TILE_DATA), gBagMenu->pocketNameBuffer, sizeof(gBagMenu->pocketNameBuffer));
    RemoveWindow(windowId);
}

static void CopyPocketNameToWindow(u32 a)
{
    u8 (*tileDataBuffer)[32][32];
    u8 *windowTileData;
    int b;
    if (a > 8)
        a = 8;
    tileDataBuffer = &gBagMenu->pocketNameBuffer;
    windowTileData = (u8 *)GetWindowAttribute(2, WINDOW_TILE_DATA);
    CpuCopy32(&tileDataBuffer[0][a], windowTileData, 0x100); // Top half of pocket name
    b = a + 16;
    CpuCopy32(&tileDataBuffer[0][b], windowTileData + 0x100, 0x100); // Bottom half of pocket name
    CopyWindowToVram(WIN_POCKET_NAME, COPYWIN_GFX);
}

static u16 GetBagPocketHeaderColor(u8 pocketId)
{
    static const u16 sColors[TCG_COMBINED_BINDER_COUNT] =
    {
        RGB(15, 25, 10), // Grass (energy icon)
        RGB(30, 10,  6), // Fire (energy icon)
        RGB( 5, 19, 31), // Water (energy icon)
        RGB(29, 26,  6), // Lightning (energy icon)
        RGB(25,  7, 13), // Fighting (energy icon)
        RGB(19, 11, 28), // Psychic (energy icon)
        RGB(31, 31, 31), // Colorless (energy icon: white)
        RGB(13, 20, 18), // Trainer (badge teal; no energy equivalent)
    };

    if (pocketId < POCKET_BINDER_GRASS || pocketId > POCKET_BINDER_TRAINER)
        return 0;
    return sColors[pocketId - POCKET_BINDER_GRASS];
}

// BG palette bank 3 backs both the ribbon tiles (bank0 indices 6/7/10/12)
// and the pocket-name window (bank1 name colors plus white/gray binder text).
static void LoadBagPocketHeaderPalette(u8 pocketId)
{
    const u16 *screenPal = (!IsWallysBag() && gSaveBlock2Ptr->playerGender != MALE)
        ? gBagScreenFemale_Pal : gBagScreenMale_Pal;
    u16 palette[16];
    u8 i;

    for (i = 0; i < 16; i++)
        palette[i] = screenPal[16 + i];
    if (Tcg_IsModeEnabled())
    {
        palette[3] = RGB(16, 15, 14); // binder text shadow gray
        palette[TCG_BINDER_COLORLESS_SHADOW_IDX] = RGB(22, 22, 22); // lighter Colorless shadow
        palette[6] = screenPal[6];
        palette[7] = screenPal[7];
        palette[10] = screenPal[10];
        if (IsBinderBagPocket(pocketId))
            palette[10] = GetBagPocketHeaderColor(pocketId);
        palette[12] = screenPal[12];
    }
    LoadPalette(palette, BG_PLTT_ID(3), PLTT_SIZE_4BPP);
}

static void PatchBagPocketHeaderTilemap(void)
{
    u16 *tilemap = (u16 *)gBagMenu->tilemapBuffer;
    u32 row, col;

    for (row = 1; row <= 2; row++)
    {
        for (col = 3; col <= 12; col++)
            tilemap[row * 32 + col] = (tilemap[row * 32 + col] & 0x0FFF) | 0x3000;
    }
}

static void PrintBagModeHeader(void)
{
    int offset;

    if (!Tcg_IsModeEnabled())
        return;
    FillWindowPixelBuffer(WIN_BAG_MODE, PIXEL_FILL(0));
    offset = GetStringCenterAlignXOffset(FONT_SMALL_NARROW, sText_BagModeHeader, 0x70);
    BagMenu_Print(WIN_BAG_MODE, FONT_SMALL_NARROW, sText_BagModeHeader, offset, 6, 0, 0, TEXT_SKIP_DRAW, COLORID_BAG_MODE);
    CopyWindowToVram(WIN_BAG_MODE, COPYWIN_FULL);
}

static void LoadBagMenuTextWindows(void)
{
    u8 i;

    InitWindows(sDefaultBagWindows);
    DeactivateAllTextPrinters();
    LoadUserWindowBorderGfx(0, 1, BG_PLTT_ID(14));
    LoadMessageBoxGfx(0, 10, BG_PLTT_ID(13));
    ListMenuLoadStdPalAt(BG_PLTT_ID(12), 1);
    LoadPalette(&gStandardMenuPalette, BG_PLTT_ID(15), PLTT_SIZE_4BPP);
    LoadPalette(sBagModeHeaderPalette, BG_PLTT_ID(2), PLTT_SIZE_4BPP);
    for (i = 0; i <= WIN_POCKET_NAME; i++)
    {
        FillWindowPixelBuffer(i, PIXEL_FILL(0));
        PutWindowTilemap(i);
    }
    if (Tcg_IsModeEnabled())
    {
        FillWindowPixelBuffer(WIN_BAG_MODE, PIXEL_FILL(0));
        PutWindowTilemap(WIN_BAG_MODE);
        FillWindowPixelBuffer(WIN_TCG_POCKET_DOTS, PIXEL_FILL(0));
        PutWindowTilemap(WIN_TCG_POCKET_DOTS);
    }
    ScheduleBgCopyTilemapToVram(0);
    ScheduleBgCopyTilemapToVram(1);
}

static void BagMenu_Print(u8 windowId, u8 fontId, const u8 *str, u8 left, u8 top, u8 letterSpacing, u8 lineSpacing, u8 speed, u8 colorIndex)
{
    AddTextPrinterParameterized4(windowId, fontId, left, top, letterSpacing, lineSpacing, sFontColorTable[colorIndex], speed, str);
}

static u8 UNUSED BagMenu_GetWindowId(u8 windowType)
{
    return gBagMenu->windowIds[windowType];
}

static u8 BagMenu_AddWindow(u8 windowType)
{
    u8 *windowId = &gBagMenu->windowIds[windowType];
    if (*windowId == WINDOW_NONE)
    {
        *windowId = AddWindow(&sContextMenuWindowTemplates[windowType]);
        DrawStdFrameWithCustomTileAndPalette(*windowId, FALSE, 1, 14);
        ScheduleBgCopyTilemapToVram(1);
    }
    return *windowId;
}

static void BagMenu_RemoveWindow(u8 windowType)
{
    u8 *windowId = &gBagMenu->windowIds[windowType];
    if (*windowId != WINDOW_NONE)
    {
        ClearStdWindowAndFrameToTransparent(*windowId, FALSE);
        ClearWindowTilemap(*windowId);
        RemoveWindow(*windowId);
        ScheduleBgCopyTilemapToVram(1);
        *windowId = WINDOW_NONE;
    }
}

static u8 AddItemMessageWindow(u8 windowType)
{
    u8 *windowId = &gBagMenu->windowIds[windowType];
    if (*windowId == WINDOW_NONE)
        *windowId = AddWindow(&sContextMenuWindowTemplates[windowType]);
    return *windowId;
}

static void RemoveItemMessageWindow(u8 windowType)
{
    u8 *windowId = &gBagMenu->windowIds[windowType];
    if (*windowId != WINDOW_NONE)
    {
        ClearDialogWindowAndFrameToTransparent(*windowId, FALSE);
        // This ClearWindowTilemap call is redundant, since ClearDialogWindowAndFrameToTransparent already calls it.
        ClearWindowTilemap(*windowId);
        RemoveWindow(*windowId);
        ScheduleBgCopyTilemapToVram(1);
        *windowId = WINDOW_NONE;
    }
}

void BagMenu_YesNo(u8 taskId, u8 windowType, const struct YesNoFuncTable *funcTable)
{
    CreateYesNoMenuWithCallbacks(taskId, &sContextMenuWindowTemplates[windowType], 1, 0, 2, 1, 14, funcTable);
}

static void DisplayCurrentMoneyWindow(void)
{
    u8 windowId = BagMenu_AddWindow(ITEMWIN_MONEY);
    PrintMoneyAmountInMoneyBoxWithBorder(windowId, 1, 14, GetMoney(&gSaveBlock1Ptr->money));
    AddMoneyLabelObject(19, 11);
}

static void RemoveMoneyWindow(void)
{
    BagMenu_RemoveWindow(ITEMWIN_MONEY);
    RemoveMoneyLabelObject();
}

static void PrepareTMHMMoveWindow(void)
{
    FillWindowPixelBuffer(WIN_TMHM_INFO_ICONS, PIXEL_FILL(0));
    BlitMenuInfoIcon(WIN_TMHM_INFO_ICONS, MENU_INFO_ICON_TYPE, 0, 0);
    BlitMenuInfoIcon(WIN_TMHM_INFO_ICONS, MENU_INFO_ICON_POWER, 0, 12);
    BlitMenuInfoIcon(WIN_TMHM_INFO_ICONS, MENU_INFO_ICON_ACCURACY, 0, 24);
    BlitMenuInfoIcon(WIN_TMHM_INFO_ICONS, MENU_INFO_ICON_PP, 0, 36);
    CopyWindowToVram(WIN_TMHM_INFO_ICONS, COPYWIN_GFX);
}

static void PrintTMHMMoveData(enum Item itemId)
{
    u8 i;
    enum Move move;
    const u8 *text;

    FillWindowPixelBuffer(WIN_TMHM_INFO, PIXEL_FILL(0));
    if (itemId == ITEM_NONE)
    {
        for (i = 0; i < 4; i++)
            BagMenu_Print(WIN_TMHM_INFO, FONT_NORMAL, gText_ThreeDashes, 7, i * 12, 0, 0, TEXT_SKIP_DRAW, COLORID_TMHM_INFO);
        CopyWindowToVram(WIN_TMHM_INFO, COPYWIN_GFX);
    }
    else
    {
        move = ItemIdToBattleMoveId(itemId);
        BlitMenuInfoIcon(WIN_TMHM_INFO, GetMoveType(move) + 1, 0, 0);

        // Print TMHM power
        u32 power = GetMovePower(move);
        if (power <= 1)
        {
            text = gText_ThreeDashes;
        }
        else
        {
            ConvertIntToDecimalStringN(gStringVar1, power, STR_CONV_MODE_RIGHT_ALIGN, 3);
            text = gStringVar1;
        }
        BagMenu_Print(WIN_TMHM_INFO, FONT_NORMAL, text, 7, 12, 0, 0, TEXT_SKIP_DRAW, COLORID_TMHM_INFO);

        u32 accuracy = GetMoveAccuracy(move);
        // Print TMHM accuracy
        if (accuracy == 0)
        {
            text = gText_ThreeDashes;
        }
        else
        {
            ConvertIntToDecimalStringN(gStringVar1, accuracy, STR_CONV_MODE_RIGHT_ALIGN, 3);
            text = gStringVar1;
        }
        BagMenu_Print(WIN_TMHM_INFO, FONT_NORMAL, text, 7, 24, 0, 0, TEXT_SKIP_DRAW, COLORID_TMHM_INFO);

        // Print TMHM pp
        ConvertIntToDecimalStringN(gStringVar1, GetMovePP(move), STR_CONV_MODE_RIGHT_ALIGN, 3);
        BagMenu_Print(WIN_TMHM_INFO, FONT_NORMAL, gStringVar1, 7, 36, 0, 0, TEXT_SKIP_DRAW, COLORID_TMHM_INFO);

        CopyWindowToVram(WIN_TMHM_INFO, COPYWIN_GFX);
    }
}

static const u8 sText_SortItemsHow[] = _("Sort items how?");
static const u8 sText_ItemsSorted[] = _("Items sorted by {STR_VAR_1}!");
static const u8 *const sSortTypeStrings[] =
{
    [SORT_ALPHABETICALLY] = COMPOUND_STRING("NAME"),
    [SORT_BY_TYPE] = COMPOUND_STRING("TYPE"),
    [SORT_BY_AMOUNT] = COMPOUND_STRING("AMOUNT"),
    [SORT_BY_INDEX] = COMPOUND_STRING("INDEX")
};

static const u8 sBagMenuSortItems[] =
{
    ACTION_BY_NAME,
    ACTION_BY_TYPE,
    ACTION_BY_AMOUNT,
    ACTION_CANCEL,
};

static const u8 sBagMenuSortKeyItems[] =
{
    ACTION_BY_NAME,
    ACTION_CANCEL,
};

static const u8 sBagMenuSortPokeBalls[] =
{
    ACTION_BY_NAME,
    ACTION_BY_AMOUNT,
    ACTION_DUMMY,
    ACTION_CANCEL,
};

static const u8 sBagMenuSortBerriesTMsHMs[] =
{
    ACTION_BY_NAME,
    ACTION_BY_AMOUNT,
    ACTION_BY_INDEX,
    ACTION_CANCEL,
};

static const u8 sBagMenuSortBinderCards[] =
{
    ACTION_BY_NAME,
    ACTION_BY_AMOUNT,
    ACTION_BY_INDEX,
    ACTION_CANCEL,
};

static void AddBagSortSubMenu(void)
{
    switch (gBagPosition.pocket)
    {
    case POCKET_KEY_ITEMS:
        gBagMenu->contextMenuItemsPtr = sBagMenuSortKeyItems;
        memcpy(&gBagMenu->contextMenuItemsBuffer, &sBagMenuSortKeyItems, NELEMS(sBagMenuSortKeyItems));
        gBagMenu->contextMenuNumItems = NELEMS(sBagMenuSortKeyItems);
        break;
    case POCKET_POKE_BALLS:
        gBagMenu->contextMenuItemsPtr = sBagMenuSortPokeBalls;
        memcpy(&gBagMenu->contextMenuItemsBuffer, &sBagMenuSortPokeBalls, NELEMS(sBagMenuSortPokeBalls));
        gBagMenu->contextMenuNumItems = NELEMS(sBagMenuSortPokeBalls);
        break;
    case POCKET_BERRIES:
    case POCKET_TM_HM:
        gBagMenu->contextMenuItemsPtr = sBagMenuSortBerriesTMsHMs;
        memcpy(&gBagMenu->contextMenuItemsBuffer, &sBagMenuSortBerriesTMsHMs, NELEMS(sBagMenuSortBerriesTMsHMs));
        gBagMenu->contextMenuNumItems = NELEMS(sBagMenuSortBerriesTMsHMs);
        break;
    case POCKET_BINDER_GRASS:
    case POCKET_BINDER_FIRE:
    case POCKET_BINDER_WATER:
    case POCKET_BINDER_LIGHTNING:
    case POCKET_BINDER_FIGHTING:
    case POCKET_BINDER_PSYCHIC:
    case POCKET_BINDER_COLORLESS:
    case POCKET_BINDER_TRAINER:
        gBagMenu->contextMenuItemsPtr = sBagMenuSortBinderCards;
        memcpy(&gBagMenu->contextMenuItemsBuffer, &sBagMenuSortBinderCards, NELEMS(sBagMenuSortBinderCards));
        gBagMenu->contextMenuNumItems = NELEMS(sBagMenuSortBinderCards);
        break;
    default:
        gBagMenu->contextMenuItemsPtr = sBagMenuSortItems;
        memcpy(&gBagMenu->contextMenuItemsBuffer, &sBagMenuSortItems, NELEMS(sBagMenuSortItems));
        gBagMenu->contextMenuNumItems = NELEMS(sBagMenuSortItems);
        break;
    }

    StringExpandPlaceholders(gStringVar4, sText_SortItemsHow);
    FillWindowPixelBuffer(1, PIXEL_FILL(0));
    BagMenu_Print(1, 1, gStringVar4, 3, 1, 0, 0, 0, 0);

    if (gBagMenu->contextMenuNumItems == 2)
        PrintContextMenuItems(BagMenu_AddWindow(ITEMWIN_1x2));
    else if (gBagMenu->contextMenuNumItems == 4)
        PrintContextMenuItemGrid(BagMenu_AddWindow(ITEMWIN_2x2), 2, 2);
    else
        PrintContextMenuItemGrid(BagMenu_AddWindow(ITEMWIN_2x3), 2, 3);
}

static void Task_LoadBagSortOptions(u8 taskId)
{
    AddBagSortSubMenu();
    if (gBagMenu->contextMenuNumItems <= 2)
        gTasks[taskId].func = Task_ItemContext_SingleRow;
    else
        gTasks[taskId].func = Task_ItemContext_MultipleRows;
}

#define tSortType data[2]
static void ItemMenu_SortByName(u8 taskId)
{
    gTasks[taskId].tSortType = SORT_ALPHABETICALLY;
    StringCopy(gStringVar1, sSortTypeStrings[SORT_ALPHABETICALLY]);
    gTasks[taskId].func = SortBagItems;
}

static void ItemMenu_SortByType(u8 taskId)
{
    gTasks[taskId].tSortType = SORT_BY_TYPE;
    StringCopy(gStringVar1, sSortTypeStrings[SORT_BY_TYPE]);
    gTasks[taskId].func = SortBagItems;
}

static void ItemMenu_SortByAmount(u8 taskId)
{
    gTasks[taskId].tSortType = SORT_BY_AMOUNT; //greatest->least
    StringCopy(gStringVar1, sSortTypeStrings[SORT_BY_AMOUNT]);
    gTasks[taskId].func = SortBagItems;
}

static void ItemMenu_SortByIndex(u8 taskId)
{
    gTasks[taskId].tSortType = SORT_BY_INDEX;
    StringCopy(gStringVar1, sSortTypeStrings[SORT_BY_INDEX]);
    gTasks[taskId].func = SortBagItems;
}

static void SortBagItems(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 *scrollPos = &gBagPosition.scrollPosition[gBagPosition.pocket];
    u16 *cursorPos = &gBagPosition.cursorPosition[gBagPosition.pocket];

    RemoveContextWindow();

    SortItemsInBag(&gBagPockets[gBagPosition.pocket], tSortType);
    DestroyListMenuTask(data[0], scrollPos, cursorPos);
    UpdatePocketListPosition(gBagPosition.pocket);
    LoadBagItemListBuffers(gBagPosition.pocket);
    data[0] = ListMenuInit(&gMultiuseListMenuTemplate, *scrollPos, *cursorPos);
    ScheduleBgCopyTilemapToVram(0);

    StringCopy(gStringVar1, sSortTypeStrings[tSortType]);
    StringExpandPlaceholders(gStringVar4, sText_ItemsSorted);
    DisplayItemMessage(taskId, 1, gStringVar4, Task_SortFinish);
}

#undef tSortType

static void Task_SortFinish(u8 taskId)
{
    if (gMain.newKeys & (A_BUTTON | B_BUTTON))
    {
        RemoveItemMessageWindow(4);
        ReturnToItemList(taskId);
    }
}

void SortItemsInBag(struct BagPocket *pocket, enum BagSortOptions type)
{
    if (IsBinderBagPocket(pocket->id))
    {
        SortTcgBinderPocket(pocket->id, type);
        return;
    }

    switch (type)
    {
    case SORT_ALPHABETICALLY:
        MergeSort(pocket, CompareItemsAlphabetically);
        break;
    case SORT_BY_AMOUNT:
        MergeSort(pocket, CompareItemsByMost);
        break;
    case SORT_BY_INDEX:
        MergeSort(pocket, CompareItemsByIndex);
        break;
    default:
        MergeSort(pocket, CompareItemsByType);
        break;
    }
}

static inline __attribute__((always_inline)) void Merge(struct BagPocket *pocket, u32 iLeft, u32 iRight, u32 iEnd, struct ItemSlot *dummySlots, s32 (*comparator)(enum Pocket, struct ItemSlot, struct ItemSlot))
{
    struct ItemSlot item_i, item_j;
    u32 i = iLeft, j = iRight;
    for (u32 k = iLeft; k < iEnd; k++)
    {
        item_i = BagPocket_GetSlotData(pocket, i);
        item_j = BagPocket_GetSlotData(pocket, j);
        if (i < iRight && (j >= iEnd || comparator(pocket->id, item_i, item_j) < 0))
        {
            dummySlots[k] = item_i;
            i++;
        }
        else
        {
            dummySlots[k] = item_j;
            j++;
        }
    }
}

// Source: https://en.wikipedia.org/wiki/Merge_sort#Bottom-up_implementation
static void MergeSort(struct BagPocket *pocket, s32 (*comparator)(enum Pocket, struct ItemSlot, struct ItemSlot))
{
    struct ItemSlot *dummySlots = AllocZeroed(sizeof(struct ItemSlot) * pocket->capacity);

    u32 usedCapacity = 0;
    for (u32 i = 0; i < pocket->capacity; i++)
    {
        if (BagPocket_GetSlotData(pocket, i).itemId != ITEM_NONE)
            usedCapacity = i + 1;
    }

    for (u32 width = 1; width < usedCapacity; width *= 2)
    {
        for (u32 i = 0; i < usedCapacity; i += 2 * width)
            Merge(pocket, i, min(i + width, usedCapacity), min(i + 2 * width, usedCapacity), dummySlots, comparator);

        for (u32 j = 0; j < usedCapacity; j++)
            BagPocket_SetSlotData(pocket, j, dummySlots[j]);
    }

    Free(dummySlots);
}

static s32 CompareItemsAlphabetically(enum Pocket pocketId, struct ItemSlot item1, struct ItemSlot item2)
{
    const u8 *name1, *name2;

    if (item1.itemId == ITEM_NONE)
        return 1;
    else if (item2.itemId == ITEM_NONE)
        return -1;

    if (pocketId == POCKET_TM_HM)
    {
        name1 = GetMoveName(GetTMHMMoveId(GetItemTMHMIndex(item1.itemId)));
        name2 = GetMoveName(GetTMHMMoveId(GetItemTMHMIndex(item2.itemId)));
    }
    else
    {
        name1 = GetItemName(item1.itemId);
        name2 = GetItemName(item2.itemId);
    }

    return StringCompare(name1, name2);
}

static s32 CompareItemsByMost(enum Pocket pocketId, struct ItemSlot item1, struct ItemSlot item2)
{
    if (item1.itemId == ITEM_NONE)
        return 1;
    else if (item2.itemId == ITEM_NONE)
        return -1;

    if (item1.quantity < item2.quantity)
        return 1;
    else if (item1.quantity > item2.quantity)
        return -1;

    return CompareItemsAlphabetically(pocketId, item1, item2); // Items have same quantity so sort alphabetically
}

static s32 CompareItemsByType(enum Pocket pocketId, struct ItemSlot item1, struct ItemSlot item2)
{
    if (item1.itemId == ITEM_NONE)
        return 1;
    else if (item2.itemId == ITEM_NONE)
        return -1;

    enum ItemSortType type1 = GetItemInfo(item1.itemId)->sortType;
    enum ItemSortType type2 = GetItemInfo(item2.itemId)->sortType;

    // Uncategorized items go last.
    if (type1 != ITEM_TYPE_UNCATEGORIZED && type2 == ITEM_TYPE_UNCATEGORIZED)
        return -1;
    else if (type2 != ITEM_TYPE_UNCATEGORIZED && type1 == ITEM_TYPE_UNCATEGORIZED)
        return 1;
    else if (type1 < type2)
        return -1;
    else if (type1 > type2)
        return 1;

    return CompareItemsAlphabetically(pocketId, item1, item2); // Items are of same type so sort alphabetically
}

static s32 CompareItemsByIndex(enum Pocket pocketId, struct ItemSlot item1, struct ItemSlot item2)
{
    u16 index1 = 0, index2 = 0;

    if (item1.itemId == ITEM_NONE)
        return 1;
    else if (item2.itemId == ITEM_NONE)
        return -1;

    switch (pocketId)
    {
    case POCKET_TM_HM:
        index1 = GetItemTMHMIndex(item1.itemId);
        index2 = GetItemTMHMIndex(item2.itemId);
        break;
    case POCKET_BERRIES: // To do - requires #7305
        index1 = item1.itemId;
        index2 = item2.itemId;
        break;
    default:
        return 0;
    }

    if (index1 < index2)
        return -1;
    else if (index1 > index2)
        return 1;

    return 0; // Cannot have multiple stacks of indexed items
}
