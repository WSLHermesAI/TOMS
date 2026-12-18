#!/usr/bin/env python3
"""autoplay_target.py <toms_game.exe> <work folder> [quick check .json ...] [--watch] -- quick checks (docs/gameplay/34 §3.7).

Each quick check is an auto-play profile with a target ("until": a run flag, e.g. chest.opened.chest_f05): a new game
plays by itself until the game sets that flag, then stops with "target reached: <flag>". Offscreen (`--sim`, nothing drawn,
silent) it passes when every check reaches its target; it says where each stopped otherwise.
With no check named: every tests/sim/quick_checks/*.json. --watch: on screen instead, at the check's "speed" (the F7
panel's Pause / Continue and the Pause key work there); the window closes when it stops.
Run from anywhere; the game runs in assets/, its save in <work folder>/<check>/save.
"""
import glob
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.normpath(os.path.join(HERE, '..', '..', 'assets'))


def f_Run(l_strExe, l_strWork, l_strCheck, l_bWatch):
    with open(l_strCheck, encoding='utf-8') as l_oF:
        l_jP = json.load(l_oF)
    l_strName = l_jP.get('name') or os.path.splitext(os.path.basename(l_strCheck))[0]
    l_strDir = os.path.join(l_strWork, l_strName)
    os.makedirs(os.path.join(l_strDir, 'save'), exist_ok=True)
    l_mapEnv = dict(os.environ, TOMS_SAVE_DIR=os.path.join(l_strDir, 'save'))
    l_vArgs = [l_strExe, '--autoplay=' + os.path.abspath(l_strCheck), '--autoplay-out=' + l_strDir]
    l_vArgs += ['--autoplay-quit'] if l_bWatch else ['--sim']
    with open(os.path.join(l_strDir, 'run.log'), 'w', encoding='utf-8') as l_oLog:
        l_iExit = subprocess.call(l_vArgs, stdout=l_oLog, stderr=subprocess.STDOUT, env=l_mapEnv, cwd=ASSETS, timeout=1800)
    l_strResult = os.path.join(l_strDir, 'result.json')
    if l_iExit != 0 or not os.path.exists(l_strResult):
        return l_strName, False, 'exited with %d, no result (see %s)' % (l_iExit, l_strDir)
    with open(l_strResult, encoding='utf-8') as l_oF:
        l_jR = json.load(l_oF).get('result', {})
    l_strStop = l_jR.get('stop', '')
    l_strUntil = l_jP.get('until', '')
    l_bOk = bool(l_strUntil) and l_strStop == 'target reached: ' + l_strUntil
    return l_strName, l_bOk, '%s (highest floor %s, %d fights, game time %.1f min)' % (
        l_strStop, l_jR.get('maxFloor'), l_jR.get('fights', 0), l_jR.get('gameMs', 0) / 60000.0)


def main():
    l_vArgs = [l_s for l_s in sys.argv[1:] if l_s != '--watch']
    l_bWatch = '--watch' in sys.argv[1:]
    if len(l_vArgs) < 2:
        sys.exit(__doc__)
    l_strExe, l_strWork = os.path.abspath(l_vArgs[0]), os.path.abspath(l_vArgs[1])
    l_vChecks = l_vArgs[2:] or sorted(glob.glob(os.path.join(HERE, 'quick_checks', '*.json')))
    l_iFail = 0
    for l_strCheck in l_vChecks:
        l_strName, l_bOk, l_strWhat = f_Run(l_strExe, l_strWork, l_strCheck, l_bWatch)
        print('%s %s: %s' % ('ok  ' if l_bOk else 'FAIL', l_strName, l_strWhat))
        l_iFail += 0 if l_bOk else 1
    sys.exit(1 if l_iFail else 0)


if __name__ == '__main__':
    main()
