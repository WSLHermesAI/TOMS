#!/usr/bin/env python3
"""make_places.py -- the battle's 3D places besides the moonlit ruins (docs/gameplay/42_MODERN_BATTLE.md section 4), made by code
from art already on this PC: the floors' painted textures (assets/media/stage3d/looks) and one painted far view for each
(paint_places.py). No download.

    python tools/battle3d/make_places.py [village] [forest] ...        (every place without a name)

Writes assets/media/battle3d/<place>/:
    ground.glb    60 x 60 m of the look's ground
    far.glb       the painted view on an arc round the place, 26 m away, shining by itself; its top fades into the sky
    sky.jpg       a plain sky of the painting's own colours (all round): behind the arc, and the light the models get
    kit.glb       the place's 3D things, one root node each (battle.json "stages3d" "props" puts them, by "node")
Where they stand, the light and the fires are data: battle.json "stages3d".
"""
import argparse
import io
import json
import math
import struct
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
LOOKS = ROOT / 'assets' / 'media' / 'stage3d' / 'looks'
VIEWS = ROOT / 'Build' / 'art_out' / 'places'
OUT = ROOT / 'assets' / 'media' / 'battle3d'

GROUND_M, REPEAT_M = 60.0, 3.0
FAR_R, FAR_DEG, FAR_TALL = 26.0, 170.0, 30.0      # the arc: metres away, how far round, how tall
GLOW = 3.6                                        # the painting's own light: x the stage's exposure (0.25-0.3) it looks as painted

# look: whose textures; view: the painting's number; horizon: how far down the painting the eye's height is; wet: the ground's roughness;
# deck: the ground is only so big (x from, to, z from, to), not 60 x 60 m
PLACES = {
    'village': {'look': 'cave', 'tint': (1.0, 0.80, 0.62), 'view': 1, 'horizon': 0.80, 'wet': 0.9},
    'forest': {'look': 'forest', 'view': 2, 'horizon': 0.80, 'wet': 0.85},
    'crypt': {'look': 'crypt', 'view': 1, 'horizon': 0.72, 'wet': 0.55},
    'cave': {'look': 'cave', 'view': 2, 'horizon': 0.72, 'wet': 0.22},
    'crystal': {'look': 'crystal', 'view': 2, 'horizon': 0.80, 'wet': 0.35},
    'shadow': {'look': 'shadow', 'view': 2, 'horizon': 0.74, 'wet': 0.4},
    'lava': {'look': 'lava', 'view': 2, 'horizon': 0.72, 'wet': 0.7},
    'sand': {'look': 'sand', 'view': 1, 'horizon': 0.72, 'wet': 0.95},
    'ice': {'look': 'ice', 'view': 1, 'horizon': 0.76, 'wet': 0.2},
    'ocean': {'look': 'ocean', 'view': 1, 'horizon': 0.70, 'wet': 0.9},
    'sky': {'look': 'sky', 'view': 1, 'horizon': 0.64, 'wet': 0.35, 'deck': (-7.2, 7.2, -21.6, 10.8)},
}


# ---------------------------------------------------------------- a small glTF writer

class Glb:
    def __init__(self):
        self.blob = bytearray()
        self.j = {'asset': {'version': '2.0', 'generator': 'tools/battle3d/make_places.py'}, 'scene': 0, 'scenes': [{'nodes': []}], 'nodes': [],
                  'meshes': [], 'accessors': [], 'bufferViews': [], 'materials': [], 'textures': [], 'images': [],
                  'samplers': [{'magFilter': 9729, 'minFilter': 9987, 'wrapS': 10497, 'wrapT': 10497},
                               {'magFilter': 9729, 'minFilter': 9987, 'wrapS': 33071, 'wrapT': 33071}], 'extensionsUsed': []}

    def _view(self, data):
        self.blob += b'\0' * (-len(self.blob) % 4)
        self.j['bufferViews'].append({'buffer': 0, 'byteOffset': len(self.blob), 'byteLength': len(data)})
        self.blob += data
        return len(self.j['bufferViews']) - 1

    def picture(self, image, quality=84, edge=False):
        f = io.BytesIO()
        if image.mode == 'RGBA':
            image.save(f, 'PNG', optimize=True)
        else:
            image.convert('RGB').save(f, 'JPEG', quality=quality, optimize=True)
        self.j['images'].append({'bufferView': self._view(f.getvalue()), 'mimeType': 'image/png' if image.mode == 'RGBA' else 'image/jpeg'})
        self.j['textures'].append({'source': len(self.j['images']) - 1, 'sampler': int(edge)})
        return len(self.j['textures']) - 1

    def material(self, name, **fields):
        for ext in fields.get('extensions', {}):
            if ext not in self.j['extensionsUsed']:
                self.j['extensionsUsed'].append(ext)
        self.j['materials'].append(dict(name=name, **fields))
        return len(self.j['materials']) - 1

    def accessor(self, a, kind, comp, bounds=False):
        d = {'bufferView': self._view(a.tobytes()), 'componentType': comp, 'count': len(a), 'type': kind}
        if bounds:
            d.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        self.j['accessors'].append(d)
        return len(self.j['accessors']) - 1

    def node(self, name, parts):
        """parts: {material: Mesh}"""
        prims = []
        for m, mesh in parts.items():
            pos, nor, uv, idx = (np.array(x, t) for x, t in ((mesh.pos, '<f4'), (mesh.nor, '<f4'), (mesh.uv, '<f4'), (mesh.idx, '<u4')))
            prims.append({'attributes': {'POSITION': self.accessor(pos, 'VEC3', 5126, True), 'NORMAL': self.accessor(nor, 'VEC3', 5126),
                                         'TEXCOORD_0': self.accessor(uv, 'VEC2', 5126)}, 'indices': self.accessor(idx, 'SCALAR', 5125), 'material': m})
        self.j['meshes'].append({'primitives': prims})
        self.j['nodes'].append({'mesh': len(self.j['meshes']) - 1, 'name': name})
        self.j['scenes'][0]['nodes'].append(len(self.j['nodes']) - 1)

    def write(self, path):
        for k in ('textures', 'images', 'extensionsUsed'):
            if not self.j[k]:
                del self.j[k]
        self.blob += b'\0' * (-len(self.blob) % 4)
        self.j['buffers'] = [{'byteLength': len(self.blob)}]
        text = json.dumps(self.j, separators=(',', ':')).encode()
        text += b' ' * (-len(text) % 4)
        path.write_bytes(struct.pack('<III', 0x46546C67, 2, 28 + len(text) + len(self.blob)) + struct.pack('<II', len(text), 0x4E4F534A) + text +
                         struct.pack('<II', len(self.blob), 0x004E4942) + bytes(self.blob))


# ---------------------------------------------------------------- shapes

class Mesh:
    """Triangles; `uvm`: metres a texture covers."""

    def __init__(self, uvm=2.0):
        self.pos, self.nor, self.uv, self.idx, self.uvm = [], [], [], [], uvm

    def quad(self, q, uv=None):
        n = np.cross(np.subtract(q[1], q[0]), np.subtract(q[2], q[0]))
        n = n / (np.linalg.norm(n) or 1)
        if uv is None:   # laid flat on its own plane, in metres
            u = np.subtract(q[1], q[0])
            u = u / (np.linalg.norm(u) or 1)
            v = np.cross(n, u)
            uv = [(np.dot(p, u) / self.uvm, -np.dot(p, v) / self.uvm) for p in q]
        b = len(self.pos)
        self.pos += [tuple(map(float, p)) for p in q]
        self.nor += [tuple(map(float, n))] * len(q)
        self.uv += [tuple(map(float, p)) for p in uv]
        for i in range(1, len(q) - 1):
            self.idx += [b, b + i, b + i + 1]

    def box(self, size, at=(0, 0, 0), turn=(0, 0, 0), taper=1.0):
        """at: the middle of its bottom; taper: its top's size"""
        x, h, z = size[0] / 2, size[1], size[2] / 2
        m = turned(turn)
        low = [(-x, 0, z), (x, 0, z), (x, 0, -z), (-x, 0, -z)]
        top = [(a * taper, h, c * taper) for a, _, c in low]
        low, top = ([tuple(m @ np.array(p) + at) for p in r] for r in (low, top))
        for i in range(4):
            k = (i + 1) % 4
            self.quad([low[i], low[k], top[k], top[i]])
        self.quad(top)
        self.quad(low[::-1])

    def lathe(self, profile, at=(0, 0, 0), turn=(0, 0, 0), sides=12, bend=None, smooth=True):
        """profile: (radius, y) from the bottom; bend(angle, y): the radius times this"""
        m, rows, w, b = turned(turn), len(profile), sides + 1, len(self.pos)
        grid = np.zeros((rows, w, 3))
        for i, (r, y) in enumerate(profile):
            for k in range(w):
                t = 2 * math.pi * (k % sides) / sides
                rr = r * (bend(t, y) if bend else 1)
                grid[i, k] = (rr * math.sin(t), y, rr * math.cos(t))
        if not smooth:
            grid = grid @ m.T + np.array(at)
            for i in range(rows - 1):
                for k in range(sides):
                    q = [grid[i, k], grid[i, k + 1], grid[i + 1, k + 1], grid[i + 1, k]]
                    if profile[i + 1][0] < 1e-6:
                        q = q[:3]
                    if profile[i][0] < 1e-6:
                        q = [q[0], q[2], q[3]] if len(q) == 4 else q
                    self.quad(q)
            return
        du = np.roll(grid[:, :-1], -1, 1) - np.roll(grid[:, :-1], 1, 1)
        du = np.concatenate([du, du[:, :1]], 1)
        dv = np.gradient(grid, axis=0)
        n = np.cross(du, dv)
        length = np.linalg.norm(n, axis=2, keepdims=True)
        n = np.where(length > 1e-9, n / np.maximum(length, 1e-9), (0, 1, 0))
        big = max(r for r, _ in profile)
        around = max(1, round(2 * math.pi * big / self.uvm))
        along = np.concatenate([[0], np.cumsum([math.dist(a, b2) for a, b2 in zip(profile, profile[1:])])])
        p = grid @ m.T + np.array(at)
        n = n @ m.T
        for i in range(rows):
            for k in range(w):
                self.pos.append(tuple(map(float, p[i, k])))
                self.nor.append(tuple(map(float, n[i, k])))
                self.uv.append((around * k / sides, -float(along[i]) / self.uvm))
        for i in range(rows - 1):
            for k in range(sides):
                a, c, d, e = b + i * w + k, b + i * w + k + 1, b + (i + 1) * w + k + 1, b + (i + 1) * w + k
                self.idx += [a, c, d, a, d, e]

    def gem(self, r, h, at=(0, 0, 0), turn=(0, 0, 0), sides=6):
        self.lathe([(r * 0.72, 0), (r, h * 0.6), (0, h)], at, turn, sides, smooth=False)

    def rock(self, size, at=(0, 0, 0), seed=0, sides=9, rings=6):
        rnd = np.random.default_rng(seed)
        bumps = 0.78 + 0.4 * rnd.random((rings + 1, sides))
        profile = [(max(math.sin(math.pi * i / rings), 1e-7), -math.cos(math.pi * i / rings)) for i in range(rings + 1)]
        m = Mesh(self.uvm)
        m.lathe(profile, sides=sides, smooth=False, bend=lambda t, y: bumps[min(rings, round((math.acos(max(-1, min(1, -y))) / math.pi) * rings)), int(round(t / (2 * math.pi) * sides)) % sides])
        b = len(self.pos)
        p = np.array(m.pos) * size + at
        for t in range(0, len(m.idx), 3):   # its flat faces after the squeeze: normals and metres again
            tri = [p[i] for i in m.idx[t:t + 3]]
            if np.linalg.norm(np.cross(tri[1] - tri[0], tri[2] - tri[0])) > 1e-7:
                self.quad(tri)
        return b


def turned(turn):
    x, y, z = (math.radians(a) for a in turn)
    mx = np.array([[1, 0, 0], [0, math.cos(x), -math.sin(x)], [0, math.sin(x), math.cos(x)]])
    my = np.array([[math.cos(y), 0, math.sin(y)], [0, 1, 0], [-math.sin(y), 0, math.cos(y)]])
    mz = np.array([[math.cos(z), -math.sin(z), 0], [math.sin(z), math.cos(z), 0], [0, 0, 1]])
    return my @ mx @ mz


# ---------------------------------------------------------------- the things of each place
# Each: name -> {part: Mesh}; a part is 'wall', 'top', 'ground' (the look's textures) or a name of FLAT (one colour)

FLAT = {   # colour (linear), metal, roughness, its own light
    'wood_dark': ((0.045, 0.028, 0.018), 0, 0.85, None), 'char': ((0.012, 0.010, 0.010), 0, 0.95, None), 'iron': ((0.10, 0.10, 0.11), 1, 0.45, None),
    'hot': ((0.10, 0.02, 0.0), 0, 0.8, (9.0, 2.6, 0.45)), 'leaf': ((0.05, 0.14, 0.02), 0, 0.8, None), 'wax': ((0.6, 0.52, 0.38), 0, 0.5, None),
    'flame_blue': ((0, 0, 0), 0, 1, (0.9, 3.6, 9.0)), 'flame': ((0, 0, 0), 0, 1, (10.0, 5.0, 1.2)), 'teal': ((0.02, 0.2, 0.2), 0, 0.4, (0.25, 3.0, 2.8)),
    'violet': ((0.10, 0.03, 0.22), 0, 0.12, (0.26, 0.06, 0.80)), 'cyan': ((0.03, 0.14, 0.22), 0, 0.10, (0.05, 0.42, 0.66)), 'pale': ((0.30, 0.27, 0.34), 0, 0.5, None),
    'obsidian': ((0.012, 0.010, 0.020), 0, 0.12, None), 'purple_fire': ((0, 0, 0), 0, 1, (3.6, 0.7, 7.5)), 'ice': ((0.35, 0.62, 0.80), 0, 0.08, (0.02, 0.10, 0.16)),
    'snow': ((0.75, 0.80, 0.88), 0, 0.9, None), 'lava': ((0.1, 0.01, 0), 0, 0.9, (5.5, 0.75, 0.04)), 'gold': ((0.75, 0.48, 0.14), 1, 0.3, None),
    'palm': ((0.12, 0.40, 0.06), 0, 0.7, None), 'trunk': ((0.40, 0.25, 0.13), 0, 0.85, None), 'boat_red': ((0.62, 0.07, 0.05), 0, 0.6, None), 'coral': ((0.75, 0.10, 0.07), 0, 0.6, None), 'coral_b': ((0.42, 0.12, 0.60), 0, 0.6, None),
    'foam': ((0.85, 0.95, 0.95), 0, 0.8, (0.35, 0.42, 0.42)), 'marble': ((0.78, 0.75, 0.70), 0, 0.35, None), 'cloud': ((0.85, 0.88, 0.93), 0, 1.0, (0.55, 0.62, 0.75)),
    'grass': ((0.10, 0.30, 0.04), 0, 0.85, None), 'blossom': ((0.85, 0.32, 0.45), 0, 0.8, None), 'glow_gold': ((0.6, 0.4, 0.1), 0, 0.6, (5.0, 3.0, 0.8)), 'banner': ((0.05, 0.16, 0.50), 0, 0.85, None),
    'bone': ((0.52, 0.47, 0.36), 0, 0.6, None), 'cap': ((0.03, 0.16, 0.18), 0, 0.5, (0.08, 1.5, 1.5)),
}


SCENERY = ROOT / 'assets' / 'media' / 'stage3d' / 'scenery'
SEEN = {   # two pictures of the floors' seas (tools/stage3d/make_scenery.py): file, colour (linear), roughness, its own light
    'water': ('liquid', (0.02, 0.42, 0.50), 0.12, (0.0, 0.25, 0.30)), 'clouds': ('cloud', (0.95, 0.97, 1.0), 1.0, (0.9, 1.0, 1.15)),
}


def thing(**uvm):
    return {k: Mesh(v) for k, v in uvm.items()}


def pillar(part, r, h, base='same', broken=False, sides=14):
    p = thing(**{part: 2.0})
    m = p[part]
    m.box((r * 3.0, 0.35, r * 3.0))
    m.box((r * 2.6, 0.25, r * 2.6), (0, 0.35, 0))
    flutes = lambda t, y: 1 - 0.05 * abs(math.sin(t * sides / 2))
    if broken:
        m.lathe([(r, 0.6), (r * 0.97, h * 0.7), (r * 0.9, h * 0.85), (r * 0.45, h), (1e-7, h * 0.93)], sides=sides, bend=lambda t, y: flutes(t, y) * (1 if y < h * 0.8 else 1 - 0.35 * math.sin(t + 1)))
    else:
        m.lathe([(r * 1.06, 0.6), (r, 0.9), (r * 0.92, h - 0.7), (r * 1.1, h - 0.6)], sides=sides, bend=flutes)
        m.box((r * 2.6, 0.3, r * 2.6), (0, h - 0.6, 0))
        m.box((r * 3.1, 0.3, r * 3.1), (0, h - 0.3, 0))
    return p


def village():
    logs, fence, cart, beams, broken = thing(wood_dark=2, wall=1.6), thing(wall=1.2), thing(wall=1.2, iron=1), thing(char=2, hot=1), thing(wall=1.6, char=2, hot=1)
    for i in range(5):   # a burnt house's corner: log walls of falling height, black ends still glowing
        broken['wall'].box((3.6 - 0.62 * i, 0.34, 0.34), (-0.31 * i, 0.34 * i, 0))
        broken['wall'].box((0.34, 0.34, 2.6 - 0.45 * i), (-1.63, 0.34 * i, -1.3 + 0.22 * i))
        broken['char'].box((0.16, 0.30, 0.36), (1.80 - 0.93 * i + 0.0, 0.34 * i + 0.02, 0))
        broken['hot'].box((0.04, 0.10, 0.30), (1.89 - 0.93 * i, 0.34 * i + 0.10, 0))
    for x, z, t in ((-1.63, 0, 6), (1.2, -2.2, -14), (-1.5, -2.6, 4)):
        broken['char'].box((0.26, 3.3, 0.26), (x, 0, z), (0, 0, t), 0.8)
    broken['char'].box((0.2, 3.8, 0.2), (1.6, 2.4, -1.0), (8, 0, 74))
    for x in (-1.5, 0, 1.5):
        fence['wall'].box((0.16, 1.15 + 0.1 * (x == 0), 0.16), (x, 0, 0), (0, 0, 3 * x), 0.8)
    for y, t in ((0.42, 0), (0.80, 4)):
        fence['wall'].box((3.3, 0.14, 0.07), (0, y, 0.1), (0, 0, t))
    cart['wall'].box((2.0, 0.10, 1.1), (0, 0.62, 0), (0, 0, -9))
    for z in (-0.52, 0.52):
        cart['wall'].box((2.0, 0.38, 0.07), (0, 0.70, z), (0, 0, -9))
        cart['wall'].box((1.6, 0.09, 0.09), (1.7, 0.30, z * 0.7), (0, 0, -9))
        for k in range(10):   # the wheels: a ring of pieces and spokes
            a = 2 * math.pi * k / 10
            cart['iron'].box((0.32, 0.07, 0.10), (-0.35 + 0.47 * math.sin(a), 0.50 + 0.47 * math.cos(a), z * 1.25), (0, 0, -math.degrees(a)))
            if k % 2:
                cart['wall'].box((0.06, 0.46, 0.06), (-0.35, 0.50, z * 1.25), (0, 0, -math.degrees(a)))
    for k, (x, z, y, t) in enumerate(((0, 0, 0.0, 10), (0.35, 0.1, 0.14, 62), (-0.3, -0.15, 0.10, -48), (0.1, 0.25, 0.22, 100))):
        beams['char'].box((1.9 - 0.2 * k, 0.17, 0.2), (x, y, z), (0, t, 5 * (k % 2)))
        beams['hot'].box((0.5, 0.05, 0.215), (x + 0.2, y + 0.06, z), (0, t, 5 * (k % 2)))
    logs['wall'].lathe([(0.22, 0), (0.24, 1.2), (0.22, 2.4)], (1.2, 0.22, 0), (0, 0, 90), 10)
    logs['wall'].lathe([(0.20, 0), (0.21, 1.1), (0.20, 2.2)], (1.1, 0.21, 0.44), (0, 4, 90), 10)
    logs['wall'].lathe([(0.20, 0), (0.21, 1.0), (0.20, 2.1)], (1.05, 0.58, 0.2), (0, -3, 90), 10)
    del logs['wood_dark']
    return {'broken_house': broken, 'fence': fence, 'cart': cart, 'burnt_beams': beams, 'logs': logs}


def tree(h, r, seed):
    rnd = np.random.default_rng(seed)
    ph = rnd.random(4) * 6.28
    p = thing(wall=2.4, top=2.2)
    rows = [0, 0.25, 0.7, 1.5, 3, 5, 7.5, h]
    roots = lambda t, y: 1 + max(0, 1 - y / 1.7) ** 2 * (0.85 * max(0, math.sin(t * 5 + ph[0])) ** 2 + 0.25) + 0.07 * math.sin(3 * t + y + ph[1])
    p['wall'].lathe([(r * (1.05 - 0.4 * y / h), y) for y in rows], sides=20, bend=roots)
    for k in range(4):   # boughs high over the fight, with heavy leaves
        a, y = ph[0] + k * 1.7, h * (0.58 + 0.1 * k)
        p['wall'].lathe([(r * 0.34, 0), (r * 0.16, 2.6)], (0, y, 0), (58, math.degrees(a), 0), 7)
        x, z = 2.4 * math.sin(a), 2.4 * math.cos(a)
        p['top'].rock((1.9, 0.95, 1.7), (x, y + 1.3, z), seed * 10 + k, 10, 6)
    p['top'].rock((2.6, 1.5, 2.6), (0, h + 0.5, 0), seed * 10 + 9, 11, 7)
    return p


def forest():
    root, bush, fallen = thing(wall=1.4), thing(top=1.6), thing(wall=1.8, top=1.5)
    for k, (x, s) in enumerate(((0, 1.0), (1.3, 0.7), (-1.1, 0.8))):   # roots that come out of the ground and go in again
        for i in range(8):
            a = math.pi * i / 8
            root['wall'].lathe([(0.17 * s, 0), (0.17 * s, 0.52 * s)], (x + 1.0 * s * -math.cos(a), 0.62 * s * math.sin(a) - 0.05, 0.3 * k), (0, 25 * k, -90 + math.degrees(a)), 7)
    for k, (x, y, z, s) in enumerate(((0, 0.35, 0, 0.7), (0.7, 0.25, 0.2, 0.5), (-0.6, 0.22, 0.15, 0.48))):
        bush['top'].rock((s, s * 0.75, s * 0.9), (x, y, z), 40 + k, 10, 6)
    fallen['wall'].lathe([(0.55, 0), (0.5, 1.5), (0.46, 3.4), (0.42, 4.4), (0.3, 4.4)], (2.2, 0.45, 0), (0, 0, 90), 14)
    fallen['top'].rock((0.9, 0.16, 0.42), (0.4, 0.94, 0), 51, 9, 5)
    return {'tree_a': tree(9.5, 0.75, 1), 'tree_b': tree(8.0, 0.55, 2), 'roots': root, 'bush': bush, 'fallen_tree': fallen}


def candles_on(p, spots, flame):
    for x, y, z, h in spots:
        p['wax'].lathe([(0.055, 0), (0.05, h), (1e-7, h)], (x, y, z), sides=8)
        p[flame].lathe([(1e-7, 0), (0.028, 0.035), (0.018, 0.08), (1e-7, 0.14)], (x, y + h, z), sides=7)


def crypt():
    grave, cross, coffin, arch, light = thing(top=1.6), thing(top=1.6), thing(top=1.8, gold=1), thing(wall=3.0, top=2), thing(iron=1, wax=1, flame_blue=1)
    grave['top'].box((1.1, 0.22, 0.6))
    grave['top'].box((0.85, 0.9, 0.24), (0, 0.22, 0), (-6, 0, 3))
    grave['top'].lathe([(0.425, -0.12), (0.425, 0.12), (1e-7, 0.12)], (-0.05, 1.10, -0.10), (84, 0, 0), 14)
    cross['top'].box((0.8, 0.3, 0.6))
    cross['top'].box((0.24, 1.6, 0.2), (0, 0.3, 0), (0, 0, -5), 0.85)
    cross['top'].box((0.95, 0.22, 0.2), (0.09, 1.25, 0), (0, 0, -5))
    coffin['top'].box((2.5, 0.28, 1.25))
    coffin['top'].box((2.2, 0.62, 0.95), (0, 0.28, 0))
    coffin['top'].box((2.45, 0.2, 1.15), (0.16, 0.90, 0.12), (0, 7, 0), 0.9)
    coffin['gold'].box((0.12, 0.03, 0.8), (0.16, 1.10, 0.12), (0, 7, 0))
    coffin['gold'].box((0.9, 0.03, 0.12), (0.16, 1.10, 0.12), (0, 7, 0))
    for s in (-1, 1):   # a skull wall with a bow over the way through
        arch['wall'].box((1.6, 4.4, 1.0), (s * 2.6, 0, 0))
        arch['top'].box((1.9, 0.35, 1.3), (s * 2.6, 4.4, 0))
    for k in range(9):
        a = math.pi * (k + 0.5) / 9
        arch['top'].box((0.72, 0.62, 1.05), (1.95 * -math.cos(a), 3.3 + 1.95 * math.sin(a) - 0.3, 0), (0, 0, 90 - math.degrees(a)))
    light['iron'].lathe([(0.26, 0), (0.05, 0.08), (0.035, 1.35), (0.05, 1.4)], sides=9)
    for x in (-0.32, 0, 0.32):
        light['iron'].lathe([(0.02, 0), (0.09, 0.08)], (x, 1.36, 0), sides=8)
    light['iron'].box((0.68, 0.05, 0.05), (0, 1.36, 0))
    candles_on(light, [(-0.32, 1.42, 0, 0.18), (0, 1.42, 0, 0.26), (0.32, 1.42, 0, 0.14)], 'flame_blue')
    return {'grave': grave, 'cross': cross, 'coffin': coffin, 'skull_arch': arch, 'candle_stand': light, 'pillar': pillar('top', 0.55, 7.0), 'pillar_broken': pillar('top', 0.55, 2.8, broken=True)}


def cave():
    def spike(h, r, seed):
        rnd = np.random.default_rng(seed)
        ph = rnd.random(3) * 6.28
        p = thing(wall=2.2)
        rows = [0, 0.12, 0.3, 0.5, 0.72, 0.9, 1.0]
        p['wall'].lathe([(r * (1 - f) ** 0.8 * (1.15 if f == 0 else 1) + 0.02, h * f) for f in rows], sides=13, bend=lambda t, y: 1 + 0.16 * math.sin(3 * t + ph[0] + y) + 0.09 * math.sin(7 * t + ph[1]))
        return p
    column, shrooms, rocks = thing(wall=2.6), thing(wax=1, cap=1, teal=1), thing(top=2.0)
    column['wall'].lathe([(1.7, 0), (1.15, 0.8), (0.78, 2.2), (0.62, 4.0), (0.80, 5.8), (1.3, 7.2), (2.4, 8.4)], sides=18, bend=lambda t, y: 1 + 0.13 * math.sin(4 * t + y * 0.6) + 0.06 * math.sin(9 * t))
    for x, z, h, r in ((0, 0, 1.15, 0.46), (0.55, 0.25, 0.70, 0.30), (-0.45, 0.3, 0.52, 0.25), (0.2, 0.5, 0.32, 0.16)):
        shrooms['wax'].lathe([(0.09 * r / 0.3, 0), (0.06 * r / 0.3, h)], (x, 0, z), (0, 0, 4 * x), 9)
        shrooms['cap'].lathe([(r, -0.03), (r * 0.98, 0.06), (r * 0.72, r * 0.48), (1e-7, r * 0.68)], (x, h, z), sides=14)
        shrooms['teal'].lathe([(1e-7, 0.02), (r * 0.98, -0.03)][::-1], (x, h, z), sides=14)
    for k, (x, z, s) in enumerate(((0, 0, 0.8), (1.0, 0.3, 0.5), (-0.8, 0.4, 0.42))):
        rocks['top'].rock((s, s * 0.7, s * 0.85), (x, s * 0.35, z), 60 + k)
    return {'column': column, 'spike_big': spike(3.4, 0.8, 1), 'spike': spike(1.7, 0.45, 2), 'mushrooms': shrooms, 'rocks': rocks}


def crystal():
    big, small, stand = thing(violet=1, cyan=1, top=2), thing(violet=1, cyan=1), thing(pale=1, cyan=1)
    for part, r, h, x, z, tx, tz in (('violet', 0.62, 4.6, 0, 0, 2, 5), ('violet', 0.42, 3.0, 0.7, 0.2, 4, -20), ('cyan', 0.34, 2.4, -0.65, 0.25, 10, 22), ('violet', 0.30, 1.8, 0.15, 0.75, 26, -4), ('cyan', 0.2, 1.1, 1.1, 0.6, 24, -34)):
        big[part].gem(r, h, (x, -0.15, z), (tx, 0, tz))
    big['top'].rock((1.35, 0.35, 1.1), (0.1, 0.05, 0.2), 71)
    for part, r, h, x, z, tx, tz in (('cyan', 0.2, 1.25, 0, 0, 4, 6), ('violet', 0.15, 0.85, 0.28, 0.1, 8, -24), ('violet', 0.13, 0.7, -0.25, 0.12, 14, 24)):
        small[part].gem(r, h, (x, -0.05, z), (tx, 0, tz))
    stand['pale'].lathe([(0.62, 0), (0.62, 0.18), (0.36, 0.26), (0.28, 1.05), (0.5, 1.15), (0.5, 1.25), (1e-7, 1.25)], sides=8, smooth=False)
    stand['cyan'].gem(0.2, 0.62, (0, 1.52, 0))
    return {'crystal_big': big, 'crystal_small': small, 'crystal_stand': stand, 'pillar': pillar('pale', 0.5, 6.5, sides=16), 'pillar_broken': pillar('pale', 0.5, 2.6, broken=True, sides=16)}


def shadow():
    spire, throne, brazier, floating = thing(wall=2.6, obsidian=1), thing(obsidian=1, gold=1, purple_fire=1), thing(iron=1, purple_fire=1), thing(top=2.0)
    for r, h, x, z, tx, tz in ((0.9, 7.5, 0, 0, 0, 3), (0.55, 4.6, 1.0, 0.3, 3, -9), (0.5, 3.6, -0.9, 0.4, 6, 11)):
        spire['wall'].gem(r, h, (x, -0.1, z), (tx, 20 * x, tz), 5)
    spire['obsidian'].gem(0.3, 2.0, (0.4, -0.1, 1.0), (16, 0, -8), 5)
    for k in range(3):
        throne['obsidian'].box((4.4 - 0.8 * k, 0.28, 3.2 - 0.6 * k), (0, 0.28 * k, 0))
    throne['obsidian'].box((1.5, 0.6, 1.1), (0, 0.84, 0.1))
    throne['obsidian'].box((1.5, 2.9, 0.3), (0, 0.84, -0.55), (-4, 0, 0))
    for s in (-1, 1):
        throne['obsidian'].box((0.26, 1.0, 1.1), (s * 0.78, 0.84, 0.1))
        throne['gold'].box((0.30, 0.07, 1.16), (s * 0.78, 1.84, 0.1))
        throne['obsidian'].gem(0.24, 1.7, (s * 0.62, 3.6, -0.75), (-4, 0, -s * 10), 4)
    throne['obsidian'].gem(0.3, 2.3, (0, 3.6, -0.75), (-4, 0, 0), 4)
    throne['purple_fire'].gem(0.13, 0.4, (0, 3.1, -0.52), (-4, 0, 0), 4)
    brazier['iron'].lathe([(0.34, 0), (0.10, 0.12), (0.08, 0.95), (0.16, 1.05), (0.44, 1.28), (0.40, 1.28), (0.2, 1.12), (1e-7, 1.12)], sides=10)
    brazier['purple_fire'].rock((0.26, 0.10, 0.26), (0, 1.2, 0), 80, 8, 4)
    for k, (x, y, z, s) in enumerate(((0, 0, 0, 0.8), (1.5, 0.9, 0.2, 0.42), (-1.2, 0.6, -0.3, 0.36), (0.4, 1.5, -0.4, 0.25))):
        floating['top'].rock((s, s * 0.62, s * 0.8), (x, y, z), 90 + k)
    return {'spire': spire, 'throne': throne, 'brazier': brazier, 'floating_rocks': floating, 'pillar': pillar('wall', 0.55, 7.0, sides=8), 'pillar_broken': pillar('wall', 0.55, 2.6, broken=True, sides=8)}


def lava():
    rocks, spike, pool = thing(wall=2.0), thing(wall=2.2, lava=1), thing(wall=1.5, lava=1)
    for k, (x, z, s) in enumerate(((0, 0, 1.0), (1.2, 0.3, 0.6), (-1.0, 0.45, 0.5))):
        rocks['wall'].rock((s, s * 0.75, s * 0.9), (x, s * 0.35, z), 100 + k)
    for r, h, x, z, tz in ((0.9, 5.2, 0, 0, 4), (0.6, 3.4, 1.0, 0.2, -10), (0.5, 2.2, -0.9, 0.4, 14)):
        spike['wall'].gem(r, h, (x, -0.1, z), (0, 30 * x, tz), 6)
    spike['lava'].rock((1.7, 0.10, 1.2), (0, 0.0, 0.3), 110, 11, 4)
    pool['lava'].lathe([(1.5, 0.02), (1e-7, 0.03)], sides=16, bend=lambda t, y: 1 + 0.16 * math.sin(3 * t) + 0.08 * math.sin(5 * t + 1))
    for k in range(11):
        a = 2 * math.pi * k / 11
        r = 1.55 * (1 + 0.16 * math.sin(3 * a) + 0.08 * math.sin(5 * a + 1))
        pool['wall'].rock((0.30, 0.18, 0.26), (r * math.sin(a), 0.03, r * math.cos(a)), 120 + k, 7, 4)
    return {'rocks': rocks, 'spike': spike, 'lava_pool': pool}


def sand():
    obelisk, statue, dune, wall = thing(ground=2, gold=1), thing(top=1.6, gold=1), thing(ground=5), thing(top=2.2)
    obelisk['ground'].box((1.7, 0.4, 1.7))
    obelisk['ground'].box((1.05, 5.4, 1.05), (0, 0.4, 0), (0, 0, 0), 0.68)
    obelisk['gold'].box((0.74, 0.72, 0.74), (0, 5.8, 0), (0, 0, 0), 0.02)
    statue['top'].box((1.7, 0.7, 2.6))   # a resting beast: its body, legs and a crowned head
    statue['top'].box((1.05, 0.95, 1.9), (0, 0.7, -0.25), (0, 0, 0), 0.8)
    for s in (-1, 1):
        statue['top'].box((0.32, 0.34, 1.3), (s * 0.42, 0.7, 0.85))
    statue['top'].box((0.75, 0.95, 0.7), (0, 1.45, 0.65), (-6, 0, 0), 0.8)
    statue['gold'].box((1.05, 0.75, 0.42), (0, 1.55, 0.40), (0, 0, 0), 0.7)
    statue['gold'].box((0.62, 0.12, 0.62), (0, 2.38, 0.60))
    dune['ground'].lathe([(4.0, -0.1), (2.8, 0.18), (1.4, 0.55), (1e-7, 0.72)], sides=20, bend=lambda t, y: 1 + 0.25 * math.sin(t + 0.6) + 0.1 * math.sin(3 * t))
    for i in range(6):
        for k in range(6 - i if i > 1 else 6):
            wall['top'].box((0.78, 0.5, 0.7), (-2.0 + 0.8 * k + 0.4 * (i % 2), 0.5 * i, 0), (0, (i * 7 + k * 5) % 5 - 2, 0))
    return {'obelisk': obelisk, 'statue': statue, 'dune': dune, 'broken_wall': wall, 'pillar': pillar('top', 0.6, 6.2), 'pillar_broken': pillar('top', 0.6, 2.8, broken=True)}


def ice():
    shards, pine, rocks = thing(ice=1, snow=1), thing(char=1, snow=1, leaf=1), thing(wall=2.0, snow=1)
    for r, h, x, z, tx, tz in ((0.6, 4.4, 0, 0, 2, 6), (0.42, 2.9, 0.75, 0.2, 4, -18), (0.36, 2.2, -0.7, 0.25, 9, 21), (0.24, 1.3, 0.2, 0.8, 24, -5)):
        shards['ice'].gem(r, h, (x, -0.1, z), (tx, 0, tz))
    shards['snow'].rock((1.5, 0.22, 1.2), (0, 0.0, 0.2), 130, 11, 5)
    pine['char'].lathe([(0.2, 0), (0.12, 1.6)], sides=8)
    for k in range(4):
        r, y = 1.35 - 0.28 * k, 0.9 + 0.95 * k
        pine['leaf'].lathe([(r, y), (r * 0.25, y + 1.15)], sides=10, bend=lambda t, y2: 1 + 0.12 * math.sin(5 * t))
        pine['snow'].lathe([(r * 0.80, y + 0.36), (r * 0.27, y + 1.17)], sides=10, bend=lambda t, y2: 1 + 0.12 * math.sin(5 * t))
    for k, (x, z, s) in enumerate(((0, 0, 0.9), (1.1, 0.25, 0.55))):
        rocks['wall'].rock((s, s * 0.7, s * 0.9), (x, s * 0.32, z), 140 + k)
        rocks['snow'].rock((s * 0.78, s * 0.22, s * 0.7), (x, s * 0.88, z), 145 + k, 9, 5)
    return {'ice_shards': shards, 'pine': pine, 'rocks': rocks}


def flat_patch(mesh, edge, y, far):
    """A flat strip from the line `edge` (x, z points, left to right) back to z = far"""
    for (xa, za), (xb, zb) in zip(edge, edge[1:]):
        q = [(xa, y, za), (xb, y, zb), (xb, y, far), (xa, y, far)]
        mesh.quad(q, [(p[0] / mesh.uvm, p[2] / mesh.uvm) for p in q])


def shore(x):   # the waterline: across behind the last fighter, coming forward on both sides
    return -17.0 + 0.045 * min(abs(x), 16) ** 1.9 + 0.5 * math.sin(x * 0.55) + 0.25 * math.sin(x * 1.3 + 1)


def palm(h, lean, seed):
    p, rnd = thing(trunk=1, palm=1, wood_dark=1), np.random.default_rng(seed)
    x, y, n = 0.0, 0.0, 9
    for k in range(n):   # the trunk: rings, each a little further over
        a = lean * k / n
        p['trunk'].lathe([(0.20 - 0.010 * k, 0), (0.165 - 0.010 * k, h / n + 0.03)], (x, y, 0), (0, 0, -a), 9)
        x, y = x + h / n * math.sin(math.radians(a)), y + h / n * math.cos(math.radians(a))
    for k in range(9):   # the leaves: a rib of short pieces bending down, leaflets on both sides
        t, tilt = 40 * k + 12 * rnd.random(), 18 + 16 * rnd.random()
        at, m = np.array([x, y, 0.0]), None
        for i in range(7):
            m = turned((tilt + 13 * i, t, 0))   # (y up turned over toward its way)
            step, side, w = m @ np.array([0, 0.0, 0.42]), m @ np.array([1.0, 0, 0]), 0.46 * math.sin(math.pi * (i + 0.8) / 8.2)
            down = np.array([0, -0.30 * w, 0])
            for s in (-1, 1):
                q = [at, at + step, at + step * 1.25 + side * s * w + down, at + step * 0.35 + side * s * w + down]
                p['palm'].quad(q if s < 0 else q[::-1])
                p['palm'].quad((q if s < 0 else q[::-1])[::-1])
            at = at + step
    for a in (0.4, 2.5, 4.4):
        p['wood_dark'].rock((0.15, 0.16, 0.15), (x + 0.2 * math.sin(a), y - 0.16, 0.2 * math.cos(a)), seed + int(a * 9), 8, 6)
    return p


def ocean():
    sea, reef, boat, corals, rocks, chest = thing(water=4.0, foam=1), thing(wall=2.4, top=2.0), thing(boat_red=1, trunk=1, marble=1), thing(coral=1, coral_b=1, top=1), thing(top=1.8), thing(trunk=1, gold=1, wood_dark=1)
    line = [(x, shore(x)) for x in np.linspace(-34, 34, 69)]
    flat_patch(sea['water'], line, 0.03, -40)
    for (xa, za), (xb, zb) in zip(line, line[1:]):   # the foam on the waterline, and a wave behind it
        for back, w in ((0.0, 0.28 + 0.12 * math.sin(xa * 1.7)), (1.7 + 0.4 * math.sin(xa * 0.6), 0.12)):
            sea['foam'].quad([(xa, 0.045, za + 0.1 - back), (xb, 0.045, zb + 0.1 - back), (xb, 0.045, zb - w - back), (xa, 0.045, za - w - back)])
    reef['wall'].rock((1.5, 3.2, 1.2), (0, 1.3, 0), 201, 11, 8)
    reef['wall'].rock((1.0, 1.9, 0.9), (1.3, 0.7, 0.3), 202, 10, 7)
    reef['top'].rock((0.8, 0.8, 0.8), (-1.2, 0.3, 0.6), 203)
    for i in range(12):   # an old rowing boat, pulled up on the sand
        a, b = -1 + i / 6, -1 + (i + 1) / 6
        wa, wb = 0.62 * (1 - abs(a) ** 2.6), 0.62 * (1 - abs(b) ** 2.6)
        for s in (-1, 1):
            up = [(1.7 * a, 0.62 + 0.18 * a * a, s * wa), (1.7 * b, 0.62 + 0.18 * b * b, s * wb), (1.6 * b, 0.05, s * wb * 0.5), (1.6 * a, 0.05, s * wa * 0.5)]
            mid = [tuple(0.55 * p + 0.45 * q for p, q in zip(up[k], up[3 - k])) for k in (0, 1)]
            for part, q in (('boat_red', [up[0], up[1], mid[1], mid[0]]), ('marble', [mid[0], mid[1], up[2], up[3]])):   # a red rim on a white hull
                boat[part].quad(q)
                boat[part].quad(q[::-1])
        for q in ([(1.6 * a, 0.10, -wa * 0.5), (1.6 * a, 0.10, wa * 0.5), (1.6 * b, 0.10, wb * 0.5), (1.6 * b, 0.10, -wb * 0.5)],):
            boat['trunk'].quad(q)
    for x in (-0.6, 0.5):
        boat['trunk'].box((0.26, 0.05, 1.0), (x, 0.46, 0))
    boat['marble'].box((0.05, 0.05, 2.3), (0.1, 0.70, 0.2), (12, 62, 0))
    for part, x, z, s in (('coral', 0, 0, 1.0), ('coral_b', 0.75, 0.3, 0.7), ('coral', -0.65, 0.35, 0.55)):
        corals[part].lathe([(0.11 * s, 0), (0.08 * s, 0.5 * s)], (x, 0, z), sides=8)
        for a, l, h in ((0, 24, 0.75), (70, 36, 0.60), (140, 20, 0.85), (205, 38, 0.58), (280, 28, 0.70)):
            corals[part].lathe([(0.065 * s, 0), (0.045 * s, h * 0.7 * s), (0.055 * s, h * s), (1e-7, h * s + 0.05 * s)], (x, 0.38 * s, z), (l, a, 0), 7)
    corals['top'].rock((0.9, 0.22, 0.7), (0, 0.02, 0.1), 210)
    for k, (x, z, s) in enumerate(((0, 0, 0.8), (1.0, 0.3, 0.5), (-0.8, 0.4, 0.36))):
        rocks['top'].rock((s, s * 0.6, s * 0.85), (x, s * 0.25, z), 220 + k)
    chest['trunk'].box((1.0, 0.5, 0.62), (0, -0.05, 0), (4, 0, 7))   # half in the sand
    chest['trunk'].lathe([(0.31, -0.5), (0.31, 0.5)], (-0.02, 0.44, 0), (0, 0, 97), 12)
    for x in (-0.34, 0.34):
        chest['gold'].box((0.09, 0.54, 0.66), (x, -0.06, 0), (4, 0, 7))
    chest['gold'].box((0.16, 0.18, 0.06), (-0.03, 0.32, 0.33), (4, 0, 7))
    return {'sea': sea, 'palm_a': palm(4.6, 26, 1), 'palm_b': palm(3.6, -30, 2), 'reef': reef, 'boat': boat, 'corals': corals, 'rocks': rocks, 'old_chest': chest}


def sky():
    clouds, edge, puff, isle, arch, lamp, flag, vase = (thing(clouds=16.0), thing(marble=2, gold=1, wall=2.4), thing(cloud=1), thing(wall=2.4, grass=1, blossom=1, trunk=1, marble=1),
                                                        thing(marble=2, gold=1), thing(gold=1, glow_gold=1, marble=1), thing(gold=1, banner=1), thing(marble=1, gold=1, grass=1, blossom=1))
    q = [(-60, -3.2, 40), (60, -3.2, 40), (60, -3.2, -60), (-60, -3.2, -60)]
    clouds['clouds'].quad(q, [(p[0] / 16, p[2] / 16) for p in q])
    x0, x1, z0, z1 = PLACES['sky']['deck']
    for x in (x0, x1):   # the terrace's sides: a marble curb with a gold line, the cliff under it
        s = 1 if x > 0 else -1
        edge['marble'].box((0.5, 0.26, z1 - z0), (x, 0, (z0 + z1) / 2))
        edge['gold'].box((0.12, 0.05, z1 - z0), (x, 0.26, (z0 + z1) / 2))
        w = [(x + s * 0.2, 0, z1), (x + s * 0.2, 0, z0), (x - s * 0.9, -4, z0), (x - s * 0.9, -4, z1)]
        edge['wall'].quad(w if s < 0 else w[::-1])
    edge['marble'].box((x1 - x0 + 0.5, 0.26, 0.5), (0, 0, z0))
    edge['gold'].box((x1 - x0 + 0.5, 0.05, 0.12), (0, 0.26, z0))
    for k, (x, y, z, r) in enumerate(((0, 0, 0, 1.5), (1.5, -0.2, 0.2, 1.05), (-1.45, -0.25, 0.1, 1.15), (0.6, 0.55, -0.3, 1.1), (-0.6, 0.45, 0.5, 0.95), (2.4, -0.45, 0.0, 0.65), (-2.4, -0.5, 0.2, 0.7))):
        puff['cloud'].lathe([(max(1e-7, math.sin(math.pi * i / 9)) * r, -math.cos(math.pi * i / 9) * r * 0.72) for i in range(10)], (x, y, z), sides=16)
    isle['wall'].lathe([(1e-7, -3.0), (0.5, -2.2), (1.3, -1.2), (2.1, -0.35), (2.3, 0.0), (2.1, 0.05)], sides=14, bend=lambda t, y: 1 + 0.14 * math.sin(3 * t + y) + 0.08 * math.sin(7 * t))
    isle['grass'].lathe([(2.25, -0.05), (2.0, 0.18), (1.0, 0.32), (1e-7, 0.36)], sides=14, bend=lambda t, y: 1 + 0.14 * math.sin(3 * t) + 0.08 * math.sin(7 * t))
    isle['trunk'].lathe([(0.22, 0.2), (0.14, 1.7)], (-0.7, 0, 0), (0, 0, 4), 8)
    for k, (x, y, z, r) in enumerate(((-0.8, 2.3, 0, 1.0), (-0.1, 2.0, 0.3, 0.7), (-1.5, 1.95, 0.2, 0.72), (-0.7, 2.9, -0.1, 0.65))):
        isle['blossom'].rock((r, r * 0.8, r), (x, y, z), 230 + k, 10, 7)
    for x in (0.7, 1.4):
        isle['marble'].lathe([(0.14, 0.2), (0.11, 1.5 - 0.5 * (x > 1)), (0.16, 1.55 - 0.5 * (x > 1)), (1e-7, 1.55 - 0.5 * (x > 1))], (x, 0, 0.3), sides=10)
    for s in (-1, 1):   # the gate at the terrace's far end
        for part, mesh in pillar('marble', 0.42, 5.4, sides=16).items():
            b = len(arch[part].pos)
            arch[part].pos += [(p[0] + s * 2.7, p[1], p[2]) for p in mesh.pos]
            arch[part].nor += mesh.nor
            arch[part].uv += mesh.uv
            arch[part].idx += [b + i for i in mesh.idx]
        arch['gold'].lathe([(0.52, 0), (0.52, 0.16)], (s * 2.7, 4.55, 0), sides=16)
    arch['marble'].box((7.4, 0.6, 1.2), (0, 5.4, 0))
    arch['gold'].box((7.5, 0.12, 1.3), (0, 6.0, 0))
    arch['marble'].quad([(-3.7, 6.12, 0.5), (3.7, 6.12, 0.5), (0, 7.5, 0.5)])
    arch['gold'].gem(0.32, 1.1, (0, 7.4, 0.2), (0, 0, 0), 8)
    lamp['marble'].box((0.6, 0.3, 0.6))
    lamp['gold'].lathe([(0.16, 0.3), (0.06, 0.45), (0.05, 2.1), (0.22, 2.2), (0.26, 2.3), (0.1, 2.3)], sides=10)
    lamp['glow_gold'].lathe([(1e-7, 2.28), (0.2, 2.42), (0.24, 2.6), (0.14, 2.8), (1e-7, 2.88)], sides=12)
    flag['gold'].lathe([(0.12, 0), (0.05, 0.1), (0.04, 3.8), (1e-7, 4.0)], sides=8)
    flag['gold'].box((1.0, 0.06, 0.06), (0.45, 3.6, 0))
    cloth = [(0.08, 3.6, 0), (0.90, 3.6, 0), (0.90, 1.8, 0.05), (0.49, 1.35, 0.06), (0.08, 1.8, 0.05)]
    flag['banner'].quad(cloth)
    flag['banner'].quad(cloth[::-1])
    flag['gold'].gem(0.17, 0.4, (0.49, 2.55, 0.05), (0, 0, 0), 4)
    vase['marble'].lathe([(0.26, 0), (0.18, 0.12), (0.34, 0.45), (0.38, 0.7), (0.24, 0.88), (0.32, 0.98), (0.26, 0.98), (1e-7, 0.9)], sides=14)
    vase['gold'].lathe([(0.375, 0.64), (0.395, 0.70), (0.375, 0.76)], sides=14)
    vase['grass'].rock((0.42, 0.28, 0.42), (0, 1.08, 0), 240, 9, 6)
    for k in range(6):
        vase['blossom'].rock((0.11, 0.09, 0.11), (0.3 * math.sin(k * 1.05), 1.24 + 0.06 * (k % 2), 0.3 * math.cos(k * 1.05)), 241 + k, 7, 5)
    return {'cloud_sea': clouds, 'terrace': edge, 'cloud': puff, 'isle': isle, 'gate': arch, 'lamp': lamp, 'flag': flag, 'vase': vase,
            'pillar': pillar('marble', 0.45, 5.0, sides=16), 'pillar_broken': pillar('marble', 0.45, 2.4, broken=True, sides=16)}


# ---------------------------------------------------------------- the files

def look_material(glb, look, part, rough, tint=None, size=512):
    folder = LOOKS / look
    colour, normal = Image.open(folder / (part + '_c.jpg')).resize((size, size), Image.LANCZOS), Image.open(folder / (part + '_n.jpg')).resize((size, size), Image.LANCZOS)
    pbr = {'baseColorTexture': {'index': glb.picture(colour)}, 'metallicFactor': 0.0, 'roughnessFactor': rough}
    if tint:
        pbr['baseColorFactor'] = [*tint, 1.0]
    return glb.material(part, pbrMetallicRoughness=pbr, normalTexture={'index': glb.picture(normal, 80)})


def flat_material(glb, name):
    colour, metal, rough, light = FLAT[name]
    m = {'pbrMetallicRoughness': {'baseColorFactor': [*colour, 1.0], 'metallicFactor': float(metal), 'roughnessFactor': rough}}
    if light:
        top = max(light)
        m['emissiveFactor'] = [c / top for c in light]
        m['extensions'] = {'KHR_materials_emissive_strength': {'emissiveStrength': top}}
    return glb.material(name, **m)


def seen_material(glb, name):
    file, colour, rough, light = SEEN[name]
    picture = glb.picture(Image.open(SCENERY / (file + '_c.jpg')))
    top = max(light)
    return glb.material(name, pbrMetallicRoughness={'baseColorTexture': {'index': picture}, 'baseColorFactor': [*colour, 1.0], 'metallicFactor': 0.0, 'roughnessFactor': rough},
                        normalTexture={'index': glb.picture(Image.open(SCENERY / (file + '_n.jpg')), 88)}, emissiveTexture={'index': picture}, emissiveFactor=[c / top for c in light],
                        extensions={'KHR_materials_emissive_strength': {'emissiveStrength': top}})


def make(place):
    at, out = PLACES[place], OUT / place
    out.mkdir(parents=True, exist_ok=True)
    # the ground
    g = Glb()
    x0, x1, z0, z1 = at.get('deck', (-GROUND_M / 2, GROUND_M / 2, -GROUND_M / 2, GROUND_M / 2))
    w, d = (x1 - x0) / REPEAT_M, (z1 - z0) / REPEAT_M
    ground = Mesh()
    ground.quad([(x0, 0, z1), (x1, 0, z1), (x1, 0, z0), (x0, 0, z0)], [(0, d), (w, d), (w, 0), (0, 0)])
    g.node('ground', {look_material(g, at['look'], 'ground', at['wet'], at.get('tint')): ground})
    g.write(out / 'ground.glb')
    # the painted view
    art = Image.open(VIEWS / ('%s_%d.png' % (place, at['view']))).convert('RGB')
    a = np.asarray(art, float)
    alpha = np.clip(np.linspace(0, 1, a.shape[0]) / 0.22, 0, 1) ** 1.2   # its top, into the sky
    side = np.clip(np.minimum(np.linspace(0, 1, a.shape[1]), np.linspace(1, 0, a.shape[1])) / 0.06, 0, 1)
    cover = Image.fromarray((np.outer(alpha, side) * 255).astype(np.uint8))
    f = Glb()
    colour = f.picture(art, 86, edge=True)
    mask = Image.new('RGBA', (256, 128))
    mask.putalpha(cover.resize((256, 128), Image.LANCZOS))
    m = f.material('far', alphaMode='BLEND', doubleSided=True, emissiveFactor=[1, 1, 1], emissiveTexture={'index': colour},
                   extensions={'KHR_materials_emissive_strength': {'emissiveStrength': GLOW}},
                   pbrMetallicRoughness={'baseColorFactor': [0, 0, 0, 1], 'baseColorTexture': {'index': f.picture(mask, edge=True)}, 'metallicFactor': 0.0, 'roughnessFactor': 1.0})
    arc, steps = Mesh(), 40
    low = 1.6 - FAR_TALL * (1 - at['horizon'])
    for i in range(steps):
        q, uv = [], []
        for k, y, v in ((i, low, 1), (i + 1, low, 1), (i + 1, low + FAR_TALL, 0), (i, low + FAR_TALL, 0)):
            t = math.radians(FAR_DEG) * (k / steps - 0.5)
            q.append((FAR_R * math.sin(t), y, -FAR_R * math.cos(t)))
            uv.append((k / steps, v))
        arc.quad(q, uv)
    f.node('far', {m: arc})
    f.write(out / 'far.glb')
    # the sky: the painting's rows of colour, all round, a little of its own left and right in them
    soft = np.asarray(art.resize((64, 27), Image.BOX).filter(ImageFilter.GaussianBlur(2)), float)
    round_ = np.concatenate([soft, soft[:, ::-1]], 1)   # turned over: no seam
    horizon = int(round(27 * at['horizon']))
    sky = np.zeros((64, 128, 3))
    for y in range(64):
        e = (31.5 - y) / 31.5   # 1 straight up .. -1 straight down
        row = round_[max(0, int(round(horizon * (1 - min(1, e * 2.2)))))] if e >= 0 else round_[min(26, horizon + int(round(-e * 8)))] * (1 + 0.6 * e)
        plain = row.mean(0)
        sky[y] = plain + (row - plain) * max(0.0, 1 - abs(e) * 1.4)
    sky = np.roll(sky, 32, axis=1)
    Image.fromarray(np.clip(sky, 0, 255).astype(np.uint8)).resize((1024, 512), Image.BICUBIC).filter(ImageFilter.GaussianBlur(6)).save(out / 'sky.jpg', quality=88)
    # the things
    k = Glb()
    made, count = {}, 0
    for name, parts in globals()[place]().items():
        use = {}
        for part, mesh in parts.items():
            if not mesh.idx:
                continue
            if part not in made:
                made[part] = flat_material(k, part) if part in FLAT else seen_material(k, part) if part in SEEN else look_material(k, 'wood' if place == 'village' else at['look'], part, 0.8, size=384)
            use[made[part]] = mesh
            count += len(mesh.idx) // 3
        k.node(name, use)
    k.write(out / 'kit.glb')
    size = sum(p.stat().st_size for p in out.iterdir()) / 1e6
    print('%-8s %5d triangles, %.2f MB: %s' % (place, count, size, ', '.join(n['name'] for n in k.j['nodes'])), flush=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('places', nargs='*', metavar='place', help=', '.join(PLACES))
    for place in ap.parse_args().places or PLACES:
        make(place)


if __name__ == '__main__':
    main()
