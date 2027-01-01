#!/usr/bin/env python3
"""make_magic.py -- the hero's and the monsters' magic (docs/gameplay/33_MAGIC.md).

Writes, from the tables below:
  assets/data/magic.json      the four elements, their 20 spells, the rules, each spell's show (a special move the
                              hero draws) and its monster move (moves.json form); the game loads it whole.
  assets/data/text.json       the "magic.*" lines (and the two INT effects' labels) in the six languages.
  assets/data/enemies.json    a "magic" line for each monster below: its resistances, its INT, the spells it casts;
                              a caster's "drops" also get the magic potion.
  assets/data/items.json      the magic potion (potion_mp, MP back) and the mana spring (mana_spring, a floor tile that
                              fills the MP each time it is stepped on); assets/data/store.json sells the potion.
  art_raw/sprites/            their two pictures (drawn here); then rebuild the atlas (atlaspack build game.atlasproj).

Run again after a change: it replaces what it wrote before, nothing else. Then python tools/make_text_keys.py.
The names and the looks are the project's own (no other game's spell names).
"""
import json
import math
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, 'assets', 'data')

LANGS = ['zh_TW', 'en', 'zh_CN', 'ja', 'ko', 'es']

# ---- the elements: the sign drawn to cast (gesture.cpp), sky = the spell falls from above, else flies from the caster
ELEMENTS = [
    # id        sign       sky    name (zh_TW, en, zh_CN, ja, ko, es)                     prompt
    ('thunder', 'bolt',    True,  ['雷', 'Thunder', '雷', '雷', '번개', 'Trueno'],
     ['畫出閃電！', 'Draw the lightning bolt!', '画出闪电！', '稲妻を描け！', '번개를 그려라!', '¡Dibuja el rayo!']),
    ('light',   'diamond', True,  ['光', 'Light', '光', '光', '빛', 'Luz'],
     ['畫出菱晶！', 'Draw the diamond!', '画出菱晶！', 'ひし形を描け！', '마름모를 그려라!', '¡Dibuja el rombo!']),
    ('dark',    'moon',    False, ['暗', 'Dark', '暗', '闇', '어둠', 'Oscuridad'],
     ['畫出新月！', 'Draw the crescent moon!', '画出新月！', '三日月を描け！', '초승달을 그려라!', '¡Dibuja la luna creciente!']),
    ('poison',  'snake',   False, ['毒', 'Poison', '毒', '毒', '독', 'Veneno'],
     ['畫出蛇形！', 'Draw the serpent!', '画出蛇形！', '蛇を描け！', '뱀을 그려라!', '¡Dibuja la serpiente!']),
]
SIGN_POINTS = {'bolt': 4, 'diamond': 5, 'moon': 6, 'snake': 4}

SPELL_NAMES = {
    'thunder': [['雷針', 'Spark Needle', '雷针', 'いかずちの針', '번개 바늘', 'Aguja Chispa'],
                ['雷槍', 'Thunder Lance', '雷枪', '雷槍', '뇌창', 'Lanza Trueno'],
                ['鎖雷', 'Chain Storm', '锁雷', '鎖雷', '연쇄 뇌우', 'Tormenta Encadenada'],
                ['天雷鎚', 'Sky Hammer', '天雷锤', '天雷鎚', '천뢰 망치', 'Martillo Celeste'],
                ['萬雷審判', 'Thousand-Bolt Verdict', '万雷审判', '万雷の審判', '만뢰의 심판', 'Veredicto de Mil Rayos']],
    'light':   [['微光彈', 'Glimmer Shot', '微光弹', '微光弾', '미광탄', 'Disparo Tenue'],
                ['光矢', 'Radiant Arrow', '光矢', '光の矢', '빛의 화살', 'Flecha Radiante'],
                ['光環爆', 'Halo Burst', '光环爆', '光輪爆', '광륜 폭발', 'Estallido de Halo'],
                ['日輪槍', 'Sunwheel Lance', '日轮枪', '日輪槍', '일륜창', 'Lanza Solar'],
                ['曙光降臨', 'Dawnfall', '曙光降临', '曙光降臨', '서광 강림', 'Caída del Alba']],
    'dark':    [['暗影彈', 'Shade Bolt', '暗影弹', '影弾', '암영탄', 'Saeta Sombría'],
                ['夜牙', 'Night Fang', '夜牙', '夜牙', '밤의 송곳니', 'Colmillo Nocturno'],
                ['虛空裂隙', 'Void Rift', '虚空裂隙', '虚空の裂け目', '허공 균열', 'Grieta del Vacío'],
                ['深淵之口', 'Abyss Maw', '深渊之口', '深淵の顎', '심연의 아가리', 'Fauces del Abismo'],
                ['日蝕', 'Eclipse', '日蚀', '日蝕', '일식', 'Eclipse']],
    'poison':  [['毒針', 'Venom Needle', '毒针', '毒針', '독침', 'Aguja Venenosa'],
                ['毒霧', 'Toxic Mist', '毒雾', '毒霧', '독안개', 'Niebla Tóxica'],
                ['腐花綻放', 'Blight Bloom', '腐花绽放', '腐花の開花', '부패꽃 개화', 'Flor Marchita'],
                ['瘟蛇', 'Plague Serpent', '瘟蛇', '疫病の蛇', '역병 뱀', 'Serpiente de Plaga'],
                ['瘴氣之海', 'Miasma Sea', '瘴气之海', '瘴気の海', '독기의 바다', 'Mar de Miasma']],
}

# the hero level each spell is learned at (like the old console RPGs: by level, no shop)
LEARN = {'thunder': [2, 8, 14, 22, 32], 'poison': [3, 9, 16, 24, 34], 'light': [4, 11, 18, 27, 38], 'dark': [5, 12, 20, 30, 40]}
HERO_MP = [4, 8, 14, 22, 36]
HERO_POWER = [[12, 18], [28, 38], [40, 55], [90, 120], [130, 170]]
FOE_POWER = [[8, 12], [16, 22], [24, 32], [40, 52], [60, 76]]
FOE_MP = [8, 14, 22, 32, 45]
HITS = [1, 2, 3, 4, 6]
ALL = [False, False, True, False, True]          # levels 3 and 5 strike every monster
ELEMENT_MUL = {'thunder': 1.0, 'light': 0.85, 'dark': 1.05, 'poison': 0.7}   # light weaker (the undead fear it), poison lower + its sickness
POISON = [(4, 4), (5, 5), (5, 6), (6, 7), (7, 8)]   # % of max HP a tick, ticks

WORDS = {
    'magic.button':      ['魔法', 'Magic', '魔法', '魔法', '마법', 'Magia'],
    'magic.title':       ['魔法書', 'Spellbook', '魔法书', '魔法書', '마법서', 'Libro de hechizos'],
    'magic.mp':          ['MP', 'MP', 'MP', 'MP', 'MP', 'MP'],
    'magic.mp_cost':     ['MP {n}', 'MP {n}', 'MP {n}', 'MP {n}', 'MP {n}', 'MP {n}'],
    'magic.learn_at':    ['Lv{n} 學會', 'Learned at Lv{n}', 'Lv{n} 学会', 'Lv{n}で習得', 'Lv{n}에 습득', 'Se aprende en Nv{n}'],
    'magic.not_enough':  ['MP 不足', 'Not enough MP', 'MP 不足', 'MPが足りない', 'MP 부족', 'MP insuficiente'],
    'magic.none':        ['還沒學會魔法', 'No spells learned yet', '还没学会魔法', 'まだ魔法を覚えていない', '아직 배운 마법이 없다', 'Aún no sabes hechizos'],
    'magic.intro_label': ['魔法詠唱！', 'Spell cast!', '魔法咏唱！', '魔法詠唱！', '마법 영창!', '¡Conjuro!'],
    'magic.learned':     ['學會了{name}！', 'Learned {name}!', '学会了{name}！', '{name}を覚えた！', '{name}을(를) 배웠다!', '¡Aprendiste {name}!'],
    'magic.poisoned':    ['中毒', 'Poisoned', '中毒', 'どく', '중독', 'Envenenado'],
    'magic.weak':        ['弱點！', 'Weak!', '弱点！', '弱点！', '약점!', '¡Débil!'],
    'magic.resist':      ['抵抗', 'Resisted', '抵抗', '耐性', '저항', 'Resiste'],
    'magic.immune':      ['無效', 'No effect', '无效', '無効', '무효', 'Sin efecto'],
    'magic.close':       ['返回', 'Back', '返回', '戻る', '돌아가기', 'Volver'],
    'magic.mpRestored':  ['MP 回滿了！', 'MP fully restored!', 'MP 回满了！', 'MPが全回復した！', 'MP가 모두 회복되었다!', '¡MP restaurado!'],
    'magic.spring':      ['魔力泉的光注滿了你的 MP！', 'The mana spring fills your MP!', '魔力泉的光注满了你的 MP！',
                          '魔力の泉がMPを満たした！', '마나의 샘이 MP를 채웠다!', '¡El manantial de maná llena tu MP!'],
    'item.potion_mp.name': ['魔力藥水', 'Mana Potion', '魔力药水', '魔力の薬', '마나 포션', 'Poción de maná'],
    'item.potion_mp.desc': ['恢復 30 MP。', 'Restores 30 MP.', '恢复 30 MP。', 'MPを30回復する。', 'MP를 30 회복한다.', 'Restaura 30 MP.'],
    'item.mana_spring.name': ['魔力泉', 'Mana Spring', '魔力泉', '魔力の泉', '마나의 샘', 'Manantial de maná'],
    'item.mana_spring.desc': ['每次踩上去，MP 回滿。', 'Each step on it fills your MP.', '每次踩上去，MP 回满。',
                              '踏むたびにMPが全回復する。', '밟을 때마다 MP가 가득 찬다.', 'Cada paso sobre él llena tu MP.'],
    'stat.effect.maxmp':      ['最大魔力', 'Max MP', '最大魔力', '最大MP', '최대 MP', 'MP máx.'],
    'stat.effect.magicPower': ['魔法威力 %', 'Spell power %', '魔法威力 %', '魔法威力 %', '마법 위력 %', 'Poder mágico %'],
}

# ---- the monsters: resistance by element (1 = normal, above 1 a weakness, 0 immune), INT (0 here: none given; from 10 it lessens every
# spell, 1% a point, at most 60%), the spells it casts ("chance": its share of its moves, in %)
UNDEAD = {'light': 1.5, 'dark': 0.25, 'poison': 0}
DEMON = {'dark': 0.5, 'light': 1.25}
STONE = {'poison': 0, 'thunder': 1.25}
ICE = {'thunder': 1.5}
PLANT = {'poison': 0.5}
SLIME = {'poison': 0.5}
HOLY = {'light': 0.25, 'dark': 1.25}
MONSTERS = {
    # id: (resist, int, [(spell, chance), ...])
    'slime': (SLIME, 0, []), 'gem_slime': (dict(SLIME, thunder=1.25), 0, []), 'magma_slime': (SLIME, 0, []),
    'ice_slime': (dict(SLIME, thunder=1.5), 0, []),
    'skeleton': (UNDEAD, 0, []), 'wraith': (UNDEAD, 15, []), 'zombie': (UNDEAD, 0, []), 'mummy': (UNDEAD, 0, []),
    'ghoul': (UNDEAD, 0, []), 'bone_archer': (UNDEAD, 0, []), 'skull_knight': (UNDEAD, 10, []),
    'ash_wraith': (UNDEAD, 15, []), 'ice_wraith': (dict(UNDEAD, thunder=1.25), 15, []),
    'ghost_maiden': (UNDEAD, 20, [('magic_dark_1', 25)]), 'banshee': (UNDEAD, 30, [('magic_dark_2', 25)]),
    'lich': (UNDEAD, 40, [('magic_dark_2', 30)]), 'bonekit': (UNDEAD, 10, [('magic_dark_1', 15)]),
    'gravewarden': (UNDEAD, 25, []), 'grimoox': (UNDEAD, 30, [('magic_dark_1', 25)]),
    'grimoox_warden': (UNDEAD, 40, [('magic_dark_2', 30)]), 'hollow_god': (dict(UNDEAD, light=1.25), 55, [('magic_dark_3', 30)]),
    'demon': (DEMON, 15, []), 'fire_imp': (DEMON, 10, []), 'demon_guard': (DEMON, 15, []), 'hellhound': (DEMON, 0, []),
    'gargoyle': (dict(DEMON, poison=0), 10, []), 'shadow_assassin': (DEMON, 15, []), 'dark_knight': (DEMON, 20, []),
    'dark_mage': (DEMON, 45, [('magic_dark_3', 25), ('magic_thunder_2', 20)]),
    'demon_general': (DEMON, 35, [('magic_dark_3', 25)]),
    'demonlord_vorkath': (dict(DEMON, dark=0.25), 50, [('magic_dark_4', 20), ('magic_thunder_4', 15)]),
    'vorkath_king': (dict(DEMON, dark=0.25), 60, [('magic_dark_5', 20), ('magic_thunder_4', 15)]),
    'golem': (STONE, 0, []), 'ore_golem': (STONE, 0, []), 'rock_crab': (STONE, 0, []), 'stone_lizard': (STONE, 0, []),
    'lava_golem': (STONE, 0, []), 'ice_golem': (dict(STONE, thunder=1.5), 0, []), 'cragtortle': (STONE, 0, []),
    'buried_colossus': (STONE, 20, []), 'geodillo': (STONE, 0, []), 'cragmaul': (STONE, 0, []),
    'gearjaw': (dict(STONE, thunder=1.5), 10, [('magic_thunder_1', 20)]),
    'frost_wolf': (ICE, 0, []), 'yeti': (ICE, 0, []), 'penguin_knight': (ICE, 0, []), 'mammoth': (ICE, 0, []),
    'glacibear': (ICE, 0, []), 'bubbloon': (ICE, 0, []),
    'crystal_serpent': (ICE, 20, [('magic_thunder_2', 20)]), 'blizzard_owl': (ICE, 25, [('magic_thunder_2', 25)]),
    'frost_fairy': (dict(ICE, light=0.5), 25, [('magic_light_2', 25)]),
    'mossling': (PLANT, 0, []), 'sprout_imp': (PLANT, 0, []), 'sproutle': (PLANT, 0, []), 'mossbun': (PLANT, 0, []),
    'thornveil': (PLANT, 15, []), 'toadstool': ({'poison': 0.25}, 10, [('magic_poison_1', 25)]),
    'vine_snake': ({'poison': 0.25}, 0, [('magic_poison_1', 20)]), 'capling': ({'poison': 0.25}, 10, [('magic_poison_1', 20)]),
    'fungolem': ({'poison': 0, 'thunder': 1.25}, 10, [('magic_poison_2', 20)]),
    'thicketoad': ({'poison': 0.25}, 10, [('magic_poison_2', 20)]), 'hivebear': ({'poison': 0.5}, 0, [('magic_poison_1', 15)]),
    'pixie': ({'light': 0.5}, 20, [('magic_light_1', 20)]), 'phoenix_chick': ({'light': 0.5, 'poison': 0.5}, 15, []),
    'sanctum_warden': (HOLY, 45, [('magic_light_3', 25)]), 'sphinxie': (HOLY, 35, [('magic_light_2', 25)]),
    'glow_worm': ({'light': 0.5}, 0, [('magic_light_1', 15)]),
    'stormlet': ({'thunder': 0.25}, 15, [('magic_thunder_1', 25)]), 'astrowl': ({'thunder': 0.5}, 30, [('magic_thunder_2', 25)]),
    'chronoknight': ({'thunder': 0.5}, 35, [('magic_thunder_2', 20)]),
    'tomebat': ({'dark': 0.5}, 25, [('magic_dark_1', 25)]), 'murkitten': ({'dark': 0.5, 'light': 1.25}, 10, [('magic_dark_1', 15)]),
    'hexwhisker': ({'dark': 0.5, 'light': 1.25}, 40, [('magic_dark_2', 30)]),
}

# ---- thick hides and slow wits (the owner, 2027-01-01: "some monster is afraid of magic, high def but low int"): INT below 10
# adds 5% to every spell a point (INT 0: x1.5), so the sword's hard monsters are the magician's easy ones. Theirs is written
# even when 0; a monster with no "int" has a plain one (10).
LOW_INT = {
    'thorn_boar': 0, 'horn_beetle': 4, 'rock_crab': 4, 'mole_miner': 5, 'stone_lizard': 3, 'cave_troll': 0,   # F09-F20
    'skeleton': 5, 'mummy': 5, 'salamander': 3, 'lava_golem': 0, 'cinder_beetle': 3, 'fire_drake': 4, 'ore_golem': 0,   # F22-F47
    'ice_golem': 0, 'yeti': 3, 'mammoth': 0, 'chimera': 4, 'minotaur': 0, 'armored_ogre': 0,   # F54-F68
}


def spell_id(el, lv):
    return f'spell_{el}_{lv}'


def show(el, sign, sky, lv):
    """The hero's spell as a special move (special_moves.json form): the sign shown, drawn, then the shared rundown:
    the 1.7 s introduction (only when it landed), then the bolts."""
    pts = SIGN_POINTS[sign]
    hits = HITS[lv - 1]
    gap = 190 if hits <= 2 else 140 if hits <= 4 else 110
    flight = 300 if sky else 380
    after = 1800
    finish = [
        {'at': 0, 'do': 'intro', 'text': 'magic.intro_label', 'ms': 1700, 'when': 'landed'},
        {'at': 0, 'do': 'camera', 'zoom': 1.3 + 0.04 * lv, 'on': 'player', 'ms': 1700, 'move': 'low', 'deg': 12, 'value': 0.85, 'when': 'landed'},
        {'at': 0, 'do': 'clip', 'clip': 'charge', 'speed': 0.8, 'when': 'landed'},
        {'at': 0, 'do': 'fx', 'fx': f'magic_{el}_cast_{lv}', 'on': 'player', 'when': 'landed'},
        {'at': 0, 'do': 'sound', 'fx': f'sfx.magic_{el}_cast', 'when': 'landed'},
        {'at': after, 'do': 'camera', 'zoom': 1.08 + 0.02 * lv, 'on': 'monster', 'ms': 600 + hits * gap + flight, 'when': 'landed'},
        {'at': after, 'do': 'clip', 'clip': 'attack', 'when': 'landed'},
        {'at': after, 'do': 'hits', 'count': hits, 'gapMs': gap, 'projectile': f'magic_{el}_bolt_{lv}', 'impact': f'magic_{el}_hit_{lv}',
         'flightMs': flight, 'extra': max(0, lv - 2), 'when': 'landed'},
        {'at': after + flight, 'do': 'shake', 'value': 2 + 2 * lv, 'ms': 300 + 120 * lv, 'when': 'landed'},
    ]
    if not sky:
        finish[-2]['from'] = 'player'
    if lv == 5:
        end = after + flight + hits * gap
        finish += [
            {'at': end, 'do': 'fx', 'fx': f'magic_{el}_finale', 'on': 'monster', 'when': 'landed'},
            {'at': end, 'do': 'shake', 'value': 13, 'ms': 500, 'when': 'landed'},
            {'at': end, 'do': 'sound', 'fx': 'sfx.explosion', 'when': 'landed'},
        ]
    return {
        '_comment': f'generated by tools/make_magic.py (docs/gameplay/33): {el} level {lv}',
        'name': f'magic.{el}_{lv}',
        'use': 'skill',
        'prompt': f'magic.prompt.{el}',
        'damage': 0,
        'play': {'kind': 'drawShape', 'shape': sign, 'timeMs': 4000 + 250 * (lv - 1), 'size': 220, 'cornerRadius': 46,
                 'minHits': max(2, (pts + 1) // 2), 'around': 'center'},
        'demo': [
            {'at': 0, 'do': 'pathFx', 'shape': sign, 'fx': f'magic_{el}_trail', 'corner': f'magic_{el}_corner', 'ms': 1200},
            {'at': 1300, 'do': 'dim'},
            {'at': 1300, 'do': 'countdown'},
        ],
        'step': [{'do': 'fx', 'fx': f'magic_{el}_step'}, {'do': 'count'}],
        'finish': finish,
    }


def build_magic():
    spells, shows, foe_moves = {}, {}, {}
    for el, sign, sky, _name, _prompt in ELEMENTS:
        for lv in range(1, 6):
            sid = spell_id(el, lv)
            mul = ELEMENT_MUL[el]
            s = {
                'element': el, 'level': lv, 'name': f'magic.{el}_{lv}', 'learnLv': LEARN[el][lv - 1], 'mp': HERO_MP[lv - 1],
                'power': [round(v * mul) for v in HERO_POWER[lv - 1]],
                'foePower': [round(v * mul) for v in FOE_POWER[lv - 1]],
                'all': ALL[lv - 1],
                'show': sid, 'foeMove': f'magic_{el}_{lv}',
                'fx': {'cast': f'magic_{el}_cast_{lv}', 'projectile': f'magic_{el}_bolt_{lv}', 'impact': f'magic_{el}_hit_{lv}',
                       'castSound': f'sfx.magic_{el}_cast', 'hitSound': f'sfx.magic_{el}_hit', 'sky': sky},
            }
            if el == 'poison':
                pct, ticks = POISON[lv - 1]
                s['poison'] = {'pct': pct, 'ticks': ticks}
            spells[sid] = s
            shows[sid] = show(el, sign, sky, lv)
            foe_moves[f'magic_{el}_{lv}'] = {'kind': 'spell', 'chargeMs': 1500 + 300 * lv, 'mp': FOE_MP[lv - 1],
                                            'text': f'magic.{el}_{lv}', 'breakHits': 2 + lv // 2}
    return {
        '_comment': ['The magic (docs/gameplay/33_MAGIC.md). GENERATED by tools/make_magic.py: change the script, not this file.',
                     'hero: max MP = startMaxMp + perLevel x (level - 1) + INT (stats.json maxmp); walking gives mp every steps; a level up fills it.',
                     'intGuard: a monster\'s INT from "from" takes "per" off every spell a point, at most "max"; each point below it adds "lowPer" (it fears magic).',
                     'poison: a tick every tickMs of pct % of max HP (a boss x bossMul, the hero x heroMul).',
                     'spells: power = the hero\'s raw damage [min, max] (INT magicPower % more), foePower = a monster\'s; all = every monster.',
                     'shows: each spell\'s special move (the sign drawn); foeMoves: each spell as a monster move (moves.json form).'],
        'hero': {'startMaxMp': 10, 'perLevel': 3, 'walkRegen': {'steps': 10, 'mp': 1, 'weapons': ['staff', 'wand']}, 'levelUpRefill': True},
        'intGuard': {'from': 10, 'per': 0.01, 'max': 0.6, 'lowPer': 0.05},
        'poison': {'tickMs': 1000, 'bossMul': 0.4, 'heroMul': 0.5},
        'weakAt': 1.2, 'resistAt': 0.6,
        'elements': [{'id': el, 'name': f'magic.el.{el}', 'sign': sign, 'prompt': f'magic.prompt.{el}'} for el, sign, *_ in ELEMENTS],
        'spells': spells,
        'shows': shows,
        'foeMoves': foe_moves,
    }


def text_entries():
    out = {}
    for el, _sign, _sky, name, prompt in ELEMENTS:
        out[f'magic.el.{el}'] = name
        out[f'magic.prompt.{el}'] = prompt
        for lv in range(1, 6):
            out[f'magic.{el}_{lv}'] = SPELL_NAMES[el][lv - 1]
    out.update(WORDS)
    return out


GEN_KEY = re.compile(r'^    "(magic\.[^"]*|stat\.effect\.(maxmp|magicPower)|item\.(potion_mp|mana_spring)\.(name|desc))": \{$')


def write_text():
    path = os.path.join(DATA, 'text.json')
    with open(path, encoding='utf-8', newline='') as fh:
        raw = fh.read()
    nl = '\r\n' if '\r\n' in raw else '\n'
    lines = raw.split(nl)
    kept, skip = [], False
    for ln in lines:
        if skip:
            if re.match(r'^    \},?$', ln):
                skip = False
            continue
        if GEN_KEY.match(ln):
            skip = True
            continue
        kept.append(ln)
    # the end of "strings": the line "  }" after the last entry
    end = max(i for i, ln in enumerate(kept) if ln == '  }')
    last = end - 1
    while kept[last].strip() == '':
        last -= 1
    if kept[last] == '    }':
        kept[last] = '    },'
    block = []
    entries = list(text_entries().items())
    for n, (key, vals) in enumerate(entries):
        block.append(f'    {json.dumps(key, ensure_ascii=False)}: {{')
        for i, lang in enumerate(LANGS):
            block.append(f'      "{lang}": {json.dumps(vals[i], ensure_ascii=False)}' + (',' if i < len(LANGS) - 1 else ''))
        block.append('    }' + (',' if n < len(entries) - 1 else ''))
    kept[last + 1:last + 1] = block
    out = nl.join(kept)
    json.loads(out)
    with open(path, 'w', encoding='utf-8', newline='') as fh:
        fh.write(out)
    return len(entries)


# ---- the MP items (Q181, docs/gameplay/33 §2): a potion that gives MP back, a spring tile that fills it
POTION_MP_DROP = 0.15   # a caster's (a monster with spells) chance to drop the potion
ITEMS = {
    'potion_mp': {'type': 'consumable', 'sprite': 'potion_mp.png', 'name': 'item.potion_mp.name', 'desc': 'item.potion_mp.desc',
                  'stats': {'mp': 30}, 'price': 5, 'important': False},
    'mana_spring': {'type': 'spring', 'sprite': 'mana_spring.png', 'name': 'item.mana_spring.name', 'desc': 'item.mana_spring.desc',
                    'stats': {'mp': 9999}, 'important': False},
}


def write_items():
    """Puts ITEMS after potion_blue in items.json, as text (the file keeps its own layout); the old ones first go."""
    path = os.path.join(DATA, 'items.json')
    with open(path, encoding='utf-8', newline='') as fh:
        raw = fh.read()
    nl = '\r\n' if '\r\n' in raw else '\n'
    lines = raw.split(nl)
    for iid in ITEMS:   # drop a block written before: '  "<id>": {' to its '  },' / '  }'
        head = f'  {json.dumps(iid)}: {{'
        if head in lines:
            i = lines.index(head)
            j = next(k for k in range(i, len(lines)) if lines[k] in ('  },', '  }'))
            if lines[j] == '  }':   # it was the last: the one before loses its comma
                lines[i - 1] = lines[i - 1].rstrip(',')
            del lines[i:j + 1]
    i = lines.index('  "potion_blue": {')
    at = next(k for k in range(i, len(lines)) if lines[k] == '  },')
    block = []
    for iid, rec in ITEMS.items():
        body = json.dumps({iid: rec}, ensure_ascii=False, indent=2).split('\n')[1:-1]
        body[-1] += ','
        block += body
    lines[at + 1:at + 1] = block
    out = nl.join(lines)
    data = json.loads(out)
    assert all(data[k] == v for k, v in ITEMS.items())
    with open(path, 'w', encoding='utf-8', newline='') as fh:
        fh.write(out)


def write_store():
    path = os.path.join(DATA, 'store.json')
    with open(path, encoding='utf-8', newline='') as fh:
        raw = fh.read()
    data = json.loads(raw)
    items = [e for e in data['items'] if e.get('item') != 'potion_mp']
    at = next((n + 1 for n, e in enumerate(items) if e.get('item') == 'potion_red'), 0)
    items.insert(at, {'item': 'potion_mp', 'growth': 2})
    data['items'] = items
    out = json.dumps(data, ensure_ascii=False, indent=2) + ('\n' if raw.endswith('\n') else '')
    with open(path, 'w', encoding='utf-8', newline='') as fh:
        fh.write(out.replace('\n', '\r\n') if '\r\n' in raw else out)


def draw_sprites():
    """potion_mp: potion_blue turned violet; mana_spring: a stone basin of glowing water, drawn pixel by pixel."""
    from PIL import Image
    import colorsys
    sprites = os.path.join(ROOT, 'art_raw', 'sprites')
    src = Image.open(os.path.join(sprites, 'potion_blue.png')).convert('RGBA')
    out = Image.new('RGBA', src.size)
    for y in range(src.height):
        for x in range(src.width):
            r, g, b, a = src.getpixel((x, y))
            h, l, sat = colorsys.rgb_to_hls(r / 255, g / 255, b / 255)
            if sat > 0.25 and 0.5 < h < 0.75:   # the blue of the drink: to violet
                h = 0.78
            r2, g2, b2 = colorsys.hls_to_rgb(h, l, sat)
            out.putpixel((x, y), (round(r2 * 255), round(g2 * 255), round(b2 * 255), a))
    out.save(os.path.join(sprites, 'potion_mp.png'))
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    px = im.load()
    for y in range(32):
        for x in range(32):
            dx, dy = (x - 15.5) / 14.0, (y - 21.0) / 8.0   # the basin: an ellipse
            d = dx * dx + dy * dy
            if d <= 1.0:
                inner = ((x - 15.5) / 11.0) ** 2 + ((y - 20.0) / 5.5) ** 2
                if inner <= 1.0:   # the water: light in the middle
                    t = 1.0 - inner
                    px[x, y] = (round(70 + 120 * t), round(120 + 120 * t), 255, 255)
                else:              # the stone rim, darker below
                    shade = 150 if y < 21 else 110
                    px[x, y] = (shade, shade - 6, shade + 10, 255)
    for y in range(3, 20):         # the rising glow over it
        w = max(0, 3 - abs(y - 11) // 4)
        for x in range(15 - w, 17 + w):
            a = round(220 * (1 - abs(y - 11) / 10))
            if 0 <= x < 32 and a > 0:
                px[x, y] = (190, 225, 255, a)
    for (x, y) in [(9, 8), (22, 6), (12, 3), (20, 13), (7, 14), (25, 11)]:   # sparks
        px[x, y] = (230, 245, 255, 255)
    im.save(os.path.join(sprites, 'mana_spring.png'))


def write_enemies():
    path = os.path.join(DATA, 'enemies.json')
    with open(path, encoding='utf-8', newline='') as fh:
        raw = fh.read()
    nl = '\r\n' if '\r\n' in raw else '\n'
    lines = raw.split(nl)   # (only the monsters below are touched: the others' "magic" is written by hand)
    data = json.loads(raw)
    missing = [m for m in MONSTERS if m not in data]
    if missing:
        sys.exit('make_magic: no such monster in enemies.json: ' + ', '.join(missing))
    done = 0
    for mid in list(MONSTERS) + [m for m in LOW_INT if m not in MONSTERS]:
        resist, intel, spells = MONSTERS.get(mid, ({}, 0, []))
        start = lines.index(f'  {json.dumps(mid)}: {{')
        m = {}
        if resist:
            m['resist'] = resist
        if mid in LOW_INT:
            m['int'] = LOW_INT[mid]
        elif intel:
            m['int'] = intel
        if spells:
            m['spells'] = [{'id': s, 'chance': c} for s, c in spells]
        if data[mid].get('magic') == m:
            done += 1
            continue
        for i in range(start + 1, len(lines)):   # its old one, on one line or several
            if lines[i].startswith('  }'):
                break
            if lines[i].startswith('    "magic": '):
                end = i
                while True:
                    try:
                        json.loads('\n'.join(lines[i:end + 1])[len('    "magic": '):].rstrip(','))
                        break
                    except json.JSONDecodeError:
                        end += 1
                del lines[i:end + 1]
                break
        at = None
        for i in range(start + 1, len(lines)):
            if lines[i].startswith('  }'):
                break
            if lines[i].startswith('    "sprite": ') or (at is None and lines[i].startswith('    "name": ')):
                at = i
        if at is None:
            sys.exit(f'make_magic: {mid} has no "name" or "sprite" line')
        lines.insert(at + 1, '    "magic": ' + json.dumps(m, ensure_ascii=False) + ',')
        for i in range(start + 1, len(lines)):   # its drops: a caster also drops the magic potion
            if lines[i].startswith('  }'):
                break
            if lines[i].startswith('    "drops": '):
                end = i   # one line, or a list over several (kept so: indent 2 under the field)
                while True:
                    text = '\n'.join(lines[i:end + 1])[len('    "drops": '):]
                    try:
                        drops = json.loads(text.rstrip(','))
                        break
                    except json.JSONDecodeError:
                        end += 1
                comma = text.endswith(',')
                drops = [d for d in drops if d.get('item') != 'potion_mp']
                if spells:
                    drops.append({'item': 'potion_mp', 'chance': POTION_MP_DROP})
                body = json.dumps(drops, ensure_ascii=False, indent=2 if end > i else None).replace('\n', '\n    ')
                lines[i:end + 1] = ('    "drops": ' + body + (',' if comma else '')).split('\n')
                break
        done += 1
    out = nl.join(lines)
    json.loads(out)
    with open(path, 'w', encoding='utf-8', newline='') as fh:
        fh.write(out)
    return done


def main():
    magic = build_magic()
    path = os.path.join(DATA, 'magic.json')
    with open(path, 'w', encoding='utf-8', newline='') as fh:
        fh.write(json.dumps(magic, ensure_ascii=False, indent=2).replace('\n', '\r\n') + '\r\n')
    n_text = write_text()
    n_mon = write_enemies()
    write_items()
    write_store()
    draw_sprites()
    print(f'make_magic: {len(magic["spells"])} spells -> {os.path.relpath(path, ROOT)}; {n_text} text lines; {n_mon} monsters given magic')


if __name__ == '__main__':
    main()
