"""gdd_pages_world.py -- the GDD pages about the places beside the story tower: the 3D town with its rescued people, and the
Dungeon Tower with its generated mazes. The tables come from town.json, town_people.json, hub.json and dungeon.json."""
from gdd_html import T, TE, h2, p, ul, ol, table, note, figure, see_also, doc_link, esc


def f_Range(v):
    """[8, 14] -> "8–14"; a number as it is."""
    return '%s–%s' % tuple(v) if isinstance(v, list) else str(v)


# ----------------------------------------------------------------------------------------------------------------- town
def f_Town(d, w):
    folk = d.town_people
    people = folk['people']
    toc = [('what', 'The town', '城鎮'), ('views', 'Two views', '兩種視角'), ('grow', 'Built again', '重建'),
           ('people', 'The people', '居民'), ('gifts', 'Gifts and requests', '謝禮與請託'), ('light', 'The light', '光線'),
           ('later', 'Not built yet', '尚未製作')]
    b = h2('what', 'The town', '城鎮')
    b += p('Main screen > <b>Town</b>: a 3D town the hero walks in between climbs. The people he frees from the tower come to live '
           'here. Tap a building or its sign and he walks to its door, or walk there and press the red button.',
           '主畫面 > <b>城鎮</b>：兩次攀登之間，主角可以走動的 3D 城鎮。從塔裡救出來的人會住進來。點建築或它的招牌，主角就走到門口；'
           '也可以自己走過去再按紅色按鈕。')
    b += figure('../gameplay/town/town_two_views.jpg', 'The whole town, and behind the hero (2026-12-23, before the new light)',
                '整個城鎮，以及跟隨主角（2026-12-23，換新光線之前）')
    b += h2('views', 'Two views', '兩種視角')
    b += table([('', ''), ('Whole town', '看全城鎮'), ('Follow the hero', '跟隨主角')], [
        [T('Camera', '鏡頭'), T('high, all of the town in the window', '從高處看，整個城鎮都在畫面裡'), T('low behind him, as in Dragon Quest', '在他身後的低處，像勇者鬥惡龍')],
        [T('Walk', '走路'), T('arrow keys, WASD, or tap the ground', '方向鍵、WASD，或點地面'), T('the same; up is always away from the camera', '相同；上永遠是遠離鏡頭')],
        [T('Turn', '轉動'), T('drag, or Q / E', '拖曳，或 Q / E'), T('drag (up and down too), or Q / E', '拖曳（也可上下），或 Q / E')],
        [T('Switch', '切換'), T('the button at the bottom right, or Tab', '右下角的按鈕，或 Tab'), T('the same', '相同')]])
    b += h2('grow', 'Built again', '重建')
    houses = [q for q in d.town_work['quests'] if q.get('kind') == 'rebuild']
    b += p('At the story\'s start only the castle and the tower stand: the other %d houses are burnt ruins. Each villager rescued brings a '
           'mission to the notice board; when it is done, their house stands again and the shop sells more.' % len(houses),
           '故事開始時只有王城和魔塔完好，其他 %d 間房子都是燒毀的廢墟。每救出一位村民，布告欄就多一個任務；完成後他的房子重新蓋好，商店的商品也變多。' % len(houses))
    who = {q['id']: q['name'] for q in people}
    jobs = {'chop': ('chop wood', '砍柴'), 'mine': ('dig ore', '挖礦'), 'water': ('carry water', '挑水'), 'fruit': ('pick fruit', '撿水果'),
            'defeat': ('beat monsters', '打倒怪物')}
    goods = d.store['items'] if isinstance(d.store, dict) else d.store
    rows = []
    for q in houses:
        home = TE(*d.f_Tr(who[q['rescued']])) if q.get('rescued') else T('open from the start', '一開始就開放')
        goals = '<br>'.join((TE(*jobs[g['job']]) if 'job' in g else w.f_ItemLink(g['item'])) + ' ×%d' % g['count'] for g in q['goals'])
        sells = '<br>'.join(w.f_ItemLink(g.get('id') or g['item']) for g in goods if g.get('town') == q['id'])
        rows.append([TE(q['title']['en'], q['title']['zh_TW']), home, goals, sells or '-'])
    b += table([('Mission', '任務'), ('Rescued first', '先救出'), ('Asks for', '條件'), ('New in the shop', '商店新增')], rows)
    b += h2('people', 'The people', '居民')
    b += p('%d people have a life of their own: they walk the roads, work, stop, chat with each other, and go home. Near the hero they turn '
           'and greet him; Enter or a tap opens their talk. At most %s are out at a time. Somebody just rescued waits with a golden "!".'
           % (len(people), folk['mostOut']),
           '%d 位居民有自己的生活：在路上走、工作、停下來、互相聊天、回家。主角靠近時他們會轉身打招呼；按 Enter 或點他們就能對話。同時最多 %s 人在外面。'
           '剛被救出的人頭上有金色的「!」。' % (len(people), folk['mostOut']))
    b += figure('../gameplay/town/town_people.jpg', 'The town with people home', '有人回家的城鎮')
    rows = []
    for q in people:
        en, zh = d.f_Tr(q['name'])
        pen, pzh = d.f_Tr(d.hub.get(q['place'], {}).get('name', q['place']))
        rows.append([w.f_Icon(q.get('sprite')) + ' ' + TE(en, zh), TE(pen, pzh), T('3D', '3D') if q.get('actor') else T('picture', '圖片'),
                     T('yes', '有') if q.get('gift') else '-'])
    b += table([('Who', '人物'), ('Place', '地方'), ('Figure', '外觀'), ('Gift', '謝禮')], rows)
    b += h2('gifts', 'Gifts and requests', '謝禮與請託')
    b += ul([('<b>Gift:</b> somebody freed gives something small at the first talk.', '<b>謝禮：</b>被救出的人在第一次對話時送一份小禮物。'),
             ('<b>Request:</b> one at a time in the whole town, a golden "?" over the head. Bring what they ask for; the next one comes after another climb.',
              '<b>請託：</b>全城鎮一次只有一件，頭上有金色的「?」。把他們要的東西帶回來；下一件要再攀登一次才會出現。')])
    who = {q['id']: q['name'] for q in people}
    rows = []
    for r in folk['requests']:
        en, zh = d.f_Tr(who.get(r['who'], r['who']))
        rows.append([TE(en, zh), w.f_ItemLink(r['item']) + ' ×%s' % r['count'],
                     '<br>'.join(f_Reward(d, w, a) for a in r.get('actions', []))])
    b += table([('Who', '人物'), ('Asks for', '想要'), ('Reward', '獎勵')], rows)
    b += h2('light', 'The light', '光線')
    b += p('It is always late afternoon: a low, warm sun with long shadows, bright parts that glow, and haze in the distance. Film light, '
           'glow and haze are rows in Settings > Graphics.',
           '永遠是傍晚：低而溫暖的太陽、長長的影子、會發光的亮部，以及遠處的霧氣。電影光線、光暈和霧氣都在設定 > 畫面裡。')
    b += figure('../gameplay/town/v1_before_after.jpg', 'Left: before; right: now', '左：之前；右：現在')
    b += h2('later', 'Not built yet', '尚未製作')
    b += ul([('Buildings the player upgrades, with a bonus for the next climb', '玩家可以升級的建築，並給下一次攀登加成'),
             ('More kinds of houses, trees and hills round the town, everybody in 3D', '更多種類的房子、城鎮周圍的樹和山丘、所有人都是 3D')])
    b += see_also([('tower.html', 'The tower', '高塔'), ('story.html', 'Story', '故事'), ('items.html', 'Items, store, smith', '道具、商店、鐵匠')])
    b += p('Source: ' + doc_link('gameplay/39_TOWN_3D.md', 'docs/gameplay/39') + ', ' + doc_link('gameplay/40_TOWN_PEOPLE.md', '40'),
           '來源：' + doc_link('gameplay/zh_TW/39_TOWN_3D.md', 'docs/gameplay/39') + '、' + doc_link('gameplay/zh_TW/40_TOWN_PEOPLE.md', '40'))
    return b, toc


def f_Reward(d, w, a):
    """One action of a request's reward, as markup."""
    if a.get('type') == 'give':
        return w.f_ItemLink(a['itemId']) + ' ×%s' % a.get('count', 1)
    if a.get('type') == 'addStat':
        name = {'gold': ('gold', '金幣'), 'exp': ('EXP', '經驗'), 'crystal': ('crystals', '水晶'), 'crystals': ('crystals', '水晶')}.get(a['stat'], (a['stat'], a['stat']))
        return TE('%s %s' % (a['delta'], name[0]), '%s %s' % (a['delta'], name[1]))
    return esc(a.get('type', ''))


# -------------------------------------------------------------------------------------------------------------- dungeon
def f_Dungeon(d, w):
    D = d.dungeon
    floors = D['tower']['floors']
    shapes = {s['id']: s for s in D['shapes']}
    toc = [('what', 'The Dungeon Tower', '地城之塔'), ('shapes', 'Three shapes', '三種形狀'), ('things', 'On a floor', '樓層上的東西'),
           ('packs', 'Packs and rows of fights', '怪物群與連續戰鬥'), ('floors', 'The floors', '各樓層'), ('later', 'Not built yet', '尚未製作')]
    b = h2('what', 'The Dungeon Tower', '地城之塔')
    b += p('A second tower beside the story one: %d floors, each <b>a maze the game makes itself</b>, new in every climb. Smooth walls, a camera '
           'turned 45° and 8 directions to walk. It is a place to fight and find things. Main screen > Challenge the Tower > The '
           'Dungeon Tower.' % len(floors),
           '故事高塔之外的第二座塔：%d 層，每一層都是<b>遊戲自己產生的迷宮</b>，每次攀登都不同。平滑的牆、轉了 45° 的鏡頭、8 個方向移動。'
           '這裡是戰鬥和找東西的地方。主畫面 > 挑戰魔塔 > 地城之塔。' % len(floors))
    b += ul([('Three starts: floor 1; floor 6, once floor 5\'s boss is beaten; and a story map, The Lost Lantern, whose maze is always the same.',
              '三個起點：第 1 層；打倒第 5 層頭目後的第 6 層；以及故事地圖「遺失的提燈」，它的迷宮永遠相同。'),
             ('A save inside a climb keeps the floors made so far, and what was beaten and opened.', '攀登中存檔會保留已產生的樓層，以及打倒和打開過的東西。'),
             ('A fight costs %s stamina; a row of fights costs it once.' % D['tower']['stamina'], '一場戰鬥花 %s 體力；連續戰鬥只算一次。' % D['tower']['stamina'])])
    b += h2('shapes', 'Three shapes', '三種形狀')
    b += figure('../gameplay/dungeon/maze_shapes_2026-12-21.png', 'A story floor and the three shapes, drawn simply', '一個故事樓層和三種形狀（簡圖）')
    how = {'halls': ('big fights in the open, several ways round', '開闊的大戰鬥，有好幾條路'),
           'catacombs': ('tight, easy to get lost, chests in dead ends', '狹窄、容易迷路，寶箱在死路裡'),
           'caves': ('open and winding, monsters from every side', '開闊又彎曲，怪物從四面八方來')}
    rows = []
    for s in D['shapes']:
        en, zh = d.f_Tr(s['name'])
        rows.append([TE(en, zh), '%s × %s' % tuple(s['size']), f_Range(s['rooms']) if 'rooms' in s else '-', esc(s.get('look', '')),
                     T(*how[s['id']]) if s['id'] in how else ''])
    b += table([('Shape', '形狀'), ('Tiles', '格數'), ('Rooms', '房間'), ('Look', '外觀'), ('How it plays', '玩起來')], rows)
    R = D['rules']
    b += p('Every maze is checked and made again if it fails: all open ground can be reached, the way up is at least %s steps from the start, and '
           '%d–%d%% of the map is open.' % (R['minSteps'], 100 * R['openMin'], 100 * R['openMax']),
           '每座迷宮都會檢查，不合格就重做：所有空地都走得到、上樓的路離起點至少 %s 步、地圖有 %d–%d%% 是空地。' % (R['minSteps'], 100 * R['openMin'], 100 * R['openMax']))
    b += h2('things', 'On a floor', '樓層上的東西')
    el, tr = D['elites'], D['treasureRoom']
    b += table([('Thing', '東西'), ('Count', '數量'), ('About', '說明')], [
        [T('Packs', '怪物群'), f_Range(D['packs']['count']), T('%s monsters each; %s of the packs are on the way up' % (f_Range(D['packs']['size']), f_Range(D['packs']['onWay'])),
                                                          '每群 %s 隻；其中 %s 群在上樓的路上' % (f_Range(D['packs']['size']), f_Range(D['packs']['onWay'])))],
        [T('Elites', '菁英'), f_Range(el['count']), T('a named leader off the way: HP ×%s, ATK ×%s, pays ×%s, a sure drop' % (el['hp'], el['atk'], el['pay']),
                                                   '不在主要路上的有名首領：HP ×%s、攻擊 ×%s、獎勵 ×%s，必定掉落' % (el['hp'], el['atk'], el['pay']))],
        [T('Chests', '寶箱'), f_Range(D['chests']['count']), T('in dead ends and side rooms; %s gold and an item each' % f_Range(D['chests']['gold']), '在死路和側室；每個有 %s 金幣和一件道具' % f_Range(D['chests']['gold']))],
        [T('Treasure room', '寶藏室'), f_Range(tr['count']), T('locked, its key on the same floor; %s chests, each with %s gold and a better item' % (f_Range(tr['chests']['count']), f_Range(tr['chests']['gold'])),
                                                         '上鎖，鑰匙在同一層；%s 個寶箱，每個有 %s 金幣和一件更好的道具' % (f_Range(tr['chests']['count']), f_Range(tr['chests']['gold'])))],
        [T('Mana spring', '魔力泉'), f_Range(D['spring']['count']), T('refills MP', '補充 MP')],
        [T('Loot runner', '寶藏逃跑者'), f_Range(D['runner']['count']), T('runs away with its treasure', '帶著寶藏逃跑')],
        [T('Random event', '隨機事件'), f_Range(D['events']['count']), T('a blood altar, a wounded traveller or an old pack', '血之祭壇、受傷的旅人或舊背包')]])
    b += h2('packs', 'Packs and rows of fights', '怪物群與連續戰鬥')
    j = D['join']
    b += p('Packs wander near their room and chase the hero when he comes close. When a fight starts, every other pack within %s steps joins as '
           'the next fight, at most %s in a row: HP carries over, and the gold and EXP are paid once at the end. A red "!" warns which '
           'packs would join, so one can be drawn away first.' % (j['steps'], j['max']),
           '怪物群在自己的房間附近遊蕩，主角靠近就追過來。戰鬥開始時，%s 步以內的其他怪物群會接著成為下一場，最多連續 %s 場：HP 延續，'
           '金幣和經驗在最後一次給。紅色「!」會標出哪些怪物群會加入，所以可以先引開一群。' % (j['steps'], j['max']))
    b += h2('floors', 'The floors', '各樓層')
    rows = []
    for i, f in enumerate(floors, 1):
        en, zh = d.f_Tr(shapes[f['shape']]['name'])
        rows.append([str(i), TE(en, zh), 'F%02d' % f['monsters'], w.f_MonLink(f['boss']) if f.get('boss') else ''])
    b += table([('Floor', '樓層'), ('Shape', '形狀'), ('Monsters as strong as on', '怪物強度相當於'), ('Boss', '頭目')], rows)
    b += p('A boss stands in a round hall; the stairs behind it stay locked until it falls.', '頭目站在圓形大廳裡；打倒之前，牠身後的樓梯是鎖著的。')
    b += h2('later', 'Not built yet', '尚未製作')
    b += ul([('The balance: the numbers have not been measured', '平衡：數值還沒有測量過'),
             ('Equipment that grows with the floors', '隨樓層成長的裝備')])
    b += see_also([('tower.html', 'The tower', '高塔'), ('monsters.html', 'Monsters', '怪物')])
    b += p('Source: ' + doc_link('gameplay/38_DUNGEON_TOWER.md', 'docs/gameplay/38'), '來源：' + doc_link('gameplay/zh_TW/38_DUNGEON_TOWER.md', 'docs/gameplay/38'))
    return b, toc
