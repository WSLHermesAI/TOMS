#!/usr/bin/env python3
"""make_hero_set.py -- one hero for every weapon, the weapons on their own, joined by animation sets (docs/engine/20 §6).

    python tools/art/make_hero_set.py            (after make_weapon_art.py for the painted weapons)

The owner (2026-12-20): "the hero is the same with every weapon; the weapon is not bound to the character: import the
character and the weapon in the anim editor and make them one animation set, not the character and the weapon made
together". Before, each weapon had its own hero (hero_bow / hero_sword / hero_staff: painted apart, so not the same
person) with the weapon inside it. Now:

1. **One hero:** the sword's paintings (make_hero_rig2d.py's cut, without the weapon) are the only hero:
   assets/media/atlas/hero.atlas. Its hands are empty fists.
2. **His moves, by kind of weapon** (the owner's choice A: one set of parts, the poses by bones): three character files
   on that one atlas, each moving through its weapon kind's skeletons (make_hero_poses.py POSES):
   hero_swing.anim (the sword's poses), hero_cast.anim (the staff's), hero_shoot.anim (the bow's). For a pose with no
   painting of its own, the hero's painting nearest to it (by its limbs' angles) is turned by the bones into it. Every
   file has the nodes `hand` (the near fist: a weapon is drawn there, in front) and `hand_far` (the far fist: a second
   weapon, behind the body), turned per pose to the weapon's angle (0 = up, 90 = toward the enemy).
3. **The weapons:** assets/media/anim/weapons/<id>.anim + atlas/weapon_<id>.atlas, one picture each (the grip at the
   node's origin, upright), its clip `idle` (a weapon with no clip of a state's name holds its idle).
4. **The sets:** assets/media/anim/sets/<id>.animset (anim_set.h): the character file and the weapon(s). items.json
   "battleAnim": {"set": "anim/sets/<id>.animset"}. The anim editor opens and saves them (File > Open Set).
"""
import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_hero_rig2d as R   # noqa: E402  (the cut, the rig, the clips)
from make_hero_poses import POSES   # noqa: E402

ROOT = R.ROOT
ART = ROOT / 'Build' / 'art_out'
SETS_DIR = R.ANIM_DIR / 'sets'
WEAPONS_DIR = R.ANIM_DIR / 'weapons'   # (not anim/weapon_<id>.anim: those are the old held clips of archer_bow & co.)
LOOK = 'sword'   # whose paintings are the hero
ATLAS = 'hero'

# character file -> the weapon kind whose skeletons it moves through, the paintings it turns ('own': the pose's own,
# 'idle': the ready pose's, arms hanging, cut the cleanest -- a raised arm's painting turned far apart breaks), and the
# angle of the thing in each hand per pose (the far hand's: a second blade points at the enemy, clear of the body)
FAR = {'idle': 100, 'charge': 75, 'attack': 120, 'miss': 60, 'attack_big': 90, 'hurt': 150}
FAMILIES = {
    'hero_swing': ('sword', 'own', R.WEAPON_PARTS['sword']['angles'], FAR),
    'hero_cast': ('staff', 'idle', {'idle': 8, 'charge': 5, 'attack': 80, 'miss': -25, 'attack_big': 8, 'hurt': 20}, FAR),
    'hero_shoot': ('bow', 'idle', {'idle': 12, 'charge': 0, 'attack': 0, 'miss': -20, 'attack_big': -25, 'hurt': 30}, FAR),
}

# weapon -> its character file, its picture (an atlas's part -- the sword's and the staff's, cut from the old
# hero_sword / hero_staff atlases on 2026-12-20, whose paintings are gone -- or a painting:
# Build/art_out/weapon_<id>/<seed>_cut.png),
# its length (picture pixels, like the hero's), where the fist holds it (0 = the bottom end), a widening, and a second
# one in the far hand
WEAPONS = {
    'bow': {'family': 'hero_shoot', 'seed': '22', 'length': 520, 'grip': 0.5, 'mirror': True},   # (the string toward him)
    'long_bow': {'family': 'hero_shoot', 'seed': '22', 'length': 700, 'grip': 0.5, 'mirror': True},
    'sword': {'family': 'hero_swing', 'part': ('weapon_sword', 'weapon'), 'grip': R.WEAPON_PARTS['sword']['grip']},
    'memory_blade': {'family': 'hero_swing', 'seed': '22', 'length': 500, 'grip': 0.1, 'width': 1.4, 'flip': True},   # (painted tip down)
    'greatsword': {'family': 'hero_swing', 'seed': '22', 'length': 660, 'grip': 0.1, 'width': 1.6, 'flip': True},
    'war_hammer': {'family': 'hero_swing', 'seed': '11', 'length': 600, 'grip': 0.12},
    'twin_daggers': {'family': 'hero_swing', 'seed': '22', 'length': 240, 'grip': 0.15, 'width': 1.3, 'flip': True, 'far': True},
    'staff': {'family': 'hero_cast', 'part': ('weapon_staff', 'weapon'), 'grip': R.WEAPON_PARTS['staff']['grip']},
    'wand': {'family': 'hero_cast', 'seed': '22', 'length': 320, 'grip': 0.15},
}


def read_atlas(name):
    """{part: image} from an atlas made by make_hero_rig2d.py (its simple text form)."""
    lines = (R.ATLAS_DIR / f'{name}.atlas').read_text(encoding='utf-8').splitlines()
    sheet = Image.open(R.ATLAS_DIR / lines[0].strip()).convert('RGBA')
    out, cur = {}, None
    for ln in lines[1:]:
        if not ln.startswith(' ') and ':' not in ln:
            cur = ln.strip()
        elif cur and ln.strip().startswith('bounds:'):
            x, y, w, h = (int(v) for v in ln.split(':')[1].split(','))
            out[cur] = sheet.crop((x, y, x + w, y + h))
    return out


def write_atlas(name, sprites):
    sheet, places = R.pack(sprites, width=2048 if len(sprites) > 1 else max(64, max(s.width for s in sprites.values()) + 4))
    sheet.save(R.ATLAS_DIR / f'{name}.png')
    lines = [f'{name}.png', f'size: {sheet.width}, {sheet.height}', 'format: RGBA8888', 'filter: Linear, Linear',
             'repeat: none']
    for n in sorted(places):
        x, y = places[n]
        lines += [n, f'  bounds: {x}, {y}, {sprites[n].width}, {sprites[n].height}']
    (R.ATLAS_DIR / f'{name}.atlas').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    return sheet


# The poses of another weapon kind painted again with the same hero, his fists empty (the weapon is its own file):
# make_hero_poses.py --weapon <kind> --empty-hands --ref Build/art_out/hero_sword/idle_81.png --ip 0.8 (2026-12-20, the
# owner's "by draw": a painting turned far by its bones alone breaks). kind -> pose -> seed; a pose not here turns the
# idle painting. The painting's key is <kind>_<pose> (its parts <part>_<kind>_<pose> in the atlas).
PAINTED = {
    'staff': {'charge': '91', 'attack': '92', 'miss': '92', 'attack_big': '92'},
    'bow': {'charge': '92', 'attack': '92', 'miss': '92', 'attack_big': '92'},
}


def look_parts():
    """The hero: the LOOK's paintings and the PAINTED ones cut into parts (no weapon), and each painting's joints (with
    its painted fists)."""
    work = [(LOOK, pose, pose, seed) for pose, seed in R.DEFAULT_PICKS[LOOK].items()]
    work += [(kind, pose, f'{kind}_{pose}', seed) for kind, picks in PAINTED.items() for pose, seed in picks.items()]
    sprites, joints = {}, {}
    for kind, pose, key, seed in work:
        img = Image.open(ART / f'hero_{kind}' / f'{pose}_{seed}_cut.png').convert('RGBA')
        j = R.joints_of(kind, pose)
        rgba, lab = R.cut(pose, img, j, R.REACH.get(LOOK, 420), drop_blades=True)
        j['l_fist'] = R.painted_fist(lab, j)
        joints[key] = j
        for name, (im, _pv) in R.part_sprites(pose, rgba, lab, j).items():
            sprites[f'{name}_{key}'] = im
    return sprites, joints


# Where the held thing's arm goes instead (picture pixels), when the weapon kind's pose would put the weapon across his
# face: the staff held up and out in front of him, not beside his head.
POSE_TWEAKS = {
    ('staff', 'charge'): {'l_elbow': (615, 285), 'l_wrist': (705, 215)},
    ('staff', 'attack_big'): {'l_elbow': (585, 245), 'l_wrist': (640, 135)},
}


def moves_joints(kind):
    out = {}
    for pose in POSES[kind]:
        j = R.joints_of(kind, pose)
        for k, v in ({} if pose in PAINTED.get(kind, {}) else POSE_TWEAKS.get((kind, pose), {})).items():   # (a painted pose: as painted)
            j[k] = np.array(v, float)
        j['l_fist'] = j['l_wrist'] + (j['l_wrist'] - j['l_elbow']) * 0.15
        out[pose] = j
    return out


SEGS = [b[3] for b in R.BONES.values() if b[3]]


def nearest_painting(m, look):
    """The hero's painting whose limbs are turned most like the pose `m` (the arms count double)."""
    def cost(lj):
        c = 0.0
        for a, b in SEGS:
            w = 2.0 if ('shoulder' in a or 'elbow' in a) else 1.0
            c += w * abs(R.wrap(R.angle(m, a, b) - R.angle(lj, a, b)))
        return c
    return min(look, key=lambda p: cost(look[p]))


# the rig's bones with the weapon part replaced by the two hands (no sprites: where weapons are drawn)
BONES = {n: b for n, b in R.BONES.items() if n != 'weapon'}
BONES['hand'] = (None, 'elbow_near', 'l_fist', None, 3)
BONES['hand_far'] = (None, 'elbow_far', 'r_fist', None, -2)


# How far a painting may be turned toward the next one at a change of paintings, against the other (both meet at the
# change, so their shares add up to the whole turn). The raised sword arm of 'charge' turned half way to the strike
# came apart from its fist (2026-12-20, frames of the preview); it goes about a quarter, the strike's painting the rest.
TURN = {'charge': 0.4}
# The share of a change of paintings' turn the bones make (the rest is skipped where the pictures change: a painting
# turned far shows gaps, the arm across the face). The weapon turns the whole way, so the swing stays unbroken.
SWAP_TURN = 0.6


class HeroRig(R.Rig):
    """The hero's paintings moved through another weapon kind's poses: a pose s shows the painting paint_of[s], each
    bone turned from that painting's angle to the pose's (and on toward g by f)."""

    def __init__(self, look, moves, angles, far, paint_of, available):
        super().__init__(ATLAS, moves, {}, {'angles': angles})
        self.L, self.M, self.angles, self.far, self.paint_of, self.available = look, moves, angles, far, paint_of, available

    def state(self, s, g=None, rot=None, root=(0.0, 0.0), squash=(1.0, 1.0), f=1.0):
        g = g or s
        rot = rot or {}
        fw = f   # how far the weapon turns toward g (it stays whole: its angle never skips)
        if g != s and 0.0 < f < 1.0:   # a change of painting: the one that turns badly goes less of the way (TURN),
            ws, wg = TURN.get(self.paint_of[s], 1.0), TURN.get(self.paint_of[g], 1.0)   # and the bones skip some of the
            fw = f * ws / (f * ws + (1.0 - f) * wg)                                  # turn at the change (SWAP_TURN)
            f = fw * SWAP_TURN
        P = self.paint_of[s]
        L, Ms, Mg = self.L[P], self.M[s], self.M[g]
        world, out = {}, {}
        for n, (part, parent, jt, seg, _) in BONES.items():
            if n in ('hand', 'hand_far'):   # absolute: the weapon's angle in the pose
                ang = self.angles if n == 'hand' else self.far
                a0, a1 = ang[s], ang[g]
                world[n] = a0 + fw * (a1 - a0) + rot.get('weapon', 0.0)
            elif seg:
                d = R.wrap(R.angle(Ms, *seg) - R.angle(L, *seg)) + f * R.wrap(R.angle(Mg, *seg) - R.angle(Ms, *seg))
                world[n] = d + rot.get(n, 0.0) + (world[parent] if parent else 0.0)
            else:
                world[n] = rot.get(n, 0.0) + (world[parent] if parent else 0.0)
            local = world[n] - (world[parent] if parent else 0.0)
            if parent is None:
                hip = Ms['mid_hip'] + f * (Mg['mid_hip'] - Ms['mid_hip'])
                p = (hip - np.array([R.X0, R.GROUND_Y])) * R.DOWN + np.array(root)
            else:
                p = (L[jt] - L[BONES[parent][2]]) * R.DOWN
            sprite = None
            if part:
                name = f'{part}_{P}'
                sprite = f'{ATLAS}:{name if name in self.available else part + "_idle"}'
            out[n] = {'pos': [round(float(p[0]), 2), round(float(p[1]), 2), 0], 'rot': [0, 0, round(local, 2)],
                      'sprite': sprite, 'scale': [squash[0], squash[1], 1] if parent is None else None}
        return P, out


def weapon_picture(wid, w):
    if 'part' in w:   # already the hero's size (make_hero_rig2d.py scaled it)
        return read_atlas(w['part'][0])[w['part'][1]]
    src = ART / f'weapon_{wid}' / f"{w['seed']}_cut.png"
    im = Image.open(src).convert('RGBA')
    im = im.crop(im.getchannel('A').point(lambda v: 255 if v > 16 else 0).getbbox())
    if w.get('flip'):
        im = im.transpose(Image.FLIP_TOP_BOTTOM)
    if w.get('mirror'):
        im = im.transpose(Image.FLIP_LEFT_RIGHT)
    h = max(2, round(w['length'] * R.DOWN))
    return im.resize((max(2, round(im.width * h / im.height * w.get('width', 1.0))), h), Image.LANCZOS)


def weapon_anim(wid, w, scale):
    """The weapon's file: one node, its grip at the origin, upright; the clip idle (its other states hold it)."""
    pic = weapon_picture(wid, w)
    write_atlas(f'weapon_{wid}', {'weapon': pic})
    node = {'name': 'weapon', 'sprite': f'weapon_{wid}:weapon', 'pivot': [0.5, round(1.0 - w['grip'], 4)]}
    clip = {'name': 'idle', 'length': 1.0, 'playCount': -1, 'root': {'name': wid, 'children': [node]}}
    anim = {'version': 2, 'atlases': [f'../../atlas/weapon_{wid}.atlas'], 'clips': [clip]}
    WEAPONS_DIR.mkdir(parents=True, exist_ok=True)
    (WEAPONS_DIR / f'{wid}.anim').write_text(json.dumps(anim, indent=1) + '\n', encoding='utf-8')
    return pic.size


def main():
    sprites, look = look_parts()
    write_atlas(ATLAS, sprites)
    available = set(sprites)
    top = look['idle']['head_top'][1]
    scale = round(R.HEIGHT / ((R.GROUND_Y - top) * R.DOWN), 5)
    R.BONES = BONES   # Rig.clip builds the node tree from the module's bones
    for fam, (kind, paint, angles, far) in FAMILIES.items():
        moves = moves_joints(kind)
        painted = PAINTED.get(kind, {})
        paint_of = {p: (p if kind == LOOK else f'{kind}_{p}' if p in painted else 'idle' if paint == 'idle'
                        else nearest_painting(moves[p], look)) for p in moves}
        rig = HeroRig(look, moves, angles, far, paint_of, available)
        rig.s = scale
        clips = R.make_clips(rig, moves)
        anim = {'version': 2, 'atlases': [f'../atlas/{ATLAS}.atlas'], 'clips': clips}
        (R.ANIM_DIR / f'{fam}.anim').write_text(json.dumps(anim, indent=1) + '\n', encoding='utf-8')
        print(f'{fam}.anim: {kind} poses, paintings {paint_of}')
    SETS_DIR.mkdir(parents=True, exist_ok=True)
    for wid, w in WEAPONS.items():
        size = weapon_anim(wid, w, scale)
        st = {'version': 1, 'character': f"../{w['family']}.anim", 'held': f'../weapons/{wid}.anim'}
        if w.get('far'):
            st['heldFar'] = f'../weapons/{wid}.anim'
        (SETS_DIR / f'{wid}.animset').write_text(json.dumps(st, indent=2) + '\n', encoding='utf-8')
        print(f'sets/{wid}.animset: {w["family"]} + weapons/{wid} {size[0]}x{size[1]}{" (both hands)" if w.get("far") else ""}')


if __name__ == '__main__':
    main()
