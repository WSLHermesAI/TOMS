"""gdd_pages_content.py -- the GDD pages built mostly from the data's lists: weapons, magic, monsters, items (with the
store and the smith) and events."""
import json
import os

from gdd_html import T, TE, h2, h3, p, ul, ol, table, formula, note, figure, img, see_also, doc_link, src_link, esc
from gdd_data import ROOT

# How each play type is played (the data's "play" names; docs/gameplay/17 §4.1)
PLAY = {
    'pointTrack': ('Point track: a marker sweeps a track; tap as it passes each point. More points with level.',
                   '點軌：標記掃過軌道，經過每個點時點擊。等級越高點越多。'),
    'swipeWay': ('Swipe: swipe each shown way (8 ways; later V shapes), in time.', '滑動：在時間內依指示的方向滑（8 方向；之後有 V 形）。'),
    'swipeChain': ('Memory chain: the commands show at once; after the first, draw the rest from memory. Each right one hits at once; a wrong one ends the chain.',
                   '記憶連鎖：指令同時顯示；畫完第一個後其餘隱藏，憑記憶畫出。每個正確的立刻命中；錯一個連鎖就結束。'),
    'sequenceClick': ('Circles: count the circles, they hide, tap them in order.', '圓圈：記住圓圈，它們隱藏後依序點擊。'),
    'pullRelease': ('Pull and release: drag back, aim at the target, let go; a longer pull is stronger but shakes more.',
                    '拉弓放箭：往後拉、瞄準、放開；拉越久越強但越晃。'),
}


def f_PlayOf(wp):
    return wp.get('play') or 'pointTrack'


# ------------------------------------------------------------------------------------------------------------- weapons
def f_Weapons(d, w):
    toc = [('kinds', 'How each is played', '各武器的玩法'), ('list', 'Every weapon', '所有武器'), ('levels', 'Weapon levels', '武器等級'),
           ('ult', 'Ultimates', '絕招'), ('get', 'Getting weapons', '取得武器'), ('upgrade', 'Upgrades', '強化')]
    weapons = [k for k, v in d.items.items() if v.get('type') == 'weapon']
    trial = {t['id']: t for t in d.trial.get('weapons', [])}
    build = {i['item']: i['build'] for i in d.store.get('items', []) if 'build' in i}
    sold = {i['item'] for i in d.store.get('items', [])}
    b = h2('kinds', 'How each is played', '各武器的玩法')
    b += p('Every weapon is played with its own gesture (its "play"); its numbers are in weapon_play.json.',
           '每種武器都有自己的手勢（"play"）；數值在 weapon_play.json。')
    b += table([('Play', '操作'), ('How', '玩法'), ('Weapons', '武器')],
               [['<code>%s</code>' % k, T(*v), ', '.join(w.f_ItemLink(x) for x in weapons if f_PlayOf(d.weapon_play.get(x, {})) == k)]
                for k, v in PLAY.items()])
    b += h2('list', 'Every weapon', '所有武器')
    for k in weapons:
        it = d.items[k]
        wp = d.weapon_play.get(k, {})
        en, zh = d.f_Name('item', k)
        den, dzh = d.f_Tr(it.get('desc', 'item.%s.desc' % k))
        b += '<div class="card" id="%s" style="width:auto;margin:10px 0">' % esc(k)
        b += '<h4>%s %s <small><code>%s</code></small></h4>' % (w.f_Icon(it.get('sprite')), TE(en, zh), esc(k))
        b += '<p>%s</p>' % TE(den, dzh)
        if k in trial and trial[k].get('howTo'):
            hen, hzh = d.f_Tr(trial[k]['howTo'])
            b += '<p><b>%s</b> %s</p>' % (T('How to play:', '玩法：'), TE(hen, hzh))
        bar = it.get('bar', {})
        rows = [[T('Play', '操作'), T(*PLAY.get(f_PlayOf(wp), (f_PlayOf(wp), f_PlayOf(wp))))],
                [T('ATK bonus', '攻擊加成'), esc(it.get('stats', {}).get('atk', 0))],
                [T('Power bar maxMult', '力量條 maxMult'), esc(bar.get('maxMult', 2.0))],
                [T('Charge time / damage', '蓄力時間 / 傷害'), '%s ms / +%d%%' % (wp.get('chargeMs', d.weapon_play['default'].get('chargeMs')),
                                                                       100 * wp.get('chargeDamage', d.weapon_play['default'].get('chargeDamage', 1)))],
                [T('Price', '價格'), esc(it.get('price', '-'))]]
        if wp.get('ultimate'):
            sm = d.special.get(wp['ultimate'], {})
            uen, uzh = d.f_Tr(sm.get('name', wp['ultimate']))
            rows.append([T('Ultimate', '絕招'), TE(uen, uzh)])
        for mk, sm in d.special.items():   # its other ultimates
            if isinstance(sm, dict) and sm.get('weapon') == k and sm.get('use') == 'ultimate' and mk != wp.get('ultimate'):
                uen, uzh = d.f_Tr(sm.get('name', mk))
                lv = sm.get('weaponLevel', 1)
                rows.append([T('Another ultimate', '另一個絕招'), TE(uen, uzh) + (' ' + T('(from weapon level %s)' % lv, '（武器等級 %s 起）' % lv) if lv > 1 else '')])
        rows.append([T('In a fight', '戰鬥中'), T('shoots from his place', '在原地射擊') if wp.get('approach') == 'shoot' else T('jumps to the monster', '跳到怪物面前')])
        how = []
        offered = [t for t in trial.values() if t.get('offered', True)]
        if k in trial and trial[k].get('offered', True):
            how.append(T('the weapon trial (pick one of %d)' % len(offered), '武器試煉（%d 選 1）' % len(offered)))
        if k in build:
            men, mzh = d.f_Name('item', build[k]['material'])
            mon_en, mon_zh = d.f_Name('monster', build[k]['monster'])
            how.append(T('the store, built from %s (beat the %s on %s)' % (esc(men), esc(mon_en), build[k]['floor']),
                         '商店，用「%s」打造（打倒 %s 的「%s」）' % (esc(mzh), build[k]['floor'], esc(mon_zh))))
        elif k in sold:
            how.append(T('the store', '商店'))
        rows.append([T('Where', '取得'), ' · '.join(how) or '-'])
        b += table([('', ''), ('', '')], rows)
        b += '</div>\n'
    b += h2('levels', 'Weapon levels', '武器等級')
    df = d.weapon_play['default']
    le = df.get('levelExp', {})
    b += p('A weapon\'s level comes from weapon EXP (monsters\' "weaponExp"): %s to reach Lv 2, then each level ×%s the last. '
           'Each level sets its play\'s points and its attribute bonuses:' % (le.get('first'), le.get('scale')),
           '武器等級來自武器經驗（怪物的 "weaponExp"）：升到 Lv 2 要 %s，之後每級是上一級的 ×%s。每個等級決定操作的點數和屬性加成：'
           % (le.get('first'), le.get('scale')))
    b += table([('Lv', 'Lv'), ('Points', '點數'), ('Bonus', '加成')],
               [[str(l['lv']), str(l.get('points', '')), esc(', '.join('%s +%s' % kv for kv in l.get('stats', {}).items()))] for l in df.get('levels', [])])
    b += p('A miss sends the combo back (missBack: to the start at Lv 1, fewer points back at higher levels).',
           '失誤會讓連擊退回（missBack：Lv 1 退回起點，等級越高退得越少）。')
    b += h2('ult', 'Ultimates', '絕招')
    rows = []
    for k, sm in d.special.items():
        if not isinstance(sm, dict) or k.startswith('_'):
            continue
        en, zh = d.f_Tr(sm.get('name', k))
        cen, czh = (sm.get('_comment', ''), sm.get('_comment', ''))
        rows.append([TE(en, zh), esc(sm.get('weapon') or '-'), str(sm.get('weaponLevel', 1)) if sm.get('use') == 'ultimate' else '-', esc(sm.get('use', '')), esc(cen)[:260]])
    b += table([('Move', '招式'), ('Weapon', '武器'), ('From weapon Lv', '武器等級'), ('Use', '用途'), ('What it does (data note)', '說明（資料註解）')], rows)
    b += h2('get', 'Getting weapons', '取得武器')
    b += ul([('The bow is the starting weapon. The weapon trial lets the player try and keep one more.', '弓是起始武器。武器試煉讓玩家試用並留下另一把。'),
             ('The store sells the Wand and the Twin Daggers, and builds six more once their material is in the bag (doc 37).',
              '商店賣魔杖和雙短劍，另外六把要背包裡有材料才能打造（文件 37）。'),
             ('Buying a locked weapon tells which monster on which floor gives its material.', '購買鎖住的武器會說明哪一層的哪隻怪物給材料。')])
    b += h2('upgrade', 'Upgrades', '強化')
    up = d.upgrade
    rows = []
    for fam, f in up.get('families', {}).items():
        ce, cz = d.f_Name('item', f['common'])
        re_, rz = d.f_Name('item', f['rare'])
        rows.append([esc(fam), ', '.join(w.f_ItemLink(x) for x in f['weapons'] if x in d.items), TE(ce, cz), TE(re_, rz)])
    b += table([('Family', '系列'), ('Weapons', '武器'), ('Common material', '一般材料'), ('Rare material', '稀有材料')], rows)
    b += table([('To level', '升到等級'), ('Needs', '需要')],
               [[lv, esc(', '.join('%s ×%s' % kv for kv in n.items()))] for lv, n in up.get('needs', {}).items()])
    b += p('The smith upgrades a weapon for %s gold a level plus the materials above.' % up.get('goldPerLevel'),
           '鐵匠強化武器每級 %s 金幣加上面的材料。' % up.get('goldPerLevel'))
    return b, toc


# --------------------------------------------------------------------------------------------------------------- magic
def f_Magic(d, w):
    mg = d.magic
    toc = [('how', 'How a spell is cast', '施法方式'), ('el', 'Elements', '元素'), ('spells', 'Every spell', '所有魔法'),
           ('mp', 'MP', 'MP'), ('poison', 'Poison', '中毒')]
    b = h2('how', 'How a spell is cast', '施法方式')
    b += ol([('Open the spellbook and pick a spell the hero has learned (by level).', '打開魔法書，選一個主角已學會的魔法（依等級）。'),
             ('Draw the element\'s sign; drawing only part of it gives that share of the damage.', '畫出元素的符號；只畫一部分就給那一部分的傷害。'),
             ('The bolts fly (thunder and light from the sky, dark and poison from the caster); levels 3 and 5 hit every monster.',
              '魔法彈飛出（雷和光從天而降，暗和毒從施法者射出）；第 3 和第 5 級打全體。')])
    b += h2('el', 'Elements', '元素')
    rows = []
    for e in mg.get('elements', []):
        en, zh = d.f_Tr(e.get('name', e['id']))
        pen, pzh = d.f_Tr(e.get('prompt', ''))
        rows.append([TE(en, zh), esc(e.get('sign')), esc(e.get('factor', '')), TE(pen, pzh)])
    b += table([('Element', '元素'), ('Sign', '符號'), ('Factor', '係數'), ('Prompt', '提示')], rows)
    b += h2('spells', 'Every spell', '所有魔法')
    rows = []
    for k, s in sorted(mg.get('spells', {}).items(), key=lambda kv: (kv[1].get('element'), kv[1].get('level'))):
        en, zh = d.f_Tr(s.get('name', k))
        rows.append([TE(en, zh), esc(s.get('element')), str(s.get('level')), str(s.get('learnLv')), str(s.get('mp')),
                     '%s–%s' % tuple(s.get('power', ['', ''])), '%s–%s' % tuple(s.get('foePower', ['', ''])),
                     T('all', '全體') if s.get('all') else T('one', '單體')])
    b += table([('Spell', '魔法'), ('Element', '元素'), ('Level', '等級'), ('Learned at Lv', '學會等級'), ('MP', 'MP'),
                ('Hero power', '主角威力'), ('Monster power', '怪物威力'), ('Target', '目標')], rows)
    b += p('Damage: see <a href="damage.html#spell">Damage › Spells</a>.', '傷害：見<a href="damage.html#spell">傷害 › 魔法</a>。')
    b += h2('mp', 'MP', 'MP')
    h = mg.get('hero', {})
    wr = h.get('walkRegen', {})
    b += ul([('Max MP %s + %s a level, + INT above base.' % (h.get('startMaxMp'), h.get('perLevel')), '最大 MP %s + 每級 %s，加上超過基礎的智力。' % (h.get('startMaxMp'), h.get('perLevel'))),
             ('Walking with %s gives %s MP every %s steps.' % (' / '.join(wr.get('weapons', [])), wr.get('mp'), wr.get('steps')),
              '拿著 %s 走路，每 %s 步回 %s MP。' % ('、'.join(wr.get('weapons', [])), wr.get('steps'), wr.get('mp'))),
             ('A level-up refills MP; MP potions and mana springs too.', '升級會補滿 MP；MP 藥水和魔力泉也可以。')])
    b += h2('poison', 'Poison', '中毒')
    po = mg.get('poison', {})
    b += p('A poison spell leaves a sickness that ticks every %s ms, a share of max HP each tick (bosses ×%s, the hero ×%s).'
           % (po.get('tickMs'), po.get('bossMul'), po.get('heroMul')),
           '毒魔法留下中毒，每 %s 毫秒扣一次最大 HP 的一部分（頭目 ×%s，主角 ×%s）。' % (po.get('tickMs'), po.get('bossMul'), po.get('heroMul')))
    return b, toc


# ------------------------------------------------------------------------------------------------------------ monsters
def f_Strength(e):
    return (max(1, e.get('hp', 1)) ** 0.5) * (max(1, e.get('atk', 1)) ** 0.3) * (max(1, e.get('def', 1)) ** 0.1) * (max(1, e.get('agi', 1)) ** 0.1)


def f_Monsters(d, w):
    toc = [('about', 'About monsters', '關於怪物'), ('bosses', 'Bosses', '頭目'), ('gallery', 'Battle art', '戰鬥美術'), ('list', 'By strength', '依強度'),
           ('moves', 'Moves', '招式'), ('behaviors', 'Behaviours', '行為')]
    floors = d.f_MonsterFloors()
    b = h2('about', 'About monsters', '關於怪物')
    b += ul([('Numbers follow Dragon Quest III by strength (HP first: HP^0.5 × ATK^0.3 × DEF^0.1 × AGI^0.1). Our own names and art.',
              '數值依 DQ3 的強度排序（HP 最重要：HP^0.5 × 攻^0.3 × 防^0.1 × 敏^0.1）。名字和美術是我們自己的。'),
             ('Each monster has its attacks (an answer: tap, guard, dodge...), its special moves, its magic and resistances, its drops and a card.',
              '每隻怪物有自己的攻擊（回應：點擊、防禦、閃避…）、必殺技、魔法和抗性、掉落物和卡片。'),
             ('Bosses (intro) start a boss sequence; "mini" bosses only change the music. "draft" monsters have no painted art of their own yet.',
              '頭目（intro）會開始頭目連戰；"mini" 頭目只換音樂。"draft" 怪物還沒有自己的繪製美術。'),
             ('A monster can borrow another\'s art and have its own tint and size.', '怪物可以借用別的怪物的圖，並有自己的顏色和大小。')])
    b += h2('bosses', 'Bosses', '頭目')
    b += p('The bosses with an introduction. A second phase begins at the HP shown and brings a new attack.', '有登場介紹的頭目。第二階段在表中的 HP 開始，並帶來新的攻擊。')
    ways = {'drop': ('drops from above', '從上方落下'), 'rise': ('rises from the ground', '從地面升起'), 'walk': ('walks in', '走進來'), 'float': ('floats down', '飄下來')}
    rows = []
    for k, e in sorted(((k, e) for k, e in d.enemies.items() if e.get('intro')), key=lambda kv: f_Strength(kv[1])):
        phase = ''
        for ev in e.get('events', []):
            for do in ev.get('do', []):
                if 'phase' not in do:
                    continue
                en, zh = d.f_Tr(do['phase'].get('title', ''))
                learn = [d.f_Tr(d.moves.get(m['id'], {}).get('text', m['id'])) for m in do['phase'].get('learn', [])]
                phase = '%s%% HP: ' % esc(ev.get('value')) + TE(en, zh) + '<br><small>' + TE('; '.join(x[0] for x in learn), '；'.join(x[1] for x in learn)) + '</small>'
        en, zh = d.f_Tr(e['title']) if e.get('title') else ('', '')
        rows.append([w.f_MonLink(k), TE(en, zh), T(*ways[e['entrance']]) if e.get('entrance') in ways else '-', phase,
                     esc(', '.join(floors.get(k, [])[:6]) + (' …' if len(floors.get(k, [])) > 6 else ''))])
    b += table([('Boss', '頭目'), ('Title', '稱號'), ('Entrance', '登場'), ('Second phase and its attack', '第二階段與新攻擊'), ('Floors', '樓層')], rows)
    b += h2('gallery', 'Battle art', '戰鬥美術')
    n3 = sum(1 for k in d.enemies if k in d.actors3d['monsters'])
    b += p('In a fight on Windows %d of the %d monsters are 3D models:' % (n3, len(d.enemies)), '在 Windows 的戰鬥中，%d / %d 隻怪物是 3D 模型：' % (n3, len(d.enemies)))
    b += figure('../engine/models_3d/bosses.jpg', 'The boss models', '頭目模型') + figure('../engine/models_3d/low_poly_all.jpg', 'The common monsters\' models', '一般怪物的模型')
    b += p('Their painted 2D art, used when 3D fighters are switched off:', '牠們的 2D 繪製美術，關閉 3D 角色時使用：')
    seen = set()
    figs = ''
    for k, e in d.enemies.items():
        a = w.f_MonsterArt(k)
        if a and a not in seen:
            seen.add(a)
            en, zh = d.f_Name('monster', k)
            figs += '<figure>%s<figcaption><a href="#m_%s">%s</a></figcaption></figure>' % (img(a, en, 'art'), esc(k), TE(en, zh))
    b += '<div>' + figs + '</div>\n'
    b += h2('list', 'By strength', '依強度')
    rows = []
    for k, e in sorted(d.enemies.items(), key=lambda kv: f_Strength(kv[1])):
        en, zh = d.f_Name('monster', k)
        pic = w.f_MonsterArt(k)
        pic = img(pic, en, 'thumb') if pic else w.f_Icon(e.get('sprite'))
        tags = []
        if e.get('intro'):
            tags.append(T('boss', '頭目'))
        elif e.get('bossTier'):
            tags.append(esc(e['bossTier']))
        if e.get('draft'):
            tags.append('draft')
        if e.get('metal'):
            tags.append(T('metal', '金屬'))
        if e.get('behavior'):
            tags.append(esc(e['behavior']))
        if e.get('tint'):
            tags.append(T('tinted', '上色'))
        if e.get('material'):
            tags.append(esc(e['material']))
        res = e.get('magic', {}).get('resist', {}) if isinstance(e.get('magic'), dict) else {}
        drops = ', '.join(w.f_ItemLink(x['item']) + ' %d%%' % (100 * x.get('chance', 0)) for x in e.get('drops', []) if isinstance(x, dict) and 'item' in x)
        rows.append(['<span id="m_%s"></span>%s' % (esc(k), pic), TE(en, zh) + '<br><small><code>%s</code></small>' % esc(k),
                     str(e.get('hp')), str(e.get('atk')), str(e.get('def')), str(e.get('exp')), str(e.get('gold')),
                     esc(', '.join(floors.get(k, [])[:6]) + (' …' if len(floors.get(k, [])) > 6 else '')),
                     esc(', '.join('%s ×%s' % kv for kv in res.items())), drops, ' '.join('<span class="tag">%s</span>' % t for t in tags)])
    b += table([('', ''), ('Monster', '怪物'), ('HP', 'HP'), ('ATK', '攻'), ('DEF', '防'), ('EXP', '經驗'), ('Gold', '金幣'),
                ('Floors', '樓層'), ('Resists', '抗性'), ('Drops', '掉落'), ('', '')], rows)
    b += h2('moves', 'Moves', '招式')
    rows = []
    for k, m in d.moves.items():
        if not isinstance(m, dict) or k.startswith('_'):
            continue
        ten, tzh = d.f_Tr(m['text']) if m.get('text') else ('', '')
        rows.append(['<code>%s</code>' % esc(k), esc(m.get('kind')), esc(m.get('damage', '')), esc(m.get('shape', '')), TE(ten, tzh)])
    b += table([('Move', '招式'), ('Kind', '種類'), ('Damage ×', '傷害 ×'), ('Shape', '範圍'), ('Shown as', '顯示')], rows)
    b += h2('behaviors', 'Behaviours', '行為')
    rows = []
    for k, bh in d.behaviors.get('behaviors', {}).items():
        rows.append(['<code>%s</code>' % esc(k), esc(bh.get('_what', ''))])
    b += table([('Behaviour', '行為'), ('What it does', '說明')], rows)
    b += see_also([('damage.html', 'Damage', '傷害'), ('tower.html', 'The tower', '高塔')])
    return b, toc


# --------------------------------------------------------------------------------------------------------------- items
def f_Items(d, w):
    toc = [('kinds', 'Kinds', '種類'), ('list', 'Every item', '所有道具'), ('store', 'The store', '商店'),
           ('forge', 'The smith and the forge', '鐵匠與鍛造'), ('skills', 'Skills (功法)', '功法')]
    kinds = {}
    for k, v in d.items.items():
        kinds.setdefault(v.get('type', '?'), []).append(k)
    b = h2('kinds', 'Kinds', '種類')
    b += table([('Kind', '種類'), ('Count', '數量')], [[esc(k), str(len(v))] for k, v in sorted(kinds.items())])
    b += p('"story" items are kept: keys, materials for building weapons, quest things; important ones are never sold.',
           '"story" 道具會保留：鑰匙、打造武器的材料、任務物品；重要的不能賣。')
    b += h2('list', 'Every item', '所有道具')
    order = ['weapon', 'armor', 'talent', 'consumable', 'spring', 'key', 'material', 'junk', 'story']
    for kind in sorted(kinds, key=lambda x: order.index(x) if x in order else 99):
        b += h3('k_' + kind, kind, kind)
        rows = []
        for k in sorted(kinds[kind]):
            it = d.items[k]
            en, zh = d.f_Name('item', k)
            den, dzh = d.f_Tr(it.get('desc', 'item.%s.desc' % k))
            rows.append(['<span id="i_%s"></span>%s' % (esc(k), w.f_Icon(it.get('sprite'))), TE(en, zh), TE(den, dzh),
                         esc(', '.join('%s %+d' % kv for kv in it.get('stats', {}).items() if isinstance(kv[1], (int, float)))),
                         esc(it.get('price', ''))])
        b += table([('', ''), ('Item', '道具'), ('About', '說明'), ('Stats', '數值'), ('Price', '價格')], rows)
    b += h2('store', 'The store', '商店')
    rows = []
    for e in d.store.get('items', []):
        k = e['item']
        it = d.items.get(k, {})
        extra = ''
        if 'build' in e:
            men, mzh = d.f_Name('item', e['build']['material'])
            extra = T('needs %s (%s)' % (esc(men), e['build']['floor']), '需要「%s」（%s）' % (esc(mzh), e['build']['floor']))
        rows.append([w.f_ItemLink(k), esc(it.get('price', '')), esc(e.get('growth', '')), extra])
    b += table([('Item', '道具'), ('Price', '價格'), ('Price growth', '漲價'), ('Note', '備註')], rows)
    b += h2('forge', 'The smith and the forge', '鐵匠與鍛造')
    rows = []
    for k, f in d.forge.items():
        en, zh = d.f_Tr(f.get('name', k))
        den, dzh = d.f_Tr(f.get('desc', ''))
        rows.append([TE(en, zh), w.f_ItemLink(f.get('resultEquipmentId', '')), TE(den, dzh)])
    b += table([('Blueprint', '圖譜'), ('Makes', '產出'), ('About', '說明')], rows)
    b += h2('skills', 'Skills (功法)', '功法')
    rows = []
    for k, s in d.skills.items():
        en, zh = d.f_Tr(s.get('name', k))
        den, dzh = d.f_Tr(s.get('desc', ''))
        rows.append([TE(en, zh), esc(s.get('lineage', '')), str(s.get('tier', '')), str(s.get('cost', '')), TE(den, dzh)])
    b += table([('Skill', '功法'), ('Line', '系列'), ('Tier', '階'), ('Cost', '花費'), ('About', '說明')], rows)
    return b, toc


# -------------------------------------------------------------------------------------------------------------- events
def f_Events(d, w):
    toc = [('how', 'How an event works', '事件如何運作'), ('triggers', 'Triggers', '觸發'), ('actions', 'Actions', '動作'),
           ('list', 'Every event', '所有事件')]
    b = h2('how', 'How an event works', '事件如何運作')
    b += p('An event is a file, its words in it (<code>assets/data/events/&lt;folder&gt;/&lt;id&gt;.json</code>, all loaded). A floor links it '
           'from an event tile, or from an object\'s "events" list (a monster, a chest). When its trigger happens and its '
           'conditions hold, its actions run in order: a dialog, a flag, an item, a chest revealed, a weapon unlocked...',
           '一個事件就是一個檔案，文字也在裡面（<code>assets/data/events/&lt;資料夾&gt;/&lt;id&gt;.json</code>，全部載入）。樓層從事件格或物件的 "events" 清單'
           '（怪物、寶箱）連結它。觸發發生且條件成立時，它的動作依序執行：對話框、旗標、道具、出現寶箱、解鎖武器…')
    b += formula('Example (a material monster, doc 37):\n'
                 '  F09.stage.json  objects "20,17": {"events": ["SwordBuildMonsterDiedEvent"]}   <- the monster on its tile\n'
                 '  events/weapons/SwordBuildMonsterDiedEvent.json: {"eventId": "SwordBuildMonsterDiedEvent",\n'
                 '      "trigger": {"on": "monsterDied"},                 <- once the battle is left\n'
                 '      "actions": [{"type": "unlockWeapon", "weapon": "sword"}]}  <- material, sound, dialog')
    b += h2('triggers', 'Triggers', '觸發')
    trig = {}
    acts = {}
    for e in d.events:
        t = e.get('trigger')
        t = t.get('on') if isinstance(t, dict) else (t or 'step')
        trig[t] = trig.get(t, 0) + 1
        for a in e.get('actions', []):
            if isinstance(a, dict):
                acts[a.get('type')] = acts.get(a.get('type'), 0) + 1
    b += table([('Trigger', '觸發'), ('Events', '事件數')], [['<code>%s</code>' % esc(k), str(v)] for k, v in sorted(trig.items())])
    b += p('"step": walking onto the event\'s tile (the default).', '"step"：走到事件格上（預設）。')
    b += h2('actions', 'Actions', '動作')
    b += table([('Action', '動作'), ('Used', '使用次數')], [['<code>%s</code>' % esc(k), str(v)] for k, v in sorted(acts.items(), key=lambda kv: -kv[1])])
    b += h2('list', 'Every event', '所有事件')
    where = d.f_EventFloors()
    pools = {}
    for e in d.events:
        pools.setdefault(e['_pool'], []).append(e)
    for folder in d.event_folders:
        pool, evs = folder['id'], pools.get(folder['id'], [])
        if not evs:
            continue
        b += h3('p_' + pool, esc(folder['name']['en']), esc(folder['name']['zh_TW']))
        rows = []
        for e in evs:
            en, zh = d.f_Tr(e.get('title', e['eventId']))
            ten, tzh = d.f_Tr(e['desc'] if e['desc'] in d.text else e['text'] if e['text'] in d.text else '')
            acts = ', '.join(a.get('type', '') for a in e.get('actions', []) if isinstance(a, dict))
            wh = ', '.join('%s (%s)' % (f, k) for f, k in where.get(e['eventId'], [])[:4])
            rows.append(['<code>%s</code>' % esc(e['eventId']), TE(en, zh), TE(ten[:160], tzh[:160]), esc(acts), esc(wh)])
        b += table([('Id', 'Id'), ('Title', '標題'), ('About', '說明'), ('Actions', '動作'), ('Linked from', '連結自')], rows)
    return b, toc
