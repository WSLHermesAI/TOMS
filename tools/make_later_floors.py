#!/usr/bin/env python3
"""make_later_floors.py -- the maps of "Ten Years Later" (docs/gameplay/49 §5) from plans of cells.

  python tools/make_later_floors.py          write the floors that are not there yet
  python tools/make_later_floors.py --check  only check the plans and the floors there (exit 1: something is wrong)
  python tools/make_later_floors.py --force  write all of them again (what the stage editor changed is lost)

A cell is 3 x 3 tiles, a wall 1 tile (the owner, 2026-12-28), so a floor of W x H cells is 4W+1 x 4H+1 tiles. A plan is
2H-1 lines of 2W-1 characters: cells at the even places of the even lines, between them the ways: '-' or '|' open, '=' or
':' a door 3 tiles wide (the floor's "door"), a space a wall. A cell's letter is what stands in its middle: 'o' nothing, '@' the
start, 'U' the stairs, another letter the plan's "put": one thing, or a list of (dx, dy, thing).
Checked: every open tile lies in an open 3 x 3 square; everything is reached, what is behind a door too; a door has its key
before it; every monster has its remembered numbers ("echoes": src/core/game/systems/tower/memory_echo.h).
"""
import json
import os
import sys

import later_floor_plans   # chapters 2 to 5

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'assets', 'data', 'stages')
CELL = 3
STEP = CELL + 1

# a small monster of the first floors -> the monster of the last floors whose numbers it has now
AS = {'mossling': 'ghost_maiden', 'slime': 'ghost_maiden', 'bat': 'vampire_bat', 'capling': 'shadow_assassin',
      'buzzlet': 'vampire_bat', 'sprout_imp': 'shadow_assassin', 'toadstool': 'skull_knight', 'tartling': 'vampire_bat',
      # chapters 2 to 5
      'forest_wolf': 'vampire_bat', 'horn_beetle': 'skull_knight', 'pixie': 'ghost_maiden', 'thorn_boar': 'skull_knight', 'bandit': 'shadow_assassin',
      'ember_wolf': 'shadow_assassin', 'fire_imp': 'ghost_maiden', 'flame_spirit': 'lich', 'tomebat': 'vampire_bat', 'ice_slime': 'ghost_maiden',
      'frost_fairy': 'lich', 'murkitten': 'shadow_assassin', 'frost_wolf': 'shadow_assassin', 'penguin_knight': 'skull_knight', 'bonekit': 'vampire_bat',
      'skeleton': 'skull_knight', 'blizzard_owl': 'vampire_bat', 'skull_knight': 'skull_knight', 'kobold': 'shadow_assassin', 'stone_lizard': 'skull_knight',
      'mummy': 'mummy', 'geodillo': 'ghost_maiden', 'rock_crab': 'skull_knight', 'magma_slime': 'ghost_maiden', 'salamander': 'shadow_assassin',
      'lava_golem': 'skull_knight', 'dark_mage': 'lich', 'gem_slime': 'ghost_maiden', 'crystal_spider': 'shadow_assassin', 'glow_worm': 'vampire_bat',
      'wraith': 'ghost_maiden', 'shadow_assassin': 'shadow_assassin', 'banshee': 'banshee', 'gargoyle': 'skull_knight',
      'bear_cub': 'skull_knight', 'bubbloon': 'ghost_maiden', 'vine_snake': 'shadow_assassin', 'mittenpip': 'shadow_assassin'}
# a slime of the first floors strikes every second: too much with these numbers
SLOWER = {'slime': 3000}
# the bosses have their own
OWN = {'hivebear': {'hp': 620, 'atk': 126, 'def': 180, 'exp': 1900, 'gold': 60},
       'cragtortle': {'hp': 680, 'atk': 128, 'def': 205, 'exp': 2100, 'gold': 70},
       'gearjaw': {'hp': 1710, 'atk': 148, 'def': 198, 'exp': 5000, 'gold': 150},
       'grimoox': {'hp': 700, 'atk': 130, 'def': 185, 'exp': 2100, 'gold': 70}, 'thornveil': {'hp': 760, 'atk': 134, 'def': 195, 'exp': 2300, 'gold': 80},
       'glacibear': {'hp': 760, 'atk': 134, 'def': 190, 'exp': 2300, 'gold': 80}, 'astrowl': {'hp': 820, 'atk': 138, 'def': 190, 'exp': 2500, 'gold': 90},
       'sphinxie': {'hp': 820, 'atk': 138, 'def': 195, 'exp': 2500, 'gold': 90}, 'cragmaul': {'hp': 900, 'atk': 142, 'def': 205, 'exp': 2700, 'gold': 100},
       'slime_king': {'hp': 900, 'atk': 140, 'def': 190, 'exp': 2700, 'gold': 100}, 'chronoknight': {'hp': 980, 'atk': 146, 'def': 210, 'exp': 2900, 'gold': 110}}
# bosses with a record of their own (enemies.json): nobody remembers them, they are new
NEW = {'fire_night', 'faceless_captain', 'young_vorkath', 'the_boy', 'hollow_true'}
# what a weapon learns from one monster, by chapter (levels 11 to 15 need far more: weapon_play.json "levelExp" "more")
WEAPON_EXP = {2: 9, 3: 12, 4: 15, 5: 18}


def mon(name, *party, **more):
    d = {'kind': 'monster:' + name}
    if party:
        d['party'] = list(party)
    d.update(more)
    return d


def item(name):
    return {'kind': 'item:' + name}


def event(name, sprite=None):
    d = {'kind': 'event:' + name}
    if sprite:
        d['look'] = {'sprite': sprite}
    return d


def npc(name):
    return {'kind': 'npc:' + name}


KEY_Y, KEY_B, SPRING = {'kind': 'key:yellow'}, {'kind': 'key:blue'}, item('mana_spring')
RED, BLUE, MP = item('potion_red'), item('potion_blue'), item('potion_mp')
ATK, DEF, DUST, EXP = item('gem_atk'), item('gem_def'), item('mat_star_dust'), item('exp_up')

FLOORS = [
    {'id': 'N01', 'theme': 'wood', 'boss': None, 'door': 'yellow', 'name': ('售票處', 'The Ticket Office'),
     'note': ('塔又立了起來。門口還掛著「皮普與夥伴高塔觀光」的招牌。', 'The tower stands again. "Pip & Co. Tower Tours" still hangs over the door.'),
     'plan': ['v=o-a-o o-g-U',
              '  |   | |    ',
              'k-o C-o-o b-r',
              '|   |     |  ',
              't-o-P-o-c-o H',
              '  |   |     |',
              's-o o-o u-o-o',
              '|   | |   |  ',
              '@-i-o-o-w-o-q'],
     'put': {'i': event('ev_n1_sign'), 'P': npc('pip_later'), 'C': event('ev_n1_cardboard', 'm_gravewarden'),
             't': event('ev_n1_tourist_lady', 'npc_duchess'), 'w': event('ev_n1_tourist_scholar', 'npc_scholar'),
             'k': KEY_Y, 'v': [(-1, -1, ATK), (0, 0, DUST), (-1, 1, BLUE)], 'H': SPRING, 'r': BLUE, 'q': RED,
             's': mon('mossling'), 'a': mon('slime', 'slime'), 'b': mon('bat'), 'c': mon('mossling', 'mossling'), 'g': mon('capling', 'bat'), 'u': mon('bat', 'bat')}},
    {'id': 'N02', 'theme': 'wood', 'boss': 'hivebear', 'door': 'blue', 'name': ('紀念品店', 'The Gift Shop'),
     'note': ('架子上還擺著小小的塔和小小的英雄。', 'Little towers and little heroes still stand on the shelves.'),
     'plan': ['U-G-o-e o-d-o-p',
              '    |   |   |  ',
              'b o-o-o-f-o o-o',
              '| |   |   |   |',
              'o-S-o o-x-o-o-T',
              '|   |   |   |  ',
              'a-o o-m-o k-o-r',
              '  |   |     |  ',
              'o-o-c-o-o-o-o R',
              '|   |   |   | |',
              '@-i-o-n-o o-h=B'],
     'put': {'S': npc('slime_pupil'), 'T': event('ev_n1_tourist_bard', 'npc_bard'), 'i': event('ev_n1_tourist_fisher', 'npc_fisherman'),
             'n': event('ev_n1_drawing_1'), 'k': KEY_B, 'R': [(0, -1, DEF), (0, 1, EXP)], 'B': [(0, 0, DUST), (1, 1, BLUE)],
             'm': RED, 'p': BLUE, 'r': MP, 'G': mon('hivebear'),
             'a': mon('buzzlet'), 'b': mon('sprout_imp'), 'c': mon('slime', 'buzzlet'), 'd': mon('mossling', 'sprout_imp'), 'e': RED,
             'f': mon('sprout_imp', 'buzzlet'), 'h': mon('slime', 'slime', 'slime'), 'x': mon('buzzlet', 'buzzlet')}},
    {'id': 'N03', 'theme': 'castle', 'boss': None, 'door': 'yellow', 'name': ('柱子上的英雄', 'The Hero up the Pillar'),
     'note': ('木板走廊到這裡為止，再過去是真的石牆。', 'The painted boards end here. The walls beyond are real stone.'),
     'plan': ['o-p o-d-o-o-g-U',
              '|   |   |   |  ',
              'o-e-o o-o h-o-o',
              '  |   |     |  ',
              'm-o o-T-o-o o-a',
              '|   |   |   | |',
              'o-b-o o-o-c-o k',
              '|     |   |   |',
              'r o-o-o-f o-o-o',
              '|   |   | |   |',
              'o-n o-x-o-o V=o',
              '|     |     | |',
              '@-i-o-o-s-o o-q'],
     'put': {'T': [(0, -1, npc('tobi_later')), (0, 1, mon('slime', 'slime', 'tartling', events=['ev_n1_tobi_saved']))],
             'n': event('ev_n1_drawing_2'), 'i': RED, 'k': KEY_Y, 'V': [(-1, -1, DUST), (0, 0, ATK), (-1, 1, BLUE)],
             'm': RED, 'r': BLUE, 'p': MP, 'h': SPRING, 'q': RED,
             'a': mon('tartling', 'bat'), 'b': mon('toadstool'), 'c': mon('toadstool', 'tartling'), 'd': mon('bat', 'bat', 'bat'),
             'e': mon('slime', 'bat'), 'f': mon('toadstool', 'toadstool'), 'g': mon('toadstool', 'bat', 'bat'), 's': mon('tartling', 'tartling'), 'x': mon('slime')}},
    {'id': 'N04', 'theme': 'castle', 'boss': 'cragtortle', 'door': 'yellow', 'name': ('畫滿牆的走廊', 'The Drawn Wall'),
     'note': ('牆上有蠟筆的痕跡，一直往上。', 'Crayon lines run along the wall, always upward.'),
     'plan': ['U-G-o-a o-p o-e-o',
              '    |   | |   |  ',
              'o-b-o o-o-o-o k-o',
              '|   |   |   |   |',
              'o-o c-o-o-d-o-o-f',
              '  |   |       |  ',
              'm-o-o-N-o-o-o-o-h',
              '|   |   |   |   |',
              'o-x-o s-o-o-u o-r',
              '  |   |   |   |  ',
              'V=o-o-o w-o-o-o-q',
              '    |   |   |   |',
              'o-@-i-o-o-y-o-o-t'],
     'put': {'N': event('ev_n1_drawing_3'), 'k': KEY_Y, 'V': [(-1, -1, DUST), (-1, 1, DEF), (0, 0, EXP)], 'h': SPRING,
             'i': MP, 'p': BLUE, 'm': RED, 'r': BLUE, 'q': RED, 't': RED, 'G': mon('cragtortle'),
             'a': mon('bear_cub', 'mossling'), 'b': mon('vine_snake', 'vine_snake'), 'c': mon('bubbloon', 'bubbloon'), 'd': mon('bear_cub', 'bear_cub'),
             'e': mon('vine_snake'), 'f': mon('bubbloon', 'mossling', 'mossling'), 's': mon('mossling', 'mossling'), 'u': mon('vine_snake', 'bubbloon'),
             'w': mon('bear_cub'), 'x': mon('bubbloon'), 'y': mon('vine_snake', 'mossling')}},
    {'id': 'N05', 'theme': 'castle', 'boss': 'gearjaw', 'door': 'yellow', 'name': ('哨兵的回憶', "The Sentinel's Memory"),
     'note': ('十年前，你在這樣的一扇門前面打倒過牠。', 'Ten years ago you beat it before a door just like this one.'),
     'plan': ['t U-B-o-o-e-o-m',
              '|     | |   |  ',
              'p-o-o-o-o b-o-r',
              '|   |   |   |  ',
              'o-a-o o-h-o-d-o',
              '  |   |     |  ',
              'o-o-c-o-o-o-o-q',
              '|   |   |   |  ',
              'k-f-o o-g-o o=V',
              '  |   |   |    ',
              'o-@-i-o-o-s-o-o'],
     'put': {'h': SPRING, 'k': KEY_Y, 'V': [(1, -1, DUST), (1, 1, DUST), (0, 0, ATK)], 't': BLUE, 'p': RED, 'm': BLUE, 'r': MP, 'q': RED, 'i': RED,
             'B': mon('gearjaw', events=['ev_n1_boss']),
             'a': mon('mittenpip', 'toadstool'), 'b': mon('bear_cub', 'mittenpip'), 'c': mon('vine_snake', 'vine_snake'), 'd': mon('toadstool', 'toadstool'),
             'e': mon('bear_cub', 'bear_cub'), 'f': mon('mittenpip'), 'g': mon('toadstool', 'vine_snake', 'mittenpip'), 's': mon('mittenpip', 'mittenpip')}},
]

FLOORS += later_floor_plans.floors(sys.modules[__name__])


def things(spec):
    return [(0, 0, spec)] if isinstance(spec, dict) else list(spec)


def build(f, up, down):
    """A plan -> the stage's JSON; raises ValueError when the plan is wrong."""
    plan, fid = f['plan'], f['id']
    w, h = (len(plan[0]) + 1) // 2, (len(plan) + 1) // 2
    for n, line in enumerate(plan):
        if len(line) != 2 * w - 1:
            raise ValueError(f'{fid}: line {n + 1} of the plan has {len(line)} characters, not {2 * w - 1}')
    grid = [['#'] * (w * STEP + 1) for _ in range(h * STEP + 1)]
    door = {'yellow': 'y', 'blue': 'b', 'red': 'r'}[f['door']]
    legend, code, objects = {'@': 'player_start', 'U': 'stairs_up'}, {}, {}
    # (D, U, y, b and r are the game's own letters for the stairs and the doors, whatever a legend says)
    free = [c for c in '123456789ABCEFGHIJKLMNOPQRSTVWXYZacdefghijklmnopqstuvwxz' if c not in '@U' + door]

    def put(x, y, thing):
        key = thing['kind']
        if key not in code:
            code[key] = free.pop(0)
            legend[code[key]] = key
        grid[y][x] = code[key]
        more = {k: v for k, v in thing.items() if k != 'kind'}
        if more:
            objects[f'{x},{y}'] = more

    used = set()
    for r in range(h):
        for c in range(w):
            x0, y0, cell = c * STEP + 1, r * STEP + 1, plan[2 * r][2 * c]
            for y in range(y0, y0 + CELL):
                for x in range(x0, x0 + CELL):
                    grid[y][x] = '.'
            if c + 1 < w and (way := plan[2 * r][2 * c + 1]) != ' ':
                for y in range(y0, y0 + CELL):
                    grid[y][x0 + CELL] = {'-': '.', '=': door}[way]
            if r + 1 < h and (way := plan[2 * r + 1][2 * c]) != ' ':
                for x in range(x0, x0 + CELL):
                    grid[y0 + CELL][x] = {'|': '.', ':': door}[way]
            if cell in '@U':
                grid[y0 + 1][x0 + 1] = cell
            elif cell != 'o':
                used.add(cell)
                for dx, dy, thing in things(f['put'][cell]):
                    put(x0 + 1 + dx, y0 + 1 + dy, thing)
    if used != set(f['put']):
        raise ValueError(f'{fid}: put but not in the plan: {sorted(set(f["put"]) - used)}')
    if any(door in row for row in grid):
        legend[door] = 'door:' + f['door']
    here = sorted({v[8:] for v in legend.values() if v.startswith('monster:')} | {p for o in objects.values() for p in o.get('party', [])})
    stage = {'id': fid, 'name': {'zh_TW': f['name'][0], 'en': f['name'][1]}, 'subtitle': fid, 'index': int(fid[1:]), 'dungeon': int(fid[1:])}
    if f['boss']:
        stage['boss'] = f['boss']
    def echo(m):
        e = dict(OWN[m]) if m in OWN else {'as': AS[m], **({'atk_interval_ms': SLOWER[m]} if m in SLOWER else {})}
        chapter = (int(fid[1:]) + 4) // 5
        if chapter in WEAPON_EXP:
            e['weaponExp'] = WEAPON_EXP[chapter] * (3 if m in OWN else 1)
        return e

    stage.update({'width': len(grid[0]), 'height': len(grid), 'legend': legend, 'story_note': {'zh_TW': f['note'][0], 'en': f['note'][1]},
                  'connect': {'up': up, 'down': down}, 'theme': f['theme'],
                  'echoes': {m: echo(m) for m in here if m not in NEW},
                  'objects': objects, 'tiles': [''.join(row) for row in grid]})
    return stage


def problems(s):
    """What is wrong with a floor (also one the stage editor has changed)."""
    t, fid, out = s['tiles'], s['id'], []
    legend = {k: v for k, v in s['legend'].items() if v not in ('wall', 'floor')}
    H, W = len(t), len(t[0])
    own = {'D': 'stairs_down', 'U': 'stairs_up', 'y': 'door:yellow', 'b': 'door:blue', 'r': 'door:red'}
    out += [f'{fid}: the letter {k} is the game\'s own ({own[k]}), here it is {v}' for k, v in legend.items() if own.get(k, v) != v]
    solid = lambda x, y: t[y][x] == '#'
    for y in range(H):
        for x in range(W):
            if not solid(x, y) and not any(all(0 <= a < W and 0 <= b < H and not solid(a, b) for b in range(y0, y0 + 3) for a in range(x0, x0 + 3))
                                           for y0 in range(y - 2, y + 1) for x0 in range(x - 2, x + 1)):
                out.append(f'{fid}: the way at {x},{y} is less than 3 wide')
    start = [(x, y) for y in range(H) for x in range(W) if t[y][x] == '@']
    if len(start) != 1:
        return out + [f'{fid}: {len(start)} starts']

    def reach(doors):
        seen, todo = set(start), list(start)
        while todo:
            x, y = todo.pop()
            for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if (a, b) in seen or solid(a, b) or (not doors and legend.get(t[b][a], '').startswith('door:')):
                    continue
                seen.add((a, b))
                todo.append((a, b))
        return seen

    before, everything = reach(False), reach(True)
    has = lambda kind, where: any(legend.get(t[y][x]) == kind for x, y in where)
    lost = [(x, y) for y in range(H) for x in range(W) if not solid(x, y) and (x, y) not in everything]
    if lost:
        out.append(f'{fid}: {len(lost)} tiles cannot be reached, the first {lost[0][0]},{lost[0][1]}')
    if not has('stairs_up', before):
        out.append(f'{fid}: the stairs are behind a door')
    for v in legend.values():
        if v.startswith('door:') and not has('key:' + v[5:], before):
            out.append(f'{fid}: no {v[5:]} key before its door')
    return out


def main():
    check, force, bad = '--check' in sys.argv, '--force' in sys.argv, []
    for n, f in enumerate(FLOORS):
        ids = [x['id'] for x in FLOORS]
        path = os.path.join(OUT, f['id'] + '.json')
        try:
            stage = build(f, ids[n + 1] if n + 1 < len(ids) else f'N{n + 2:02d}',   # (the last one's stairs too: the way out)
                          ids[n - 1] if n else None)
        except (ValueError, KeyError) as e:
            bad.append(f'{f["id"]}: {e}')
            continue
        bad += problems(stage)
        there = os.path.exists(path)
        if there and not force:
            with open(path, encoding='utf8') as fh:
                bad += [p + ' (the file)' for p in problems(json.load(fh))]
        if check or bad or (there and not force):
            continue
        with open(path, 'w', encoding='utf8', newline='\n') as fh:
            json.dump(stage, fh, ensure_ascii=False, indent=2)
            fh.write('\n')
        print('wrote', os.path.relpath(path, ROOT), f'{stage["width"]} x {stage["height"]}')
    for b in bad:
        print(b)
    print('the plans are wrong' if bad else 'the floors are right')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
