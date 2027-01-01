#!/usr/bin/env python3
"""apply_dq3_curve.py -- DQ3 HD-2D's number curve onto our monsters, and the hero's level table (docs/gameplay/34 §2).

    python tools/balance/apply_dq3_curve.py            write enemies.json, stats.json, adjustableParameters.json
    python tools/balance/apply_dq3_curve.py --dry-run  only print what would change
    python tools/balance/apply_dq3_curve.py --only-hp-above   only the HP of model.json "hpAbove" (Q222), nothing else

  assets/data/enemies.json   each monster on the curve gets "hp", "atk", "def", "exp", "gold" (the rest of it untouched:
                             its name, look, attacks, moves, magic, drops, attack clock)
  assets/data/stats.json     levelUp "table": each level's EXP to the next and the hero's ATK, DEF and max HP there
  docs/gameplay/balance/adjustableParameters.json   every value changed: what, old -> new, when, by which tool (Q193)

Run it again after a floor's monsters change: the same data gives the same numbers. Then run
tools/balance/expected_run.py (the calculator page) and tools/balance/make_dq3_doc.py (doc 35).
"""
import datetime
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import balance_lib as B   # noqa: E402

FIELDS = ('hp', 'atk', 'def', 'exp', 'gold')
LOG = os.path.join(B.ROOT, 'docs', 'gameplay', 'balance', 'adjustableParameters.json')
TOOL = 'tools/balance/apply_dq3_curve.py'


def f_Read(l_strPath):
    with open(l_strPath, encoding='utf-8', newline='') as l_oF:
        l_strRaw = l_oF.read()
    return l_strRaw, ('\r\n' if '\r\n' in l_strRaw else '\n')


def f_Write(l_strPath, l_strText):
    with open(l_strPath, 'w', encoding='utf-8', newline='') as l_oF:
        l_oF.write(l_strText)


def f_HpAbove(l_mapStats, l_oT, l_jModel):
    """model.json "hpAbove": the normal monsters first met above a floor have more HP, but those in "except". Gives back their ids."""
    l_jA = l_jModel['hpAbove']
    l_vIds = [k for k in l_mapStats if l_oT['role'][k] == 'normal' and l_oT['first'][k] > l_jA['floor']]
    for l_strId in l_vIds:
        if l_strId not in l_jA.get('except', []):
            l_mapStats[l_strId]['hp'] = round(l_mapStats[l_strId]['hp'] * l_jA['times'])
    return l_vIds


def f_Variety(l_jModel):
    """model.json "variety": the ATK set by hand over the curve's ({monster: atk}), the slow and heavy ones included."""
    l_jV = l_jModel.get('variety', {})
    return {**l_jV.get('earlyAtk', {}), **{k: v['atk'] for k, v in l_jV.get('slow', {}).items()}}


def f_ApplyEnemies(l_mapStats, l_bDry, l_vFields=FIELDS):
    """Sets the fields inside each monster's block, as text (the file keeps its own layout)."""
    l_strPath = os.path.join(B.DATA, 'enemies.json')
    l_strRaw, l_strNl = f_Read(l_strPath)
    l_vLines = l_strRaw.split(l_strNl)
    l_vChanges = []
    for l_strId, l_jV in l_mapStats.items():
        l_iStart = l_vLines.index('  %s: {' % json.dumps(l_strId))
        l_iEnd = next(l_i for l_i in range(l_iStart + 1, len(l_vLines)) if l_vLines[l_i].startswith('  }'))
        for l_strF in l_vFields:
            # the field of the monster itself: a line of its block, the key at the line's start or after "hp": 48,
            l_oRe = re.compile(r'(?:^    |, )"%s":\s*(-?\d+(?:\.\d+)?)' % l_strF)
            for l_i in range(l_iStart + 1, l_iEnd):
                l_oM = l_oRe.search(l_vLines[l_i]) if l_vLines[l_i].startswith('    "') else None
                if l_oM and l_vLines[l_i].count('{') == l_vLines[l_i].count('}') and '[' not in l_vLines[l_i][:l_oM.start(1)]:
                    l_strOld = l_oM.group(1)
                    l_iNew = int(l_jV[l_strF])
                    if float(l_strOld) != l_iNew:
                        l_vChanges.append({'file': 'assets/data/enemies.json', 'id': l_strId, 'field': l_strF,
                                           'old': json.loads(l_strOld), 'new': l_iNew})
                        l_vLines[l_i] = l_vLines[l_i][:l_oM.start(1)] + str(l_iNew) + l_vLines[l_i][l_oM.end(1):]
                    break
            else:
                sys.exit('apply_dq3_curve: %s has no "%s" line' % (l_strId, l_strF))
    l_strOut = l_strNl.join(l_vLines)
    l_jCheck = json.loads(l_strOut)
    for l_strId, l_jV in l_mapStats.items():
        for l_strF in l_vFields:
            assert l_jCheck[l_strId][l_strF] == int(l_jV[l_strF]), (l_strId, l_strF)
    if not l_bDry:
        f_Write(l_strPath, l_strOut)
    return l_vChanges


def f_ApplyStats(l_vTable, l_bDry):
    """stats.json levelUp "table", one level a line, after "points"; the old table first goes."""
    l_strPath = os.path.join(B.DATA, 'stats.json')
    l_strRaw, l_strNl = f_Read(l_strPath)
    l_jOld = json.loads(l_strRaw)
    l_vLines = l_strRaw.split(l_strNl)
    if '    "table": [' in l_vLines:   # the table written before
        l_i = l_vLines.index('    "table": [')
        l_j = next(k for k in range(l_i, len(l_vLines)) if l_vLines[k] == '    ]')
        del l_vLines[l_i:l_j + 1]
        if l_vLines[l_i - 1].endswith(','):
            l_vLines[l_i - 1] = l_vLines[l_i - 1][:-1]
    l_iPts = l_vLines.index('    "points": [')
    l_iEnd = next(k for k in range(l_iPts, len(l_vLines)) if l_vLines[k].startswith('    ]'))
    l_vLines[l_iEnd] = '    ],'
    l_vRows = ['      { "lv": %d, "next": %d, "atk": %d, "def": %d, "maxhp": %d }%s'
               % (l_i + 1, l_j['next'], l_j['atk'], l_j['def'], l_j['maxhp'], ',' if l_i < len(l_vTable) - 1 else '')
               for l_i, l_j in enumerate(l_vTable)]
    l_vLines[l_iEnd + 1:l_iEnd + 1] = ['    "table": ['] + l_vRows + ['    ]']
    l_strOut = l_strNl.join(l_vLines)
    l_jNew = json.loads(l_strOut)
    l_vOldT = l_jOld['levelUp'].get('table', [])
    l_vChanges = []
    for l_i, l_j in enumerate(l_jNew['levelUp']['table']):
        l_jWas = l_vOldT[l_i] if l_i < len(l_vOldT) else {}
        for k in ('next', 'atk', 'def', 'maxhp'):
            if l_jWas.get(k) != l_j[k]:
                l_vChanges.append({'file': 'assets/data/stats.json', 'id': 'levelUp.table[Lv %d]' % (l_i + 1), 'field': k,
                                   'old': l_jWas.get(k), 'new': l_j[k]})
    if not l_bDry:
        f_Write(l_strPath, l_strOut)
    return l_vChanges


def f_Log(l_vChanges, l_mapStats, l_bDry):
    """adjustableParameters.json: one entry a run of a tool, its changes and why (docs/gameplay/34 §10, Q193)."""
    if not l_vChanges or l_bDry:
        return
    l_jLog = B.f_LoadJson(LOG) if os.path.isfile(LOG) else {
        '_comment': 'Every change of a tunable number (monster stats, the hero\'s level table, later the battle pause '
                    'panel): what, old -> new, when, by which tool and why. For the progress reports (docs/gameplay/34 '
                    '§10, Q193). Newest last.', 'entries': []}
    for l_jC in l_vChanges:
        if l_jC['file'].endswith('enemies.json'):
            l_jC['why'] = 'DQ3 HD-2D curve, rank %d (%s): %s' % (l_mapStats[l_jC['id']]['rank'], l_mapStats[l_jC['id']]['role'],
                                                             ' / '.join(l_mapStats[l_jC['id']]['from']))
            for l_strPart in l_mapStats[l_jC['id']].get('clamp', '').split('; '):   # a cap's why on the fields it set
                if l_strPart.startswith('too tough') and l_jC['field'] in ('hp', 'def') or \
                        l_strPart.startswith('hits too hard') and l_jC['field'] == 'atk' or \
                        l_strPart.startswith(('HP x', 'not raised')) and l_jC['field'] == 'hp':
                    l_jC['why'] += '; ' + l_strPart
    l_jLog['entries'].append({'date': datetime.date.today().isoformat(), 'tool': TOOL,
                              'what': 'DQ3 HD-2D numbers on the monsters by rank; the hero level table (docs/gameplay/34 §2)',
                              'changes': l_vChanges})
    os.makedirs(os.path.dirname(LOG), exist_ok=True)
    f_Write(LOG, f_LogText(l_jLog))


def f_LogText(l_jLog):
    """The log as JSON a person reads: an entry's head on its own lines, then one change a line."""
    l_vOut = ['{', '  "_comment": %s,' % json.dumps(l_jLog['_comment'], ensure_ascii=False), '  "entries": [']
    for l_i, l_jE in enumerate(l_jLog['entries']):
        l_vOut.append('    {')
        for k in [k for k in l_jE if k != 'changes']:
            l_vOut.append('      %s: %s,' % (json.dumps(k), json.dumps(l_jE[k], ensure_ascii=False)))
        l_vOut.append('      "changes": [')
        l_vOut += ['        %s%s' % (json.dumps(l_jC, ensure_ascii=False), ',' if l_j < len(l_jE['changes']) - 1 else '')
                   for l_j, l_jC in enumerate(l_jE['changes'])]
        l_vOut += ['      ]', '    }' + (',' if l_i < len(l_jLog['entries']) - 1 else '')]
    return '\n'.join(l_vOut + ['  ]', '}']) + '\n'


def main():
    l_bDry = '--dry-run' in sys.argv
    l_mapStats, l_oT, _ = B.f_Mapping()
    l_jModel = B.f_Model()
    l_vTable = B.f_LevelTable(l_mapStats, l_oT, l_jModel)
    l_mapClamp = B.f_Clamp(l_mapStats, l_oT, l_vTable, l_jModel)   # the few too tough for one hero
    for l_strId, l_strWhy in l_mapClamp.items():
        l_mapStats[l_strId]['clamp'] = l_strWhy
    l_vAbove = f_HpAbove(l_mapStats, l_oT, l_jModel)
    for l_strId, l_iAtk in f_Variety(l_jModel).items():
        if l_strId in l_mapStats:
            l_mapStats[l_strId]['atk'] = l_iAtk
            l_mapStats[l_strId]['hp'] = dict(l_jModel['variety']['slow'].get(l_strId, {}), **l_jModel['variety'].get('traits', {}).get(l_strId, {})).get('hp', l_mapStats[l_strId]['hp'])
    l_jA = l_jModel['hpAbove']
    if '--only-hp-above' in sys.argv:
        l_mapStats = {k: l_mapStats[k] for k in l_vAbove}
        l_mapClamp = {}
        l_vCh = f_ApplyEnemies(l_mapStats, l_bDry, ('hp',))
    else:
        l_vCh = f_ApplyEnemies(l_mapStats, l_bDry) + f_ApplyStats(l_vTable, l_bDry)
    for l_jC in l_vCh:
        if l_jC['id'] in l_vAbove and l_jC['field'] == 'hp':
            l_mapStats[l_jC['id']]['clamp'] = '; '.join(filter(None, [l_mapStats[l_jC['id']].get('clamp', ''),
                                                        'not raised above F%d (the owner, Q274)' % l_jA['floor'] if l_jC['id'] in l_jA.get('except', [])
                                                        else 'HP x %g above F%d (the owner, Q222)' % (l_jA['times'], l_jA['floor'])]))
    f_Log(l_vCh, l_mapStats, l_bDry)
    l_iMon = len({c['id'] for c in l_vCh if c['file'].endswith('enemies.json')})
    print('apply_dq3_curve: %d monsters on the curve (%d normal, %d bosses), %d changed; level table %d levels; %d values '
          'changed%s' % (len(l_mapStats), len(l_oT['normal']), len(l_oT['boss']), l_iMon, len(l_vTable), len(l_vCh),
                         ' (dry run: nothing written)' if l_bDry else ' -> ' + os.path.relpath(LOG, B.ROOT)))
    for l_strId, l_strWhy in sorted(l_mapClamp.items()):
        print('  %s: %s' % (l_strId, l_strWhy))
    l_vOff = [k for k, v in l_oT['role'].items() if v in ('special', 'missing')]
    if l_vOff:
        print('  not on the curve (kept as they are): ' + ', '.join(sorted(l_vOff)))


if __name__ == '__main__':
    main()
