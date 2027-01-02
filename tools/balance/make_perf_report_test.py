#!/usr/bin/env python3
"""make_perf_report_test.py -- a recorded run's page from a made-up record (docs/engine/35): its numbers, places, slow frames and
files are in it, files named as the project names them, a name cannot end the page's script, a half line at the end and a
missing video are borne, and a folder with no record is refused. Exits 0 on success."""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TMP = os.path.join(HERE, '..', '..', 'Build', 'tmp', 'perf_report_test')
g_strAssets = 'D:/x/assets/media'


def f_Make(l_strDir):
    return subprocess.run([sys.executable, os.path.join(HERE, 'make_perf_report.py'), l_strDir], capture_output=True, text=True)


def main():
    import shutil
    shutil.rmtree(TMP, ignore_errors=True)
    l_strRun, l_strEmpty = os.path.join(TMP, 'run'), os.path.join(TMP, 'none')
    os.makedirs(l_strRun)
    os.makedirs(l_strEmpty)
    l_vLines = [
        {'k': 'run', 'row': 0.1, 'least': 102400, 'renderer': 'test', 'window': [1280, 720], 'assets': g_strAssets},
        {'k': 'video', 't': 0.01, 'fps': 10},
        {'k': 'c', 't': 0.0, 'state': 'Explore', 'floor': 'F01', 'foes': '', 'hidden': False},
        {'k': 'r', 't': 0.05, 'add': 1, 'in': 'vram', 'b': 5000000, 'f': g_strAssets + '/actors3d/hero.glb'},
        {'k': 'r', 't': 0.15, 'add': 0, 'in': 'ram', 'b': 300000, 'f': '(made </script>)'},
        {'k': 's', 'v': [0.0, 0.1, 10, 10.0, 12.0, 3.0, 4.0, 5.0, 200, 1000000, 800.0, 500.0, 1500.0, 7.0]},
        {'k': 'slow', 't': 0.2, 'ms': 90.0, 'gpu': 5.0, 'top': [['update.game', 80.0]]},
        {'k': 's', 'v': [0.1, 0.2, 1, 90.0, 90.0, 85.0, 85.0, 5.0, 200, 1000000, 800.0, 500.0, 1500.0, 0.0]}]
    with open(os.path.join(l_strRun, 'perf.jsonl'), 'w', encoding='utf-8') as l_oF:
        l_oF.write('\n'.join(json.dumps(l_jL) for l_jL in l_vLines) + '\n{"k":"s","v":[0.2,0')
    with open(os.path.join(l_strRun, 'result.json'), 'w', encoding='utf-8') as l_oF:
        json.dump({'params': {'name': 'average_70', 'seed': 3, 'speed': 1}, 'result': {'stop': 'reached F02'}}, l_oF)
    l_iFail = 0

    def f_Check(l_bOk, l_strWhat):
        nonlocal l_iFail
        if not l_bOk:
            l_iFail += 1
            print('FAIL: ' + l_strWhat)

    l_oP = f_Make(l_strRun)
    f_Check(l_oP.returncode == 0, 'the page is made: ' + l_oP.stdout + l_oP.stderr)
    l_strPage = ''
    if l_oP.returncode == 0:
        with open(os.path.join(l_strRun, 'perf_report.html'), encoding='utf-8') as l_oF:
            l_strPage = l_oF.read()
    l_oM = re.search(r'^const R=(.*);$', l_strPage, re.M)
    f_Check(l_oM is not None and l_strPage.count('</script>') == 1, 'its numbers are in one script, which no name ends')
    if l_oM:
        l_jR = json.loads(l_oM.group(1))
        f_Check(len(l_jR['rows']) == 2 and l_jR['end'] == 0.2 and not l_jR['ended'], 'the whole rows, without the half line')
        f_Check(l_jR['files'] == ['actors3d/hero.glb', '(made </script>)'], 'files without the way to the asset folder')
        f_Check(l_jR['events'] == [[0.05, 1, 1, 5000000, 0], [0.15, 0, 0, 300000, 1]], 'what was loaded and let go')
        f_Check(l_jR['places'] == [[0.0, 'Explore', 'F01', '', 0]] and l_jR['slow'][0][1] == 90.0, 'the place and the slow frame')
        f_Check('no' in l_jR['video'], 'no video in the folder: it says so')
        f_Check(l_jR['player'] == 'average_70' and l_jR['stop'] == 'reached F02', 'who played, and how it ended')
    f_Check('http://' not in l_strPage and 'https://' not in l_strPage, 'nothing from the net')
    f_Check(f_Make(l_strEmpty).returncode == 1, 'a folder with no record is refused')
    shutil.rmtree(TMP, ignore_errors=True)
    print('make_perf_report_test: %s' % ('%d failed' % l_iFail if l_iFail else 'ok'))
    return 1 if l_iFail else 0


if __name__ == '__main__':
    sys.exit(main())
