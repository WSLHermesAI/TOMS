#!/usr/bin/env python3
"""make_autoplay_report_test.py -- the analysis page from two made-up runs (docs/gameplay/34 §7): the latest batch is
read, the profiles are compared, a monster over its attack target and a level off its line are flagged, a challenge is
listed apart, and the page carries its data. Exits 0 on success."""
import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))


def f_Run(l_strRoot, l_strName, l_strProfile, l_iSeed, l_iAttacks, l_iLv):
    l_strDir = os.path.join(l_strRoot, l_strName)
    os.makedirs(l_strDir)
    l_jR = {
        'version': 1, 'game': 'test',
        'params': {'name': l_strProfile, 'seed': l_iSeed, 'success': 0.7},
        'result': {'stop': 'reached F02', 'gameMs': 120000, 'maxFloor': 2, 'lv': l_iLv, 'deaths': 0, 'itemsUsed': 1, 'hpLost': 30, 'attacks': 12},
        'floors': [{'floor': 'F01', 'n': 1, 'start': 0, 'ms': 60000, 'fights': 2, 'exp': 20, 'gold': 5, 'lvStart': 1, 'lvEnd': l_iLv,
                    'hpLost': 30, 'itemsUsed': 1, 'deaths': 0, 'heroIn': {'maxhp': 100}}],
        'fights': [{'floor': 'F01', 'monsters': 'slime', 'start': 1000, 'ms': 5000, 'lv': 1, 'hpLost': 10, 'attacks': l_iAttacks, 'won': True, 'hp': 90},
                   {'floor': 'F01', 'monsters': 'dragon', 'start': 9000, 'ms': 9000, 'lv': 1, 'hpLost': 20, 'attacks': 40, 'won': True, 'hp': 70, 'challenge': True}],
        'challenges': [{'kind': 'monster', 'id': 'dragon', 'floor': 'F01', 'outcome': 'won'}],
    }
    with open(os.path.join(l_strDir, 'result.json'), 'w', encoding='utf-8') as l_oF:
        json.dump(l_jR, l_oF)
    with open(os.path.join(l_strDir, 'run.txt'), 'w', encoding='utf-8') as l_oF:
        l_oF.write('0:00:00 F01 enter (Lv 1, HP 100/100)\n0:00:01 F01 fight slime: won\n')


def main():
    l_iFail = 0
    with tempfile.TemporaryDirectory() as l_strRoot:
        f_Run(l_strRoot, '20260101_000000_1_average_70_s1', 'average_70', 1, 3, 1)       # an older batch: not read
        f_Run(l_strRoot, '20260102_000000_1_average_70_s1', 'average_70', 1, 12, 9)      # 12 attacks (> 8), Lv 9 on F01
        f_Run(l_strRoot, '20260102_000000_2_master_100_s1', 'master_100', 1, 2, 2)
        l_strOut = os.path.join(l_strRoot, 'report.html')
        l_oP = subprocess.run([sys.executable, os.path.join(HERE, 'make_autoplay_report.py'), '--root', l_strRoot, '--out', l_strOut],
                              capture_output=True, text=True, encoding='utf-8')
        print(l_oP.stdout.strip())
        if l_oP.returncode != 0 or not os.path.isfile(l_strOut):
            print('FAIL: no page (%d): %s' % (l_oP.returncode, l_oP.stderr)); return 1
        def f_Check(l_bOk, l_strWhat):
            nonlocal l_iFail
            if not l_bOk:
                print('FAIL: ' + l_strWhat); l_iFail += 1
        f_Check('2 runs of 2 profiles (batch 20260102_000000)' in l_oP.stdout, 'the latest batch only, 2 profiles')
        f_Check('slime on F01 (average_70): attacks' in l_oP.stdout, 'the slime flagged: more attacks than its target')
        f_Check('level is off its target on 1 floors (F01)' in l_oP.stdout, 'Lv 9 at the end of F01 is off its line')
        f_Check('dragon on F01' not in l_oP.stdout, 'a challenge fight is not measured with the monsters')
        with open(l_strOut, encoding='utf-8') as l_oF:
            l_strHtml = l_oF.read()
        f_Check('"challenges":[{' in l_strHtml and '"master_100"' in l_strHtml, 'the page holds the challenges and both profiles')
        f_Check('/*DATA*/' not in l_strHtml, 'the data is in the page')
        # --runs: only those, from any batch
        l_oP = subprocess.run([sys.executable, os.path.join(HERE, 'make_autoplay_report.py'), '--root', l_strRoot, '--out', l_strOut,
                               '--runs', '20260101_000000_1_average_70_s1', '20260102_000000_2_master_100_s1'], capture_output=True, text=True, encoding='utf-8')
        with open(l_strOut, encoding='utf-8') as l_oF:
            l_strHtml = l_oF.read()
        f_Check(l_oP.returncode == 0 and '2 runs of 2 profiles (batch ticked)' in l_oP.stdout, '--runs: the two named runs')
        f_Check('20260101_000000_1_average_70_s1' in l_strHtml and '20260102_000000_1_average_70_s1' not in l_strHtml, '--runs: no other run')
    print('make_autoplay_report_test: %s' % ('ok' if l_iFail == 0 else '%d failed' % l_iFail))
    return 1 if l_iFail else 0


if __name__ == '__main__':
    sys.exit(main())
