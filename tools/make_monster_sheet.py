#!/usr/bin/env python3
"""make_monster_sheet.py -- every floor's monsters as two pages, laid out like DQReference/dq_monsters.html:

    python tools/make_monster_sheet.py   -> docs/gameplay/monsters/stage_monsters.html        (a table: one row a floor x monster)
                                            docs/gameplay/monsters/stage_monster_sprites.html (a grid of the monsters)

Read (nothing typed in): assets/data/story/floors/Fnn.stage.json (the monsters on each floor's map, counted from its
tiles) or Fnn.json "enemies" (a floor with no map: its random mix and boss), story.json and text.json (chapter and
floor names), enemies.json (stats, attack beat, moves, MP, magic, events, drops), magic.json (the spells, the
elements, the INT rule; docs/gameplay/33), moves.json (each move; a move with a
"shape" is a special attack: danger cells, MP, the intro), special_moves.json (special guard plays), items.json (drop
names), battle.json (monsterMp defaults), art_raw/sprites (the map sprites, put in the page).
Categories and filters (chapter, floor, role, how to answer its attacks, special shape, magic, number ranges), sortable
columns, a monster's full record on a click, 中文/English. One file each, no links outside: open from disk.
Run again after a data change. Local only: never upload it (CLAUDE.md).
"""
import base64
import collections
import datetime
import glob
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, 'assets', 'data')
SPRITES = os.path.join(ROOT, 'art_raw', 'sprites')
OUT = os.path.join(ROOT, 'docs', 'gameplay', 'monsters')
DEFAULT_INTERVAL_MS = 4000   # battle_system_foes.cpp: atk_interval_ms when a monster has none


def f_Load(l_strName):
    with open(os.path.join(DATA, l_strName), encoding='utf-8') as l_oF:
        return json.load(l_oF)


ENEMIES = f_Load('enemies.json')
MOVES = f_Load('moves.json')
SPECIAL = f_Load('special_moves.json')
ITEMS = f_Load('items.json')
STORY = f_Load('story.json')
TEXT = f_Load('text.json').get('strings', {})
MP_DEFAULT = f_Load('battle.json').get('monsterMp', {})
MAGIC = f_Load('magic.json')
SPELL_BY_FOE_MOVE = {l_j.get('foeMove'): l_j for l_j in MAGIC.get('spells', {}).values()}
CHAPTER_BOSSES = {l_j.get('boss') for l_j in STORY.get('chapters', []) if l_j.get('boss')}


def f_Text(l_vKey, l_strFallback=''):
    """A text.json key (or a {lang: text} already) -> {zh, en}."""
    l_j = l_vKey if isinstance(l_vKey, dict) else TEXT.get(l_vKey or '', {})
    l_strZh = l_j.get('zh_TW') or l_j.get('en') or l_strFallback
    return {'zh': l_strZh, 'en': l_j.get('en') or l_strZh or l_strFallback}


def f_SpriteUri(l_strFile):
    l_strPath = os.path.join(SPRITES, l_strFile or '')
    if not l_strFile or not os.path.isfile(l_strPath):
        return ''
    with open(l_strPath, 'rb') as l_oF:
        return 'data:image/png;base64,' + base64.b64encode(l_oF.read()).decode('ascii')


def f_Shares(l_vEntries, l_fnValue):
    """Each entry's share of the picks in %: "chance" as given, else its weight (1), scaled to 100."""
    l_vV = [max(0.0, float(l_fnValue(l_j))) for l_j in l_vEntries]
    l_fSum = sum(l_vV) or 1.0
    return [round(l_f * 100.0 / l_fSum) for l_f in l_vV]


def f_Move(l_vEntry):
    l_strId = l_vEntry if isinstance(l_vEntry, str) else l_vEntry.get('id', '')
    l_jM = MOVES.get(l_strId, {}) if isinstance(MOVES.get(l_strId), dict) else {}
    l_strGuard = l_jM.get('guardPlay', '')
    l_jOut = {'id': l_strId, 'kind': l_jM.get('kind', '?'), 'damage': l_jM.get('damage'),
              'chargeMs': l_jM.get('chargeMs'), 'time': l_jM.get('time'), 'hits': l_jM.get('hits'),
              'gapsMs': l_jM.get('gapsMs'), 'shape': l_jM.get('shape', ''), 'mp': l_jM.get('mp'),
              'reduce': l_jM.get('reduce'), 'breakHits': l_jM.get('breakHits'),
              'guardPlay': l_strGuard, 'missing': l_strId not in MOVES,
              'name': f_Text(l_jM.get('text'), l_strId)}
    if l_strGuard:
        l_jOut['guardName'] = f_Text(SPECIAL.get(l_strGuard, {}).get('name'), l_strGuard)
    l_jOut['special'] = bool(l_jOut['shape'] or l_strGuard)
    return l_jOut


def f_Event(l_jE):
    """A monster's battle event ("hpBelow" ...) as words."""
    l_vZh, l_vEn = [], []
    for l_jDo in l_jE.get('do', []):
        if 'say' in l_jDo:
            l_t = f_Text(l_jDo['say'], l_jDo['say'])
            l_vZh.append('說「' + l_t['zh'] + '」')
            l_vEn.append('says "' + l_t['en'] + '"')
        elif 'stat' in l_jDo:
            l_strS = str(l_jDo['stat']).upper()
            l_strV = ('×' + str(l_jDo['mul'])) if 'mul' in l_jDo else ('+' + str(l_jDo.get('add', '')))
            l_vZh.append(l_strS + ' ' + l_strV)
            l_vEn.append(l_strS + ' ' + l_strV)
        elif 'anim' in l_jDo:
            l_vZh.append('播放「' + str(l_jDo['anim']) + '」')
            l_vEn.append('plays "' + str(l_jDo['anim']) + '"')
        else:
            l_s = json.dumps(l_jDo, ensure_ascii=False)
            l_vZh.append(l_s)
            l_vEn.append(l_s)
    l_strOn, l_v = l_jE.get('on', ''), l_jE.get('value', '')
    if l_strOn == 'hpBelow':
        l_strWhenZh, l_strWhenEn = 'HP 低於 %s%%' % l_v, 'HP below %s%%' % l_v
    else:
        l_strWhenZh = l_strWhenEn = '%s %s' % (l_strOn, l_v)
    return {'zh': l_strWhenZh + '：' + '、'.join(l_vZh), 'en': l_strWhenEn + ': ' + ', '.join(l_vEn)}


def f_Magic(l_jE):
    """A monster's "magic" (docs/gameplay/33 §4, §6): its resistance to each element, its INT (and the cut it gives),
    the spells it casts with their share of its picks."""
    l_jM = l_jE.get('magic') or {}
    l_jRes = l_jM.get('resist', {})
    l_jG = MAGIC.get('intGuard', {})
    l_iInt = l_jM.get('int', l_jG.get('from', 10))   # (none given: a plain one)
    l_iOver = l_iInt - l_jG.get('from', 10)
    l_iCut = round(100 * (min(l_jG.get('max', 0.6), l_iOver * l_jG.get('per', 0.01)) if l_iOver >= 0 else l_iOver * l_jG.get('lowPer', 0)))   # below 0: it takes more
    l_vSpells = []
    for l_jS in l_jM.get('spells', []):
        l_jD = SPELL_BY_FOE_MOVE.get(l_jS.get('id'), {})
        l_vSpells.append({'id': l_jS.get('id'), 'name': f_Text(l_jD.get('name'), l_jS.get('id')), 'el': l_jD.get('element', ''),
                          'lv': l_jD.get('level'), 'all': l_jD.get('all', False), 'power': l_jD.get('foePower'),
                          'poison': l_jD.get('poison'), 'share': l_jS.get('chance', 0)})
    return {'res': {l_jEl['id']: l_jRes.get(l_jEl['id'], 1) for l_jEl in MAGIC.get('elements', [])}, 'int': l_iInt,
            'cut': l_iCut, 'spells': l_vSpells}


def f_Monster(l_strId):
    l_jE = ENEMIES.get(l_strId)
    if not isinstance(l_jE, dict):
        return {'id': l_strId, 'missing': True, 'name': {'zh': l_strId, 'en': l_strId}, 'sprite': '', 'role': 'missing',
                'attacks': [], 'moves': [], 'events': [], 'drops': [], 'flags': [], 'magic': {'res': {}, 'int': 0, 'cut': 0, 'spells': []}}
    l_vA = l_jE.get('attacks', [])
    l_vAShare = f_Shares(l_vA, lambda l_j: l_j.get('chance', 100.0 / max(1, len(l_vA))))
    l_vAtt = []
    for l_j, l_i in zip(l_vA, l_vAShare):
        l_jA = {k: v for k, v in l_j.items() if k != 'chance'}
        l_jA['share'] = l_i
        l_vAtt.append(l_jA)
    l_vM = l_jE.get('moves') or ['strike']
    l_bChance = any(isinstance(l_j, dict) and 'chance' in l_j for l_j in l_vM)
    l_vMShare = f_Shares(l_vM, lambda l_j: (l_j.get('chance', 0) if l_bChance else l_j.get('weight', 1))
                         if isinstance(l_j, dict) else (0 if l_bChance else 1))
    l_vMoves = []
    l_jMagic = f_Magic(l_jE)
    l_iSpellShare = min(100, sum(l_j['share'] for l_j in l_jMagic['spells']))   # its spells take their % of all picks first
    for l_j, l_i in zip(l_vM, l_vMShare):
        l_jMv = f_Move(l_j)
        l_jMv['share'] = round(l_i * (100 - l_iSpellShare) / 100)
        l_vMoves.append(l_jMv)
    l_jMp = l_jE.get('mp')
    if isinstance(l_jMp, (int, float)):
        l_jMp = {'max': l_jMp}
    if isinstance(l_jMp, dict):
        l_jMp = dict(MP_DEFAULT, **l_jMp)
        l_jMp.pop('_comment', None)
    elif any(l_m['special'] for l_m in l_vMoves):
        l_jMp = {k: v for k, v in MP_DEFAULT.items() if k != '_comment'}
        l_jMp['default'] = True
    l_strTier = l_jE.get('bossTier', '')
    l_strRole = {'stage': 'stage', 'mini': 'mini', 'final': 'final'}.get(l_strTier, 'boss' if l_jE.get('boss') else 'normal')
    if l_strId in CHAPTER_BOSSES and l_strRole != 'final':
        l_strRole = 'chapter'
    l_vFlags = [l_s for l_s in ('big', 'intro', 'guardsStairs', 'draft') if l_jE.get(l_s)]
    if l_jE.get('behavior'):
        l_vFlags.append('behavior:' + l_jE['behavior'])
    l_vFlags += ['%s x%g' % l_oKv for l_oKv in l_jE.get('weaponResist', {}).items()]   # docs/gameplay/17 §10.1
    l_vFlags += ['special: ' + l_strT for l_strT in l_jE.get('traits', [])]   # docs/gameplay/34 §2.5
    l_vDrops = []
    for l_jD in l_jE.get('drops', []):
        l_jI = ITEMS.get(l_jD.get('item', ''), {})
        l_vDrops.append({'item': l_jD.get('item', ''), 'chance': l_jD.get('chance', 1.0),
                         'name': f_Text(l_jI.get('name') if isinstance(l_jI, dict) else None, l_jD.get('item', ''))})
    return {
        'id': l_strId, 'name': f_Text(l_jE.get('name'), l_strId), 'sprite': f_SpriteUri(l_jE.get('sprite')),
        'hp': l_jE.get('hp'), 'atk': l_jE.get('atk'), 'def': l_jE.get('def'), 'exp': l_jE.get('exp'),
        'gold': l_jE.get('gold'), 'weaponExp': l_jE.get('weaponExp'), 'body': l_jE.get('body'),
        'break': l_jE.get('break'), 'interval': l_jE.get('atk_interval_ms', DEFAULT_INTERVAL_MS),
        'intervalDefault': 'atk_interval_ms' not in l_jE, 'mp': l_jMp, 'role': l_strRole, 'flags': l_vFlags,
        'look': l_jE.get('look', ''), 'attacks': l_vAtt, 'moves': l_vMoves, 'magic': l_jMagic,
        'events': [f_Event(l_j) for l_j in l_jE.get('events', [])], 'drops': l_vDrops,
        'note': l_jE.get('_boss') or l_jE.get('_what') or '',
    }


def f_Floors():
    l_jChapters = {}
    for l_jC in STORY.get('chapters', []):
        l_strN = l_jC['id'].replace('ch_', '')
        l_jT = f_Text('story.ch%s.title' % l_strN, l_jC.get('title', l_jC['id']))
        if l_jT['en'] == l_jT['zh'] == l_jC.get('title'):
            l_jT = {'zh': l_jC.get('title', l_jC['id']), 'en': l_jC.get('title', l_jC['id'])}
        l_jChapters[l_jC['id']] = {'id': l_jC['id'], 'name': l_jT, 'bossFloor': l_jC.get('bossFloor', ''),
                                   'boss': l_jC.get('boss', ''), 'n': int(l_strN)}
    l_vFloors, l_vRows = [], []
    for l_strPath in sorted(glob.glob(os.path.join(DATA, 'story', 'floors', 'F*.json'))):
        l_strBase = os.path.basename(l_strPath)
        if not re.match(r'F\d+\.json$', l_strBase):
            continue
        l_strF = l_strBase[:-5]
        with open(l_strPath, encoding='utf-8') as l_oF:
            l_jF = json.load(l_oF)
        l_strStage = os.path.join(DATA, 'story', 'floors', l_strF + '.stage.json')
        l_jFloor = {'id': l_strF, 'n': int(l_strF[1:]), 'act': l_jF.get('act', ''),
                    'name': f_Text(l_jF.get('name'), l_strF), 'map': os.path.isfile(l_strStage)}
        l_vFloors.append(l_jFloor)
        l_strChapterBoss = l_jChapters.get(l_jF.get('act', ''), {})
        l_bBossFloor = l_strChapterBoss.get('bossFloor') == l_strF
        if l_jFloor['map']:
            with open(l_strStage, encoding='utf-8') as l_oF:
                l_jS = json.load(l_oF)
            l_oCount = collections.Counter(''.join(l_jS.get('tiles', [])))
            l_jPer = collections.OrderedDict()
            for l_strCh, l_strWhat in l_jS.get('legend', {}).items():
                if isinstance(l_strWhat, str) and l_strWhat.startswith('monster:') and l_oCount[l_strCh]:
                    l_strM = l_strWhat.split(':', 1)[1]
                    l_jPer[l_strM] = l_jPer.get(l_strM, 0) + l_oCount[l_strCh]
            for l_strM, l_iN in l_jPer.items():
                l_vRows.append({'f': l_strF, 'm': l_strM, 'n': l_iN,
                                'floorBoss': l_bBossFloor and l_strM == l_strChapterBoss.get('boss')})
        else:
            l_jEn = l_jF.get('enemies', {}) or {}
            l_vCount = l_jEn.get('count') or []
            l_strRange = '%s–%s' % tuple(l_vCount[:2]) if len(l_vCount) >= 2 else ''
            for l_strM in l_jEn.get('mix', []):
                l_vRows.append({'f': l_strF, 'm': l_strM, 'n': None, 'random': l_strRange, 'floorBoss': False})
            if l_jEn.get('boss'):
                l_vRows.append({'f': l_strF, 'm': l_jEn['boss'], 'n': 1, 'floorBoss': True})
    l_vFloors.sort(key=lambda l_j: l_j['n'])
    return l_jChapters, l_vFloors, l_vRows


PAGE = r"""<!DOCTYPE html>
<html lang="zh-Hant">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TOMS stage monsters</title>
<style>
:root { --bg:#f6f7f9; --panel:#fff; --line:#dde1e7; --text:#1d2330; --dim:#667085; --accent:#2f6fde; --accent-soft:#e8f0fd; --hi:#fff6d6; --boss:#b4232a; --mini:#b25e09; --sp:#7a3fc4; }
@media (prefers-color-scheme: dark) { :root { --bg:#14171c; --panel:#1c2027; --line:#2c323c; --text:#e6e9ef; --dim:#9aa3b2; --accent:#7aa7ff; --accent-soft:#22314d; --hi:#3a3420; --boss:#ff7b7b; --mini:#f0a35a; --sp:#c49bff; } }
* { box-sizing: border-box; }
html, body { height:100%; }
body { display:flex; flex-direction:column; margin:0; font: 14px/1.45 system-ui, -apple-system, "Segoe UI", "Microsoft JhengHei", sans-serif; background:var(--bg); color:var(--text); }
header { padding:12px 18px; border-bottom:1px solid var(--line); background:var(--panel); display:flex; gap:16px; align-items:baseline; flex-wrap:wrap; }
header h1 { font-size:18px; margin:0; }
header .note { color:var(--dim); font-size:12px; }
header nav { display:flex; gap:4px; }
header nav a { padding:3px 10px; border-radius:4px; text-decoration:none; color:var(--accent); }
header nav a.on { background:var(--accent); color:#fff; }
#lang { margin-left:auto; }
.app { display:grid; grid-template-columns: 240px 1fr; flex:1; min-height:0; }
aside { border-right:1px solid var(--line); overflow:auto; background:var(--panel); padding:8px 0; }
aside h3 { font-size:12px; text-transform:uppercase; letter-spacing:.05em; color:var(--dim); margin:12px 14px 4px; }
aside ul { list-style:none; margin:0; padding:0; }
aside li { padding:3px 14px; cursor:pointer; display:flex; justify-content:space-between; gap:8px; }
aside li:hover { background:var(--accent-soft); }
aside li.on { background:var(--accent); color:#fff; }
aside li .n { color:var(--dim); font-variant-numeric:tabular-nums; }
aside li.on .n { color:#fff; }
aside .filterbox { margin:4px 14px; width:calc(100% - 28px); padding:4px 6px; border:1px solid var(--line); border-radius:4px; background:var(--bg); color:var(--text); }
main { display:flex; flex-direction:column; overflow:hidden; }
.filters { padding:10px 14px; border-bottom:1px solid var(--line); background:var(--panel); display:flex; flex-wrap:wrap; gap:8px 14px; align-items:center; }
.filters input[type=search] { width:220px; }
.filters select { max-width:200px; }
.filters input, .filters select { padding:4px 6px; border:1px solid var(--line); border-radius:4px; background:var(--bg); color:var(--text); font:inherit; }
.filters .rng { display:flex; align-items:center; gap:3px; }
.filters .rng input { width:60px; }
.filters label { color:var(--dim); font-size:12px; }
button { padding:4px 10px; border:1px solid var(--line); border-radius:4px; background:var(--panel); color:var(--text); cursor:pointer; font:inherit; }
button:hover { border-color:var(--accent); }
.count { color:var(--dim); font-size:12px; }
.body { display:grid; grid-template-columns: 1fr 470px; overflow:hidden; flex:1; }
.body.nodetail { grid-template-columns: 1fr 0; }
.tablewrap { overflow:auto; }
table { border-collapse:collapse; width:100%; font-variant-numeric:tabular-nums; }
th, td { padding:4px 8px; border-bottom:1px solid var(--line); text-align:left; white-space:nowrap; }
th { position:sticky; top:0; background:var(--panel); cursor:pointer; user-select:none; font-size:12px; color:var(--dim); z-index:1; }
th.num, td.num { text-align:right; }
th.sorted { color:var(--accent); }
tbody tr { cursor:pointer; }
tbody tr:hover { background:var(--accent-soft); }
tbody tr.sel { background:var(--hi); }
td.mon { display:flex; align-items:center; gap:6px; }
td.mon img { width:28px; height:28px; image-rendering:pixelated; object-fit:contain; }
td .dim, .dim { color:var(--dim); font-size:12px; }
td.att { max-width:300px; overflow:hidden; text-overflow:ellipsis; }
.role { border-radius:10px; padding:0 7px; font-size:12px; white-space:nowrap; }
.role.chapter, .role.final { background:var(--boss); color:#fff; }
.role.stage, .role.boss { background:#c2410c; color:#fff; }
.role.missing { background:var(--line); color:var(--dim); }
.role.mini { background:var(--mini); color:#fff; }
.role.normal { background:var(--accent-soft); }
.sp { color:var(--sp); font-weight:600; }
.el { border-radius:4px; padding:0 4px; font-size:12px; margin-right:2px; white-space:nowrap; }
.el.weak { background:#dc2626; color:#fff; }
.el.resist { background:#2563eb; color:#fff; }
.el.immune { background:#475569; color:#fff; }
.el.cast { background:#7c3aed; color:#fff; }
.restab { display:grid; grid-template-columns: repeat(4, 1fr); margin:6px 10px; gap:4px; text-align:center; }
.restab div { background:var(--bg); border-radius:4px; padding:3px; }
.restab b { display:block; font-size:11px; color:var(--dim); font-weight:normal; }
.empty { color:var(--dim); padding:30px; text-align:center; }
.detail { border-left:1px solid var(--line); overflow:auto; background:var(--panel); padding:14px 16px; }
.detail .top { display:flex; gap:14px; align-items:center; }
.detail .top img { width:96px; height:96px; image-rendering:pixelated; background:var(--bg); border-radius:6px; }
.detail h2 { margin:0 0 2px; font-size:20px; }
.detail .sub { color:var(--dim); margin:2px 0; }
.detail .tags { display:flex; gap:6px; flex-wrap:wrap; margin:6px 0 4px; }
.detail .tag { background:var(--accent-soft); border-radius:10px; padding:1px 8px; font-size:12px; cursor:pointer; }
.detail section { border:1px solid var(--line); border-radius:6px; margin:10px 0; }
.detail section h4 { margin:0; padding:6px 10px; background:var(--accent-soft); border-radius:6px 6px 0 0; font-size:13px; }
.detail section.special h4 { background:var(--sp); color:#fff; }
.detail section .hint { color:var(--dim); font-size:12px; margin:6px 10px; }
.detail .stats { display:grid; grid-template-columns: repeat(4, 1fr); margin:6px 10px; gap:4px; text-align:center; }
.detail .stats div { background:var(--bg); border-radius:4px; padding:3px; }
.detail .stats b { display:block; font-size:11px; color:var(--dim); font-weight:normal; }
.detail table { margin:4px 0 6px; font-size:13px; }
.detail table th { position:static; cursor:default; background:none; }
.detail table td { white-space:normal; }
.detail dl { display:grid; grid-template-columns: 110px 1fr; margin:6px 10px; gap:2px 10px; font-size:13px; }
.detail dt { color:var(--dim); }
.detail dd { margin:0; }
.bar { display:inline-block; height:6px; background:var(--accent); border-radius:3px; vertical-align:middle; margin-right:4px; }
.grid { display:grid; grid-template-columns: repeat(auto-fill, minmax(128px, 1fr)); gap:8px; padding:10px; }
.card { background:var(--panel); border:1px solid var(--line); border-radius:6px; padding:6px; cursor:pointer; text-align:center; display:flex; flex-direction:column; align-items:center; }
.card:hover { border-color:var(--accent); }
.card.sel { background:var(--hi); }
.card img { width:96px; height:96px; image-rendering:pixelated; object-fit:contain; }
.card .nm { font-size:12px; margin-top:4px; line-height:1.25; }
.card .gm { font-size:11px; color:var(--dim); }
.view-sprites table#main, .view-table .grid, .view-table #sortBy { display:none; }
</style>
</head>
<body>
<header>
  <h1 data-t="title"></h1>
  <nav><a href="stage_monsters.html" class="__NAVT__" data-t="navTable"></a><a href="stage_monster_sprites.html" class="__NAVS__" data-t="navSprites"></a></nav>
  <span class="note"><span data-t="note"></span> __MADE__</span>
  <button id="lang" title="中文 / English"></button>
</header>
<div class="app">
  <aside id="side"></aside>
  <main>
    <div class="filters">
      <input type="search" id="q" data-tp="search">
      <select id="fChapter"><option data-t="allChapters" value=""></option></select>
      <select id="fFloor"><option data-t="allFloors" value=""></option></select>
      <select id="fRole"><option data-t="allRoles" value=""></option></select>
      <select id="fAnswer"><option data-t="allAnswers" value=""></option></select>
      <select id="fMagic"><option data-t="allMagic" value=""></option></select>
      <select id="fSpecial"><option data-t="allSpecial" value=""></option><option data-t="hasSpecial" value="1"></option><option data-t="noSpecial" value="0"></option></select>
      <span class="rng"><label>HP</label><input id="hpMin" type="number" data-tp="min"><input id="hpMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="ATK"></label><input id="atkMin" type="number" data-tp="min"><input id="atkMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="DEF"></label><input id="defMin" type="number" data-tp="min"><input id="defMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="EXP"></label><input id="expMin" type="number" data-tp="min"><input id="expMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="Gold"></label><input id="goldMin" type="number" data-tp="min"><input id="goldMax" type="number" data-tp="max"></span>
      <span class="rng"><label data-t="INT"></label><input id="intMin" type="number" data-tp="min"><input id="intMax" type="number" data-tp="max"></span>
      <label><input type="checkbox" id="fOnce"> <span data-t="once"></span></label>
      <select id="sortBy"><option data-t="sortFloor" value="floor,1"></option><option data-t="sortName" value="name,1"></option><option value="hp,-1">HP</option><option value="atk,-1" data-t="ATK"></option><option value="def,-1" data-t="DEF"></option><option value="exp,-1" data-t="EXP"></option><option value="gold,-1" data-t="Gold"></option><option value="int,-1" data-t="INT"></option></select>
      <button id="reset" data-t="clear"></button>
      <button id="csv" data-t="csv"></button>
      <span class="count" id="count"></span>
    </div>
    <div class="body nodetail view-__VIEW__" id="body">
      <div class="tablewrap" id="tw">
        <div class="grid" id="grid"></div>
        <table id="main"><thead><tr id="head"></tr></thead><tbody id="rows"></tbody></table>
        <div class="empty" id="none" hidden></div>
      </div>
      <div class="detail" id="detail"></div>
    </div>
  </main>
</div>
<script id="data" type="application/json">__DATA__</script>
<script>
"use strict";
const VIEW = "__VIEW__";
const D = JSON.parse(document.getElementById("data").textContent);
const UI = {
  en: { title: "Tower of the Sorcerer — monsters by floor", navTable: "Table", navSprites: "Sprites", lang: "中文",
        note: "From the game's data files (enemies.json, moves.json, the floor maps). Made", search: "Name, id, move, item...",
        allChapters: "All chapters", allFloors: "All floors", allRoles: "All roles", allAnswers: "All answers", allSpecial: "Special: any",
        hasSpecial: "Has a special", noSpecial: "No special", min: "min", max: "max", once: "one row a monster", sortFloor: "Sort: floor",
        sortName: "Sort: name", clear: "Clear", csv: "Save as CSV", rows: "rows", monsters: "monsters", none: "No monster matches. Clear a filter.",
        Chapters: "Chapters", Floors: "Floors", Roles: "Roles", Answers: "How to answer its attacks", Shapes: "Special attack cells",
        findFloor: "find a floor...", Floor: "Floor", Chapter: "Ch.", Monster: "Monster", Role: "Role", Count: "On floor", HP: "HP", ATK: "ATK",
        DEF: "DEF", EXP: "EXP", Gold: "Gold", Speed: "Attack every", Attacks: "Normal attacks", Special: "Special attack",
        role: { normal: "Monster", mini: "Mini boss", stage: "Stage boss", chapter: "Chapter boss", final: "Final boss", boss: "Boss", missing: "No data" },
        floorBoss: "floor boss", random: "random", randomFloor: "random floor (no map): its mix", moreFloors: "more",
        stats: "Stats", wExp: "Weapon EXP", body: "Body size", brk: "Break", mp: "MP", mpMax: "max", mpStart: "start", mpRegen: "regen/s",
        mpCost: "special costs", byDefault: "(default)",
        attH: "Normal attacks (the attack beat)", attHint: "When its clock fills it shows a pose; the player answers it. Share = how often it picks that attack.",
        pose: "Pose", answer: "Answer", share: "Share", clip: "Animation", noBeat: "no attack beat",
        movH: "Moves (its intent)", movHint: "What it does when its clock fills. A special is picked only when it has the MP.",
        move: "Move", kind: "Kind", dmg: "Damage", windUp: "Wind-up", hits: "hits", cells: "Cells", guardPlay: "Guard play",
        spH: "Special attack", spHint: "A move with danger cells: it powers up (glow, its cells light), the fight waits for its intro (banner \"必殺技！\"), then it strikes; stand clear of the cells or guard.",
        noSp: "No special attack.", evH: "Battle events", dropH: "Drops", floorsH: "On floors", flags: { big: "big", intro: "boss intro", guardsStairs: "guards the stairs", draft: "draft stats" },
        noteH: "Note", missing: "not in enemies.json!", times: "×ATK", sec: "s", look: "Look", shownShare: "Share of picks",
        Magic: "Magic", INT: "INT", magH: "Magic", magHint: "The hero's spells do this much to it, by element (×1 normal). INT above 10 takes 1% off every spell (at most 60%).",
        intCut: "every spell", spellsH: "Spells it casts", spellHint: "A spell is picked for its share of all picks; the rest go to its moves. It is a monster move: wind-up, then the hit (a combo breaks it).",
        noSpells: "Casts no spells.", lvl: "Lv", allTargets: "the hero (big)", power: "Damage", poisonT: "poison", ticks: "ticks", perTick: "max HP a tick", element: "Element",
        Elements: "Magic", magCat: { weak: "weak to", resist: "resists", immune: "immune to", casts: "casts" }, normal: "normal", immuneW: "immune",
        allMagic: "Magic: any" },
  zh: { title: "魔法塔 — 各樓層怪物一覽", navTable: "表格", navSprites: "圖鑑", lang: "EN",
        note: "讀自遊戲資料檔（enemies.json、moves.json、各樓層地圖）。產生於", search: "名字、id、招式、道具……",
        allChapters: "全部章節", allFloors: "全部樓層", allRoles: "全部角色", allAnswers: "全部應對", allSpecial: "必殺技：不限",
        hasSpecial: "有必殺技", noSpecial: "沒有必殺技", min: "最小", max: "最大", once: "每隻怪物一列", sortFloor: "排序：樓層",
        sortName: "排序：名字", clear: "清除", csv: "存成 CSV", rows: "列", monsters: "隻怪物", none: "沒有符合的怪物，請清除篩選。",
        Chapters: "章節", Floors: "樓層", Roles: "角色", Answers: "怎麼應對牠的攻擊", Shapes: "必殺技範圍",
        findFloor: "找樓層……", Floor: "樓層", Chapter: "章", Monster: "怪物", Role: "角色", Count: "數量", HP: "HP", ATK: "攻擊",
        DEF: "防禦", EXP: "經驗", Gold: "金錢", Speed: "攻擊間隔", Attacks: "普通攻擊", Special: "必殺技",
        role: { normal: "一般怪物", mini: "小頭目", stage: "關卡頭目", chapter: "章節頭目", final: "最終頭目", boss: "頭目", missing: "缺資料" },
        floorBoss: "樓層頭目", random: "隨機", randomFloor: "隨機樓層（無地圖）：出現的怪物", moreFloors: "更多",
        stats: "數值", wExp: "武器經驗", body: "體型", brk: "破防值", mp: "MP", mpMax: "上限", mpStart: "開場", mpRegen: "每秒回復",
        mpCost: "必殺技消耗", byDefault: "（預設）",
        attH: "普通攻擊（攻擊時刻）", attHint: "攻擊條滿時牠擺出架勢，玩家照提示應對。比例＝選到這招的機率。",
        pose: "架勢", answer: "應對", share: "比例", clip: "動畫", noBeat: "沒有攻擊時刻",
        movH: "招式（意圖）", movHint: "攻擊條滿時要做的事。必殺技要 MP 夠才會被選到。",
        move: "招式", kind: "種類", dmg: "傷害", windUp: "蓄力", hits: "段", cells: "範圍", guardPlay: "防禦玩法",
        spH: "必殺技", spHint: "有危險格的招式：牠先蓄力（發光、亮起危險格），整場戰鬥停下播放登場（「必殺技！」橫幅），然後出招；站出危險格或格擋。",
        noSp: "沒有必殺技。", evH: "戰鬥事件", dropH: "掉落", floorsH: "出現樓層", flags: { big: "大型", intro: "頭目登場", guardsStairs: "守樓梯", draft: "草稿數值" },
        noteH: "備註", missing: "enemies.json 裡沒有！", times: "×攻擊", sec: "秒", look: "外觀", shownShare: "選中比例",
        Magic: "魔法", INT: "智力", magH: "魔法", magHint: "主角的咒文依屬性對牠造成的倍率（×1 為一般）。智力超過 10 每點減少 1% 咒文傷害（最多 60%）。",
        intCut: "所有咒文", spellsH: "會施放的咒文", spellHint: "咒文依它佔所有選招的比例被選中，其餘才輪到招式。它也是怪物招式：先蓄力再命中（連擊可打斷）。",
        noSpells: "不會施法。", lvl: "Lv", allTargets: "主角（大招）", power: "傷害", poisonT: "中毒", ticks: "次", perTick: "最大 HP／次", element: "屬性",
        Elements: "魔法", magCat: { weak: "怕", resist: "抗", immune: "無效", casts: "會施放" }, normal: "一般", immuneW: "無效",
        allMagic: "魔法：不限" } };
const POSE = { zh: { lunge: "突進", slam: "重擊", sweep_low: "低掃", sweep_high: "高掃", cast: "施法" },
               en: { lunge: "Lunge", slam: "Slam", sweep_low: "Low sweep", sweep_high: "High sweep", cast: "Cast" } };
const ANSWER = { zh: { tap: "看準時機點擊", dodge: "閃避", guard: "格擋", move: "走位躲開", taps: "連打", shape: "畫出圖形" },
                 en: { tap: "Tap in time", dodge: "Dodge", guard: "Guard", move: "Move off the cells", taps: "Tap fast", shape: "Draw a shape" } };
const DIR = { up: "↑", down: "↓", left: "←", right: "→" };
const KIND = { zh: { strike: "普通攻擊", heavy: "重擊（完美格擋可反彈）", jabs: "連擊（擋，別連段）", spell: "法術（連擊可打斷）", guard: "防禦" },
               en: { strike: "Strike", heavy: "Heavy (a perfect guard parries)", jabs: "Jabs (guard, don't combo)", spell: "Spell (a combo breaks it)", guard: "Guard" } };
const SHAPE = { zh: { near: "前排", line: "直線", fan: "扇形", circle: "圓", triangle: "三角", square: "方形", star: "星形", pentagram: "五芒星" },
                en: { near: "near row", line: "line", fan: "fan", circle: "circle", triangle: "triangle", square: "square", star: "star", pentagram: "pentagram" } };
let LANG = localStorage.getItem("tomsSheetLang") || "zh";
const T = k => UI[LANG][k] ?? UI.en[k] ?? k;
const W = (tab, k) => (tab[LANG] && tab[LANG][k]) || k;
const NM = o => o ? (o[LANG] || o.en || o.zh || "") : "";
const esc = s => String(s ?? "").replace(/[&<>"]/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
const FLOOR = Object.fromEntries(D.floors.map(f => [f.id, f]));
const answerText = a => W(ANSWER, a.answer) + (a.dodge ? " " + (DIR[a.dodge] || a.dodge) : "") + (a.waves ? " ×" + a.waves : "") +
  (a.need ? " ×" + a.need : "") + (a.shape ? " " + W(SHAPE, a.shape) : "") + (a.noGuard ? (LANG === "zh" ? "（不能擋）" : " (no guard)") : "") +
  (a.noDodge ? (LANG === "zh" ? "（不能閃）" : " (no dodge)") : "");
const clipName = c => c ? c.replace(/^attack_/, "") : "";
const specials = m => m.moves.filter(x => x.special);
const EL = id => NM(D.elements[id]) || id;
const resKind = v => v === 0 ? "immune" : v >= D.weakAt ? "weak" : v <= D.resistAt ? "resist" : (v > 1 ? "weak" : v < 1 ? "resist" : "");
const magicTags = m => { const out = []; const g = m.magic || {res: {}, spells: []};
  Object.entries(g.res).forEach(([e, v]) => { const k = resKind(v); if (k) out.push(k + ":" + e); });
  [...new Set(g.spells.map(s => s.el))].forEach(e => out.push("casts:" + e)); return out; };
const magicLabel = t => { const [k, e] = t.split(":"); return T("magCat")[k] + " " + EL(e); };
const magicChips = m => magicTags(m).map(t => { const [k, e] = t.split(":"); return '<span class="el ' + (k === "casts" ? "cast" : k) + '" title="' + esc(magicLabel(t)) + '">' +
  (k === "casts" ? "✦" : k === "weak" ? "▲" : k === "resist" ? "▼" : "✕") + esc(EL(e)) + "</span>"; }).join("");

// rows: one per floor x monster
const ROWS = D.rows.map((r, i) => {
  const m = D.monsters[r.m], f = FLOOR[r.f] || {id: r.f, n: 0, act: ""};
  return Object.assign({}, r, { i, m, f, floor: f.n, ch: f.act, role: m.role, hp: m.hp, atk: m.atk, def: m.def, exp: m.exp, gold: m.gold,
    interval: m.interval, answers: [...new Set(m.attacks.map(a => a.answer))], shapes: [...new Set(specials(m).map(x => x.shape || "guard"))],
    int: (m.magic || {}).int || 0, mags: magicTags(m) });
});
const BYMON = {};
ROWS.forEach(r => (BYMON[r.m.id] = BYMON[r.m.id] || []).push(r));
const nameOf = r => NM(r.m.name);
const text = r => [r.m.id, r.m.name.zh, r.m.name.en, r.f.id, NM(r.f.name), ...r.m.moves.map(x => x.id + " " + x.name.zh + " " + x.name.en),
  ...r.m.drops.map(d => d.item + " " + d.name.zh + " " + d.name.en), ...r.m.attacks.map(a => (a.clip || "") + " " + a.pose),
  ...((r.m.magic || {}).spells || []).map(s => s.id + " " + s.name.zh + " " + s.name.en)].join(" ").toLowerCase();
ROWS.forEach(r => r.text = text(r));

const S = { q: "", ch: "", fl: "", role: "", ans: "", shape: "", mag: "", sp: "", once: false, sort: "floor", dir: 1, sel: "" };
const chName = id => { const c = D.chapters[id]; return c ? (LANG === "zh" ? "第 " + c.n + " 章 " : "Ch. " + c.n + " ") + NM(c.name) : (id || "—"); };
const floorName = id => { const f = FLOOR[id]; return f ? id + " " + NM(f.name) : id; };
const cnt = f => { const c = new Map(); ROWS.forEach(r => f(r).forEach(v => v && c.set(v, (c.get(v) || 0) + 1))); return [...c.entries()]; };
const ROLES = ["final", "chapter", "stage", "boss", "mini", "normal", "missing"];
const CAT = {
  ch: cnt(r => [r.ch]).sort((a, b) => (D.chapters[a[0]]?.n ?? 99) - (D.chapters[b[0]]?.n ?? 99)),
  fl: cnt(r => [r.f.id]).sort((a, b) => FLOOR[a[0]].n - FLOOR[b[0]].n),
  role: cnt(r => [r.role]).sort((a, b) => ROLES.indexOf(a[0]) - ROLES.indexOf(b[0])),
  ans: cnt(r => r.answers).sort((a, b) => b[1] - a[1]),
  shape: cnt(r => r.shapes).sort((a, b) => b[1] - a[1]),
  mag: cnt(r => r.mags).sort((a, b) => ["weak", "resist", "immune", "casts"].indexOf(a[0].split(":")[0]) - ["weak", "resist", "immune", "casts"].indexOf(b[0].split(":")[0]) || a[0].localeCompare(b[0])),
};
const LABEL = { ch: chName, fl: floorName, role: v => T("role")[v] || v, ans: v => W(ANSWER, v), shape: v => v === "guard" ? T("guardPlay") : W(SHAPE, v), mag: magicLabel };

function fillSelect(id, list, name) {
  const el = document.getElementById(id);
  [...el.options].filter(o => !o.dataset.t).forEach(o => o.remove());
  list.forEach(([v, n]) => { if (!v) return; const o = document.createElement("option"); o.value = v; o.textContent = name(v) + " (" + n + ")"; el.appendChild(o); });
}
function fillSelects() { fillSelect("fChapter", CAT.ch, LABEL.ch); fillSelect("fFloor", CAT.fl, LABEL.fl); fillSelect("fRole", CAT.role, LABEL.role); fillSelect("fAnswer", CAT.ans, LABEL.ans); fillSelect("fMagic", CAT.mag, LABEL.mag); }
function applyLang() {
  document.documentElement.lang = LANG === "zh" ? "zh-Hant" : "en";
  document.title = T("title");
  document.querySelectorAll("[data-t]").forEach(e => e.textContent = T(e.dataset.t));
  document.querySelectorAll("[data-tp]").forEach(e => e.placeholder = T(e.dataset.tp));
  document.getElementById("lang").textContent = T("lang");
}

function side() {
  const el = document.getElementById("side");
  el.innerHTML = "";
  [["ch", "Chapters"], ["role", "Roles"], ["ans", "Answers"], ["shape", "Shapes"], ["mag", "Elements"], ["fl", "Floors"]].forEach(([key, title]) => {
    const h = document.createElement("h3"); h.textContent = T(title); el.appendChild(h);
    let box = null;
    if (key === "fl") { box = document.createElement("input"); box.className = "filterbox"; box.placeholder = T("findFloor"); el.appendChild(box); }
    const ul = document.createElement("ul"); el.appendChild(ul);
    const draw = () => {
      ul.innerHTML = "";
      const q = box ? box.value.toLowerCase() : "";
      CAT[key].filter(([v]) => !q || LABEL[key](v).toLowerCase().includes(q)).forEach(([v, n]) => {
        const li = document.createElement("li"); if (S[key] === v) li.className = "on";
        li.innerHTML = "<span></span><span class=n></span>"; li.firstChild.textContent = LABEL[key](v); li.lastChild.textContent = n;
        li.onclick = () => { S[key] = S[key] === v ? "" : v; sync(); };
        ul.appendChild(li);
      });
    };
    if (box) box.oninput = draw;
    draw();
  });
}

const val = id => { const v = document.getElementById(id).value; return v === "" ? null : Number(v); };
function match(r) {
  if (S.q && !S.q.split(/\s+/).every(w => r.text.includes(w))) return false;
  if (S.ch && r.ch !== S.ch) return false;
  if (S.fl && r.f.id !== S.fl) return false;
  if (S.role && r.role !== S.role) return false;
  if (S.ans && !r.answers.includes(S.ans)) return false;
  if (S.shape && !r.shapes.includes(S.shape)) return false;
  if (S.mag && !r.mags.includes(S.mag)) return false;
  if (S.sp === "1" && !r.shapes.length) return false;
  if (S.sp === "0" && r.shapes.length) return false;
  for (const k of ["hp", "atk", "def", "exp", "gold", "int"]) {
    const lo = val(k + "Min"), hi = val(k + "Max");
    if (lo !== null && !(r[k] >= lo)) return false;
    if (hi !== null && !(r[k] <= hi)) return false;
  }
  return true;
}
function cmp(a, b) {
  if (S.sort === "floor") return ((a.floor - b.floor) || (b.floorBoss - a.floorBoss) || nameOf(a).localeCompare(nameOf(b))) * S.dir;
  if (S.sort === "name") return nameOf(a).localeCompare(nameOf(b)) * S.dir || a.floor - b.floor;
  const x = a[S.sort], y = b[S.sort];
  if (typeof x === "number" && typeof y === "number") return (x - y) * S.dir || a.floor - b.floor;
  return String(x ?? "").localeCompare(String(y ?? "")) * S.dir;
}

const COLS = [
  { k: "floor", t: "Floor" }, { k: "ch", t: "Chapter" }, { k: "name", t: "Monster" }, { k: "role", t: "Role" }, { k: "n", t: "Count", num: 1 },
  { k: "hp", t: "HP", num: 1 }, { k: "atk", t: "ATK", num: 1 }, { k: "def", t: "DEF", num: 1 }, { k: "exp", t: "EXP", num: 1 },
  { k: "gold", t: "Gold", num: 1 }, { k: "int", t: "INT", num: 1 }, { k: "interval", t: "Speed", num: 1 }, { k: "att", t: "Attacks" }, { k: "sp", t: "Special" },
  { k: "mag", t: "Magic" }];
let LIST = [];
function render() {
  LIST = ROWS.filter(match).sort(cmp);
  if (S.once) { const seen = new Set(); LIST = LIST.filter(r => !seen.has(r.m.id) && seen.add(r.m.id)); }
  const mons = new Set(LIST.map(r => r.m.id)).size;
  document.getElementById("count").textContent = (VIEW === "sprites" ? "" : LIST.length + " " + T("rows") + ", ") + mons + " " + T("monsters");
  document.getElementById("none").hidden = LIST.length > 0;
  document.getElementById("none").textContent = T("none");
  if (VIEW === "sprites") return grid();
  const head = document.getElementById("head");
  head.innerHTML = "";
  COLS.forEach(c => {
    const th = document.createElement("th"); th.textContent = T(c.t) + (S.sort === c.k ? (S.dir > 0 ? " ▲" : " ▼") : "");
    if (c.num) th.className = "num"; if (S.sort === c.k) th.classList.add("sorted");
    if (!["att", "sp", "mag"].includes(c.k)) th.onclick = () => { if (S.sort === c.k) S.dir = -S.dir; else { S.sort = c.k; S.dir = c.num && c.k !== "floor" ? -1 : 1; } render(); };
    head.appendChild(th);
  });
  const tb = document.getElementById("rows");
  const frag = document.createDocumentFragment();
  LIST.forEach(r => {
    const tr = document.createElement("tr"); if (r.m.id === S.sel) tr.className = "sel";
    const m = r.m, sp = specials(m);
    const cells = {
      floor: esc(r.f.id) + ' <span class="dim">' + esc(NM(r.f.name)) + "</span>",
      ch: esc(D.chapters[r.ch] ? D.chapters[r.ch].n : (r.ch || "")),
      name: (m.sprite ? '<img src="' + m.sprite + '" alt="">' : "") + esc(NM(m.name)) + (m.missing ? ' <span class="sp">' + T("missing") + "</span>" : ""),
      role: '<span class="role ' + m.role + '">' + esc(T("role")[m.role]) + "</span>" + (r.floorBoss && m.role === "normal" ? ' <span class="dim">' + T("floorBoss") + "</span>" : ""),
      n: r.n == null ? '<span class="dim">' + T("random") + "</span>" : r.n,
      hp: m.hp ?? "", atk: m.atk ?? "", def: m.def ?? "", exp: m.exp ?? "", gold: m.gold ?? "",
      interval: m.interval ? (m.interval / 1000).toFixed(1) + T("sec") : "",
      att: esc(m.attacks.map(a => W(POSE, a.pose) + "→" + answerText(a)).join(" · ")),
      sp: sp.length ? '<span class="sp">' + esc(sp.map(x => NM(x.guardPlay ? x.guardName : x.name)).join(LANG === "zh" ? "、" : ", ")) + "</span>" : "",
      int: (m.magic || {}).int || "",
      mag: magicChips(m),
    };
    COLS.forEach(c => {
      const td = document.createElement("td"); if (c.num) td.className = "num";
      if (c.k === "name") td.className = "mon"; if (c.k === "att") { td.className = "att"; td.title = td.textContent; }
      td.innerHTML = cells[c.k];
      if (c.k === "att") td.title = m.attacks.map(a => W(POSE, a.pose) + " → " + answerText(a) + " " + a.share + "%").join("\n");
      tr.appendChild(td);
    });
    tr.onclick = () => { S.sel = m.id; detail(m.id); document.querySelectorAll("tbody tr.sel").forEach(x => x.classList.remove("sel")); tr.classList.add("sel"); };
    frag.appendChild(tr);
  });
  tb.innerHTML = ""; tb.appendChild(frag);
}

function grid() {
  const el = document.getElementById("grid");
  const seen = new Map();
  LIST.forEach(r => { if (!seen.has(r.m.id)) seen.set(r.m.id, r); });
  const frag = document.createDocumentFragment();
  seen.forEach(r => {
    const m = r.m;
    const d = document.createElement("div"); d.className = "card" + (m.id === S.sel ? " sel" : "");
    const floors = [...new Set((BYMON[m.id] || []).map(x => x.f.id))];
    d.innerHTML = (m.sprite ? '<img src="' + m.sprite + '" alt="">' : '<div style="height:96px"></div>') +
      '<div class="nm">' + esc(NM(m.name)) + "</div>" + '<div class="gm"><span class="role ' + m.role + '">' + esc(T("role")[m.role]) + "</span></div>" +
      '<div class="gm">' + esc(floors.slice(0, 4).join(" ") + (floors.length > 4 ? " +" + (floors.length - 4) : "")) +
      (S.sort !== "floor" && S.sort !== "name" && typeof r[S.sort] === "number" ? " · " + T({hp:"HP",atk:"ATK",def:"DEF",exp:"EXP",gold:"Gold",int:"INT"}[S.sort]) + " " + r[S.sort] : "") + "</div>";
    d.title = NM(m.name) + " (" + m.id + ")";
    d.onclick = () => { S.sel = m.id; detail(m.id); el.querySelectorAll(".card.sel").forEach(x => x.classList.remove("sel")); d.classList.add("sel"); };
    frag.appendChild(d);
  });
  el.innerHTML = ""; el.appendChild(frag);
}

function moveRow(x) {
  const wind = x.chargeMs ? (x.chargeMs / 1000).toFixed(1) + T("sec") : (x.time ? "×" + x.time : "");
  const extra = [x.hits ? x.hits + " " + T("hits") : "", x.breakHits ? "break " + x.breakHits : "", x.reduce ? "−" + Math.round(x.reduce * 100) + "%" : ""].filter(Boolean).join(", ");
  return "<tr><td>" + (x.special ? '<span class="sp">' : "") + esc(NM(x.guardPlay ? x.guardName : x.name)) + (x.special ? "</span>" : "") + (NM(x.name) !== x.id ? ' <span class="dim">' + esc(x.id) + "</span>" : "") + "</td><td>" +
    esc(W(KIND, x.kind)) + (extra ? ' <span class="dim">' + esc(extra) + "</span>" : "") + "</td><td>" + (x.damage != null ? x.damage + T("times") : "—") + "</td><td>" + esc(wind) +
    "</td><td>" + bar(x.share) + "</td></tr>";
}
const bar = p => '<span class="bar" style="width:' + Math.max(2, Math.round(p * 0.6)) + 'px"></span>' + p + "%";
function detail(id) {
  const m = D.monsters[id];
  document.getElementById("body").classList.remove("nodetail");
  const rows = BYMON[id] || [];
  let h = '<button style="float:right" id="close">×</button><div class="top">' + (m.sprite ? '<img src="' + m.sprite + '" alt="">' : "") +
    "<div><h2>" + esc(NM(m.name)) + "</h2><div class=sub>" + esc(LANG === "zh" ? m.name.en : m.name.zh) + " · " + esc(m.id) + (m.look ? " · " + T("look") + " " + esc(m.look) : "") + "</div>" +
    '<div class="tags"><span class="role ' + m.role + '">' + esc(T("role")[m.role]) + "</span>" +
    m.flags.map(f => '<span class="tag">' + esc(f.startsWith("behavior:") ? f.slice(9) : (T("flags")[f] || f)) + "</span>").join("") + "</div></div></div>";
  if (m.missing) h += '<div class="empty">' + T("missing") + "</div>";
  // stats
  const st = [["HP", m.hp], ["ATK", m.atk], ["DEF", m.def], ["Speed", m.interval ? (m.interval / 1000).toFixed(1) + T("sec") + (m.intervalDefault ? "*" : "") : ""],
              ["EXP", m.exp], ["Gold", m.gold], ["wExp", m.weaponExp], ["brk", m.break ?? "—"]];
  h += "<section><h4>" + T("stats") + '</h4><div class="stats">' + st.map(([k, v]) => "<div><b>" + esc(T(k)) + "</b>" + esc(v ?? "") + "</div>").join("") + "</div>";
  if (m.mp) h += "<dl><dt>" + T("mp") + "</dt><dd>" + T("mpMax") + " " + m.mp.max + " · " + T("mpStart") + " " + m.mp.start + " · " + T("mpRegen") + " " + m.mp.regen +
    " · " + T("mpCost") + " " + m.mp.specialCost + (m.mp.default ? " " + T("byDefault") : "") + "</dd></dl>";
  h += "</section>";
  // special attacks
  const sp = specials(m);
  h += '<section class="special"><h4>★ ' + T("spH") + "</h4>";
  if (sp.length) {
    h += '<div class="hint">' + T("spHint") + "</div><dl>";
    sp.forEach(x => {
      h += "<dt>" + esc(NM(x.guardPlay ? x.guardName : x.name)) + "</dt><dd>" + (x.shape ? T("cells") + " " + esc(W(SHAPE, x.shape)) + " · " : "") +
        (x.guardPlay ? T("guardPlay") + " " + esc(NM(x.guardName)) + " · " : "") + (x.damage != null ? x.damage + T("times") + " · " : "") +
        (x.chargeMs ? T("windUp") + " " + (x.chargeMs / 1000).toFixed(1) + T("sec") + " · " : "") + "MP " + (x.mp ?? (m.mp ? m.mp.specialCost : "")) +
        " · " + T("shownShare") + " " + x.share + "%</dd>";
    });
    h += "</dl>";
  } else h += '<div class="hint">' + T("noSp") + "</div>";
  h += "</section>";
  // magic (docs/gameplay/33)
  const g = m.magic || {res: {}, spells: [], int: 0, cut: 0};
  h += "<section><h4>✦ " + T("magH") + '</h4><div class="hint">' + T("magHint") + '</div><div class="restab">' +
    Object.entries(g.res).map(([e, v]) => { const k = resKind(v);
      return "<div><b>" + esc(EL(e)) + "</b>" + (k ? '<span class="el ' + k + '">' : "") + (v === 0 ? T("immuneW") : "×" + v) + (k ? "</span>" : "") + "</div>"; }).join("") + "</div>";
  h += "<dl><dt>" + T("INT") + "</dt><dd>" + g.int + (g.cut ? " → −" + g.cut + "% " + T("intCut") : "") + "</dd></dl>";
  h += '<h4 style="border-radius:0">' + T("spellsH") + "</h4>";
  if (g.spells.length) h += '<div class="hint">' + T("spellHint") + "</div><table><tr><th>" + T("move") + "</th><th>" + T("element") + "</th><th>" + T("power") +
    "</th><th>" + T("share") + "</th></tr>" + g.spells.map(x => '<tr><td><span class="sp">' + esc(NM(x.name)) + '</span> <span class="dim">' + esc(x.id) + "</span></td><td>" +
      '<span class="el cast">' + esc(EL(x.el)) + "</span> " + T("lvl") + " " + (x.lv ?? "") + "</td><td>" + (x.power ? x.power.join("–") : "") + (x.all ? ' <span class="dim">' + T("allTargets") + "</span>" : "") +
      (x.poison ? '<br><span class="dim">' + T("poisonT") + " " + x.poison.pct + "% " + T("perTick") + " ×" + x.poison.ticks + " " + T("ticks") + "</span>" : "") +
      "</td><td>" + bar(x.share) + "</td></tr>").join("") + "</table>";
  else h += '<div class="hint">' + T("noSpells") + "</div>";
  h += "</section>";
  // attack beat
  h += "<section><h4>" + T("attH") + '</h4><div class="hint">' + T("attHint") + "</div>";
  if (m.attacks.length) h += "<table><tr><th>" + T("pose") + "</th><th>" + T("answer") + "</th><th>" + T("clip") + "</th><th>" + T("share") + "</th></tr>" +
    m.attacks.map(a => "<tr><td>" + esc(W(POSE, a.pose)) + "</td><td>" + esc(answerText(a)) + "</td><td>" + (a.clip ? '<span class="sp">' + esc(clipName(a.clip)) + "</span>" : '<span class="dim">' + (LANG === "zh" ? "共用" : "shared") + "</span>") +
      "</td><td>" + bar(a.share) + "</td></tr>").join("") + "</table>";
  else h += '<div class="hint">' + T("noBeat") + "</div>";
  h += "</section>";
  // moves
  h += "<section><h4>" + T("movH") + '</h4><div class="hint">' + T("movHint") + "</div><table><tr><th>" + T("move") + "</th><th>" + T("kind") + "</th><th>" + T("dmg") +
    "</th><th>" + T("windUp") + "</th><th>" + T("share") + "</th></tr>" + m.moves.map(moveRow).join("") + "</table></section>";
  if (m.events.length) h += "<section><h4>" + T("evH") + "</h4><dl>" + m.events.map(e => "<dt></dt><dd>" + esc(NM(e)) + "</dd>").join("") + "</dl></section>";
  if (m.drops.length) h += "<section><h4>" + T("dropH") + "</h4><dl>" + m.drops.map(d => "<dt>" + Math.round(d.chance * 100) + "%</dt><dd>" + esc(NM(d.name)) + ' <span class="dim">' + esc(d.item) + "</span></dd>").join("") + "</dl></section>";
  h += "<section><h4>" + T("floorsH") + '</h4><div class="tags" style="margin:6px 10px">' + rows.map(r => '<span class="tag" data-fl="' + esc(r.f.id) + '">' + esc(floorName(r.f.id)) +
    (r.n == null ? " (" + T("random") + ")" : " ×" + r.n) + "</span>").join("") + "</div></section>";
  if (m.note) h += "<section><h4>" + T("noteH") + '</h4><div class="hint">' + esc(m.note) + "</div></section>";
  const d = document.getElementById("detail");
  d.innerHTML = h; d.scrollTop = 0;
  document.getElementById("close").onclick = () => { document.getElementById("body").classList.add("nodetail"); S.sel = ""; render(); };
  d.querySelectorAll("[data-fl]").forEach(t => t.onclick = () => { S.fl = t.dataset.fl; sync(); });
}

function sync() {
  document.getElementById("fChapter").value = S.ch; document.getElementById("fFloor").value = S.fl;
  document.getElementById("fRole").value = S.role; document.getElementById("fAnswer").value = S.ans; document.getElementById("fSpecial").value = S.sp; document.getElementById("fMagic").value = S.mag;
  side(); render();
}
document.getElementById("q").oninput = e => { S.q = e.target.value.trim().toLowerCase(); render(); };
[["fChapter", "ch"], ["fFloor", "fl"], ["fRole", "role"], ["fAnswer", "ans"], ["fSpecial", "sp"], ["fMagic", "mag"]].forEach(([id, k]) => document.getElementById(id).onchange = e => { S[k] = e.target.value; sync(); });
document.querySelectorAll(".rng input").forEach(i => i.oninput = render);
document.getElementById("fOnce").onchange = e => { S.once = e.target.checked; render(); };
document.getElementById("sortBy").onchange = e => { const [k, d] = e.target.value.split(","); S.sort = k; S.dir = Number(d); render(); };
document.getElementById("reset").onclick = () => {
  Object.assign(S, { q: "", ch: "", fl: "", role: "", ans: "", shape: "", mag: "", sp: "", once: false });
  document.getElementById("q").value = ""; document.getElementById("fOnce").checked = false;
  document.querySelectorAll(".rng input").forEach(i => i.value = ""); sync();
};
document.getElementById("csv").onclick = () => {
  const q = v => '"' + String(v ?? "").replace(/"/g, '""') + '"';
  const head = ["floor", "chapter", "id", "name", "role", "count", "hp", "atk", "def", "exp", "gold", "interval_ms", "attacks", "special", "int", "resist", "spells"];
  const lines = LIST.map(r => [r.f.id, r.ch, r.m.id, NM(r.m.name), r.m.role, r.n ?? "random", r.m.hp, r.m.atk, r.m.def, r.m.exp, r.m.gold, r.m.interval,
    r.m.attacks.map(a => a.pose + ">" + a.answer + " " + a.share + "%").join("; "), specials(r.m).map(x => x.id).join("; "), (r.m.magic || {}).int || 0,
    Object.entries((r.m.magic || {}).res || {}).filter(([e, v]) => v !== 1).map(([e, v]) => e + " x" + v).join("; "),
    ((r.m.magic || {}).spells || []).map(x => x.id + " " + x.share + "%").join("; ")].map(q).join(","));
  const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob(["﻿" + head.join(",") + "\n" + lines.join("\n")], {type: "text/csv"}));
  a.download = "stage_monsters.csv"; a.click();
};
document.getElementById("lang").onclick = () => {
  LANG = LANG === "zh" ? "en" : "zh"; localStorage.setItem("tomsSheetLang", LANG);
  applyLang(); fillSelects(); sync(); if (S.sel) detail(S.sel);
};
applyLang(); fillSelects(); sync();
</script>
</body>
</html>
"""


def main():
    l_jChapters, l_vFloors, l_vRows = f_Floors()
    l_jMonsters = {}
    for l_jR in l_vRows:
        if l_jR['m'] not in l_jMonsters:
            l_jMonsters[l_jR['m']] = f_Monster(l_jR['m'])
    l_jElements = {l_jEl['id']: f_Text(l_jEl.get('name'), l_jEl['id']) for l_jEl in MAGIC.get('elements', [])}
    l_jData = {'chapters': l_jChapters, 'floors': l_vFloors, 'rows': l_vRows, 'monsters': l_jMonsters, 'elements': l_jElements,
               'weakAt': MAGIC.get('weakAt', 1.2), 'resistAt': MAGIC.get('resistAt', 0.6)}
    l_strData = json.dumps(l_jData, ensure_ascii=False, separators=(',', ':')).replace('</', '<\\/')
    l_strMade = datetime.date.today().isoformat()
    os.makedirs(OUT, exist_ok=True)
    for l_strName, l_strView in (('stage_monsters.html', 'table'), ('stage_monster_sprites.html', 'sprites')):
        l_strPage = PAGE.replace('__VIEW__', l_strView).replace('__NAVT__', 'on' if l_strView == 'table' else '')
        l_strPage = l_strPage.replace('__NAVS__', 'on' if l_strView == 'sprites' else '').replace('__MADE__', l_strMade)
        l_strOut = os.path.join(OUT, l_strName)
        with open(l_strOut, 'w', encoding='utf-8', newline='\n') as l_oF:
            l_oF.write(l_strPage.replace('__DATA__', l_strData))
        print('wrote %s (%d floors, %d monsters, %d rows, %.0f KB)' % (os.path.relpath(l_strOut, ROOT), len(l_vFloors),
              len(l_jMonsters), len(l_vRows), os.path.getsize(l_strOut) / 1024))
    l_vMissing = sorted(k for k, v in l_jMonsters.items() if v.get('missing'))
    if l_vMissing:
        print('monsters on a floor but not in enemies.json:', ', '.join(l_vMissing))


if __name__ == '__main__':
    main()
