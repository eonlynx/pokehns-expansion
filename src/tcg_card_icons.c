#include "global.h"
#include "tcg.h"
#include "tcg_card_icons.h"
#include "decompress.h"
#include "item.h"
#include "item_icon.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "sprite.h"
#include "malloc.h"
#include "constants/items.h"
#include "constants/pokemon_icon.h"
#include "data/tcg_item_palettes.h"

// One shared OBJ palette for every Trainer item icon. Item icons are remapped
// into this palette at copy time, so 20-card decks cannot exhaust the GBA's 16
// OBJ palette slots or make icons change color when a palette slot is evicted.
#define TAG_TCG_ITEM_PAL 55200
#define TAG_TCG_ITEM_ATLAS_PAL_BASE 55201
#define TAG_TCG_HAND_ITEM_PAL_BASE 55340
#define TCG_ITEM_PALETTE_COLORS 16
#define TCG_ITEM_PALETTE_OPAQUE_COLORS (TCG_ITEM_PALETTE_COLORS - 1)
// The card catalog has 50 item/supporter cards with an icon palette; each
// contributes 15 opaque colors (bounded again in BuildSharedPalette).
#define TCG_ITEM_PALETTE_MAX_SAMPLES (50 * TCG_ITEM_PALETTE_OPAQUE_COLORS)

#define TCG_RGB15(r, g, b) ((u16)((r) | ((g) << 5) | ((b) << 10)))

// Trainer item icons use a bare 32x32 sprite. Creating them through
// CreateMonIconIsEgg() queued an Unown frame copy that overwrote the item art,
// and clearing that queue also dropped pending copies for the other party
// icons created in the same frame. Allocating the tiles directly avoids both.
static const struct OamData sTcgItemIconOamData =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x32),
    .x = 0,
    .size = SPRITE_SIZE(32x32),
    .tileNum = 0,
    .priority = 1,
    .paletteNum = 0,
};

static const struct SpriteFrameImage sTcgItemIconFrame = { NULL, 0x200 };

static const struct SpriteTemplate sTcgItemIconSpriteTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &sTcgItemIconOamData,
    .anims = gDummySpriteAnimTable,
    .images = &sTcgItemIconFrame,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

#define TAG_TCG_CARD_ART_PAL 55380

static const struct OamData sTcgCardArtOamData =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x64),
    .x = 0,
    .size = SPRITE_SIZE(64x64),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
};

static const struct SpriteFrameImage sTcgCardArtFrame = { NULL, 0x800 };

static const struct SpriteTemplate sTcgCardArtSpriteTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &sTcgCardArtOamData,
    .anims = gDummySpriteAnimTable,
    .images = &sTcgCardArtFrame,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

struct TcgPaletteBox
{
    u16 start;
    u16 count;
    u8 rMin, rMax;
    u8 gMin, gMax;
    u8 bMin, bMax;
};

EWRAM_DATA static u16 sSharedItemPalette[TCG_ITEM_PALETTE_COLORS];
static bool8 sSharedPaletteBuilt;

static u8 TcgPaletteChannel(u16 color, u8 axis)
{
    if (axis == 0)
        return color & 0x1F;
    if (axis == 1)
        return (color >> 5) & 0x1F;
    return (color >> 10) & 0x1F;
}

static void TcgPaletteBoxUpdateBounds(struct TcgPaletteBox *box, const u16 *samples)
{
    u16 i;

    box->rMin = box->gMin = box->bMin = 31;
    box->rMax = box->gMax = box->bMax = 0;

    for (i = 0; i < box->count; i++)
    {
        u16 color = samples[box->start + i];
        u8 r = TcgPaletteChannel(color, 0);
        u8 g = TcgPaletteChannel(color, 1);
        u8 b = TcgPaletteChannel(color, 2);

        if (r < box->rMin) box->rMin = r;
        if (r > box->rMax) box->rMax = r;
        if (g < box->gMin) box->gMin = g;
        if (g > box->gMax) box->gMax = g;
        if (b < box->bMin) box->bMin = b;
        if (b > box->bMax) box->bMax = b;
    }
}

static u8 TcgPaletteBoxLongestAxis(const struct TcgPaletteBox *box)
{
    u8 rRange = box->rMax - box->rMin;
    u8 gRange = box->gMax - box->gMin;
    u8 bRange = box->bMax - box->bMin;

    if (rRange >= gRange && rRange >= bRange)
        return 0;
    if (gRange >= bRange)
        return 1;
    return 2;
}

static u32 TcgPaletteBoxScore(const struct TcgPaletteBox *box)
{
    u8 rRange = box->rMax - box->rMin;
    u8 gRange = box->gMax - box->gMin;
    u8 bRange = box->bMax - box->bMin;
    u8 maxRange = rRange;

    if (gRange > maxRange) maxRange = gRange;
    if (bRange > maxRange) maxRange = bRange;

    return (u32)maxRange * box->count;
}

static void TcgPaletteSortBox(const struct TcgPaletteBox *box, u8 axis, u16 *samples)
{
    u16 i;

    for (i = 1; i < box->count; i++)
    {
        u16 value = samples[box->start + i];
        u8 key = TcgPaletteChannel(value, axis);
        s16 j = (s16)i - 1;

        while (j >= 0 && TcgPaletteChannel(samples[box->start + j], axis) > key)
        {
            samples[box->start + j + 1] = samples[box->start + j];
            j--;
        }
        samples[box->start + j + 1] = value;
    }
}

static void TcgCardIcon_BuildSharedPalette(void)
{
    u16 cardId;
    u32 sampleCount = 0;
    u16 boxCount = 1;
    u16 i;
    u16 *samples;
    struct TcgPaletteBox boxes[TCG_ITEM_PALETTE_OPAQUE_COLORS];

    if (sSharedPaletteBuilt)
        return;

    samples = Alloc(TCG_ITEM_PALETTE_MAX_SAMPLES * sizeof(u16));
    if (samples == NULL)
    {
        sSharedItemPalette[0] = 0;
        for (i = 1; i < TCG_ITEM_PALETTE_COLORS; i++)
            sSharedItemPalette[i] = TCG_RGB15(i * 2, i * 2, i * 2);
        sSharedPaletteBuilt = TRUE;
        return;
    }

    for (cardId = 1; cardId <= gTcgCardCount && sampleCount + 15 <= TCG_ITEM_PALETTE_MAX_SAMPLES; cardId++)
    {
        const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
        const u16 *pal;
        u8 c;

        if (info == NULL || info->iconItemId == ITEM_NONE)
            continue;
        if (!TcgCard_IsTrainerLike(info))
            continue;

        pal = GetItemIconPalette(info->iconItemId);
        if (pal == NULL)
            continue;

        for (c = 1; c < TCG_ITEM_PALETTE_COLORS; c++)
        {
            if (sampleCount >= TCG_ITEM_PALETTE_MAX_SAMPLES)
                break;
            samples[sampleCount++] = pal[c] & 0x7FFF;
        }
    }

    if (sampleCount == 0)
    {
        Free(samples);
        // Safe grayscale fallback if the card table is unavailable.
        sSharedItemPalette[0] = 0;
        for (i = 1; i < TCG_ITEM_PALETTE_COLORS; i++)
            sSharedItemPalette[i] = TCG_RGB15(i * 2, i * 2, i * 2);
        sSharedPaletteBuilt = TRUE;
        return;
    }

    boxes[0].start = 0;
    boxes[0].count = sampleCount;
    TcgPaletteBoxUpdateBounds(&boxes[0], samples);

    while (boxCount < TCG_ITEM_PALETTE_OPAQUE_COLORS)
    {
        u16 bestBox = 0xFFFF;
        u32 bestScore = 0;
        u16 b;

        for (b = 0; b < boxCount; b++)
        {
            u32 score;

            if (boxes[b].count < 2)
                continue;

            score = TcgPaletteBoxScore(&boxes[b]);
            if (score > bestScore)
            {
                bestScore = score;
                bestBox = b;
            }
        }

        if (bestBox == 0xFFFF)
            break;

        {
            struct TcgPaletteBox *box = &boxes[bestBox];
            u8 axis = TcgPaletteBoxLongestAxis(box);
            u16 mid;

            TcgPaletteSortBox(box, axis, samples);
            mid = box->count / 2;
            if (mid == 0 || mid >= box->count)
                break;

            boxes[boxCount].start = box->start + mid;
            boxes[boxCount].count = box->count - mid;
            box->count = mid;
            TcgPaletteBoxUpdateBounds(box, samples);
            TcgPaletteBoxUpdateBounds(&boxes[boxCount], samples);
            boxCount++;
        }
    }

    sSharedItemPalette[0] = 0;
    for (i = 0; i < TCG_ITEM_PALETTE_OPAQUE_COLORS; i++)
    {
        u32 r = 0, g = 0, b = 0;
        u16 j;

        if (i < boxCount)
        {
            for (j = 0; j < boxes[i].count; j++)
            {
                u16 color = samples[boxes[i].start + j];
                r += color & 0x1F;
                g += (color >> 5) & 0x1F;
                b += (color >> 10) & 0x1F;
            }
            r /= boxes[i].count;
            g /= boxes[i].count;
            b /= boxes[i].count;
        }

        sSharedItemPalette[i + 1] = TCG_RGB15(r, g, b);
    }

    Free(samples);
    sSharedPaletteBuilt = TRUE;
}

u8 TcgCardIcon_GetSharedItemPalette(void)
{
    u8 palNum;

    TcgCardIcon_BuildSharedPalette();

    palNum = IndexOfSpritePaletteTag(TAG_TCG_ITEM_PAL);
    if (palNum != 0xFF)
        return palNum;

    {
        struct SpritePalette spritePalette = { sSharedItemPalette, TAG_TCG_ITEM_PAL };

        palNum = LoadSpritePalette(&spritePalette);
        if (palNum == 0xFF)
            return 0xFF;
        return IndexOfSpritePaletteTag(TAG_TCG_ITEM_PAL);
    }
}

const u16 *TcgCardIcon_GetSharedItemPaletteColors(void)
{
    TcgCardIcon_BuildSharedPalette();
    return sSharedItemPalette;
}

#define TCG_ITEM_ATLAS_MAX_ITEMS 20
#define TCG_ITEM_ATLAS_SAMPLE_COUNT (TCG_ITEM_ATLAS_MAX_ITEMS * 15)

struct TcgItemColorSample
{
    u8 r, g, b, w;
};

EWRAM_DATA static u16 sActiveItemAtlasPalettes[TCG_ITEM_ATLAS_COUNT][16];
EWRAM_DATA static u8 sActiveItemAtlasByCard[TCG_ITEM_ATLAS_CARD_COUNT];
static bool8 sActiveItemAtlasesReady;

static u16 TcgItemPackColor(u8 r, u8 g, u8 b)
{
    return (u16)(r | (g << 5) | (b << 10));
}

static void TcgCardIcon_InitActiveItemAtlases(void)
{
    if (sActiveItemAtlasesReady)
        return;
    memcpy(sActiveItemAtlasPalettes, sTcgItemAtlasPalettes, sizeof(sActiveItemAtlasPalettes));
    memcpy(sActiveItemAtlasByCard, sTcgItemAtlasByCard, sizeof(sActiveItemAtlasByCard));
    sActiveItemAtlasesReady = TRUE;
}

static void TcgCardIcon_RestoreDefaultItemAtlases(void)
{
    memcpy(sActiveItemAtlasPalettes, sTcgItemAtlasPalettes, sizeof(sActiveItemAtlasPalettes));
    memcpy(sActiveItemAtlasByCard, sTcgItemAtlasByCard, sizeof(sActiveItemAtlasByCard));
    sActiveItemAtlasesReady = TRUE;
}

static void TcgItemCopyExactPalette(u16 *dst, enum Item itemId)
{
    const u16 *src = GetItemIconPalette(itemId);
    u8 i;

    dst[0] = 0;
    for (i = 1; i < TCG_ITEM_PALETTE_COLORS; i++)
        dst[i] = (src != NULL) ? (src[i] & 0x7FFF) : 0;
}

static u32 TcgItemPaletteError(const u16 *srcPal, const u8 *weights, const u16 *targetPal)
{
    u32 total = 0;
    u8 i, j;

    if (srcPal == NULL)
        return 0;
    for (i = 1; i < TCG_ITEM_PALETTE_COLORS; i++)
    {
        u16 color;
        s32 r1, g1, b1;
        u32 best = 0xFFFFFFFF;

        if (weights[i] == 0)
            continue;
        color = srcPal[i] & 0x7FFF;
        r1 = color & 0x1F;
        g1 = (color >> 5) & 0x1F;
        b1 = (color >> 10) & 0x1F;
        for (j = 1; j < TCG_ITEM_PALETTE_COLORS; j++)
        {
            u16 target = targetPal[j];
            s32 dr = r1 - (target & 0x1F);
            s32 dg = g1 - ((target >> 5) & 0x1F);
            s32 db = b1 - ((target >> 10) & 0x1F);
            u32 distance = (u32)(dr * dr + dg * dg + db * db);

            if (distance < best)
                best = distance;
        }
        total += best * weights[i];
    }
    return total;
}

static u32 TcgItemPaletteDistance(const u16 *srcPal, const u16 *targetPal)
{
    u32 total = 0;
    u8 i, j;

    if (srcPal == NULL)
        return 0;
    for (i = 1; i < TCG_ITEM_PALETTE_COLORS; i++)
    {
        u16 color;
        s32 r1, g1, b1;
        u32 best = 0xFFFFFFFF;

        if ((srcPal[i] & 0x7FFF) == 0)
            continue;
        color = srcPal[i] & 0x7FFF;
        r1 = color & 0x1F;
        g1 = (color >> 5) & 0x1F;
        b1 = (color >> 10) & 0x1F;
        for (j = 1; j < TCG_ITEM_PALETTE_COLORS; j++)
        {
            u16 target = targetPal[j];
            s32 dr = r1 - (target & 0x1F);
            s32 dg = g1 - ((target >> 5) & 0x1F);
            s32 db = b1 - ((target >> 10) & 0x1F);
            u32 distance = (u32)(dr * dr + dg * dg + db * db);

            if (distance < best)
                best = distance;
        }
        total += best;
    }
    return total;
}

static void TcgItemBuildClusterPalette(u16 *outPal, const enum Item *itemIds,
    const u8 (*weights)[16], const u8 *clusterOf, u8 memberCount, u8 cluster)
{
    struct TcgItemColorSample samples[TCG_ITEM_ATLAS_SAMPLE_COUNT];
    u8 centers[15][3];
    u16 sampleCount = 0;
    u16 i;
    u8 u, c, iter;

    for (u = 0; u < memberCount; u++)
    {
        const u16 *srcPal;

        if (clusterOf[u] != cluster)
            continue;
        srcPal = GetItemIconPalette(itemIds[u]);
        if (srcPal == NULL)
            continue;
        for (i = 1; i < TCG_ITEM_PALETTE_COLORS; i++)
        {
            if (weights[u][i] == 0)
                continue;
            samples[sampleCount].r = srcPal[i] & 0x1F;
            samples[sampleCount].g = (srcPal[i] >> 5) & 0x1F;
            samples[sampleCount].b = (srcPal[i] >> 10) & 0x1F;
            samples[sampleCount].w = weights[u][i];
            sampleCount++;
        }
    }

    outPal[0] = 0;
    if (sampleCount == 0)
    {
        for (i = 0; i < 15; i++)
            outPal[i + 1] = TcgItemPackColor(i * 2, i * 2, i * 2);
        return;
    }

    // Deterministic weighted k-means++ style initialisation.
    {
        u16 first = 0;
        for (i = 1; i < sampleCount; i++)
            if (samples[i].w > samples[first].w)
                first = i;
        centers[0][0] = samples[first].r;
        centers[0][1] = samples[first].g;
        centers[0][2] = samples[first].b;
    }
    for (c = 1; c < 15; c++)
    {
        u32 bestScore = 0;
        u16 bestSample = 0;

        for (i = 0; i < sampleCount; i++)
        {
            u32 minDist = 0xFFFFFFFF;
            u8 k;

            for (k = 0; k < c; k++)
            {
                s32 dr = (s32)samples[i].r - centers[k][0];
                s32 dg = (s32)samples[i].g - centers[k][1];
                s32 db = (s32)samples[i].b - centers[k][2];
                u32 dist = (u32)(dr * dr + dg * dg + db * db);

                if (dist < minDist)
                    minDist = dist;
            }
            if (minDist * samples[i].w > bestScore || (c == 1 && i == 0 && bestScore == 0))
            {
                bestScore = minDist * samples[i].w;
                bestSample = i;
            }
        }
        centers[c][0] = samples[bestSample].r;
        centers[c][1] = samples[bestSample].g;
        centers[c][2] = samples[bestSample].b;
    }

    for (iter = 0; iter < 4; iter++)
    {
        u32 sumR[15] = {0};
        u32 sumG[15] = {0};
        u32 sumB[15] = {0};
        u32 sumW[15] = {0};
        bool8 changed = FALSE;

        for (i = 0; i < sampleCount; i++)
        {
            u8 best = 0;
            u32 bestDist = 0xFFFFFFFF;

            for (c = 0; c < 15; c++)
            {
                s32 dr = (s32)samples[i].r - centers[c][0];
                s32 dg = (s32)samples[i].g - centers[c][1];
                s32 db = (s32)samples[i].b - centers[c][2];
                u32 dist = (u32)(dr * dr + dg * dg + db * db);

                if (dist < bestDist)
                {
                    bestDist = dist;
                    best = c;
                }
            }
            sumR[best] += samples[i].r * samples[i].w;
            sumG[best] += samples[i].g * samples[i].w;
            sumB[best] += samples[i].b * samples[i].w;
            sumW[best] += samples[i].w;
        }

        for (c = 0; c < 15; c++)
        {
            u8 r, g, b;

            if (sumW[c] == 0)
                continue;
            r = (sumR[c] + sumW[c] / 2) / sumW[c];
            g = (sumG[c] + sumW[c] / 2) / sumW[c];
            b = (sumB[c] + sumW[c] / 2) / sumW[c];
            if (r != centers[c][0] || g != centers[c][1] || b != centers[c][2])
            {
                centers[c][0] = r;
                centers[c][1] = g;
                centers[c][2] = b;
                changed = TRUE;
            }
        }
        if (!changed)
            break;
    }

    for (i = 0; i < 15; i++)
        outPal[i + 1] = TcgItemPackColor(centers[i][0], centers[i][1], centers[i][2]);
}

void TcgCardIcon_BuildDeckItemAtlases(const u16 *cardIds, u8 count)
{
    u16 uniqueCards[TCG_ITEM_ATLAS_MAX_ITEMS];
    enum Item uniqueItems[TCG_ITEM_ATLAS_MAX_ITEMS];
    u8 weights[TCG_ITEM_ATLAS_MAX_ITEMS][16];
    u8 clusterOf[TCG_ITEM_ATLAS_MAX_ITEMS];
    u8 nextCluster[TCG_ITEM_ATLAS_MAX_ITEMS];
    ALIGNED(4) u8 decompBuffer[0x120];
    u8 memberCount = 0;
    u8 u, i;

    TcgCardIcon_InitActiveItemAtlases();
    if (cardIds == NULL)
        count = 0;
    if (count > TCG_ITEM_ATLAS_MAX_ITEMS)
        count = TCG_ITEM_ATLAS_MAX_ITEMS;

    for (i = 0; i < count; i++)
    {
        u16 cardId = cardIds[i];
        const struct TcgCardInfo *info;
        enum Item itemId;
        u16 counts[16];
        u16 byte;

        if (cardId < TCG_ITEM_ATLAS_CARD_BASE
         || cardId >= TCG_ITEM_ATLAS_CARD_BASE + TCG_ITEM_ATLAS_CARD_COUNT)
            continue;
        for (u = 0; u < memberCount; u++)
            if (uniqueCards[u] == cardId)
                break;
        if (u < memberCount)
            continue;

        info = GetTcgCardInfo(cardId);
        if (info == NULL || !TcgCard_IsTrainerLike(info))
            continue;
        itemId = (info->iconItemId != ITEM_NONE) ? info->iconItemId : ITEM_POKE_BALL;
        uniqueCards[memberCount] = cardId;
        uniqueItems[memberCount] = itemId;

        memset(counts, 0, sizeof(counts));
        DecompressDataWithHeaderWram(GetItemIconPic(itemId), decompBuffer);
        for (byte = 0; byte < 0x120; byte++)
        {
            u8 packed = decompBuffer[byte];
            counts[packed & 0xF]++;
            counts[packed >> 4]++;
        }
        memset(weights[memberCount], 0, sizeof(weights[memberCount]));
        for (u = 1; u < TCG_ITEM_PALETTE_COLORS; u++)
            weights[memberCount][u] = (counts[u] > 255) ? 255 : (u8)counts[u];
        memberCount++;
    }

    if (memberCount == 0)
    {
        TcgCardIcon_RestoreDefaultItemAtlases();
        return;
    }

    if (memberCount == 1)
    {
        TcgItemCopyExactPalette(sActiveItemAtlasPalettes[0], uniqueItems[0]);
        TcgItemCopyExactPalette(sActiveItemAtlasPalettes[1], uniqueItems[0]);
        clusterOf[0] = 0;
    }
    else if (memberCount == 2)
    {
        TcgItemCopyExactPalette(sActiveItemAtlasPalettes[0], uniqueItems[0]);
        TcgItemCopyExactPalette(sActiveItemAtlasPalettes[1], uniqueItems[1]);
        clusterOf[0] = 0;
        clusterOf[1] = 1;
    }
    else
    {
        bool8 palettesReady = FALSE;
        u16 tmpPal0[16], tmpPal1[16];
        u8 iter, seedA = 0, seedB = 1;
        u32 bestPair = 0;

        for (u = 0; u < memberCount; u++)
        {
            u8 v;
            for (v = u + 1; v < memberCount; v++)
            {
                const u16 *palU = GetItemIconPalette(uniqueItems[u]);
                const u16 *palV = GetItemIconPalette(uniqueItems[v]);
                u32 pairScore = TcgItemPaletteError(palU, weights[u], palV)
                              + TcgItemPaletteError(palV, weights[v], palU);
                if (pairScore > bestPair)
                {
                    bestPair = pairScore;
                    seedA = u;
                    seedB = v;
                }
            }
        }
        {
            const u16 *seedPalA = GetItemIconPalette(uniqueItems[seedA]);
            const u16 *seedPalB = GetItemIconPalette(uniqueItems[seedB]);

            for (u = 0; u < memberCount; u++)
            {
                const u16 *srcPal = GetItemIconPalette(uniqueItems[u]);
                u32 errA = TcgItemPaletteError(srcPal, weights[u], seedPalA);
                u32 errB = TcgItemPaletteError(srcPal, weights[u], seedPalB);
                clusterOf[u] = (errB < errA) ? 1 : 0;
            }
        }
        clusterOf[seedA] = 0;
        clusterOf[seedB] = 1;

        for (iter = 0; iter < 4; iter++)
        {
            bool8 changed = FALSE;
            u8 count0 = 0, count1 = 0;

            TcgItemBuildClusterPalette(tmpPal0, uniqueItems, (const u8 (*)[16])weights,
                clusterOf, memberCount, 0);
            TcgItemBuildClusterPalette(tmpPal1, uniqueItems, (const u8 (*)[16])weights,
                clusterOf, memberCount, 1);
            for (u = 0; u < memberCount; u++)
            {
                const u16 *srcPal = GetItemIconPalette(uniqueItems[u]);
                u32 err0 = TcgItemPaletteError(srcPal, weights[u], tmpPal0);
                u32 err1 = TcgItemPaletteError(srcPal, weights[u], tmpPal1);

                nextCluster[u] = (err1 < err0) ? 1 : 0;
                if (nextCluster[u] != clusterOf[u])
                    changed = TRUE;
            }
            for (u = 0; u < memberCount; u++)
            {
                if (nextCluster[u] == 0)
                    count0++;
                else
                    count1++;
            }
            if (count0 == 0 || count1 == 0)
            {
                u8 flip = 0;
                u32 maxErr = 0;

                for (u = 0; u < memberCount; u++)
                {
                    const u16 *srcPal = GetItemIconPalette(uniqueItems[u]);
                    u32 err = TcgItemPaletteError(srcPal, weights[u],
                        nextCluster[u] ? tmpPal1 : tmpPal0);

                    if (err >= maxErr)
                    {
                        maxErr = err;
                        flip = u;
                    }
                }
                if (count0 == 0)
                    nextCluster[flip] = 0;
                else
                    nextCluster[flip] = 1;
                changed = TRUE;
            }
            if (!changed)
            {
                palettesReady = TRUE;
                break;
            }
            memcpy(clusterOf, nextCluster, memberCount);
        }
        if (palettesReady)
        {
            memcpy(sActiveItemAtlasPalettes[0], tmpPal0, sizeof(tmpPal0));
            memcpy(sActiveItemAtlasPalettes[1], tmpPal1, sizeof(tmpPal1));
        }
        else
        {
            TcgItemBuildClusterPalette(sActiveItemAtlasPalettes[0], uniqueItems,
                (const u8 (*)[16])weights, clusterOf, memberCount, 0);
            TcgItemBuildClusterPalette(sActiveItemAtlasPalettes[1], uniqueItems,
                (const u8 (*)[16])weights, clusterOf, memberCount, 1);
        }
    }

    for (i = 0; i < TCG_ITEM_ATLAS_CARD_COUNT; i++)
    {
        u16 cardId = (u16)(TCG_ITEM_ATLAS_CARD_BASE + i);
        u8 atlas = 0;
        u8 index;

        for (index = 0; index < memberCount; index++)
        {
            if (uniqueCards[index] == cardId)
            {
                atlas = clusterOf[index];
                break;
            }
        }
        if (index >= memberCount)
        {
            const struct TcgCardInfo *info = GetTcgCardInfo(cardId);

            if (info != NULL)
            {
                enum Item itemId = (info->iconItemId != ITEM_NONE)
                    ? info->iconItemId : ITEM_POKE_BALL;
                const u16 *srcPal = GetItemIconPalette(itemId);
                u32 d0 = TcgItemPaletteDistance(srcPal, sActiveItemAtlasPalettes[0]);
                u32 d1 = TcgItemPaletteDistance(srcPal, sActiveItemAtlasPalettes[1]);

                atlas = (d1 < d0) ? 1 : 0;
            }
        }
        sActiveItemAtlasByCard[i] = atlas;
    }
}

u8 TcgCardIcon_GetItemAtlasIndex(u16 cardId)
{
    TcgCardIcon_InitActiveItemAtlases();
    if (cardId < TCG_ITEM_ATLAS_CARD_BASE
     || cardId >= TCG_ITEM_ATLAS_CARD_BASE + TCG_ITEM_ATLAS_CARD_COUNT)
        return 0;
    return sActiveItemAtlasByCard[cardId - TCG_ITEM_ATLAS_CARD_BASE];
}

const u16 *TcgCardIcon_GetItemAtlasPaletteColors(u8 atlas)
{
    TcgCardIcon_InitActiveItemAtlases();
    if (atlas >= TCG_ITEM_ATLAS_COUNT)
        atlas = 0;
    return sActiveItemAtlasPalettes[atlas];
}

u8 TcgCardIcon_GetItemAtlasPalette(u8 atlas)
{
    struct SpritePalette spritePalette;
    u16 tag;
    u8 palNum;

    TcgCardIcon_InitActiveItemAtlases();
    if (atlas >= TCG_ITEM_ATLAS_COUNT)
        atlas = 0;
    tag = TAG_TCG_ITEM_ATLAS_PAL_BASE + atlas;
    palNum = IndexOfSpritePaletteTag(tag);
    if (palNum != 0xFF)
    {
        LoadPalette(sActiveItemAtlasPalettes[atlas], OBJ_PLTT_ID(palNum), PLTT_SIZE_4BPP);
        return palNum;
    }

    spritePalette.data = sActiveItemAtlasPalettes[atlas];
    spritePalette.tag = tag;
    palNum = LoadSpritePalette(&spritePalette);
    if (palNum == 0xFF)
        return 0xFF;
    return IndexOfSpritePaletteTag(tag);
}

void TcgCardIcon_FreeItemAtlasPalettes(void)
{
    u8 atlas;

    for (atlas = 0; atlas < TCG_ITEM_ATLAS_COUNT; atlas++)
        FreeSpritePaletteByTag(TAG_TCG_ITEM_ATLAS_PAL_BASE + atlas);
}

void TcgCardIcon_RemapItemIconToAtlasPalette(enum Item itemId, u8 *tiles, u8 atlas)
{
    const u16 *pal;
    const u16 *targetPal;
    u8 map[TCG_ITEM_PALETTE_COLORS];
    u8 i, j;
    u16 p;

    TcgCardIcon_InitActiveItemAtlases();
    if (tiles == NULL)
        return;
    if (atlas >= TCG_ITEM_ATLAS_COUNT)
        atlas = 0;
    targetPal = sActiveItemAtlasPalettes[atlas];
    pal = GetItemIconPalette(itemId);
    if (pal == NULL)
        return;

    map[0] = 0;
    for (i = 1; i < TCG_ITEM_PALETTE_COLORS; i++)
    {
        u16 color = pal[i] & 0x7FFF;
        s32 r1 = color & 0x1F;
        s32 g1 = (color >> 5) & 0x1F;
        s32 b1 = (color >> 10) & 0x1F;
        u32 bestDistance = 0xFFFFFFFF;
        u8 bestIndex = 1;

        for (j = 1; j < TCG_ITEM_PALETTE_COLORS; j++)
        {
            u16 target = targetPal[j];
            s32 r2 = target & 0x1F;
            s32 g2 = (target >> 5) & 0x1F;
            s32 b2 = (target >> 10) & 0x1F;
            u32 distance = (r1 - r2) * (r1 - r2)
                         + (g1 - g2) * (g1 - g2)
                         + (b1 - b2) * (b1 - b2);

            if (distance < bestDistance)
            {
                bestDistance = distance;
                bestIndex = j;
            }
        }
        map[i] = bestIndex;
    }

    for (p = 0; p < 0x200; p++)
    {
        u8 packed = tiles[p];
        tiles[p] = map[packed & 0xF] | (map[packed >> 4] << 4);
    }
}

void TcgCardIcon_RemapItemIconToSharedPalette(enum Item itemId, u8 *tiles)
{
    const u16 *pal;
    u8 map[TCG_ITEM_PALETTE_COLORS];
    u8 i, j;
    u16 p;

    if (tiles == NULL)
        return;

    TcgCardIcon_BuildSharedPalette();
    pal = GetItemIconPalette(itemId);
    if (pal == NULL)
        return;

    // Index 0 is transparent in 4bpp item icons. Keep it transparent and map
    // every opaque source index to the nearest shared-atlas color.
    map[0] = 0;
    for (i = 1; i < TCG_ITEM_PALETTE_COLORS; i++)
    {
        u16 color = pal[i] & 0x7FFF;
        s32 r1 = color & 0x1F;
        s32 g1 = (color >> 5) & 0x1F;
        s32 b1 = (color >> 10) & 0x1F;
        u32 bestDistance = 0xFFFFFFFF;
        u8 bestIndex = 1;

        for (j = 1; j < TCG_ITEM_PALETTE_COLORS; j++)
        {
            u16 target = sSharedItemPalette[j];
            s32 r2 = target & 0x1F;
            s32 g2 = (target >> 5) & 0x1F;
            s32 b2 = (target >> 10) & 0x1F;
            u32 distance = (r1 - r2) * (r1 - r2)
                         + (g1 - g2) * (g1 - g2)
                         + (b1 - b2) * (b1 - b2);

            if (distance < bestDistance)
            {
                bestDistance = distance;
                bestIndex = j;
            }
        }
        map[i] = bestIndex;
    }

    for (p = 0; p < 0x200; p++)
    {
        u8 packed = tiles[p];
        tiles[p] = map[packed & 0xF] | (map[packed >> 4] << 4);
    }
}

void TcgCardIcon_Reset(void)
{
    // The palette lookup checks the live sprite-palette tag after
    // FreeAllSpritePalettes(), so there is no cached tag state to clear.
}

void TcgCardIcon_FreeSharedItemPalette(void)
{
    FreeSpritePaletteByTag(TAG_TCG_ITEM_PAL);
}

u8 TcgCardIcon_CreateSprite(u16 cardId, s16 x, s16 y, u8 priority)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    u8 spriteId;

    if (info == NULL)
        return MAX_SPRITES;

    if (TcgCard_IsTrainerLike(info))
    {
        ALIGNED(4) u8 decompBuffer[0x120];
        ALIGNED(4) u8 iconBuffer[0x200];
        enum Item itemId = (info->iconItemId != ITEM_NONE) ? info->iconItemId : ITEM_POKE_BALL;
        u8 palNum;

        spriteId = CreateSpriteUnchecked(&sTcgItemIconSpriteTemplate, x, y, priority);
        if (spriteId >= MAX_SPRITES)
            return MAX_SPRITES;

        palNum = TcgCardIcon_GetSharedItemPalette();
        if (palNum == 0xFF)
        {
            DestroySprite(&gSprites[spriteId]);
            return MAX_SPRITES;
        }

        DecompressDataWithHeaderWram(GetItemIconPic(itemId), decompBuffer);
        memset(iconBuffer, 0, sizeof(iconBuffer));
        CopyItemIconPicTo4x4Buffer(decompBuffer, iconBuffer);
        TcgCardIcon_RemapItemIconToSharedPalette(itemId, iconBuffer);
        CpuCopy32(iconBuffer, (void *)OBJ_VRAM0 + gSprites[spriteId].oam.tileNum * TILE_SIZE_4BPP, 0x200);
        gSprites[spriteId].oam.paletteNum = palNum;
        gSprites[spriteId].oam.priority = priority;
        return spriteId;
    }

    {
        u16 species = SanitizeSpeciesId(info->species);

        LoadMonIconPalette(species);
        if (IndexOfSpritePaletteTag(POKE_ICON_BASE_PAL_TAG + gSpeciesInfo[species].iconPalIndex) == 0xFF)
            return MAX_SPRITES;

        spriteId = CreateMonIcon(species, SpriteCallbackDummy, x, y, 1, 0);
        if (spriteId >= MAX_SPRITES)
            return MAX_SPRITES;
        if (IndexOfSpritePaletteTag(POKE_ICON_BASE_PAL_TAG + gSpeciesInfo[species].iconPalIndex) == 0xFF)
        {
            FreeAndDestroyMonIconSprite(&gSprites[spriteId]);
            return MAX_SPRITES;
        }
        gSprites[spriteId].oam.priority = priority;
        return spriteId;
    }
}

u8 TcgCardIcon_CreateCardArtSprite(u16 cardId, s16 x, s16 y, u8 priority)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    u16 species;
    u8 spriteId, palNum = 0xFF;
    struct SpritePalette pal;
    u8 *picBuffer;

    if (info == NULL)
        return MAX_SPRITES;
    if (TcgCard_IsTrainerLike(info))
    {
        ALIGNED(4) u8 decompBuffer[0x120];
        ALIGNED(4) u8 iconBuffer[0x200];
        enum Item itemId = (info->iconItemId != ITEM_NONE) ? info->iconItemId : ITEM_POKE_BALL;
        const u16 *itemPal = GetItemIconPalette(itemId);
        u16 handTag = TAG_NONE;
        bool8 loadedCardArtPal = FALSE;

        // Card view shows a single large icon, so use the item's exact palette
        // instead of the shared/quantized palette used by small grid icons.
        if (itemPal == NULL)
            return MAX_SPRITES;
        if (cardId >= TCG_ITEM_ATLAS_CARD_BASE
         && cardId < TCG_ITEM_ATLAS_CARD_BASE + TCG_ITEM_ATLAS_CARD_COUNT)
            handTag = TAG_TCG_HAND_ITEM_PAL_BASE + (cardId - TCG_ITEM_ATLAS_CARD_BASE);
        if (handTag != TAG_NONE)
            palNum = IndexOfSpritePaletteTag(handTag);
        if (palNum == 0xFF)
        {
            FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);
            pal.data = itemPal;
            pal.tag = TAG_TCG_CARD_ART_PAL;
            if (LoadSpritePalette(&pal) != 0xFF)
            {
                palNum = IndexOfSpritePaletteTag(TAG_TCG_CARD_ART_PAL);
                if (palNum != 0xFF)
                    loadedCardArtPal = TRUE;
            }
        }

        spriteId = CreateSpriteUnchecked(&sTcgItemIconSpriteTemplate, x, y, priority);
        if (spriteId >= MAX_SPRITES)
        {
            if (loadedCardArtPal)
                FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);
            return MAX_SPRITES;
        }

        DecompressDataWithHeaderWram(GetItemIconPic(itemId), decompBuffer);
        memset(iconBuffer, 0, sizeof(iconBuffer));
        CopyItemIconPicTo4x4Buffer(decompBuffer, iconBuffer);

        if (palNum == 0xFF)
        {
            palNum = TcgCardIcon_GetSharedItemPalette();
            if (palNum == 0xFF)
            {
                DestroySprite(&gSprites[spriteId]);
                if (loadedCardArtPal)
                    FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);
                return MAX_SPRITES;
            }
            TcgCardIcon_RemapItemIconToSharedPalette(itemId, iconBuffer);
        }

        CpuCopy32(iconBuffer, (void *)OBJ_VRAM0 + gSprites[spriteId].oam.tileNum * TILE_SIZE_4BPP, 0x200);
        gSprites[spriteId].oam.paletteNum = palNum;
        gSprites[spriteId].oam.priority = priority;
        return spriteId;
    }

    species = SanitizeSpeciesId(info->species);
    FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);
    pal.data = gSpeciesInfo[species].palette;
    pal.tag = TAG_TCG_CARD_ART_PAL;
    if (pal.data == NULL || LoadSpritePalette(&pal) == 0xFF)
        return MAX_SPRITES;
    palNum = IndexOfSpritePaletteTag(TAG_TCG_CARD_ART_PAL);
    if (palNum == 0xFF)
        return MAX_SPRITES;

    spriteId = CreateSpriteUnchecked(&sTcgCardArtSpriteTemplate, x, y, priority);
    if (spriteId >= MAX_SPRITES)
    {
        FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);
        return MAX_SPRITES;
    }
    gSprites[spriteId].oam.paletteNum = palNum;
    gSprites[spriteId].oam.priority = priority;

    // Animated front pics decompress to two 64x64 frames (0x1000 bytes);
    // the first 0x800 bytes are the frame we display on the card.
    picBuffer = Alloc(0x1000);
    if (picBuffer == NULL)
    {
        DestroySprite(&gSprites[spriteId]);
        FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);
        return MAX_SPRITES;
    }
    HandleLoadSpecialPokePic(TRUE, picBuffer, species, 0);
    CpuCopy32(picBuffer, (void *)OBJ_VRAM0 + gSprites[spriteId].oam.tileNum * TILE_SIZE_4BPP, 0x800);
    Free(picBuffer);
    return spriteId;
}

void TcgCardIcon_DestroyCardArtSprite(u8 spriteId, bool8 isFrontPic)
{
    if (isFrontPic)
    {
        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
            DestroySprite(&gSprites[spriteId]);
        FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);
    }
    else
    {
        u16 tag = TAG_NONE;

        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
            tag = GetSpritePaletteTagByPaletteNum(gSprites[spriteId].oam.paletteNum);
        TcgCardIcon_DestroySprite(spriteId);
        if (tag == TAG_TCG_CARD_ART_PAL)
            FreeSpritePaletteByTag(TAG_TCG_CARD_ART_PAL);
    }
}

u8 TcgCardIcon_CreateHandSprite(u16 cardId, s16 x, s16 y, u8 priority)
{
    const struct TcgCardInfo *info = GetTcgCardInfo(cardId);
    ALIGNED(4) u8 decompBuffer[0x120];
    ALIGNED(4) u8 iconBuffer[0x200];
    enum Item itemId;
    const u16 *itemPal;
    u8 spriteId, palNum = 0xFF;
    u16 tag = TAG_NONE;

    if (info == NULL)
        return MAX_SPRITES;
    if (!TcgCard_IsTrainerLike(info))
        return TcgCardIcon_CreateSprite(cardId, x, y, priority);

    itemId = (info->iconItemId != ITEM_NONE) ? info->iconItemId : ITEM_POKE_BALL;
    itemPal = GetItemIconPalette(itemId);
    if (cardId >= TCG_ITEM_ATLAS_CARD_BASE
     && cardId < TCG_ITEM_ATLAS_CARD_BASE + TCG_ITEM_ATLAS_CARD_COUNT)
        tag = TAG_TCG_HAND_ITEM_PAL_BASE + (cardId - TCG_ITEM_ATLAS_CARD_BASE);

    if (tag != TAG_NONE && itemPal != NULL)
    {
        palNum = IndexOfSpritePaletteTag(tag);
        if (palNum == 0xFF)
        {
            struct SpritePalette palette = { itemPal, tag };

            if (LoadSpritePalette(&palette) != 0xFF)
                palNum = IndexOfSpritePaletteTag(tag);
        }
    }

    spriteId = CreateSpriteUnchecked(&sTcgItemIconSpriteTemplate, x, y, priority);
    if (spriteId >= MAX_SPRITES)
        return MAX_SPRITES;

    DecompressDataWithHeaderWram(GetItemIconPic(itemId), decompBuffer);
    memset(iconBuffer, 0, sizeof(iconBuffer));
    CopyItemIconPicTo4x4Buffer(decompBuffer, iconBuffer);

    if (palNum == 0xFF)
    {
        palNum = TcgCardIcon_GetSharedItemPalette();
        if (palNum == 0xFF)
        {
            DestroySprite(&gSprites[spriteId]);
            return MAX_SPRITES;
        }
        TcgCardIcon_RemapItemIconToSharedPalette(itemId, iconBuffer);
    }

    CpuCopy32(iconBuffer, (void *)OBJ_VRAM0 + gSprites[spriteId].oam.tileNum * TILE_SIZE_4BPP, 0x200);
    gSprites[spriteId].oam.paletteNum = palNum;
    gSprites[spriteId].oam.priority = priority;
    return spriteId;
}

void TcgCardIcon_FreeHandItemPalettes(void)
{
    u16 tag;

    for (tag = 0; tag < TCG_ITEM_ATLAS_CARD_COUNT; tag++)
        FreeSpritePaletteByTag(TAG_TCG_HAND_ITEM_PAL_BASE + tag);
}

void TcgCardIcon_DestroySprite(u8 spriteId)
{
    if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
        FreeAndDestroyMonIconSprite(&gSprites[spriteId]);
}
