"""make_weapon_unlocks.py -- weapons the store builds only from a material a special monster gives (the owner, 2026-12-19).

Since Q217-Q220 (the owner, 2026-12-19): six weapons, one or two a chapter; each monster a borrowed look with its own
tint and size; a hero who owns the weapon already gets its smith family's rare material instead (store.json
"ownedGives"). Moving a monster to another floor: take it off its old floor's stage file first (this tool only adds).

The store shows these weapons from the start, locked: "Buy" says which material is missing and which monster, on which
floor, has it. When that monster is beaten (its event, trigger "monsterDied", like the chests' bosses), the material goes
into the bag and a dialog says the store can build the weapon now; buying it uses the material.

The monsters are our own designs, each taking the role of one of Dragon Quest III's bosses (DQReference/dq3_by_strength.md:
the role and the shape of the numbers only, never a name or a picture; the owner, 2026-12-19: "check DQReference's DQ3
boss monsters, make design from dq3"). A DQ3 boss is about 4 times the HP of the monsters around it, a little more ATK
and DEF, and pays several times their EXP and much more gold; so each one's numbers are the floor's strongest monster's
times FACTORS. Its look and attacks are borrowed from a monster that has art (no new art yet).

This writes (an entry already there keeps its numbers: tune them in the data):
  assets/data/enemies.json                   each monster
  assets/data/items.json, text.json          each material (an important item: kept, never sold) and its words, and
                                             the store's words for it (UI_TEXT)
  assets/data/store.json                     each weapon's entry, with "build": {"material", "monster", "floor"}
  assets/data/events/pool_weapon_unlocks.json one event a weapon, "<Weapon>BuildMonsterDiedEvent": its action
                                             "unlockWeapon" (the material into the bag, the dialog)
  the floor's stage file                     the monster on a tile of its own (a dead end or a corner, away from the
                                             stairs, never closing a way), its object linking the event

    python tools/make_weapon_unlocks.py          write it all
    python tools/make_weapon_unlocks.py --check  only say what it would write
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_chests  # noqa: E402  (f_Read, f_Write, f_LinkBoss, f_Tile)

ROOT = make_chests.ROOT
DATA = make_chests.DATA
POOL = os.path.join(DATA, 'events', 'pool_weapon_unlocks.json')
FACTORS = {'hp': 4.0, 'atk': 1.15, 'def': 1.1, 'exp': 6.0, 'weaponExp': 3.0}
GOLD_PER_FLOOR = 12
# Borrowed from the look's monster (its art has clips for these).
BORROW = ('sprite', 'look', 'attacks', 'moves', 'magic', 'mp', 'break', 'atk_interval_ms', 'body', 'big')
LEGEND_CHARS = 'ghijklmnopqrstuvwxzBCGJKLMOPQRSTVWZ3456789'

# Q217 B / Q218 B (the owner, 2026-12-19): every trial weapon and every strong one is hunted, one or two a chapter (2-5);
# the Hunter's Bow, the Wand and the Twin Daggers stay on sale. Q219 B: a borrowed look with its own colour ("tint",
# multiplied) and size ("scale3d"), DQ's palette swap; new art later.
UNLOCKS = [
    {'weapon': 'sword', 'floor': 'F09', 'monster': 'masked_cutpurse', 'look': 'hexwhisker', 'tint': [0.5, 1.0, 0.55], 'scale3d': 0.9,
     'dq3': "Robbin' 'oodlum: the masked thief chief who robs a treasure and waits at the top of a tower",
     'name': {'zh_TW': '蒙面竊賊貓', 'en': 'Masked Cutpurse'},
     'material': 'mat_stolen_steel', 'sprite': 'item_moon_stone.png',
     'mat_name': {'zh_TW': '被偷走的劍鋼', 'en': 'Stolen Blade Steel'},
     'mat_desc': {'zh_TW': '鐵匠被偷走的上等劍鋼。有了它，道具商店就能打造「劍」。',
                  'en': "The smith's fine blade steel, stolen. With it, the shop can build the Sword."}},
    {'weapon': 'staff', 'floor': 'F11', 'monster': 'dune_seer', 'look': 'sphinxie', 'tint': [1.0, 0.78, 0.42], 'scale3d': 1.0,
     'dq3': 'Kylla: the floating sorcerer of the pyramid, a caster wrapped in old cloth',
     'name': {'zh_TW': '沙帷先知', 'en': 'Dune Seer'},
     'material': 'mat_sunwood_core', 'sprite': 'item_crystal_shard.png',
     'mat_name': {'zh_TW': '日木杖芯', 'en': 'Sunwood Core'},
     'mat_desc': {'zh_TW': '曬了千年陽光的木芯，還帶著魔力。有了它，道具商店就能打造「法杖」。',
                  'en': 'A wood core that drank a thousand years of sun, still full of magic. With it, the shop can build the Staff.'}},
    {'weapon': 'memory_blade', 'floor': 'F16', 'monster': 'night_mirage', 'look': 'chronoknight', 'tint': [0.62, 0.48, 1.0, 0.8], 'scale3d': 1.1,
     'dq3': 'Phantasm: the illusion that walks a cursed town at night, there and not there',
     'name': {'zh_TW': '夜之幻影騎士', 'en': 'Night Mirage'},
     'material': 'mat_echo_crystal', 'sprite': 'item_star_fragment.png',
     'mat_name': {'zh_TW': '回憶水晶', 'en': 'Echo Crystal'},
     'mat_desc': {'zh_TW': '映著過去景象的水晶。有了它，道具商店就能打造「記憶之刃」。',
                  'en': 'A crystal that shows things long past. With it, the shop can build the Memory Blade.'}},
    {'weapon': 'long_bow', 'floor': 'F19', 'monster': 'tithemaw', 'look': 'hoardmaw', 'tint': [0.45, 1.0, 0.5], 'scale3d': 1.25,
     'dq3': 'Orochi: the great serpent in a cave that a village feeds with offerings',
     'name': {'zh_TW': '千牙供奉獸', 'en': 'Tithemaw'},
     'material': 'mat_tithe_sinew', 'sprite': 'item_rope.png',
     'mat_name': {'zh_TW': '供奉獸之筋', 'en': 'Tithemaw Sinew'},
     'mat_desc': {'zh_TW': '又長又韌的獸筋，拉滿也不會斷。有了它，道具商店就能打造「長弓」。',
                  'en': 'A long, tough sinew that never snaps at full draw. With it, the shop can build the Long Bow.'}},
    {'weapon': 'war_hammer', 'floor': 'F24', 'monster': 'rustjaw_warden', 'look': 'gearjaw', 'tint': [1.0, 0.45, 0.2], 'scale3d': 1.15,
     'dq3': 'Garboyle: the winged stone warden that holds a mountain pass shut',
     'name': {'zh_TW': '鏽顎守門者', 'en': 'Rustjaw Warden'},
     'material': 'mat_warden_anvil', 'sprite': 'item_rune_stone.png',
     'mat_name': {'zh_TW': '守門者鐵砧石', 'en': "Warden's Anvil-stone"},
     'mat_desc': {'zh_TW': '守門者胸口那塊沉甸甸的石頭。有了它，道具商店就能打造「戰爭巨鎚」。',
                  'en': "The heavy stone in the warden's chest. With it, the shop can build the War Hammer."}},
    {'weapon': 'greatsword', 'floor': 'F31', 'monster': 'usurper_maul', 'look': 'cragmaul', 'tint': [1.0, 0.45, 0.35], 'scale3d': 1.3,
     'dq3': 'Boss troll: the brute who threw out a king and sits on his throne',
     'name': {'zh_TW': '篡位巨鎚王', 'en': 'Usurper Maul'},
     'material': 'mat_giant_ingot', 'sprite': 'item_rune_stone.png',
     'mat_name': {'zh_TW': '巨人鋼錠', 'en': "Giant's Ingot"},
     'mat_desc': {'zh_TW': '只有巨人搬得動的鋼錠。有了它，道具商店就能打造「雙手大劍」。',
                  'en': 'A steel ingot only a giant could carry. With it, the shop can build the Two-Handed Sword.'}},
]
# Q221 (the owner, 2026-12-20: "make buy weapon need multi items, ex gold and some item form monster"): besides its gold
# and the hunted monster's material, each weapon needs these drops of ordinary monsters, met on the floors before it.
# The tool finds, for each, the latest floor up to the weapon's whose ordinary monster drops it (the hint in the dialog).
NEEDS = {
    'sword': [('mat_iron_ore', 3), ('junk_bone', 2)],
    'staff': [('mat_mana_shard', 3), ('junk_bat_wing', 2)],
    'memory_blade': [('mat_mana_shard', 3), ('mat_iron_ore', 2)],
    'long_bow': [('mat_bowstring', 3), ('junk_slime_gel', 3)],
    'war_hammer': [('mat_iron_ore', 4), ('junk_bone', 3)],
    'greatsword': [('mat_iron_ore', 4), ('junk_bone', 4)],
}
# Q220 C: the hero who owns the weapon already (the trial's pick) gets its smith family's rare material, this many
OWNED_RARE = 2

# The store's and the dialogs' words (text keys store.build_*; {weapon}, {material}, {monster}, {floor}).
UI_TEXT = {
    'store.build_need_title': {'zh_TW': '缺少材料', 'en': 'Materials are missing'},
    'store.build_need_body': {'zh_TW': '打造「{weapon}」還缺少：\n{lines}', 'en': 'Building the {weapon} still needs:\n{lines}'},
    'store.build_need_line': {'zh_TW': '・「{material}」×{count}（現有 {have}）：打倒第 {floor} 層的「{monster}」',
                              'en': '- {material} x{count} (you have {have}): beat the {monster} on floor {floor}'},
    'store.build_need_status': {'zh_TW': '需要：{material}', 'en': 'Needs: {material}'},
    'store.build_need_status_more': {'zh_TW': '需要：{material} 等 {count} 種', 'en': 'Needs: {material} ({count} kinds)'},
    'store.build_unlocked_more': {'zh_TW': '再集齊：{items}，就能打造。', 'en': 'Collect {items} as well to build it.'},
    'store.build_unlocked_title': {'zh_TW': '商店可以打造新武器了！', 'en': 'The shop can build a new weapon!'},
    'store.build_unlocked_body': {'zh_TW': '得到了「{material}」！\n有了它，道具商店就能打造「{weapon}」。',
                                  'en': 'You got the {material}!\nWith it, the item shop can build the {weapon}.'},
    'store.build_owned_title': {'zh_TW': '鐵匠幫你強化武器', 'en': 'The smith strengthens your weapon'},
    'store.build_owned_body': {'zh_TW': '你已經有「{weapon}」了。\n鐵匠把「{material}」換成了升級用的材料：{items}。',
                               'en': 'You have the {weapon} already.\nThe smith turned the {material} into upgrade materials: {items}.'},
    'store.build_event_title': {'zh_TW': '打倒持有材料的怪物', 'en': 'Beat the monster with the material'},
    'store.build_event_desc': {'zh_TW': '這隻怪物身上有打造武器的材料。', 'en': 'This monster carries a material for building a weapon.'},
}


def f_FloorMonsters(l_jIndex, l_jEnemies):
    """Floor number -> its ordinary monsters (no boss, no behavior, not one of the hunted)."""
    l_setNew = {l_u['monster'] for l_u in UNLOCKS}
    l_map = {}
    for l_strF, l_jF in l_jIndex.items():
        if not l_strF[1:].isdigit() or not l_jF.get('map'):
            continue
        try:
            l_jStage = make_chests.f_Read(os.path.join(DATA, l_jF['map']))
        except (OSError, ValueError):
            continue
        l_vIds = {l_k[len('monster:'):] for l_k in l_jStage.get('legend', {}).values() if l_k.startswith('monster:')}
        l_map[int(l_strF[1:])] = sorted(l_m for l_m in l_vIds if isinstance(l_jEnemies.get(l_m), dict) and l_m not in l_setNew
                                        and not l_jEnemies[l_m].get('bossTier') and not l_jEnemies[l_m].get('behavior'))
    return l_map


def f_Needs(l_u, l_mapFloors, l_jEnemies):
    """Q221: the weapon's other items, each with the monster (best chance) on the latest floor up to the weapon's that drops it."""
    l_vOut = []
    l_iTop = int(l_u['floor'][1:])
    for l_strItem, l_iCount in NEEDS.get(l_u['weapon'], []):
        l_tBest = None
        for l_iF in sorted((l_f for l_f in l_mapFloors if l_f <= l_iTop), reverse=True):
            l_vM = [(l_d['chance'], l_m) for l_m in l_mapFloors[l_iF] for l_d in l_jEnemies[l_m].get('drops', []) if l_d.get('item') == l_strItem]
            if l_vM:
                l_tBest = (l_iF, max(l_vM)[1])
                break
        if not l_tBest:
            raise SystemExit('%s: no ordinary monster up to %s drops %s' % (l_u['weapon'], l_u['floor'], l_strItem))
        l_vOut.append({'item': l_strItem, 'count': l_iCount, 'monster': l_tBest[1], 'floor': 'F%02d' % l_tBest[0]})
    return l_vOut


def f_SetEntries(l_strPath, l_strParent, l_mapSet):
    """Sets each key of l_mapSet already in the object l_strParent to its value here, in place (the rest keeps its form)."""
    with open(l_strPath, encoding='utf-8', newline='') as l_f:
        l_strRaw = l_f.read()
    l_strNl = '\r\n' if '\r\n' in l_strRaw else '\n'
    l_str = l_strRaw.replace('\r\n', '\n')
    l_jObj = json.loads(l_str)
    l_jObj = l_jObj[l_strParent] if l_strParent else l_jObj
    l_strInd = '    ' if l_strParent else '  '
    l_iN = 0
    for l_k, l_v in l_mapSet.items():
        if l_k not in l_jObj or l_jObj[l_k] == l_v:
            continue
        l_strKey = '\n%s%s: ' % (l_strInd, json.dumps(l_k, ensure_ascii=False))
        l_iAt = l_str.index(l_strKey) + len(l_strKey)
        _, l_iEnd = json.JSONDecoder().raw_decode(l_str, l_iAt)
        l_str = l_str[:l_iAt] + json.dumps(l_v, ensure_ascii=False, indent=2).replace('\n', '\n' + l_strInd) + l_str[l_iEnd:]
        l_iN += 1
    if l_iN:
        json.loads(l_str)
        with open(l_strPath, 'w', encoding='utf-8', newline='') as l_f:
            l_f.write(l_str.replace('\n', l_strNl))
    return l_iN


def f_EventId(l_strWeapon):
    return ''.join(l_s.capitalize() for l_s in l_strWeapon.split('_')) + 'BuildMonsterDiedEvent'


def f_Strongest(l_jStage, l_jEnemies, l_setSkip):
    l_vM = []
    for l_strKind in l_jStage['legend'].values():
        if l_strKind.startswith('monster:'):
            l_strId = l_strKind[len('monster:'):]
            l_jM = l_jEnemies.get(l_strId)
            if isinstance(l_jM, dict) and not l_jM.get('bossTier') and not l_jM.get('behavior') and l_strId not in l_setSkip:   # (not a runner: treasure_imp)
                l_vM.append(l_jM)
    return max(l_vM, key=lambda l_j: l_j.get('hp', 0)) if l_vM else None


def f_Monster(l_u, l_jEnemies, l_jBase):
    l_jLook = l_jEnemies[l_u['look']]
    l_iFloor = int(l_u['floor'][1:])
    l_j = {l_k: l_jLook[l_k] for l_k in BORROW if l_k in l_jLook}
    l_j['name'] = l_u['name']
    for l_k, l_f in FACTORS.items():
        l_j[l_k] = max(1, int(round(l_jBase.get(l_k, 1) * l_f)))
    l_j['gold'] = l_iFloor * GOLD_PER_FLOOR
    l_j['drops'] = []
    l_j['bossTier'] = 'mini'
    l_j['tint'] = l_u['tint']
    l_j['scale3d'] = l_u['scale3d']
    l_j['_dq3'] = 'Modelled on DQ3 %s (role and number shape only; DQReference). Look borrowed from %s.' % (l_u['dq3'], l_u['look'])
    l_j['_unlocks'] = '%s: the store builds it with %s (tools/make_weapon_unlocks.py)' % (l_u['weapon'], l_u['material'])
    return l_j


def f_Place(l_strPath, l_strMonster, l_strEvent, l_bWrite):
    """The monster on its own tile of the floor (once: a floor that has it keeps its tile), linking its event."""
    with open(l_strPath, encoding='utf-8', newline='') as l_f:
        l_strRaw = l_f.read()
    l_strNl = '\r\n' if '\r\n' in l_strRaw else '\n'
    l_j = json.loads(l_strRaw)
    if json.dumps(l_j, ensure_ascii=False, indent=2) + '\n' != l_strRaw.replace('\r\n', '\n'):
        print('  %s: not in the usual form; place %s by hand' % (l_strPath, l_strMonster))
        return None
    l_strKind = 'monster:' + l_strMonster
    l_cChar = next((l_c for l_c, l_v in l_j['legend'].items() if l_v == l_strKind), None)
    l_tAt = None
    if l_cChar:
        l_tAt = next(((l_iX, l_iY) for l_iY, l_strR in enumerate(l_j['tiles']) for l_iX, l_c in enumerate(l_strR) if l_c == l_cChar), None)
    if l_tAt is None:
        l_tStairs = next(((l_iX, l_iY) for l_iY, l_strR in enumerate(l_j['tiles']) for l_iX, l_c in enumerate(l_strR)
                          if l_j['legend'].get(l_c, '').startswith(('stairs_down', 'player_start'))), None)
        if not l_tStairs:
            print('  %s: no stairs to measure from' % l_strPath)
            return None
        l_tTile = make_chests.f_Tile(l_j, l_tStairs[0], l_tStairs[1])   # a dead end or a corner furthest from where the hero arrives
        if not l_tTile:
            print('  %s: no free tile' % l_strPath)
            return None
        l_tAt = (l_tTile[0], l_tTile[1])
        if not l_cChar:
            l_cChar = next(l_c for l_c in LEGEND_CHARS if l_c not in l_j['legend'])
            l_j['legend'][l_cChar] = l_strKind
        l_strRow = l_j['tiles'][l_tAt[1]]
        l_j['tiles'][l_tAt[1]] = l_strRow[:l_tAt[0]] + l_cChar + l_strRow[l_tAt[0] + 1:]
    l_jObjs = l_j.setdefault('objects', {})
    l_jO = l_jObjs.setdefault('%d,%d' % l_tAt, {})
    if 'uid' not in l_jO:
        l_vN = [int(l_o['uid'][1:]) for l_o in l_jObjs.values() if isinstance(l_o, dict) and str(l_o.get('uid', '')).startswith('o') and l_o['uid'][1:].isdigit()]
        l_jO['uid'] = 'o%d' % (max(l_vN, default=0) + 1)
    if l_strEvent not in l_jO.get('events', []):
        l_jO['events'] = l_jO.get('events', []) + [l_strEvent]
    l_strOut = (json.dumps(l_j, ensure_ascii=False, indent=2) + '\n').replace('\n', l_strNl)
    if l_strOut != l_strRaw and l_bWrite:
        with open(l_strPath, 'w', encoding='utf-8', newline='') as l_f:
            l_f.write(l_strOut)
    return l_tAt


def f_AddEntries(l_strPath, l_strParent, l_mapNew):
    """Adds each new key of l_mapNew to the object l_strParent ("" the top) of a JSON file, as text after its last entry,
    so the rest of the file keeps its own form (one-line entries and all); a key already there is left as it is."""
    with open(l_strPath, encoding='utf-8', newline='') as l_f:
        l_strRaw = l_f.read()
    l_strNl = '\r\n' if '\r\n' in l_strRaw else '\n'
    l_str = l_strRaw.replace('\r\n', '\n')
    l_j = json.loads(l_str)
    l_jObj = l_j[l_strParent] if l_strParent else l_j
    l_vAdd = [(l_k, l_v) for l_k, l_v in l_mapNew.items() if l_k not in l_jObj]
    if not l_vAdd:
        return 0
    l_strInd = '    ' if l_strParent else '  '
    l_strLast = '\n%s%s:' % (l_strInd, json.dumps(list(l_jObj.keys())[-1], ensure_ascii=False))
    l_iAt = l_str.rindex(l_strLast) + len(l_strLast)
    _, l_iEnd = json.JSONDecoder().raw_decode(l_str, l_iAt + 1)
    l_strIns = ''.join(',\n%s%s: %s' % (l_strInd, json.dumps(l_k, ensure_ascii=False),
                                       json.dumps(l_v, ensure_ascii=False, indent=2).replace('\n', '\n' + l_strInd)) for l_k, l_v in l_vAdd)
    l_str = l_str[:l_iEnd] + l_strIns + l_str[l_iEnd:]
    json.loads(l_str)   # still JSON
    with open(l_strPath, 'w', encoding='utf-8', newline='') as l_f:
        l_f.write(l_str.replace('\n', l_strNl))
    return len(l_vAdd)


def main():
    l_bCheck = '--check' in sys.argv
    l_strEnemies, l_strItems = os.path.join(DATA, 'enemies.json'), os.path.join(DATA, 'items.json')
    l_strText, l_strStore = os.path.join(DATA, 'text.json'), os.path.join(DATA, 'store.json')
    l_jEnemies, l_jItems = make_chests.f_Read(l_strEnemies), make_chests.f_Read(l_strItems)
    l_jStore = make_chests.f_Read(l_strStore)
    l_jUpgrade = make_chests.f_Read(os.path.join(DATA, 'weapon_upgrade.json'))
    l_mapEnemies, l_mapItems, l_mapText = {}, {}, dict(UI_TEXT)
    l_jIndex = make_chests.f_Read(os.path.join(DATA, 'events', 'floor_index.json'))['floors']
    l_mapFloors = f_FloorMonsters(l_jIndex, l_jEnemies)
    l_setNew = {l_u['monster'] for l_u in UNLOCKS}
    l_vEvents = []
    for l_u in UNLOCKS:
        l_strMap = os.path.join(DATA, l_jIndex[l_u['floor']]['map'])
        l_jBase = f_Strongest(make_chests.f_Read(l_strMap), l_jEnemies, l_setNew)
        l_jM = l_jEnemies.get(l_u['monster']) or f_Monster(l_u, l_jEnemies, l_jBase or {})
        l_mapEnemies[l_u['monster']] = l_jM
        l_mapItems[l_u['material']] = {'type': 'story', 'sprite': l_u['sprite'], 'name': 'item.%s.name' % l_u['material'],
                                         'desc': 'item.%s.desc' % l_u['material'], 'stats': {}, 'price': 0, 'important': True}
        l_mapText['item.%s.name' % l_u['material']] = l_u['mat_name']
        l_mapText['item.%s.desc' % l_u['material']] = l_u['mat_desc']
        l_strRare = next((l_jF['rare'] for l_jF in l_jUpgrade['families'].values() if l_u['weapon'] in l_jF.get('weapons', [])), 'mat_steel_ingot')
        l_jBuild = {'material': l_u['material'], 'monster': l_u['monster'], 'floor': l_u['floor'],
                    'needs': f_Needs(l_u, l_mapFloors, l_jEnemies),
                    'ownedGives': [{'item': l_strRare, 'count': OWNED_RARE}]}
        print('  %s also needs %s' % (l_u['weapon'], ', '.join('%s x%d (%s %s)' % (l_n['item'], l_n['count'], l_n['monster'], l_n['floor'])
                                                             for l_n in l_jBuild['needs'])))
        l_jEntry = next((l_e for l_e in l_jStore['items'] if l_e.get('item') == l_u['weapon']), None)
        if l_jEntry is None:   # after the last weapon the store sells
            l_iAt = max((l_i for l_i, l_e in enumerate(l_jStore['items']) if l_jItems.get(l_e.get('item'), {}).get('type') == 'weapon'), default=-1)
            l_jEntry = {'item': l_u['weapon'], 'growth': 1}
            l_jStore['items'].insert(l_iAt + 1, l_jEntry)
        l_jEntry['build'] = l_jBuild
        l_strEvent = f_EventId(l_u['weapon'])
        l_vEvents.append({'eventId': l_strEvent, 'kind': '打倒指定怪獸', 'title': 'store.build_event_title', 'desc': 'store.build_event_desc',
                          'trigger': {'on': 'monsterDied'}, 'actions': [{'type': 'unlockWeapon', 'weapon': l_u['weapon']}], 'inLog': False})
        l_tAt = f_Place(l_strMap, l_u['monster'], l_strEvent, not l_bCheck)
        print('%s: %s (HP %d ATK %d DEF %d, like %s) at %s -> %s (%s)' % (l_u['floor'], l_u['monster'], l_jM['hp'], l_jM['atk'], l_jM['def'],
                                                                     l_u['look'], l_tAt, l_u['weapon'], l_u['material']))
    if l_bCheck:
        print('(--check: nothing written)')
        return 0
    f_AddEntries(l_strEnemies, '', l_mapEnemies)
    f_AddEntries(l_strItems, '', l_mapItems)
    f_AddEntries(l_strText, 'strings', l_mapText)
    f_SetEntries(l_strText, 'strings', UI_TEXT)   # the store's words follow this file (they change with the rules)
    make_chests.f_Write(l_strStore, l_jStore)   # (store.json is in the plain form)
    make_chests.f_Write(POOL, {'_comment': 'Written by tools/make_weapon_unlocks.py: the events that let the store build a weapon '
                                           '(store.json "build"), linked to their monster on its floor.', 'events': l_vEvents})
    print('wrote %d weapon unlocks' % len(UNLOCKS))
    return 0


if __name__ == '__main__':
    sys.exit(main())
