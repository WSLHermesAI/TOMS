#!/usr/bin/env python3
"""make_real_places.py -- a battle place of the realistic look (docs/engine/34_REALISTIC_ART.md R3, R4), made from code and scans.

    python tools/battle3d/make_real_places.py [village]

Writes assets/media/battle3d/<place>_real/:
    far.glb, far_c.ktx   the painting behind everything (paint_real_places.py) on an arc; the sun in it stands where "light" comes from
    sky.jpg              the light all round: the painting's colours, blurred (what is behind the arc, and what wet things reflect)
    ground.glb           trodden mud, uneven, level where the fighters stand, its low places under the water height of battle.json
                         ("real" "surfaces" "mud"); its pictures are stage3d/looks/real/mud_*.ktx
    kit.glb              what stands on it: burnt towers and houses, fences, a cart, beams, built board by board
Prints the direction of the light.
"""
import argparse
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools' / 'stage3d'))
import bc7  # noqa: E402
import make_real_things as things  # noqa: E402
from make_real_things import Plant, board, stone, turned, unit  # noqa: E402

OUT = ROOT / 'assets' / 'media' / 'battle3d'
VIEWS = ROOT / 'Build' / 'art_out' / 'places'
LOOKS = '../../stage3d/looks/real/'
# view: the painting's number; horizon, sun: where they are in it (0..1 from its top, its left); turn: the arc's middle, degrees to the right;
# flat: who stands where (x, z, how far level)
PLACES = {'village': {'view': 3, 'horizon': 0.80, 'sun': (0.282, 0.532), 'turn': 16.0, 'bright': 0.85, 'flat': ((-1.9, 2.2, 0.9), (0.5, -1.5, 1.5), (1.3, -2.4, 1.6))}}
FAR_R, FAR_DEG, EYE = 46.0, 150.0, 1.5
GROUND_M, GROUND_STEP, MUD_M = 30.0, 0.11, 2.6

things.MATERIALS.update({
    'char': {'pictures': 'planks'},
    'cloth': {'roughness': 0.9, 'double': True},
    'coal': {'roughness': 0.95, 'glow': (1.0, 0.28, 0.03)},
    'mud': {'pictures': 'mud', 'metallic': 1.0},      # (all metal: what the wet ground's shader reads the height through)
})
BURNT = np.array([0.34, 0.27, 0.23])


def noise(rng, x, z, size):
    """Smooth, about -1..1, lumps of `size` metres."""
    n = 64
    grid = rng.uniform(-1, 1, (n, n))
    u, v = x / size + 31.7, z / size + 17.3
    i, j = np.floor(u).astype(int), np.floor(v).astype(int)
    a, b = u - i, v - j
    a, b = a * a * (3 - 2 * a), b * b * (3 - 2 * b)
    g = lambda p, q: grid[p % n, q % n]
    return (g(i, j) * (1 - a) + g(i + 1, j) * a) * (1 - b) + (g(i, j + 1) * (1 - a) + g(i + 1, j + 1) * a) * b


def make_ground(at, out):
    rng = np.random.default_rng(5)
    n = int(GROUND_M / GROUND_STEP)
    t = (np.arange(n + 1) / n - 0.5) * GROUND_M
    x, z = np.meshgrid(t, t - 4.0)
    h = 0.050 * noise(rng, x, z, 2.3) + 0.036 * noise(rng, x, z, 0.9) + 0.022 * noise(rng, x, z, 0.42) + 0.010 * noise(rng, x, z, 0.21)
    near = np.clip((z - 3.0) / 3.0, 0, 1)                                  # lumpier before the eye
    h += near * (0.030 * noise(rng, x, z, 0.6) + 0.018 * noise(rng, x, z, 0.3))
    for off in (-0.5, 0.5):                                                # a cart went through here
        line = x + 3.1 + off + 0.35 * np.sin(z * 0.33) + 0.16 * z
        h -= 0.055 * np.exp(-(line / 0.10) ** 2) - 0.028 * np.exp(-((np.abs(line) - 0.19) / 0.07) ** 2)
    level = np.zeros_like(h)
    for fx, fz, r in at['flat']:
        level = np.maximum(level, np.clip(1.4 - np.hypot(x - fx, z - fz) / r, 0, 1))
    h = h * (1 - 0.82 * level) + 0.004 * level
    edge = np.clip((np.maximum(np.abs(x), np.abs(z + 4.0)) - GROUND_M / 2 + 2) / 2, 0, 1)
    h = h * (1 - edge)
    dz, dx = np.gradient(h, GROUND_STEP)
    nor = np.stack([-dx, np.ones_like(h), -dz], -1).reshape(-1, 3)
    q = (np.arange(n)[:, None] * (n + 1) + np.arange(n)).reshape(-1)
    idx = np.stack([q, q + n + 1, q + n + 2, q, q + n + 2, q + 1], 1).reshape(-1)
    shade = np.clip(1 + (h - 0.0) * 5, 0.7, 1.25).reshape(-1, 1)            # paler where it is high and dry
    p = things.Piece()
    p.add('mud', np.stack([x, h, z], -1).reshape(-1, 3), nor, np.repeat(shade, 3, 1), np.stack([x, z], -1).reshape(-1, 2) / MUD_M, idx)
    far, half = 70.0, GROUND_M / 2                                          # level land round it
    for x0, x1, z0, z1 in ((-far, far, -far - 4, -half - 4), (-far, far, half - 4, far - 4), (-far, -half, -half - 4, half - 4), (half, far, -half - 4, half - 4)):
        c = np.array([(x0, 0, z0), (x0, 0, z1), (x1, 0, z1), (x1, 0, z0)], float)
        p.add('mud', c, np.tile((0, 1, 0), (4, 1)), (1, 1, 1), c[:, [0, 2]] / MUD_M, [0, 1, 2, 0, 2, 3])
    w = things.Writer(LOOKS)
    w.node('ground', p.arrays())
    w.save(out / 'ground.glb')
    return p.triangles()


# ---- what stands on it ----

def beam(p, r, a, b, thick, look='char', tone=1.0):
    """A burnt beam from a to b."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    y = b - a
    long = np.linalg.norm(y)
    y /= long
    x = unit(np.cross(y, (0.13, 0.21, 0.97) if abs(y[2]) < 0.9 else (1, 0, 0)))
    board(p, (thick, long, thick * r.uniform(0.75, 1.0)), (a + b) / 2, turn=np.stack([x, y, np.cross(x, y)], 1), tone=BURNT * tone, look=look, edge=thick * 0.14, rng=r)


def plank(p, r, a, b, wide, out, tone=1.0, thick=0.03):
    """A board from a to b, its broad side to `out`."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    y = b - a
    long = np.linalg.norm(y)
    y /= long
    z = unit(np.asarray(out, float) - y * np.dot(out, y))
    board(p, (wide, long, thick), (a + b) / 2, turn=np.stack([np.cross(y, z), y, z], 1), tone=BURNT * tone, look='char', edge=0.006, rng=r)


def roof(p, r, w, d, y, tall, over, gone):
    """One storey's: four slopes of boards, steep at the top and flat at the eaves, its corners turned up; `gone`: how much has burnt."""
    rows = 7
    line = [(1 - (k / rows) ** 0.8 * 0.72, tall * (k / rows) ** 1.7) for k in range(rows + 1)]
    for s in range(4):
        m = turned((0, 1, 0), s * math.pi / 2)
        half, deep = ((w, d) if s % 2 == 0 else (d, w))
        half, deep = half / 2 + over, deep / 2 + over
        for k in range(rows):
            (f0, y0), (f1, y1) = line[k], line[k + 1]
            out = unit((0, deep * (f0 - f1), y1 - y0))
            parts = max(2, int(half * f0 * 2 / 0.9))
            for q in range(parts):
                if r.random() < gone:
                    continue
                x0, x1 = (q / parts * 2 - 1) * half * (f0 + f1) / 2, ((q + 1) / parts * 2 - 1) * half * (f0 + f1) / 2
                lift = 0.10 * ((abs(x0) + abs(x1)) / 2 / half) ** 3 * (1 - k / rows)
                mid = np.array([0, y + (y0 + y1) / 2 + lift + r.uniform(-0.015, 0.02), deep * (f0 + f1) / 2])
                wide = math.hypot(deep * (f0 - f1), y1 - y0) * 1.25
                plank(p, r, m @ (mid + (x0, 0, 0)), m @ (mid + (x1, r.normal(0, 0.02), 0)), wide, m @ out, r.uniform(0.55, 1.0))
        c0, c1 = line[0], line[3]                       # the corner's rafter, out past the eaves and up
        corner = m @ np.array([half * (c0[0] + 0.10), y + c0[1] + 0.22, deep * (c0[0] + 0.10)])
        inner = m @ np.array([half * c1[0], y + c1[1] + 0.03, deep * c1[0]])
        mid = m @ np.array([half * 0.93, y + 0.05, deep * 0.93])
        beam(p, r, mid, corner, 0.10)
        beam(p, r, inner, mid, 0.10)
        for q in np.linspace(-0.8, 0.8, max(3, int(half * 2 / 0.6))):      # the rafters, seen where the boards are gone
            beam(p, r, m @ np.array([q * half, y - 0.03, deep * 0.98]), m @ np.array([q * half * 0.3, y + tall * 0.93, deep * 0.30]), 0.055, tone=0.8)
    beam(p, r, (-w * 0.2, y + tall, 0), (w * 0.2, y + tall, 0), 0.14)


def house(p, r, w, d, floors, high, gone=0.25, walls=0.7):
    y = 0.0
    for f in range(floors):
        k = 0.78 ** f
        fw, fd, fh = w * k, d * k, high * (1.0 if f == 0 else 0.8)
        for sx in (-1, 0, 1):
            for sz in (-1, 1):
                beam(p, r, (sx * fw / 2, y, sz * fd / 2), (sx * fw / 2 + r.normal(0, 0.03), y + fh, sz * fd / 2), 0.15)
        for s in range(4):
            m = turned((0, 1, 0), s * math.pi / 2)
            half, deep = (fw / 2, fd / 2) if s % 2 == 0 else (fd / 2, fw / 2)
            for yy in (0.12, fh * 0.5, fh - 0.08):
                beam(p, r, m @ np.array([-half, y + yy, deep]), m @ np.array([half, y + yy + r.normal(0, 0.03), deep]), 0.11)
            n = int(half * 2 / 0.17)
            for q in range(n):
                if r.random() > walls:
                    continue
                x, top = -half + (q + 0.5) * 2 * half / n, fh * (1 if r.random() < 0.7 else r.uniform(0.25, 0.9))
                plank(p, r, m @ np.array([x, y + 0.02, deep - 0.03]), m @ np.array([x + r.normal(0, 0.02), y + top, deep - 0.03]), 0.16, m @ np.array([0, 0, 1.0]), r.uniform(0.5, 1.0))
        roof(p, r, fw, fd, y + fh, high * 0.55, 0.55 * k + 0.1, gone)
        y += fh + high * 0.34
    beam(p, r, (0, y, 0), (r.normal(0, 0.1), y + high * 0.75, 0), 0.09)


def cloth(p, r, wide, tall, at, turn=0.0, tone=(0.30, 0.012, 0.010)):
    """A torn red banner, hanging from its top."""
    m, n, k = turned((0, 1, 0), turn), 12, 16
    pos, col = [], []
    torn = 1 - 0.35 * r.random(n + 1) ** 2
    for j in range(k + 1):
        for i in range(n + 1):
            u, v = i / n, j / k
            sway = 0.10 * wide * math.sin(u * 7 + v * 2.2) * (0.3 + v) + 0.05 * wide * math.sin(u * 17 - v * 5) * v
            pos.append(m @ np.array([(u - 0.5) * wide * (1 - 0.08 * v), -v * tall * torn[i], sway]) + at)
            col.append(np.array(tone) * (1.15 - 0.55 * v) * (0.8 + 0.4 * math.sin(u * 7 + v * 2.2)))
    idx = [v for j in range(k) for i in range(n) for a in [j * (n + 1) + i] for v in (a, a + n + 1, a + n + 2, a, a + n + 2, a + 1)]
    pos = np.array(pos)
    grid = pos.reshape(k + 1, n + 1, 3)
    nor = np.cross(np.gradient(grid, axis=0), np.gradient(grid, axis=1)).reshape(-1, 3)
    p.add('cloth', pos, nor, np.array(col), None, idx)


def wheel(p, r, radius, at, turn, spokes=12):
    """A big cart wheel, standing; its axle along x before `turn`."""
    at, m = np.asarray(at, float), turn
    n = 28
    for k in range(n):
        a = 2 * math.pi * (k + 0.5) / n
        out = np.array([0, math.cos(a), math.sin(a)])
        way = np.array([0, -math.sin(a), math.cos(a)])
        long = 2 * math.pi * radius / n * 1.06
        t = m @ np.stack([(1, 0, 0), out, way], 1)
        board(p, (0.085, 0.10, long), at + m @ (out * (radius - 0.05)), turn=t, tone=BURNT * 1.5, look='char', edge=0.008, rng=r)
        board(p, (0.092, 0.014, long), at + m @ (out * (radius + 0.005)), turn=t, tone=(0.10, 0.09, 0.085), look='iron', edge=0.003)
    for k in range(spokes):
        a = 2 * math.pi * k / spokes
        out = np.array([0, math.cos(a), math.sin(a)])
        beam(p, r, at + m @ (out * 0.07), at + m @ (out * (radius - 0.07)), 0.05, tone=1.5)
    for k in range(10):
        a = 2 * math.pi * k / 10
        out, way = np.array([0, math.cos(a), math.sin(a)]), np.array([0, -math.sin(a), math.cos(a)])
        board(p, (0.24, 0.05, 0.085), at + m @ (out * 0.085), turn=m @ np.stack([(1, 0, 0), out, way], 1), tone=BURNT * 1.3, look='char', edge=0.008, rng=r)


PIECES = {}


def piece(seed):
    def keep(make):
        p = Plant(seed)
        make(p, p.rng)
        PIECES[make.__name__] = p
        return make
    return keep


@piece(31)
def tower(p, r):                  # three storeys
    house(p, r, 3.4, 3.0, 3, 2.1, 0.22)
    cloth(p, r, 0.9, 2.6, (-0.9, 3.9, 1.95))
    cloth(p, r, 0.7, 2.0, (1.0, 2.2, 1.62))


@piece(32)
def hall(p, r):                   # low and wide, half burnt down
    house(p, r, 5.2, 3.6, 2, 2.0, 0.42, 0.5)
    cloth(p, r, 1.3, 1.5, (1.3, 2.0, 1.95))


@piece(33)
def frame(p, r):                  # only its beams are left
    for x in (-1.9, -0.6, 0.7, 1.9):
        for z in (-1.3, 1.3):
            beam(p, r, (x, 0, z), (x + r.normal(0, 0.12), r.uniform(1.4, 3.2), z + r.normal(0, 0.12)), 0.17)
    for y in (1.2, 2.2):
        beam(p, r, (-2.1, y, 1.3), (r.uniform(0.4, 2.1), y + r.normal(0, 0.15), 1.3), 0.13)
        beam(p, r, (-2.0, y, -1.3), (2.1, y + r.normal(0, 0.2), -1.3), 0.13)
    beam(p, r, (-2.2, 2.9, -0.6), (1.6, 0.4, 1.5), 0.16)
    beam(p, r, (1.9, 2.8, -1.2), (0.2, 0.1, 1.9), 0.14)
    for k in range(22):
        x = r.uniform(-2, 2)
        plank(p, r, (x, 0, -1.25), (x + r.normal(0, 0.05), r.uniform(0.4, 1.7), -1.25), 0.17, (0, 0, 1), r.uniform(0.5, 1.0))
    cloth(p, r, 1.1, 1.0, (-1.0, 2.25, 1.4))


@piece(34)
def fence(p, r):                  # 4 m of a stockade, broken
    for k in range(5):
        x = -2 + k
        beam(p, r, (x, -0.1, 0), (x + r.normal(0, 0.07), r.uniform(0.9, 1.45), r.normal(0, 0.06)), 0.12, tone=1.3)
    for y in (0.35, 0.75, 1.05):
        beam(p, r, (-2.1, y + r.normal(0, 0.05), 0.08), (2.1 if r.random() < 0.6 else 0.6, y + r.normal(0, 0.12), 0.08), 0.075, tone=1.3)
    for k in range(7):
        x = r.uniform(-2, 2)
        plank(p, r, (x, 0.05, 0.14), (x + r.normal(0, 0.12), r.uniform(0.7, 1.2), 0.14), 0.15, (0, 0, 1), r.uniform(0.9, 1.5))


@piece(35)
def cart(p, r):                   # its wheel is as high as the hero's chest
    for k in range(6):
        plank(p, r, (-1.15, 0.86, -0.42 + k * 0.17), (1.15, 0.84, -0.42 + k * 0.17), 0.16, (0, 1, 0), r.uniform(1.0, 1.6), 0.04)
    for s in (-1, 1):
        for y in (0.98, 1.14, 1.30):
            plank(p, r, (-1.15, y, s * 0.50), (1.15 if y < 1.2 or s < 0 else 0.3, y + r.normal(0, 0.02), s * 0.50), 0.145, (0, 0, s), r.uniform(1.0, 1.6))
        for x in (-1.05, -0.35, 0.35, 1.05):
            beam(p, r, (x, 0.80, s * 0.54), (x, 1.42, s * 0.56), 0.065, tone=1.4)
        beam(p, r, (0.9, 0.80, s * 0.36), (2.9, 0.12, s * 0.30), 0.085, tone=1.4)
    beam(p, r, (-0.15, 0.62, -0.85), (-0.15, 0.62, 0.85), 0.11, tone=1.3)
    m = turned((0, 1, 0), math.pi / 2)
    wheel(p, r, 0.64, (-0.15, 0.62, 0.74), m)
    wheel(p, r, 0.64, (-0.15, 0.62, -0.74), m)


@piece(36)
def rubble(p, r):
    for k in range(15):
        a, x, z = r.uniform(0, math.pi), r.normal(0, 0.55), r.normal(0, 0.4)
        l = r.uniform(0.35, 0.95)
        beam(p, r, (x - math.cos(a) * l, 0.03 + r.uniform(0, 0.1), z - math.sin(a) * l), (x + math.cos(a) * l, 0.05 + r.uniform(0, 0.4), z + math.sin(a) * l), r.uniform(0.07, 0.14), tone=r.uniform(0.5, 1.1))
    for k in range(9):
        stone(p, r, r.uniform(0.10, 0.3, 3), (r.normal(0, 0.9), -0.02, r.normal(0, 0.6)), tone=(0.34, 0.32, 0.31), rings=9, sides=12)
    for k in range(8):
        beam(p, r, (r.normal(0, 0.4), 0.02, r.normal(0, 0.3)), (r.normal(0, 0.4), 0.10, r.normal(0, 0.3)), 0.045, look='coal', tone=0.1)


@piece(37)
def clods(p, r):                  # lumps of earth and stones in the mud
    for k in range(13):
        s = r.uniform(0.05, 0.19)
        stone(p, r, (s * 1.3, s * 0.7, s), (r.uniform(-1.1, 1.1), -s * 0.18, r.uniform(-0.9, 0.9)), tone=(0.20, 0.17, 0.15), rings=8, sides=11, rough=0.09)


def make(place):
    at, out = PLACES[place], OUT / (place + '_real')
    out.mkdir(parents=True, exist_ok=True)
    count = make_ground(at, out)
    print('ground: %d triangles' % count)
    w = things.Writer(LOOKS)
    for name, p in PIECES.items():
        print('%-8s %6d triangles' % (name, p.triangles()))
        w.node(name, p.arrays())
    w.save(out / 'kit.glb')
    make_far(place, at, out)


def make_far(place, at, out):
    """The painting on its arc, and the light all round (make_lava_place.py's too)."""
    art = Image.open(VIEWS / ('real_%s_%d.png' % (place, at['view']))).convert('RGB')
    size = (4096, 2560)
    bc7.save(out / 'far_c.ktx', np.asarray(art.resize(size, Image.LANCZOS)), srgb=True, normal=False)
    w = things.Writer(LOOKS)
    deg = at.get('deg', FAR_DEG)                                          # how wide the painting is seen; the arc's rest shows it mirrored
    wide = FAR_R * math.radians(deg)
    along = lambda i: (i / steps - 0.5) * FAR_DEG / deg + 0.5
    tall = wide * size[1] / size[0]
    top = EYE + tall * at['horizon']
    steps, pos, uv = 48, [], []
    for i in range(steps + 1):
        t = math.radians(FAR_DEG * (i / steps - 0.5) + at['turn'])
        for v in (0, 1):
            pos.append((FAR_R * math.sin(t), top - tall * v, -FAR_R * math.cos(t)))
            uv.append((along(i), v))
    idx = [v for i in range(steps) for v in (i * 2, i * 2 + 1, i * 2 + 3, i * 2, i * 2 + 3, i * 2 + 2)]
    rings = 7                         # over it a lid to straight above, the clouds turned over: no edge in the sky from low down
    for k in range(rings + 1):
        e = math.pi / 2 * k / rings
        for i in range(steps + 1):
            t = math.radians(FAR_DEG * (i / steps - 0.5) + at['turn'])
            pos.append((FAR_R * math.cos(e) * math.sin(t), top + FAR_R * 0.55 * math.sin(e), -FAR_R * math.cos(e) * math.cos(t)))
            uv.append((along(i), 0.34 * k / rings))
    first = (steps + 1) * 2
    idx += [v for k in range(rings) for i in range(steps) for a in [first + k * (steps + 1) + i] for v in (a, a + 1, a + steps + 2, a, a + steps + 2, a + steps + 1)]
    nor = [(-x, 0, -z) if y < top else (-x * 0.5, -1, -z * 0.5) for x, y, z in pos]
    picture = w.picture(uri='far_c.ktx')
    w.doc['samplers'][0].update(wrapS=33071 if deg >= FAR_DEG else 33648, wrapT=33071)
    w.doc['extensionsUsed'] = ['KHR_materials_emissive_strength']
    w.doc['materials'].append({'name': 'far', 'doubleSided': True, 'pbrMetallicRoughness': {'baseColorFactor': [0, 0, 0, 1], 'metallicFactor': 0.0, 'roughnessFactor': 1.0},
                               'emissiveFactor': [1, 1, 1], 'emissiveTexture': picture, 'extensions': {'KHR_materials_emissive_strength': {'emissiveStrength': at.get('bright', 1.0)}}})
    w.node('far', {0: [np.array(pos), np.array(nor), np.ones((len(pos), 3)), np.array(uv), np.array(idx)]})
    w.save(out / 'far.glb')
    # the light all round, as a whole sky: each direction takes the painting's colour there, mirrored behind; under the horizon the dark earth
    small = np.asarray(art.resize((256, 160), Image.BOX), float)
    sky = np.zeros((256, 512, 3))
    lon = (np.arange(512) + 0.5) / 512 * 360 - 180 - at['turn']                   # 0: where the fights look
    lon = np.abs((lon + 180) % 360 - 180) * np.sign((lon + 180) % 360 - 180)
    u = lon / deg + 0.5
    u = np.abs((u + 2) % 2)
    u = np.where(u > 1, 2 - u, u)
    for y in range(256):
        e = math.radians(90 - (y + 0.5) / 256 * 180)
        v = (top - (EYE + FAR_R * math.tan(min(e, 1.2)))) / tall if e > 0 else at['horizon'] + 0.02
        row = small[int(np.clip(v, 0, 0.999) * 160)]
        sky[y] = row[np.clip(u * 256, 0, 255).astype(int)]
        if e > 0.45:
            sky[y] += (sky[y].mean(0) - sky[y]) * min(1, (e - 0.45) * 2.2)
        elif e < 0:
            sky[y] = sky[y] * 0.35 + np.array([40, 24, 18]) * min(1, -e * 3) * 0.6
    Image.fromarray(np.clip(np.roll(sky, 0, 1), 0, 255).astype(np.uint8)).resize((1024, 512), Image.BICUBIC).filter(ImageFilter.GaussianBlur(5)).save(out / 'sky.jpg', quality=90)
    t = math.radians(deg * (at['sun'][0] - 0.5) + at['turn'])
    up = (top - tall * at['sun'][1] - EYE) / FAR_R
    d = unit((-math.sin(t), -up, math.cos(t)))
    print('the sun: %.0f degrees to the right, %.1f up; "dir": [%.2f, %.2f, %.2f]; %.1f MB' % (math.degrees(t), math.degrees(math.atan(up)), *d, sum(f.stat().st_size for f in out.iterdir()) / 1e6))


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('places', nargs='*', metavar='place', help=', '.join(PLACES))
    for name in ap.parse_args().places or PLACES:
        make(name)
