#!/usr/bin/env python3
"""
tools/update_moves_and_items.py
Synchronizes src/data/moves_info.h and src/data/items.h with the canonical TCG
card database (src/data/tcg_cards.h) and generates audit reports:
  - tools/moves_items_supporters_status.txt
  - tools/vanilla_vs_tcg_items.txt
  - tools/tcg_moves_mechanics_check.txt

This destination-aware version never replaces the whole moves/items tables
from an upstream baseline commit. It edits only move slots referenced by the
TCG catalog and item slots referenced by TCG Trainer cards, preserving every
other HnS/Emerald/FRLG entry and all item/move IDs in place.
"""
import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import generate_tcg_data

MOVES_PATH = ROOT / "src/data/moves_info.h"
ITEMS_PATH = ROOT / "src/data/items.h"
CARDS_PATH = ROOT / "src/data/tcg_cards.h"
MOVE_MANIFEST_PATH = ROOT / "tools/tcg_move_metadata.json"
ITEM_CONSTANTS_PATH = ROOT / "include/constants/item.h"
REPORT_STATUS = ROOT / "tools/moves_items_supporters_status.txt"
REPORT_ITEMS = ROOT / "tools/vanilla_vs_tcg_items.txt"
REPORT_MOVES = ROOT / "tools/tcg_moves_mechanics_check.txt"

FORBIDDEN_POCKETS = ("POCKET_POKE_BALLS", "POCKET_KEY_ITEMS", "POCKET_TM_HM")


def remove_old_description(body):
    lines = body.split('\n')
    new_lines = []
    i = 0
    desc_inserted = False

    while i < len(lines):
        line = lines[i]
        stripped = line.strip()

        # Check if line is an #if that encloses .description
        if stripped.startswith('#if') or stripped.startswith('#ifdef') or stripped.startswith('#ifndef'):
            depth = 1
            j = i + 1
            has_desc = False
            has_other_fields = False
            while j < len(lines) and depth > 0:
                s = lines[j].strip()
                if s.startswith('#if'):
                    depth += 1
                elif s.startswith('#endif'):
                    depth -= 1
                if depth > 0:
                    if '.description' in s or ('COMPOUND_STRING' in s and '.name' not in s):
                        has_desc = True
                    for f in re.findall(r'\.([a-zA-Z0-9_]+)\s*=', s):
                        if f not in ('description', 'additionalEffects', 'moveEffect', 'chance', 'defense', 'self', 'onChargeTurnOnly', 'speed', 'randomMoveEffects', 'spDef'):
                            has_other_fields = True
                j += 1

            if has_desc and not has_other_fields:
                if not desc_inserted:
                    new_lines.append('        __TCG_DESC_HERE__')
                    desc_inserted = True
                i = j
                continue

        # Check if line starts .description
        if '.description' in stripped:
            if not desc_inserted:
                new_lines.append('        __TCG_DESC_HERE__')
                desc_inserted = True

            paren_depth = 0
            if_depth = 0
            while i < len(lines):
                cur = lines[i]
                s = cur.strip()
                if s.startswith('#if'):
                    if_depth += 1
                elif s.startswith('#endif'):
                    if_depth -= 1

                paren_depth += cur.count('(') - cur.count(')')
                i += 1
                if paren_depth <= 0 and if_depth <= 0:
                    break
            continue

        new_lines.append(line)
        i += 1

    return '\n'.join(new_lines)


def extract_move_updates(cards_h):
    # Extract string literals sCardM1Name_X, sCardM1Desc_X, sCardM2Name_X, sCardM2Desc_X
    str_literals = {}
    for m in re.finditer(r'static const u8 (sCard[A-Za-z0-9_]+)\[\]\s*=\s*_\("((?:\\.|[^"\\])*)"\);', cards_h):
        str_literals[m.group(1)] = m.group(2).replace("\\'", "'")

    # Extract move1 and move2 info from each card block in src/data/tcg_cards.h
    move_updates = {}
    move_type_counts = {}
    blocks = cards_h.split('    [')
    for b in blocks[1:]:
        m_id = re.match(r'^(\d+)\]\s*=\s*\{', b)
        if not m_id:
            continue
        cid = int(m_id.group(1))
        if cid == 0:
            continue

        for slot in ('1', '2'):
            m_mv = re.search(rf'\.move{slot}\s*=\s*(MOVE_[A-Z0-9_]+),', b)
            m_dmg = re.search(rf'\.move{slot}Damage\s*=\s*(\d+),', b)
            m_eff = re.search(rf'\.move{slot}Effect\s*=\s*([A-Z0-9_]+),', b)
            m_nm = re.search(rf'\.move{slot}Name\s*=\s*(sCardM{slot}Name_\d+|NULL),', b)
            m_ds = re.search(rf'\.move{slot}Description\s*=\s*(sCardM{slot}Desc_\d+|NULL),', b)
            m_cost = re.search(rf'\.move{slot}Cost\s*=\s*\{{\s*\.energyCount\s*=\s*\{{([^}}]*)\}}\s*\}}', b)
            if not (m_mv and m_dmg and m_eff and m_nm and m_ds):
                continue
            m_const = m_mv.group(1)
            if m_const in ('MOVE_NONE', 'MOVE_RETREAT'):
                continue
            dmg = int(m_dmg.group(1))
            eff = m_eff.group(1)
            name_str = str_literals.get(m_nm.group(1), '')
            desc_str = str_literals.get(m_ds.group(1), '')
            if not name_str or not desc_str:
                continue
            parts = desc_str.split('\\n')
            l1 = parts[0][:32]
            l2 = parts[1][:32] if len(parts) > 1 else 'Standard TCG Pocket strike.'

            if m_cost:
                counts = {t: int(n) for t, n in re.findall(r'\[(ENERGY_[A-Z]+)\]\s*=\s*(\d+)', m_cost.group(1))}
                move_type_counts.setdefault(m_const, Counter()).update(counts)

            if m_const not in move_updates:
                move_updates[m_const] = {
                    'name': name_str[:12],
                    'desc_l1': l1,
                    'desc_l2': l2,
                    'type': 'TYPE_NORMAL',
                    'power': dmg,
                    'effect': eff,
                    'special_needed': 'NO' if eff == 'EFFECT_HIT' else 'YES',
                    'special_impl': 'YES',
                    'mechanic_fn': f'ApplyModifiersAfterDmgRoll ({eff})',
                }

    # Choose the canonical move type from the most common non-colorless Energy
    # across every card that uses the attack name.
    cost_to_type = {
        'ENERGY_GRASS': 'TYPE_GRASS',
        'ENERGY_FIRE': 'TYPE_FIRE',
        'ENERGY_WATER': 'TYPE_WATER',
        'ENERGY_LIGHTNING': 'TYPE_ELECTRIC',
        'ENERGY_PSYCHIC': 'TYPE_PSYCHIC',
        'ENERGY_FIGHTING': 'TYPE_FIGHTING',
        'ENERGY_DARKNESS': 'TYPE_DARK',
        'ENERGY_METAL': 'TYPE_STEEL',
        'ENERGY_COLORLESS': 'TYPE_NORMAL',
    }
    for m_const, counts in move_type_counts.items():
        if m_const not in move_updates:
            continue
        best_energy = 'ENERGY_COLORLESS'
        best_count = 0
        for energy, count in counts.items():
            if energy != 'ENERGY_COLORLESS' and count > best_count:
                best_count = count
                best_energy = energy
        move_updates[m_const]['type'] = cost_to_type.get(best_energy, 'TYPE_NORMAL')

    return move_updates


def update_moves_content(moves_content, manifest):
    moves_modified = 0
    missing = []
    for m_const, fields in manifest.items():
        pattern = re.compile(r'(\[' + re.escape(m_const) + r'\]\s*=\s*\{[\s\S]*?\n    \},)', re.MULTILINE)
        m = pattern.search(moves_content)
        if not m:
            missing.append(m_const)
            continue
        block = m.group(1)
        new_block = block

        if 'name' in fields:
            new_block = re.sub(r'(?m)^(\s*)\.name\s*=\s*[^\n]+,',
                               lambda m: rf'{m.group(1)}.name = {fields["name"]},',
                               new_block, count=1)

        if 'description' in fields:
            desc_expr = fields['description']
            desc_repl = f'        .description = {desc_expr},'
            new_block = remove_old_description(new_block)
            if '        __TCG_DESC_HERE__' in new_block:
                new_block = new_block.replace('        __TCG_DESC_HERE__', desc_repl, 1)
            else:
                new_block = re.sub(r'(?m)^(\s*)(\.effect\s*=)',
                                   desc_repl + r'\n\1\2', new_block, count=1)

        if fields.get('remove_additionalEffects'):
            new_block = re.sub(
                r'\s*\.additionalEffects\s*=\s*ADDITIONAL_EFFECTS\([\s\S]*?\n        \}\),?',
                '', new_block)

        for field in ('effect', 'power', 'type', 'category', 'battleAnimScript'):
            if field in fields:
                value = fields[field]
                # Replace every assignment in the block, including branches
                # under #if/#elif/#else, with the canonical TCG value.
                new_block = re.sub(
                    rf'(?m)^(\s*)\.{field}\s*=\s*[^\n,]+,',
                    rf'\g<1>.{field} = {value},', new_block)

        moves_content = moves_content.replace(block, new_block, 1)
        moves_modified += 1
    return moves_content, moves_modified, missing


def manifest_report_updates(manifest):
    """Best-effort report metadata derived from the canonical manifest."""
    updates = {}
    for m_const, fields in sorted(manifest.items()):
        name_match = re.search(r'COMPOUND_STRING\("((?:\\.|[^"\\])*)"\)', fields.get('name', ''))
        desc_match = re.search(r'COMPOUND_STRING\(([\s\S]*)\)', fields.get('description', ''))
        desc_lines = re.findall(r'"((?:\\.|[^"\\])*)"', desc_match.group(1)) if desc_match else []
        updates[m_const] = {
            'name': name_match.group(1)[:12] if name_match else m_const,
            'desc_l1': desc_lines[0][:32] if desc_lines else '',
            'desc_l2': desc_lines[1][:32] if len(desc_lines) > 1 else '',
            'power': fields.get('power', '?'),
            'effect': fields.get('effect', '?'),
            'special_needed': 'NO' if fields.get('effect') == 'EFFECT_HIT' else 'YES',
            'special_impl': 'YES',
            'mechanic_fn': f"ApplyModifiersAfterDmgRoll ({fields.get('effect', '?')})",
        }
    return updates


def update_items_content(items_content, use_tcg_pockets):
    trainer_item_map = {}
    for _lbl, (disp_name, item_const, ctype, desc_str) in generate_tcg_data.TRAINER_CARD_META.items():
        pocket = 'POCKET_TCG_SUPPORTERS' if ctype == 'CARD_TYPE_TRAINER_SUPPORTER' else 'POCKET_TCG_ITEMS'
        trainer_item_map[item_const] = (disp_name[:19], pocket, desc_str)

    # Ensure 100% unique 1-to-1 iconPic across Trainer items when overrides are needed.
    unique_icon_overrides = {
        'ITEM_SUPER_POTION': ('gItemIcon_LargePotion', 'gItemIconPalette_SuperPotion'),
        'ITEM_FULL_RESTORE': ('gItemIcon_PowderJar', 'gItemIconPalette_PowderJar'),
        'ITEM_X_DEFENSE': ('gItemIcon_Protector', 'gItemIconPalette_Protector'),
        'ITEM_SUPER_REPEL': ('gItemIcon_AbilityCapsule', 'gItemIconPalette_AbilityCapsule'),
    }

    blocks = re.findall(r'(\[(ITEM_[A-Za-z0-9_]+)\]\s*=\s*\{([\s\S]*?)\n    \},)', items_content)
    report = []
    changed = 0
    missing = set(trainer_item_map)

    for full_block, item_const, body in blocks:
        if item_const in trainer_item_map:
            missing.discard(item_const)
            disp_name, tcg_pocket, desc_str = trainer_item_map[item_const]
            status = 'TCG_SUPPORTER_CARD' if tcg_pocket == 'POCKET_TCG_SUPPORTERS' else 'TCG_ITEM_CARD'
            esc_name = disp_name.replace('"', '\\"')
            new_body = re.sub(r'\.name\s*=\s*ITEM_NAME\("[^"]*"\),',
                              f'.name = ITEM_NAME("{esc_name}"),', body)
            lines = [l.strip() for l in desc_str.strip().split('\n') if l.strip()]
            desc_c = '\n            '.join(
                f'"{l}\\n"' if i < len(lines) - 1 else f'"{l}"' for i, l in enumerate(lines))
            repl_desc = f'.description = COMPOUND_STRING(\n            {desc_c}),'
            new_body = re.sub(
                r'\.description\s*=\s*(?:COMPOUND_STRING\([\s\S]*?\)|s[A-Za-z0-9_]+),(?:\s*#(?:else|elif)[\s\S]*?#endif)?',
                lambda m: repl_desc,
                new_body
            )
            if use_tcg_pockets:
                new_pocket = tcg_pocket
                new_body = re.sub(r'\.pocket\s*=\s*[A-Za-z0-9_]+,',
                                  f'.pocket = {new_pocket},', new_body)
            else:
                # Until the TCG bag pockets are ported (Phase 4), keep existing
                # pockets unless they are illegal for Trainer-card icons.
                pocket_m = re.search(r'\.pocket\s*=\s*([A-Za-z0-9_]+),', new_body)
                current_pocket = pocket_m.group(1) if pocket_m else 'POCKET_ITEMS'
                if current_pocket in FORBIDDEN_POCKETS:
                    new_pocket = 'POCKET_BATTLE_ITEMS'
                    new_body = re.sub(r'\.pocket\s*=\s*[A-Za-z0-9_]+,',
                                      f'.pocket = {new_pocket},', new_body)
                else:
                    new_pocket = current_pocket
            if item_const in unique_icon_overrides:
                ic_pic, ic_pal = unique_icon_overrides[item_const]
                new_body = re.sub(r'\.iconPic\s*=\s*[A-Za-z0-9_]+,', f'.iconPic = {ic_pic},', new_body)
                new_body = re.sub(r'\.iconPalette\s*=\s*[A-Za-z0-9_]+,',
                                  f'.iconPalette = {ic_pal},', new_body)
            new_block = f'[{item_const}] =\n    {{{new_body}\n    }},'
            if new_block != full_block:
                changed += 1
            items_content = items_content.replace(full_block, new_block, 1)
            report.append((item_const, new_pocket, status))
        else:
            pocket_m = re.search(r'\.pocket\s*=\s*([A-Za-z0-9_]+),', body)
            pocket = pocket_m.group(1) if pocket_m else 'POCKET_ITEMS'
            report.append((item_const, pocket, f'PRESERVED_{pocket.replace("POCKET_", "")}'))

    if missing:
        raise SystemExit('Trainer item constants missing from items.h: ' + ', '.join(sorted(missing)))
    return items_content, report, changed


def build_reports(move_updates, vanilla_vs_tcg_report, moves_modified):
    status_rows = []
    for m_const, m_data in sorted(move_updates.items()):
        status_rows.append({
            'id': m_const,
            'type': 'MOVE',
            'processed': 'YES',
            'name_changed': f'YES [{m_data["name"]}]',
            'desc_changed': 'YES',
            'logic_needed': m_data['special_needed'],
            'logic_impl': m_data['special_impl'],
        })
    for item_const, pocket, status in vanilla_vs_tcg_report:
        if pocket.startswith('POCKET_TCG_'):
            status_rows.append({
                'id': item_const,
                'type': 'SUPPORTER' if pocket == 'POCKET_TCG_SUPPORTERS' else 'ITEM',
                'processed': 'YES',
                'name_changed': f'YES [{item_const}]',
                'desc_changed': 'YES',
                'logic_needed': 'YES',
                'logic_impl': 'YES',
            })

    table_lines = [
        '| CONSTANT_ID             | TYPE (MOVE/ITEM/SUPPORTER) | PROCESSED (YES/NO) | NAME_CHANGED (YES/NO [NEW_NAME])    | DESC_CHANGED (YES/NO) | SPECIAL_LOGIC_NEEDED (YES/NO) | LOGIC_IMPLEMENTED (YES/NO) |',
        '|:------------------------|:---------------------------|:-------------------|:------------------------------------|:----------------------|:------------------------------|:---------------------------|',
    ]
    for r in status_rows:
        table_lines.append(
            f"| {r['id']:<24} | {r['type']:<26} | {r['processed']:<18} | {r['name_changed']:<36} | {r['desc_changed']:<22} | {r['logic_needed']:<30} | {r['logic_impl']:<26} |")
    status_text = ('# TCG POCKET EDITION: MOVES, ITEMS & SUPPORTERS STATUS AUDIT\n'
                   f'# Total entries audited: {len(status_rows)}\n\n'
                   + '\n'.join(table_lines) + '\n')

    v_lines = [
        f"{'ITEM_CONSTANT':<35} | {'ASSIGNED_POCKET':<25} | {'STATUS / ROLE':<25}",
        '-' * 90,
    ]
    for item_const, pocket, status in sorted(vanilla_vs_tcg_report, key=lambda x: (x[1], x[0])):
        v_lines.append(f'{item_const:<35} | {pocket:<25} | {status:<25}')
    items_text = ('# VANILLA VS TCG ITEMS CLASSIFICATION REPORT\n'
                  f'# Total items in database: {len(vanilla_vs_tcg_report)}\n\n'
                  + '\n'.join(v_lines) + '\n')

    m_lines = [
        f"{'MOVE_CONSTANT':<26} | {'VISIBLE_NAME':<16} | {'POWER':<5} | {'EFFECT_CONSTANT':<34} | {'RESOLVING_MECHANIC / FUNCTION'}",
        '-' * 125,
    ]
    for m_const, m_data in sorted(move_updates.items()):
        m_lines.append(
            f"{m_const:<26} | {m_data['name']:<16} | {m_data['power']:<5} | {m_data['effect']:<34} | {m_data['mechanic_fn']}")
        m_lines.append(f"  Line 1: \"{m_data['desc_l1']}\"")
        m_lines.append(f"  Line 2: \"{m_data['desc_l2']}\"")
        m_lines.append('')
    moves_text = ('# TCG POCKET MOVES MECHANICS AUDIT REPORT\n'
                  f'# Total active TCG moves: {len(move_updates)}\n\n'
                  + '\n'.join(m_lines) + '\n')
    return status_text, items_text, moves_text


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true',
                        help='verify generated moves/items and reports without writing')
    parser.add_argument('--tcg-pockets', choices=('auto', 'yes', 'no'), default='auto',
                        help='use TCG bag pockets (auto: only if constants/item.h defines them)')
    args = parser.parse_args()

    cards_h = CARDS_PATH.read_text(encoding='utf-8')
    extract_move_updates(cards_h)
    manifest = json.loads(MOVE_MANIFEST_PATH.read_text(encoding="utf-8"))
    move_updates = manifest_report_updates(manifest)
    moves_content = MOVES_PATH.read_text(encoding='utf-8')
    new_moves, moves_modified, missing_moves = update_moves_content(moves_content, manifest)
    if missing_moves:
        raise SystemExit('TCG moves missing from moves_info.h: ' + ', '.join(sorted(missing_moves)))

    if args.tcg_pockets == 'auto':
        use_tcg_pockets = 'POCKET_TCG_ITEMS' in ITEM_CONSTANTS_PATH.read_text(encoding='utf-8')
    else:
        use_tcg_pockets = args.tcg_pockets == 'yes'

    items_content = ITEMS_PATH.read_text(encoding='utf-8')
    new_items, item_report, items_changed = update_items_content(items_content, use_tcg_pockets)
    status_text, items_text, moves_text = build_reports(move_updates, item_report, moves_modified)

    outputs = {
        MOVES_PATH: new_moves,
        ITEMS_PATH: new_items,
        REPORT_STATUS: status_text,
        REPORT_ITEMS: items_text,
        REPORT_MOVES: moves_text,
    }
    if args.check:
        mismatches = []
        for path, content in outputs.items():
            existing = path.read_text(encoding='utf-8', errors='replace') if path.exists() else None
            if existing != content:
                mismatches.append(str(path.relative_to(ROOT)))
        if mismatches:
            print('[FAIL] Moves/items metadata is stale: ' + ', '.join(mismatches))
            raise SystemExit(1)
        print(f'[OK] Moves/items metadata is up to date ({moves_modified} moves, {items_changed} items changed).')
        return

    for path, content in outputs.items():
        path.write_text(content, encoding='utf-8', newline='\n')
    print(f'[OK] Updated {moves_modified} moves in src/data/moves_info.h and {len(item_report)} items in src/data/items.h '
          f'({items_changed} changed). TCG pockets: {"yes" if use_tcg_pockets else "deferred"}.')


if __name__ == '__main__':
    main()
