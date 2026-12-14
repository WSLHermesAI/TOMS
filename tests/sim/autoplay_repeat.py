#!/usr/bin/env python3
"""autoplay_repeat.py <toms_game.exe> <work folder> -- an offscreen auto-play run is repeatable (docs/gameplay/34 §4).

Runs the same short climb (average_70, seed 3, up to F06) twice with `--sim` (updates only, nothing drawn) and once with
`--sim-draw` (drawn): all three must give the same fights and floors. A different seed must give another run.
The first run's record (run.sqlite) is then played back with `--replay-check`: the game must go the same way to the end
(docs/gameplay/34 §6), its saved states made again the same as it passes them. Then `--replay-check-states`: from each saved
state (every 5 game minutes, §6.7) restored in turn, the game must go the same way to the end too.
"""
import json
import os
import sqlite3
import subprocess
import sys

PROFILE = {'name': 'repeat_test', 'success': 0.7, 'detour': 0.6, 'loot': 0.9, 'thinkMs': 400, 'playMs': 1000,
           'stopAt': 'F06', 'seed': 3, 'speed': 8, 'maxMinutes': 30}


def f_Run(l_strExe, l_strWork, l_strName, l_vExtra):
    l_strDir = os.path.join(l_strWork, l_strName)
    os.makedirs(os.path.join(l_strDir, 'save'), exist_ok=True)
    l_strP = os.path.join(l_strDir, 'profile.json')
    with open(l_strP, 'w', encoding='utf-8') as l_oF:
        json.dump(PROFILE, l_oF)
    l_mapEnv = dict(os.environ, TOMS_SAVE_DIR=os.path.join(l_strDir, 'save'))
    with open(os.path.join(l_strDir, 'run.log'), 'w', encoding='utf-8') as l_oLog:
        l_iExit = subprocess.call([l_strExe, '--autoplay=' + l_strP, '--autoplay-out=' + l_strDir] + l_vExtra,
                                  stdout=l_oLog, stderr=subprocess.STDOUT, env=l_mapEnv, timeout=600)
    if l_iExit != 0:
        sys.exit('autoplay_repeat: %s exited with %d (see %s)' % (l_strName, l_iExit, l_strDir))
    with open(os.path.join(l_strDir, 'result.json'), encoding='utf-8') as l_oF:
        return json.load(l_oF)


def main():
    l_strExe, l_strWork = sys.argv[1], sys.argv[2]
    l_jA = f_Run(l_strExe, l_strWork, 'a', ['--sim'])
    l_jB = f_Run(l_strExe, l_strWork, 'b', ['--sim'])
    l_jC = f_Run(l_strExe, l_strWork, 'c_drawn', ['--sim-draw'])
    l_jD = f_Run(l_strExe, l_strWork, 'd_seed4', ['--sim', '--sim-seed=4'])
    l_bOk = True
    print('run a: %s, %d fights, game %d ms' % (l_jA['result'].get('stop'), len(l_jA['fights']), l_jA['result'].get('gameMs', 0)))
    if not l_jA['fights']:
        print('FAIL: no fight in the run'); l_bOk = False
    for l_strN, l_jX in (('b (again)', l_jB), ('c (drawn)', l_jC)):
        l_bSame = l_jX['fights'] == l_jA['fights'] and l_jX['floors'] == l_jA['floors']
        print('%s: %s' % (l_strN, 'the same' if l_bSame else 'DIFFERENT'))
        l_bOk = l_bOk and l_bSame
    l_bOther = l_jD['fights'] != l_jA['fights']
    print('d (seed 4): %s' % ('another run' if l_bOther else 'THE SAME as seed 3'))
    l_strA = os.path.join(l_strWork, 'a')
    l_bReplay = os.path.isfile(os.path.join(l_strA, 'run.sqlite'))
    if not l_bReplay:
        print('FAIL: run a wrote no run.sqlite')
    else:
        l_mapEnv = dict(os.environ, TOMS_SAVE_DIR=os.path.join(l_strWork, 'replay_save'))
        os.makedirs(l_mapEnv['TOMS_SAVE_DIR'], exist_ok=True)
        l_oP = subprocess.run([l_strExe, '--replay=' + l_strA, '--replay-check'], capture_output=True, text=True,
                              env=l_mapEnv, timeout=600)
        l_vLines = [l for l in (l_oP.stdout + l_oP.stderr).splitlines() if l.startswith('[replay]')]
        print('replay of a: exit %d, %s' % (l_oP.returncode, l_vLines[-1] if l_vLines else '(no replay line)'))
        l_bReplay = l_oP.returncode == 0 and bool(l_vLines)
        # its saved states (§6.7): at least one, and from each the game goes the same way
        with sqlite3.connect(os.path.join(l_strA, 'run.sqlite')) as l_oDb:
            l_iStates = l_oDb.execute('SELECT COUNT(*) FROM states').fetchone()[0]
        l_oP = subprocess.run([l_strExe, '--replay-check-states=' + l_strA], capture_output=True, text=True, env=l_mapEnv, timeout=600)
        l_vLines = [l for l in (l_oP.stdout + l_oP.stderr).splitlines() if l.startswith('[replay]')]
        print('from its %d saved state(s): exit %d, %s' % (l_iStates, l_oP.returncode, l_vLines[-1] if l_vLines else '(no replay line)'))
        if l_iStates == 0:
            print('FAIL: run a saved no state')
        l_bReplay = l_bReplay and l_iStates > 0 and l_oP.returncode == 0 and bool(l_vLines)
    return 0 if l_bOk and l_bOther and l_bReplay else 1


if __name__ == '__main__':
    sys.exit(main())
