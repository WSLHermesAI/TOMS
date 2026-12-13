#!/usr/bin/env python3
"""expected_run.py -- the smooth-run calculator (docs/gameplay/34 §2): what each player profile's climb costs.

    python tools/balance/expected_run.py      -> docs/gameplay/balance/expected_run.html (a local page, no network)

Per profile (beginner 50 % ... master 100 % command success): the total time, the level at the end, the fights. Per floor
(click a floor to open it): its fights, EXP, the hero's level, the time. Per monster: the hero's level when first met, its
numbers, attacks to kill, the fight's time, the HP it takes. Then the hero's level table.
It reads the data as it is (assets/data/enemies.json, stats.json levelUp.table) and tools/balance/model.json.
"""
import html
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import balance_lib as B   # noqa: E402

OUT = os.path.join(B.ROOT, 'docs', 'gameplay', 'balance', 'expected_run.html')


def f_Name(l_strId):
    l_jN = B.SHEET.ENEMIES.get(l_strId, {}).get('name', {})
    if isinstance(l_jN, dict):
        return '%s %s' % (l_jN.get('zh_TW', ''), l_jN.get('en', l_strId))
    return l_strId


def f_Hms(l_fMs):
    l_iS = int(l_fMs / 1000 + 0.5)
    return '%d:%02d:%02d' % (l_iS // 3600, l_iS // 60 % 60, l_iS % 60)


def f_DataStats():
    """The numbers the game reads now: each monster's, and the level table (stats.json)."""
    l_mapStats = {}
    l_oT = B.f_Tower()
    l_mapCurve, _, _ = B.f_Mapping()
    for l_strId, l_strRole in l_oT['role'].items():
        l_jE = B.SHEET.ENEMIES.get(l_strId)
        if not isinstance(l_jE, dict):
            continue
        l_mapStats[l_strId] = {'role': l_strRole if l_strRole in ('normal', 'boss') else 'normal',
                               'hp': l_jE.get('hp', 1), 'atk': l_jE.get('atk', 1), 'def': l_jE.get('def', 0),
                               'exp': l_jE.get('exp', 0), 'gold': l_jE.get('gold', 0),
                               'interval': l_jE.get('atk_interval_ms', 4000),
                               'rank': l_mapCurve.get(l_strId, {}).get('rank', 0),
                               'from': l_mapCurve.get(l_strId, {}).get('from', ['(its own numbers)'])}
    l_jLv = B.f_LoadJson(os.path.join(B.DATA, 'stats.json'))['levelUp']
    l_vTable = l_jLv.get('table') or B.f_LevelTable(l_mapCurve, l_oT, B.f_Model())
    return l_mapStats, l_oT, l_vTable


CSS = '''body{font:14px/1.45 system-ui,"Microsoft JhengHei",sans-serif;margin:24px;color:#222;background:#fafafa}
h1{font-size:22px}h2{font-size:18px;margin-top:28px}table{border-collapse:collapse;background:#fff;margin:8px 0}
td,th{border:1px solid #ddd;padding:3px 8px;text-align:right;white-space:nowrap}th{background:#f0f0f0}
td.l,th.l{text-align:left}tr.boss td{background:#fff4e5}tr.design td{font-weight:600;background:#eef6ff}
details{margin:2px 0}summary{cursor:pointer}.note{color:#666;max-width:900px}
.bar{display:inline-block;height:10px;background:#5b8def;vertical-align:middle}'''


def f_Table(l_vHead, l_vRows, l_vCls=None):
    l_vOut = ['<table><tr>' + ''.join('<th class="l">%s</th>' % h if i == 0 else '<th>%s</th>' % h
                                      for i, h in enumerate(l_vHead)) + '</tr>']
    for l_i, l_vR in enumerate(l_vRows):
        l_strCls = (' class="%s"' % l_vCls[l_i]) if l_vCls and l_vCls[l_i] else ''
        l_vOut.append('<tr%s>' % l_strCls + ''.join('<td class="l">%s</td>' % c if j == 0 else '<td>%s</td>' % c
                                                    for j, c in enumerate(l_vR)) + '</tr>')
    return '\n'.join(l_vOut + ['</table>'])


def main():
    l_jModel = B.f_Model()
    l_mapStats, l_oT, l_vTable = f_DataStats()
    l_vRuns = [(l_jP, B.f_Run(l_mapStats, l_oT, l_vTable, l_jModel, l_jP['success'])) for l_jP in l_jModel['profiles']]
    l_fTarget = l_jModel['targets']['storyHours'] * 3600000
    l_vH = ['<!DOCTYPE html><html lang="zh-Hant"><head><meta charset="utf-8"><title>Expected run 預期攻略</title>',
            '<style>%s</style></head><body>' % CSS,
            '<h1>Expected run 預期攻略 (docs/gameplay/34 §2)</h1>',
            '<p class="note">A smooth climb of the whole tower: every monster on the map fought once, each floor walked, the '
            'story read. Made by tools/balance/expected_run.py from the data and tools/balance/model.json: the model, not a '
            'measured run (phase C\'s simulation measures). 完整爬塔的平滑估算：地圖上每隻怪打一次、每層走一遍、劇情讀完。'
            'Target 目標: %.1f h.</p>' % l_jModel['targets']['storyHours']]
    # ---- the profiles
    l_vRows, l_vCls = [], []
    for l_jP, l_jR in l_vRuns:
        l_iFights = sum(f['fights'] for f in l_jR['floors'])
        l_iHits = sum(f['hits'] for f in l_jR['floors'])
        l_fFightMs = l_jR['totalMs'] - l_jModel['walk']['storyMs'] - l_jModel['walk']['floorMs'] * len(l_jR['floors'])
        l_vRows.append([html.escape(l_jP['name']), '%d %%' % round(l_jP['success'] * 100), f_Hms(l_jR['totalMs']),
                        '%+.0f %%' % ((l_jR['totalMs'] / l_fTarget - 1) * 100), l_jR['lv'], l_iFights, l_iHits,
                        '%.1f s' % (l_fFightMs / 1000.0 / max(1, l_iFights)),
                        '<span class="bar" style="width:%dpx"></span>' % int(l_jR['totalMs'] / l_fTarget * 120)])
        l_vCls.append('design' if l_jP['id'] == l_jModel['designProfile'] else '')
    l_vH += ['<h2>Profiles 玩家類型</h2>',
             f_Table(['Profile 類型', 'Success 成功率', 'Total 總時間', 'vs target 對目標', 'End Lv 終等', 'Fights 戰鬥',
                      'Attacks 攻擊', 'Per fight 每戰', ''], l_vRows, l_vCls)]
    # ---- the floors (the design profile), each opening to its monsters
    l_jP, l_jR = next(l_x for l_x in l_vRuns if l_x[0]['id'] == l_jModel['designProfile'])
    l_vH.append('<h2>Floors 樓層 (%s)</h2><p class="note">Click a floor for its monsters. 點樓層看怪物。</p>' % html.escape(l_jP['name']))
    l_vH.append('<table><tr><th class="l">Floor 樓層</th><th>Fights 戰鬥</th><th>EXP</th><th>Gold</th><th>Lv</th>'
                '<th>Hero HP</th><th>HP lost 損血</th><th>Time 時間</th><th>So far 累計</th></tr>')
    for l_jF in l_jR['floors']:
        l_vM = []
        for l_jM in l_jF['monsters']:
            l_jS = l_mapStats[l_jM['id']]
            l_vM.append('%s ×%d (HP %d ATK %d DEF %d EXP %d)' % (html.escape(f_Name(l_jM['id'])), l_jM['n'], l_jS['hp'],
                                                               l_jS['atk'], l_jS['def'], l_jS['exp']))
        l_vH.append('<tr><td class="l"><details><summary>F%02d %s%s</summary>%s</details></td><td>%d</td><td>%d</td>'
                    '<td>%d</td><td>%d→%d</td><td>%d</td><td>%d</td><td>%s</td><td>%s</td></tr>'
                    % (l_jF['n'], html.escape(str(l_jF.get('floor', ''))), '' if l_jF['map'] else ' (random 隨機)',
                       '<br>'.join(l_vM) or '-', l_jF['fights'], l_jF['exp'], l_jF['gold'], l_jF['lvStart'], l_jF['lvEnd'],
                       l_jF['heroHp'], l_jF['hpLoss'], f_Hms(l_jF['ms']), f_Hms(l_jF['cumMs'])))
    l_vH.append('</table>')
    # ---- the monsters, in the tower's order
    l_vRows, l_vCls = [], []
    for l_strId in l_oT['normal'] + l_oT['boss']:
        l_jF = l_jR['foes'].get(l_strId)
        if not l_jF or l_strId not in l_mapStats:
            continue
        l_jS = l_mapStats[l_strId]
        l_vRows.append([html.escape(f_Name(l_strId)), 'F%02d' % l_oT['first'][l_strId], l_jS['rank'],
                        html.escape(' / '.join(l_jS['from'])), l_jS['hp'], l_jS['atk'], l_jS['def'], l_jS['exp'],
                        l_jS['gold'], l_jF['lv'], l_jF['hits'], '%.1f s' % (l_jF['ms'] / 1000.0),
                        '%d %%' % round(l_jF['hpShare'] * 100)])
        l_vCls.append('boss' if l_jS['role'] == 'boss' else '')
    l_vH += ['<h2>Monsters 怪物 (%s)</h2><p class="note">Normal monsters, then bosses (orange); "DQ3 place" = between '
             'which two DQ3 HD-2D monsters its numbers sit. 先一般怪、後頭目（橘色）。</p>' % html.escape(l_jP['name']),
             f_Table(['Monster 怪物', 'First 首見', 'Rank 序', 'DQ3 place 對應', 'HP', 'ATK', 'DEF', 'EXP', 'Gold',
                      'Hero Lv 主角等級', 'Attacks 攻擊數', 'Fight 戰鬥時間', 'HP lost 損血'], l_vRows, l_vCls)]
    # ---- the level table
    l_vRows = [[l_i + 1, l_j['next'], l_j['atk'], l_j['def'], l_j['maxhp']] for l_i, l_j in enumerate(l_vTable)]
    l_vH += ['<h2>Level table 等級表 (stats.json levelUp.table)</h2><p class="note">Before attribute points; '
             'points add about %s a level to ATK and HP. 不含屬性點。</p>' % json.dumps(B.f_AttrBonus(10, l_jModel)),
             f_Table(['Lv', 'Next 下一級', 'ATK', 'DEF', 'Max HP'], l_vRows)]
    l_vH.append('</body></html>\n')
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'w', encoding='utf-8', newline='\n') as l_oF:
        l_oF.write('\n'.join(l_vH))
    for l_jP, l_jR in l_vRuns:
        print('  %-16s %s  Lv %d' % (l_jP['id'], f_Hms(l_jR['totalMs']), l_jR['lv']))
    print('expected_run -> ' + os.path.relpath(OUT, B.ROOT))


if __name__ == '__main__':
    main()
