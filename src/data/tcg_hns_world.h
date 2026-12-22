#ifndef GUARD_DATA_TCG_HNS_WORLD_H
#define GUARD_DATA_TCG_HNS_WORLD_H

// Phase 6 TCG world tables. Every card ID is audited against the
// existing base catalog (IDs 1..431, sets A/B/F/L/M/P/R/S).

static const u16 sTcgShopInventory_0[] = { 1, 78, 113, 176, 266, 230, 219, 281, 41, 387, 420, 410, 0 };
static const u16 sTcgShopInventory_1[] = { 2, 79, 80, 114, 115, 177, 178, 267, 268, 231, 232, 220, 42, 382, 405, 0 };
static const u16 sTcgShopInventory_2[] = { 3, 5, 81, 82, 117, 118, 128, 129, 186, 188, 195, 233, 234, 242, 270, 384, 398, 412, 0 };
static const u16 sTcgShopInventory_3[] = { 6, 7, 10, 83, 84, 85, 119, 120, 182, 190, 236, 237, 291, 332, 344, 379, 416, 429, 0 };
static const u16 sTcgShopInventory_4[] = { 22, 25, 30, 88, 94, 95, 96, 136, 162, 163, 168, 171, 212, 213, 240, 254, 265, 369, 0 };
static const u16 sTcgShopInventory_5[] = { 110, 111, 112, 172, 173, 174, 204, 214, 302, 304, 308, 309, 310, 311, 376, 377, 378, 379, 0 };

static const u16 *const sTcgShopInventories[TCG_WORLD_SHOP_TIER_COUNT] =
{
    sTcgShopInventory_0,
    sTcgShopInventory_1,
    sTcgShopInventory_2,
    sTcgShopInventory_3,
    sTcgShopInventory_4,
    sTcgShopInventory_5,
};

static const u8 sTcgPackName_0[] = _("Base Booster");
static const u8 sTcgPackName_1[] = _("Safari Booster");
static const u8 sTcgPackName_2[] = _("Forest Booster");
static const u8 sTcgPackName_3[] = _("Legend Booster");
static const u8 sTcgPackName_4[] = _("Movie Booster");
static const u8 sTcgPackName_5[] = _("Promo Booster");
static const u8 sTcgPackName_6[] = _("Rocket Booster");
static const u8 sTcgPackName_7[] = _("Ambition Booster");

static const u8 *const sTcgPackNames[TCG_WORLD_PACK_COUNT] =
{
    sTcgPackName_0,
    sTcgPackName_1,
    sTcgPackName_2,
    sTcgPackName_3,
    sTcgPackName_4,
    sTcgPackName_5,
    sTcgPackName_6,
    sTcgPackName_7,
};

static const u8 sTcgPackSetCodes[TCG_WORLD_PACK_COUNT] = { 'B', 'S', 'F', 'L', 'M', 'P', 'R', 'A' };
static const u16 sTcgPackPrices[TCG_WORLD_PACK_COUNT] = { 300, 350, 400, 450, 500, 550, 600, 650 };

static const u16 sTcgPackPool_0[] = {
    1, 5, 15, 18, 19, 30, 33, 52, 54, 72, 79, 81,
    83, 86, 88, 91, 95, 98, 101, 137, 139, 144, 145, 153,
    155, 158, 160, 177, 187, 206, 213, 219, 222, 231, 235, 238,
    247, 257, 281, 285, 293, 295, 301, 318, 321, 342, 355, 364,
    365, 369, 382, 385, 387, 400, 410, 411, 414, 420,
};
static const u16 sTcgPackPool_1[] = {
    3, 37, 39, 55, 57, 69, 97, 100, 105, 115, 125, 129,
    130, 133, 136, 138, 148, 150, 163, 169, 176, 186, 194, 197,
    199, 203, 212, 216, 218, 230, 234, 241, 243, 249, 251, 255,
    256, 266, 270, 279, 286, 313, 314, 317, 320, 325, 326, 337,
    348, 350, 370, 408, 413, 417, 423, 425,
};
static const u16 sTcgPackPool_2[] = {
    20, 23, 29, 36, 38, 41, 43, 45, 56, 58, 59, 61,
    62, 68, 70, 77, 104, 113, 117, 123, 126, 128, 131, 132,
    147, 149, 167, 170, 173, 179, 189, 200, 202, 225, 228, 233,
    245, 261, 265, 272, 277, 278, 282, 287, 289, 294, 300, 331,
    341, 343, 352, 360, 366, 393, 395, 399, 405, 407, 426,
};
static const u16 sTcgPackPool_3[] = {
    8, 11, 13, 14, 26, 28, 34, 48, 50, 64, 65, 74,
    96, 103, 108, 110, 114, 118, 120, 134, 135, 140, 142, 151,
    152, 162, 165, 193, 196, 207, 209, 215, 217, 240, 244, 250,
    252, 254, 258, 260, 267, 269, 304, 323, 330, 335, 336, 346,
    358, 372, 374, 378, 384, 389, 397, 398, 409, 412, 415, 416,
};
static const u16 sTcgPackPool_4[] = {
    7, 9, 84, 94, 112, 121, 159, 171, 174, 175, 178, 180,
    181, 182, 183, 184, 185, 205, 214, 221, 223, 226, 237, 246,
    273, 275, 290, 302, 305, 306, 308, 309, 310, 333, 340, 345,
    347, 357, 368, 371, 376, 377, 380, 381, 383, 404, 422, 430,
};
static const u16 sTcgPackPool_5[] = {
    4, 12, 16, 17, 22, 25, 27, 31, 32, 47, 49, 51,
    53, 67, 73, 80, 87, 89, 93, 107, 141, 143, 146, 154,
    164, 188, 192, 195, 208, 242, 259, 263, 283, 284, 298, 307,
    311, 312, 315, 316, 324, 327, 329, 334, 349, 351, 361, 362,
    386, 388, 396, 402, 424, 428,
};
static const u16 sTcgPackPool_6[] = {
    21, 24, 60, 63, 75, 78, 82, 85, 99, 102, 106, 109,
    116, 119, 122, 157, 161, 166, 168, 191, 198, 201, 204, 210,
    220, 224, 227, 229, 232, 236, 239, 262, 264, 268, 271, 274,
    297, 299, 303, 319, 322, 339, 359, 363, 390, 392, 418,
};
static const u16 sTcgPackPool_7[] = {
    2, 6, 10, 35, 40, 42, 44, 46, 66, 71, 76, 90,
    92, 111, 124, 127, 156, 172, 190, 211, 248, 253, 276, 280,
    288, 291, 292, 296, 328, 332, 338, 344, 353, 354, 356, 367,
    373, 375, 379, 391, 394, 401, 403, 406, 419, 421, 427, 429,
    431,
};

static const u16 *const sTcgPackPools[TCG_WORLD_PACK_COUNT] =
{
    sTcgPackPool_0,
    sTcgPackPool_1,
    sTcgPackPool_2,
    sTcgPackPool_3,
    sTcgPackPool_4,
    sTcgPackPool_5,
    sTcgPackPool_6,
    sTcgPackPool_7,
};

static const u16 sTcgPackPoolCounts[TCG_WORLD_PACK_COUNT] = { 58, 56, 59, 60, 48, 54, 47, 49 };

static const u8 sTcgGymDeckIndex[16] = { 8, 6, 13, 26, 11, 25, 22, 28, 10, 5, 9, 7, 12, 14, 3, 17 };
static const u8 sTcgGymRewardPack[16] = { 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7 };

#endif // GUARD_DATA_TCG_HNS_WORLD_H
