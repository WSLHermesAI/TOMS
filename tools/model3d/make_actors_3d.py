#!/usr/bin/env python3
"""make_actors_3d.py -- the 3D fighters, each part in its own file (docs/engine/29_3D_HERO.md).

    python tools/model3d/make_actors_3d.py [hero] [leo] [thicketoad] [folk] [baker] [village_boy] [blacksmith] [mira] [boss] [gearjaw] ...   (all without a name)

Reads the skeleton models and the weapons in Build/art_out/models/ (make_model.py, lighten.py and UniRig made them) and the key poses
in hero_poses.py, toad_poses.py, folk_poses.py and boss_poses.py. Writes assets/media/actors3d/:

    hero_battle.glb, hero_walk.glb, thicketoad.glb      a model: its skin and skeleton, no clips
    hero_sword_clips.glb, ... thicketoad_clips.glb      the clips of one weapon: a skeleton, no skin
    folk_clips.glb, folk_<person>.glb                   the clips all the town's people share, and each one's model
    boss_clips.glb, boss_<name>.glb, boss_<thing>.glb   the same for the bosses, and what some of them hold
    mon_<name>.glb                                      a common monster, very few triangles; it plays the bosses' clips
    weapon_<name>.glb, arrow.glb                        a weapon alone; weapon_bow_clips.glb moves the bow's string

What goes with what, when an effect plays and how the arrow flies is data: assets/data/actors3d.json (the actor editor writes it).
Runs Blender without a window.
"""
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from threading import Lock

from lighten import blender
from make_metal import LOOKS
from match_colours import match
from monster_designs import CONCEPTS as PAINTED, DESIGNS

ROOT = Path(__file__).resolve().parents[2]
MODELS = ROOT / 'Build' / 'art_out' / 'models'
OUT = ROOT / 'assets' / 'media' / 'actors3d'
# UniRig's names for the hero's skeleton
HERO_BONES = {'hips': 'bone_0', 'spine': ['bone_1', 'bone_2', 'bone_3'], 'neck': 'bone_4', 'head': 'bone_5',
              'arm_l': ['bone_6', 'bone_7', 'bone_8', 'bone_9'], 'arm_r': ['bone_13', 'bone_14', 'bone_15', 'bone_16'],
              'leg_l': ['bone_20', 'bone_21', 'bone_22'], 'leg_r': ['bone_24', 'bone_25', 'bone_26']}
ACTORS = {
    'hero': {
        'model': str(MODELS / 'hero_v2_rigged.glb'),   # (the others keep hero_boy: their clips are made for its skeleton)
        'poses': 'hero_poses',
        # the battle's and the town's cameras are near: every triangle. The stage's is far above him: fewer, and a bigger head
        'models': {'hero_battle': None, 'hero_walk': {'triangles': 10000, 'texture': 1024, 'head': 1.22}},
        'clips': 'hero_%s_clips',
        'bones': HERO_BONES,
        'fist': [0.293, -0.070, 0.546],   # the middle of the left fist at rest
        'sockets': {'aim': ['bone_3', [0, -0.08, 0.62]], 'head_top': ['bone_5', [0, 0, 0.98]]},
        'splay': 14,                      # how far the feet point outward in the picture
        # clips made from text (motion.py says what each number is)
        'motions': {'sword': {
            'attack': {'motion': 'hero_slash', 'seconds': 0.75, 'times': [[0, 30], [0.18, 40.5], [0.34, 44], [0.75, 45]], 'back': 0.32,
                       'turn': 0, 'anchor': 40, 'hips': [0.08, 0]},
            'hurt': {'motion': 'hero_hit', 'seconds': 0.7, 'times': [[0, 19], [0.12, 27], [0.35, 37], [0.7, 48]], 'start': 0.1, 'back': 0.34,
                     'turn': 0, 'anchor': 19, 'hips': [0, 0], 'stay': 0.75, 'arms': 0.45},
        }},
        # tip: the model's direction to the weapon's upper end; side: its wide side, or the bow's string side
        'weapons': {
            'sword': {'model': str(MODELS / 'hero_sword_1500.glb'), 'tip': [0, -1, 0], 'side': [1, 0, 0], 'grip': [0, 0.31, 0], 'length': 0.62},
            'staff': {'model': str(MODELS / 'hero_staff_1500.glb'), 'tip': [0, 0, 1], 'side': [1, 0, 0], 'grip': [0, 0, -0.05], 'length': 0.95},
            'bow': {'model': str(MODELS / 'hero_bow_1500.glb'), 'tip': [0, 0, 1], 'side': [1, 0, 0], 'grip': [-0.012, 0, 0], 'length': 0.78,
                    'curve': 0.07, 'pull': 0.20, 'arrow': 0.40},
        },
    },
    # Leo at 22, ten years later (docs/gameplay/49): the hero's poses and weapons on a taller body, clips of his own
    'leo': {
        'model': str(MODELS / 'hero_grown_rigged.glb'),
        'poses': 'hero_poses',
        'models': {'leo_battle': None, 'leo_walk': {'triangles': 10000, 'texture': 1024, 'head': 1.22}},
        'clips': 'leo_%s_clips',
        'bones': HERO_BONES,
        'fist': [0.297, -0.061, 0.560],
        'sockets': {'aim': ['bone_3', [0, -0.08, 0.66]], 'head_top': ['bone_5', [0, 0, 0.98]]},
        'splay': 14,
        'weapons': {},                    # the hero's, given below; their files are written with him only
        'borrowed': True,
    },
    'thicketoad': {
        'model': str(MODELS / 'toad_arms_3000_rigged_fixed.glb'),
        'poses': 'toad_poses',
        'tall': 0.7413,                   # the model's height as it comes
        'models': {'thicketoad': None},
        'clips': '%s_clips',
        'bones': {'still': ['bone_0'], 'hips': 'bone_1', 'spine': ['bone_2', 'bone_3', 'bone_4'], 'neck': 'bone_5', 'head': 'bone_6',
                  'arm_l': ['bone_7', 'bone_8', 'bone_9', 'bone_10'], 'arm_r': ['bone_26', 'bone_27', 'bone_28', 'bone_29'],
                  'leg_l': ['bone_45', 'bone_46', 'bone_47'], 'leg_r': ['bone_49', 'bone_50', 'bone_51']},
        # the last two joints of each finger: 53 bones are too many for a phone (48)
        'drop': ['bone_%d' % n for n in (14, 18, 22, 25, 33, 37, 41, 44, 13, 17, 21, 32, 36, 40)],
        'fist': [0.56, -0.14, 0.355],
        'sockets': {'aim': ['bone_3', [0, -0.30, 0.45]], 'mouth': ['bone_6', [0, -0.32, 0.66]], 'head_top': ['bone_6', [0, 0, 1.0]]},
        'splay': 25,
    },
    # the same with the realistic look on (docs/engine/34): refine_model.py thicketoad_real made it; it plays the other's clips
    'thicketoad_real': {
        'model': str(MODELS / 'toad_real_rigged.glb'),
        'like': 'thicketoad',
        'models': {'thicketoad_real': None},
        'clips': None,
    },
    # the town's people (docs/gameplay/40): one set of clips on the hero's skeleton; no model of its own
    'folk': {
        'model': str(MODELS / 'hero_boy_14000_rigged.glb'),
        'poses': 'folk_poses',
        'models': {},
        'clips': '%s_clips',
        'bones': HERO_BONES,
        'fist': [0.297, -0.047, 0.540],
        'splay': 14,
    },
    # the bosses: one set of clips on the hero's skeleton too, and what some of them hold
    'boss': {
        'model': str(MODELS / 'hero_boy_14000_rigged.glb'),
        'poses': 'boss_poses',
        'models': {},
        'clips': '%s_clips',
        'bones': HERO_BONES,
        'fist': [0.297, -0.047, 0.540],
        'sockets': {'aim': ['bone_3', [0, -0.16, 0.62]], 'mouth': ['bone_5', [0, -0.14, 0.82]], 'head_top': ['bone_5', [0, 0, 0.98]]},
        'splay': 14,
        'weapon_name': 'boss_%s',
        'weapons': {
            'thornveil_spear': {'model': str(MODELS / 'boss_thornveil_spear_1500.glb'), 'tip': [0, 0, 1], 'side': [1, 0, 0], 'grip': [0, 0, -0.08], 'length': 1.35},
            'hexwhisker_staff': {'model': str(MODELS / 'boss_hexwhisker_staff_1500.glb'), 'tip': [0, 0, 1], 'side': [1, 0, 0], 'grip': [0, 0, -0.02], 'length': 1.2},
            'gravewarden_torch': {'model': str(MODELS / 'boss_gravewarden_torch_1500.glb'), 'tip': [0, 0, 1], 'side': [1, 0, 0], 'grip': [0, 0, -0.25], 'length': 0.70},
            'chronoknight_shield': {'model': str(MODELS / 'boss_chronoknight_shield_1500.glb'), 'tip': [0, 0, 1], 'side': [1, 0, 0], 'grip': [0, 0, 0], 'length': 0.72},
        },
    },
}
ACTORS['leo']['weapons'] = ACTORS['hero']['weapons']
# Each of them is only a model, given the same skeleton (person_blender.py). apron: from its hem to the belt. arms_out: degrees the arms stay farther from a wide body
PEOPLE = {
    'baker': {'model': str(MODELS / 'folk_baker_rigged.glb'), 'triangles': 6000, 'arms_out': 14, 'apron': [0.31, 0.60]},
    'village_boy': {'model': str(MODELS / 'folk_village_boy_rigged.glb'), 'triangles': 4000},
    'blacksmith': {'model': str(MODELS / 'folk_blacksmith_rigged.glb'), 'triangles': 6000, 'arms_out': 8, 'apron': [0.33, 0.52]},
    'mira': {'model': str(MODELS / 'folk_mira_rigged.glb'), 'triangles': 4000},
    'villager': {'model': str(MODELS / 'folk_villager_rigged.glb'), 'triangles': 6000, 'arms_out': 10, 'apron': [0.28, 0.56]},
    'weapon_master': {'model': str(MODELS / 'folk_weapon_master_rigged.glb'), 'triangles': 6000, 'arms_out': 6},
    'healer': {'model': str(MODELS / 'folk_healer_rigged.glb'), 'triangles': 6000, 'arms_out': 8},
    'chest_peddler': {'model': str(MODELS / 'folk_chest_peddler_rigged.glb'), 'triangles': 6000},
    'cartographer': {'model': str(MODELS / 'folk_cartographer_rigged.glb'), 'triangles': 6000},
    'innkeeper': {'model': str(MODELS / 'folk_innkeeper_rigged.glb'), 'triangles': 6000, 'arms_out': 16, 'apron': [0.24, 0.58]},
    'scholar': {'model': str(MODELS / 'folk_scholar_rigged.glb'), 'triangles': 6000, 'arms_out': 8},
    'dwarf': {'model': str(MODELS / 'folk_dwarf_rigged.glb'), 'triangles': 6000, 'arms_out': 16},
    'archer_scout': {'model': str(MODELS / 'folk_archer_scout_rigged.glb'), 'triangles': 6000},
    'miller': {'model': str(MODELS / 'folk_miller_rigged.glb'), 'triangles': 6000, 'arms_out': 14},
    'weaver': {'model': str(MODELS / 'folk_weaver_rigged.glb'), 'triangles': 6000, 'arms_out': 8, 'apron': [0.27, 0.58]},
    'fisherman': {'model': str(MODELS / 'folk_fisherman_rigged.glb'), 'triangles': 6000},
    'tailor': {'model': str(MODELS / 'folk_tailor_rigged.glb'), 'triangles': 6000},
    'bran': {'model': str(MODELS / 'folk_bran_rigged.glb'), 'triangles': 6000},
    'farmer': {'model': str(MODELS / 'folk_farmer_rigged.glb'), 'triangles': 6000},
    'farmer_wife': {'model': str(MODELS / 'folk_farmer_wife_rigged.glb'), 'triangles': 6000, 'arms_out': 8, 'apron': [0.27, 0.58]},
    'children': {'model': str(MODELS / 'folk_children_rigged.glb'), 'triangles': 6000, 'arms_out': 10},
    'nia': {'model': str(MODELS / 'folk_nia_rigged.glb'), 'triangles': 6000, 'arms_out': 8},
    'liora': {'model': str(MODELS / 'folk_liora_rigged.glb'), 'triangles': 8000, 'arms_out': 8},
    'kai': {'model': str(MODELS / 'folk_kai_rigged.glb'), 'triangles': 8000, 'arms_out': 12},
}
# The bosses keep every triangle: they stand near the camera (the owner, 2026-12-23). head: from where to where up the model the skin
# goes over to the head alone, and how far out (person_blender.py solid); body: the same for the chest,
# and up to where; chin: a chin lower than the shoulders, from where to where up the model and how far in front of the body
BOSSES = {
    'gearjaw': {'head': [0.52, 0.56]},
    'thornveil': {'head': [0.42, 0.47, 0.32]},
    'hexwhisker': {'head': [0.56, 0.62]},
    'cragmaul': {'head': [0.55, 0.60, 0.20]},
    'hoardmaw': {'head': [0.58, 0.70, 0.24]},
    'vorkath': {'head': [0.385, 0.42]},
    'astrowl': {'head': [0.58, 0.63]},
    'gravewarden': {'head': [0.57, 0.60]},
    'chronoknight': {'head': [0.51, 0.55, 0.25]},
    'glacibear': {'head': [0.62, 0.70]},
    'sphinxie': {'head': [0.62, 0.70]},
    'hearthound': {'head': [0.565, 0.59], 'body': [0.24, 0.27, 0.20, 0.57]},
    'grimoox': {'head': [0.55, 0.65], 'body': [0.26, 0.30, 0.19, 0.53]},
    'cragtortle': {},
    'fungolem': {'head': [0.70, 0.76], 'body': [0.22, 0.32, 0.18, 0.70]},
    'hivebear': {'head': [0.51, 0.545, 0.33]},
    'golem': {'head': [0.62, 0.65]},
    'slime_king': {'head': [0.47, 0.53, 0.33]},
    'bat_matron': {'head': [0.60, 0.63]},
    'skeleton_scholar_boss': {'head': [0.56, 0.60]},
    'wraith_choir': {'head': [0.55, 0.58, 0.35]},
    'twin_golem': {'head': [0.70, 0.76, 0.30]},
    'traitor_captain': {'head': [0.55, 0.58]},
    'bell_warden': {'head': [0.57, 0.60], 'body': [0.24, 0.28, 0.17, 0.55]},
    'inner_qingxiao': {'head': [0.60, 0.63]},
}
for _name, _boss in BOSSES.items():
    BOSSES[_name] = {'model': str(MODELS / ('boss_%s_rigged.glb' % _name)), 'triangles': 20000, 'arms_out': 8, **_boss}

# Common monsters with very few triangles (make_low_poly.py; docs/engine/31): the bosses' skeleton and clips
MONSTERS = {
    'bat': {'wings': [0.075, 0.2], 'drop': [[-1, 1, 0.07, 1, 0, 0.3]]},
    'red_bat': {'wings': [0.075, 0.2]},
    'vampire_bat': {'wings': [0.075, 0.2]},
    'pixie': {'wings': [0.075, 0.2]},
    'fire_drake': {'wings': [0.075, 0.2]},
    'gargoyle': {'wings': [0.075, 0.2]},
    'frost_fairy': {'wings': [0.075, 0.2]},
    'buzzlet': {'wings': [0.075, 0.2]},
    'tomebat': {'wings': [0.075, 0.2], 'wings_high': True},   # its arms hang lower than its wings
    'sproutle': {'head': None, 'body': [0.16, 0.20, 0.36], 'face': 0.25},   # a ball: all of it one piece
    'rock_crab': {'head': None, 'body': [0.18, 0.24, 0.32], 'face': 0.25},   # a ball: all of it one piece
    'capling': {'head': [0.50, 0.56]},
    'mittenpip': {'head': [0.62, 0.68]},
    'bonekit': {'head': [0.50, 0.55], 'chin': [0.38, 0.40, 0.19]},
    'mammoth': {'chin': [0.27, 0.30, 0.2]},   # its trunk
    'mossling': {'body': [0.16, 0.20, 0.17, 0.34]},   # its belt
    'tartling': {'body': [0.20, 0.24, 0.33, 0.43]},   # the tart round its waist
    # with the realistic look on (docs/engine/34 section 9): refine_model.py made it, grow_strands.py grows its moss after this
    'mossling_real': {'model': str(MODELS / 'mossling_real_rigged.glb'), 'triangles': 24000, 'body': [0.16, 0.20, 0.17, 0.34]},
}
for _name in [*MONSTERS, *(n for n in [*DESIGNS, *PAINTED] if n not in MONSTERS)]:   # 'neck': the head is what is over the neck
    MONSTERS[_name] = {'model': str(MODELS / ('mon_%s_800_rigged.glb' % _name)), 'triangles': 800, 'arms_out': 8, 'head': 'neck', **MONSTERS.get(_name, {})}


def main():
    names = sys.argv[1:] or [*ACTORS, *PEOPLE, *BOSSES, *MONSTERS]
    OUT.mkdir(parents=True, exist_ok=True)
    failed = False

    painting = Lock()

    def make(name):
        work = MODELS / (name + '_settings.json')
        script = 'actor_blender.py' if name in ACTORS else 'person_blender.py'
        kind = 'folk_' if name in PEOPLE else 'boss_'
        prefix = 'mon_' if name in MONSTERS else kind
        job = (dict(ACTORS.get(ACTORS[name].get('like'), {}), **ACTORS[name]) if name in ACTORS else None) or dict(PEOPLE.get(name) or MONSTERS.get(name) or BOSSES[name], name=prefix + name, bones=HERO_BONES, hero=str(shared[kind]))
        work.write_text(json.dumps(dict(job, out=str(OUT)), indent=1), encoding='utf-8')
        done = subprocess.run([blender(), '-b', '--factory-startup', '--python-exit-code', '1', '-P', str(Path(__file__).with_name(script)), '--', str(work)],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace')
        if name in MONSTERS and not name.endswith('_real') and not done.returncode:
            with painting:   # one at a time
                match(name)   # its painting's colours again (match_colours.py)
        return name, done.returncode, done.stdout

    shared = {}   # whose skeleton the people and the bosses take
    for kind, actor in (('folk_', 'folk'), ('boss_', 'boss')):
        shared[kind] = MODELS / (kind + 'hero_settings.json')
        shared[kind].write_text(json.dumps(dict(ACTORS[actor], out=str(OUT)), indent=1), encoding='utf-8')
    with ThreadPoolExecutor(6) as pool:
        for name, code, text in pool.map(make, names):
            print('\n'.join('%s: %s' % (name, l[5:]) for l in text.splitlines() if l.startswith('HERO')), flush=True)
            if code:
                failed = True
                print(name, 'FAILED', text[-3000:])
    dressed = [n for n in (prefix + name for name in names for prefix in ('', 'boss_', 'mon_')) if n in LOOKS and (OUT / (n + '.glb')).is_file()]
    if dressed and not failed:   # its metal, roughness and glow again: the .glb was written anew
        failed = subprocess.run([sys.executable, str(Path(__file__).with_name('make_metal.py')), *dressed]).returncode != 0
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main()
