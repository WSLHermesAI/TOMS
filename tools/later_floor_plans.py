"""later_floor_plans.py -- chapters 2 to 5 of "Ten Years Later" (docs/gameplay/49 §5): what stands on N06-N25, and the plan of cells each
floor gets from its seed. make_later_floors.py turns the plans into stage files, and checks them; chapter 1's were drawn by hand there.

The same seed always gives the same plan. A plan: every cell reached, a few ways round, the stairs at the end of a dead end with the
boss before them, a vault behind a door in another dead end, its key before it. An event's number is how far along the way to the
stairs it stands (0 the start, 1 the stairs).
"""
import random

LETTERS = 'abcdefghijklmnpqrstuvwxyzABCDEFGHIJKLMNOPQRSTVWXYZ0123456789'
DOOR = {'h': '=', 'v': ':'}


def make(f, kit):
    """A spec -> (plan lines, put). kit: the small things make_later_floors.py knows (item(), mon(), event())."""
    rnd = random.Random(f['seed'])
    w, h = f['cells']
    cells = [(c, r) for r in range(h) for c in range(w)]
    near = lambda p: [(p[0] + dx, p[1] + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if 0 <= p[0] + dx < w and 0 <= p[1] + dy < h]
    start = (rnd.randrange(w), h - 1)
    ways = set()
    way = lambda a, b: (min(a, b), max(a, b))
    seen, stack = {start}, [start]
    while stack:   # a maze: one way to each cell
        at = stack[-1] if rnd.random() < 0.75 else rnd.choice(stack)
        free = [n for n in near(at) if n not in seen]
        if not free:
            stack.remove(at)
            continue
        n = rnd.choice(free)
        ways.add(way(at, n))
        seen.add(n)
        stack.append(n)

    def far(shut=()):
        d, todo = {start: 0}, [start]
        for p in todo:
            for n in near(p):
                if way(p, n) in ways and way(p, n) not in shut and n not in d:
                    d[n] = d[p] + 1
                    todo.append(n)
        return d

    ends = lambda: [c for c in cells if c != start and sum(way(c, n) in ways for n in near(c)) == 1]
    d = far()
    stairs = max(ends(), key=lambda c: (d[c], c))
    boss = next(n for n in near(stairs) if way(stairs, n) in ways)
    vault = max((c for c in ends() if c not in (stairs, boss)), key=lambda c: (abs(d[c] - d[stairs] * 0.6) < 3, rnd.random()))
    gate = next(way(vault, n) for n in near(vault) if way(vault, n) in ways)
    for a in cells:   # a few ways round
        for b in near(a):
            if way(a, b) not in ways and not {a, b} & {stairs, boss, vault} and rnd.random() < f.get('loops', 0.10):
                ways.add(way(a, b))
    d = far({gate})
    full, put, cell_of = max(d.values()), {}, {}
    free = [c for c in cells if c in d and c not in (start, stairs, vault)]
    letters = iter(LETTERS)

    def place(c, thing):
        letter = next(letters)
        put[letter] = thing
        cell_of[c] = letter
        if c in free:
            free.remove(c)

    if f.get('boss'):
        place(boss, kit.mon(f['boss'], **f.get('bossMore', {})))
    for share, thing in f['events']:
        place(min(free, key=lambda c: (abs(d[c] / full - share), rnd.random())), thing)
    place(vault, f['vault'])
    dead = [c for c in ends() if c in free and d[c] > 2]
    rnd.shuffle(dead)
    place(dead.pop() if dead else max(free, key=lambda c: d[c]), {'kind': 'key:' + f['door']})
    for thing in f['things']:
        dead = [c for c in dead if c in free]
        place(dead.pop() if dead else rnd.choice(free), thing)
    guards = sorted((c for c in free if d[c] >= 2), key=lambda c: rnd.random())
    chosen = []
    for c in guards:   # not two packs side by side while there is room
        if len(chosen) < len(f['packs']) and not any(n in chosen for n in near(c)):
            chosen.append(c)
    chosen += [c for c in guards if c not in chosen][:len(f['packs']) - len(chosen)]
    chosen.sort(key=lambda c: d[c])
    for c, pack in zip(chosen, sorted(f['packs'], key=len)):   # the bigger packs further on
        place(c, kit.mon(*pack))

    lines = []
    for r in range(h):
        line = ''
        for c in range(w):
            line += '@' if (c, r) == start else 'U' if (c, r) == stairs else cell_of.get((c, r), 'o')
            if c + 1 < w:
                k = way((c, r), (c + 1, r))
                line += ' ' if k not in ways else DOOR['h'] if k == gate else '-'
        lines.append(line)
        if r + 1 < h:
            line = ''
            for c in range(w):
                k = way((c, r), (c, r + 1))
                line += ' ' if k not in ways else DOOR['v'] if k == gate else '|'
                line += ' ' if c + 1 < w else ''
            lines.append(line)
    return lines, put


def floors(kit):
    """N06-N25, as make_later_floors.py's own list wants them."""
    event, item, mon = kit.event, kit.item, kit.mon
    shard, red, blue, mp, spring = item('mat_star_shard'), item('potion_red'), item('potion_blue'), item('potion_mp'), item('mana_spring')
    gems = [item('gem_atk'), item('gem_def'), item('exp_up')]
    out = []

    def add(n, theme, cells, name, note, events, packs, boss=None, more=None, door='yellow', extra=()):
        vault = [(-1, -1, shard), (0, 0, gems[n % 3]), (-1, 1, blue)]
        spec = {'id': f'N{n:02d}', 'theme': theme, 'cells': cells, 'boss': boss, 'bossMore': more or {}, 'door': door, 'name': name, 'note': note,
                'seed': f'later-{n}', 'events': events, 'vault': vault, 'packs': packs, 'things': [red, red, blue, blue, mp, shard, shard, spring, *extra]}
        spec['plan'], spec['put'] = make(spec, kit)
        out.append(spec)

    # Chapter 2: The Village That Never Burned
    add(6, 'forest', (9, 6), ('沒有燒掉的村子', 'The Village That Never Burned'), ('炊煙，燉肉的香味。十年前的那個黃昏。', 'Chimney smoke, the smell of stew. That evening, ten years ago.'),
        [(0.3, event('ev_n2_table', 'npc_farmer_wife')), (0.7, event('ev_n2_visitor_1', 'npc_pilgrim'))],
        [('mossling',), ('forest_wolf',), ('horn_beetle',), ('pixie', 'pixie'), ('forest_wolf', 'mossling'), ('horn_beetle', 'pixie'), ('thorn_boar',), ('forest_wolf', 'forest_wolf'),
         ('mossling', 'mossling', 'pixie'), ('thorn_boar', 'mossling'), ('horn_beetle', 'horn_beetle')])
    add(7, 'forest', (9, 7), ('長老的椅子', "The Elder's Chair"), ('廣場中央的椅子上，坐著一個不該在這裡的人。', 'In the chair on the square sits somebody who should not be here.'),
        [(0.35, event('ev_n2_elder', 'npc_villager')), (0.7, event('ev_n2_visitor_2', 'npc_merchant'))],
        [('sprout_imp',), ('bandit',), ('thorn_boar',), ('toadstool', 'toadstool'), ('bandit', 'sprout_imp'), ('thorn_boar', 'sprout_imp'), ('bandit', 'bandit'), ('pixie', 'toadstool'),
         ('thorn_boar', 'thorn_boar'), ('bandit', 'toadstool', 'sprout_imp'), ('pixie', 'pixie', 'pixie'), ('toadstool',)], boss='grimoox', door='blue')
    add(8, 'wood', (9, 7), ('不想回家的人', 'Those Who Will Not Go Home'), ('門後面有笑聲。每一扇門都是。', 'There is laughter behind the door. Behind every door.'),
        [(0.4, event('ev_n2_drawing')), (0.75, event('ev_n2_visitor_3', 'npc_weaver'))],
        [('bandit',), ('buzzlet', 'buzzlet'), ('forest_wolf',), ('capling', 'buzzlet'), ('bandit', 'forest_wolf'), ('horn_beetle', 'capling'), ('forest_wolf', 'forest_wolf'), ('bandit', 'bandit'),
         ('capling', 'capling', 'buzzlet'), ('horn_beetle', 'horn_beetle'), ('capling',), ('forest_wolf', 'buzzlet')])
    add(9, 'wood', (9, 7), ('最後一個平靜的晚上', 'One More Quiet Evening'), ('天邊有一點紅光。村子裡沒有人抬頭看。', 'There is a red light on the horizon. Nobody in the village looks up.'),
        [(0.45, event('ev_n2_elder_last', 'npc_villager'))],
        [('ember_wolf',), ('horn_beetle',), ('ember_wolf', 'capling'), ('thorn_boar', 'thorn_boar'), ('bandit', 'ember_wolf'), ('pixie', 'horn_beetle'), ('ember_wolf', 'ember_wolf'), ('thorn_boar',),
         ('bandit', 'bandit', 'capling'), ('horn_beetle', 'horn_beetle'), ('pixie', 'pixie'), ('ember_wolf', 'thorn_boar')], boss='thornveil', door='blue')
    add(10, 'wood', (8, 6), ('大火之夜', 'The Night of the Fire'), ('鐘聲。火。這一次，你站在門口。', 'The bell. The fire. This time you stand at the door.'), [],
        [('fire_imp',), ('ember_wolf',), ('fire_imp', 'fire_imp'), ('ember_wolf', 'fire_imp'), ('flame_spirit',), ('ember_wolf', 'ember_wolf'), ('flame_spirit', 'fire_imp'),
         ('fire_imp', 'fire_imp', 'fire_imp'), ('flame_spirit', 'ember_wolf')], boss='fire_night', more={'events': ['ev_n2_boss']}, extra=(blue,))

    # Chapter 3: The Book of the Forgotten
    add(11, 'ice', (9, 7), ('結冰的圖書館', 'The Frozen Library'), ('書架一直排到看不見的地方。每一頁都結了霜。', 'Shelves run out of sight. Every page is covered with frost.'),
        [(0.35, event('ev_n3_name_1')), (0.75, event('ev_n3_drawing'))],
        [('tomebat',), ('ice_slime',), ('tomebat', 'tomebat'), ('ice_slime', 'tomebat'), ('frost_fairy',), ('murkitten',), ('ice_slime', 'ice_slime'), ('frost_fairy', 'tomebat'),
         ('murkitten', 'tomebat'), ('tomebat', 'tomebat', 'tomebat'), ('murkitten', 'murkitten'), ('frost_fairy', 'ice_slime')])
    add(12, 'ice', (9, 7), ('沒有名字的那一頁', 'The Page without a Name'), ('最舊的書放在最深的地方。', 'The oldest book lies in the deepest place.'),
        [(0.35, event('ev_n3_name_2')), (0.8, event('ev_n3_page'))],
        [('frost_wolf',), ('penguin_knight',), ('ice_slime',), ('frost_wolf', 'tomebat'), ('penguin_knight', 'ice_slime'), ('frost_fairy', 'frost_fairy'), ('frost_wolf', 'frost_wolf'), ('penguin_knight', 'penguin_knight'),
         ('ice_slime', 'ice_slime', 'tomebat'), ('frost_wolf', 'ice_slime'), ('frost_fairy',), ('penguin_knight', 'frost_fairy')], boss='glacibear', door='blue')
    add(13, 'castle', (9, 7), ('閱覽室的燈', 'The Lamp in the Reading Room'), ('有人把每一盞燈都點亮了。', 'Somebody has lit every single lamp.'),
        [(0.4, event('ev_n3_bran', 'npc_gatekeeper')), (0.75, event('ev_n3_name_3'))],
        [('bonekit',), ('skeleton',), ('murkitten',), ('bonekit', 'bonekit'), ('skeleton', 'bonekit'), ('murkitten', 'murkitten'), ('skeleton', 'skeleton'), ('tomebat', 'murkitten'),
         ('bonekit', 'bonekit', 'tomebat'), ('skeleton', 'murkitten'), ('skeleton',), ('tomebat', 'tomebat')])
    add(14, 'ice', (9, 7), ('不想被救的人', 'The One Who Would Not Be Saved'), ('小小的腳印停下來了。她在等你。', 'The small footprints stop. She is waiting for you.'),
        [(0.6, event('ev_n3_nia', 'npc_village_girl'))],
        [('blizzard_owl',), ('frost_wolf',), ('penguin_knight',), ('blizzard_owl', 'ice_slime'), ('frost_wolf', 'frost_wolf'), ('penguin_knight', 'frost_fairy'), ('blizzard_owl', 'blizzard_owl'), ('ice_slime', 'ice_slime'),
         ('frost_fairy', 'frost_fairy', 'ice_slime'), ('penguin_knight', 'penguin_knight'), ('frost_wolf', 'blizzard_owl'), ('ice_slime',)], boss='astrowl', door='blue')
    add(15, 'castle', (8, 6), ('沒有臉的隊長', 'The Faceless Captain'), ('一個從來沒有被原諒過的人。', 'A man whom nobody ever forgave.'), [],
        [('skeleton',), ('skull_knight',), ('skeleton', 'skeleton'), ('skull_knight', 'bonekit'), ('murkitten', 'murkitten'), ('skull_knight', 'skeleton'), ('bonekit', 'bonekit', 'bonekit'),
         ('skull_knight', 'skull_knight'), ('skeleton', 'murkitten')], boss='faceless_captain', more={'events': ['ev_n3_boss']}, extra=(blue,))

    # Chapter 4: The Hundred Years
    add(16, 'sand', (9, 7), ('第一年', 'The First Year'), ('沙漏裡的沙，漫過了整座塔。', 'The sand of an hourglass has flooded the whole tower.'),
        [(0.45, event('ev_n4_memory_1')), (0.8, event('ev_n4_camp'))],
        [('kobold',), ('stone_lizard',), ('mummy',), ('kobold', 'kobold'), ('stone_lizard', 'kobold'), ('mummy', 'kobold'), ('geodillo', 'geodillo'), ('stone_lizard', 'stone_lizard'),
         ('kobold', 'kobold', 'geodillo'), ('mummy', 'mummy'), ('geodillo',), ('stone_lizard', 'mummy')])
    add(17, 'sand', (9, 7), ('第三十年', 'The Thirtieth Year'), ('牆上有刻痕，一天一道。', 'Notches on the wall, one for each day.'),
        [(0.5, event('ev_n4_memory_2'))],
        [('mummy',), ('kobold',), ('rock_crab',), ('mummy', 'kobold'), ('rock_crab', 'rock_crab'), ('stone_lizard', 'geodillo'), ('mummy', 'mummy'), ('kobold', 'kobold', 'kobold'),
         ('rock_crab', 'stone_lizard'), ('stone_lizard', 'stone_lizard'), ('geodillo', 'geodillo'), ('mummy', 'rock_crab')], boss='sphinxie', door='blue')
    add(18, 'lava', (9, 7), ('他聽見的聲音', 'What He Heard'), ('門的另一邊，有人在哭。', 'On the other side of the door somebody was crying.'),
        [(0.65, event('ev_n4_truth'))],
        [('fire_imp',), ('magma_slime',), ('salamander',), ('magma_slime', 'fire_imp'), ('ember_wolf', 'ember_wolf'), ('salamander', 'magma_slime'), ('fire_imp', 'fire_imp', 'magma_slime'), ('salamander', 'salamander'),
         ('ember_wolf',), ('magma_slime', 'magma_slime'), ('salamander', 'fire_imp'), ('ember_wolf', 'fire_imp')])
    add(19, 'lava', (9, 7), ('最後一面鏡子', 'The Last Mirror'), ('鏡子裡的人沒有跟著你動。', 'The one in the mirror does not move when you do.'),
        [(0.6, event('ev_n4_mirror'))],
        [('lava_golem',), ('salamander',), ('flame_spirit',), ('lava_golem', 'fire_imp'), ('flame_spirit', 'magma_slime'), ('salamander', 'ember_wolf'), ('lava_golem', 'lava_golem'), ('flame_spirit', 'flame_spirit'),
         ('magma_slime', 'magma_slime', 'fire_imp'), ('salamander', 'salamander'), ('magma_slime',), ('ember_wolf', 'ember_wolf')], boss='cragmaul', door='blue')
    add(20, 'lava', (8, 6), ('年輕的沃卡司', 'Vorkath, Young'), ('他那個時代最強的巫師，心裡沒有一點懷疑。', 'The strongest wizard of his time, without a doubt in his heart.'), [],
        [('dark_mage',), ('lava_golem',), ('dark_mage', 'fire_imp'), ('flame_spirit', 'flame_spirit'), ('lava_golem', 'magma_slime'), ('dark_mage', 'dark_mage'), ('salamander', 'salamander'),
         ('dark_mage', 'flame_spirit'), ('lava_golem', 'lava_golem')], boss='young_vorkath', more={'events': ['ev_n4_boss']}, extra=(blue,))

    # Chapter 5: The Boy in the Star
    add(21, 'crystal', (9, 7), ('第一個晚上', 'The First Evening'), ('這裡的每一面牆，都是你忘記的東西做的。', 'Every wall here is made of something you forgot.'),
        [(0.4, event('ev_n5_evening_1')), (0.8, event('ev_n5_evening_2'))],
        [('gem_slime',), ('crystal_spider',), ('pixie',), ('gem_slime', 'gem_slime'), ('crystal_spider', 'pixie'), ('glow_worm', 'glow_worm'), ('crystal_spider', 'crystal_spider'), ('pixie', 'gem_slime'),
         ('glow_worm',), ('gem_slime', 'gem_slime', 'pixie'), ('crystal_spider', 'glow_worm'), ('pixie', 'pixie')])
    add(22, 'crystal', (9, 7), ('他僅有的朋友', 'His Only Friends'), ('史萊姆、蝙蝠、苔蘚球。牠們排成一排，擋在路上。', 'A slime, a bat, a mossling. They stand in a row and block the way.'),
        [(0.4, event('ev_n5_friends', 'slime'))],
        [('slime',), ('bat',), ('mossling',), ('slime', 'bat'), ('mossling', 'mossling'), ('bat', 'bat'), ('slime', 'slime'), ('mossling', 'bat', 'slime'),
         ('capling', 'mossling'), ('slime', 'capling'), ('bear_cub', 'bear_cub'), ('bat', 'bat', 'mossling')], boss='slime_king', door='blue')
    add(23, 'shadow', (9, 7), ('第十年', 'The Tenth Year'), ('燈一盞一盞熄了。', 'The lamps go out, one after another.'),
        [(0.6, event('ev_n5_evening_3'))],
        [('wraith',), ('shadow_assassin',), ('banshee',), ('wraith', 'wraith'), ('shadow_assassin', 'wraith'), ('banshee', 'wraith'), ('shadow_assassin', 'shadow_assassin'), ('gargoyle',),
         ('banshee', 'banshee'), ('gargoyle', 'wraith'), ('wraith', 'shadow_assassin'), ('gargoyle', 'shadow_assassin')])
    add(24, 'shadow', (10, 7), ('最後一個晚上', 'The Last Evening'), ('村子裡的每一個人，都帶了一樣東西來。', 'Everybody from the village has brought one thing.'),
        [(0.15, event('ev_n5_gift_bread', 'npc_baker')), (0.35, event('ev_n5_gift_drawing', 'npc_village_girl')), (0.5, event('ev_n5_gift_joke', 'npc_peddler')), (0.65, event('ev_n5_gift_spoon', 'npc_nun')), (0.8, event('ev_n5_gift_stew', 'npc_farmer_wife'))],
        [('dark_mage',), ('gargoyle',), ('shadow_assassin',), ('dark_mage', 'wraith'), ('gargoyle', 'gargoyle'), ('banshee', 'shadow_assassin'), ('dark_mage', 'dark_mage'), ('shadow_assassin', 'shadow_assassin'),
         ('banshee', 'banshee'), ('gargoyle', 'dark_mage'), ('wraith', 'wraith', 'wraith'), ('banshee',)], boss='chronoknight', door='blue')
    add(25, 'crystal', (7, 5), ('星星裡的孩子', 'The Boy in the Star'), ('他坐在星星中央，抱著膝蓋。', 'He sits in the middle of the Star, with his arms round his knees.'), [],
        [('gargoyle',), ('dark_mage',), ('banshee', 'banshee'), ('gargoyle', 'gargoyle')], boss='hollow_true', more={'gauntlet': ['the_boy'], 'rounds': False, 'events': ['ev_n5_end']}, extra=(blue, blue))
    return out
