"""ultimates.py -- every boss's ultimate (docs/gameplay/56_BOSS_ULTIMATES.md), one row each: the one table its animation
(tools/model3d/ultimate_poses.py), its effects (make_ultimate_fx.py) and its data (this file) are made from.

    python tools/battle3d/ultimates.py          writes assets/data/boss_ultimates.json "ultimates"; its "cameras" stay as they are

A row: the move (moves.json), its gather and its blow (ultimate_poses.py), its camera (boss_ultimates.json "cameras"; '-' before it: from the
other side), what strikes (make_ultimate_fx.py), two colours, the sign on the ground, what flies, the sounds as it gathers and as it strikes,
how far it goes to the hero (metres).
"""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'assets', 'data', 'boss_ultimates.json')

GOLD, AMBER, FIRE, RED, BLOOD = (1, .82, .3), (1, .6, .15), (1, .42, .1), (1, .18, .12), (.75, .05, .12)
LEAF, MOSS, ACID, TEAL, ICE = (.55, 1, .3), (.3, .7, .25), (.75, 1, .2), (.25, 1, .85), (.6, .92, 1)
SKY, BLUE, VIOLET, PINK, WHITE = (.45, .75, 1), (.25, .45, 1), (.7, .35, 1), (1, .5, .8), (1, 1, 1)
SAND, STONE, IRON, GREY, NIGHT = (1, .8, .5), (.7, .6, .5), (.8, .85, .95), (.6, .6, .7), (.35, .25, .75)

#  move                    gather      blow         camera       strikes     colours       ground     flies      gathering              striking           step
ROWS = [
    ('ult_golem',              'pound',    'slam',      'creep',     'pillar',   STONE, AMBER, 'rune',    'square',  'sfx.roar_stone',       'sfx.hammer_quake',      0),
    ('ult_demonlord',          'rise',     'clap',      'crane',     'vortex',   RED, VIOLET,  'eye',     'flame',   'sfx.magic_dark_cast',  'sfx.explosion',         0),
    ('ult_hivebear',           'chest',    'fling',     'orbit',     'swarm',    GOLD, AMBER,  'hex',     'bee',     'sfx.roar_bug',         'sfx.hit_flesh_3',       0),
    ('ult_fungolem',           'swell',    'burst',     'pullback',  'cloud',    ACID, PINK,   'flower',  'spore',   'sfx.magic_poison_cast', 'sfx.magic_poison_hit', 0),
    ('ult_cragtortle',         'curl',     'whirl',     'skim',      'shards',   TEAL, SKY,    'hex',     'shard',   'sfx.roar_stone',       'sfx.hit_crystal_3',     2.2),
    ('ult_buried_colossus',    'dig',      'heave',     'below',     'pillar',   AMBER, STONE, 'sun',     'square',  'sfx.hammer_quake',     'sfx.explosion',         0),
    ('ult_grimoox',            'read',     'point',     'whip',      'pages',    VIOLET, GOLD, 'rune',    'page',    'sfx.magic_cast',       'sfx.magic_light_hit',   0),
    ('ult_grimoox_warden',     'read',     'charge',    'skim',      'beam',     BLUE, GOLD,   'star',    'page',    'sfx.magic_light_cast', 'sfx.battle_ultimate',   2.6),
    ('ult_gravewarden',        'torch',    'reap',      'creep',     'skulls',   TEAL, GREY,   'skull',   'skull',   'sfx.roar_ghost',       'sfx.hit_bone_3',        1.6),
    ('ult_hearthound',         'coil',     'leap',      'chase',     'pillar',   FIRE, GOLD,   'sun',     'flame',   'sfx.roar_beast',       'sfx.explosion',         2.6),
    ('ult_sphinxie',           'riddle',   'point',     'hero_eye',  'beam',     GOLD, TEAL,   'eye',     'star',    'sfx.magic_light_cast', 'sfx.magic_light_hit',   0),
    ('ult_glacibear',          'breath',   'claws',     'orbit',     'shards',   ICE, WHITE,   'snow',    'snow',    'sfx.roar_beast',       'sfx.hit_crystal_2',     1.8),
    ('ult_astrowl',            'wings',    'call_down', 'skyfall',   'stars',    SKY, GOLD,    'chart',   'star',    'sfx.wand_cast',        'sfx.comet_fall',        0),
    ('ult_chronoknight',       'clock',    'thrust',    'spiral',    'clock',    GOLD, IRON,   'clock',   'gear',    'sfx.combo_ready',      'sfx.battle_break',      2.4),
    ('ult_grey_mask',          'bow',      'vanish',    'whip',      'cuts',     GREY, WHITE,  'mask',    'mask',    'sfx.wand_vanish',      'sfx.sword_slash',       2.8),
    ('ult_slime_king',         'squash',   'flop',      'dive',      'splash',   LEAF, TEAL,   'crown',   'dot',     'sfx.roar_jelly',       'sfx.hit_jelly_3',       2.4),
    ('ult_bat_matron',         'wrap',     'wings_out', 'behind',    'swarm',    BLOOD, VIOLET, 'moon',   'bat',     'sfx.roar_demon',       'sfx.magic_dark_hit',    0),
    ('ult_skeleton_scholar',   'lecture',  'snap',      'pullback',  'skulls',   SAND, TEAL,   'rune',    'page',    'sfx.hit_bone_1',       'sfx.hit_bone_3',        0),
    ('ult_wraith_choir',       'conduct',  'burst',     'spiral',    'notes',    SKY, PINK,    'note',    'note',    'sfx.roar_ghost',       'sfx.hit_ghost_3',       0),
    ('ult_twin_golem',         'weigh',    'clap',      'between',   'shards',   FIRE, ICE,    'twin',    'shard',   'sfx.roar_stone',       'sfx.hit_stone_3',       1.2),
    ('ult_traitor_captain',    'salute',   'cross',     'chase',     'cuts',     RED, IRON,    'cross',   'spark',   'sfx.roar_human',       'sfx.sword_slash',       2.6),
    ('ult_bell_warden',        'toll',     'swing',     'crane',     'rings',    GOLD, WHITE,  'bell',    'note',    'sfx.hit_metal_1',      'sfx.hit_metal_3',       1.6),
    ('ult_inner_qingxiao',     'draw',     'flash',     'duel',      'cuts',     BLUE, WHITE,  'moon',    'petal',   'sfx.ult_shadow_dance', 'sfx.ult_moon_ring',     3.0),
    ('ult_masked_cutpurse',    'juggle',   'toss',      '-whip',     'cards',    PINK, GOLD,   'mask',    'coin',    'sfx.wand_hint',        'sfx.get_item',          0),
    ('ult_dune_seer',          'sway',     'sweep',     'between',   'vortex',   SAND, GOLD,   'eye',     'dot',     'sfx.roar_ghost',       'sfx.magic_poison_hit',  0),
    ('ult_night_mirage',       'split',    'double',    'duel',      'cuts',     NIGHT, SKY,   'moon',    'star',    'sfx.magic_dark_cast',  'sfx.ult_shadow_dance',  2.8),
    ('ult_tithemaw',           'gape',     'bite',      'chase',     'bite',     GOLD, BLOOD,  'mouth',   'coin',    'sfx.roar_beast',       'sfx.monster_impact',    2.8),
    ('ult_rustjaw',            'crank',    'piston',    'below',     'gears',    AMBER, IRON,  'gear',    'gear',    'sfx.roar_machine',     'sfx.hit_metal_3',       2.0),
    ('ult_usurper_maul',       'crown',    'leap',      'dive',      'rocks',    GOLD, STONE,  'crown',   'square',  'sfx.roar_beast',       'sfx.hammer_quake',      2.6),
    ('ult_young_vorkath',      'duel_bow', 'call_down', 'hero_eye',  'bolts',    GOLD, SKY,    'star',    'spark',   'sfx.magic_thunder_cast', 'sfx.magic_thunder_hit', 0),
    ('ult_hollow_true',        'cradle',   'burst',     'void',      'vortex',   PINK, NIGHT,  'eye',     'petal',   'sfx.roar_ghost',       'sfx.magic_dark_hit',    0),
    # the chapter bosses' own attacks, as they were named, and what they learn in their second phase
    ('gearjaw_barrage',        'crank',    'fling',     'skim',      'bolts',    IRON, FIRE,   'gear',    'spark',   'sfx.roar_machine',     'sfx.hit_metal_2',       0),
    ('gearjaw_overheat',       'swell',    'piston',    'creep',     'pillar',   FIRE, RED,    'gear',    'flame',   'sfx.roar_machine',     'sfx.explosion',         1.4),
    ('thornveil_bramble',      'bow',      'thrust',    'duel',      'thorns',   LEAF, MOSS,   'flower',  'leaf',    'sfx.hit_wood_1',       'sfx.hit_wood_3',        2.6),
    ('thornveil_cage',         'dig',      'sweep',     '-orbit',    'thorns',   ACID, BLOOD,  'flower',  'petal',   'sfx.hit_wood_2',       'sfx.hit_wood_3',        0),
    ('hexwhisker_masque',      'juggle',   'vanish',    'spiral',    'masks',    VIOLET, PINK, 'mask',    'mask',    'sfx.wand_cast',        'sfx.magic_dark_hit',    2.4),
    ('hexwhisker_mirror',      'split',    'snap',      'between',   'shards',   PINK, SKY,    'twin',    'shard',   'sfx.wand_vanish',      'sfx.hit_crystal_3',     0),
    ('cragmaul_quake',         'chest',    'slam',      'dive',      'rocks',    STONE, AMBER, 'rune',    'square',  'sfx.roar_stone',       'sfx.hammer_quake',      1.2),
    ('cragmaul_rockfall',      'pound',    'heave',     'skyfall',   'rocks',    SAND, STONE,  'cross',   'square',  'sfx.hit_stone_2',      'sfx.explosion',         0),
    ('hoardmaw_avalanche',     'gape',     'heave',     'below',     'coins',    GOLD, AMBER,  'coin',    'coin',    'sfx.roar_beast',       'sfx.get_item',          0),
    ('hoardmaw_goldrain',      'squash',   'toss',      'skyfall',   'coins',    GOLD, WHITE,  'crown',   'coin',    'sfx.get_item',         'sfx.monster_impact',    0),
    ('sanctum_judgement',      'pray',     'call_down', 'crane',     'beam',     SKY, WHITE,   'chart',   'feather', 'sfx.magic_light_cast', 'sfx.magic_light_hit',   0),
    ('sanctum_starfall',       'rise',     'call_down', '-skyfall',  'stars',    WHITE, SKY,   'star',    'feather', 'sfx.ult_star_piercer', 'sfx.comet_fall',        0),
    ('vorkath_decree',         'throne',   'point',     'behind',    'pillar',   RED, GOLD,    'crown',   'flame',   'sfx.roar_demon',       'sfx.explosion',         0),
    ('vorkath_cataclysm',      'weigh',    'burst',     'spiral',    'elements', FIRE, SKY,    'star',    'star',    'sfx.ult_star_seal',    'sfx.explosion',         0),
    ('hollow_silence',         'pray',     'snap',      'void',      'collapse', NIGHT, WHITE, 'eye',     'feather', 'sfx.heartbeat',        'sfx.magic_dark_hit',    0),
    ('hollow_devour',          'wrap',     'bite',      'behind',    'collapse', VIOLET, BLOOD, 'mouth',  'skull',   'sfx.roar_ghost',       'sfx.monster_impact',    2.0),
    ('hollow_end',             'rise',     'heave',     '-void',     'collapse', RED, NIGHT,   'chart',   'star',    'sfx.heartbeat',        'sfx.explosion',         0),
    ('fire_night_wall',        'sway',     'fling',     'pullback',  'wall',     FIRE, GOLD,   'sun',     'flame',   'sfx.magic_cast',       'sfx.explosion',         0),
    ('fire_night_bell',        'toll',     'clap',      'creep',     'rings',    FIRE, RED,    'bell',    'flame',   'sfx.hit_metal_1',      'sfx.explosion',         0),
    ('faceless_verdict',       'salute',   'reap',      'duel',      'cuts',     IRON, SKY,    'cross',   'spark',   'sfx.roar_human',       'sfx.sword_slash',       2.4),
    ('faceless_too_late',      'clock',    'charge',    'chase',     'clock',    SKY, GREY,    'clock',   'spark',   'sfx.heartbeat',        'sfx.battle_break',      3.0),
    # the boy fights with the hero's body and clips
    ('boy_last_time',          None,       'attack_big', 'hero_eye', 'cuts',     SKY, WHITE,   'moon',    'star',    'sfx.magic_light_cast', 'sfx.sword_slash',       0),
    ('boy_alone',              None,       'attack_big', 'void',     'stars',    WHITE, BLUE,  'star',    'star',    'sfx.heartbeat',        'sfx.comet_fall',        0),
]
HIT_MS, MS = 2600, 3400
FIELDS = ('move', 'gather', 'blow', 'camera', 'strike', 'low', 'high', 'sign', 'flies', 'gather_sound', 'strike_sound', 'step')
TABLE = [dict(zip(FIELDS, r)) for r in ROWS]
SKY_STRIKES = ('stars', 'rocks', 'coins', 'bolts')        # fall on him from above
WAY_STRIKES = ('beam', 'wall', 'thorns', 'swarm', 'pages', 'gears', 'skulls', 'notes', 'cards', 'masks', 'shards', 'rings')   # go from it to him

# how the hero dodges it (docs/gameplay/57_DODGE_GAMES.md): one row each, by what it is
#   ('mash', taps, ms)          a crushing blow: tap fast, a shield fills
#   ('draw', [signs], ms)       a spell: trace its signs (gesture.h f_ShapeCorners)
#   ('hide', waves, ms a wave)  magic thrown from afar: run behind a rock before each wave; the last is the ultimate itself
DODGES = {
    'ult_golem': ('mash', 45, 7000), 'ult_demonlord': ('draw', ['pentagram', 'triangle'], 9500), 'ult_hivebear': ('hide', 3, 1350), 'ult_fungolem': ('hide', 3, 1350),
    'ult_cragtortle': ('mash', 45, 7000), 'ult_buried_colossus': ('mash', 51, 7500), 'ult_grimoox': ('draw', ['pentagram'], 7500), 'ult_grimoox_warden': ('draw', ['diamond', 'pentagram'], 9500),
    'ult_gravewarden': ('hide', 3, 1300), 'ult_hearthound': ('mash', 45, 7000), 'ult_sphinxie': ('draw', ['triangle', 'square', 'diamond'], 9500), 'ult_glacibear': ('mash', 48, 7000),
    'ult_astrowl': ('draw', ['pentagram'], 7000), 'ult_chronoknight': ('draw', ['circle', 'bolt'], 9000), 'ult_grey_mask': ('hide', 3, 1250), 'ult_slime_king': ('mash', 45, 7000),
    'ult_bat_matron': ('hide', 3, 1250), 'ult_skeleton_scholar': ('draw', ['triangle', 'pentagram'], 9500), 'ult_wraith_choir': ('draw', ['moon', 'snake'], 9000), 'ult_twin_golem': ('mash', 51, 7500),
    'ult_traitor_captain': ('mash', 48, 7000), 'ult_bell_warden': ('hide', 3, 1250), 'ult_inner_qingxiao': ('draw', ['hexagram'], 8500), 'ult_masked_cutpurse': ('hide', 3, 1350),
    'ult_dune_seer': ('hide', 3, 1300), 'ult_night_mirage': ('draw', ['moon', 'bolt'], 8500), 'ult_tithemaw': ('mash', 48, 7000), 'ult_rustjaw': ('mash', 45, 7000),
    'ult_usurper_maul': ('mash', 51, 7500), 'ult_young_vorkath': ('hide', 3, 1200), 'ult_hollow_true': ('draw', ['hexagram', 'pentagram'], 11500),
    'gearjaw_barrage': ('hide', 3, 1350), 'gearjaw_overheat': ('mash', 45, 7000), 'thornveil_bramble': ('mash', 45, 7000), 'thornveil_cage': ('draw', ['square', 'diamond'], 8500),
    'hexwhisker_masque': ('hide', 3, 1300), 'hexwhisker_mirror': ('draw', ['pentagram'], 7000), 'cragmaul_quake': ('mash', 48, 7000), 'cragmaul_rockfall': ('hide', 3, 1250),
    'hoardmaw_avalanche': ('mash', 48, 7000), 'hoardmaw_goldrain': ('hide', 3, 1250), 'sanctum_judgement': ('hide', 3, 1200), 'sanctum_starfall': ('draw', ['pentagram', 'pentagram'], 10500),
    'vorkath_decree': ('hide', 3, 1200), 'vorkath_cataclysm': ('draw', ['bolt', 'diamond', 'pentagram'], 11500), 'hollow_silence': ('draw', ['circle', 'pentagram'], 10500),
    'hollow_devour': ('mash', 54, 7500), 'hollow_end': ('hide', 3, 1150), 'fire_night_wall': ('hide', 3, 1300), 'fire_night_bell': ('mash', 48, 7000),
    'faceless_verdict': ('mash', 51, 7000), 'faceless_too_late': ('draw', ['circle', 'hexagram'], 11000), 'boy_last_time': ('draw', ['moon', 'pentagram'], 9500), 'boy_alone': ('hide', 3, 1200),
}


def dodge(move):
    kind, n, ms = DODGES[move]
    return {'kind': kind, 'taps': n, 'ms': ms} if kind == 'mash' else {'kind': kind, 'shapes': n, 'ms': ms} if kind == 'draw' else {'kind': kind, 'waves': n, 'waveMs': ms}


def clip(row):
    return row['move'] if row['move'].startswith('ult_') else 'ult_' + row['move']


def row_json(r):
    name = clip(r)
    fx = [{'fx': name + '_sign', 'at': 120, 'where': 'foe', 'flat': True}, {'fx': name + '_gather', 'at': 200, 'where': 'foe', 'up': 0.45}]
    if r['strike'] in WAY_STRIKES:
        fx.append({'fx': name + '_way', 'at': 2120, 'where': 'way', 'count': 6, 'overMs': 480, 'up': 0.1 if r['strike'] in ('wall', 'thorns') else 0.35})
    elif r['strike'] in SKY_STRIKES:
        fx.append({'fx': name + '_way', 'at': 2050, 'where': 'sky'})
    fx += [{'fx': name + '_mark', 'at': 1900, 'where': 'hero', 'flat': True, 'scale': 0.7}, {'fx': name + '_hit', 'at': HIT_MS, 'where': 'hero', 'up': 0.4}]
    out = {'clip': name if r['gather'] else r['blow'], 'dodge': dodge(r['move']), 'camera': r['camera'].lstrip('-'), 'light': [round(c, 2) for c in r['low']], 'fx': fx,
           'sounds': [{'sound': r['gather_sound'], 'at': 350}, {'sound': r['strike_sound'], 'at': HIT_MS}]}
    if r['camera'].startswith('-'):
        out['mirror'] = True
    return out


def main():
    with open(OUT, encoding='utf-8') as f:
        data = json.load(f)
    data['ultimates'] = {r['move']: row_json(r) for r in TABLE}
    head = json.dumps({k: v for k, v in data.items() if k not in ('cameras', 'ultimates')}, ensure_ascii=False, indent=2)[:-2]
    lines = [head + ',\n  "cameras": {\n' + ',\n'.join('    %s: [\n%s\n    ]' % (json.dumps(n), ',\n'.join('      ' + json.dumps(s) for s in shots)) for n, shots in data['cameras'].items()) + '\n  },']
    lines.append('  "ultimates": {\n' + ',\n'.join('    %s: %s' % (json.dumps(k), json.dumps(v, ensure_ascii=False)) for k, v in data['ultimates'].items()) + '\n  }\n}\n')
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines))
    pairs = [(r['gather'], r['blow']) for r in TABLE if r['gather']]
    assert len(set(pairs)) == len(pairs), [p for p in pairs if pairs.count(p) > 1]
    print('boss_ultimates.json: %d ultimates, %d cameras' % (len(TABLE), len(data['cameras'])))


if __name__ == '__main__':
    main()
