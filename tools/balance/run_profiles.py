#!/usr/bin/env python3
"""run_profiles.py -- every auto-play profile (and several seeds), run offscreen, then the analysis page (docs/gameplay/34 §4, §7).

    python tools/balance/run_profiles.py                      every profile of assets/data/autoplay.json, seed 1
    python tools/balance/run_profiles.py --seeds 1-5          seeds 1 to 5 (also "1,4,9")
    python tools/balance/run_profiles.py --profiles average_70,master_100 --stop-at F20 --jobs 4
    python tools/balance/run_profiles.py --grant-flags c4.slime_king --grant-items key_red
    python tools/balance/run_profiles.py --no-report          the runs only

Each run is the game itself, hidden, silent and drawing nothing (`toms_game --sim`): updates only, at a fixed 33 ms
step, as fast as the CPU goes; the same profile and seed give the same run. Its folder is
log/autoplay/<yyyymmdd_hhmmss>_<n>_<profile>_s<seed>/ (git-ignored): profile.json, result.json, run.txt, run.sqlite,
run.log (its console) and save/ (its own saves, TOMS_SAVE_DIR: the player's are never touched). The F7 panel and
docs/gameplay/balance/autoplay_results.html read the same folders.

At the end it runs tools/balance/make_autoplay_report.py (log/autoplay/report.html) unless --no-report.
"""
import argparse
import datetime
import json
import os
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = os.path.join(ROOT, 'assets', 'data', 'autoplay.json')
OUT = os.path.join(ROOT, 'log', 'autoplay')
EXES = [os.path.join(ROOT, 'Build', l_strP, 'bin', 'toms_game.exe') for l_strP in ('windows-release', 'windows-relwithdebinfo', 'windows-debug')]


def f_Seeds(l_strS):
    """'3' -> [3]; '1-5' -> [1..5]; '1,4,9' -> [1, 4, 9]"""
    l_vOut = []
    for l_strPart in l_strS.split(','):
        if '-' in l_strPart:
            l_iA, l_iB = (int(x) for x in l_strPart.split('-', 1))
            l_vOut += list(range(l_iA, l_iB + 1))
        elif l_strPart.strip():
            l_vOut.append(int(l_strPart))
    return l_vOut


def f_Exe(l_strGiven):
    if l_strGiven:
        return l_strGiven
    for l_strE in EXES:
        if os.path.isfile(l_strE):
            return l_strE
    sys.exit('run_profiles: no toms_game.exe under Build/ (build it first: tools\\build.cmd)')


def f_Profiles(l_vNames):
    with open(DATA, encoding='utf-8') as l_oF:
        l_jA = json.load(l_oF)
    l_jDef = l_jA.get('defaults', {})
    l_vP = [l_j for l_j in l_jA.get('profiles', []) if not l_vNames or l_j.get('name') in l_vNames]
    l_vMissing = [n for n in l_vNames if n not in {l_j.get('name') for l_j in l_vP}]
    if l_vMissing:
        sys.exit('run_profiles: no profile %s in assets/data/autoplay.json' % ', '.join(l_vMissing))
    return [dict(l_jDef, **l_j, speed=l_jA.get('offscreenSpeed', 8)) for l_j in l_vP]


def f_Run(l_strExe, l_jP, l_strDir):
    os.makedirs(os.path.join(l_strDir, 'save'), exist_ok=True)
    l_strProfile = os.path.join(l_strDir, 'profile.json')
    with open(l_strProfile, 'w', encoding='utf-8') as l_oF:
        json.dump(l_jP, l_oF, indent=2)
    l_mapEnv = dict(os.environ, TOMS_SAVE_DIR=os.path.join(l_strDir, 'save'))
    l_fT0 = time.time()
    with open(os.path.join(l_strDir, 'run.log'), 'w', encoding='utf-8') as l_oLog:
        l_iExit = subprocess.call([l_strExe, '--sim', '--autoplay=' + l_strProfile, '--autoplay-out=' + l_strDir],
                                  stdout=l_oLog, stderr=subprocess.STDOUT, env=l_mapEnv, cwd=ROOT)
    l_strStop = '?'
    try:
        with open(os.path.join(l_strDir, 'result.json'), encoding='utf-8') as l_oF:
            l_jR = json.load(l_oF)['result']
        l_strStop = '%s, game %d min, %s' % (l_jR.get('stop', ''), l_jR.get('gameMs', 0) // 60000, 'F%02d' % l_jR.get('maxFloor', 0))
    except (OSError, ValueError, KeyError):
        l_strStop = 'no result.json'
    return l_iExit, time.time() - l_fT0, l_strStop


def main():
    l_oA = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    l_oA.add_argument('--profiles', default='', help='names, comma separated (default: every profile)')
    l_oA.add_argument('--seeds', default='1')
    l_oA.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) // 2))
    l_oA.add_argument('--stop-at', default='', help='a floor id: each run stops on reaching it')
    l_oA.add_argument('--max-minutes', type=int, default=0, help='the most game time a run')
    l_oA.add_argument('--grant-flags', default='', help='run flags given at the start, comma separated')
    l_oA.add_argument('--grant-items', default='', help='items given at the start, comma separated')
    l_oA.add_argument('--exe', default='')
    l_oA.add_argument('--no-report', action='store_true')
    l_oArgs = l_oA.parse_args()
    l_strExe = f_Exe(l_oArgs.exe)
    l_vNames = [n for n in l_oArgs.profiles.split(',') if n]
    l_vJobs = []
    l_strStamp = datetime.datetime.now().strftime('%Y%m%d_%H%M%S')
    for l_jP in f_Profiles(l_vNames):
        for l_iSeed in f_Seeds(l_oArgs.seeds):
            l_jRun = dict(l_jP, seed=l_iSeed)
            if l_oArgs.stop_at:
                l_jRun['stopAt'] = l_oArgs.stop_at
            if l_oArgs.max_minutes:
                l_jRun['maxMinutes'] = l_oArgs.max_minutes
            if l_oArgs.grant_flags or l_oArgs.grant_items:
                l_jRun['grant'] = {'flags': [f for f in l_oArgs.grant_flags.split(',') if f],
                                   'items': [i for i in l_oArgs.grant_items.split(',') if i]}
            l_strDir = os.path.join(OUT, '%s_%d_%s_s%d' % (l_strStamp, len(l_vJobs) + 1, l_jP['name'], l_iSeed))
            l_vJobs.append((l_jRun, l_strDir))
    print('run_profiles: %d runs, %d at a time, %s' % (len(l_vJobs), l_oArgs.jobs, os.path.relpath(l_strExe, ROOT)))
    l_fT0 = time.time()
    with ThreadPoolExecutor(max_workers=l_oArgs.jobs) as l_oPool:
        l_vFut = [(l_jR, l_strD, l_oPool.submit(f_Run, l_strExe, l_jR, l_strD)) for l_jR, l_strD in l_vJobs]
        l_iBad = 0
        for l_jR, l_strD, l_oF in l_vFut:
            l_iExit, l_fSec, l_strStop = l_oF.result()
            l_iBad += l_iExit != 0
            print('  %-14s seed %-3d %6.1f s  %s%s' % (l_jR['name'], l_jR['seed'], l_fSec, l_strStop, '' if l_iExit == 0 else '  (exit %d)' % l_iExit))
    print('run_profiles: done in %.0f s -> %s' % (time.time() - l_fT0, os.path.relpath(OUT, ROOT)))
    if not l_oArgs.no_report:
        subprocess.call([sys.executable, os.path.join(ROOT, 'tools', 'balance', 'make_autoplay_report.py'), '--batch', l_strStamp], cwd=ROOT)
    return 1 if l_iBad else 0


if __name__ == '__main__':
    sys.exit(main())
