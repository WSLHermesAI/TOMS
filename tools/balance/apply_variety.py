#!/usr/bin/env python3
"""apply_variety.py -- model.json "variety" onto assets/data/enemies.json: the early monsters' ATK the slow, heavy ones
and the specials (docs/gameplay/34 §2.4, §2.5). Only "atk", "hp", "traits", "weaponResist" and "atk_interval_ms" of the monsters it names; every change goes into
docs/gameplay/balance/adjustableParameters.json. Running it again changes nothing.

    python tools/balance/apply_variety.py             write them
    python tools/balance/apply_variety.py --dry-run   only say what would change
"""
import datetime
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import apply_dq3_curve as A   # noqa: E402
import balance_lib as B   # noqa: E402

FILE = 'assets/data/enemies.json'
INTERVAL = 'atk_interval_ms'


def f_SetIntervals(l_mapMs, l_bDry):
    """Each monster's "atk_interval_ms": its own line, right after the line with its "atk"."""
    l_strPath = os.path.join(B.DATA, 'enemies.json')
    l_strRaw, l_strNl = A.f_Read(l_strPath)
    l_vL, l_vCh = l_strRaw.split(l_strNl), []
    for l_strId, l_iMs in l_mapMs.items():
        l_jOld = json.loads(l_strRaw)[l_strId].get(INTERVAL)
        if l_jOld == l_iMs:
            continue
        l_iS = l_vL.index('  %s: {' % json.dumps(l_strId))
        l_iE = next(i for i in range(l_iS + 1, len(l_vL)) if l_vL[i].startswith('  }'))
        if l_jOld is None:
            l_iAt = next(i for i in range(l_iS + 1, l_iE) if re.search(r'(?:^    |, )"atk":', l_vL[i]))
            l_vL.insert(l_iAt + 1, '    "%s": %d,' % (INTERVAL, l_iMs))
        else:
            for i in range(l_iS + 1, l_iE):
                l_vL[i] = re.sub(r'((?:^    |, )"%s": *)\d+' % INTERVAL, r'\g<1>%d' % l_iMs, l_vL[i])
        l_vCh.append({'file': FILE, 'id': l_strId, 'field': INTERVAL, 'old': l_jOld, 'new': l_iMs})
    l_strOut = l_strNl.join(l_vL)
    l_jNow = json.loads(l_strOut)
    assert all(l_jNow[k][INTERVAL] == v for k, v in l_mapMs.items())
    if not l_bDry:
        A.f_Write(l_strPath, l_strOut)
    return l_vCh


def f_SetLine(l_strField, l_mapTraits, l_bDry):
    """Each monster's l_strField ("traits", "weaponResist"): its own line, right before the line with its "hp"."""
    l_strPath = os.path.join(B.DATA, 'enemies.json')
    l_strRaw, l_strNl = A.f_Read(l_strPath)
    l_vL, l_vCh = l_strRaw.split(l_strNl), []
    l_jAll = json.loads(l_strRaw)
    for l_strId, l_vT in l_mapTraits.items():
        l_jOld = l_jAll[l_strId].get(l_strField)
        if l_jOld == l_vT:
            continue
        l_iS = l_vL.index('  %s: {' % json.dumps(l_strId))
        l_iE = next(i for i in range(l_iS + 1, len(l_vL)) if l_vL[i].startswith('  }'))
        l_strLine = '    "%s": %s,' % (l_strField, json.dumps(l_vT))
        if l_jOld is None:
            l_vL.insert(next(i for i in range(l_iS + 1, l_iE) if re.search(r'(?:^    |, )"hp":', l_vL[i])), l_strLine)
        else:
            l_vL[next(i for i in range(l_iS + 1, l_iE) if l_vL[i].startswith('    "%s":' % l_strField))] = l_strLine
        l_vCh.append({'file': FILE, 'id': l_strId, 'field': l_strField, 'old': l_jOld, 'new': l_vT})
    l_strOut = l_strNl.join(l_vL)
    l_jNow = json.loads(l_strOut)
    assert all(l_jNow[k][l_strField] == v for k, v in l_mapTraits.items())
    if not l_bDry:
        A.f_Write(l_strPath, l_strOut)
    return l_vCh


def main():
    l_bDry = '--dry-run' in sys.argv
    l_jModel = B.f_Model()
    l_jSlow = l_jModel['variety']['slow']
    l_vCh = A.f_ApplyEnemies({k: {'atk': v} for k, v in A.f_Variety(l_jModel).items()}, l_bDry, ('atk',))
    l_vCh += A.f_ApplyEnemies({k: {'hp': v['hp']} for k, v in l_jSlow.items() if 'hp' in v}, l_bDry, ('hp',))
    l_jTraits = l_jModel['variety'].get('traits', {})
    l_vCh += A.f_ApplyEnemies({k: {'hp': v['hp']} for k, v in l_jTraits.items() if 'hp' in v}, l_bDry, ('hp',))
    l_vCh += f_SetLine('traits', {k: [v['trait']] for k, v in l_jTraits.items()}, l_bDry)
    l_vCh += f_SetLine('weaponResist', l_jModel['variety'].get('weaponResist', {}), l_bDry)
    l_vCh += f_SetIntervals({k: v[INTERVAL] for k, v in l_jSlow.items()}, l_bDry)
    for l_jC in l_vCh:
        l_jC['why'] = 'a high floor monster asks for another weapon (docs/gameplay/17 §10)' if l_jC['field'] == 'weaponResist' else 'a special that asks for another way to fight, and lasts long enough to show it' if l_jC['id'] in l_jTraits else 'slow but heavy: it strikes seldom, 1.5 x the damage, and lasts long enough to do it' if l_jC['id'] in l_jSlow else 'F01-F06 hit too softly to notice'
        print('%-16s %-16s %s -> %s' % (l_jC['id'], l_jC['field'], l_jC['old'], l_jC['new']))
    if l_vCh and not l_bDry:
        with open(A.LOG, encoding='utf-8') as l_oF:
            l_jLog = json.load(l_oF)
        l_jLog['entries'].append({'date': datetime.date.today().isoformat(), 'tool': 'tools/balance/apply_variety.py',
                                  'what': 'Early monsters hit harder, slow but heavy ones, and the specials (the owner, 2027-01-01; docs/gameplay/34 §2.4, §2.5)',
                                  'changes': l_vCh})
        A.f_Write(A.LOG, A.f_LogText(l_jLog))
    print('apply_variety: %d values changed%s' % (len(l_vCh), ' (dry run: nothing written)' if l_bDry else ''))


if __name__ == '__main__':
    main()
