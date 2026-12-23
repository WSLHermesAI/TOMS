#!/usr/bin/env python3
"""make_actors_3d.py -- the 3D fighters, each part in its own file (docs/engine/29_3D_HERO.md).

    python tools/model3d/make_actors_3d.py [hero] [thicketoad]        (both without a name)

Reads the skeleton models and the weapons in Build/art_out/models/ (make_model.py, lighten.py and UniRig made them) and the key poses
in hero_poses.py and toad_poses.py. Writes assets/media/actors3d/:

    hero_battle.glb, hero_walk.glb, thicketoad.glb      a model: its skin and skeleton, no clips
    hero_sword_clips.glb, ... thicketoad_clips.glb      the clips of one weapon: a skeleton, no skin
    weapon_<name>.glb, arrow.glb                        a weapon alone; weapon_bow_clips.glb moves the bow's string

What goes with what, when an effect plays and how the arrow flies is data: assets/data/actors3d.json (the actor editor writes it).
Runs Blender without a window.
"""
import json
import subprocess
import sys
from pathlib import Path

from lighten import blender

ROOT = Path(__file__).resolve().parents[2]
MODELS = ROOT / 'Build' / 'art_out' / 'models'
OUT = ROOT / 'assets' / 'media' / 'actors3d'
ACTORS = {
    'hero': {
        'model': str(MODELS / 'hero_boy_14000_rigged.glb'),
        'poses': 'hero_poses',
        # the battle's camera is near: every triangle. The stage's is far above him: fewer, and a bigger head
        'models': {'hero_battle': None, 'hero_walk': {'triangles': 4000, 'texture': 1024, 'head': 1.22}},
        'clips': 'hero_%s_clips',
        # UniRig's names for this skeleton
        'bones': {'hips': 'bone_0', 'spine': ['bone_1', 'bone_2', 'bone_3'], 'neck': 'bone_4', 'head': 'bone_5',
                  'arm_l': ['bone_6', 'bone_7', 'bone_8', 'bone_9'], 'arm_r': ['bone_13', 'bone_14', 'bone_15', 'bone_16'],
                  'leg_l': ['bone_20', 'bone_21', 'bone_22'], 'leg_r': ['bone_24', 'bone_25', 'bone_26']},
        'fist': [0.297, -0.047, 0.540],   # the middle of the left fist at rest
        'sockets': {'aim': ['bone_3', [0, -0.08, 0.62]], 'head_top': ['bone_5', [0, 0, 0.98]]},
        'splay': 14,                      # how far the feet point outward in the picture
        # tip: the model's direction to the weapon's upper end; side: its wide side, or the bow's string side
        'weapons': {
            'sword': {'model': str(MODELS / 'hero_sword_1500.glb'), 'tip': [0, -1, 0], 'side': [1, 0, 0], 'grip': [0, 0.31, 0], 'length': 0.62},
            'staff': {'model': str(MODELS / 'hero_staff_1500.glb'), 'tip': [0, 0, 1], 'side': [1, 0, 0], 'grip': [0, 0, -0.05], 'length': 0.95},
            'bow': {'model': str(MODELS / 'hero_bow_1500.glb'), 'tip': [0, 0, 1], 'side': [1, 0, 0], 'grip': [-0.012, 0, 0], 'length': 0.78,
                    'curve': 0.07, 'pull': 0.20, 'arrow': 0.40},
        },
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
}


def main():
    names = sys.argv[1:] or list(ACTORS)
    OUT.mkdir(parents=True, exist_ok=True)
    jobs = []
    for name in names:
        work = MODELS / (name + '_settings.json')
        work.write_text(json.dumps(dict(ACTORS[name], out=str(OUT)), indent=1), encoding='utf-8')
        jobs.append((name, subprocess.Popen([blender(), '-b', '--factory-startup', '--python-exit-code', '1', '-P', str(Path(__file__).with_name('actor_blender.py')),
                                             '--', str(work)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace')))
    failed = False
    for name, job in jobs:
        text = job.communicate()[0]
        print('\n'.join('%s: %s' % (name, l[5:]) for l in text.splitlines() if l.startswith('HERO')))
        if job.returncode:
            failed = True
            print(text[-3000:])
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main()
