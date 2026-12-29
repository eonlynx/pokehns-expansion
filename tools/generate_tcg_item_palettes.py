#!/usr/bin/env python3
"""Generate the TCG-mode Trainer/Supporter item-icon palette atlases.

Only the 50 Trainer/Supporter cards defined for TCG mode (card IDs 382-431,
which carry .iconItemId) are sampled. Pokemon cards use the existing six
species icon palettes and are intentionally not part of these atlases.

Each atlas is a 15-opaque-color palette fitted to the item icon pixels of one
cluster of card icons. The deck PC runtime builds per-deck atlases from the
cards in the current 20-card box and uses these generated palettes as the
fallback/initial atlas pair. Run from the repository root:
    python3 tools/generate_tcg_item_palettes.py
"""

import os
import random
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT_PATH = ROOT / 'src/data/tcg_item_palettes.h'
ATLAS_COUNT = 2
RESTARTS = 40


def read_text(rel_path):
    return (ROOT / rel_path).read_text(encoding='utf-8', errors='replace')


def parse_item_icon_tables():
    items_src = read_text('src/data/items.h')
    item_pic = {}
    for name, body in re.findall(r'\[(ITEM_[A-Z0-9_]+)\]\s*=\s*\{(.*?)\n    \},', items_src, re.S):
        m = re.search(r'\.iconPic\s*=\s*(gItemIcon_[A-Za-z0-9_]+)', body)
        if m:
            item_pic[name] = m.group(1)

    gfx_src = read_text('src/data/graphics/items.h')
    icon_paths = {}
    for m in re.finditer(r'const u32 (gItemIcon_[A-Za-z0-9_]+)\[\]\s*=\s*INCBIN_U32\("([^"]+)"\);', gfx_src):
        path = m.group(2)
        if path.endswith('.smol'):
            path = path[:-5]
        icon_paths[m.group(1)] = path
    return item_pic, icon_paths


def read_gbapal(rel_path):
    data = (ROOT / rel_path).read_bytes()
    colors = []
    for i in range(16):
        value = data[i * 2] | (data[i * 2 + 1] << 8)
        colors.append((value & 31, (value >> 5) & 31, (value >> 10) & 31))
    return colors


def load_cards():
    cards_src = read_text('src/data/tcg_cards.h')
    item_pic, icon_paths = parse_item_icon_tables()
    cards = []
    for cid, body in re.findall(r'\[(\d+)\]\s*=\s*\{(.*?)\n    \},', cards_src, re.S):
        icon_m = re.search(r'\.iconItemId\s*=\s*(ITEM_[A-Z0-9_]+)', body)
        species_m = re.search(r'\.species\s*=\s*(\w+)', body)
        if not icon_m or icon_m.group(1) == 'ITEM_NONE':
            continue
        if not species_m or species_m.group(1) != 'SPECIES_NONE':
            continue
        item = icon_m.group(1)
        pal_path = re.search(r'\.iconPalette\s*=\s*(gItemIconPalette_[A-Za-z0-9_]+)', body)
        # Resolve the palette through items.h -> src/data/graphics/items.h.
        items_src = read_text('src/data/items.h')
        entry = re.search(r'\[%s\]\s*=\s*\{(.*?)\n    \},' % item, items_src, re.S)
        pal_sym = re.search(r'\.iconPalette\s*=\s*(gItemIconPalette_[A-Za-z0-9_]+)', entry.group(1)).group(1)
        gfx_src = read_text('src/data/graphics/items.h')
        pal_rel = re.search(r'const u16 %s\[\]\s*=\s*INCBIN_U16\("([^"]+)"\);' % pal_sym, gfx_src).group(1)
        pal = read_gbapal(pal_rel)
        icon_rel = icon_paths[item_pic[item]]
        icon_data = (ROOT / icon_rel).read_bytes()[:288]
        counts = [0] * 16
        for byte in icon_data:
            counts[byte & 0xF] += 1
            counts[byte >> 4] += 1
        colors = [(pal[i][0], pal[i][1], pal[i][2], counts[i]) for i in range(1, 16) if counts[i] > 0]
        cards.append({'cid': int(cid), 'item': item, 'colors': colors,
                      'total': sum(counts[1:])})
    cards.sort(key=lambda card: card['cid'])
    ids = [card['cid'] for card in cards]
    assert len(cards) == 50, len(cards)
    assert ids == list(range(382, 432)), ids
    return cards


def kmeans(colors, k, seed, iters=15):
    rnd = random.Random(seed)
    first = rnd.choices(range(len(colors)), weights=[c[3] for c in colors])[0]
    centers = [(colors[first][0], colors[first][1], colors[first][2])]
    while len(centers) < k:
        d2 = []
        for r, g, b, w in colors:
            md = min((r - cr) ** 2 + (g - cg) ** 2 + (b - cb) ** 2 for cr, cg, cb in centers)
            d2.append(md * w)
        total = sum(d2)
        if total <= 0:
            centers.append((rnd.randrange(32), rnd.randrange(32), rnd.randrange(32)))
        else:
            idx = rnd.choices(range(len(colors)), weights=d2)[0]
            centers.append((colors[idx][0], colors[idx][1], colors[idx][2]))
    for _ in range(iters):
        sums = [[0.0, 0.0, 0.0, 0.0] for _ in range(k)]
        for r, g, b, w in colors:
            bi = 0
            bd = 1e18
            for i, (cr, cg, cb) in enumerate(centers):
                d = (r - cr) ** 2 + (g - cg) ** 2 + (b - cb) ** 2
                if d < bd:
                    bd = d
                    bi = i
            sm = sums[bi]
            sm[0] += r * w
            sm[1] += g * w
            sm[2] += b * w
            sm[3] += w
        new_centers = []
        for i, sm in enumerate(sums):
            if sm[3] > 0:
                new_centers.append((sm[0] / sm[3], sm[1] / sm[3], sm[2] / sm[3]))
            else:
                new_centers.append(centers[i])
        if new_centers == centers:
            break
        centers = new_centers
    return [(int(round(r)), int(round(g)), int(round(b))) for r, g, b in centers]


def item_error(card, palette):
    total = 0
    err = 0
    for r, g, b, w in card['colors']:
        best = min((r - pr) ** 2 + (g - pg) ** 2 + (b - pb) ** 2 for pr, pg, pb in palette)
        total += w
        err += best * w
    return err / max(1, total)


def build_cluster_palette(cards, member_indices, seed):
    colors = []
    for i in member_indices:
        colors.extend(cards[i]['colors'])
    return kmeans(colors, 15, seed)


def compute_atlases(cards):
    total_all = sum(card['total'] for card in cards)

    def evaluate(assign, seed):
        palettes = []
        for ci in range(ATLAS_COUNT):
            members = [i for i, a in enumerate(assign) if a == ci]
            if not members:
                return 1e9, None
            palettes.append(build_cluster_palette(cards, members, seed * 17 + ci))
        err = 0.0
        for i, card in enumerate(cards):
            err += item_error(card, palettes[assign[i]]) * card['total']
        return err / total_all, palettes

    best = None
    for restart in range(RESTARTS):
        rnd = random.Random(500 + restart)
        assign = [rnd.randrange(ATLAS_COUNT) for _ in cards]
        seed = 100
        for outer in range(8):
            _, palettes = evaluate(assign, seed + outer)
            new_assign = []
            for card in cards:
                errors = [item_error(card, palette) for palette in palettes]
                new_assign.append(min(range(ATLAS_COUNT), key=lambda ci: errors[ci]))
            if new_assign == assign:
                break
            assign = new_assign
        err, palettes = evaluate(assign, seed + 99)
        if best is None or err < best[0]:
            best = (err, assign[:], palettes)
    err, assign, palettes = best
    print(f'Best atlas error: {err:.4f}; cluster sizes: {[assign.count(i) for i in range(ATLAS_COUNT)]}')
    for ci in range(ATLAS_COUNT):
        members = [cards[i]['item'] for i, a in enumerate(assign) if a == ci]
        print(f'  atlas {ci}: {", ".join(members)}')
    return assign, palettes


def gba_color(rgb):
    r, g, b = rgb
    return r | (g << 5) | (b << 10)


def emit_header(assign, palettes):
    lines = [
        '// Autogenerated by tools/generate_tcg_item_palettes.py',
        '// Palette atlases for the 50 TCG-mode Trainer/Supporter item icons',
        '// (cards 382-431). Pokemon icons keep their existing six species palettes.',
        '#define TCG_ITEM_ATLAS_CARD_BASE 382',
        '#define TCG_ITEM_ATLAS_CARD_COUNT 50',
        '',
        'static const u8 sTcgItemAtlasByCard[TCG_ITEM_ATLAS_CARD_COUNT] = {',
    ]
    for i in range(0, len(assign), 10):
        chunk = ', '.join(str(v) for v in assign[i:i + 10])
        lines.append(f'    {chunk},')
    lines.append('};')
    lines.append('')
    lines.append('static const u16 sTcgItemAtlasPalettes[TCG_ITEM_ATLAS_COUNT][16] = {')
    for palette in palettes:
        values = ['0x0000'] + [f'0x{gba_color(rgb):04X}' for rgb in palette]
        lines.append('    {')
        for i in range(0, 16, 8):
            lines.append('        ' + ', '.join(values[i:i + 8]) + ',')
        lines.append('    },')
    lines.append('};')
    lines.append('')
    OUT_PATH.write_text('\n'.join(lines), encoding='utf-8')
    print(f'Wrote {OUT_PATH.relative_to(ROOT)}')


def main():
    cards = load_cards()
    assign, palettes = compute_atlases(cards)
    emit_header(assign, palettes)


if __name__ == '__main__':
    main()
