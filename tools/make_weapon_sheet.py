#!/usr/bin/env python3
"""make_weapon_sheet.py -- one HTML page with every weapon's data, read from the game's data files (nothing typed in):

    python tools/make_weapon_sheet.py            -> docs/gameplay/weapons/weapons.html

Read: assets/data/items.json (the weapons: price, stats, attack bar), weapon_play.json (play, levels, timing, results,
combo tiers, effects, ultimate; a weapon without a key uses the "default" entry's, shown in grey), weapon_upgrade.json
(the smith: gold and materials by level), special_moves.json (the ultimates and the monsters' guard moves),
weapon_trial.json (how to play), actives.json (a weapon's active skill), stats.json and text.json (names, zh_TW and en).
The page is one file with no links outside it (drawn pictures, no images): open it in a browser. Run again after a
data change. Local only: never upload it (CLAUDE.md).
"""
import datetime
import html
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, 'assets', 'data')
OUT = os.path.join(ROOT, 'docs', 'gameplay', 'weapons', 'weapons.html')


def f_Load(l_strName):
    with open(os.path.join(DATA, l_strName), encoding='utf-8') as l_oF:
        return json.load(l_oF)


ITEMS = f_Load('items.json')
PLAY = f_Load('weapon_play.json')
UPG = f_Load('weapon_upgrade.json')
MOVES = f_Load('special_moves.json')
TRIAL = f_Load('weapon_trial.json')
ACTIVES = f_Load('actives.json')
STATS = f_Load('stats.json')
TEXT = f_Load('text.json').get('strings', {})

E = html.escape


def f_Text(l_strKey):
    """(zh_TW, en) of a text.json key, or of an inline {lang: text} dict."""
    if isinstance(l_strKey, dict):
        return l_strKey.get('zh_TW', ''), l_strKey.get('en', '')
    l_oT = TEXT.get(l_strKey)
    if not l_oT:
        return l_strKey or '', ''
    return l_oT.get('zh_TW', ''), l_oT.get('en', '')


def f_Both(l_strKey, l_bBlock=False):
    l_strZh, l_strEn = f_Text(l_strKey)
    if l_strEn and l_strEn != l_strZh:
        l_strSep = '<br>' if l_bBlock else ' · '
        return f'{E(l_strZh)}{l_strSep}<span class="en">{E(l_strEn)}</span>'
    return E(l_strZh)


STAT_SHORT = {a['id']: a.get('short', a['id'].upper()) for a in STATS.get('attributes', [])}
STAT_INFO = {a['id']: a for a in STATS.get('attributes', [])}
STAT_EFFECTS = '; '.join(E(STAT_SHORT.get(k, k)) + ' → ' + E(', '.join(f"{x['stat']} {x['per']:+g}" for x in a.get('effects', [])))
                         for k, a in STAT_INFO.items())
STAT_EFFECTS += '. ATK by weapon: ' + E('; '.join(k + ' ' + ' + '.join(f'{STAT_SHORT.get(s, s)} {v:g}' for s, v in m.items())
                                                  for k, m in STATS.get('weaponAtk', {}).items() if isinstance(m, dict)))

# ---- simple pictures (SVG, drawn here) ----------------------------------------------------------------------------------
PIC = {
    'sword': '<line x1="20" y1="80" x2="78" y2="22" stroke="#cfd8e3" stroke-width="8" stroke-linecap="round"/><line x1="22" y1="78" x2="76" y2="24" stroke="#fff" stroke-width="2"/><line x1="18" y1="62" x2="38" y2="82" stroke="#b8862f" stroke-width="7" stroke-linecap="round"/><line x1="12" y1="88" x2="24" y2="76" stroke="#6b4423" stroke-width="7" stroke-linecap="round"/>',
    'memory_blade': '<circle cx="50" cy="50" r="40" fill="#7f5af0" opacity=".18"/><line x1="20" y1="80" x2="78" y2="22" stroke="#c9b8ff" stroke-width="8" stroke-linecap="round"/><line x1="22" y1="78" x2="76" y2="24" stroke="#fff" stroke-width="2"/><line x1="18" y1="62" x2="38" y2="82" stroke="#7f5af0" stroke-width="7" stroke-linecap="round"/><line x1="12" y1="88" x2="24" y2="76" stroke="#3b2a6b" stroke-width="7" stroke-linecap="round"/><text x="70" y="78" font-size="22" fill="#7f5af0">✦</text>',
    'qingxiao_blade': '<path d="M26 72 Q46 34 84 8 Q92 48 40 84 Z" fill="#234a68"/><path d="M84 8 Q92 48 40 84 L34 78 Q74 48 84 8 Z" fill="#40e8b8"/><g fill="#9dffdc"><circle cx="46" cy="60" r="3"/><circle cx="58" cy="46" r="3"/><circle cx="69" cy="32" r="3"/></g><path d="M16 58 Q24 78 48 90" fill="none" stroke="#e0ac40" stroke-width="7" stroke-linecap="round"/><line x1="10" y1="94" x2="26" y2="78" stroke="#4a2e68" stroke-width="7" stroke-linecap="round"/><circle cx="29" cy="76" r="5" fill="#28e28c"/>',
    'twin_daggers': '<g><line x1="20" y1="78" x2="56" y2="30" stroke="#d6dde6" stroke-width="6" stroke-linecap="round"/><line x1="14" y1="86" x2="24" y2="74" stroke="#6b4423" stroke-width="6" stroke-linecap="round"/></g><g><line x1="80" y1="78" x2="44" y2="30" stroke="#d6dde6" stroke-width="6" stroke-linecap="round"/><line x1="86" y1="86" x2="76" y2="74" stroke="#6b4423" stroke-width="6" stroke-linecap="round"/></g>',
    'war_hammer': '<line x1="30" y1="88" x2="62" y2="30" stroke="#7a5230" stroke-width="7" stroke-linecap="round"/><rect x="46" y="10" width="40" height="26" rx="4" transform="rotate(28 66 23)" fill="#8d99a6" stroke="#4b5560" stroke-width="3"/>',
    'bow': '<path d="M30 10 Q85 50 30 90" fill="none" stroke="#8b5a2b" stroke-width="7" stroke-linecap="round"/><line x1="30" y1="10" x2="30" y2="90" stroke="#ddd" stroke-width="2"/><line x1="18" y1="50" x2="86" y2="50" stroke="#555" stroke-width="3"/><path d="M86 50 l-10 -6 v12 z" fill="#555"/>',
    'long_bow': '<path d="M34 4 Q92 50 34 96" fill="none" stroke="#5d3a1a" stroke-width="7" stroke-linecap="round"/><line x1="34" y1="4" x2="34" y2="96" stroke="#ddd" stroke-width="2"/><line x1="10" y1="50" x2="94" y2="50" stroke="#555" stroke-width="3"/><path d="M94 50 l-10 -6 v12 z" fill="#555"/><circle cx="34" cy="50" r="4" fill="#e0b040"/>',
    'staff': '<line x1="28" y1="92" x2="64" y2="28" stroke="#7a5230" stroke-width="7" stroke-linecap="round"/><circle cx="68" cy="22" r="13" fill="#59d0ff" stroke="#1d6fa3" stroke-width="3"/><circle cx="64" cy="18" r="4" fill="#fff"/>',
    'wand': '<line x1="30" y1="86" x2="66" y2="34" stroke="#3b2a1a" stroke-width="5" stroke-linecap="round"/><text x="58" y="36" font-size="30" fill="#f2c94c">★</text>',
}
PIC_FALLBACK = '<circle cx="50" cy="50" r="30" fill="#e85d5d"/>'


def f_Pic(l_strId, l_iSize=96):
    return f'<svg class="pic" viewBox="0 0 100 100" width="{l_iSize}" height="{l_iSize}">{PIC.get(l_strId, PIC_FALLBACK)}</svg>'


# ---- data helpers -------------------------------------------------------------------------------------------------------
DEFAULT = PLAY.get('default', {})


def f_Get(l_oPlay, l_strKey):
    """(value, inherited from default?)"""
    if l_strKey in l_oPlay:
        return l_oPlay[l_strKey], False
    if l_strKey in DEFAULT:
        return DEFAULT[l_strKey], True
    return None, False


def f_AtLevel(l_vRows, l_iLv):
    """The row with the highest lv at or below l_iLv (the game's rule for missBack, fx, swipeCues, aimGrow)."""
    l_oBest = None
    for l_oR in l_vRows or []:
        if l_oR.get('lv', 0) <= l_iLv and (l_oBest is None or l_oR['lv'] >= l_oBest['lv']):
            l_oBest = l_oR
    return l_oBest


def f_Family(l_strId):
    for l_strFam, l_oF in UPG.get('families', {}).items():
        if l_strId in l_oF.get('weapons', []):
            return l_strFam, l_oF
    return None, None


def f_Val(l_oV, l_bInh):
    if l_oV is None:
        return '<span class="dim">—</span>'
    l_str = E(json.dumps(l_oV, ensure_ascii=False)) if isinstance(l_oV, (dict, list)) else E(str(l_oV))
    return f'<span class="inh" title="from the default entry">{l_str}</span>' if l_bInh else l_str


def f_Stats(l_oStats):
    if not l_oStats:
        return '<span class="dim">—</span>'
    return ' '.join(f'<b>{E(STAT_SHORT.get(k, k))}</b>&nbsp;{"+" if v > 0 else ""}{v}' for k, v in l_oStats.items())


def f_Chart(l_vLevels):
    """A small line chart of the level stats and points."""
    l_vKeys = []
    for l_oL in l_vLevels:
        for k in l_oL.get('stats', {}):
            if k not in l_vKeys:
                l_vKeys.append(k)
    if not l_vLevels or not l_vKeys:
        return ''
    l_iW, l_iH, l_iPad = 360, 150, 26
    l_iMax = max([max(l_oL.get('stats', {}).values() or [0]) for l_oL in l_vLevels] + [1])
    l_iN = len(l_vLevels)
    l_vCol = ['#e8590c', '#1c7ed6', '#2f9e44', '#ae3ec9', '#f08c00', '#0ca678']

    def f_X(i):
        return l_iPad + (l_iW - 2 * l_iPad) * (i / max(1, l_iN - 1))

    def f_Y(v):
        return l_iH - l_iPad - (l_iH - 2 * l_iPad) * (v / l_iMax)
    l_vOut = [f'<svg class="chart" viewBox="0 0 {l_iW} {l_iH}" width="{l_iW}" height="{l_iH}">',
              f'<line x1="{l_iPad}" y1="{l_iH-l_iPad}" x2="{l_iW-l_iPad}" y2="{l_iH-l_iPad}" stroke="#999"/>',
              f'<line x1="{l_iPad}" y1="{l_iPad}" x2="{l_iPad}" y2="{l_iH-l_iPad}" stroke="#999"/>',
              f'<text x="4" y="{l_iPad+4}" font-size="10" fill="#666">{l_iMax}</text>']
    for i, l_oL in enumerate(l_vLevels):
        l_vOut.append(f'<text x="{f_X(i)-4:.0f}" y="{l_iH-8}" font-size="10" fill="#666">{l_oL.get("lv")}</text>')
    for c, k in enumerate(l_vKeys):
        l_vPts = ' '.join(f'{f_X(i):.1f},{f_Y(l_oL.get("stats", {}).get(k, 0)):.1f}' for i, l_oL in enumerate(l_vLevels))
        l_strC = l_vCol[c % len(l_vCol)]
        l_vOut.append(f'<polyline points="{l_vPts}" fill="none" stroke="{l_strC}" stroke-width="2"/>')
        l_vOut.append(f'<text x="{l_iW-l_iPad+3}" y="{f_Y(l_vLevels[-1].get("stats", {}).get(k, 0))+4:.0f}" font-size="11" fill="{l_strC}">{E(STAT_SHORT.get(k, k))}</text>')
    l_vOut.append('</svg>')
    return ''.join(l_vOut)


def f_Bar(l_oBar):
    """The attack bar's zones drawn to scale: greenHalf, blueOuter and redOuter are each a distance from the middle."""
    if not l_oBar:
        return ''
    l_fR = max(l_oBar.get('redOuter', 60), 1)
    l_iW = 220

    def f_Zone(l_fOuter, l_strC):
        l_fW = l_iW * l_fOuter / l_fR
        return f'<rect x="{(l_iW - l_fW)/2:.1f}" y="4" width="{l_fW:.1f}" height="16" fill="{l_strC}"/>'
    return (f'<svg viewBox="0 0 {l_iW} 24" width="{l_iW}" height="24">' + f_Zone(l_fR, '#ff8787') +
            f_Zone(l_oBar.get('blueOuter', 0), '#74c0fc') + f_Zone(l_oBar.get('greenHalf', 0), '#8ce99a') + '</svg>')


def f_Material(l_strId):
    return f_Both(f'item.{l_strId}.name')


# ---- the page -----------------------------------------------------------------------------------------------------------
def f_LevelTable(l_strId, l_oPlay):
    l_vLevels, l_bInh = f_Get(l_oPlay, 'levels')
    l_vLevels = l_vLevels or []
    l_oExp, _ = f_Get(l_oPlay, 'levelExp')
    l_oExp = l_oExp or {'first': 0, 'scale': 1}
    l_vMiss, l_bMissInh = f_Get(l_oPlay, 'missBack')
    l_vFx, l_bFxInh = f_Get(l_oPlay, 'fx')
    l_vCues = l_oPlay.get('swipeCues')
    l_vAim = l_oPlay.get('aimGrow')
    _, l_oFam = f_Family(l_strId)
    l_vHead = ['Lv', 'points', 'stats (this level)', 'EXP to next', 'smith: gold', 'smith: materials', 'miss sends back', 'fx release / hit']
    if l_vCues:
        l_vHead.append('swipe cues')
    if l_vAim:
        l_vHead.append('aim grows / s')
    l_vRows = []
    l_fExp = l_oExp.get('first', 0)
    for i, l_oL in enumerate(l_vLevels):
        l_iLv = l_oL.get('lv', i + 1)
        l_bLast = i == len(l_vLevels) - 1
        l_strExp = '<span class="dim">max</span>' if l_bLast else f'{l_fExp:g}'
        l_iGold = UPG.get('goldPerLevel', 0) * l_iLv
        l_oNeed = UPG.get('needs', {}).get(str(l_iLv), {})
        l_vMat = []
        if l_oFam:
            for l_strK in ('common', 'rare'):
                if l_oNeed.get(l_strK):
                    l_vMat.append(f'{f_Material(l_oFam[l_strK])} ×{l_oNeed[l_strK]}')
        l_strGold = '<span class="dim">start</span>' if l_iLv == 1 else f'{l_iGold}'
        l_strMat = '<br>'.join(l_vMat) if (l_vMat and l_iLv > 1) else '<span class="dim">—</span>'
        l_oM = f_AtLevel(l_vMiss, l_iLv)
        l_strMiss = f_Val(l_oM.get('back') if l_oM else None, l_bMissInh)
        l_oF = f_AtLevel(l_vFx, l_iLv)
        l_strFx = f_Val(f'{l_oF.get("release") or "-"} / {l_oF.get("hit") or "-"}' if l_oF else None, l_bFxInh)
        l_vRow = [f'<b>{l_iLv}</b>', f_Val(l_oL.get('points'), l_bInh), f_Stats(l_oL.get('stats')), l_strExp, l_strGold, l_strMat, l_strMiss, l_strFx]
        if l_vCues:
            l_oC = f_AtLevel(l_vCues, l_iLv)
            l_vRow.append(E(' '.join(l_oC['cues'])) if l_oC else '<span class="dim">ways only</span>')
        if l_vAim:
            l_oA = f_AtLevel(l_vAim, l_iLv)
            l_vRow.append(f'{l_oA["perSec"]*100:g}%' if l_oA else '—')
        l_vRows.append('<tr>' + ''.join(f'<td>{c}</td>' for c in l_vRow) + '</tr>')
        l_fExp *= l_oExp.get('scale', 1)
    if not l_vRows:
        return '<p class="dim">No levels.</p>'
    return ('<table class="lv"><tr>' + ''.join(f'<th>{h}</th>' for h in l_vHead) + '</tr>' + ''.join(l_vRows) + '</table>')


TIMING = [('play', 'play type'), ('sweepMs', 'one sweep (ms)'), ('turnBack', 'marker turns back'), ('maxSweeps', 'sweeps at most'),
          ('chargeMs', 'full charge (ms)'), ('chargeSpeedUp', 'charge: speed +'), ('chargeDamage', 'charge: damage +'),
          ('hitWindow', 'hit window (track share)'), ('hitWindowMs', 'hit window at least (ms)'), ('lateMs', 'late tap still counts (ms)'),
          ('missWaitMs', 'wait after a miss (ms)'), ('around', 'play around'), ('comboKeep', 'combo kept'), ('chainMemory', 'chain from memory'),
          ('cueDamage', 'damage by cue')]


def f_Timing(l_oPlay):
    l_vOut = []
    for l_strK, l_strLabel in TIMING:
        l_oV, l_bInh = f_Get(l_oPlay, l_strK)
        if l_oV is None:
            continue
        l_vOut.append(f'<tr><th>{E(l_strLabel)}</th><td>{f_Val(l_oV, l_bInh)}</td></tr>')
    return '<table class="kv">' + ''.join(l_vOut) + '</table>'


def f_Results(l_oPlay):
    l_vRes, l_bInh = f_Get(l_oPlay, 'results')
    if not l_vRes:
        return ''
    l_vRows = []
    for r in l_vRes:
        l_strMove = f_Both(r['move']) if r.get('move') else ''
        l_vRows.append(f'<tr class="{"inh" if l_bInh else ""}"><td><b>{E(str(r.get("name", "")))}</b></td><td>{E(str(r.get("hits")))}</td>'
                       f'<td>{r.get("damage", "—")}</td><td>{r.get("stunMs", "—")}</td><td>{r.get("breakAdd", "—")}</td>'
                       f'<td>{E(r.get("fx", ""))}</td><td>{E(r.get("anim", ""))}</td><td>{l_strMove}</td></tr>')
    return ('<h4>Results (points matched)' + (' <span class="inh">from default</span>' if l_bInh else '') + '</h4>'
            '<table><tr><th>result</th><th>hits</th><th>damage ×</th><th>stun ms</th><th>break +</th><th>fx</th><th>clip</th><th>move shown</th></tr>'
            + ''.join(l_vRows) + '</table>')


def f_Combo(l_oPlay):
    l_vT = l_oPlay.get('comboTiers')
    if not l_vT:
        return ''
    return ('<h4>Combo tiers</h4><table><tr><th>from hit</th><th>clip</th><th>fx</th><th>feel</th></tr>' +
            ''.join(f'<tr><td>{t.get("from")}</td><td>{E(t.get("clip", ""))}</td><td>{E(t.get("fx", ""))}</td><td>{E(t.get("feel", ""))}</td></tr>' for t in l_vT) +
            '</table>')


def f_Beats(l_vBeats):
    if not l_vBeats:
        return '<span class="dim">—</span>'
    l_vOut = []
    for b in l_vBeats:
        l_vBits = [f'{k}={json.dumps(v, ensure_ascii=False)}' for k, v in b.items() if k not in ('at', 'do')]
        l_strAt = f'{b["at"]} ms · ' if 'at' in b else ''
        l_vOut.append(f'<li>{E(l_strAt)}<b>{E(b.get("do", ""))}</b> {E(", ".join(l_vBits))}</li>')
    return '<ul class="beats">' + ''.join(l_vOut) + '</ul>'


def f_Move(l_strMoveId, l_bShort=False):
    m = MOVES.get(l_strMoveId)
    if not m:
        return f'<p class="dim">{E(l_strMoveId)}: not in special_moves.json</p>'
    p = m.get('play', {})
    l_vKv = [('id', E(l_strMoveId)), ('use', E(m.get('use', ''))), ('damage × normal attack', m.get('damage', '—')),
             ('play', E(p.get('kind', ''))), ('time', f'{p["timeMs"]/1000:g} s' if 'timeMs' in p else '—')]
    for k in ('minHits', 'points', 'shape', 'size', 'hitDamage', 'around', 'anyWay'):
        if k in p:
            l_vKv.append((k, E(json.dumps(p[k], ensure_ascii=False))))
    if 'cues' in p:
        l_vKv.append(('cues', E(' '.join(p['cues']))))
    if m.get('prompt'):
        l_vKv.append(('prompt', f_Both(m['prompt'])))
    l_strNote = f'<p class="note">{E(m["_comment"])}</p>' if m.get('_comment') else ''
    l_strTable = '<table class="kv">' + ''.join(f'<tr><th>{E(k)}</th><td>{v}</td></tr>' for k, v in l_vKv) + '</table>'
    l_strBeats = ''
    if not l_bShort:
        l_strBeats = ('<details><summary>show beats (demo / step / finish)</summary><div class="cols3">' +
                      ''.join(f'<div><h5>{n}</h5>{f_Beats(m.get(n))}</div>' for n in ('demo', 'step', 'finish')) + '</div></details>')
    return f'<div class="move"><h4>✦ {f_Both(m.get("name", l_strMoveId))}</h4>{l_strNote}{l_strTable}{l_strBeats}</div>'


def f_Weapon(l_strId, l_oItem):
    l_oPlay = PLAY.get(l_strId, {})
    l_strFam, l_oFam = f_Family(l_strId)
    l_oTrial = next((w for w in TRIAL.get('weapons', []) if w.get('id') == l_strId), None)
    l_vHead = [('price', f'{l_oItem.get("price", "—")} G'), ('stats when worn', f_Stats(l_oItem.get('stats')) if l_oItem.get('stats') else '<span class="dim">none</span>'),
               ('smith family', f'{E(l_strFam)}: {f_Material(l_oFam["common"])} / {f_Material(l_oFam["rare"])}' if l_oFam else '<span class="dim">gold only</span>'),
               ('in the weapon trial', 'yes' if l_oTrial else 'no')]
    l_strHow = ''
    if l_oTrial:
        l_strHow = f'<p class="how"><b>How to play:</b> {f_Both(l_oTrial.get("howTo", {}), True)}</p>'
    l_strBar = ''
    if l_oItem.get('bar'):
        b = l_oItem['bar']
        l_strBar = (f'<h4>Attack bar (items.json)</h4>{f_Bar(b)}<table class="kv">' +
                    ''.join(f'<tr><th>{E(k)}</th><td>{v}</td></tr>' for k, v in b.items()) + '</table>')
    l_strUlt = ''
    if l_oPlay.get('ultimate'):
        l_strUlt = '<h3>Ultimate (special attack)</h3>' + f_Move(l_oPlay['ultimate'])
    for a in l_oItem.get('actives', []):
        l_oA = ACTIVES.get(a)
        if l_oA:
            l_vKv = [(k, E(json.dumps(v, ensure_ascii=False))) for k, v in l_oA.items() if k not in ('id', 'name', 'desc')]
            l_strUlt += (f'<h3>Active skill</h3><div class="move"><h4>✦ {f_Both(l_oA.get("name", {}))}</h4><p>{f_Both(l_oA.get("desc", {}), True)}</p>'
                         '<table class="kv">' + ''.join(f'<tr><th>{k}</th><td>{v}</td></tr>' for k, v in l_vKv) + '</table></div>')
    l_vLevels, _ = f_Get(l_oPlay, 'levels')
    return f'''
<section class="weapon" id="w_{E(l_strId)}">
  <div class="top">{f_Pic(l_strId)}
    <div><h2>{f_Both(l_oItem.get("name", l_strId))} <code>{E(l_strId)}</code></h2>
      <p>{f_Both(l_oItem.get("desc", ""), True)}</p>{l_strHow}
      <table class="kv">{"".join(f"<tr><th>{k}</th><td>{v}</td></tr>" for k, v in l_vHead)}</table></div></div>
  <h3>By level</h3>
  <div class="row">{f_Chart(l_vLevels or [])}<p class="note">Stats: what the weapon's level adds (stats.json, a point: {STAT_EFFECTS}).
  EXP to next: weapon EXP to be ready for the next level (levelExp first × scale each level). Smith: gold = {UPG.get("goldPerLevel")} × the level reached, materials at the levels in weapon_upgrade.json "needs".</p></div>
  {f_LevelTable(l_strId, l_oPlay)}
  <div class="cols"><div><h3>Play and timing</h3>{f_Timing(l_oPlay)}</div><div>{l_strBar}</div></div>
  {f_Results(l_oPlay)}{f_Combo(l_oPlay)}
  {l_strUlt}
</section>'''


def main():
    l_vWeapons = [(k, v) for k, v in ITEMS.items() if isinstance(v, dict) and v.get('type') == 'weapon']
    l_vUsed = {PLAY.get(k, {}).get('ultimate') for k, _ in l_vWeapons}
    l_vOther = [k for k, v in MOVES.items() if isinstance(v, dict) and k not in l_vUsed]
    l_strNav = ''.join(f'<a href="#w_{E(k)}">{f_Pic(k, 28)}{f_Both(v.get("name", k))}</a>' for k, v in l_vWeapons)
    l_vSummary = []
    for k, v in l_vWeapons:
        p = PLAY.get(k, {})
        l_vLv, _ = f_Get(p, 'levels')
        l_strUlt = f_Both(MOVES[p['ultimate']]['name']) if p.get('ultimate') in MOVES else '<span class="dim">—</span>'
        l_strFam, _ = f_Family(k)
        l_strPlay, l_bPlayInh = f_Get(p, 'play')
        l_vSummary.append(f'<tr><td>{f_Pic(k, 32)}</td><td><a href="#w_{E(k)}">{f_Both(v.get("name", k))}</a></td><td>{v.get("price")}</td>'
                          f'<td>{f_Stats(v.get("stats"))}</td><td>{f_Val(l_strPlay, l_bPlayInh)}</td><td>{len(l_vLv or [])}</td>'
                          f'<td>{f_Stats((l_vLv or [{}])[-1].get("stats"))}</td><td>{E(l_strFam or "—")}</td><td>{l_strUlt}</td></tr>')
    l_strToday = datetime.date.today().isoformat()
    l_strPage = f'''<!DOCTYPE html>
<html lang="zh-Hant"><head><meta charset="utf-8"><title>TOMS — weapons</title>
<style>
body{{font:14px/1.45 system-ui,"Microsoft JhengHei",sans-serif;margin:0;background:#f6f4ef;color:#222}}
header{{background:#2b2d42;color:#fff;padding:14px 24px}} header h1{{margin:0;font-size:22px}} header p{{margin:4px 0 0;opacity:.8}}
nav{{position:sticky;top:0;background:#fff;border-bottom:1px solid #ddd;padding:6px 16px;display:flex;flex-wrap:wrap;gap:10px;z-index:2}}
nav a{{display:flex;align-items:center;gap:4px;text-decoration:none;color:#333;font-size:13px}}
main{{padding:16px 24px;max-width:1400px}}
.weapon{{background:#fff;border-radius:10px;padding:16px 20px;margin:18px 0;box-shadow:0 1px 4px #0002}}
.top{{display:flex;gap:18px;align-items:flex-start}} .pic{{background:#f1f3f5;border-radius:12px;flex:none}}
h2{{margin:0 0 4px}} h2 code{{font-size:13px;color:#888}} h3{{margin:18px 0 6px;border-bottom:2px solid #eee}} h4{{margin:12px 0 4px}}
table{{border-collapse:collapse;margin:4px 0;font-size:13px}} th,td{{border:1px solid #ddd;padding:3px 7px;text-align:left;vertical-align:top}}
th{{background:#f1f3f5;font-weight:600}} table.lv td:first-child{{text-align:center;background:#fafafa}}
.kv th{{width:190px}} .en{{color:#667}} .dim{{color:#aaa}} .inh{{color:#999;font-style:italic}}
.note{{color:#555;font-size:12px;max-width:760px}} .how{{background:#fff9db;padding:6px 10px;border-radius:6px}}
.row{{display:flex;gap:16px;align-items:center;flex-wrap:wrap}} .cols{{display:flex;gap:30px;flex-wrap:wrap}}
.cols3{{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}} .beats{{margin:0;padding-left:16px;font-size:12px}}
.move{{border-left:4px solid #7f5af0;padding:4px 12px;margin:8px 0;background:#faf8ff}} .chart{{background:#fafafa;border-radius:6px}}
</style></head><body>
<header><h1>TOMS — every weapon, from the data files</h1>
<p>Made {l_strToday} by tools/make_weapon_sheet.py from assets/data: items.json, weapon_play.json, weapon_upgrade.json, special_moves.json,
weapon_trial.json, actives.json, stats.json, text.json. <span class="inh">Grey italic</span> = not set for the weapon, taken from weapon_play.json "default".</p></header>
<nav>{l_strNav}<a href="#other">✦ other moves</a></nav>
<main>
<h2>All weapons</h2>
<table><tr><th></th><th>weapon</th><th>price</th><th>stats worn</th><th>play</th><th>levels</th><th>stats at max level</th><th>smith family</th><th>ultimate</th></tr>
{"".join(l_vSummary)}</table>
{"".join(f_Weapon(k, v) for k, v in l_vWeapons)}
<section class="weapon" id="other"><h2>Other special moves (special_moves.json)</h2>
<p class="note">Moves no weapon names as its ultimate today: the free modes (docs/gameplay/17 §5), spare ultimates, and the monsters' guard moves ("use": "guard", named by moves.json guardPlay).</p>
{"".join(f_Move(k) for k in l_vOther)}</section>
</main></body></html>
'''
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'w', encoding='utf-8', newline='\n') as l_oF:
        l_oF.write(l_strPage)
    print(f'[weapon sheet] {len(l_vWeapons)} weapons, {len(l_vOther)} other moves -> {os.path.relpath(OUT, ROOT)}')


if __name__ == '__main__':
    main()
