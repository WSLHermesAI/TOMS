"""gdd_pages_play.py -- the GDD pages about how the game plays: the overview, the story, the tower, the battle, the
damage formulas and the hero's growth. Each f_<Page>(d, w) returns (body html, toc); w is the wiki (make_gdd.cWiki)."""
import math

from gdd_html import T, TE, h2, h3, p, ul, ol, table, formula, note, figure, img, see_also, doc_link, src_link, esc


def f_LRound(x):
    """C++ std::lround for the formulas' examples (halves away from zero)."""
    return int(math.floor(x + 0.5)) if x >= 0 else -int(math.floor(-x + 0.5))


def f_ExpectedBase(rules, atk, def_):
    """cDamageFormula::f_ExpectedBase: ATK / atkDiv - DEF / defDiv, at least 1 (no rolls)."""
    return max(1, f_LRound(atk / rules['atkDiv'] - def_ / rules['defDiv']))


def f_AttackDamage(base, power, max_mult):
    """f_ComputeAttackDamage (engine/power_bar.cpp): the power bar's multiplier, a top-of-the-bar bonus."""
    mult = 0.2 + (max_mult - 0.2) * (power / 100.0)
    dmg = math.ceil(base * mult - 1e-9)
    if power >= 97.0:
        dmg = math.ceil(dmg * 1.25 - 1e-9)
    return dmg


def f_WeaponHit(rules, dmg):
    """cDamageFormula::f_WeaponHit: a weapon's damage x battle.json damageFormula.weaponScale, at least 1."""
    if dmg <= 0:
        return dmg
    return max(1, f_LRound(dmg * rules.get('weaponScale', 1.0)))


def f_DefenseDamage(incoming, power, floor=0.0):
    """f_ComputeDefenseDamage: a guard's power takes that share off; 99 or more is a perfect guard (0)."""
    if power >= 99.0:
        return 0
    m = max(power / 100.0, floor)
    return math.ceil(incoming * (1.0 - m) - 1e-9)


def f_Loop(steps):
    s = '<div class="loop">'
    for i, (en, zh) in enumerate(steps):
        if i:
            s += '<span class="arr">→</span>'
        s += '<span class="step">%s</span>' % T(en, zh)
    return s + '</div>\n'


# ------------------------------------------------------------------------------------------------------------- overview
def f_Index(d, w):
    toc = [('what', 'What the game is', '遊戲是什麼'), ('loop', 'The core loop', '核心循環'),
           ('pillars', 'Pillars', '設計支柱'), ('numbers', 'In numbers', '數字一覽'), ('pages', 'The pages', '各頁內容'),
           ('status', 'Status', '目前狀態')]
    b = '<div style="display:flex;gap:24px;flex-wrap:wrap;align-items:flex-start">'
    b += '<div style="flex:1;min-width:320px">'
    b += h2('what', 'What the game is', '遊戲是什麼')
    b += p('<b>Tower of the Magic Sorcerer (TOMS)</b> is a tower-climbing RPG. An orphan boy, Leo, climbs the Sorcerer\'s '
           'Tower floor by floor to bring home the parents the masked Collectors took. Each floor is a small maze of '
           'monsters, keys, doors, items and events, seen in 3D from above (or in first person). Touching a monster starts '
           'a real-time battle where <b>each weapon is played with its own gesture</b>: the sword is swiped, the bow pulled '
           'and released, the staff tapped in order, the memory blades drawn from memory.',
           '<b>魔法塔（TOMS）</b>是一款爬塔 RPG。孤兒李奧一層一層爬上巫師之塔，要把被蒙面「收集者」抓走的養父母帶回家。'
           '每一層都是一座小迷宮：怪物、鑰匙、門、道具和事件，用 3D 俯視（或第一人稱）呈現。碰到怪物就進入即時戰鬥，'
           '<b>每種武器都有自己的操作手勢</b>：劍用滑的、弓要拉滿再放、法杖依序點擊、記憶之刃要憑記憶畫出。')
    b += p('Fights pay gold, EXP, weapon EXP, materials and cards. Between floors the hero levels up, buys and upgrades '
           'weapons, learns spells, and the story unfolds through NPCs, events and boss fights over 7 chapters to one of '
           '4 endings.',
           '戰鬥給金幣、經驗、武器經驗、材料和卡片。在樓層之間主角升級、買武器和強化武器、學魔法；故事透過 NPC、事件和'
           '頭目戰在 7 章之中展開，走向 4 種結局之一。')
    b += '</div><div>' + figure('../../assets/media/ui/main/tower_bg.png', 'The main screen\'s tower', '主畫面的高塔') + '</div></div>'
    b += h2('loop', 'The core loop', '核心循環')
    b += f_Loop([('Walk a floor', '探索樓層'), ('Touch a monster', '碰到怪物'), ('Pick a command, play the weapon', '選指令、操作武器'),
                 ('Loot: gold, EXP, materials, cards', '戰利品：金幣、經驗、材料、卡片'), ('Store, smith, spells', '商店、鐵匠、魔法'),
                 ('Keys open doors, stairs up', '鑰匙開門、上樓'), ('Boss every 5 floors', '每 5 層頭目'),
                 ('Home to the town', '回到城鎮')])
    b += p('A normal fight lasts 20–40 seconds; a boss is a sequence of guards (1, 2, then 4 monsters) and then the boss. '
           'Dying or clearing a chapter sends the hero out of the tower with a score. Between climbs there is the <a href="town.html">town</a>, with the '
           'store, the smith and the people he saved. A second tower, the <a href="dungeon.html">Dungeon Tower</a>, has a new maze every climb.',
           '一般戰鬥約 20–40 秒；頭目是一連串的守衛（1、2、4 隻怪物），最後才是頭目。死亡或完成一章就會離開高塔並結算分數；'
           '兩次攀登之間是<a href="town.html">城鎮</a>，有商店、鐵匠和他救回來的人。第二座塔<a href="dungeon.html">地城之塔</a>每次攀登都是新的迷宮。')
    b += h2('pillars', 'Pillars', '設計支柱')
    b += ul([('<b>The hands play the weapon.</b> Every weapon is its own small skill game; levels make it easier and stronger.',
              '<b>用手操作武器。</b>每種武器都是一個小技巧遊戲；等級讓它更容易也更強。'),
             ('<b>Read and answer.</b> Every monster attack shows what comes; guard, parry or dodge it.',
              '<b>看懂再回應。</b>每次怪物攻擊都先顯示；用防禦、招架或閃避回應。'),
             ('<b>Dragon Quest feel.</b> Numbers, growth and monster strength follow Dragon Quest III\'s shapes (our own names and art).',
              '<b>勇者鬥惡龍的手感。</b>數值、成長和怪物強度依照 DQ3 的比例（名字和美術是我們自己的）。'),
             ('<b>Short sessions.</b> A fight fits a short break; a floor takes a few minutes.',
              '<b>短時間遊玩。</b>一場戰鬥可在短暫空檔完成；一層幾分鐘。'),
             ('<b>Everything is data.</b> Monsters, weapons, events and floors live in JSON, edited by tools and editors.',
              '<b>一切都是資料。</b>怪物、武器、事件和樓層都在 JSON 裡，用工具和編輯器修改。')])
    b += h2('numbers', 'In numbers', '數字一覽')
    weapons = [k for k, v in d.items.items() if v.get('type') == 'weapon']
    rows = [[T('Floors with a map', '有地圖的樓層'), str(len(d.floors))],
            [T('Monsters', '怪物'), str(len(d.enemies))],
            [T('Bosses with an introduction', '有登場介紹的頭目'), str(sum(1 for e in d.enemies.values() if e.get('intro')))],
            [T('Dungeon Tower floors', '地城之塔樓層'), str(len(d.dungeon['tower']['floors']))],
            [T('People who can live in the town', '可以住進城鎮的人'), str(len(d.town_people['people']))],
            [T('Battle places', '戰鬥場景'), str(len(d.battle.get('stages3d', [])))],
            [T('Weapons', '武器'), str(len(weapons))],
            [T('Items (all kinds)', '道具（所有種類）'), str(len(d.items))],
            [T('Spells', '魔法'), str(len(d.magic.get('spells', {})))],
            [T('Events', '事件'), str(len(d.events))],
            [T('Locked chests', '上鎖的寶箱'), str(len(d.chests.get('chests', [])))],
            [T('Story chapters', '故事章節'), '7'],
            [T('Hero levels', '主角等級'), str(d.stats['levelUp'].get('maxLevel', 99))]]
    b += table([('What', '項目'), ('Count', '數量')], rows)
    b += h2('pages', 'The pages', '各頁內容')
    from gdd_html import PAGES
    b += '<div class="cards">' + ''.join(
        '<div class="card"><h4><a href="%s">%s</a></h4>%s</div>' % (f, T(en, zh), T(esc(line), esc(line_zh)))
        for f, en, zh, line, line_zh in PAGES[1:]) + '</div>\n'
    b += h2('status', 'Status', '目前狀態')
    b += p('Built and played on Windows desktop; the web build (WebGPU) and Android are built on request. This wiki '
           'describes what is in the game now; plans and open questions live in the design documents '
           '(<a href="../README.md">docs/README.md</a>) and the open decisions list.',
           '在 Windows 桌面版建置與遊玩；網頁版（WebGPU）和 Android 版需要時才建置。這份 wiki 描述的是遊戲現在有的內容；'
           '計畫和待決問題在設計文件（<a href="../README.md">docs/README.md</a>）和待決事項清單裡。')
    return b, toc


# ---------------------------------------------------------------------------------------------------------------- story
def f_Story(d, w):
    toc = [('premise', 'Premise', '前提'), ('cast', 'The cast', '角色'), ('chapters', 'Seven chapters', '七章'),
           ('endings', 'Endings', '結局'), ('quests', 'Quests', '任務')]
    b = h2('premise', 'Premise', '前提')
    b += p('Leo, an orphan, lives happily with the farmer couple who raised him. One night masked soldiers, <b>the '
           'Collectors</b>, burn the village and carry his parents and half the villagers up the <b>Sorcerer\'s Tower</b>. '
           'Leo wakes among fallen monsters: something in him woke up. He is the last of the <b>Godborn</b>, who take in '
           'the power of what they defeat (the monster cards). Princess <b>Liora</b>, held at the top, holds the key to the '
           '<b>Star of Peace</b>, which the Sorcerer King <b>Vorkath</b> sealed to hold back an old god that wants a '
           'Godborn body.',
           '孤兒李奧和撫養他的農夫夫婦過著快樂的日子。某天夜裡，戴面具的士兵<b>「收集者」</b>燒了村莊，把他的父母和一半的村民'
           '抓上<b>巫師之塔</b>。李奧在倒下的怪物之間醒來：他體內有什麼覺醒了。他是<b>神裔</b>的最後一人，能吸收打倒之物的力量'
           '（怪物卡片）。被囚在塔頂的公主<b>莉歐拉</b>握有<b>安穩之星</b>的鑰匙；巫師王<b>沃卡司</b>封印了那顆星，'
           '為的是擋住一個想要神裔身體的古神。')
    b += note('Tone: the main plot is sincere (family, loss, revenge or mercy); the comedy comes from the cast and the side quests.',
              '基調：主線是真誠的（家人、失去、復仇或寬恕）；喜劇來自角色和支線任務。')
    b += h2('cast', 'The cast', '角色')
    cast = [('Leo', '李奧', 'the hero; stubborn, funny, always hungry', '主角；固執、好笑、永遠肚子餓'),
            ('The farmer and his wife', '農夫夫婦', 'his adoptive parents; taken in chapter 1, found in chapter 6', '他的養父母；第 1 章被抓走，第 6 章找到'),
            ('Princess Liora', '莉歐拉公主', 'held at the top; her power sealed; the key to the Star', '被囚在塔頂；力量被封印；安穩之星的鑰匙'),
            ('Kai', '凱', 'a royal knight sent to contain him; a rival, then the closest friend', '奉命看管他的王國騎士；先是對手，後成摯友'),
            ('Pip', '皮普', 'a greedy little monster merchant; runs the shop and the comic quests', '貪財的小怪物商人；經營商店和搞笑任務'),
            ('Grey Mask (Bran)', '灰面具（布蘭）', 'the Collectors\' captain who burned the village: the revenge target', '燒掉村莊的收集者隊長：復仇的對象'),
            ('Vorkath', '沃卡司', 'the Sorcerer King; the enemy at first, more complicated later', '巫師王；起初是敵人，後來更複雜')]
    b += table([('Who', '角色'), ('Role', '定位')], [[T(a, b_), T(c, d_)] for a, b_, c, d_ in cast])
    b += h2('chapters', 'Seven chapters', '七章')
    ch = [('1', 'The Burning Village', '燃燒的村莊', 'F01–F05', 'the raid, the parents taken, his power wakes; the tutorial; first boss', '夜襲、父母被抓、力量覺醒；教學；第一個頭目'),
          ('2', 'The Forest Path', '森林小徑', 'F06–F10', 'Kai comes to arrest him, Pip sells swords; the mother\'s scarf', '凱來逮捕他、皮普賣劍；母親的圍巾'),
          ('3', 'The Gate of Lies', '謊言之門', 'F11–F15', 'the Collectors\' ledger of children; a letter from Liora', '收集者的孩童名冊；莉歐拉的信'),
          ('4', 'The Buried Ones', '被埋葬者', 'F16–F20', 'old monsters recognise a Godborn; why his parents hid him', '古老的怪物認出神裔；父母為何藏起他'),
          ('5', 'The Collectors\' Barracks', '收集者兵營', 'F21–F25', 'Grey Mask at last; the big choice: revenge or mercy', '終於見到灰面具；重大抉擇：復仇或寬恕'),
          ('6', 'The Sanctum', '聖所', 'F26–F30', 'his parents found; Liora\'s true power', '找到父母；莉歐拉真正的力量'),
          ('7', 'The Final Choice', '最終抉擇', 'F31–F35', 'Vorkath, the old god, the Star and his own power', '沃卡司、古神、安穩之星和他自己的力量')]
    b += table([('#', '#'), ('Chapter', '章節'), ('Floors', '樓層'), ('What happens', '內容')],
               [[n, T(a, b_), f, T(c, d_)] for n, a, b_, f, c, d_ in ch])
    b += p('Floors past F35 are challenge floors (more HP and ATK, more gold and crystals) and the old acts; their bosses '
           'are placed by strength.', 'F35 之後是挑戰樓層（HP 和攻擊更高，金幣和水晶更多）和舊的章節；那些頭目依強度安排。')
    b += h2('endings', 'Endings', '結局')
    b += p('Three counters follow the choices: <b>mercy</b>, <b>vengeance</b> and <b>trust</b>. At the Star (F35) the first '
           'ending whose conditions hold is shown:', '三個計數器記錄選擇：<b>寬恕</b>、<b>復仇</b>和<b>信任</b>。在安穩之星（F35），'
           '第一個條件成立的結局會出現：')
    b += table([('Ending', '結局'), ('When', '條件')], [
        [T('The God', '神'), T('the power taken (on the last stairs or at the Star)', '取走了力量（最後的樓梯或安穩之星）')],
        [T('Everyone Home (secret)', '全員回家（隱藏）'), T('the Star lit, everyone saved, every side story done, mercy 4+', '點亮安穩之星、所有人獲救、所有支線完成、寬恕 4 以上')],
        [T('The Avenger', '復仇者'), T('Grey Mask killed, or vengeance 4+', '殺了灰面具，或復仇 4 以上')],
        [T('Home', '回家'), T('otherwise (the good ending)', '其他情況（好結局）')]])
    b += h2('quests', 'Quests', '任務')
    rows = []
    for k, m in d.missions.items():
        if not isinstance(m, dict):
            continue
        en, zh = d.f_Tr(m.get('title') or m.get('name') or k)
        rows.append([TE(en, zh), '<code>%s</code>' % esc(k)])
    b += table([('Quest', '任務'), ('Id', 'Id')], rows)
    b += see_also([('events.html', 'Events', '事件'), ('tower.html', 'The tower', '高塔')])
    b += p('Source: ' + doc_link('gameplay/23_STORY_REVAMP.md', 'docs/gameplay/23'), '來源：' + doc_link('gameplay/zh_TW/23_STORY_REVAMP.md', 'docs/gameplay/23'))
    return b, toc
