"""gdd_pages_fight.py -- the GDD pages about the tower, the battle, the damage formulas and the hero's growth. The
formulas' numbers come from battle.json / stats.json; the worked examples are computed here the way the game's C++
does (gdd_pages_play: f_ExpectedBase, f_AttackDamage, f_DefenseDamage) and checked against it by
unit.damage_formula_test (docs/gdd/data/damage_examples.json)."""
import os

from gdd_html import T, TE, h2, h3, p, ul, ol, table, formula, note, figure, img, see_also, doc_link, src_link, esc
from gdd_pages_play import f_ExpectedBase, f_AttackDamage, f_DefenseDamage, f_LRound, f_Loop
from gdd_data import ROOT


# ---------------------------------------------------------------------------------------------------------------- tower
def f_Tower(d, w):
    toc = [('floors', 'Floors', '樓層'), ('walk', 'Walking', '移動'), ('doors', 'Keys and doors', '鑰匙和門'),
           ('fog', 'Fog', '迷霧'), ('looks', 'Floor looks', '樓層外觀'), ('bosses', 'Bosses and stairs', '頭目與樓梯'),
           ('chests', 'Locked chests', '上鎖的寶箱'), ('run', 'The tower run', '攀塔結算'), ('list', 'Every floor', '所有樓層')]
    b = h2('floors', 'Floors', '樓層')
    b += p('The tower is a stack of floors, each a grid maze (about 19×16 to 40×24 tiles) with walls, monsters, items, '
           'doors, NPCs, events and stairs. Floors F01–F35 carry the story\'s 7 chapters; the rest are challenge floors.',
           '高塔由一層層樓組成，每層是一個格子迷宮（約 19×16 到 40×24 格），有牆、怪物、道具、門、NPC、事件和樓梯。'
           'F01–F35 是故事的 7 章；其餘是挑戰樓層。')
    b += h2('walk', 'Walking', '移動')
    b += ul([('Every floor is real 3D: walls, ground and things standing on it, with a camera that follows the hero.',
              '每一層都是真正的 3D：牆、地面和站在上面的東西，鏡頭跟著主角。'),
             ('First person (F1 > View): step and turn with the arrows or the four screen arrows.',
              '第一人稱（F1 > 視角）：用方向鍵或畫面上的四個箭頭前進和轉向。'),
             ('Walking into a monster starts its fight; into an NPC, a talk; into an event tile, its event.',
              '走進怪物開始戰鬥；走進 NPC 開始對話；走進事件格觸發事件。'),
             ('The mini map shows the tiles walked; a bigger view on the menu.', '小地圖顯示走過的格子；選單裡有大地圖。')])
    b += h2('doors', 'Keys and doors', '鑰匙和門')
    rows = []
    for k in ('key_yellow', 'key_blue', 'key_red'):
        it = d.items.get(k, {})
        en, zh = d.f_Name('item', k)
        rows.append([w.f_Icon(it.get('sprite')) + ' ' + TE(en, zh), w.f_Icon('door_' + k[4:]), str(it.get('price', '-'))])
    b += table([('Key', '鑰匙'), ('Its door', '它的門'), ('Price', '價格')], rows)
    b += p('A key opens one door of its colour and is used up. Gates open by a story key or an event.',
           '鑰匙打開一扇同色的門並消耗掉。柵門要故事鑰匙或事件才能開。')
    b += h2('fog', 'Fog', '迷霧')
    fog = w.d3.get('fog', {}) if hasattr(w, 'd3') else {}
    b += p('Every floor is under fog: a circle of %g tiles round the hero is clear, gone into the fog by %g. Walls do not block '
           'the sight, so a fight can come as a surprise. Tiles seen stay remembered (greyed); their monsters and things are '
           'shown only while in sight.' % (fog.get('clearRadius', 4), fog.get('fadeRadius', 6)),
           '每一層都有迷霧：主角周圍 %g 格是清楚的，到 %g 格完全看不見。牆不擋視線，所以戰鬥可能突然發生。看過的格子會被記住'
           '（變灰）；上面的怪物和東西只有在視線內才顯示。' % (fog.get('clearRadius', 4), fog.get('fadeRadius', 6)))
    b += h2('looks', 'Floor looks', '樓層外觀')
    b += p('Each floor names a look (its "theme"): the wall, top and ground textures, painted per look.',
           '每一層指定一種外觀（"theme"）：牆、牆頂和地面的貼圖，每種外觀各自繪製。')
    looks_dir = os.path.join(ROOT, 'assets', 'media', 'stage3d', 'looks')
    figs = ''
    for look in sorted(os.listdir(looks_dir)) if os.path.isdir(looks_dir) else []:
        if os.path.isfile(os.path.join(looks_dir, look, 'wall_c.jpg')):
            figs += figure('../../assets/media/stage3d/looks/%s/wall_c.jpg' % look, look, look, 'tex')
    b += '<div>' + figs + '</div>'
    b += h2('bosses', 'Bosses and stairs', '頭目與樓梯')
    g = d.battle.get('gauntlet', {})
    b += p('Every 5th floor has a boss guarding the stairs. Touching it starts a <b>boss sequence</b>: rounds of %s monsters, then the '
           'boss, which opens with its special attack. The guards\' gold and EXP are paid once, when the boss falls; a lost '
           'sequence pays nothing.' % ', '.join(str(x) for x in g.get('rounds', [1, 2, 4])),
           '每第 5 層都有頭目守著樓梯。碰到它就開始<b>頭目連戰</b>：先是 %s 隻怪物的回合，然後是頭目，頭目一開場就放必殺技。'
           '守衛的金幣和經驗在頭目倒下時一次給；連戰輸了什麼都不給。' % '、'.join(str(x) for x in g.get('rounds', [1, 2, 4])))
    b += h2('chests', 'Locked chests', '上鎖的寶箱')
    lv = d.chests.get('levels', [])
    b += p('Beating a floor\'s boss (every 5 floors) reveals a locked chest somewhere on that floor, in a dialog that says '
           'where. Each chest level opens only with its own key; it gives its items and floor × %s gold.' % d.chests.get('goldPerFloor', 100),
           '打倒樓層頭目（每 5 層）後，會跳出對話框告訴你那層某處出現了上鎖的寶箱。每個等級的寶箱只能用自己的鑰匙打開；'
           '它給它的道具和 樓層 × %s 金幣。' % d.chests.get('goldPerFloor', 100))
    rows = []
    for l in lv:
        en, zh = d.f_Tr(l.get('name', ''))
        ken, kzh = d.f_Name('item', l.get('key', ''))
        its = ', '.join('%s ×%s' % (d.f_Name('item', i['item'])[0], i.get('count', 1)) for i in l.get('items', []))
        itz = '、'.join('%s ×%s' % (d.f_Name('item', i['item'])[1], i.get('count', 1)) for i in l.get('items', []))
        floors = ', '.join(c['floor'] for c in d.chests.get('chests', {}).values() if c.get('level') == l.get('level'))
        rows.append([str(l.get('level')), TE(en, zh), TE(ken, kzh), TE(its, itz), floors])
    b += table([('Level', '等級'), ('Chest', '寶箱'), ('Key', '鑰匙'), ('Gives', '內容'), ('Floors', '樓層')], rows)
    b += h2('run', 'The tower run', '攀塔結算')
    tr = d.tower_run
    st = tr.get('stamina', {})
    de = tr.get('death', {})
    b += ul([('Stamina: %s at most, 1 back every %s s; each fight costs %s.' % (st.get('max'), st.get('everySec'), st.get('perFight')),
              '體力：最多 %s，每 %s 秒回 1；每場戰鬥花 %s。' % (st.get('max'), st.get('everySec'), st.get('perFight'))),
             ('Dying keeps %d%% of the gold and crystals and sends the hero out with a score.' % (100 * de.get('keepGold', 0.5)),
              '死亡保留 %d%% 的金幣和水晶，並帶著分數離開高塔。' % (100 * de.get('keepGold', 0.5))),
             ('The score: floors, monsters, combos, perfects, damage and time; ranks S/A/B/C pay crystals.',
              '分數：樓層、怪物、連擊、完美、傷害和時間；S/A/B/C 評等給水晶。')])
    rows = [[r['rank'], str(r['min']), str(r['crystals'])] for r in tr.get('ranks', [])]
    b += table([('Rank', '評等'), ('Score from', '分數門檻'), ('Crystals', '水晶')], rows)
    b += h2('list', 'Every floor', '所有樓層')
    mf = {}
    rows = []
    for fl in d.floors:
        en, zh = d.f_Tr(fl['name']) if fl['name'] else (fl['id'], fl['id'])
        mons = fl['things'].get('monster', {})
        boss = [m for m in mons if d.enemies.get(m, {}).get('intro')]
        rows.append([fl['id'], TE(en, zh), esc(fl['theme']), '%d×%d' % fl['size'], str(sum(mons.values())),
                     ', '.join(w.f_MonLink(m) for m in boss)])
    b += table([('Floor', '樓層'), ('Name', '名稱'), ('Look', '外觀'), ('Size', '大小'), ('Monsters', '怪物數'), ('Boss', '頭目')], rows)
    b += see_also([('monsters.html', 'Monsters', '怪物'), ('events.html', 'Events', '事件')])
    return b, toc
