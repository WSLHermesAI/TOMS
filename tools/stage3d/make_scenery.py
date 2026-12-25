#!/usr/bin/env python3
"""make_scenery.py -- the small 3D things of the walking floors (docs/gameplay/44_FLOOR_SCENERY.md), made by code: no art tool needed.

  python tools/stage3d/make_scenery.py            write assets/media/stage3d/scenery/ (things.glb, liquid_c.jpg, liquid_n.jpg)
  python tools/stage3d/make_scenery.py --list     the pieces and their triangles; writes nothing

things.glb holds one root node a piece (stage3d.json "scenery" names them): coloured by its vertices, no textures, standing on
y = 0 with its front to +z, about as big as its real size in metres. The treasure box is four nodes (its wood and its bands, each
with a lid turning on its hinge). The liquid's two pictures repeat without a seam; every look gives them its own colour.
"""
import json
import math
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'assets' / 'media' / 'stage3d' / 'scenery'

# colours as seen on the screen (sRGB 0..255); written linear
WOOD, WOOD_D, IRON, GOLD = (150, 92, 44), (96, 56, 28), (74, 78, 90), (240, 180, 50)
RED, CREAM, WHITE, BLACK = (214, 48, 40), (246, 232, 200), (248, 248, 250), (22, 20, 26)
GREEN, GREEN_D, LEAF = (88, 164, 62), (48, 112, 50), (128, 196, 70)
BLUE, SKY, VIOLET, PINK = (60, 110, 220), (120, 200, 250), (140, 84, 220), (250, 130, 180)
YELLOW, ORANGE, STONE, STONE_D = (255, 210, 40), (255, 140, 30), (140, 138, 134), (98, 96, 98)
BONE, SAND, ICE = (232, 224, 200), (216, 176, 110), (190, 230, 255)

GLOWS = {'': (0, 0, 0), 'warm': (1.2, 0.5, 0.10), 'cool': (0.05, 0.28, 0.55), 'violet': (0.24, 0.06, 0.48), 'red': (1.5, 0.26, 0.04)}


def linear(c):
    return tuple((v / 255.0) ** 2.2 for v in c)


class Piece:
    """Triangles by glow; every shape is put in place by `at`, `turn` (degrees about x, y, z) and `scale`."""

    def __init__(self):
        self.parts = {}

    def add(self, pos, nor, idx, colour, glow=''):
        p = self.parts.setdefault(glow, ([], [], [], []))
        base = len(p[0])
        p[0].extend(pos)
        p[1].extend(nor)
        p[2].extend([linear(colour)] * len(pos))
        p[3].extend(i + base for i in idx)

    @staticmethod
    def place(pos, nor, at, turn, scale):
        s = np.array(scale if isinstance(scale, (tuple, list)) else (scale,) * 3, float)
        rx, ry, rz = (math.radians(a) for a in turn)
        mx = np.array([[1, 0, 0], [0, math.cos(rx), -math.sin(rx)], [0, math.sin(rx), math.cos(rx)]])
        my = np.array([[math.cos(ry), 0, math.sin(ry)], [0, 1, 0], [-math.sin(ry), 0, math.cos(ry)]])
        mz = np.array([[math.cos(rz), -math.sin(rz), 0], [math.sin(rz), math.cos(rz), 0], [0, 0, 1]])
        m = my @ mx @ mz
        p = (np.array(pos, float) * s) @ m.T + np.array(at, float)
        n = (np.array(nor, float) / np.where(s == 0, 1, s)) @ m.T
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        return p.tolist(), n.tolist()

    def lathe(self, profile, colour, at=(0, 0, 0), turn=(0, 0, 0), scale=1.0, sides=12, glow=''):
        """profile: (radius, y) from the bottom up, turned round y."""
        pos, nor, idx = [], [], []
        rows = len(profile)
        for i, (r, y) in enumerate(profile):
            a, b = profile[max(0, i - 1)], profile[min(rows - 1, i + 1)]
            dr, dy = b[0] - a[0], b[1] - a[1]
            length = math.hypot(dr, dy) or 1.0
            for k in range(sides + 1):
                t = 2 * math.pi * k / sides
                pos.append((r * math.sin(t), y, r * math.cos(t)))
                nor.append((dy / length * math.sin(t), -dr / length, dy / length * math.cos(t)))
        w = sides + 1
        for i in range(rows - 1):
            for k in range(sides):
                a, b, c, d = i * w + k, i * w + k + 1, (i + 1) * w + k + 1, (i + 1) * w + k
                idx += [a, b, c, a, c, d]
        self.add(*self.place(pos, nor, at, turn, scale), idx, colour, glow)

    def ball(self, colour, at=(0, 0, 0), scale=1.0, turn=(0, 0, 0), sides=12, rings=7, glow=''):
        self.lathe([(math.sin(math.pi * i / rings), -math.cos(math.pi * i / rings)) for i in range(rings + 1)], colour, at, turn, scale, sides, glow)

    def rod(self, colour, r0, r1, h, at=(0, 0, 0), turn=(0, 0, 0), sides=8, glow=''):
        self.lathe([(0, 0), (r0, 0), (r0, 0.001), (r1, h - 0.001), (r1, h), (0, h)], colour, at, turn, 1.0, sides, glow)

    def gem(self, colour, r, h, at=(0, 0, 0), turn=(0, 0, 0), sides=6, glow=''):
        """A pointed crystal with flat faces."""
        rings = [(r * 0.75, 0.0), (r, h * 0.62), (0.0, h)]
        pos, nor, idx = [], [], []
        for i in range(2):
            for k in range(sides):
                q = []
                for rr, y, kk in ((*rings[i], k), (*rings[i], k + 1), (*rings[i + 1], k + 1), (*rings[i + 1], k)):
                    t = 2 * math.pi * kk / sides
                    q.append((rr * math.sin(t), y, rr * math.cos(t)))
                n = np.cross(np.subtract(q[1], q[0]), np.subtract(q[2], q[0]))
                n = n / (np.linalg.norm(n) or 1.0)
                b = len(pos)
                pos += q
                nor += [tuple(n)] * 4
                idx += [b, b + 1, b + 2, b, b + 2, b + 3]
        self.add(*self.place(pos, nor, at, turn, 1.0), idx, colour, glow)

    def box(self, colour, size, at=(0, 0, 0), turn=(0, 0, 0), glow=''):
        """at: the middle of its bottom."""
        x, y, z = size[0] / 2, size[1], size[2] / 2
        faces = [((0, 0, 1), [(-x, 0, z), (x, 0, z), (x, y, z), (-x, y, z)]), ((0, 0, -1), [(x, 0, -z), (-x, 0, -z), (-x, y, -z), (x, y, -z)]),
                 ((1, 0, 0), [(x, 0, z), (x, 0, -z), (x, y, -z), (x, y, z)]), ((-1, 0, 0), [(-x, 0, -z), (-x, 0, z), (-x, y, z), (-x, y, -z)]),
                 ((0, 1, 0), [(-x, y, z), (x, y, z), (x, y, -z), (-x, y, -z)]), ((0, -1, 0), [(-x, 0, -z), (x, 0, -z), (x, 0, z), (-x, 0, z)])]
        pos, nor, idx = [], [], []
        for n, q in faces:
            b = len(pos)
            pos += q
            nor += [n] * 4
            idx += [b, b + 1, b + 2, b, b + 2, b + 3]
        self.add(*self.place(pos, nor, at, turn, 1.0), idx, colour, glow)

    def blade(self, colour, w, h, at, turn, lean=0.0):
        """A leaf of grass: two sides, so it is seen from both."""
        pos = [(-w, 0, 0), (w, 0, 0), (w * 0.6, h * 0.6, lean * 0.45), (-w * 0.6, h * 0.6, lean * 0.45), (0, h, lean)]
        for side in (1, -1):
            order = [0, 1, 2, 0, 2, 3, 3, 2, 4]
            idx = order if side > 0 else [i for t in range(0, 9, 3) for i in (order[t], order[t + 2], order[t + 1])]
            self.add(*self.place(pos, [(0, 0.8, side * 0.6)] * 5, at, turn, 1.0), idx, colour)

    def eyes(self, x, y, z, r, looks=(0.0, 0.0)):
        """Round eyes with a pupil: what makes a thing silly."""
        for s in (-1, 1):
            self.ball(WHITE, (s * x, y, z), r, sides=10, rings=6)
            self.ball(BLACK, (s * x + looks[0] * r, y + looks[1] * r, z + r * 0.62), r * 0.52, sides=8, rings=5)

    def triangles(self):
        return sum(len(p[3]) for p in self.parts.values()) // 3


PIECES = {}


def piece(fn):
    p = Piece()
    fn(p)
    PIECES[fn.__name__] = p
    return fn


# ---- things on the ground and on the walls ------------------------------------------------------------------------------
def mushrooms(p, cap, spots, glow=''):
    for x, z, s in ((0, 0, 1.0), (0.13, 0.06, 0.62), (-0.10, 0.10, 0.48)):
        p.rod(CREAM, 0.045 * s, 0.032 * s, 0.17 * s, (x, 0, z))
        p.lathe([(0.03, 0.0), (0.15, 0.0), (0.145, 0.04), (0.10, 0.10), (0.0, 0.125)], cap, (x, 0.15 * s, z), scale=s, glow=glow)
        for a in (0.4, 2.3, 4.2):
            p.ball(spots, (x + 0.092 * s * math.sin(a), (0.15 + 0.082) * s + 0.0, z + 0.092 * s * math.cos(a)), 0.022 * s, sides=6, rings=4)


@piece
def mushroom(p): mushrooms(p, RED, WHITE)


@piece
def mushroom_glow(p): mushrooms(p, SKY, WHITE, 'cool')


@piece
def grass(p):
    for k in range(9):
        a = k * 2.4
        p.blade((GREEN, LEAF, GREEN_D)[k % 3], 0.022, 0.20 + 0.05 * (k % 4), (0.07 * math.sin(a), 0, 0.07 * math.cos(a)), (0, math.degrees(a), 0), 0.09)


@piece
def flowers(p):
    for k, c in enumerate((PINK, YELLOW, WHITE, VIOLET)):
        a = k * 1.7 + 0.4
        x, z, h = 0.10 * math.sin(a), 0.10 * math.cos(a), 0.17 + 0.035 * k
        p.rod(GREEN_D, 0.008, 0.008, h, (x, 0, z), sides=5)
        for j in range(5):
            b = j * 2 * math.pi / 5
            p.ball(c, (x + 0.034 * math.sin(b), h, z + 0.034 * math.cos(b)), (0.026, 0.012, 0.026), sides=6, rings=4)
        p.ball(ORANGE, (x, h + 0.008, z), 0.018, sides=6, rings=4)
    for k in range(4):
        p.blade(GREEN, 0.02, 0.12, (0, 0, 0), (0, k * 90 + 20, 0), 0.08)


def crystals(p, c, glow):
    for x, z, r, h, tx, tz in ((0, 0, 0.075, 0.42, 0, 4), (0.09, 0.03, 0.05, 0.27, 6, -20), (-0.08, 0.05, 0.045, 0.24, 14, 18), (0.01, -0.08, 0.04, 0.20, -18, 2)):
        p.gem(c, r, h, (x, 0, z), (tx, 0, tz), glow=glow)


@piece
def crystal(p): crystals(p, VIOLET, 'violet')


@piece
def ice_shards(p): crystals(p, ICE, '')


@piece
def stalagmite(p):
    for x, z, r, h in ((0, 0, 0.11, 0.40), (0.12, 0.05, 0.07, 0.22), (-0.09, 0.08, 0.06, 0.16)):
        p.lathe([(r, 0), (r * 0.72, h * 0.25), (r * 0.42, h * 0.6), (0.0, h)], STONE_D, (x, 0, z), sides=7)


@piece
def rocks(p):
    for x, z, s, c in ((0, 0, (0.15, 0.10, 0.12), STONE), (0.14, 0.07, (0.07, 0.05, 0.08), STONE_D), (-0.13, 0.06, (0.06, 0.045, 0.055), STONE)):
        p.ball(c, (x, s[1] * 0.6, z), s, (0, x * 300, 8), sides=6, rings=4)


@piece
def ember_rocks(p):
    for x, z, s in ((0, 0, 0.14), (0.15, 0.06, 0.07), (-0.12, 0.08, 0.06)):
        p.ball((52, 40, 40), (x, s * 0.5, z), (s, s * 0.8, s), (0, x * 400, 0), sides=6, rings=4)
        p.ball(ORANGE, (x, s * 0.28, z), (s * 1.04, s * 0.22, s * 1.04), sides=7, rings=4, glow='red')


@piece
def bones(p):
    p.ball(BONE, (0, 0.10, 0), (0.10, 0.095, 0.105))
    p.box(BONE, (0.10, 0.05, 0.08), (0, 0.005, 0.055))
    for s in (-1, 1):
        p.ball(BLACK, (s * 0.038, 0.105, 0.088), (0.027, 0.03, 0.02), sides=8, rings=5)
    for a, y in ((35, 0.02), (-40, 0.045)):
        t = math.radians(a)
        p.rod(BONE, 0.016, 0.016, 0.34, (-0.17 * math.cos(t), y, 0.17 * math.sin(t) - 0.02), (0, a, -90), sides=6)
        for s in (-1, 1):
            p.ball(BONE, (s * 0.17 * math.cos(t), y, -s * 0.17 * math.sin(t) - 0.02), 0.03, sides=6, rings=4)


@piece
def candles(p):
    for x, z, h in ((0, 0, 0.20), (0.08, 0.05, 0.12), (-0.07, 0.06, 0.15)):
        p.rod(CREAM, 0.035, 0.032, h, (x, 0, z))
        p.lathe([(0, 0), (0.016, 0.02), (0.0, 0.07)], YELLOW, (x, h, z), sides=6, glow='warm')


@piece
def lantern(p):
    p.rod(IRON, 0.10, 0.08, 0.05)
    p.rod(IRON, 0.02, 0.02, 0.34, (0, 0.04, 0))
    p.rod(IRON, 0.075, 0.075, 0.02, (0, 0.36, 0))
    p.ball(YELLOW, (0, 0.46, 0), (0.06, 0.08, 0.06), glow='warm')
    for k in range(4):
        a = math.radians(45 + 90 * k)
        p.rod(IRON, 0.008, 0.008, 0.18, (0.07 * math.sin(a), 0.37, 0.07 * math.cos(a)), sides=5)
    p.lathe([(0.10, 0.0), (0.05, 0.05), (0.0, 0.09)], IRON, (0, 0.545, 0), sides=8)


@piece
def barrel(p):
    p.lathe([(0, 0), (0.12, 0), (0.15, 0.10), (0.155, 0.18), (0.15, 0.26), (0.12, 0.36), (0.105, 0.36), (0.10, 0.34), (0, 0.34)], WOOD)
    for y, r in ((0.07, 0.146), (0.29, 0.146)):
        p.lathe([(r, 0), (r + 0.008, 0.005), (r + 0.008, 0.03), (r, 0.035)], IRON, (0, y, 0))


@piece
def crate(p):
    p.box(WOOD, (0.28, 0.28, 0.28), turn=(0, 14, 0))
    for y in (0.0, 0.245):
        p.box(WOOD_D, (0.31, 0.045, 0.31), (0, y, 0), (0, 14, 0))
    p.box(WOOD, (0.17, 0.17, 0.17), (0.02, 0.29, 0.0), (0, -20, 0))


@piece
def pots(p):
    for x, z, s, c in ((0, 0, 1.0, (196, 104, 60)), (0.17, 0.06, 0.66, (70, 130, 170))):
        p.lathe([(0, 0), (0.07, 0), (0.12, 0.09), (0.115, 0.17), (0.06, 0.23), (0.055, 0.26), (0.08, 0.285), (0.06, 0.285), (0.045, 0.25), (0, 0.24)], c, (x, 0, z), scale=s)
        p.lathe([(0.121, 0), (0.125, 0.012), (0.121, 0.024)], CREAM, (x, 0.10 * s, z), scale=s)


@piece
def books(p):
    y = 0.0
    for k, (c, w) in enumerate(((RED, 0.26), (BLUE, 0.23), (GREEN_D, 0.25), (VIOLET, 0.19))):
        p.box(c, (w, 0.055, 0.18), (0, y, 0), (0, (k * 37) % 50 - 20, 0))
        p.box(CREAM, (w - 0.02, 0.037, 0.176), (0.013, y + 0.009, 0.006), (0, (k * 37) % 50 - 20, 0))
        y += 0.056


@piece
def cactus(p):
    p.lathe([(0.0, 0), (0.07, 0), (0.08, 0.10), (0.08, 0.36), (0.055, 0.43), (0, 0.46)], GREEN)
    for s, y in ((1, 0.16), (-1, 0.24)):
        p.rod(GREEN, 0.032, 0.032, 0.12, (s * 0.06, y, 0), (0, 0, -s * 90))
        p.lathe([(0, 0), (0.034, 0.01), (0.034, 0.11), (0, 0.15)], GREEN, (s * 0.165, y - 0.015, 0))
    p.ball(PINK, (0, 0.47, 0), (0.05, 0.028, 0.05), sides=8, rings=4)


@piece
def lily(p):
    for x, z, r in ((0, 0, 0.13), (0.18, 0.10, 0.09)):
        p.lathe([(0, 0), (r, 0.004), (r * 1.04, 0.012), (0, 0.010)], GREEN, (x, 0, z))
    for ring, r, c in ((6, 0.045, PINK), (4, 0.022, WHITE)):
        for k in range(ring):
            a = k * 2 * math.pi / ring
            p.ball(c, (r * math.sin(a), 0.035, r * math.cos(a)), (0.022, 0.036, 0.022), sides=6, rings=4)


# ---- the funny ones: they stand in a nook of the wall and answer when bumped ------------------------------------------------
@piece
def duck(p):
    p.ball(YELLOW, (0, 0.24, -0.03), (0.27, 0.22, 0.32), sides=16, rings=9)
    p.ball(YELLOW, (0, 0.33, -0.31), (0.10, 0.10, 0.12), (-35, 0, 0))
    for s in (-1, 1):
        p.ball((255, 190, 20), (s * 0.25, 0.27, -0.04), (0.07, 0.12, 0.18), (12, 0, 0))
    p.ball(YELLOW, (0, 0.56, 0.12), 0.19, sides=16, rings=9)
    p.ball(ORANGE, (0, 0.52, 0.31), (0.11, 0.035, 0.10))
    p.eyes(0.085, 0.61, 0.25, 0.05, (0.0, 0.1))


@piece
def frog_king(p):
    p.rod(STONE, 0.30, 0.27, 0.16, sides=8)
    p.ball(GREEN, (0, 0.34, 0), (0.24, 0.20, 0.22), sides=14, rings=8)
    p.ball(LEAF, (0, 0.31, 0.09), (0.18, 0.14, 0.15), sides=12)
    p.ball(GREEN, (0, 0.54, 0.05), (0.22, 0.14, 0.18), sides=14, rings=8)
    p.ball(RED, (0, 0.50, 0.195), (0.13, 0.018, 0.04))
    p.eyes(0.12, 0.66, 0.08, 0.065, (0.35, 0.0))
    for s in (-1, 1):
        p.ball(GREEN_D, (s * 0.21, 0.21, 0.12), (0.08, 0.05, 0.13))
    p.lathe([(0.085, 0), (0.095, 0.05)], GOLD, (0, 0.665, 0.0))
    for k in range(6):
        a = k * math.pi / 3
        p.lathe([(0.026, 0), (0.0, 0.07)], GOLD, (0.088 * math.sin(a), 0.71, 0.088 * math.cos(a)), sides=5)


@piece
def chicken(p):
    p.ball(WHITE, (0, 0.30, -0.02), (0.19, 0.18, 0.23), sides=14, rings=8)
    p.ball(WHITE, (0, 0.44, -0.23), (0.07, 0.15, 0.06), (-25, 0, 0))
    p.ball(WHITE, (0, 0.54, 0.12), (0.11, 0.14, 0.11), sides=12, rings=8)
    for z, r in ((0.05, 0.035), (0.11, 0.045), (0.17, 0.032)):
        p.ball(RED, (0, 0.69, z), (0.02, r, r), sides=8, rings=5)
    p.lathe([(0.04, 0), (0, 0.11)], ORANGE, (0, 0.54, 0.21), (90, 0, 0), sides=6)
    p.ball(RED, (0, 0.46, 0.235), (0.025, 0.045, 0.02), sides=8, rings=5)
    p.eyes(0.062, 0.60, 0.19, 0.037, (0.5, 0.35))
    for s in (-1, 1):
        p.ball(CREAM, (s * 0.17, 0.31, -0.03), (0.05, 0.10, 0.14))
        p.rod(ORANGE, 0.014, 0.014, 0.15, (s * 0.07, 0, 0), sides=6)
        p.box(ORANGE, (0.08, 0.015, 0.11), (s * 0.07, 0, 0.03))


@piece
def snowman(p):
    p.ball(WHITE, (0, 0.20, 0), (0.25, 0.22, 0.25), sides=14, rings=8)
    p.ball(WHITE, (0, 0.50, 0), 0.17, sides=14, rings=8)
    p.lathe([(0.03, 0), (0, 0.16)], ORANGE, (0, 0.50, 0.15), (96, 0, 12), sides=6)
    p.eyes(0.065, 0.56, 0.14, 0.032, (-0.4, 0.3))
    for y, z in ((0.18, 0.245), (0.28, 0.23)):
        p.ball(BLACK, (0, y, z), 0.022, sides=6, rings=4)
    p.rod(BLACK, 0.19, 0.19, 0.02, (0.02, 0.63, 0), (0, 0, -8), sides=12)
    p.rod(BLACK, 0.12, 0.13, 0.17, (0.02, 0.64, 0), (0, 0, -8), sides=12)
    p.lathe([(0.126, 0), (0.13, 0.035)], RED, (0.024, 0.665, 0), (0, 0, -8), sides=12)
    for s in (-1, 1):
        p.rod(WOOD_D, 0.012, 0.008, 0.28, (s * 0.2, 0.30, 0), (0, 0, -s * 55), sides=5)


@piece
def gnome(p):
    p.lathe([(0, 0), (0.20, 0), (0.18, 0.22), (0.10, 0.34), (0, 0.36)], BLUE)
    for s in (-1, 1):
        p.ball(WOOD_D, (s * 0.09, 0.03, 0.13), (0.07, 0.045, 0.11))
    p.ball((240, 190, 150), (0, 0.42, 0.02), 0.13)
    p.lathe([(0, -0.24), (0.07, -0.13), (0.135, 0.0), (0.10, 0.03), (0, 0.04)], WHITE, (0, 0.40, 0.055), sides=10)
    p.ball((240, 140, 120), (0, 0.43, 0.16), 0.045, sides=8, rings=5)
    p.eyes(0.055, 0.49, 0.125, 0.03, (0.0, -0.3))
    p.lathe([(0.17, 0), (0.15, 0.04), (0.09, 0.22), (0.04, 0.36), (0, 0.42)], RED, (0, 0.50, 0), (-8, 0, 6))


@piece
def pudding(p):
    p.rod(WHITE, 0.24, 0.31, 0.04, sides=16)
    p.lathe([(0, 0), (0.25, 0), (0.245, 0.05), (0.19, 0.33), (0.17, 0.36), (0, 0.36)], (255, 214, 110), (0, 0.04, 0), sides=16)
    p.lathe([(0.205, 0.26), (0.195, 0.335), (0.17, 0.372), (0, 0.378)], (120, 56, 20), (0, 0.04, 0), sides=16)
    p.ball(RED, (0, 0.47, 0), 0.055, sides=10, rings=6)
    p.eyes(0.08, 0.24, 0.205, 0.04, (0.0, 0.3))
    p.ball((190, 60, 50), (0, 0.145, 0.232), (0.045, 0.022, 0.02), sides=8, rings=5)
    for s in (-1, 1):
        p.ball(PINK, (s * 0.14, 0.17, 0.195), (0.03, 0.018, 0.02), sides=8, rings=4)


@piece
def shy_skeleton(p):
    p.lathe([(0, 0), (0.17, 0), (0.215, 0.13), (0.22, 0.22), (0.215, 0.31), (0.18, 0.42), (0.16, 0.42), (0.15, 0.38), (0, 0.36)], WOOD)
    for y in (0.08, 0.33):
        p.lathe([(0.205, 0), (0.217, 0.005), (0.217, 0.035), (0.205, 0.04)], IRON, (0, y, 0))
    p.ball(BONE, (0, 0.55, 0.01), (0.13, 0.13, 0.135), sides=12, rings=8)
    p.box(BONE, (0.13, 0.06, 0.10), (0, 0.41, 0.07))
    p.eyes(0.055, 0.56, 0.11, 0.038, (0.0, 0.5))
    p.ball(BLACK, (0, 0.505, 0.135), (0.014, 0.02, 0.012), sides=5, rings=4)
    for s in (-1, 1):
        for k in range(3):
            p.ball(BONE, (s * (0.10 + 0.035 * k), 0.425, 0.15 - 0.025 * k), (0.016, 0.03, 0.022), sides=6, rings=4)
    p.lathe([(0.10, 0), (0.05, 0.03), (0, 0.035)], PINK, (0.05, 0.665, 0.0), (0, 0, -20), sides=8)


# ---- on the water round the floor -----------------------------------------------------------------------------------------
@piece
def boat(p):
    p.lathe([(0, 0), (0.30, 0.02), (0.48, 0.20), (0.50, 0.26), (0.45, 0.26), (0.40, 0.16), (0, 0.10)], WOOD, (0, -0.06, 0), scale=(0.62, 1.0, 1.5), sides=14)
    p.rod(WOOD_D, 0.025, 0.018, 1.0, (0, 0.05, 0.05))
    for side in (0, 180):
        pos = [(0, 0.28, 0.02), (0, 0.98, 0.02), (0.0, 0.30, 0.62)]
        n = (1, 0, 0) if side == 0 else (-1, 0, 0)
        p.add(pos, [n] * 3, [0, 1, 2] if side == 0 else [0, 2, 1], CREAM)
        pos = [(0, 0.28, -0.02), (0, 0.86, -0.02), (0.0, 0.30, -0.45)]
        p.add(pos, [n] * 3, [0, 2, 1] if side == 0 else [0, 1, 2], RED)


@piece
def whale(p):
    body = (58, 92, 150)
    p.ball(body, (0, 0.05, 0), (0.55, 0.42, 0.95), sides=16, rings=9)
    p.ball(CREAM, (0, -0.02, 0.2), (0.48, 0.36, 0.76), sides=14, rings=8)
    p.lathe([(0.17, 0), (0.08, 0.35), (0.05, 0.5)], body, (0, 0.10, -0.72), (-50, 0, 0), sides=8)
    for s in (-1, 1):
        p.ball(body, (s * 0.20, 0.46, -1.10), (0.22, 0.045, 0.11), (0, s * 25, s * 18))
        p.ball(WHITE, (s * 0.40, 0.18, 0.58), 0.06, sides=8, rings=5)
        p.ball(BLACK, (s * 0.44, 0.19, 0.61), 0.035, sides=8, rings=5)
    for a in (-0.35, 0.0, 0.35):
        p.lathe([(0.02, 0), (0.035, 0.2), (0.02, 0.34)], SKY, (0, 0.44, 0.25), (0, 0, math.degrees(a)), sides=6)


@piece
def ice_floe(p):
    p.lathe([(0.55, -0.1), (0.7, 0.0), (0.66, 0.10), (0, 0.12)], ICE, sides=7)
    p.lathe([(0.30, 0), (0.18, 0.18), (0, 0.42)], WHITE, (-0.15, 0.10, -0.1), sides=6)


@piece
def sea_rock(p):
    for x, z, s, c in ((0, 0, (0.5, 0.42, 0.42), STONE_D), (0.45, 0.25, (0.24, 0.2, 0.26), STONE), (-0.42, 0.15, (0.2, 0.14, 0.2), STONE)):
        p.ball(c, (x, 0.02, z), s, (0, x * 90, 6), sides=7, rings=5)
    p.ball(GREEN_D, (0, 0.36, 0), (0.26, 0.09, 0.22), sides=7, rings=4)


# ---- the treasure box: 0.6 m wide, 0.4 deep, 0.44 high; the lid's node stands at its hinge (the back's top edge) ----------------
BOX_W, BOX_D, BOX_H = 0.60, 0.40, 0.24
HINGE = (0.0, BOX_H, -BOX_D / 2)


def lid_shell(p, colour, w, r, x=0.0):
    """Half a cylinder lying along x, from the hinge to the front."""
    pos, nor, idx = [], [], []
    n = 8
    for k in range(n + 1):
        a = math.pi * k / n
        y, z = r * math.sin(a), BOX_D / 2 - r * math.cos(a)
        for s in (-1, 1):
            pos.append((x + s * w / 2, y, z))
            nor.append((0, math.sin(a), -math.cos(a)))
    for k in range(n):
        a = k * 2
        idx += [a, a + 2, a + 3, a, a + 3, a + 1]
    p.add(pos, nor, [idx[i + j] for i in range(0, len(idx), 3) for j in (0, 1, 2)], colour)
    for s in (-1, 1):   # its ends
        end = [(x + s * w / 2, 0, BOX_D / 2)] + [(x + s * w / 2, r * math.sin(math.pi * k / n), BOX_D / 2 - r * math.cos(math.pi * k / n)) for k in range(n + 1)]
        tri = [i for k in range(1, n + 1) for i in ((0, k, k + 1) if s < 0 else (0, k + 1, k))]
        p.add(end, [(s, 0, 0)] * len(end), tri, colour)


@piece
def box_base(p):
    t = 0.035
    p.box(WOOD, (BOX_W, t, BOX_D))
    for s in (-1, 1):
        p.box(WOOD, (BOX_W, BOX_H, t), (0, 0, s * (BOX_D - t) / 2))
        p.box(WOOD, (t, BOX_H, BOX_D), (s * (BOX_W - t) / 2, 0, 0))
    p.box(GOLD, (BOX_W - 0.09, 0.09, BOX_D - 0.09), (0, 0.05, 0), glow='warm')   # what shines out of it when it opens
    p.box(WOOD_D, (BOX_W + 0.004, 0.012, BOX_D + 0.004), (0, BOX_H * 0.5, 0))


@piece
def box_lid(p):
    lid_shell(p, WOOD, BOX_W, BOX_D / 2)
    p.box(WOOD_D, (BOX_W - 0.04, 0.01, BOX_D - 0.04), (0, 0.0, BOX_D / 2))


@piece
def band_base(p):   # white: the game gives it the colour of what is inside
    for s in (-1, 1):   # straps and an edge round the top, all outside the wood: an open box shows its inside
        z = s * (BOX_D / 2 + 0.004)
        for x in (-0.2, 0.2):
            p.box(WHITE, (0.065, BOX_H, 0.012), (x, 0, z))
        p.box(WHITE, (BOX_W + 0.02, 0.035, 0.012), (0, BOX_H - 0.035, z))
        p.box(WHITE, (0.012, 0.035, BOX_D), (s * (BOX_W / 2 + 0.004), BOX_H - 0.035, 0))


@piece
def band_lid(p):
    for x in (-0.2, 0.2):
        lid_shell(p, WHITE, 0.065, BOX_D / 2 + 0.011, x)
    p.box(WHITE, (0.12, 0.13, 0.03), (0, -0.075, BOX_D + 0.012))


LIDS = {'box_lid', 'band_lid'}


def check_facing():
    """Every triangle's front (counter-clockwise) looks the way its normals do; one that does not is turned round."""
    for p in PIECES.values():
        for pos, nor, _, idx in p.parts.values():
            for i in range(0, len(idx), 3):
                a, b, c = (np.array(pos[j]) for j in idx[i:i + 3])
                n = np.array(nor[idx[i]]) + nor[idx[i + 1]] + nor[idx[i + 2]]
                if np.dot(np.cross(b - a, c - a), n) < 0:
                    idx[i + 1], idx[i + 2] = idx[i + 2], idx[i + 1]


def write_glb(path):
    blob = bytearray()
    g = {'asset': {'version': '2.0', 'generator': 'TOMS make_scenery.py'}, 'scene': 0, 'scenes': [{'nodes': []}], 'nodes': [], 'meshes': [],
         'accessors': [], 'bufferViews': [], 'materials': []}
    slots = {}
    for name, e in GLOWS.items():
        slots[name] = len(g['materials'])
        m = {'name': name or 'plain', 'pbrMetallicRoughness': {'metallicFactor': 0.0, 'roughnessFactor': 0.7}}
        if name:
            top = max(e)
            m['emissiveFactor'] = [v / top for v in e]
            m['extensions'] = {'KHR_materials_emissive_strength': {'emissiveStrength': top}}
        g['materials'].append(m)
    g['extensionsUsed'] = ['KHR_materials_emissive_strength']

    def accessor(data, kind, comp, target):
        while len(blob) % 4:
            blob.append(0)
        g['bufferViews'].append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': data.nbytes, 'target': target})
        blob.extend(data.tobytes())
        a = {'bufferView': len(g['bufferViews']) - 1, 'componentType': comp, 'count': len(data), 'type': kind}
        if kind == 'VEC3' and target == 34962:
            a['min'], a['max'] = data.min(0).tolist(), data.max(0).tolist()
        g['accessors'].append(a)
        return len(g['accessors']) - 1

    for name, p in PIECES.items():
        prims = []
        for glow, (pos, nor, col, idx) in p.parts.items():
            f = lambda v: np.array(v, dtype='<f4')
            prims.append({'attributes': {'POSITION': accessor(f(pos), 'VEC3', 5126, 34962), 'NORMAL': accessor(f(nor), 'VEC3', 5126, 34962),
                                         'COLOR_0': accessor(f(col), 'VEC3', 5126, 34962)},
                          'indices': accessor(np.array(idx, dtype='<u2'), 'SCALAR', 5123, 34963), 'material': slots[glow]})
        g['meshes'].append({'name': name, 'primitives': prims})
        node = {'name': name, 'mesh': len(g['meshes']) - 1}
        if name in LIDS:
            node['translation'] = list(HINGE)
        g['nodes'].append(node)
        g['scenes'][0]['nodes'].append(len(g['nodes']) - 1)
    while len(blob) % 4:
        blob.append(0)
    g['buffers'] = [{'byteLength': len(blob)}]
    js = json.dumps(g, separators=(',', ':')).encode()
    js += b' ' * (-len(js) % 4)
    path.write_bytes(struct.pack('<III', 0x46546C67, 2, 28 + len(js) + len(blob)) + struct.pack('<II', len(js), 0x4E4F534A) + js +
                     struct.pack('<II', len(blob), 0x004E4942) + bytes(blob))


def write_liquid():
    """A height made of waves that fit the picture a whole number of times, so it repeats; its slope is the normal map, its
    bright lines (where waves meet) the colour."""
    n = 256
    rng = np.random.default_rng(7)
    y, x = np.mgrid[0:n, 0:n] / n
    h = np.zeros((n, n))
    lines = np.ones((n, n))
    for _ in range(26):
        kx, ky = rng.integers(-7, 8, 2)
        if kx == 0 and ky == 0:
            continue
        h += np.sin(2 * math.pi * (kx * x + ky * y) + rng.uniform(0, 6.28)) / math.hypot(kx, ky) ** 1.1
    h /= np.abs(h).max()
    for scale, seed in ((5, 1), (7, 2)):   # the net of light on a pool's floor: the distance to the nearest two of some points
        r = np.random.default_rng(seed)
        pts = r.uniform(0, 1, (scale * scale, 2))
        d = np.stack([np.hypot((x - px + 0.03 * h + 0.5) % 1 - 0.5, (y - py + 0.5) % 1 - 0.5) for px, py in pts])
        d.sort(axis=0)
        lines *= 1 - np.exp(-((d[1] - d[0]) * scale / 0.16) ** 2) * 0.75
    net = 1 - lines
    c = np.clip(0.60 + 0.16 * h + 0.42 * net, 0, 1)
    Image.fromarray((np.stack([c * 0.96, c, c], -1) * 255).astype(np.uint8)).save(OUT / 'liquid_c.jpg', quality=88)
    gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 9, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 9
    v = np.stack([-gx, gy, np.ones_like(h)], -1)
    v /= np.linalg.norm(v, axis=-1, keepdims=True)
    Image.fromarray(((v * 0.5 + 0.5) * 255).astype(np.uint8)).save(OUT / 'liquid_n.jpg', quality=92)


def main():
    check_facing()
    for name, p in PIECES.items():
        print('%-16s %5d triangles' % (name, p.triangles()))
    if '--list' in sys.argv:
        return
    OUT.mkdir(parents=True, exist_ok=True)
    write_glb(OUT / 'things.glb')
    write_liquid()
    print('[scenery] %d pieces -> %s' % (len(PIECES), OUT.relative_to(ROOT)))


if __name__ == '__main__':
    main()
