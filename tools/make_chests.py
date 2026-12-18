"""make_chests.py -- the tower's locked chests (the owner, 2026-12-18; docs/gameplay/14 §5 Q32).

On every fifth floor (F05, F10, ... F70) a chest appears after the floor's boss is beaten. This writes:
  assets/data/chests.json             the five chest levels (a key and items each), and each chest: its floor, its tile,
                                      what kind of spot it is in, its level (gold: floor x goldPerFloor)
  assets/data/events/pool_chests.json one event a chest, "Level<n>MonsterBossDiedEvent": trigger "monsterDied", no
                                      condition, its action "revealChest" (the hint sound, the dialog saying where)
  the floor's stage file              the boss's object ("objects" "x,y") links that event ("events"): it runs once the
                                      battle that beat the boss is left and the boss is off the map

The boss: the floor's monster whose enemies.json "bossTier" is "stage" or "final"; a floor with none (F40-F65 today)
uses its strongest monster by HP (the first of them beaten). The tile: plain floor away from the stairs whose blocking
leaves every other tile in reach (the chest never closes a way through): a dead end first, then a room's corner, the
one furthest from the boss. Run it again after a floor changes; a chest that
already has its own "keys" or "gold" keeps them.

    python tools/make_chests.py          write both files and the links
    python tools/make_chests.py --check  only say what it would write
"""
import json
import os
import sys
from collections import deque

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, 'assets', 'data')
CHESTS = os.path.join(DATA, 'chests.json')
POOL = os.path.join(DATA, 'events', 'pool_chests.json')
EVERY = 5
# The chest levels (the owner, 2026-12-18): five, each with its own store key and its own items besides the gold; the
# floors split in five runs (F05-F15 bronze ... F65-F70 diamond). chests.json's "levels", once there, are kept: tune them there.
LEVELS = [
    {'level': 1, 'name': 'chest.level_bronze', 'key': 'chest_key_bronze', 'color': [0.55, 0.25, 0.07],
     'items': [{'item': 'potion_blue', 'count': 3}]},
    {'level': 2, 'name': 'chest.level_iron', 'key': 'chest_key_iron', 'color': [0.22, 0.24, 0.27],
     'items': [{'item': 'gem_def', 'count': 2}]},
    {'level': 3, 'name': 'chest.level_silver', 'key': 'chest_key_silver', 'color': [0.70, 0.72, 0.78],
     'items': [{'item': 'gem_atk', 'count': 2}]},
    {'level': 4, 'name': 'chest.level_gold', 'key': 'chest_key_gold', 'color': [0.80, 0.52, 0.10],
     'items': [{'item': 'exp_up', 'count': 3}]},
    {'level': 5, 'name': 'chest.level_diamond', 'key': 'chest_key_diamond', 'color': [0.45, 0.85, 1.00],
     'items': [{'item': 'gem_atk', 'count': 2}, {'item': 'gem_def', 'count': 2}, {'item': 'exp_up', 'count': 2}]},
]
SOUND = 'sfx.wand_hint'
BOSS_TIERS = ('stage', 'final')


def f_Read(l_strPath):
    with open(l_strPath, encoding='utf-8') as l_f:
        return json.load(l_f)


def f_Write(l_strPath, l_j):
    with open(l_strPath, 'w', encoding='utf-8', newline='\n') as l_f:
        json.dump(l_j, l_f, ensure_ascii=False, indent=2)
        l_f.write('\n')


def f_LinkBoss(l_strPath, l_iBx, l_iBy, l_strEvent, l_bWrite):
    """The boss's object on its stage file links the event (and no other floor object links it). The file keeps its own
    form (indent 2, its line endings); one that would not round-trip is left alone and said."""
    with open(l_strPath, encoding='utf-8', newline='') as l_f:
        l_strRaw = l_f.read()
    l_strNl = '\r\n' if '\r\n' in l_strRaw else '\n'
    l_j = json.loads(l_strRaw)
    if json.dumps(l_j, ensure_ascii=False, indent=2) + '\n' != l_strRaw.replace('\r\n', '\n'):
        print('  %s: not in the usual form; link %s to %d,%d by hand' % (l_strPath, l_strEvent, l_iBx, l_iBy))
        return False
    l_jObjs = l_j.setdefault('objects', {})
    for l_jO in l_jObjs.values():
        if isinstance(l_jO, dict) and l_strEvent in l_jO.get('events', []):
            l_jO['events'] = [l_s for l_s in l_jO['events'] if l_s != l_strEvent]
            if not l_jO['events']:
                del l_jO['events']
    l_jO = l_jObjs.setdefault('%d,%d' % (l_iBx, l_iBy), {})
    l_jO['events'] = l_jO.get('events', []) + [l_strEvent]
    l_strOut = (json.dumps(l_j, ensure_ascii=False, indent=2) + '\n').replace('\n', l_strNl)
    if l_strOut != l_strRaw and l_bWrite:
        with open(l_strPath, 'w', encoding='utf-8', newline='') as l_f:
            l_f.write(l_strOut)
    return True


def f_Boss(l_jStage, l_jEnemies):
    """(monster id, x, y): the floor's boss, else its strongest monster by HP."""
    l_vAll = []
    for l_iY, l_strRow in enumerate(l_jStage['tiles']):
        for l_iX, l_cC in enumerate(l_strRow):
            l_strKind = l_jStage['legend'].get(l_cC, '')
            if l_strKind.startswith('monster:'):
                l_strId = l_strKind[len('monster:'):]
                l_jM = l_jEnemies.get(l_strId, {})
                if isinstance(l_jM, dict):
                    l_vAll.append((l_strId, l_iX, l_iY, l_jM))
    l_vBoss = [l_t for l_t in l_vAll if l_t[3].get('bossTier') in BOSS_TIERS]
    l_vPick = l_vBoss or sorted(l_vAll, key=lambda l_t: (-l_t[3].get('hp', 0), l_t[2], l_t[1]))
    if not l_vPick:
        return None
    l_t = l_vPick[0]
    return l_t[0], l_t[1], l_t[2], bool(l_vBoss)


def f_Tile(l_jStage, l_iBx, l_iBy):
    """A dead end of plain floor, reachable, furthest (by steps) from the boss; else any plain floor tile furthest."""
    l_vTiles = l_jStage['tiles']
    l_iH, l_iW = len(l_vTiles), max(len(l_strR) for l_strR in l_vTiles)

    def f_At(l_iX, l_iY):
        if 0 <= l_iY < l_iH and 0 <= l_iX < len(l_vTiles[l_iY]):
            return l_vTiles[l_iY][l_iX]
        return '#'

    def f_Open(l_iX, l_iY):
        return f_At(l_iX, l_iY) != '#'

    l_mapDist = {(l_iBx, l_iBy): 0}
    l_q = deque([(l_iBx, l_iBy)])
    while l_q:
        l_iX, l_iY = l_q.popleft()
        for l_iDx, l_iDy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            l_t = (l_iX + l_iDx, l_iY + l_iDy)
            if l_t not in l_mapDist and f_Open(*l_t):
                l_mapDist[l_t] = l_mapDist[(l_iX, l_iY)] + 1
                l_q.append(l_t)
    l_setNearStairs = set()
    for l_iY in range(l_iH):
        for l_iX in range(l_iW):
            if l_jStage['legend'].get(f_At(l_iX, l_iY), '').startswith(('stairs', 'player_start')):
                for l_iDx in (-1, 0, 1):
                    for l_iDy in (-1, 0, 1):
                        l_setNearStairs.add((l_iX + l_iDx, l_iY + l_iDy))
    l_iOpen = len(l_mapDist)

    def f_Splits(l_tBlock):   # blocking this tile leaves part of the floor out of reach
        l_tStart = next(l_t for l_t in l_mapDist if l_t != l_tBlock)
        l_setSeen = {l_tStart}
        l_q2 = deque([l_tStart])
        while l_q2:
            l_iX, l_iY = l_q2.popleft()
            for l_iDx, l_iDy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                l_t = (l_iX + l_iDx, l_iY + l_iDy)
                if l_t != l_tBlock and l_t not in l_setSeen and f_Open(*l_t):
                    l_setSeen.add(l_t)
                    l_q2.append(l_t)
        return len(l_setSeen) < l_iOpen - 1

    l_vCand = []
    for (l_iX, l_iY), l_iD in l_mapDist.items():
        if f_At(l_iX, l_iY) != '.' or (l_iX, l_iY) in l_setNearStairs:
            continue
        l_vOpen = [(l_iDx, l_iDy) for l_iDx, l_iDy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if f_Open(l_iX + l_iDx, l_iY + l_iDy)]
        l_bCorner = len(l_vOpen) == 2 and l_vOpen[0][0] != -l_vOpen[1][0] and l_vOpen[0][1] != -l_vOpen[1][1]
        l_iRank = 2 if len(l_vOpen) == 1 else 1 if l_bCorner else 0   # a dead end, a corner, any other tile
        l_vCand.append((l_iRank, l_iD, -l_iY, -l_iX))
    for l_iRank, l_iD, l_iNy, l_iNx in sorted(l_vCand, reverse=True):
        if not f_Splits((-l_iNx, -l_iNy)):
            return -l_iNx, -l_iNy, ('deadEnd', 'corner', 'openFloor')[2 - l_iRank]
    return None


def main():
    l_bCheck = '--check' in sys.argv
    l_jEnemies = f_Read(os.path.join(DATA, 'enemies.json'))
    l_jIndex = f_Read(os.path.join(DATA, 'events', 'floor_index.json'))['floors']
    l_jOld = f_Read(CHESTS) if os.path.exists(CHESTS) else {}
    l_jOldChests = l_jOld.get('chests', {})
    l_jChests = {}
    l_vLevels = l_jOld.get('levels') or LEVELS
    l_vEvents = []
    l_iN = EVERY
    while 'F%02d' % l_iN in l_jIndex:
        l_strFloor = 'F%02d' % l_iN
        l_jStage = f_Read(os.path.join(DATA, l_jIndex[l_strFloor]['map']))
        l_tBoss = f_Boss(l_jStage, l_jEnemies)
        if not l_tBoss:
            print('%s: no monster, no chest' % l_strFloor)
            l_iN += EVERY
            continue
        l_strBoss, l_iBx, l_iBy, l_bIsBoss = l_tBoss
        l_tTile = f_Tile(l_jStage, l_iBx, l_iBy)
        if not l_tTile:
            print('%s: no free tile, no chest' % l_strFloor)
            l_iN += EVERY
            continue
        l_iX, l_iY, l_strWhere = l_tTile
        l_strId = 'chest_f%02d' % l_iN
        l_strEvent = 'Level%dMonsterBossDiedEvent' % l_iN
        l_iLevel = min(len(l_vLevels), 1 + (l_iN // EVERY - 1) // 3)   # 3 chest floors a level, the last level takes the rest
        l_jC = {'floor': l_strFloor, 'at': [l_iX, l_iY], 'spot': l_strWhere, 'level': l_iLevel}
        l_jWas = l_jOldChests.get(l_strId, {})
        for l_strK in ('keys', 'gold'):   # a chest's own keys (a special key from the tower) or gold stay
            if l_strK in l_jWas and l_jWas[l_strK] != ['chest_key']:
                l_jC[l_strK] = l_jWas[l_strK]
        l_jC['_by'] = '%s %s at %d,%d (%s)' % ('boss' if l_bIsBoss else 'strongest monster (no boss)', l_strBoss, l_iBx, l_iBy, l_strEvent)
        l_jChests[l_strId] = l_jC
        l_vEvents.append({
            'eventId': l_strEvent,
            'kind': '打倒指定怪獸',
            'title': 'chest.event_title',
            'desc': 'chest.event_desc',
            'trigger': {'on': 'monsterDied'},
            'actions': [{'type': 'revealChest', 'chest': l_strId}],
            'inLog': False,
        })
        f_LinkBoss(os.path.join(DATA, l_jIndex[l_strFloor]['map']), l_iBx, l_iBy, l_strEvent, not l_bCheck)
        print('%s: %s (%s) %s -> chest at %d,%d (%s)' % (l_strFloor, l_strBoss, 'boss' if l_bIsBoss else 'strongest', l_strEvent, l_iX, l_iY, l_strWhere))
        l_iN += EVERY
    l_jOut = {
        '_comment': 'Written by tools/make_chests.py (docs/gameplay/14 §5 Q32). A chest appears when its event '
                    '(events/pool_chests.json, trigger "monsterDied", linked to the boss) runs, and opens with one of its "keys" (taken). '
                    'Gold: its own "gold", else the floor number x goldPerFloor.',
        'goldPerFloor': l_jOld.get('goldPerFloor', 100),
        'sound': l_jOld.get('sound', SOUND),
        'levels': l_vLevels,
        'chests': l_jChests,
    }
    l_jPool = {
        '_comment': 'Written by tools/make_chests.py: the events that reveal the chests of data/chests.json.',
        'events': l_vEvents,
    }
    if l_bCheck:
        print('(--check: nothing written)')
        return 0
    f_Write(CHESTS, l_jOut)
    f_Write(POOL, l_jPool)
    print('wrote %d chests: %s, %s' % (len(l_jChests), os.path.relpath(CHESTS, ROOT), os.path.relpath(POOL, ROOT)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
