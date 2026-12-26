#!/usr/bin/env python3
"""make_hero.py -- the hero's picture, his full model and his face (docs/engine/29_3D_HERO.md section 3).

    python tools/model3d/make_hero.py paint                      six pictures: a_1..a_3 (sturdier), b_1..b_3 (slimmer)
    python tools/model3d/make_hero.py model m2:a_2:7             a picture (a_2) into a full model (m2.glb) with TRELLIS.2, seed 7
    python tools/model3d/make_hero.py face m2                    the model's own face from the front, repainted four times: face_a_1 ...

ComfyUI must be running or startable (make_model.py). Everything goes to Build/art_out/hero4. The steps after these (the light copy,
the skeleton, the game's files) are in the document.
"""
import json
import subprocess
import sys
from pathlib import Path

import make_model as maker
from lighten import blender
from paint_people import HERO, paint

OUT = maker.ROOT / 'Build' / 'art_out' / 'hero4'
FACE = (0.0, 0.38, 0.26)   # the middle of his face (x, height) and how wide the picture of it is; the same numbers for lighten.py --face

PICTURE = ('Redesign this same young hero as the main character of a modern high-budget stylised 3D adventure game, a clean character model sheet, front view. Keep who he is: a brave teenage boy with messy brown hair, warm brown eyes, blue sleeveless tunic, white shirt sleeves, brown hood collar, brown leather belt and bracers, dark trousers, brown boots. '
        '%s '
        'His hair is made of a few large, thick, smooth sculpted locks with clear shapes, no thin strands, no curls, no frizz. Handsome friendly face, confident look, large clear eyes, smooth clean skin without freckles. Healthy sturdy build with a solid neck, broad shoulders, strong forearms. '
        'The clothes are thick and layered with clean folds: tunic with a wide golden embroidered border at the hem and a small golden emblem on the chest, thick leather belt with a round golden buckle, sculpted leather shoulder guard on one shoulder, leather bracers with metal edges, tall sturdy boots with metal toe caps. No loose straps, nothing dangling, no bag. '
        'He stands upright in an A-pose: both arms straight, held out sideways and slightly down, far from the body with wide white gaps, both hands closed into fists, empty. Legs apart with a clear white gap between them. Symmetrical, facing the viewer. Soft even light, no shadow, no ground, full body in frame, plain white background.')
SHAPES = {'a':'Proportions: about five and a half heads tall, slightly large head, painterly textures.','b':'Proportions: about six heads tall, elegant heroic anime style, smooth cel-painted textures.'}

FACE_WORDS = (
        'Keep this picture exactly as it is: the same head, hair, ears, neck, hood, position and size. Repaint only the face with a clean, modern stylised 3D game look: '
        '%s warm brown eyes with a dark pupil, a clear round white highlight and a thin dark upper lash line; medium thin softly arched dark brown eyebrows, relaxed; a small simple nose, a small friendly closed-mouth smile; smooth even light skin with a slight warm blush. A brave, kind, likeable young hero looking straight at the viewer. No lines on the neck. Plain white background.')
EYES = {'a':'large, open, bright','b':'big expressive anime-style, open, bright'}


def paint_him():
    paint([(OUT / f'{k}_{s}.png', HERO, PICTURE % v, s) for k, v in SHAPES.items() for s in (1, 2, 3)])


def model(jobs):
    maker.FULL = 150000   # triangles: twice the usual, his head is small in the picture
    flow = maker.Workflow(json.loads(maker.ask('/object_info')))
    for name, picture, seed in (j.split(':') for j in jobs):
        glb, seconds = maker.run(flow.graph(maker.upload(OUT / (picture + '.png')), 'trellis', 1024, int(seed)))
        (OUT / (name + '.glb')).write_bytes(glb)
        print(name, len(glb), '%.0f s' % seconds, flush=True)


def face(name):
    front = OUT / 'face_from.png'
    subprocess.run([blender(), '-b', '--factory-startup', '--python-exit-code', '1', '-P', str(Path(__file__).with_name('face_blender.py')), '--',
                    str(OUT / (name + '.glb')), str(front), *map(str, FACE)], check=True, stdout=subprocess.DEVNULL)
    paint([(OUT / f'face_{k}_{s}.png', front, FACE_WORDS % v, s) for k, v in EYES.items() for s in (1, 2)])


if __name__ == '__main__':
    what, rest = (sys.argv[1:2] or [''])[0], sys.argv[2:]
    if what == 'paint':
        paint_him()
    elif what == 'model' and rest:
        model(rest)
    elif what == 'face' and rest:
        face(rest[0])
    else:
        sys.exit(__doc__)
