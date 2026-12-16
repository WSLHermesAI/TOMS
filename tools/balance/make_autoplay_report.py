#!/usr/bin/env python3
"""make_autoplay_report.py -- the analysis page of the auto-play runs (docs/gameplay/34 §7).

    python tools/balance/make_autoplay_report.py                    the latest batch of runs -> log/autoplay/report.html
    python tools/balance/make_autoplay_report.py --batch all        every run in log/autoplay
    python tools/balance/make_autoplay_report.py --batch 20261214_101500 --out <file.html>
    python tools/balance/make_autoplay_report.py --runs <folder> <folder> --out <file.html>     only these runs

A batch is the runs started together: run_profiles.py (or the F7 panel) names each folder <yyyymmdd_hhmmss>_<n>_<name>...,
and the runs of one start share the time. The page is one local file, opened from disk, never uploaded. It shows:

- the profiles compared (over their seeds): play time, floors, level, kills, EXP, gold, items, deaths, how each run stopped;
- charts of level and HP lost over game time, one line a profile (its first seed);
- per floor, a row per profile; a click opens the floor's lines from run.txt;
- per monster (or group of monsters met together): fight time, attacks, HP taken, by profile, flagged against the targets;
- the challenges (fights and events marked "challenge": true) apart;
- the runs' run.txt with a filter (the text view).

The targets are assets/data/balance_targets.json. It prints the findings (each flag) as text too.
"""
import argparse
import collections
import json
import os
import re
import statistics
import sys


def f_Rel(l_strPath):
    try:
        return os.path.relpath(l_strPath, ROOT).replace('\\', '/')
    except ValueError:   # another drive
        return l_strPath

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LOG = os.path.join(ROOT, 'log', 'autoplay')
DATA = os.path.join(ROOT, 'assets', 'data')
TARGETS = os.path.join(DATA, 'balance_targets.json')
STAMP = re.compile(r'^(\d{8}_\d{6})_')


def f_Load(l_strPath, l_oDefault=None):
    try:
        with open(l_strPath, encoding='utf-8') as l_oF:
            return json.load(l_oF)
    except (OSError, ValueError):
        return l_oDefault


def f_ReadText(l_strPath):
    try:
        with open(l_strPath, encoding='utf-8', errors='replace') as l_oF:
            return l_oF.read().splitlines()
    except OSError:
        return []


def f_Roles():
    """Each monster's role (boss, normal, special) and name, as the balance tools see them."""
    l_mapNames = {}
    l_jE = f_Load(os.path.join(DATA, 'enemies.json'), {}) or {}
    for l_strId, l_jM in l_jE.items():
        if isinstance(l_jM, dict):
            l_jN = l_jM.get('name', {})
            l_mapNames[l_strId] = {'en': l_jN.get('en', l_strId), 'zh': l_jN.get('zh_TW', l_jN.get('en', l_strId))} if isinstance(l_jN, dict) else {'en': l_strId, 'zh': l_strId}
    try:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import balance_lib as B   # noqa: E402
        l_mapRole = B.f_Tower()['role']
    except Exception as l_oE:   # noqa: BLE001 (the page is still made; bosses are then those with a boss tier)
        print('make_autoplay_report: no roles from balance_lib (%s)' % l_oE)
        l_mapRole = {k: ('boss' if isinstance(v, dict) and (v.get('bossTier') or v.get('boss')) else 'normal') for k, v in l_jE.items()}
    return l_mapRole, l_mapNames, l_jE


def f_Folders(l_strRoot, l_strBatch, l_vOnly=None):
    l_vAll = []
    for l_strName in sorted(os.listdir(l_strRoot)) if os.path.isdir(l_strRoot) else []:
        l_strDir = os.path.join(l_strRoot, l_strName)
        l_oM = STAMP.match(l_strName)
        if l_oM and os.path.isfile(os.path.join(l_strDir, 'result.json')):
            l_vAll.append((l_oM.group(1), l_strName, l_strDir))
    if not l_vAll:
        return [], ''
    if l_vOnly is not None:
        return [l_t for l_t in l_vAll if l_t[1] in l_vOnly], 'ticked'
    if l_strBatch == 'all':
        return l_vAll, 'all'
    l_strB = l_strBatch or max(l_t[0] for l_t in l_vAll)
    return [l_t for l_t in l_vAll if l_t[0] == l_strB], l_strB


def f_Group(l_strMonsters):
    """'capling+sproutle+sproutle' -> 'capling + sproutle' (the kinds met together)."""
    return ' + '.join(sorted(set(m for m in (l_strMonsters or '').split('+') if m))) or '?'


def f_Mean(l_v):
    l_v = [x for x in l_v if x is not None]
    return statistics.fmean(l_v) if l_v else None


def f_ReadRun(l_strName, l_strDir):
    l_jR = f_Load(os.path.join(l_strDir, 'result.json'), {}) or {}
    l_jP = l_jR.get('params') or f_Load(os.path.join(l_strDir, 'profile.json'), {}) or {}
    l_jRes = l_jR.get('result', {})
    l_vFloors = l_jR.get('floors', [])
    l_vFights = l_jR.get('fights', [])
    l_mapMaxHp = {}
    for l_jF in l_vFloors:
        l_mapMaxHp.setdefault(l_jF.get('floor'), (l_jF.get('heroIn') or {}).get('maxhp') or 0)
    for l_jFt in l_vFights:
        l_jFt['group'] = f_Group(l_jFt.get('monsters'))
        l_iMax = l_mapMaxHp.get(l_jFt.get('floor')) or 0
        l_jFt['hpShare'] = (l_jFt.get('hpLost', 0) / l_iMax) if l_iMax else None
    return {'key': l_strName, 'profile': l_jP.get('name', '?'), 'seed': l_jP.get('seed', 0), 'params': l_jP,
            'game': l_jR.get('game', ''), 'result': l_jRes, 'floors': l_vFloors, 'fights': l_vFights,
            'challenges': l_jR.get('challenges', []), 'txt': f_ReadText(os.path.join(l_strDir, 'run.txt')),
            'replay': os.path.isfile(os.path.join(l_strDir, 'run.sqlite')), 'dir': l_strDir}


def f_TargetLv(l_iN, l_jT):
    l_jL = l_jT.get('level', {})
    if not l_jL:
        return None
    l_fLv = 1 + (l_jL.get('end', 50) - 1) * (l_iN / float(l_jL.get('floors', 70))) ** l_jL.get('power', 0.75)
    return [max(1, round(l_fLv - l_jL.get('band', 2))), round(l_fLv + l_jL.get('band', 2))]


def f_Analyse(l_vRuns, l_jT, l_mapRole, l_vOrder):
    """The numbers the page shows, and the findings (flags) as lines."""
    l_vFind = []
    l_mapByP = collections.OrderedDict()
    for l_strP in l_vOrder:
        l_mapByP[l_strP] = []
    for l_oR in l_vRuns:
        l_mapByP.setdefault(l_oR['profile'], []).append(l_oR)
    l_mapByP = collections.OrderedDict((k, sorted(v, key=lambda r: r['seed'])) for k, v in l_mapByP.items() if v)
    l_strDesign = l_jT.get('profile', 'average_70')
    # ---- profiles
    l_vProfiles = []
    for l_strP, l_vR in l_mapByP.items():
        def f_Stat(l_fn):
            l_v = [l_fn(r) for r in l_vR]
            l_v = [x for x in l_v if x is not None]
            return {'mean': f_Mean(l_v), 'min': min(l_v) if l_v else None, 'max': max(l_v) if l_v else None}
        l_oStops = collections.Counter(r['result'].get('stop', '') or '(running)' for r in l_vR)
        l_jRow = {'profile': l_strP, 'runs': len(l_vR), 'seeds': [r['seed'] for r in l_vR],
                  'success': l_vR[0]['params'].get('success'),
                  'gameMs': f_Stat(lambda r: r['result'].get('gameMs')),
                  'maxFloor': f_Stat(lambda r: r['result'].get('maxFloor')),
                  'lv': f_Stat(lambda r: r['result'].get('lv')),
                  'fights': f_Stat(lambda r: len(r['fights'])),
                  'kills': f_Stat(lambda r: sum(1 for f in r['fights'] if f.get('won'))),
                  'exp': f_Stat(lambda r: sum(f.get('exp', 0) for f in r['floors'])),
                  'gold': f_Stat(lambda r: sum(f.get('gold', 0) for f in r['floors'])),
                  'itemsUsed': f_Stat(lambda r: r['result'].get('itemsUsed')),
                  'deaths': f_Stat(lambda r: r['result'].get('deaths')),
                  'hpLost': f_Stat(lambda r: r['result'].get('hpLost')),
                  'attacks': f_Stat(lambda r: r['result'].get('attacks')),
                  'stops': l_oStops.most_common(), 'flags': []}
        l_iMaxD = (l_jT.get('deaths') or {}).get(l_strP)
        if l_iMaxD is not None and (l_jRow['deaths']['max'] or 0) > l_iMaxD:
            l_jRow['flags'].append({'k': 'deaths', 'have': l_jRow['deaths']['max'], 'want': l_iMaxD})
        if l_strP == l_strDesign and l_jT.get('story', {}).get('hours'):
            l_vEnded = [r for r in l_vR if 'ending' in (r['result'].get('stop', '') or '')]
            if l_vEnded:
                # the story's end today may be below the tower's top: the target is scaled by the floors it has
                l_fH = f_Mean([r['result'].get('gameMs', 0) for r in l_vEnded]) / 3600000.0
                l_iTop = max(r['result'].get('maxFloor', 0) for r in l_vEnded)
                l_fWant = l_jT['story']['hours'] * min(1.0, l_iTop / float((l_jT.get('level') or {}).get('floors', 70)))
                l_jRow['storyHours'] = l_fH
                l_jRow['storyWant'] = l_fWant
                if l_fH > l_fWant * 1.1 or l_fH < l_fWant * 0.9:
                    l_jRow['flags'].append({'k': 'story', 'have': round(l_fH, 2), 'want': '%.2f (%.1f h x F%02d / %d floors)' % (
                        l_fWant, l_jT['story']['hours'], l_iTop, (l_jT.get('level') or {}).get('floors', 70))})
        for l_oF in l_jRow['flags']:
            l_vFind.append('profile %s: %s %s, target %s' % (l_strP, l_oF['k'], l_oF['have'], l_oF['want']))
        l_vProfiles.append(l_jRow)
    # ---- floors (a floor visited again adds up within a run; averaged over the runs that reached it)
    l_mapOver = {l_j['floor']: l_j for l_j in l_jT.get('floors', []) if isinstance(l_j, dict) and l_j.get('floor')}
    l_mapFloorN = {}
    l_mapRows = collections.OrderedDict()
    for l_strP, l_vR in l_mapByP.items():
        l_mapPer = collections.defaultdict(list)
        for l_oR in l_vR:
            l_mapSum = collections.OrderedDict()
            for l_jF in l_oR['floors']:
                l_strF = l_jF.get('floor', '?')
                l_mapFloorN[l_strF] = l_jF.get('n', 0)
                l_jS = l_mapSum.setdefault(l_strF, {'fights': 0, 'exp': 0, 'gold': 0, 'hpLost': 0, 'ms': 0, 'itemsUsed': 0, 'deaths': 0,
                                                     'lvStart': l_jF.get('lvStart'), 'lvEnd': 0, 'leftMs': 0})
                for l_strK in ('fights', 'exp', 'gold', 'hpLost', 'ms', 'itemsUsed', 'deaths'):
                    l_jS[l_strK] += l_jF.get(l_strK, 0) or 0
                if not l_jS.get('left'):   # the first time it is left (going back down later does not count)
                    l_jS['lvEnd'] = l_jF.get('lvEnd', l_jS['lvEnd'])
                    l_jS['leftMs'] = (l_jF.get('start', 0) or 0) + (l_jF.get('ms', 0) or 0)
                    l_jS['left'] = True
            for l_strF, l_jS in l_mapSum.items():
                l_mapPer[l_strF].append(l_jS)
        for l_strF, l_vS in l_mapPer.items():
            l_jA = {k: f_Mean([s[k] for s in l_vS]) for k in ('fights', 'exp', 'gold', 'hpLost', 'ms', 'itemsUsed', 'deaths', 'lvStart', 'lvEnd', 'leftMs')}
            l_jA['reached'] = len(l_vS)
            l_jA['flags'] = []
            if l_strP == l_strDesign:
                l_jO = l_mapOver.get(l_strF, {})
                l_vLv = l_jO.get('lv') or f_TargetLv(l_mapFloorN.get(l_strF, 0), l_jT)
                if l_vLv:
                    l_jA['targetLv'] = l_vLv
                    if l_jA['lvEnd'] is not None and not (l_vLv[0] <= l_jA['lvEnd'] <= l_vLv[1]):
                        l_jA['flags'].append('lv')
                if l_jO.get('minutes'):
                    l_jA['targetMin'] = l_jO['minutes']
                    l_fMin = (l_jA['leftMs'] or 0) / 60000.0
                    if not (l_jO['minutes'][0] <= l_fMin <= l_jO['minutes'][1]):
                        l_jA['flags'].append('min')
            l_mapRows.setdefault(l_strF, {})[l_strP] = l_jA
    l_vFloorRows = [{'floor': f, 'n': l_mapFloorN.get(f, 0), 'by': l_mapRows[f]} for f in sorted(l_mapRows, key=lambda f: (l_mapFloorN.get(f, 0), f))]
    l_vLvOff = [r['floor'] for r in l_vFloorRows if 'lv' in r['by'].get(l_strDesign, {}).get('flags', [])]
    if l_vLvOff:
        l_vFind.append('%s: the level is off its target on %d floors (%s)' % (l_strDesign, len(l_vLvOff), ', '.join(l_vLvOff[:12]) + (' ...' if len(l_vLvOff) > 12 else '')))
    # ---- monsters (the kinds met together), by profile
    l_jM = l_jT.get('monsters', {})
    l_mapMon = collections.OrderedDict()
    for l_strP, l_vR in l_mapByP.items():
        for l_oR in l_vR:
            for l_jFt in l_oR['fights']:
                if l_jFt.get('challenge'):   # a challenge's fight is listed apart (docs/gameplay/34 §8), not measured here
                    continue
                l_mapMon.setdefault(l_jFt['group'], collections.defaultdict(list))[l_strP].append(l_jFt)
    l_vMon = []
    for l_strG, l_mapP in l_mapMon.items():
        l_vKinds = l_strG.split(' + ')
        l_bBoss = any(l_mapRole.get(k) == 'boss' for k in l_vKinds)
        l_jRow = {'group': l_strG, 'kinds': l_vKinds, 'boss': l_bBoss, 'floor': None, 'by': {}, 'flags': []}
        for l_strP, l_vF in l_mapP.items():
            l_jRow['floor'] = l_jRow['floor'] or l_vF[0].get('floor')
            l_jRow['by'][l_strP] = {'n': len(l_vF), 'ms': f_Mean([f.get('ms') for f in l_vF]), 'attacks': f_Mean([f.get('attacks') for f in l_vF]),
                                    'hpLost': f_Mean([f.get('hpLost') for f in l_vF]), 'hpShare': f_Mean([f.get('hpShare') for f in l_vF]),
                                    'lost': sum(1 for f in l_vF if not f.get('won')), 'lv': f_Mean([f.get('lv') for f in l_vF])}
        l_jD = l_jRow['by'].get(l_strDesign)
        if l_jD:
            l_iMaxA = l_jM.get('maxBossAttacks' if l_bBoss else 'maxAttacks')
            l_fMaxH = l_jM.get('maxBossHpShare' if l_bBoss else 'maxHpShare')
            if l_iMaxA and (l_jD['attacks'] or 0) > l_iMaxA:
                l_jRow['flags'].append('attacks')
            if l_fMaxH and (l_jD['hpShare'] or 0) > l_fMaxH:
                l_jRow['flags'].append('hp')
            if l_jD['lost']:
                l_jRow['flags'].append('lost')
            if l_jRow['flags']:
                l_vFind.append('%s on %s (%s): %s -- %.1f attacks, %.0f %% of max HP, %d lost of %d' % (
                    l_strG, l_jRow['floor'], l_strDesign, ', '.join(l_jRow['flags']), l_jD['attacks'] or 0, 100 * (l_jD['hpShare'] or 0), l_jD['lost'], l_jD['n']))
        l_vMon.append(l_jRow)
    # ---- challenges (phase F: fights and events marked "challenge": true), apart
    l_vChal = []
    for l_strP, l_vR in l_mapByP.items():
        for l_oR in l_vR:
            for l_jC in l_oR['challenges']:
                l_vChal.append(dict(l_jC, profile=l_strP, seed=l_oR['seed']))
    return l_vProfiles, l_vFloorRows, l_vMon, l_vChal, l_vFind


def main():
    l_oA = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    l_oA.add_argument('--root', default=LOG, help='the runs folder (default log/autoplay)')
    l_oA.add_argument('--batch', default='', help='a start time yyyymmdd_hhmmss, or "all" (default: the latest)')
    l_oA.add_argument('--runs', nargs='+', default=None, help='only these runs: their folder names in the root (the battle editor\'s "Report of ticked")')
    l_oA.add_argument('--out', default='', help='the page (default <root>/report.html)')
    l_oA.add_argument('--targets', default=TARGETS)
    l_oArgs = l_oA.parse_args()
    l_vDirs, l_strBatch = f_Folders(l_oArgs.root, l_oArgs.batch, l_oArgs.runs)
    if not l_vDirs:
        print('make_autoplay_report: no runs in %s%s' % (l_oArgs.root, ' for batch ' + l_oArgs.batch if l_oArgs.batch else ''))
        return 1
    l_jT = f_Load(l_oArgs.targets, {}) or {}
    l_mapRole, l_mapNames, _ = f_Roles()
    l_jAuto = f_Load(os.path.join(DATA, 'autoplay.json'), {}) or {}
    l_vOrder = [p.get('name') for p in l_jAuto.get('profiles', [])]
    l_vRuns = [f_ReadRun(n, d) for _, n, d in l_vDirs]
    l_vProfiles, l_vFloors, l_vMon, l_vChal, l_vFind = f_Analyse(l_vRuns, l_jT, l_mapRole, l_vOrder)
    l_vKinds = sorted({k for m in l_vMon for k in m['kinds']})
    l_jData = {
        'batch': l_strBatch, 'root': f_Rel(l_oArgs.root), 'targets': l_jT,
        'design': l_jT.get('profile', 'average_70'), 'profiles': l_vProfiles, 'floors': l_vFloors, 'monsters': l_vMon,
        'challenges': l_vChal, 'findings': l_vFind,
        'names': {k: l_mapNames.get(k, {'en': k, 'zh': k}) for k in l_vKinds},
        'runs': [{'key': r['key'], 'profile': r['profile'], 'seed': r['seed'], 'game': r['game'], 'replay': r['replay'],
                  'stop': r['result'].get('stop', ''), 'gameMs': r['result'].get('gameMs', 0), 'maxFloor': r['result'].get('maxFloor', 0),
                  'lv': r['result'].get('lv', 0),
                  'curve': [[f.get('start', 0), f.get('lv', 0), f.get('hpLost', 0)] for f in r['fights']],
                  'floorsLeft': [[(f.get('start', 0) or 0) + (f.get('ms', 0) or 0), f.get('n', 0)] for f in r['floors']],
                  'txt': r['txt']} for r in l_vRuns],
    }
    l_strOut = l_oArgs.out or os.path.join(l_oArgs.root, 'report.html')
    l_strJson = json.dumps(l_jData, ensure_ascii=False, separators=(',', ':')).replace('</', '<\\/')
    os.makedirs(os.path.dirname(os.path.abspath(l_strOut)), exist_ok=True)
    with open(l_strOut, 'w', encoding='utf-8', newline='\n') as l_oF:
        l_oF.write(PAGE.replace('/*DATA*/null', l_strJson))
    print('make_autoplay_report: %d runs of %d profiles (batch %s) -> %s' % (len(l_vRuns), len(l_vProfiles), l_strBatch, f_Rel(l_strOut)))
    for l_strP in l_vProfiles:
        print('  %-12s %d run(s)  F%02d  Lv %s  %s  %s' % (
            l_strP['profile'], l_strP['runs'], round(l_strP['maxFloor']['mean'] or 0), round(l_strP['lv']['mean'] or 0),
            '%d:%02d' % divmod(int((l_strP['gameMs']['mean'] or 0) / 60000), 60), '; '.join('%s x%d' % s for s in l_strP['stops'])))
    if l_vFind:
        print('findings (%d):' % len(l_vFind))
        for l_strF in l_vFind:
            print('  - ' + l_strF)
    return 0


PAGE = r'''<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Auto-play report 掛機分析</title>
<!-- Made by tools/balance/make_autoplay_report.py from the runs in log/autoplay (docs/gameplay/34 §7). Local only. -->
<style>
.viz-root {
  color-scheme: light;
  --surface-0: #f6f6f4; --surface-1: #ffffff; --line: #e2e2e0; --grid: #ececea;
  --text-primary: #191919; --text-secondary: #666666; --accent: #257de0; --sel: #eaf3ff; --flag: #fde7e7;
  --good: #0aac23; --warning: #f2a600; --critical: #dc3c3d;
  --series-1: #257de0; --series-2: #f47230; --series-3: #00b894; --series-4: #f2a600;
  --series-5: #ee7fac; --series-6: #008a17; --series-7: #6a4ce2; --series-8: #ec4647;
}
@media (prefers-color-scheme: dark) {
  :root:where(:not([data-theme="light"])) .viz-root {
    color-scheme: dark;
    --surface-0: #101010; --surface-1: #191919; --line: #333; --grid: #2a2a2a;
    --text-primary: #efefef; --text-secondary: #9c9c9c; --accent: #338ced; --sel: #1b2a3d; --flag: #4a1e1e;
    --series-1: #338ced; --series-2: #e76624; --series-3: #00a888; --series-4: #d28e05;
    --series-5: #e24d8b; --series-6: #0aac23; --series-7: #9887ef; --series-8: #eb6263;
  }
}
:root[data-theme="dark"] .viz-root {
  color-scheme: dark;
  --surface-0: #101010; --surface-1: #191919; --line: #333; --grid: #2a2a2a;
  --text-primary: #efefef; --text-secondary: #9c9c9c; --accent: #338ced; --sel: #1b2a3d; --flag: #4a1e1e;
  --series-1: #338ced; --series-2: #e76624; --series-3: #00a888; --series-4: #d28e05;
  --series-5: #e24d8b; --series-6: #0aac23; --series-7: #9887ef; --series-8: #eb6263;
}
* { box-sizing: border-box; }
body { margin: 0; }
.viz-root { font: 14px/1.45 system-ui, "Microsoft JhengHei", sans-serif; color: var(--text-primary);
  background: var(--surface-0); min-height: 100vh; padding: 20px 24px 60px; }
h1 { font-size: 21px; margin: 0 0 4px; } h2 { font-size: 17px; margin: 28px 0 8px; }
.note { color: var(--text-secondary); font-size: 13px; }
.card { background: var(--surface-1); border: 1px solid var(--line); border-radius: 8px; padding: 12px 14px; margin: 8px 0; }
.row { display: flex; gap: 10px; flex-wrap: wrap; align-items: center; }
button { font: inherit; padding: 5px 12px; border: 1px solid var(--line); border-radius: 6px; background: var(--surface-1);
  color: var(--text-primary); cursor: pointer; } button:hover { border-color: var(--accent); }
input[type=text], select { font: inherit; padding: 4px 8px; border: 1px solid var(--line); border-radius: 6px;
  background: var(--surface-1); color: var(--text-primary); }
table { border-collapse: collapse; background: var(--surface-1); font-variant-numeric: tabular-nums; }
td, th { border-bottom: 1px solid var(--grid); padding: 3px 8px; text-align: right; white-space: nowrap; }
th { color: var(--text-secondary); font-weight: 600; font-size: 12px; position: sticky; top: 0; background: var(--surface-1); }
td.l, th.l { text-align: left; }
tr.click { cursor: pointer; } tr.click:hover td { background: var(--sel); }
td.flag { background: var(--flag); } td.flag::before { content: "⚑ "; color: var(--critical); }
.scroll { overflow: auto; max-height: 520px; border: 1px solid var(--line); border-radius: 6px; }
.swatch { display: inline-block; width: 10px; height: 10px; border-radius: 2px; margin-right: 6px; vertical-align: -1px; }
.charts { display: grid; grid-template-columns: repeat(auto-fill, minmax(520px, 1fr)); gap: 10px; }
.chart { position: relative; } .chart svg { width: 100%; height: auto; display: block; }
.chart .title { font-weight: 600; font-size: 13px; }
.legend { display: flex; flex-wrap: wrap; gap: 4px 14px; font-size: 12px; color: var(--text-secondary); margin: 4px 0; }
.tip { position: absolute; pointer-events: none; background: var(--surface-1); border: 1px solid var(--line); border-radius: 6px;
  padding: 6px 8px; font-size: 12px; box-shadow: 0 2px 8px rgba(0,0,0,.15); display: none; z-index: 5; white-space: nowrap; }
.find li { margin: 2px 0; } .find li::marker { content: "⚑ "; color: var(--critical); }
.ok::before { content: "✔ "; color: var(--good); }
pre.txt { font: 12px/1.45 Consolas, monospace; background: var(--surface-1); border: 1px solid var(--line); border-radius: 6px;
  padding: 8px; max-height: 460px; overflow: auto; margin: 4px 0; white-space: pre; }
tr.st td { background: var(--surface-0); text-align: left; white-space: normal; }
details summary { cursor: pointer; color: var(--text-secondary); font-size: 12px; margin-top: 4px; }
.small { font-size: 11px; color: var(--text-secondary); }
</style>
</head>
<body>
<div class="viz-root">
<div class="row" style="justify-content: space-between">
  <div><h1 data-t="title"></h1><div class="note" id="sub"></div></div>
  <div class="row"><button id="lang" title="English / 中文"></button><button id="theme" data-t="theme"></button></div>
</div>
<div class="card"><b data-t="findings"></b><div id="find"></div></div>
<h2 data-t="hProfiles"></h2><div class="note" data-t="nProfiles"></div><div class="scroll" id="profiles"></div>
<h2 data-t="hCharts"></h2><div class="charts" id="charts"></div>
<h2 data-t="hFloors"></h2><div class="note" data-t="nFloors"></div>
<div class="row" style="margin:6px 0"><span data-t="show"></span><select id="floorVal"></select></div>
<div class="scroll" id="floors"></div>
<h2 data-t="hMonsters"></h2><div class="note" data-t="nMonsters"></div>
<div class="row" style="margin:6px 0"><span data-t="show"></span><select id="monVal"></select>
  <label><input type="checkbox" id="monFlagged"> <span data-t="onlyFlagged"></span></label>
  <input type="text" id="monFilter" placeholder="…"></div>
<div class="scroll" id="monsters"></div>
<h2 data-t="hChallenges"></h2><div id="challenges"></div>
<h2 data-t="hText"></h2><div class="note" data-t="nText"></div>
<div class="row" style="margin:6px 0"><select id="txtRun"></select><input type="text" id="txtFilter" data-ph="filter" style="min-width:280px"></div>
<pre class="txt" id="txt"></pre>
</div>
<script>
const DATA = /*DATA*/null;
const $ = (s) => document.querySelector(s);
const esc = (s) => String(s ?? '').replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const num = (v, d = 0) => v == null ? '–' : (+v).toLocaleString(undefined, { maximumFractionDigits: d, minimumFractionDigits: 0 });
const hms = (ms) => { if (ms == null) return '–'; const s = Math.round(ms / 1000); return `${Math.floor(s / 3600)}:${String(Math.floor(s / 60) % 60).padStart(2, '0')}:${String(s % 60).padStart(2, '0')}`; };
const g_mapText = {
  en: {
    title: 'Auto-play report', theme: '◐ Theme', langBtn: '中文', findings: 'Findings (against assets/data/balance_targets.json)',
    sub: (b, n, p) => `Batch ${b}: ${n} runs of ${p} profiles, from ${DATA.root}. Made by tools/balance/make_autoplay_report.py (docs/gameplay/34 §7).`,
    noFind: 'Nothing off target.', hProfiles: 'Profiles compared', nProfiles: 'Each profile over its seeds: the mean, and the lowest–highest when there are several runs. ⚑ is off target.',
    hCharts: 'Over game time', hFloors: 'Per floor', nFloors: 'A row per floor, a column per profile (the mean of the runs that reached it; the level and time when it is first left, the rest added up over every visit). Click a floor for its lines in run.txt (the first seed of each profile). The design profile is checked against its level line.',
    hMonsters: 'Per monster', nMonsters: 'Each kind of monster (or the kinds met together in one fight), by profile: the mean of its fights. Flags are for the design profile: more attacks than the target, more of the hero\'s max HP, or a fight lost.',
    hChallenges: 'Challenges', noChal: 'No challenge fight or event in these runs (monsters and events marked "challenge": true, docs/gameplay/34 §8).',
    hText: 'The runs as text', nText: 'run.txt of a run, with a filter (a word, a floor such as F05, "fight", "lost").', filter: 'filter',
    show: 'Show:', onlyFlagged: 'flagged only',
    profile: 'Profile', success: 'Success', runs: 'Runs', time: 'Game time', floor: 'Highest floor', lv: 'Lv', fights: 'Fights', kills: 'Kills',
    exp: 'EXP', gold: 'Gold', items: 'Items used', deaths: 'Deaths', hpLost: 'HP lost', attacks: 'Attacks', stops: 'How it stopped', story: 'Story (h)',
    vLv: 'level at the end', vMin: 'minutes on the floor', vLeft: 'game time when left', vFights: 'fights', vExp: 'EXP', vHp: 'HP lost', vItems: 'items used',
    mAtt: 'attacks', mSec: 'fight time (s)', mHp: 'HP lost', mShare: '% of max HP', mN: 'fights', mLv: 'hero Lv',
    group: 'Monster', first: 'Floor', boss: 'boss', target: 'target', reached: 'runs',
    chLv: 'Level over game time (first seed)', chHp: 'HP lost a fight (first seed)', chFloor: 'Highest floor over game time (first seed)', axMin: 'game minutes', axLv: 'level', axHp: 'HP lost', axFloor: 'floor', table: 'Table', noData: 'No data',
    replay: 'replay: toms_game --replay=<folder>', chCols: ['Profile', 'Seed', 'Kind', 'What', 'Floor', 'Outcome'],
  },
  zh: {
    title: '掛機分析', theme: '◐ 深淺色', langBtn: 'English', findings: '發現（對照 assets/data/balance_targets.json）',
    sub: (b, n, p) => `批次 ${b}：${p} 種玩家設定共 ${n} 次掛機，來自 ${DATA.root}。由 tools/balance/make_autoplay_report.py 產生（docs/gameplay/34 §7）。`,
    noFind: '沒有偏離目標的地方。', hProfiles: '玩家設定比較', nProfiles: '每種設定的各個種子：平均值，有多次時加上最低–最高。⚑ 表示偏離目標。',
    hCharts: '隨遊戲時間', hFloors: '各樓層', nFloors: '每層一列、每種設定一欄（到達該層的各次平均；等級與時間取第一次離開時，其餘為每次經過的總和）。點樓層可看 run.txt 中該層的紀錄（各設定的第一個種子）。設計玩家對照其等級曲線。',
    hMonsters: '各怪物', nMonsters: '每種怪物（或一場戰鬥中一起遇到的幾種），依設定：其戰鬥的平均。標記針對設計玩家：攻擊次數超過目標、損失英雄最大 HP 比例過高、或戰敗。',
    hChallenges: '挑戰', noChal: '這些掛機中沒有挑戰戰鬥或事件（標記 "challenge": true 的怪物與事件，docs/gameplay/34 §8）。',
    hText: '文字紀錄', nText: '一次掛機的 run.txt，可篩選（文字、樓層如 F05、"fight"、"lost"）。', filter: '篩選',
    show: '顯示：', onlyFlagged: '只看有標記的',
    profile: '設定', success: '成功率', runs: '次數', time: '遊戲時間', floor: '最高樓層', lv: '等級', fights: '戰鬥', kills: '擊倒',
    exp: '經驗', gold: '金幣', items: '使用道具', deaths: '死亡', hpLost: '損失 HP', attacks: '攻擊', stops: '停止原因', story: '故事（小時）',
    vLv: '離開時等級', vMin: '在該層分鐘', vLeft: '離開時遊戲時間', vFights: '戰鬥數', vExp: '經驗', vHp: '損失 HP', vItems: '使用道具',
    mAtt: '攻擊次數', mSec: '戰鬥時間（秒）', mHp: '損失 HP', mShare: '最大 HP %', mN: '戰鬥數', mLv: '英雄等級',
    group: '怪物', first: '樓層', boss: '頭目', target: '目標', reached: '次',
    chLv: '等級隨遊戲時間（第一個種子）', chHp: '每場損失 HP（第一個種子）', chFloor: '最高樓層隨遊戲時間（第一個種子）', axMin: '遊戲分鐘', axLv: '等級', axHp: '損失 HP', axFloor: '樓層', table: '表格', noData: '沒有資料',
    replay: '重播：toms_game --replay=<資料夾>', chCols: ['設定', '種子', '種類', '內容', '樓層', '結果'],
  },
};
let g_strLang = localStorage.getItem('toms.autoplayReport.lang') || (/^zh/i.test(navigator.language) ? 'zh' : 'en');
const T = (k, ...a) => { const v = g_mapText[g_strLang][k] ?? g_mapText.en[k]; return typeof v === 'function' ? v(...a) : v; };
const g_vP = DATA.profiles.map((p) => p.profile);
const f_Colour = (p) => `var(--series-${(g_vP.indexOf(p) % 8) + 1})`;
const f_MonName = (g) => g.split(' + ').map((k) => (DATA.names[k] || {})[g_strLang] || k).join(' + ');

function f_Stat(o, d = 0, fmt = null) {
  const f = fmt || ((v) => num(v, d));
  if (!o || o.mean == null) return '–';
  return o.min !== o.max ? `${f(o.mean)} <span class="small">${f(o.min)}–${f(o.max)}</span>` : f(o.mean);
}
function f_RenderFind() {
  $('#find').innerHTML = DATA.findings.length ? `<ul class="find">${DATA.findings.map((f) => `<li>${esc(f)}</li>`).join('')}</ul>` : `<div class="ok">${T('noFind')}</div>`;
}
function f_RenderProfiles() {
  const vC = [['profile', 'l'], ['success'], ['runs'], ['time'], ['floor'], ['lv'], ['fights'], ['kills'], ['exp'], ['gold'], ['items'], ['deaths'], ['hpLost'], ['attacks'], ['story'], ['stops', 'l']];
  let s = `<table><tr>${vC.map(([k, c]) => `<th class="${c || ''}">${T(k)}</th>`).join('')}</tr>`;
  for (const p of DATA.profiles) {
    const fl = new Set(p.flags.map((f) => f.k));
    s += `<tr><td class="l"><span class="swatch" style="background:${f_Colour(p.profile)}"></span>${esc(p.profile)}${p.profile === DATA.design ? ' ★' : ''}</td>`
      + `<td>${p.success == null ? '–' : Math.round(p.success * 100) + ' %'}</td><td>${p.runs}</td><td>${f_Stat(p.gameMs, 0, hms)}</td>`
      + `<td>${f_Stat(p.maxFloor, 0, (v) => 'F' + String(Math.round(v)).padStart(2, '0'))}</td><td>${f_Stat(p.lv, 1)}</td><td>${f_Stat(p.fights)}</td><td>${f_Stat(p.kills)}</td>`
      + `<td>${f_Stat(p.exp)}</td><td>${f_Stat(p.gold)}</td><td>${f_Stat(p.itemsUsed, 1)}</td><td class="${fl.has('deaths') ? 'flag' : ''}">${f_Stat(p.deaths, 1)}</td>`
      + `<td>${f_Stat(p.hpLost)}</td><td>${f_Stat(p.attacks)}</td><td class="${fl.has('story') ? 'flag' : ''}">${p.storyHours == null ? '–' : num(p.storyHours, 2) + (p.storyWant != null ? ` <span class="small">/ ${num(p.storyWant, 2)}</span>` : '')}</td>`
      + `<td class="l">${p.stops.map(([t, n]) => esc(t) + (n > 1 ? ` ×${n}` : '')).join('; ')}</td></tr>`;
  }
  $('#profiles').innerHTML = s + '</table>';
}
// ---------- line chart (SVG): one y-axis, 2px lines, crosshair + tooltip, legend, end labels when <= 4 series, table view
function f_LineChart(eHost, oC) {
  const W = 640, H = 270, L = 52, R = oC.series.length <= 4 ? 110 : 16, T_ = 14, B = 36;
  const vAll = oC.series.flatMap((s) => s.pts);
  const eWrap = document.createElement('div'); eWrap.className = 'card chart'; eHost.appendChild(eWrap);
  if (!vAll.length) { eWrap.innerHTML = `<div class="title">${esc(oC.title)}</div><div class="note">${T('noData')}</div>`; return; }
  const xMax = Math.max(...vAll.map((p) => p[0])) || 1, xMin = Math.min(0, ...vAll.map((p) => p[0]));
  const yMax0 = Math.max(...vAll.map((p) => p[1])) || 1;
  const f_Nice = (v) => { const p = Math.pow(10, Math.floor(Math.log10(v))); const m = v / p; return (m <= 1 ? 1 : m <= 2 ? 2 : m <= 5 ? 5 : 10) * p; };
  const yStep = f_Nice(yMax0 / 4), yMax = Math.ceil(yMax0 / yStep) * yStep, xStep = f_Nice((xMax - xMin) / 6);
  const X = (x) => L + (x - xMin) / (xMax - xMin) * (W - L - R), Y = (y) => T_ + (1 - y / yMax) * (H - T_ - B);
  const fx = oC.fmtX || num, fy = oC.fmtY || num;
  let s = `<svg viewBox="0 0 ${W} ${H}" role="img" aria-label="${esc(oC.title)}">`;
  for (let y = 0; y <= yMax + 1e-9; y += yStep)
    s += `<line x1="${L}" x2="${W - R}" y1="${Y(y)}" y2="${Y(y)}" stroke="var(--grid)"/><text x="${L - 6}" y="${Y(y) + 4}" text-anchor="end" font-size="11" fill="var(--text-secondary)">${fy(y)}</text>`;
  for (let x = Math.ceil(xMin / xStep) * xStep; x <= xMax + 1e-9; x += xStep)
    s += `<text x="${X(x)}" y="${H - B + 16}" text-anchor="middle" font-size="11" fill="var(--text-secondary)">${fx(x)}</text>`;
  s += `<line x1="${L}" x2="${W - R}" y1="${Y(0)}" y2="${Y(0)}" stroke="var(--text-secondary)"/>`;
  s += `<text x="${(L + W - R) / 2}" y="${H - 4}" text-anchor="middle" font-size="11" fill="var(--text-secondary)">${esc(oC.xLabel)}</text>`;
  s += `<text x="12" y="${T_ + (H - T_ - B) / 2}" transform="rotate(-90 12 ${T_ + (H - T_ - B) / 2})" text-anchor="middle" font-size="11" fill="var(--text-secondary)">${esc(oC.yLabel)}</text>`;
  const vEnds = [];
  for (const sr of oC.series) {
    if (!sr.pts.length) continue;
    let d = '';
    sr.pts.forEach((p, i) => { d += (oC.step && i > 0) ? `H${X(p[0]).toFixed(1)}V${Y(p[1]).toFixed(1)}` : `${i ? 'L' : 'M'}${X(p[0]).toFixed(1)},${Y(p[1]).toFixed(1)}`; });
    s += oC.dots ? sr.pts.map((p) => `<circle cx="${X(p[0]).toFixed(1)}" cy="${Y(p[1]).toFixed(1)}" r="3" fill="${sr.colour}" stroke="var(--surface-1)" stroke-width="1"/>`).join('')
                 : `<path d="${d}" fill="none" stroke="${sr.colour}" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>`;
    const pE = sr.pts[sr.pts.length - 1]; vEnds.push({ y: Y(pE[1]), name: sr.name, colour: sr.colour });
  }
  if (oC.series.length <= 4) {
    vEnds.sort((a, b) => a.y - b.y);
    for (let i = 1; i < vEnds.length; i++) if (vEnds[i].y - vEnds[i - 1].y < 13) vEnds[i].y = vEnds[i - 1].y + 13;
    for (const e of vEnds) s += `<text x="${W - R + 6}" y="${e.y + 4}" font-size="11" fill="var(--text-primary)"><tspan fill="${e.colour}">■</tspan> ${esc(e.name)}</text>`;
  }
  s += `<line class="cross" x1="0" x2="0" y1="${T_}" y2="${H - B}" stroke="var(--text-secondary)" stroke-dasharray="3 3" visibility="hidden"/><g class="hl"></g>`;
  s += `<rect class="hit" x="${L}" y="${T_}" width="${W - L - R}" height="${H - T_ - B}" fill="transparent"/></svg>`;
  const strLegend = oC.series.length >= 2 ? `<div class="legend">${oC.series.map((sr) => `<span><span class="swatch" style="background:${sr.colour}"></span>${esc(sr.name)}</span>`).join('')}</div>` : '';
  const vXs = [...new Set(vAll.map((p) => p[0]))].sort((a, b) => a - b);
  let strTab = `<details><summary>${T('table')}</summary><div class="scroll" style="max-height:240px"><table><tr><th>${esc(oC.xLabel)}</th>${oC.series.map((sr) => `<th>${esc(sr.name)}</th>`).join('')}</tr>`;
  for (const x of vXs.slice(0, 600)) strTab += `<tr><td>${fx(x)}</td>${oC.series.map((sr) => { const p = sr.pts.find((q) => q[0] === x); return `<td>${p ? fy(p[1]) : ''}</td>`; }).join('')}</tr>`;
  eWrap.innerHTML = `<div class="title">${esc(oC.title)}</div>${strLegend}${s}<div class="tip"></div>${strTab}</table></div></details>`;
  const eSvg = eWrap.querySelector('svg'), eTip = eWrap.querySelector('.tip'), eCross = eSvg.querySelector('.cross'), eHl = eSvg.querySelector('.hl');
  eSvg.querySelector('.hit').addEventListener('mousemove', (ev) => {
    const r = eSvg.getBoundingClientRect(), x = xMin + ((ev.clientX - r.left) * W / r.width - L) / (W - L - R) * (xMax - xMin);
    let xs = vXs[0]; for (const v of vXs) if (Math.abs(v - x) < Math.abs(xs - x)) xs = v;
    eCross.setAttribute('x1', X(xs)); eCross.setAttribute('x2', X(xs)); eCross.setAttribute('visibility', 'visible');
    let strDots = '', strRows = '';
    for (const sr of oC.series) {
      let p = null; for (const q of sr.pts) if (q[0] <= xs + 1e-9) p = q;
      if (!p || (oC.dots && p[0] !== xs)) continue;
      strDots += `<circle cx="${X(xs)}" cy="${Y(p[1])}" r="4" fill="${sr.colour}" stroke="var(--surface-1)" stroke-width="2"/>`;
      strRows += `<div><span class="swatch" style="background:${sr.colour}"></span>${esc(sr.name)}: <b>${fy(p[1])}</b></div>`;
    }
    eHl.innerHTML = strDots;
    eTip.innerHTML = `<div class="note">${esc(oC.xLabel)} ${fx(xs)}</div>${strRows || '<div class="note">—</div>'}`;
    eTip.style.display = 'block';
    const px = (X(xs) / W) * r.width;
    eTip.style.left = (px > r.width * 0.6 ? px - eTip.offsetWidth - 12 : px + 12) + 'px'; eTip.style.top = (eSvg.offsetTop + 20) + 'px';
  });
  eSvg.querySelector('.hit').addEventListener('mouseleave', () => { eTip.style.display = 'none'; eCross.setAttribute('visibility', 'hidden'); eHl.innerHTML = ''; });
}
function f_FirstRuns() { return g_vP.map((p) => DATA.runs.filter((r) => r.profile === p).sort((a, b) => a.seed - b.seed)[0]).filter(Boolean); }
function f_RenderCharts() {
  const e = $('#charts'); e.innerHTML = '';
  const vR = f_FirstRuns();
  const fMin = (v) => Math.round(v);
  f_LineChart(e, { title: T('chLv'), xLabel: T('axMin'), yLabel: T('axLv'), fmtX: fMin, fmtY: (v) => Math.round(v), step: true,
    series: vR.map((r) => ({ name: r.profile, colour: f_Colour(r.profile), pts: r.curve.map((c) => [Math.round(c[0] / 6000) / 10, c[1]]) })) });
  f_LineChart(e, { title: T('chFloor'), xLabel: T('axMin'), yLabel: T('axFloor'), fmtX: fMin, fmtY: (v) => 'F' + Math.round(v), step: true,
    series: vR.map((r) => { let m = 0; return { name: r.profile, colour: f_Colour(r.profile), pts: [[0, 0], ...r.floorsLeft.map((f) => [Math.round(f[0] / 6000) / 10, (m = Math.max(m, f[1]))])] }; }) });
  f_LineChart(e, { title: T('chHp'), xLabel: T('axMin'), yLabel: T('axHp'), fmtX: fMin, fmtY: (v) => Math.round(v), dots: true,
    series: vR.map((r) => ({ name: r.profile, colour: f_Colour(r.profile), pts: r.curve.map((c) => [Math.round(c[0] / 6000) / 10, c[2]]) })) });
}
const g_vFloorVals = [['lvEnd', 'vLv', 1], ['ms', 'vMin', 1, (v) => v / 60000], ['leftMs', 'vLeft', 0, hms], ['fights', 'vFights', 1], ['exp', 'vExp', 0], ['hpLost', 'vHp', 0], ['itemsUsed', 'vItems', 1]];
let g_strOpenFloor = '';
function f_FloorLines(strFloor) {
  let s = '';
  for (const r of f_FirstRuns()) {
    const v = r.txt.filter((l) => l.split(' ')[1] === strFloor);
    s += `<div><span class="swatch" style="background:${f_Colour(r.profile)}"></span><b>${esc(r.profile)}</b> <span class="small">seed ${r.seed}</span></div><pre class="txt" style="max-height:220px">${esc(v.join('\n')) || '—'}</pre>`;
  }
  return s;
}
function f_RenderFloors() {
  const iV = +$('#floorVal').value || 0, oV = g_vFloorVals[iV];
  const fmt = oV[3] ? (v) => (oV[3] === hms ? hms(v) : num(oV[3](v), oV[2])) : (v) => num(v, oV[2]);
  let s = `<table><tr><th class="l">${T('first')}</th>${g_vP.map((p) => `<th><span class="swatch" style="background:${f_Colour(p)}"></span>${esc(p)}</th>`).join('')}${oV[0] === 'lvEnd' ? `<th>${T('target')} (${esc(DATA.design)})</th>` : ''}</tr>`;
  for (const f of DATA.floors) {
    s += `<tr class="click" data-f="${esc(f.floor)}"><td class="l">${esc(f.floor)}</td>`;
    for (const p of g_vP) {
      const c = f.by[p];
      const bFlag = c && p === DATA.design && ((oV[0] === 'lvEnd' && c.flags.includes('lv')) || (oV[0] === 'leftMs' && c.flags.includes('min')));
      s += `<td class="${bFlag ? 'flag' : ''}">${c ? fmt(c[oV[0]]) + (c.reached < (DATA.profiles.find((x) => x.profile === p) || {}).runs ? ` <span class="small">(${c.reached})</span>` : '') : ''}</td>`;
    }
    if (oV[0] === 'lvEnd') { const d = f.by[DATA.design]; s += `<td class="small">${d && d.targetLv ? d.targetLv.join('–') : ''}</td>`; }
    s += '</tr>';
    if (g_strOpenFloor === f.floor) s += `<tr class="st"><td colspan="${g_vP.length + 2}">${f_FloorLines(f.floor)}</td></tr>`;
  }
  $('#floors').innerHTML = s + '</table>';
  for (const e of $('#floors').querySelectorAll('tr.click')) e.addEventListener('click', () => { g_strOpenFloor = g_strOpenFloor === e.dataset.f ? '' : e.dataset.f; f_RenderFloors(); });
}
const g_vMonVals = [['attacks', 'mAtt', 1], ['ms', 'mSec', 1, (v) => v / 1000], ['hpLost', 'mHp', 0], ['hpShare', 'mShare', 0, (v) => v * 100], ['n', 'mN', 0], ['lv', 'mLv', 1]];
function f_RenderMonsters() {
  const iV = +$('#monVal').value || 0, oV = g_vMonVals[iV];
  const fmt = (v) => v == null ? '–' : num(oV[3] ? oV[3](v) : v, oV[2]);
  const strQ = $('#monFilter').value.trim().toLowerCase(), bOnly = $('#monFlagged').checked;
  let s = `<table><tr><th class="l">${T('group')}</th><th class="l">${T('first')}</th>${g_vP.map((p) => `<th><span class="swatch" style="background:${f_Colour(p)}"></span>${esc(p)}</th>`).join('')}</tr>`;
  for (const m of DATA.monsters) {
    if (bOnly && !m.flags.length) continue;
    const strName = f_MonName(m.group);
    if (strQ && !(m.group + ' ' + strName).toLowerCase().includes(strQ)) continue;
    s += `<tr><td class="l">${esc(strName)}${m.boss ? ` <span class="small">${T('boss')}</span>` : ''} <span class="small">${esc(m.group)}</span></td><td class="l">${esc(m.floor || '')}</td>`;
    for (const p of g_vP) {
      const c = m.by[p];
      const bFlag = c && p === DATA.design && ((oV[0] === 'attacks' && m.flags.includes('attacks')) || (oV[0] === 'hpShare' && m.flags.includes('hp')) || (oV[0] === 'n' && m.flags.includes('lost')));
      s += `<td class="${bFlag ? 'flag' : ''}">${c ? fmt(c[oV[0]]) + (c.lost ? ` <span class="small">✖${c.lost}</span>` : '') : ''}</td>`;
    }
    s += '</tr>';
  }
  $('#monsters').innerHTML = s + '</table>';
}
function f_RenderChallenges() {
  if (!DATA.challenges.length) { $('#challenges').innerHTML = `<div class="note">${T('noChal')}</div>`; return; }
  const c = T('chCols');
  let s = `<div class="scroll"><table><tr>${c.map((h) => `<th class="l">${h}</th>`).join('')}</tr>`;
  for (const x of DATA.challenges) s += `<tr><td class="l">${esc(x.profile)}</td><td>${x.seed}</td><td class="l">${esc(x.kind)}</td><td class="l">${esc(f_MonName(x.id || ''))}</td><td class="l">${esc(x.floor)}</td><td class="l">${esc(x.outcome)}</td></tr>`;
  $('#challenges').innerHTML = s + '</table></div>';
}
function f_RenderTxt() {
  const r = DATA.runs.find((x) => x.key === $('#txtRun').value) || DATA.runs[0];
  const q = $('#txtFilter').value.trim().toLowerCase();
  $('#txt').textContent = (r ? r.txt.filter((l) => !q || l.toLowerCase().includes(q)) : []).join('\n');
}
function f_ApplyLang() {
  document.documentElement.lang = g_strLang === 'zh' ? 'zh-Hant' : 'en';
  for (const e of document.querySelectorAll('[data-t]')) e.textContent = T(e.dataset.t);
  for (const e of document.querySelectorAll('[data-ph]')) e.placeholder = T(e.dataset.ph);
  $('#lang').textContent = T('langBtn');
  $('#sub').textContent = T('sub', DATA.batch, DATA.runs.length, DATA.profiles.length);
  const iF = $('#floorVal').value, iM = $('#monVal').value, sR = $('#txtRun').value;
  $('#floorVal').innerHTML = g_vFloorVals.map((v, i) => `<option value="${i}">${T(v[1])}</option>`).join(''); $('#floorVal').value = iF || '0';
  $('#monVal').innerHTML = g_vMonVals.map((v, i) => `<option value="${i}">${T(v[1])}</option>`).join(''); $('#monVal').value = iM || '0';
  $('#txtRun').innerHTML = DATA.runs.map((r) => `<option value="${esc(r.key)}">${esc(r.profile)} seed ${r.seed} · ${esc(r.stop)} · ${hms(r.gameMs)}${r.replay ? ' · ▶' : ''}</option>`).join('');
  if (sR) $('#txtRun').value = sR;
  f_RenderFind(); f_RenderProfiles(); f_RenderCharts(); f_RenderFloors(); f_RenderMonsters(); f_RenderChallenges(); f_RenderTxt();
}
$('#lang').addEventListener('click', () => { g_strLang = g_strLang === 'zh' ? 'en' : 'zh'; try { localStorage.setItem('toms.autoplayReport.lang', g_strLang); } catch (e) {} f_ApplyLang(); });
$('#theme').addEventListener('click', () => { const r = document.documentElement; const bDark = r.dataset.theme ? r.dataset.theme === 'dark' : matchMedia('(prefers-color-scheme: dark)').matches; r.dataset.theme = bDark ? 'light' : 'dark'; });
$('#floorVal').addEventListener('change', f_RenderFloors);
$('#monVal').addEventListener('change', f_RenderMonsters);
$('#monFlagged').addEventListener('change', f_RenderMonsters);
$('#monFilter').addEventListener('input', f_RenderMonsters);
$('#txtRun').addEventListener('change', f_RenderTxt);
$('#txtFilter').addEventListener('input', f_RenderTxt);
f_ApplyLang();
</script>
</body>
</html>
'''

if __name__ == '__main__':
    sys.exit(main())
