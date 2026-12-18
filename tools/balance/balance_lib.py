"""balance_lib.py -- shared by tools/balance/*.py (docs/gameplay/34 §2): the DQ3 HD-2D monsters, our tower's monsters in
order, the rank-to-rank mapping, the hero's level table and the smooth-run calculator.

Only DQ3's numbers are used (HP, ATK, DEF, EXP, gold): our monsters, names and art stay our own (DQReference/README.md).
"""
import csv
import json
import math
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = os.path.join(ROOT, 'assets', 'data')
REF = os.path.join(ROOT, 'DQReference')
HERE = os.path.dirname(os.path.abspath(__file__))
GAME = 'Dragon Quest III HD-2D Remake'
BOSS_CAT = 'Dragon Quest III HD-2D Remake bosses'

sys.path.insert(0, os.path.join(ROOT, 'tools'))
import make_monster_sheet as SHEET   # noqa: E402  (the floors and their monsters, as the monster pages read them)


def f_LoadJson(l_strPath):
    with open(l_strPath, encoding='utf-8') as l_oF:
        return json.load(l_oF)


def f_Model():
    return f_LoadJson(os.path.join(HERE, 'model.json'))


# ---------------------------------------------------------------- DQ3 HD-2D
def f_Dq3():
    """Every HD-2D row: {no, name, kanji, hp, mp, atk, def, agi, exp, gold, family, loc, boss, file}, in the game's order."""
    l_vOut, l_setSeen = [], set()
    with open(os.path.join(REF, 'index.csv'), encoding='utf-8-sig') as l_oF:
        for l_jR in csv.DictReader(l_oF):
            if l_jR['game'] != GAME or l_jR['file'] in l_setSeen:
                continue
            l_setSeen.add(l_jR['file'])
            l_jM = f_LoadJson(os.path.join(REF, l_jR['file']))
            l_bBoss = BOSS_CAT in l_jM.get('categories', [])
            for l_jG in l_jM['games']:
                if l_jG['game'] != GAME:
                    continue
                l_strNo = re.sub(r'\D', '', str(l_jG.get('bestiaryNumber', '')))
                l_vOut.append({'no': int(l_strNo) if l_strNo else 9999, 'name': l_jG.get('name', l_jM['name']),
                               'kanji': l_jG.get('kanji', l_jM.get('kanji', '')), 'hp': l_jG.get('hp'), 'mp': l_jG.get('mp'),
                               'atk': l_jG.get('attack'), 'def': l_jG.get('defense'), 'agi': l_jG.get('agility'),
                               'exp': l_jG.get('exp'), 'gold': l_jG.get('gold'), 'family': l_jG.get('family', ''),
                               'loc': l_jG.get('locations', ''), 'boss': l_bBoss, 'file': l_jR['file'],
                               'source': l_jM.get('source', '')})
    l_vOut.sort(key=lambda l_j: (l_j['no'], l_j['exp'] or 0))
    return l_vOut


def f_OffCurve(l_j):
    """A row left off the curve, and why: the metal family (tiny HP, huge EXP: a reward, not a step of strength), a boss
    that gives no EXP (an optional superboss)."""
    if 'Metal' in (l_j['family'] or ''):
        return 'metal'
    if l_j['boss'] and not l_j['exp']:
        return 'no EXP'
    return ''


def f_Strength(l_j, l_jW=None):
    """How strong a DQ3 row is: HP^w x ATK^w x DEF^w x AGI^w (model.json mapping.strength; HP counts most)."""
    l_jW = l_jW or f_Model()['mapping']['strength']
    return math.exp(sum(l_fW * math.log(max(1.0, float(l_j[l_k] or 1))) for l_k, l_fW in l_jW.items()))


def f_Dq3Ranked():
    """(normal monsters weakest to strongest, bosses weakest to strongest), both by f_Strength (the owner, 2026-12-18:
    HP first, the other stats add to it; before, normal by EXP and bosses by ATK), off-curve rows left out."""
    l_jW = f_Model()['mapping']['strength']
    l_vAll = [l_j for l_j in f_Dq3() if not f_OffCurve(l_j)]
    l_vN = sorted([l_j for l_j in l_vAll if not l_j['boss']], key=lambda l_j: (f_Strength(l_j, l_jW), l_j['no']))
    l_vB = sorted([l_j for l_j in l_vAll if l_j['boss']], key=lambda l_j: (f_Strength(l_j, l_jW), l_j['no']))
    return l_vN, l_vB


# ---------------------------------------------------------------- our tower
def f_Tower():
    """The floors in order and each monster's first floor: (floors, rows, order of normal ids, order of boss ids, roles)."""
    l_jCh, l_vFloors, l_vRows = SHEET.f_Floors()
    l_jE = SHEET.ENEMIES
    l_mapFirst = {}
    l_mapFloorN = {l_j['id']: l_j['n'] for l_j in l_vFloors}
    for l_jR in l_vRows:
        l_iN = l_mapFloorN[l_jR['f']]
        if l_jR['m'] not in l_mapFirst or l_iN < l_mapFirst[l_jR['m']]:
            l_mapFirst[l_jR['m']] = l_iN
    l_mapRole = {}
    for l_strId in l_mapFirst:
        l_jM = l_jE.get(l_strId)
        if not isinstance(l_jM, dict):
            l_mapRole[l_strId] = 'missing'
        elif l_jM.get('behavior'):
            l_mapRole[l_strId] = 'special'   # the loot runner and the like: its own numbers, not on the curve
        elif l_jM.get('bossTier') or l_jM.get('boss') or l_strId in SHEET.CHAPTER_BOSSES:
            l_mapRole[l_strId] = 'boss'
        else:
            l_mapRole[l_strId] = 'normal'
    def f_Key(l_strId):   # by first floor, then by weapon EXP (a field the curve never changes, so the order holds)
        l_jM = l_jE.get(l_strId, {})
        return (l_mapFirst[l_strId], l_jM.get('weaponExp', 0) or 0, l_strId)
    l_vNormal = sorted([k for k, v in l_mapRole.items() if v == 'normal'], key=f_Key)
    l_vBoss = sorted([k for k, v in l_mapRole.items() if v == 'boss'], key=f_Key)
    return {'chapters': l_jCh, 'floors': l_vFloors, 'rows': l_vRows, 'first': l_mapFirst, 'role': l_mapRole,
            'normal': l_vNormal, 'boss': l_vBoss}


# ---------------------------------------------------------------- the mapping
def f_Lerp(l_fA, l_fB, l_fT, l_bLog):
    if l_bLog and l_fA > 0 and l_fB > 0:
        return math.exp(math.log(l_fA) + (math.log(l_fB) - math.log(l_fA)) * l_fT)
    return l_fA + (l_fB - l_fA) * l_fT


def f_AtRank(l_vRef, l_fPos):
    """DQ3's numbers at a place 0..1 along l_vRef, between the two rows around it (HP, ATK, DEF, EXP, gold on a log scale)."""
    if len(l_vRef) == 1:
        l_jA = l_jB = l_vRef[0]
        l_fT = 0.0
    else:
        l_fX = l_fPos * (len(l_vRef) - 1)
        l_i = min(int(l_fX), len(l_vRef) - 2)
        l_jA, l_jB, l_fT = l_vRef[l_i], l_vRef[l_i + 1], l_fX - l_i
    l_jOut = {'from': [l_jA['name'], l_jB['name']] if l_jA is not l_jB else [l_jA['name']], 't': round(l_fT, 2)}
    for l_k in ('hp', 'atk', 'def', 'exp', 'gold', 'agi'):
        l_fV = f_Lerp(float(l_jA[l_k] or 0), float(l_jB[l_k] or 0), l_fT, True)
        l_jOut[l_k] = max(1, int(round(l_fV))) if l_k != 'gold' else int(round(l_fV))
    return l_jOut


def f_Mapping():
    """Each of our monsters on the curve: {id: {role, floor, hp, atk, def, exp, gold, from}}; gold scaled to keep the
    economy (model.json mapping.goldScale)."""
    l_oT = f_Tower()
    l_vN, l_vB = f_Dq3Ranked()
    l_mapOut = {}
    l_vOurs = l_oT['normal']
    for l_i, l_strId in enumerate(l_vOurs):
        l_jV = f_AtRank(l_vN, l_i / max(1, len(l_vOurs) - 1))
        l_jV.update({'role': 'normal', 'floor': l_oT['first'][l_strId], 'rank': l_i + 1})
        l_mapOut[l_strId] = l_jV
    # the bosses: each DQ3 boss belongs where the normal monsters reach its ATK; it is placed on that floor of ours
    def f_FloorAtAtk(l_fAtk):
        for l_i, l_strId in enumerate(l_vOurs):
            if l_mapOut[l_strId]['atk'] >= l_fAtk:
                return float(l_oT['first'][l_strId])
        return float(l_oT['first'][l_vOurs[-1]])
    l_vHome = sorted([(f_FloorAtAtk(l_j['atk']), l_j) for l_j in l_vB], key=lambda l_x: (l_x[0], f_Strength(l_x[1])))
    def f_NormalAt(l_fFloor):   # the normal curve's numbers at a floor (the mean of those first met there or nearest)
        l_vNear = sorted(l_vOurs, key=lambda k: abs(l_oT['first'][k] - l_fFloor))[:3]
        return {k: sum(l_mapOut[m][k] for m in l_vNear) / len(l_vNear) for k in ('hp', 'atk', 'def', 'exp', 'gold')}
    for l_i, l_strId in enumerate(l_oT['boss']):
        l_fF = float(l_oT['first'][l_strId])
        l_vBefore = [l_x for l_x in l_vHome if l_x[0] <= l_fF]
        l_vAfter = [l_x for l_x in l_vHome if l_x[0] > l_fF]
        if not l_vBefore:   # before DQ3's first boss: that boss, scaled down as the normal curve is
            l_fHome, l_jB = l_vAfter[0]
            l_jHere, l_jThere = f_NormalAt(l_fF), f_NormalAt(l_fHome)
            l_jV = {k: max(1, int(round(float(l_jB[k] or 0) * l_jHere[k] / max(1e-9, l_jThere[k])))) for k in ('hp', 'atk', 'def', 'exp', 'gold', 'agi') if k != 'agi'}
            l_jV.update({'agi': l_jB['agi'], 'from': [l_jB['name'] + ' (scaled to F%02d)' % int(l_fF)], 't': 0.0})
        else:
            l_fA, l_jA = l_vBefore[-1]
            l_fB, l_jB = l_vAfter[0] if l_vAfter else l_vBefore[-1]
            l_fT = 0.0 if l_fB == l_fA else (l_fF - l_fA) / (l_fB - l_fA)
            l_jV = f_AtRank([l_jA, l_jB], l_fT) if l_jA is not l_jB else f_AtRank([l_jA], 0.0)
        l_jV.update({'role': 'boss', 'floor': int(l_fF), 'rank': l_i + 1})
        l_mapOut[l_strId] = l_jV
    # gold: DQ3's shape, our economy's size
    l_fScale = f_Model()['mapping']['goldScale']
    for v in l_mapOut.values():
        v['goldDq3'] = v['gold']
        v['gold'] = max(1, int(round(v['gold'] * l_fScale))) if v['gold'] > 0 else 0
    for k, v in l_mapOut.items():   # its attack clock stays ours (the attack beat's pace), for the calculator
        v['interval'] = SHEET.ENEMIES[k].get('atk_interval_ms', 4000)
    return l_mapOut, l_oT, l_fScale


# ---------------------------------------------------------------- the climb: who is fought where
def f_Encounters(l_oT, l_mapStats, l_jModel):
    """Per floor in order: [(monster id, count)]. A floor with no map: its random mix, randomFloorFights spread over it."""
    l_iRand = l_jModel['walk']['randomFloorFights']
    l_mapBy = {}
    for l_jR in l_oT['rows']:
        l_mapBy.setdefault(l_jR['f'], []).append(l_jR)
    l_vOut = []
    for l_jF in sorted(l_oT['floors'], key=lambda l_j: l_j['n']):
        l_vR = [l_j for l_j in l_mapBy.get(l_jF['id'], []) if l_j['m'] in l_mapStats]
        l_vRand = [l_j for l_j in l_vR if l_j.get('n') is None]
        l_vFix = [(l_j['m'], l_j['n']) for l_j in l_vR if l_j.get('n') is not None]
        if l_vRand:
            l_iEach = max(1, round(l_iRand / len(l_vRand)))
            l_vFix += [(l_j['m'], l_iEach if not l_j.get('floorBoss') else 1) for l_j in l_vRand]
        l_vOut.append((l_jF, l_vFix))
    return l_vOut


# ---------------------------------------------------------------- one fight, by formula
def f_Dmg(l_fAtk, l_fDef):
    """battle.json damageFormula, expected value: ATK / 2 - DEF / 4, under 1 -> 0 or 1 (0.5 on average)."""
    l_f = l_fAtk / 2.0 - l_fDef / 4.0
    return l_f if l_f >= 1 else 0.5


def f_Fight(l_jHero, l_jFoe, l_fSuccess, l_jModel):
    """A smooth fight of the hero against one monster: {hits, ms, hpLoss}."""
    l_jH, l_jF = l_jModel['hero'], l_jModel['foe']
    l_fMul = l_fSuccess + (1 - l_fSuccess) * l_jH['missMul']
    l_fHit = max(0.5, f_Dmg(l_jHero['atk'], l_jFoe['def']) * l_fMul)
    l_iHits = max(1, math.ceil(l_jFoe['hp'] / l_fHit))
    l_fMs = l_iHits * l_jH['cycleMs']
    l_fFoeHits = l_fMs / l_jFoe.get('interval', l_jF['defaultIntervalMs'])
    l_fTaken = f_Dmg(l_jFoe['atk'], l_jHero['def']) * (l_fSuccess * l_jF['guardMul'] + (1 - l_fSuccess))
    return {'hits': l_iHits, 'ms': l_fMs + l_jModel['fight']['overheadMs'], 'hpLoss': l_fFoeHits * l_fTaken,
            'foeHits': l_fFoeHits}


# ---------------------------------------------------------------- the hero's level table
def f_TargetLevel(l_iFloor, l_iFloors, l_jT):
    return 1 + (l_jT['levelEnd'] - 1) * (l_iFloor / float(l_iFloors)) ** l_jT['levelPower']


def f_AttrBonus(l_iLv, l_jModel):
    """What the attributes add at a level (STR -> ATK, VIT -> max HP), each +1 a level and the level's points spread
    evenly (stats.json levelUp.points: 3 from Lv 2, 4 from Lv 20, 5 from Lv 50)."""
    l_fPts = 0.0
    for l_i in range(2, l_iLv + 1):
        l_fPts += 3 if l_i < 20 else 4 if l_i < 50 else 5
    l_fEach = (l_iLv - 1) + l_fPts / l_jModel['hero']['pointsSpread']
    return {'atk': l_fEach * 1.0, 'maxhp': l_fEach * 3.0}


def f_LevelTable(l_mapStats, l_oT, l_jModel, l_iMaxLv=99):
    """The level table (stats.json levelUp.table): EXP to the next level so the hero reaches the target level by the end
    of each floor of a smooth run; and the hero's ATK / DEF / max HP at each level from the monsters he meets then:
    hitsToKill attacks for a normal monster of the floor, hitShare of his HP a hit (by the design player)."""
    l_jT = l_jModel['targets']
    l_fP = next(l_j['success'] for l_j in l_jModel['profiles'] if l_j['id'] == l_jModel['designProfile'])
    l_vEnc = f_Encounters(l_oT, l_mapStats, l_jModel)
    l_iFloors = len(l_vEnc)
    # 1. EXP: the cumulative EXP of a smooth run at the end of each floor -> the EXP to reach each target level
    l_vPts = [(1.0, 0.0)]
    l_fCum = 0.0
    for l_i, (l_jF, l_vM) in enumerate(l_vEnc):
        l_fCum += sum(l_mapStats[m]['exp'] * n for m, n in l_vM)
        l_vPts.append((f_TargetLevel(l_i + 1, l_iFloors, l_jT), l_fCum))
    def f_CumAt(l_fLv):   # EXP to reach level l_fLv, interpolated (past the end: the last slope, growing)
        for (l_fA, l_fEa), (l_fB, l_fEb) in zip(l_vPts, l_vPts[1:]):
            if l_fA <= l_fLv <= l_fB:
                return l_fEa + (l_fEb - l_fEa) * (l_fLv - l_fA) / max(1e-9, l_fB - l_fA)
        (l_fA, l_fEa), (l_fB, l_fEb) = l_vPts[-2], l_vPts[-1]
        l_fSlope = (l_fEb - l_fEa) / max(1e-9, l_fB - l_fA)
        return l_fEb + l_fSlope * (l_fLv - l_fB) * (1 + 0.05 * (l_fLv - l_fB))
    l_vNext = []
    for l_iLv in range(1, l_iMaxLv):
        l_vNext.append(max(1, int(round(f_CumAt(l_iLv + 1) - f_CumAt(l_iLv)))))
    for l_i in range(1, len(l_vNext)):   # never less than the level before
        l_vNext[l_i] = max(l_vNext[l_i], l_vNext[l_i - 1])
    # 2. the monsters the hero meets at each level: the normals of the floor where the target level is reached
    def f_FloorOf(l_iLv):
        for l_i in range(l_iFloors):
            if f_TargetLevel(l_i + 1, l_iFloors, l_jT) >= l_iLv:
                return l_i
        return l_iFloors - 1
    def f_FoesAt(l_iFloorIdx):
        """The monsters met around then (this floor and the next: he is on his way up), bosses too."""
        l_vM = []
        for l_iD in (0, 1):
            if l_iFloorIdx + l_iD < l_iFloors:
                l_vM += [l_mapStats[m] for m, n in l_vEnc[l_iFloorIdx + l_iD][1]]
        return l_vM or None
    def f_Pct(l_vV, l_fQ):
        l_vS = sorted(l_vV)
        return l_vS[min(len(l_vS) - 1, int(l_fQ * (len(l_vS) - 1) + 0.5))]
    l_fMul = l_fP + (1 - l_fP) * l_jModel['hero']['missMul']
    l_fTaken = l_fP * l_jModel['foe']['guardMul'] + (1 - l_fP)
    l_vRows, l_jLast = [], None
    for l_iLv in range(1, l_iMaxLv + 1):
        l_vFoes = f_FoesAt(f_FloorOf(l_iLv)) or l_jLast
        l_jLast = l_vFoes
        l_jAttr = f_AttrBonus(l_iLv, l_jModel)
        # ATK: hitsToKill attacks of the design player kill a monster met then (bossHitsToKill a boss); the hard ones
        # (atkPercentile of what each needs) set it, so a monster with a thick hide does not take a hundred attacks
        l_vNeed = [2 * (l_j['hp'] / ((l_jT['bossHitsToKill'] if l_j['role'] == 'boss' else l_jT['hitsToKill']) * l_fMul) + l_j['def'] / 4.0)
                   for l_j in l_vFoes]
        l_fAtk = f_Pct(l_vNeed, l_jT['atkPercentile'])
        # DEF: defRatio of a hard-hitting monster's ATK (0.9: a hit is ATK / 2 - 0.225 ATK, about a quarter of its ATK)
        l_fFoeAtk = f_Pct([l_j['atk'] for l_j in l_vFoes if l_j['role'] != 'boss'] or [l_j['atk'] for l_j in l_vFoes], l_jT['atkPercentile'])
        l_fDef = l_jT['defRatio'] * l_fFoeAtk
        # HP: one of its hits by the design player takes hitShare of it
        l_fHit = max(0.5, l_fFoeAtk / 2.0 - l_fDef / 4.0) * l_fTaken
        l_fHp = max(l_jT['startHp'] + 10.0 * (l_iLv - 1), l_fHit / l_jT['hitShare'])
        l_vRows.append({'atk': l_fAtk - l_jAttr['atk'], 'def': l_fDef, 'maxhp': l_fHp - l_jAttr['maxhp']})
    # first never down (a floor of old monsters does not make him weaker), then smooth each stat over a few levels (on a
    # log scale: a hard monster on one floor, or floors with no new monster, do not make one level leap or ten stand still)
    for l_i in range(1, len(l_vRows)):
        l_vRows[l_i] = {k: max(l_vRows[l_i][k], l_vRows[l_i - 1][k]) for k in ('atk', 'def', 'maxhp')}
    l_iW = l_jT.get('smoothLevels', 2)
    l_vSm = []
    for l_i in range(len(l_vRows)):
        l_vWin = l_vRows[max(0, l_i - l_iW):l_i + l_iW + 1]
        l_vSm.append({k: math.exp(sum(math.log(max(1.0, l_j[k])) for l_j in l_vWin) / len(l_vWin)) for k in ('atk', 'def', 'maxhp')})
    l_vRows = l_vSm
    # never down from one level to the next, at least the start values, whole numbers
    l_vOut, l_jPrev = [], {'atk': 0, 'def': 0, 'maxhp': 0}
    for l_i, l_jR in enumerate(l_vRows):
        l_jO = {}
        for k, l_iMin in (('atk', 12), ('def', 4), ('maxhp', l_jT['startHp'])):
            l_jO[k] = max(l_iMin, int(round(l_jR[k])), l_jPrev[k] + (1 if k != 'def' or l_i else 0) if l_i else 0)
        l_jO['next'] = l_vNext[l_i] if l_i < len(l_vNext) else 0
        l_vOut.append({'next': l_jO['next'], 'atk': l_jO['atk'], 'def': l_jO['def'], 'maxhp': l_jO['maxhp']})
        l_jPrev = l_jO
    return l_vOut


# ---------------------------------------------------------------- the smooth run
def f_Run(l_mapStats, l_oT, l_vTable, l_jModel, l_fSuccess):
    """A smooth climb by a player of this command success: per floor {floor, fights, exp, lvStart, lvEnd, ms, hpLoss,
    hits}, and per monster its fight at the level met."""
    l_vEnc = f_Encounters(l_oT, l_mapStats, l_jModel)
    l_iLv, l_iExp = 1, 0
    l_fTotal = 0.0
    l_vFloors, l_mapFoe = [], {}
    def f_Hero(l_iLv):
        l_jR = l_vTable[min(l_iLv, len(l_vTable)) - 1]
        l_jA = f_AttrBonus(l_iLv, l_jModel)
        return {'atk': l_jR['atk'] + l_jA['atk'], 'def': l_jR['def'], 'maxhp': l_jR['maxhp'] + l_jA['maxhp']}
    for l_jF, l_vM in l_vEnc:
        l_iLv0 = l_iLv
        l_jFl = {'floor': l_jF['id'], 'n': l_jF['n'], 'act': l_jF['act'], 'map': l_jF['map'], 'fights': 0, 'exp': 0, 'gold': 0,
                 'lvStart': l_iLv, 'ms': l_jModel['walk']['floorMs'], 'hpLoss': 0.0, 'hits': 0, 'monsters': []}
        for l_strM, l_iN in sorted(l_vM, key=lambda l_x: (l_mapStats[l_x[0]]['role'] == 'boss', l_mapStats[l_x[0]]['exp'])):
            l_jS = l_mapStats[l_strM]
            for _ in range(l_iN):
                l_jH = f_Hero(l_iLv)
                l_jR = f_Fight(l_jH, l_jS, l_fSuccess, l_jModel)
                l_jFl['fights'] += 1
                l_jFl['ms'] += l_jR['ms']
                l_jFl['hpLoss'] += l_jR['hpLoss']
                l_jFl['hits'] += l_jR['hits']
                l_jFl['exp'] += l_jS['exp']
                l_jFl['gold'] += l_jS['gold']
                if l_strM not in l_mapFoe:
                    l_mapFoe[l_strM] = dict(l_jR, lv=l_iLv, floor=l_jF['id'], heroHp=l_jH['maxhp'], hpShare=l_jR['hpLoss'] / max(1, l_jH['maxhp']))
                l_iExp += l_jS['exp']
                while l_iLv < len(l_vTable) and l_iExp >= l_vTable[l_iLv - 1]['next']:
                    l_iExp -= l_vTable[l_iLv - 1]['next']
                    l_iLv += 1
            l_jFl['monsters'].append({'id': l_strM, 'n': l_iN})
        l_jFl['lvEnd'] = l_iLv
        l_jFl['heroHp'] = f_Hero(l_iLv)['maxhp']
        l_fTotal += l_jFl['ms']
        l_jFl['cumMs'] = l_fTotal
        l_vFloors.append(l_jFl)
    l_fTotal += l_jModel['walk']['storyMs']
    return {'floors': l_vFloors, 'foes': l_mapFoe, 'totalMs': l_fTotal, 'lv': l_iLv}


# ---------------------------------------------------------------- outliers
def f_Clamp(l_mapStats, l_oT, l_vTable, l_jModel):
    """A monster whose DQ3 numbers make it far tougher than those around it (a thick hide for its place: DQ3's party of
    four has spells for it, our one hero has not) is brought down to at most targets.maxHits attacks of the design player
    at the level he meets it (targets.maxBossHits for a boss): its DEF first, then its HP. Changes l_mapStats; returns
    {id: why} for those changed."""
    l_jT = l_jModel['targets']
    l_fP = next(l_j['success'] for l_j in l_jModel['profiles'] if l_j['id'] == l_jModel['designProfile'])
    l_fMul = l_fP + (1 - l_fP) * l_jModel['hero']['missMul']
    l_jRun = f_Run(l_mapStats, l_oT, l_vTable, l_jModel, l_fP)
    l_mapWhy = {}
    for l_strId, l_jF in l_jRun['foes'].items():
        l_jS = l_mapStats[l_strId]
        l_iMax = l_jT['maxBossHits'] if l_jS['role'] == 'boss' else l_jT['maxHits']
        if l_jF['hits'] <= l_iMax:
            continue
        l_jR = l_vTable[min(l_jF['lv'], len(l_vTable)) - 1]
        l_fAtk = l_jR['atk'] + f_AttrBonus(l_jF['lv'], l_jModel)['atk']
        l_fNeed = l_jS['hp'] / (l_iMax * l_fMul)            # damage a hit must do
        l_fDef = 4.0 * (l_fAtk / 2.0 - l_fNeed)                 # the DEF that lets maxHits attacks do it
        l_strWas = 'HP %d DEF %d: %d attacks at Lv %d' % (l_jS['hp'], l_jS['def'], l_jF['hits'], l_jF['lv'])
        if l_fDef >= 0:
            l_jS['def'] = min(l_jS['def'], int(l_fDef))
        else:                                                    # not even with no DEF: its HP too
            l_jS['def'] = 0
            l_jS['hp'] = max(1, int(l_iMax * l_fMul * l_fAtk / 2.0))
        l_mapWhy[l_strId] = 'too tough for one hero (%s) -> at most %d' % (l_strWas, l_iMax)
    # then those that hit too hard for their place: one fight takes at most targets.maxHpShare of his HP (maxBossHpShare
    # for a boss), by the design player; its ATK comes down
    l_jRun = f_Run(l_mapStats, l_oT, l_vTable, l_jModel, l_fP)
    l_fTakenMul = l_fP * l_jModel['foe']['guardMul'] + (1 - l_fP)
    for l_strId, l_jF in l_jRun['foes'].items():
        l_jS = l_mapStats[l_strId]
        l_fCap = l_jT['maxBossHpShare'] if l_jS['role'] == 'boss' else l_jT['maxHpShare']
        if l_jF['hpShare'] <= l_fCap:
            continue
        l_jR = l_vTable[min(l_jF['lv'], len(l_vTable)) - 1]
        l_fPerHit = l_fCap * l_jF['heroHp'] / max(1e-9, l_jF['foeHits'] * l_fTakenMul)
        l_iAtk = max(1, int(2.0 * (l_fPerHit + l_jR['def'] / 4.0)))
        if l_iAtk < l_jS['atk']:
            l_strWhy = 'hits too hard for one hero (ATK %d: %d %% of his HP a fight at Lv %d) -> at most %d %%' % (
                l_jS['atk'], round(l_jF['hpShare'] * 100), l_jF['lv'], round(l_fCap * 100))
            l_mapWhy[l_strId] = (l_mapWhy[l_strId] + '; ' if l_strId in l_mapWhy else '') + l_strWhy
            l_jS['atk'] = l_iAtk
    return l_mapWhy
