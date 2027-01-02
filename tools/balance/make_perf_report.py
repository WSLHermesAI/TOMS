#!/usr/bin/env python3
"""make_perf_report.py -- a recorded run's performance page (docs/engine/35_PERF_RECORDING.md).

    python tools/balance/make_perf_report.py <run folder> [--out page.html]

Reads <run folder>/perf.jsonl (written by toms_game --perf-record) and its result.json, and writes perf_report.html beside
them: FPS, frame times, video memory, RAM, draws and triangles over the whole run, each file over 100 KB loaded or let go, the
worst moments, and the run's video (perf_video.mp4, by its name: keep the two together) on the same timeline. One file, local,
nothing fetched. The page itself is perf_report_page.html beside this program."""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
g_strMark = '/*THE RUN*/null'


def f_Short(l_strFile, l_strAssets):
    """A file as the project names it: without the way to the asset folder."""
    l_strFile = l_strFile.replace('\\', '/')
    l_strRoot = l_strAssets.replace('\\', '/').rstrip('/') + '/'
    return l_strFile[len(l_strRoot):] if len(l_strRoot) > 1 and l_strFile.lower().startswith(l_strRoot.lower()) else l_strFile


def f_Read(l_strDir):
    """perf.jsonl as the page wants it. A run cut short may end in half a line: what is whole is used."""
    l_jRun, l_vRows, l_vPlaces, l_vSlow, l_vEvents, l_vFiles = {}, [], [], [], [], []
    l_mapFile, l_jVideo, l_dEnd, l_bEnded = {}, {}, 0.0, False
    with open(os.path.join(l_strDir, 'perf.jsonl'), encoding='utf-8', errors='replace') as l_oF:
        for l_strLine in l_oF:
            try:
                l_jL = json.loads(l_strLine)
                l_strK = l_jL['k']
                if l_strK == 'run':
                    l_jRun = l_jL
                elif l_strK == 'video':
                    l_jVideo = {l_strN: l_jL[l_strN] for l_strN in ('t', 'fps', 'no') if l_strN in l_jL}
                elif l_strK == 's' and len(l_jL['v']) >= 14:
                    l_vRows.append(l_jL['v'])
                    l_dEnd = max(l_dEnd, l_jL['v'][1])
                elif l_strK == 'c':
                    l_vPlaces.append([l_jL['t'], l_jL['state'], l_jL['floor'], l_jL['foes'], 1 if l_jL['hidden'] else 0])
                elif l_strK == 'slow':
                    l_vSlow.append([l_jL['t'], l_jL['ms'], l_jL['gpu'], l_jL['top']])
                elif l_strK == 'r':
                    l_strFile = f_Short(l_jL['f'], l_jRun.get('assets', ''))
                    l_iFile = l_mapFile.setdefault(l_strFile, len(l_vFiles))
                    if l_iFile == len(l_vFiles):
                        l_vFiles.append(l_strFile)
                    l_vEvents.append([l_jL['t'], l_jL['add'], 1 if l_jL['in'] == 'vram' else 0, l_jL['b'], l_iFile])
                elif l_strK == 'end':
                    l_bEnded = True
            except (ValueError, KeyError, TypeError):
                continue
    l_vEvents.sort(key=lambda l_vE: l_vE[0])
    l_strVideo = os.path.join(l_strDir, 'perf_video.mp4')
    if 'no' not in l_jVideo and not (os.path.isfile(l_strVideo) and os.path.getsize(l_strVideo) > 0):
        l_jVideo = {'no': 'perf_video.mp4 is not in the folder'}
    l_jParams, l_jResult = {}, {}
    for l_strName in ('result.json', 'profile.json'):   # (stopped by hand: no result, its settings all the same)
        try:
            with open(os.path.join(l_strDir, l_strName), encoding='utf-8') as l_oF:
                l_jAll = json.load(l_oF)
            l_jParams = l_jAll.get('params', {}) if l_strName == 'result.json' else l_jAll
            l_jResult = l_jAll.get('result', {}) if l_strName == 'result.json' else {}
            break
        except (OSError, ValueError, AttributeError):
            continue
    return {'name': os.path.basename(os.path.abspath(l_strDir)), 'renderer': l_jRun.get('renderer', ''), 'window': l_jRun.get('window', []),
            'least': l_jRun.get('least', 102400), 'end': l_dEnd, 'ended': l_bEnded, 'video': l_jVideo, 'rows': l_vRows, 'places': l_vPlaces,
            'slow': l_vSlow, 'files': l_vFiles, 'events': l_vEvents, 'player': l_jParams.get('name', ''), 'seed': l_jParams.get('seed', ''),
            'speed': l_jParams.get('speed', 1), 'stop': l_jResult.get('stop', '')}


def main():
    l_oA = argparse.ArgumentParser(description='A recorded run\'s performance page')
    l_oA.add_argument('folder')
    l_oA.add_argument('--out')
    l_oArgs = l_oA.parse_args()
    if not os.path.isfile(os.path.join(l_oArgs.folder, 'perf.jsonl')):
        print('no perf.jsonl in %s: the run was not recorded' % l_oArgs.folder)
        return 1
    l_jRun = f_Read(l_oArgs.folder)
    if not l_jRun['rows']:
        print('perf.jsonl has no numbers: the game ended before its first frame (see run.log)')
        return 1
    with open(os.path.join(HERE, 'perf_report_page.html'), encoding='utf-8') as l_oF:
        l_strPage = l_oF.read()
    if l_strPage.count(g_strMark) != 1:
        print('perf_report_page.html has no place for the run')
        return 1
    l_strData = json.dumps(l_jRun, ensure_ascii=False, separators=(',', ':')).replace('<', '\\u003c')   # (never ends the script)
    l_strOut = l_oArgs.out or os.path.join(l_oArgs.folder, 'perf_report.html')
    with open(l_strOut, 'w', encoding='utf-8', newline='\n') as l_oF:
        l_oF.write(l_strPage.replace(g_strMark, l_strData))
    print('wrote %s (%d rows, %d files)' % (l_strOut, len(l_jRun['rows']), len(l_jRun['files'])))
    return 0


if __name__ == '__main__':
    sys.exit(main())
