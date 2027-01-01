#!/usr/bin/env python3
"""make_real_things.py -- the small things of the realistic floors (docs/engine/34_REALISTIC_ART.md R2), one kit.

    python tools/stage3d/make_real_things.py            write assets/media/stage3d/scenery/things_real.glb
    python tools/stage3d/make_real_things.py --list     the pieces, their triangles and materials; writes nothing

The same pieces as make_scenery.py's things.glb, by the same names and as big, so a floor can use either ("kit" in a look's "real"
block). Three kinds: grown here leaf by leaf (ivy, ferns, grass, flowers, a lily), built here of boards and iron (the treasure box) or
of stone (the photographed surfaces of looks/real: crates, a boat, rocks; pots and books plain), and from a picture by the AI tools
(paint_props.py, make_model.py: the barrel, the mushroom, the whale). A piece not made yet, and every silly figure of the nooks, comes from things.glb.
"""
import json
import math
import struct
import sys
from pathlib import Path

import numpy as np

import make_scenery as toy

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'assets' / 'media' / 'stage3d' / 'scenery' / 'things_real.glb'
MODELS = ROOT / 'Build' / 'art_out' / 'models'
LOOKS = '../looks/real/'
PLANKS, PLANK_LONG = 13, 2.4          # looks/real/planks_*: its boards one over the other, the metres it covers along them
# a piece from a picture: its light copy, which way it is measured, how big, its foot's height, its longest way turned to z, its tone
MODELLED = {
    'barrel': ('prop_real_keg_4000', 'y', 0.40, 0.0, False, (1.0, 1.0, 1.0)),
    'mushroom': ('prop_real_mushroom_4000', 'y', 0.27, 0.0, False, (1.0, 1.0, 1.0)),
    'whale': ('prop_real_whale_6000', 'long', 2.9, -0.36, True, (1.0, 1.0, 1.0)),
}


def unit(v):
    v = np.asarray(v, float)
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


def turned(axis, angle):
    a = unit(axis)
    c, s = math.cos(angle), math.sin(angle)
    x = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return np.eye(3) * c + s * x + (1 - c) * np.outer(a, a)


class Piece:
    """Points, normals, colours (linear) and picture places by material."""

    def __init__(self):
        self.parts = {}

    def add(self, look, pos, nor, col, uv, idx):
        p = self.parts.setdefault(look, [[], [], [], [], [], 0])
        pos = np.asarray(pos, float)
        col = np.broadcast_to(np.asarray(col, float), (len(pos), 3))
        uv = np.zeros((len(pos), 2)) if uv is None else np.asarray(uv, float)
        for k, v in enumerate((pos, unit(nor), col, uv, np.asarray(idx, int) + p[5])):
            p[k].append(v)
        p[5] += len(pos)

    def arrays(self):
        return {look: [np.concatenate(v) for v in p[:5]] for look, p in self.parts.items()}

    def triangles(self):
        return sum(sum(len(i) for i in p[4]) // 3 for p in self.parts.values())


# ---- what grows ----

def leaf_shape(kind):
    """A leaf along +y of length 1, its face to +z: points and triangles; the middle of its blade lies deeper."""
    if kind == 'ivy':      # five points
        rim = [(0.0, 0.0), (-0.20, 0.02), (-0.46, 0.06), (-0.34, 0.30), (-0.52, 0.52), (-0.20, 0.60), (0.0, 1.0)]
    elif kind == 'round':
        rim = [(0.0, 0.0), (-0.24, 0.12), (-0.38, 0.38), (-0.34, 0.66), (-0.17, 0.89), (0.0, 1.0)]
    else:                  # long
        rim = [(0.0, 0.0), (-0.11, 0.22), (-0.15, 0.5), (-0.09, 0.8), (0.0, 1.0)]
    left = [(x, y, 0.10 * abs(x) / 0.5 - 0.10 * y * y) for x, y in rim]
    right = [(-x, y, z) for x, y, z in left[1:-1]]
    spine = [(0.0, t, -0.10 * t * t - 0.03) for t in (0.35, 0.68)]
    pts = np.array(left + right + spine)
    n, m = len(left), len(left) + len(right)
    tri = []
    for side in (0, 1):
        ring = list(range(n)) if side == 0 else [0] + list(range(n, m)) + [n - 1]
        for a, b in zip(ring, ring[1:]):
            s = m if pts[a][1] + pts[b][1] < 1.0 else m + 1
            tri.append((a, b, s) if side else (b, a, s))
        k = next(i for i, (a, b) in enumerate(zip(ring, ring[1:])) if pts[a][1] + pts[b][1] >= 1.0)
        tri.append((ring[k], m + 1, m) if side else (ring[k], m, m + 1))
    return pts, np.array(tri).reshape(-1)


SHAPES = {k: leaf_shape(k) for k in ('ivy', 'round', 'long')}
# greens (linear): dark and old, full, young
DEEP, FULL, YOUNG = np.array([0.018, 0.050, 0.010]), np.array([0.050, 0.125, 0.018]), np.array([0.16, 0.27, 0.035])


class Plant(Piece):
    def __init__(self, seed):
        super().__init__()
        self.rng = np.random.default_rng(seed)

    def leaf(self, kind, at, way, face, size, colour, look='leaf'):
        """way: where its tip points; face: about where its upper side looks."""
        pts, tri = SHAPES[kind]
        y = unit(way)
        x = np.cross(y, face)
        x = unit(x if np.linalg.norm(x) > 1e-3 else np.cross(y, (0.3, 0.5, 0.8)))
        z = np.cross(x, y)
        m = np.stack([x, y, z])
        pos = (pts * size) @ m + np.asarray(at)
        bow = np.column_stack([pts[:, 0] * 1.1, pts[:, 1] * 0.25, np.full(len(pts), 1.0)])
        tone = (0.62 + 0.5 * pts[:, 1] * np.ones(len(pts)))[:, None]   # darker by its stalk
        rim = (np.abs(pts[:, 0]) / 0.5)[:, None] * 0.25 + 0.9
        self.add(look, pos, bow @ m, np.asarray(colour) * tone * rim, None, tri)

    def green(self, light):
        """light 0 (deep in the bush) .. 1 (at its outside)"""
        t = np.clip(light + self.rng.normal(0, 0.16), 0, 1)
        c = DEEP + (FULL - DEEP) * min(1, t * 1.6) + (YOUNG - FULL) * max(0, t - 0.62) * 1.5
        r = self.rng.random()
        if r < 0.035:
            c = np.array([0.20, 0.12, 0.025])        # a dry one
        return c * self.rng.uniform(0.8, 1.2)

    def stem(self, points, radius, colour=(0.055, 0.032, 0.016), sides=5):
        points = np.asarray(points, float)
        ways = unit(np.gradient(points, axis=0))
        pos, nor, idx = [], [], []
        for i, (p, w) in enumerate(zip(points, ways)):
            a = unit(np.cross(w, (0.31, 0.17, 0.93)))
            b = np.cross(w, a)
            r = radius * (1 - 0.6 * i / max(1, len(points) - 1))
            for k in range(sides):
                t = 2 * math.pi * k / sides
                d = a * math.cos(t) + b * math.sin(t)
                pos.append(p + d * r)
                nor.append(d)
        for i in range(len(points) - 1):
            for k in range(sides):
                q, n = i * sides, (k + 1) % sides
                idx += [q + k, q + n, q + sides + n, q + k, q + sides + n, q + sides + k]
        self.add('leaf', pos, nor, colour, None, idx)

    def bush(self, leaves, wide, tall, deep, kind='ivy', size=(0.055, 0.085), at=(0, 0, 0)):
        """Leaves on a heap against a wall (its back at z 0)."""
        for _ in range(leaves):
            a = self.rng.uniform(-1, 1)
            up = self.rng.random() ** 1.25
            out = math.sqrt(max(0.0, 1 - a * a * 0.9)) * (1 - 0.55 * up)
            layer = self.rng.random() ** 0.45       # most at the outside
            p = np.array([a * wide * 0.5 * (1 - 0.35 * up), 0.01 + up * tall * (1 - 0.5 * a * a), 0.02 + out * deep * layer])
            n = unit([a * 0.9, 0.55 + 0.5 * up, 0.9 * out + 0.15])
            way = unit(n * 0.35 + self.rng.normal(0, 0.55, 3) + [a * 0.5, -0.45, 0.35])
            face = unit(n + self.rng.normal(0, 0.35, 3))
            self.leaf(kind, p + np.asarray(at), way, face, self.rng.uniform(*size), self.green(0.15 + 0.75 * layer * (0.35 + 0.65 * up)))

    def vine(self, start, way, steps, step, spread, each, sizes=(0.045, 0.075), ground=None):
        """A runner over a wall's face (z about 0) with its leaves to both sides."""
        p, w, points = np.array(start, float), unit(way), []
        for i in range(steps):
            points.append(p.copy())
            w = unit(w + np.array([self.rng.normal(0, spread), self.rng.normal(0, spread * 0.5), 0]))
            p = p + w * step
            p[2] = 0.012 + 0.012 * math.sin(i * 0.9)
            for k in range(each):
                side = 1 if (i + k) % 2 else -1
                out = unit([side * w[1] * 1.0 + self.rng.normal(0, 0.3), -abs(w[0]) * 0.4 - 0.45 + self.rng.normal(0, 0.3), 0.25])
                at = p + np.array([0, 0, self.rng.uniform(0.01, 0.045)]) + out * 0.015
                self.leaf('ivy', at, out, unit([self.rng.normal(0, 0.3), 0.35, 1.0]), self.rng.uniform(*sizes) * (1 - 0.35 * i / steps), self.green(self.rng.uniform(0.35, 0.95)))
        self.stem(points, 0.006)

    def blades(self, count, tall, wide, lean, colours, at=(0, 0, 0), spread=0.05):
        """Grass: each blade bent over, its two sides folded a little."""
        for _ in range(count):
            a, l = self.rng.uniform(0, 2 * math.pi), self.rng.uniform(0.55, 1.0)
            out = np.array([math.cos(a), 0, math.sin(a)])
            side = np.array([-out[2], 0, out[0]])
            foot = np.asarray(at) + out * self.rng.uniform(0, spread)
            h, over = tall * l, lean * self.rng.uniform(0.4, 1.2) * tall
            pos, nor, col = [], [], []
            c = colours[0] + (colours[1] - colours[0]) * self.rng.random()
            for t in (0.0, 0.3, 0.6, 0.85):
                m = foot + np.array([0, h * (t - 0.18 * t * t * (over / tall) * 2), 0]) + out * over * t * t
                w = wide * (1 - t ** 2.2) * 0.5
                n = unit(np.array([0, 0.5, 0]) + out * -0.7 * (1 - t) + np.array([0, t, 0]))
                pos += [m - side * w, m + out * -w * 0.35, m + side * w]
                nor += [n - side * 0.35, n, n + side * 0.35]
                col += [c * (0.35 + 0.8 * t)] * 3
            pos.append(foot + np.array([0, h * (1 - 0.18 * (over / tall) * 2), 0]) + out * over)
            nor.append(nor[-2])
            col.append(c * 1.2)
            idx = []
            for i in range(3):
                q = i * 3
                idx += [q, q + 1, q + 4, q, q + 4, q + 3, q + 1, q + 2, q + 5, q + 1, q + 5, q + 4]
            idx += [9, 10, 12, 10, 11, 12]
            self.add('leaf', pos, nor, np.array(col), None, idx)

    def frond(self, at, way, length, bend):
        """A fern's: small leaves in pairs along a bowed stalk."""
        p, w = np.array(at, float), unit(way)
        n, points = 13, []
        for i in range(n):
            t = i / (n - 1)
            points.append(p.copy())
            side = unit(np.cross(w, (0, 1, 0)))
            up = np.cross(side, w)
            size = length * 0.36 * math.sin(math.pi * min(1, 0.16 + 0.84 * t)) ** 0.8 * (1 - 0.35 * t) + 0.006
            for s in (-1, 1):
                self.leaf('long', p, side * s + w * 0.45 - np.array([0, 0.12, 0]), up, size, self.green(0.35 + 0.5 * t) * 1.15)
            p = p + w * length / n
            w = unit(w + np.array([0, -bend / n, 0]))
        self.stem(points, 0.004, colour=(0.05, 0.07, 0.02), sides=3)

    def petals(self, at, up, count, length, wide, colour, inner, cup, rings=1, look='petal'):
        """A flower's head."""
        up = unit(up)
        a = unit(np.cross(up, (0.2, 0.1, 0.97)))
        b = np.cross(up, a)
        for r in range(rings):
            for k in range(count):
                t = 2 * math.pi * (k + 0.5 * r) / count + self.rng.normal(0, 0.05)
                out = a * math.cos(t) + b * math.sin(t)
                side = np.cross(up, out)
                l, lift = length * (1 - 0.24 * r), cup + 0.55 * r
                way = unit(out + up * lift)
                nrm = unit(up - out * lift)
                pos, nor, col = [], [], []
                for s, w, sag in ((0.0, 0.25, 0.0), (0.45, 0.95, 0.10), (0.8, 0.85, 0.06), (1.0, 0.30, -0.02)):
                    m = np.asarray(at) + way * l * s + nrm * l * sag
                    for e in (-1, 0, 1):
                        pos.append(m + side * e * wide * 0.5 * w - nrm * (0.0 if e else 0.10 * wide))
                        nor.append(nrm + side * e * 0.3)
                        col.append(np.asarray(inner) + (np.asarray(colour) - np.asarray(inner)) * min(1, s * 1.7))
                idx = [v for i in range(3) for j in range(2) for v in (i * 3 + j, i * 3 + j + 1, i * 3 + j + 4, i * 3 + j, i * 3 + j + 4, i * 3 + j + 3)]
                self.add(look, pos, nor, np.array(col), None, idx)

    def dome(self, at, up, r, tall, colour, look='petal', sides=10):
        up = unit(up)
        a = unit(np.cross(up, (0.2, 0.1, 0.97)))
        b = np.cross(up, a)
        pos, nor, idx = [], [], []
        for i in range(4):
            q = i / 3 * math.pi / 2
            for k in range(sides):
                t = 2 * math.pi * k / sides
                d = (a * math.cos(t) + b * math.sin(t)) * math.cos(q)
                pos.append(np.asarray(at) + d * r + up * tall * math.sin(q))
                nor.append(d + up * math.sin(q))
        for i in range(3):
            for k in range(sides):
                n = (k + 1) % sides
                idx += [i * sides + k, i * sides + n, (i + 1) * sides + n, i * sides + k, (i + 1) * sides + n, (i + 1) * sides + k]
        self.add(look, pos, nor, colour, None, idx)


# ---- stone ----

def ball(rings, sides):
    pos = [(math.sin(math.pi * i / rings) * math.sin(2 * math.pi * k / sides), math.cos(math.pi * i / rings), math.sin(math.pi * i / rings) * math.cos(2 * math.pi * k / sides))
           for i in range(rings + 1) for k in range(sides)]
    idx = []
    for i in range(rings):
        for k in range(sides):
            a, b, c, d = i * sides + k, i * sides + (k + 1) % sides, (i + 1) * sides + (k + 1) % sides, (i + 1) * sides + k
            idx += ([] if i == rings - 1 else [(a, d, c)]) + ([] if i == 0 else [(a, c, b)])
    return np.array(pos), np.array(idx)


def stone(piece, rng, size, at=(0, 0, 0), look='stone', tone=(0.9, 0.88, 0.85), cuts=9, rough=0.05, rings=14, sides=20, repeat=0.55, moss=0.0):
    """A ball cut by planes, then worn: what a field stone looks like."""
    p, tri = ball(rings, sides)
    for _ in range(cuts):
        n, d = unit(rng.normal(size=3)), rng.uniform(0.62, 0.86)
        over = np.maximum(0, p @ n - d)
        p = p - over[:, None] * n * 0.88
    for f, s in ((3.1, rough), (7.3, rough * 0.5)):
        o = rng.uniform(0, 6, 3)
        p = p * (1 + s * (np.sin(p[:, [0]] * f + o[0]) * np.sin(p[:, [1]] * f + o[1]) + np.sin(p[:, [2]] * f * 1.3 + o[2]) * 0.6))
    p = p * np.asarray(size) * 0.5
    p = p + np.asarray(at) - np.array([0, p[:, 1].min() * 0.72, 0])
    flat = np.cross(p[tri[:, 1]] - p[tri[:, 0]], p[tri[:, 2]] - p[tri[:, 0]])
    soft = np.zeros_like(p)
    for k in range(3):
        np.add.at(soft, tri[:, k], flat)
    soft = unit(soft)
    way = np.abs(unit(flat)).argmax(1)                 # each face takes its picture from the side it looks to most
    low = p[:, 1].min()
    for axis, (u, v) in enumerate(((2, 1), (0, 2), (0, 1))):
        f = tri[way == axis].reshape(-1)
        if not len(f):
            continue
        q, n = p[f], soft[f]
        shade = np.clip((q[:, 1] - low) / max(1e-6, size[1] * 0.5), 0, 1) * 0.55 + 0.45
        col = np.asarray(tone) * shade[:, None]
        green = np.clip(n[:, 1] * 1.6 - 0.5, 0, 1)[:, None] * moss
        col = col * (1 - green) + np.array([0.42, 0.62, 0.16]) * green
        piece.add(look, q, n, col, np.column_stack([q[:, u], q[:, v]]) / repeat + axis * 0.37, np.arange(len(f)))


# ---- boards and iron ----

def board(piece, size, at=(0, 0, 0), turn=None, tone=(1, 1, 1), look='wood', edge=0.006, rng=None):
    """A block with worn edges, its middle at `at`; its picture runs along its longest side."""
    h = np.asarray(size, float) / 2
    e = min(edge, h.min() * 0.6)
    long = int(np.argmax(h))
    row = (rng.integers(PLANKS) if rng is not None else 3) + 0.1
    start = rng.random() if rng is not None else 0.2
    m = np.eye(3) if turn is None else np.asarray(turn)
    corner, pos, nor, idx, uv = {}, [], [], [], []
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                s = np.array([sx, sy, sz], float)
                for axis in range(3):
                    q = s * (h - e)
                    q[axis] = s[axis] * h[axis]
                    n = s * 0.18
                    n[axis] = s[axis]
                    corner[(sx, sy, sz, axis)] = len(pos)
                    pos.append(q)
                    nor.append(n)
                    others = [k for k in range(3) if k != long]
                    v = (q[others[0]] / (2 * h[others[0]]) + 0.5) if axis != others[0] else (q[others[1]] / (2 * h[others[1]]) + 0.5)
                    uv.append((start + q[long] / PLANK_LONG, (row + 0.8 * v) / PLANKS))

    def face(*keys):
        q = [corner[k] for k in keys]
        mid = sum(np.asarray(pos[i]) for i in q)
        for a, b, c in [(q[0], q[i], q[i + 1]) for i in range(1, len(q) - 1)]:
            out = np.dot(np.cross(np.subtract(pos[b], pos[a]), np.subtract(pos[c], pos[a])), mid) > 0
            idx.extend((a, b, c) if out else (a, c, b))

    for axis in range(3):
        u, v = [k for k in range(3) if k != axis]

        def key(s, a, b, ax):
            k = [0, 0, 0]
            k[axis], k[u], k[v] = s, a, b
            return (*k, ax)
        for s in (-1, 1):
            face(key(s, -1, -1, axis), key(s, 1, -1, axis), key(s, 1, 1, axis), key(s, -1, 1, axis))
        for a in (-1, 1):                              # the worn edges along this axis
            for b in (-1, 1):
                face(key(-1, a, b, u), key(1, a, b, u), key(1, a, b, v), key(-1, a, b, v))
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                face((sx, sy, sz, 0), (sx, sy, sz, 1), (sx, sy, sz, 2))
    tone = np.asarray(tone, float) * (rng.uniform(0.78, 1.12) if rng is not None else 1.0)
    piece.add(look, np.array(pos) @ m.T + np.asarray(at), np.array(nor) @ m.T, tone, uv, idx)


def rivet(piece, at, out, r=0.011, look='band'):
    Plant.dome(piece, at, out, r, r * 0.7, (0.95, 0.95, 0.95), look=look, sides=8)


PIECES = {}


def piece(seed):
    def keep(make):
        p = Plant(seed)
        make(p, p.rng)
        PIECES[make.__name__] = p
        return make
    return keep


@piece(1)
def ivy_bush(p, r):
    p.bush(130, 0.62, 0.34, 0.24)


@piece(2)
def ivy_bush_big(p, r):
    p.bush(190, 0.85, 0.46, 0.30)
    p.bush(26, 0.95, 0.12, 0.34, 'round', (0.04, 0.06))


@piece(3)
def ivy_low(p, r):                # creeping over the ground
    p.bush(85, 0.78, 0.15, 0.27, size=(0.045, 0.07))


@piece(4)
def fern(p, r):
    for k in range(9):
        a = math.pi * (0.08 + 0.84 * k / 8) + r.normal(0, 0.08)
        p.frond((0, 0.01, 0.07), (math.cos(a), r.uniform(0.9, 1.5), math.sin(a) * 0.8), r.uniform(0.24, 0.34), r.uniform(1.3, 1.9))


@piece(5)
def stones_ivy(p, r):
    stone(p, r, (0.30, 0.24, 0.22), (-0.08, 0, 0.15), moss=0.35)
    stone(p, r, (0.16, 0.12, 0.14), (0.15, 0, 0.17), moss=0.2, rings=10, sides=14)
    p.bush(48, 0.62, 0.17, 0.13)


@piece(6)
def stones_moss(p, r):
    stone(p, r, (0.22, 0.17, 0.19), (0.07, 0, 0.13), moss=0.75, rings=12, sides=16)
    stone(p, r, (0.13, 0.09, 0.12), (-0.12, 0, 0.15), moss=0.6, rings=10, sides=12)
    stone(p, r, (0.08, 0.06, 0.07), (-0.03, 0, 0.25), moss=0.2, rings=8, sides=10)
    p.blades(14, 0.14, 0.008, 0.5, (FULL, YOUNG), (-0.02, 0, 0.1))


@piece(7)
def moss_heap(p, r):
    stone(p, r, (0.44, 0.10, 0.25), (0, -0.02, 0.10), look='moss', tone=(0.42, 0.72, 0.16), cuts=3, rough=0.16, rings=14, sides=26, repeat=0.35)
    p.bush(70, 0.46, 0.12, 0.25, 'round', (0.02, 0.036))


@piece(8)
def ivy_climb(p, r):              # 1 tall, from the ground up a wall
    for k in range(5):
        p.vine((r.uniform(-0.2, 0.2), 0.0, 0.012), (r.normal(0, 0.35), 1, 0), int(r.integers(15, 27)), 0.036, 0.22, 2)
    p.bush(60, 0.55, 0.26, 0.15)


@piece(9)
def ivy_hang(p, r):               # from a wall's top down its face
    for k in range(7):
        p.vine((r.uniform(-0.3, 0.3), 0.0, 0.012), (r.normal(0, 0.25), -1, 0), int(r.integers(7, 19)), 0.034, 0.2, 2)
    for _ in range(95):           # the heap it hangs from, over the edge
        a = r.uniform(-1, 1)
        at = np.array([a * 0.36, r.uniform(-0.06, 0.055) * (1 - a * a * 0.6), r.uniform(-0.15, 0.045)])
        p.leaf('ivy', at, unit([a * 0.5 + r.normal(0, 0.5), -0.35, 0.9 + r.normal(0, 0.4)]), unit([r.normal(0, 0.3), 1, 0.45]), r.uniform(0.05, 0.08), p.green(r.uniform(0.35, 1.0)))


@piece(10)
def ivy_drop(p, r):               # a thin one
    for k in range(3):
        p.vine((r.uniform(-0.1, 0.1), 0.0, 0.012), (r.normal(0, 0.2), -1, 0), int(r.integers(10, 20)), 0.034, 0.18, 2)
    for _ in range(34):
        a = r.uniform(-1, 1)
        p.leaf('ivy', (a * 0.17, r.uniform(-0.04, 0.04), r.uniform(-0.09, 0.04)), unit([a * 0.5 + r.normal(0, 0.5), -0.3, 0.9]), unit([r.normal(0, 0.3), 1, 0.45]), r.uniform(0.045, 0.07), p.green(r.uniform(0.4, 1.0)))


@piece(11)
def grass(p, r):
    p.blades(46, 0.36, 0.013, 0.55, (FULL * 1.1, YOUNG), spread=0.055)


@piece(12)
def flowers(p, r):
    for at, colour, inner in (((-0.07, 0, 0.02), (0.86, 0.86, 0.84), (0.75, 0.72, 0.5)), ((0.07, 0, -0.03), (0.86, 0.55, 0.03), (0.7, 0.28, 0.01)),
                              ((0.0, 0, 0.07), (0.34, 0.13, 0.55), (0.12, 0.03, 0.25)), ((0.10, 0, 0.07), (0.66, 0.16, 0.40), (0.4, 0.05, 0.2)), ((-0.03, 0, -0.08), (0.84, 0.84, 0.8), (0.75, 0.7, 0.4))):
        tall, lean = r.uniform(0.19, 0.29), r.normal(0, 0.05, 2)
        top = np.array([at[0] * 1.5 + lean[0], tall, at[2] * 1.5 + lean[1]])
        p.stem([np.array(at) + (top - np.array(at)) * t * np.array([t, 1, t]) for t in np.linspace(0, 1, 6)], 0.0045, (0.05, 0.11, 0.02), 4)
        up = unit([lean[0] * 4, 1, lean[1] * 4 + 0.25])
        p.petals(top, up, 9, 0.050, 0.026, colour, inner, 0.22)
        p.dome(top + up * 0.002, up, 0.014, 0.010, (0.62, 0.30, 0.02))
        for s in (-1, 1):
            p.leaf('long', np.array(at) + (0, tall * 0.25, 0), (s, 0.9, r.normal(0, 0.5)), (0, 1, 0.3), 0.10, p.green(0.7))
    p.blades(16, 0.15, 0.010, 0.6, (FULL, YOUNG), spread=0.08)


@piece(13)
def lily(p, r):
    for (x, z), rad, gap in (((0.0, 0.0), 0.15, 0.6), ((0.22, 0.09), 0.10, 2.4), ((-0.06, 0.23), 0.085, 4.4)):
        pos, nor, col, idx = [], [], [], []
        n = 30
        for ring, t in enumerate((0.0, 0.5, 0.88, 1.0)):
            for k in range(n + 1):
                a = gap + 0.16 + (2 * math.pi - 0.32) * k / n
                wave = 1 + 0.025 * math.sin(a * 7) * t
                vein = 0.5 + 0.5 * math.cos(a * 15)
                pos.append((x + math.cos(a) * rad * t * wave, 0.006 + (0.018 if ring == 3 else 0.003 * math.sin(a * 5) * t), z + math.sin(a) * rad * t * wave))
                nor.append((math.cos(a) * (-0.5 if ring == 3 else 0.12), 1, math.sin(a) * (-0.5 if ring == 3 else 0.12)))
                col.append((FULL * 0.9 + (YOUNG - FULL) * (0.25 + 0.3 * vein * t)) * (1.0 if ring < 3 else 1.25) if ring else YOUNG * 0.8)
        for i in range(3):
            for k in range(n):
                q = i * (n + 1) + k
                idx += [q, q + n + 2, q + 1, q, q + n + 1, q + n + 2]
        p.add('leaf', pos, nor, np.array(col), None, idx)
    p.petals((0.02, 0.025, 0.02), (0.1, 1, 0.1), 9, 0.075, 0.034, (0.80, 0.34, 0.52), (0.85, 0.66, 0.70), 0.35, rings=3)
    p.dome((0.02, 0.03, 0.02), (0.1, 1, 0.1), 0.016, 0.018, (0.75, 0.42, 0.03))


@piece(14)
def rocks(p, r):
    stone(p, r, (0.30, 0.22, 0.26), (-0.03, 0, 0), moss=0.25)
    stone(p, r, (0.17, 0.12, 0.15), (0.17, 0, 0.06), moss=0.1, rings=10, sides=14)


@piece(15)
def sea_rock(p, r):
    stone(p, r, (1.15, 1.05, 0.85), (0.05, -0.42, 0.05), tone=(0.62, 0.64, 0.66), cuts=16, rough=0.07, rings=22, sides=32, repeat=0.9, moss=0.5)
    stone(p, r, (0.55, 0.55, 0.5), (-0.52, -0.38, 0.24), tone=(0.55, 0.57, 0.6), cuts=12, rough=0.07, rings=14, sides=20, repeat=0.9, moss=0.2)
    stone(p, r, (0.3, 0.34, 0.3), (0.3, -0.34, -0.5), tone=(0.55, 0.57, 0.6), cuts=10, rings=10, sides=14, repeat=0.9)


def crate_box(p, r, side, at, turn):
    m = turned((0, 1, 0), turn)
    at = np.asarray(at, float)

    def put(size, where, tone):
        board(p, size, m @ np.asarray(where, float) + at, turn=m, tone=np.array([1.45, 1.1, 0.8]) * tone, rng=r, edge=0.005)
    h, t, n = side / 2, side * 0.055, 4
    each = (side - 2 * t) / n
    for k in range(n):                                # the boards, then the frame over them
        y = t + each * (k + 0.5)
        for s in (-1, 1):
            put((side - 2.5 * t, each - 0.004, t * 0.7), (0, y, s * (h - t)), 0.85)
            put((t * 0.7, each - 0.004, side - 2.5 * t), (s * (h - t), y, 0), 0.85)
        put((side - 1.2 * t, t * 0.8, each - 0.004), (0, side - t, -h + t + each * (k + 0.5)), 0.95)
    f = side * 0.13
    for s in (-1, 1):
        for q in (-1, 1):
            put((f, side, t), (q * (h - f / 2), h, s * (h - t / 2)), 1.0)
            put((t, side, f - t), (q * (h - t / 2), h, s * (h - t - (f - t) / 2)), 1.0)
            put((side - 2 * f, f, t), (0, h + q * (h - f / 2), s * (h - t / 2)), 1.0)
            put((t, f, side - 2 * f), (s * (h - t / 2), h + q * (h - f / 2), 0), 1.0)
        put((f, t * 0.9, side - 0.01), (s * (h - f / 2), side + t * 0.25, 0), 1.05)
    for s in (-1, 1):
        for x in (-1, 1):
            for y in (0.065, 0.935):
                for axis in (0, 1):
                    q = [x * (h - f / 2), y * side, s * h]
                    o = [0, 0, s]
                    if axis:
                        q, o = [q[2], q[1], q[0]], [o[2], o[1], o[0]]
                    Plant.dome(p, m @ np.array(q) + at, m @ np.array(o, float), side * 0.016, 0.003, (0.10, 0.09, 0.08), look='iron', sides=6)


@piece(16)
def crate(p, r):
    crate_box(p, r, 0.33, (0, 0, 0), 0.08)
    crate_box(p, r, 0.21, (-0.02, 0.338, 0.01), -0.35)


def lathe(p, look, profile, colours, at=(0, 0, 0), sides=28, uneven=0.0, rng=None):
    """(radius, y) from the bottom up, turned round y; the bends of the profile stay soft."""
    q = np.asarray(profile, float)
    way = np.gradient(q, axis=0)
    o = rng.uniform(0, 6, 3) if rng is not None else np.zeros(3)
    pos, nor, col, idx = [], [], [], []
    for i, ((rad, y), (dr, dy)) in enumerate(zip(q, way)):
        for k in range(sides):
            t = 2 * math.pi * k / sides
            f = 1 + uneven * (math.sin(t * 2 + o[0] + y * 9) + math.sin(t * 3 + o[1] - y * 14))
            pos.append((at[0] + rad * f * math.sin(t), at[1] + y, at[2] + rad * f * math.cos(t)))
            nor.append((dy * math.sin(t), -dr, dy * math.cos(t)))
            stain = 1 + 0.16 * math.sin(t * 2.3 + o[2] + y * 31) * math.sin(y * 47 + t) + (rng.normal(0, 0.04) if rng is not None else 0)
            col.append(np.asarray(colours[min(i, len(colours) - 1)]) * stain)
    for i in range(len(q) - 1):
        for k in range(sides):
            n = (k + 1) % sides
            a, b, c, d = i * sides + k, i * sides + n, (i + 1) * sides + n, (i + 1) * sides + k
            idx += [a, b, c, a, c, d]
    p.add(look, pos, nor, np.array(col), None, idx)


CLAY = np.array([0.36, 0.135, 0.055])


def pot(p, r, tall, wide, at, handles):
    shape = [(0.0, 0.0), (0.26, 0.0), (0.30, 0.02), (0.42, 0.16), (0.5, 0.36), (0.49, 0.52), (0.40, 0.68), (0.27, 0.80), (0.23, 0.86), (0.25, 0.92), (0.32, 0.97),
             (0.335, 0.99), (0.32, 1.0), (0.28, 0.985), (0.215, 0.92), (0.19, 0.84), (0.22, 0.74), (0.0, 0.55)]
    shade = [CLAY * f for f in (0.4, 0.45, 0.55, 0.75, 0.95, 1.05, 1.1, 1.0, 0.8, 0.95, 1.15, 1.3, 1.25, 0.9, 0.35, 0.15, 0.05, 0.02)]
    lathe(p, 'clay', [(x * wide, y * tall) for x, y in shape], shade, at, uneven=0.008, rng=r)
    for s in handles:
        pts = [np.array(at) + np.array([s * wide * x, tall * y, 0]) for x, y in ((0.25, 0.9), (0.36, 0.93), (0.47, 0.87), (0.49, 0.77), (0.43, 0.66))]
        p.stem(pts, wide * 0.045, CLAY * 1.05, 8)
        p.parts['clay_handle'] = p.parts.pop('leaf') if 'clay_handle' not in p.parts else p.parts['clay_handle']
        if 'leaf' in p.parts:
            q = p.parts.pop('leaf')
            p.add('clay_handle', *[np.concatenate(v) for v in q[:5]])


@piece(17)
def pots(p, r):
    pot(p, r, 0.31, 0.25, (0, 0, 0), (-1, 1))
    pot(p, r, 0.17, 0.19, (0.20, 0, 0.07), ())


@piece(18)
def books(p, r):
    y = 0.0
    for k, (cover, tall) in enumerate((((0.11, 0.045, 0.018), 0.050), ((0.14, 0.016, 0.014), 0.036), ((0.022, 0.06, 0.03), 0.046), ((0.10, 0.055, 0.022), 0.030), ((0.045, 0.04, 0.06), 0.040))):
        m = turned((0, 1, 0), r.normal(0.1, 0.3))
        w, d = 0.20 * r.uniform(0.85, 1.05), 0.27 * r.uniform(0.85, 1.05)
        x, z = r.normal(0, 0.012, 2)

        def put(size, where, tone, look):
            board(p, size, m @ np.asarray(where, float) + (x, y, z), turn=m, tone=tone, look=look, edge=0.0025)
        put((w - 0.012, tall - 0.012, d - 0.014), (0.004, tall / 2, 0), (0.50, 0.40, 0.24), 'paper')
        for s in (-1, 1):
            put((w, 0.006, d), (0, tall / 2 + s * (tall / 2 - 0.003), 0), cover, 'leather')
        put((0.008, tall, d), (-w / 2, tall / 2, 0), np.array(cover) * 0.9, 'leather')
        for q in (-0.3, 0, 0.3):
            put((0.006, tall * 1.02, 0.010), (-w / 2 - 0.004, tall / 2, q * d), np.array(cover) * 1.3, 'leather')
        for q in (-0.38, 0.38):
            put((0.0125, tall * 0.9, 0.006), (-w / 2 + 0.001, tall / 2, q * d), (0.5, 0.3, 0.06), 'leather')
        y += tall


@piece(19)
def boat(p, r):                   # about 1.7 long, its bows to +z; y 0 is the water
    long, rows, n = 1.7, 6, 15

    def side_at(t, v):            # t -1 (stern) .. 1 (bows), v 0 (keel) .. 1 (its edge): half the width, the height
        full = (1 - max(0.0, t) ** 2.6) ** 0.9 if t > 0 else 1 - 0.28 * abs(t) ** 2
        return 0.36 * full * math.sin(math.pi / 2 * min(1, v * 0.72 + 0.28)) * (v ** 0.55), -0.12 + 0.34 * v ** 1.35 + 0.10 * abs(t) ** 2.5 * (0.4 + 0.6 * v)
    for s in (-1, 1):
        for k in range(rows):
            tone = r.uniform(0.75, 1.1)
            for inner in (0, 1):
                pos, uv, row = [], [], r.integers(PLANKS) + 0.1
                for i in range(n):
                    t = -1 + 2 * i / (n - 1)
                    for e in (0, 1):      # each plank laps over the one below
                        w, h = side_at(t, (k + e * 1.08) / rows)
                        w += (0.010 if e == 0 and k else 0.0) - 0.016 * inner
                        pos.append((s * w, h + 0.004 * inner, t * long / 2))
                        uv.append((t * long / 2 / PLANK_LONG + k * 0.21, (row + 0.8 * e) / PLANKS))
                pos = np.array(pos)
                idx = [v for i in range(n - 1) for v in (i * 2, i * 2 + 1, i * 2 + 3, i * 2, i * 2 + 3, i * 2 + 2)]
                nor = np.array([unit(np.cross(pos[min(j + 2, 2 * n - 1 - (1 - j % 2))] - pos[max(j - 2, j % 2)], pos[j | 1] - pos[j & ~1]) * (1 if s > 0 else -1)) for j in range(2 * n)])
                want = np.sign((nor[:, 0] * s).sum()) or 1
                nor = nor * want * (-1 if inner else 1)
                a, b, c = (pos[idx[q]] for q in (6 * (n // 2), 6 * (n // 2) + 1, 6 * (n // 2) + 2))
                if np.dot(np.cross(b - a, c - a), nor[2 * (n // 2)]) < 0:
                    idx = [idx[q + o] for q in range(0, len(idx), 3) for o in (0, 2, 1)]
                p.add('wood', pos, nor, np.array([1.25, 1.0, 0.8]) * tone * (0.55 if inner else 0.8) * (0.6 + 0.4 * (k + 1) / rows), uv, idx)
        for i in range(n - 1):            # the rail on top
            (w0, h0), (w1, h1) = side_at(-1 + 2 * i / (n - 1), 1), side_at(-1 + 2 * (i + 1) / (n - 1), 1)
            a, b = np.array([s * w0, h0 + 0.01, (-1 + 2 * i / (n - 1)) * long / 2]), np.array([s * w1, h1 + 0.01, (-1 + 2 * (i + 1) / (n - 1)) * long / 2])
            z = unit(b - a)
            x = unit(np.cross((0, 1, 0), z))
            board(p, (0.045, 0.03, np.linalg.norm(b - a) + 0.012), (a + b) / 2, turn=np.stack([x, np.cross(z, x), z], 1), tone=(1.5, 1.2, 0.95), edge=0.008)
    w, h = side_at(-1, 1)
    for k in range(4):                    # its stern
        w0, h0 = side_at(-1, (k + 0.5) / 4)
        board(p, (2 * w0 + 0.01, (h + 0.12) / 4 + 0.03, 0.03), (0, h0 - 0.01, -long / 2), rng=r, tone=(1.2, 0.95, 0.75))
    for z in (-0.38, 0.22):
        w, h = side_at(z / long * 2, 0.72)
        board(p, (2 * w, 0.028, 0.17), (0, h, z), rng=r, tone=(1.5, 1.2, 0.95))
    for z in np.linspace(-0.62, 0.55, 6):      # its ribs
        for s in (-1, 1):
            pts = [np.array([s * (side_at(z / long * 2, v)[0] - 0.026), side_at(z / long * 2, v)[1] + 0.006, z]) for v in (0.05, 0.3, 0.55, 0.8, 0.98)]
            for a, b in zip(pts, pts[1:]):
                y = unit(b - a)
                x = unit(np.cross(y, (0, 0, 1)))
                board(p, (0.02, np.linalg.norm(b - a) + 0.008, 0.032), (a + b) / 2, turn=np.stack([x, y, np.cross(x, y)], 1), tone=(0.95, 0.75, 0.6), edge=0.004)
    board(p, (0.16, 0.014, long * 0.72), (0, -0.075, -0.05), tone=(0.85, 0.68, 0.52))


WIDE, DEEP_BOX, HIGH = toy.BOX_W, toy.BOX_D, toy.BOX_H
LID_R = DEEP_BOX / 2


@piece(21)
def box_base(p, r):
    rows = 3
    each = HIGH / rows
    for k in range(rows):
        y = each * (k + 0.5)
        for s in (-1, 1):
            board(p, (WIDE - 0.02, each - 0.005, 0.026), (0, y, s * (DEEP_BOX / 2 - 0.013)), rng=r, tone=(1.25, 0.95, 0.72))
            board(p, (0.026, each - 0.005, DEEP_BOX - 0.056), (s * (WIDE / 2 - 0.023), y, 0), rng=r, tone=(1.15, 0.88, 0.68))
    board(p, (WIDE - 0.05, 0.02, DEEP_BOX - 0.05), (0, 0.02, 0), rng=r, tone=(0.6, 0.45, 0.35))
    for a in np.linspace(-0.2, 0.2, 5):           # the gold that shines out when it opens
        for b in np.linspace(-0.11, 0.11, 4):
            p.dome((a + r.normal(0, 0.02), 0.10 + r.uniform(0, 0.025), b + r.normal(0, 0.015)), (r.normal(0, 0.25), 1, r.normal(0, 0.25)), 0.042, 0.02, (0.9, 0.58, 0.14), look='gold', sides=10)


def lid_arc(k, n):
    a = math.pi * k / n
    return math.cos(a), math.sin(a)


@piece(22)
def box_lid(p, r):                # its hinge at the origin, its front at z = DEEP_BOX; staves over an arch
    n = 7
    for k in range(n):
        (c0, s0), (c1, s1) = lid_arc(k, n), lid_arc(k + 1, n)
        a = math.pi * (k + 0.5) / n
        mid = np.array([0, math.sin(a) * LID_R * 0.93 * 0.95, LID_R + math.cos(a) * LID_R * 0.93])
        long = math.hypot(c1 - c0, s1 - s0) * LID_R * 0.95
        board(p, (WIDE - 0.02, 0.026, long - 0.004), mid, turn=turned((1, 0, 0), math.pi / 2 - a), rng=r, tone=(1.25, 0.95, 0.72))
    for s in (-1, 1):
        x = s * (WIDE / 2 - 0.022)
        for k in range(3):        # its two rounded ends
            y0, y1 = LID_R * 0.86 * k / 3, LID_R * 0.86 * (k + 1) / 3
            w = 2 * math.sqrt(max(0.0, (LID_R * 0.88) ** 2 - ((y0 + y1) / 2) ** 2))
            board(p, (0.022, y1 - y0 - 0.003, w), (x, (y0 + y1) / 2 + 0.005, LID_R), rng=r, tone=(1.1, 0.85, 0.65))


@piece(23)
def band_base(p, r):              # pale: the game gives the iron its colour by what is inside
    for s in (-1, 1):
        z = s * (DEEP_BOX / 2 + 0.004)
        for x in (-0.2, 0.2):
            board(p, (0.055, HIGH, 0.012), (x, HIGH / 2, z), look='band', edge=0.003)
            for y in (0.035, 0.12, HIGH - 0.035):
                rivet(p, (x, y, z + s * 0.006), (0, 0, s))
        board(p, (WIDE + 0.012, 0.03, 0.012), (0, HIGH - 0.016, z), look='band', edge=0.003)
        board(p, (WIDE + 0.012, 0.03, 0.012), (0, 0.015, z), look='band', edge=0.003)
        for x in (-WIDE / 2 + 0.018, WIDE / 2 - 0.018):
            board(p, (0.04, HIGH, 0.014), (x, HIGH / 2, z), look='band', edge=0.003)
        for y in (HIGH - 0.016, 0.015):
            board(p, (0.012, 0.03, DEEP_BOX + 0.01), (s * (WIDE / 2 + 0.002), y, 0), look='band', edge=0.003)


@piece(24)
def band_lid(p, r):
    n = 7
    for x in (-0.2, 0.2, -WIDE / 2 + 0.014, WIDE / 2 - 0.014):
        for k in range(n):
            a = math.pi * (k + 0.5) / n
            at = np.array([x, math.sin(a) * LID_R * 0.97, LID_R + math.cos(a) * LID_R * 0.99])
            board(p, (0.055 if abs(x) < 0.25 else 0.03, 0.012, math.pi * LID_R / n * 1.03), at, turn=turned((1, 0, 0), math.pi / 2 - a), look='band', edge=0.003)
            if k % 2 == 0 and abs(x) < 0.25:
                out = np.array([0, math.sin(a), math.cos(a)])
                rivet(p, at + out * 0.006, out)
    board(p, (0.12, 0.11, 0.022), (0, -0.03, DEEP_BOX + 0.014), look='band', edge=0.006)      # the lock
    board(p, (0.055, 0.016, 0.03), (0, 0.035, DEEP_BOX + 0.022), look='band', edge=0.006)
    board(p, (0.014, 0.034, 0.004), (0, -0.035, DEEP_BOX + 0.0265), look='hole', edge=0.001)


# ---- the file ----

MATERIALS = {
    'leaf': {'roughness': 0.52, 'double': True},
    'petal': {'roughness': 0.6, 'double': True},
    'stone': {'pictures': 'stones'},
    'moss': {'pictures': 'stones'},
    'wood': {'pictures': 'planks'},
    'band': {'roughness': 0.42, 'metallic': 0.75},
    'gold': {'roughness': 0.28, 'metallic': 0.9, 'glow': (0.9, 0.42, 0.08)},
    'iron': {'roughness': 0.5, 'metallic': 0.7},
    'clay': {'roughness': 0.82, 'double': True},
    'clay_handle': {'roughness': 0.82},
    'paper': {'roughness': 0.9},
    'leather': {'roughness': 0.55},
    'hole': {'roughness': 1.0, 'colour': (0.01, 0.01, 0.01, 1)},
}


class Writer:
    def __init__(self, looks=LOOKS):
        self.blob, self.at = bytearray(), looks
        self.doc = {'asset': {'version': '2.0', 'generator': 'TOMS make_real_things.py'}, 'scene': 0, 'scenes': [{'nodes': []}], 'nodes': [], 'meshes': [], 'accessors': [],
                    'bufferViews': [], 'materials': [], 'images': [], 'textures': [], 'samplers': [{'wrapS': 10497, 'wrapT': 10497, 'magFilter': 9729, 'minFilter': 9987}]}
        self.looks, self.files = {}, {}

    def view(self, data, target=None):
        self.blob.extend(b'\0' * (-len(self.blob) % 4))
        v = {'buffer': 0, 'byteOffset': len(self.blob), 'byteLength': len(data)}
        if target:
            v['target'] = target
        self.blob.extend(data)
        self.doc['bufferViews'].append(v)
        return len(self.doc['bufferViews']) - 1

    def accessor(self, a, kind, comp, target, box=False):
        out = {'bufferView': self.view(a.tobytes(), target), 'componentType': comp, 'count': len(a), 'type': kind}
        if box:
            out['min'], out['max'] = a.min(0).tolist(), a.max(0).tolist()
        self.doc['accessors'].append(out)
        return len(self.doc['accessors']) - 1

    def picture(self, **image):
        key = json.dumps(image)
        if key not in self.files:
            self.doc['images'].append(image)
            self.doc['textures'].append({'source': len(self.doc['images']) - 1, 'sampler': 0})
            self.files[key] = len(self.doc['textures']) - 1
        return {'index': self.files[key]}

    def material(self, look):
        if look not in self.looks:
            m = MATERIALS[look]
            pbr = {'metallicFactor': m.get('metallic', 0.0), 'roughnessFactor': m.get('roughness', 1.0)}
            out = {'name': look, 'pbrMetallicRoughness': pbr}
            if 'colour' in m:
                pbr['baseColorFactor'] = list(m['colour'])
            if m.get('double'):
                out['doubleSided'] = True
            if 'glow' in m:
                out['emissiveFactor'] = list(m['glow'])
            if 'pictures' in m:
                f = self.at + m['pictures']
                if not m.get('flat'):
                    pbr['baseColorTexture'] = self.picture(uri=f + '_c.ktx')
                    pbr['metallicRoughnessTexture'] = out['occlusionTexture'] = self.picture(uri=self.at + m.get('rough', m['pictures']) + '_r.ktx')
                out['normalTexture'] = self.picture(uri=f + '_n.ktx')
            self.doc['materials'].append(out)
            self.looks[look] = len(self.doc['materials']) - 1
        return self.looks[look]

    def node(self, name, parts, at=None):
        prims = []
        for look, (pos, nor, col, uv, idx) in parts.items():
            f = lambda a: np.asarray(a, '<f4')
            prims.append({'attributes': {'POSITION': self.accessor(f(pos), 'VEC3', 5126, 34962, True), 'NORMAL': self.accessor(f(nor), 'VEC3', 5126, 34962),
                                         'COLOR_0': self.accessor(f(col), 'VEC3', 5126, 34962), 'TEXCOORD_0': self.accessor(f(uv), 'VEC2', 5126, 34962)},
                          'indices': self.accessor(np.asarray(idx, '<u4'), 'SCALAR', 5125, 34963), 'material': look if isinstance(look, int) else self.material(look)})
        self.doc['meshes'].append({'name': name, 'primitives': prims})
        node = {'name': name, 'mesh': len(self.doc['meshes']) - 1}
        if at is not None:
            node['translation'] = [float(v) for v in at]
        self.doc['nodes'].append(node)
        self.doc['scenes'][0]['nodes'].append(len(self.doc['nodes']) - 1)

    def save(self, path):
        self.blob.extend(b'\0' * (-len(self.blob) % 4))
        self.doc['buffers'] = [{'byteLength': len(self.blob)}]
        text = json.dumps(self.doc, separators=(',', ':')).encode()
        text += b' ' * (-len(text) % 4)
        path.write_bytes(struct.pack('<III', 0x46546C67, 2, 28 + len(text) + len(self.blob)) + struct.pack('<II', len(text), 0x4E4F534A) + text +
                         struct.pack('<II', len(self.blob), 0x004E4942) + bytes(self.blob))


class Source:
    """A light model from make_model.py, its points where they are in the model."""

    def __init__(self, path):
        raw = path.read_bytes()
        n = struct.unpack('<I', raw[12:16])[0]
        self.doc, self.blob = json.loads(raw[20:20 + n]), raw[28 + n:]

    def read(self, i):
        a = self.doc['accessors'][i]
        v = self.doc['bufferViews'][a['bufferView']]
        kind = {5126: '<f4', 5125: '<u4', 5123: '<u2', 5121: '<u1'}[a['componentType']]
        wide = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
        at, each = v.get('byteOffset', 0) + a.get('byteOffset', 0), np.dtype(kind).itemsize * wide
        step = v.get('byteStride', each)
        rows = np.frombuffer(self.blob, np.uint8, count=step * (a['count'] - 1) + each, offset=at)
        rows = np.stack([rows[k * step:k * step + each] for k in range(a['count'])]) if step != each else rows.reshape(a['count'], each)
        out = np.frombuffer(rows.tobytes(), kind).reshape(a['count'], wide)
        return out if a['componentType'] in (5126, 5125) or a['type'] == 'SCALAR' else out / np.iinfo(kind).max

    def into(self, w, name, measured, size, foot, long_to_z, tone):
        parts, points = {}, []
        for node in self.doc['nodes']:
            if 'mesh' not in node:
                continue
            t, s = np.array(node.get('translation', (0, 0, 0))), np.array(node.get('scale', (1, 1, 1)))
            for p in self.doc['meshes'][node['mesh']]['primitives']:
                a = p['attributes']
                pos = self.read(a['POSITION']) * s + t
                parts.setdefault(p['material'], []).append((pos, self.read(a['NORMAL']), self.read(a['TEXCOORD_0']), self.read(p['indices']).reshape(-1)))
                points.append(pos)
        points = np.concatenate(points)
        m = np.eye(3)
        if long_to_z:
            flat = points[:, [0, 2]] - points[:, [0, 2]].mean(0)
            x, z = np.linalg.eigh(flat.T @ flat)[1][:, 1]
            m = turned((0, 1, 0), -math.atan2(x, z))
            points = points @ m.T
        low, high = points.min(0), points.max(0)
        scale = size / (high[1] - low[1] if measured == 'y' else max(high[0] - low[0], high[2] - low[2]))
        mid = np.array([(low[0] + high[0]) / 2, low[1], (low[2] + high[2]) / 2])
        out = {}
        for material, rows in parts.items():
            src = json.loads(json.dumps(self.doc['materials'][material]))
            src['name'] = name

            def picture(ref):
                if ref:
                    image = self.doc['images'][self.doc['textures'][ref['index']]['source']]
                    v = self.doc['bufferViews'][image['bufferView']]
                    at = v.get('byteOffset', 0)
                    ref['index'] = w.picture(bufferView=w.view(self.blob[at:at + v['byteLength']]), mimeType=image['mimeType'])['index']
            pbr = src.get('pbrMetallicRoughness', {})
            for ref in (pbr.get('baseColorTexture'), pbr.get('metallicRoughnessTexture'), src.get('normalTexture'), src.get('occlusionTexture'), src.get('emissiveTexture')):
                picture(ref)
            w.doc['materials'].append(src)
            base, every = 0, [[], [], [], [], []]
            for pos, nor, uv, idx in rows:
                for k, v in enumerate(((pos @ m.T - mid) * scale + (0, foot, 0), nor @ m.T, np.broadcast_to(np.asarray(tone, float), (len(pos), 3)), uv, idx.astype(np.int64) + base)):
                    every[k].append(v)
                base += len(pos)
            out[len(w.doc['materials']) - 1] = [np.concatenate(v) for v in every]
        w.node(name, out)
        return sum(len(v[4]) for v in out.values()) // 3


def fill(w):
    """Every piece into the kit (make_volcano_things.py's has them too)."""
    toy.check_facing()
    for name, p in PIECES.items():
        print('%-14s %6d triangles  %s' % (name, p.triangles(), ', '.join(p.parts)))
        w.node(name, p.arrays(), toy.HINGE if name in toy.LIDS else None)
    for name, (model, measured, size, foot, turn, tone) in MODELLED.items():
        path = MODELS / (model + '.glb')
        if path.is_file():
            print('%-14s %6d triangles  from %s' % (name, Source(path).into(w, name, measured, size, foot, turn, tone), model))
        else:
            print('%-14s        the plain one (%s is not made yet)' % (name, model))
    have = {n['name'] for n in w.doc['nodes']}
    for glow, e in toy.GLOWS.items():                 # the rest as it is
        MATERIALS['toy_' + glow] = {'roughness': 0.7, 'glow': e} if glow else {'roughness': 0.7}
    for name, p in toy.PIECES.items():
        if name not in have:
            w.node(name, {'toy_' + glow: [np.array(pos), np.array(nor), np.array(col), np.zeros((len(pos), 2)), np.array(idx)] for glow, (pos, nor, col, idx) in p.parts.items()},
                   toy.HINGE if name in toy.LIDS else None)


def main():
    w = Writer()
    fill(w)
    if '--list' in sys.argv:
        return
    w.save(OUT)
    print('%d pieces -> %s (%.1f MB)' % (len(w.doc['nodes']), OUT.relative_to(ROOT), OUT.stat().st_size / 1e6))


if __name__ == '__main__':
    main()
