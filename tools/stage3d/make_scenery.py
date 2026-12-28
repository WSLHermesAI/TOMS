#!/usr/bin/env python3
"""make_scenery.py -- the small 3D things of the walking floors (docs/gameplay/44_FLOOR_SCENERY.md), made by code: no art tool needed.

  python tools/stage3d/make_scenery.py            write assets/media/stage3d/scenery/ (things.glb, liquid_*, cloud_*, dune_*, star_*.jpg)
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


# ---- the dungeon tower's five themes (docs/gameplay/38_DUNGEON_TOWER.md §8d): volcano, ocean, river, cavern, sky ------------------
BASALT, BASALT_D, TRUNK, PALM = (62, 54, 58), (40, 34, 38), (150, 108, 66), (70, 160, 60)
CORAL, SHELL, MARBLE, TEAL = (255, 108, 96), (255, 206, 180), (238, 234, 226), (70, 220, 200)


@piece
def basalt_columns(p):
    for k, (x, z, h) in enumerate(((0, 0, 0.62), (0.15, 0.05, 0.42), (-0.13, 0.08, 0.50), (0.05, -0.15, 0.34), (-0.08, -0.13, 0.26), (0.11, 0.18, 0.22))):
        p.rod((BASALT, BASALT_D)[k % 2], 0.085, 0.08, h, (x, 0, z), (0, k * 17, 0), sides=6)
        p.rod(ORANGE, 0.05, 0.05, 0.012, (x, h - 0.004, z), sides=6, glow='red')


@piece
def volcano_cone(p):
    p.lathe([(0.95, -0.1), (0.70, 0.18), (0.42, 0.55), (0.26, 0.86), (0.20, 0.88), (0.15, 0.78), (0, 0.76)], BASALT, sides=14)
    p.lathe([(0.0, 0.80), (0.165, 0.80)], ORANGE, turn=(0, 0, 0), sides=12, glow='red')
    p.ball(ORANGE, (0, 0.79, 0), (0.17, 0.05, 0.17), sides=10, rings=5, glow='red')
    for a, w in ((20, 0.05), (140, 0.065), (255, 0.045)):   # lava running down
        t = math.radians(a)
        for r, y in ((0.24, 0.84), (0.34, 0.68), (0.45, 0.50), (0.58, 0.34), (0.72, 0.16), (0.85, 0.02)):
            p.ball(ORANGE, (r * math.sin(t), y, r * math.cos(t)), (w, 0.10, w), (-52 if r < 0.5 else -38, a, 0), sides=6, rings=4, glow='red')
    for k, (y, s) in enumerate(((1.02, 0.11), (1.20, 0.15), (1.42, 0.19))):
        p.ball((92, 84, 88), (0.05 * k, y, 0.03 * k), s, sides=9, rings=6)


@piece
def coral(p):
    for c, x, z, s in ((CORAL, 0, 0, 1.0), (VIOLET, 0.15, 0.07, 0.65), (YELLOW, -0.13, 0.09, 0.55)):
        p.rod(c, 0.03 * s, 0.022 * s, 0.16 * s, (x, 0, z))
        for a, lean, h in ((0, 28, 0.20), (75, 38, 0.17), (150, 24, 0.24), (215, 40, 0.16), (290, 30, 0.20)):
            p.rod(c, 0.02 * s, 0.012 * s, h * s, (x, 0.12 * s, z), (lean, a, 0), sides=6)
            t, r = math.radians(a), math.radians(lean)
            p.ball(c, (x + h * s * math.sin(r) * math.sin(t), (0.12 + h * math.cos(r)) * s, z + h * s * math.sin(r) * math.cos(t)), 0.022 * s, sides=6, rings=4)


@piece
def shells(p):
    for x, z, a, s in ((0, 0, 20, 1.0), (0.13, 0.05, 150, 0.7)):
        for k in range(5):
            p.ball(SHELL if k % 2 else WHITE, (x + 0.03 * (k - 2) * s, 0.018 * s, z), (0.02 * s, 0.022 * s, 0.065 * s), (-14, a + (k - 2) * 17, 0), sides=6, rings=4)
    for k in range(5):   # a starfish
        t = k * 72
        p.lathe([(0.026, 0), (0.0, 0.085)], ORANGE, (-0.12, 0.014, 0.08), (90, t, 0), sides=5)
    p.ball(ORANGE, (-0.12, 0.014, 0.08), (0.032, 0.016, 0.032), sides=6, rings=4)


def palm_tree(p, x, z, y, h, turn):
    bend = 0.0
    for k in range(6):
        p.rod(TRUNK if k % 2 else (128, 90, 54), 0.05 - 0.004 * k, 0.044 - 0.004 * k, h / 6 + 0.02, (x + bend, y + h * k / 6, z), (0, 0, -3 * k), sides=7)
        bend += 0.012 * k
    top = (x + bend, y + h, z)
    for k in range(8):
        a = turn + k * 45
        t = math.radians(a)
        for r, drop, w, l in ((0.14, 0.02, 0.055, 0.15), (0.32, -0.05, 0.05, 0.13), (0.46, -0.16, 0.034, 0.11)):
            p.ball(PALM if k % 2 else GREEN_D, (top[0] + r * math.sin(t), top[1] + drop, top[2] + r * math.cos(t)), (w, 0.012, l), (8 + 60 * r, a, 0), sides=6, rings=4)
    for a in (0.3, 2.4, 4.5):
        p.ball((110, 70, 40), (top[0] + 0.05 * math.sin(a), top[1] - 0.04, top[2] + 0.05 * math.cos(a)), 0.035, sides=7, rings=5)


@piece
def palm_isle(p):
    p.ball(SAND, (0, -0.06, 0), (0.85, 0.24, 0.70), sides=16, rings=7)
    palm_tree(p, -0.12, 0.0, 0.14, 0.95, 10)
    palm_tree(p, 0.24, 0.12, 0.12, 0.62, 40)
    p.ball(STONE, (0.42, 0.10, -0.2), (0.12, 0.09, 0.10), sides=6, rings=4)
    p.ball(CORAL, (-0.48, 0.09, 0.22), (0.06, 0.04, 0.05), sides=6, rings=4)


@piece
def buoy(p):
    p.lathe([(0, -0.08), (0.12, -0.06), (0.15, 0.03), (0.12, 0.08), (0.05, 0.26), (0, 0.26)], RED, sides=10)
    p.lathe([(0.112, 0.10), (0.10, 0.10), (0.082, 0.17), (0.09, 0.17)], WHITE, sides=10)
    p.ball(YELLOW, (0, 0.30, 0), 0.04, sides=8, rings=5, glow='warm')


@piece
def reeds(p):
    for k in range(10):
        a = k * 2.4
        r = 0.05 + 0.012 * k
        x, z, h = r * math.sin(a), r * math.cos(a), 0.34 + 0.05 * (k % 4)
        p.blade((GREEN, LEAF, GREEN_D)[k % 3], 0.018, h, (x, 0, z), (0, math.degrees(a), 0), 0.10)
        if k % 3 == 0:
            p.rod(GREEN_D, 0.007, 0.007, h + 0.06, (x, 0, z), sides=5)
            p.ball((112, 66, 34), (x, h + 0.08, z), (0.02, 0.06, 0.02), sides=6, rings=5)


@piece
def river_stones(p):
    for x, z, s, c in ((0, 0, (0.17, 0.09, 0.14), STONE), (0.19, 0.08, (0.09, 0.06, 0.10), (120, 128, 132)), (-0.16, 0.09, (0.08, 0.05, 0.07), STONE_D)):
        p.ball(c, (x, s[1] * 0.4, z), s, (0, x * 300, 0), sides=9, rings=6)
    p.ball(GREEN, (-0.02, 0.09, 0), (0.10, 0.04, 0.08), sides=8, rings=5)


@piece
def tree_isle(p):
    p.ball((112, 82, 50), (0, -0.10, 0), (0.80, 0.24, 0.72), sides=14, rings=7)
    p.ball(GREEN, (0, 0.03, 0), (0.76, 0.14, 0.68), sides=14, rings=7)
    for x, z, h, s in ((-0.16, 0.0, 0.42, 1.0), (0.32, 0.14, 0.26, 0.66)):
        p.rod(TRUNK, 0.07 * s, 0.045 * s, h + 0.1, (x, 0.10, z))
        for dx, dy, dz, r, c in ((0, 0.12, 0, 0.30, GREEN_D), (0.17, 0.02, 0.10, 0.20, GREEN), (-0.17, 0.05, 0.07, 0.21, GREEN), (0.02, 0.28, 0.02, 0.21, LEAF), (0.0, 0.03, -0.17, 0.19, GREEN_D)):
            p.ball(c, (x + dx * s, 0.10 + h + dy * s, z + dz * s), (r * s, r * s * 0.86, r * s), sides=9, rings=6)
    p.ball(PINK, (0.05, 0.17, 0.38), (0.05, 0.03, 0.05), sides=6, rings=4)


@piece
def driftwood(p):
    p.rod(TRUNK, 0.06, 0.05, 0.62, (-0.30, 0.02, 0), (0, 0, -90), sides=8)
    p.rod((128, 90, 54), 0.025, 0.012, 0.20, (0.05, 0.05, 0), (30, 40, 0), sides=6)
    p.ball(LEAF, (0.17, 0.15, 0.09), (0.05, 0.014, 0.03), sides=6, rings=4)


@piece
def mushroom_tree(p):
    for x, z, s in ((0, 0, 1.0), (0.22, 0.12, 0.55), (-0.18, 0.15, 0.42)):
        p.lathe([(0.07, 0), (0.045, 0.2), (0.04, 0.42), (0.055, 0.5)], CREAM, (x, 0, z), scale=s, sides=9)
        p.lathe([(0.04, 0.47), (0.26, 0.44), (0.27, 0.48), (0.20, 0.58), (0.09, 0.65), (0, 0.67)], TEAL, (x, 0, z), scale=s, sides=14, glow='cool')
        for a in (0.2, 1.5, 2.8, 4.0, 5.2):
            p.ball(WHITE, (x + 0.17 * s * math.sin(a), 0.595 * s, z + 0.17 * s * math.cos(a)), (0.03 * s, 0.018 * s, 0.03 * s), sides=6, rings=4, glow='cool')


@piece
def crystal_big(p):
    for c, x, z, r, h, tx, tz in ((SKY, 0, 0, 0.13, 0.80, 0, 5), (TEAL, 0.17, 0.05, 0.09, 0.52, 8, -22), (SKY, -0.15, 0.08, 0.085, 0.46, 14, 20), (TEAL, 0.02, -0.15, 0.07, 0.38, -20, 2), (SKY, 0.07, 0.18, 0.06, 0.30, 24, -8)):
        p.gem(c, r, h, (x, 0, z), (tx, 0, tz), glow='cool')
    p.ball(STONE_D, (0, 0.02, 0), (0.26, 0.08, 0.24), sides=8, rings=4)


@piece
def stalagmite_big(p):
    for x, z, r, h in ((0, 0, 0.20, 0.95), (0.23, 0.08, 0.12, 0.52), (-0.18, 0.14, 0.11, 0.38), (0.04, -0.2, 0.09, 0.28)):
        p.lathe([(r, 0), (r * 0.74, h * 0.18), (r * 0.62, h * 0.34), (r * 0.40, h * 0.6), (r * 0.2, h * 0.84), (0.0, h)], (88, 98, 112), (x, 0, z), sides=9)


@piece
def cloud_puff(p):
    for x, y, z, r in ((0, 0.10, 0, 0.34), (0.32, 0.06, 0.05, 0.24), (-0.31, 0.05, 0.03, 0.26), (0.10, 0.09, 0.24, 0.24), (-0.12, 0.08, -0.22, 0.25), (0.02, 0.26, 0.0, 0.22)):
        p.ball(WHITE, (x, y, z), (r, r * 0.72, r), sides=12, rings=7)


@piece
def marble_pillar(p):
    p.box(MARBLE, (0.30, 0.08, 0.30))
    p.lathe([(0.12, 0.08), (0.10, 0.14), (0.09, 0.62), (0.11, 0.70), (0.13, 0.74), (0, 0.74)], MARBLE, sides=12)
    p.box(MARBLE, (0.27, 0.06, 0.27), (0, 0.74, 0))
    p.lathe([(0.104, 0.60), (0.112, 0.62), (0.112, 0.65), (0.104, 0.67)], GOLD, sides=12)
    p.ball(GOLD, (0, 0.88, 0), 0.08, sides=10, rings=7, glow='warm')


@piece
def star_lamp(p):
    p.rod(GOLD, 0.07, 0.05, 0.03, sides=8)
    p.rod(GOLD, 0.014, 0.012, 0.30, (0, 0.02, 0), sides=6)
    for k in range(5):
        p.lathe([(0.03, 0), (0, 0.10)], YELLOW, (0, 0.40, 0), (0, 0, k * 72), sides=5, glow='warm')
    p.ball(YELLOW, (0, 0.40, 0), 0.04, sides=8, rings=5, glow='warm')


@piece
def sky_isle(p):
    p.lathe([(0, -0.55), (0.12, -0.42), (0.30, -0.22), (0.52, -0.06), (0.62, 0.10), (0.60, 0.20), (0, 0.22)], (150, 120, 96), (0, 0.55, 0), sides=11)
    p.ball(GREEN, (0, 0.75, 0), (0.63, 0.09, 0.63), sides=14, rings=6)
    p.rod(TRUNK, 0.055, 0.04, 0.34, (-0.14, 0.78, 0.0))
    for dx, dy, dz, r in ((0, 0.10, 0, 0.22), (0.13, 0.02, 0.07, 0.15), (-0.13, 0.03, 0.05, 0.16), (0, 0.22, 0, 0.15)):
        p.ball(PINK if dy > 0.05 else (255, 176, 208), (-0.14 + dx, 1.10 + dy, dz), (r, r * 0.85, r), sides=9, rings=6)
    for x, z in ((0.25, 0.2), (0.34, -0.12)):
        p.ball(YELLOW, (x, 0.85, z), (0.035, 0.025, 0.035), sides=6, rings=4)


@piece
def balloon(p):
    for k in range(8):
        a = k * 45
        t = math.radians(a)
        p.ball((RED, CREAM)[k % 2], (0.10 * math.sin(t), 1.30, 0.10 * math.cos(t)), (0.26, 0.40, 0.26), (0, a, 0), sides=10, rings=8)
    p.lathe([(0.10, 0.86), (0.13, 0.95)], GOLD, sides=10)
    p.box(WOOD, (0.17, 0.13, 0.17), (0, 0.52, 0))
    for x in (-0.075, 0.075):
        for z in (-0.075, 0.075):
            p.rod(WOOD_D, 0.006, 0.006, 0.30, (x, 0.62, z), sides=4)
    p.ball(YELLOW, (0, 0.80, 0), (0.03, 0.05, 0.03), sides=6, rings=4, glow='warm')


# ---- floors 6 to 10 (docs/gameplay/38_DUNGEON_TOWER.md §8e): snowfield, desert, maple, grave, starsea ------------------
SNOW, FIR, MAPLE, MAPLE_D, MOON = (244, 249, 255), (46, 104, 84), (226, 84, 30), (178, 44, 30), (168, 178, 206)


@piece
def snow_pine(p):
    p.rod(TRUNK, 0.05, 0.045, 0.2, sides=7)
    for r, y, h in ((0.34, 0.14, 0.34), (0.27, 0.36, 0.30), (0.19, 0.56, 0.28), (0.11, 0.75, 0.24)):
        p.lathe([(0.02, y), (r, y), (0, y + h)], FIR, sides=10)
        p.lathe([(r * 0.70, y + h * 0.33), (0, y + h + 0.012)], SNOW, sides=10)


@piece
def snow_heap(p):
    for x, z, s in ((0, 0, (0.22, 0.12, 0.18)), (0.19, 0.07, (0.13, 0.08, 0.12)), (-0.16, 0.08, (0.12, 0.07, 0.10))):
        p.ball(SNOW, (x, 0.01, z), s, sides=10, rings=6)
    p.ball(STONE, (0.05, 0.05, 0.17), (0.06, 0.05, 0.05), sides=6, rings=4)


@piece
def igloo(p):
    p.ball(ICE, (0, -0.08, 0), (1.05, 0.22, 0.95), sides=14, rings=6)
    p.ball(SNOW, (0, 0.08, 0), (0.55, 0.52, 0.55), sides=14, rings=8)
    p.ball(SNOW, (0, 0.10, 0.52), (0.24, 0.27, 0.22), sides=10, rings=6)
    p.ball((40, 58, 92), (0, 0.13, 0.67), (0.15, 0.18, 0.10), sides=10, rings=6)
    p.ball(ORANGE, (0, 0.16, 0.72), (0.06, 0.08, 0.06), sides=8, rings=5, glow='warm')


@piece
def ice_berg(p):
    for x, z, r, h, tx, tz in ((0, 0, 0.42, 1.05, 4, 6), (0.40, 0.12, 0.28, 0.62, 10, -16), (-0.36, 0.16, 0.26, 0.55, 8, 18)):
        p.gem(ICE, r, h, (x, -0.12, z), (tx, 0, tz))
    p.ball(SNOW, (0, -0.05, 0), (0.80, 0.16, 0.62), sides=12, rings=5)


@piece
def saguaro(p):
    p.rod(GREEN_D, 0.10, 0.085, 0.72, sides=9)
    p.ball(GREEN_D, (0, 0.72, 0), 0.086, sides=9, rings=6)
    for s, y, h in ((1, 0.30, 0.30), (-1, 0.42, 0.20)):
        p.rod(GREEN_D, 0.05, 0.05, 0.19, (0, y, 0), (0, 0, -90 * s), sides=7)
        p.ball(GREEN_D, (0.19 * s, y, 0), 0.055, sides=7, rings=5)
        p.rod(GREEN_D, 0.052, 0.045, h, (0.19 * s, y, 0), sides=7)
        p.ball(GREEN_D, (0.19 * s, y + h, 0), 0.046, sides=7, rings=5)
    p.ball(PINK, (0.02, 0.81, 0.02), (0.05, 0.035, 0.05), sides=7, rings=4)


@piece
def ox_skull(p):
    p.ball(BONE, (0, 0.10, 0), (0.10, 0.09, 0.13), sides=9, rings=6)
    p.ball(BONE, (0, 0.06, 0.13), (0.06, 0.055, 0.10), sides=8, rings=5)
    for s in (1, -1):
        p.ball(BLACK, (0.05 * s, 0.12, 0.09), 0.026, sides=6, rings=4)
        p.rod(CREAM, 0.03, 0.022, 0.15, (0.07 * s, 0.14, 0), (0, 0, -70 * s), sides=6)
        p.rod(CREAM, 0.022, 0.003, 0.14, (0.205 * s, 0.19, 0), (0, 0, -15 * s), sides=6)


@piece
def pyramid(p):
    for k in range(6):
        w = 1.5 - 0.24 * k
        p.box(SAND if k % 2 else (196, 152, 92), (w, 0.17, w), (0, -0.06 + 0.17 * k, 0))
    p.lathe([(0.17, 0.96), (0, 1.16)], GOLD, sides=4, glow='warm')
    p.box((70, 48, 34), (0.26, 0.30, 0.05), (0, 0.0, 0.74))


@piece
def broken_pillar(p):
    c = (222, 186, 126)
    p.box(c, (0.30, 0.07, 0.30))
    p.rod(c, 0.105, 0.10, 0.36, (0, 0.07, 0), sides=10)
    p.rod(c, 0.10, 0.095, 0.32, (0.16, 0.09, 0.16), (90, 35, 0), sides=10)


def maple_crown(p, x, y, z, s):
    for dx, dy, dz, r, c in ((0, 0.06, 0, 0.27, MAPLE_D), (0.18, 0.0, 0.08, 0.19, MAPLE), (-0.18, 0.02, 0.06, 0.20, ORANGE), (0.02, 0.22, 0.02, 0.20, MAPLE), (0.0, 0.0, -0.18, 0.19, MAPLE_D), (0.1, 0.12, 0.16, 0.13, YELLOW)):
        p.ball(c, (x + dx * s, y + dy * s, z + dz * s), (r * s, r * s * 0.82, r * s), sides=9, rings=6)


@piece
def maple_tree(p):
    p.rod(TRUNK, 0.06, 0.04, 0.46, sides=8)
    p.rod(TRUNK, 0.028, 0.018, 0.2, (0, 0.3, 0), (0, 0, -42), sides=6)
    maple_crown(p, 0, 0.55, 0, 0.92)


@piece
def leaf_pile(p):
    p.ball(MAPLE_D, (0, 0.0, 0), (0.20, 0.09, 0.17), sides=9, rings=5)
    for k in range(11):
        a, r = k * 2.4, 0.06 + 0.018 * k
        p.ball((MAPLE, ORANGE, YELLOW, MAPLE_D)[k % 4], (r * math.sin(a), max(0.012, 0.085 - r * 0.32), r * math.cos(a)), (0.045, 0.010, 0.032), (18, k * 50, 12), sides=5, rings=3)


@piece
def stone_lantern(p):
    p.rod(STONE, 0.13, 0.11, 0.06, sides=8)
    p.rod(STONE, 0.055, 0.05, 0.28, (0, 0.06, 0), sides=8)
    p.rod(STONE, 0.12, 0.12, 0.04, (0, 0.34, 0), sides=6)
    p.box(YELLOW, (0.12, 0.12, 0.12), (0, 0.38, 0), glow='warm')
    p.lathe([(0.20, 0.49), (0.19, 0.52), (0.05, 0.62), (0, 0.68)], STONE_D, sides=6)


@piece
def red_gate(p):
    for s in (1, -1):
        p.rod(RED, 0.055, 0.045, 1.02, (0.40 * s, -0.05, 0), (0, 0, 2 * s), sides=9)
        p.rod(BLACK, 0.066, 0.064, 0.10, (0.40 * s, -0.05, 0), sides=9)
    p.box(RED, (1.0, 0.07, 0.07), (0, 0.74, 0))
    p.box(BLACK, (1.26, 0.05, 0.13), (0, 1.02, 0))
    p.box(RED, (1.16, 0.07, 0.10), (0, 0.95, 0))


@piece
def maple_isle(p):
    p.ball((112, 82, 50), (0, -0.10, 0), (0.80, 0.24, 0.72), sides=14, rings=7)
    p.ball((190, 132, 52), (0, 0.03, 0), (0.76, 0.14, 0.68), sides=14, rings=7)
    for x, z, h, s in ((-0.18, 0.0, 0.42, 1.0), (0.32, 0.14, 0.26, 0.66)):
        p.rod(TRUNK, 0.07 * s, 0.045 * s, h + 0.1, (x, 0.10, z))
        maple_crown(p, x, 0.18 + h, z, s * 1.1)


@piece
def tombstone(p):
    p.ball((74, 82, 66), (0, 0.0, 0.10), (0.17, 0.05, 0.22), sides=9, rings=4)
    p.box(MOON, (0.26, 0.26, 0.08), (0, 0.0, -0.10), (0, 0, 3))
    p.rod(MOON, 0.13, 0.13, 0.08, (-0.012, 0.26, -0.14), (90, 0, 0), sides=14)
    p.box(STONE_D, (0.035, 0.17, 0.02), (0, 0.12, -0.055))
    p.box(STONE_D, (0.12, 0.035, 0.02), (0, 0.21, -0.055))


@piece
def jack_pumpkin(p):
    for k in range(7):
        t = k * math.tau / 7
        p.ball(ORANGE, (0.065 * math.sin(t), 0.105, 0.065 * math.cos(t)), (0.085, 0.105, 0.085), sides=8, rings=6)
    p.rod(GREEN_D, 0.022, 0.014, 0.07, (0, 0.19, 0), (0, 0, 14), sides=6)
    for x in (-0.05, 0.05):
        p.ball(YELLOW, (x, 0.135, 0.142), (0.020, 0.024, 0.012), sides=6, rings=4, glow='warm')
    p.ball(YELLOW, (0, 0.075, 0.146), (0.055, 0.016, 0.012), sides=8, rings=4, glow='warm')


@piece
def dead_tree(p):
    c = (86, 72, 84)
    p.rod(c, 0.085, 0.05, 0.52, sides=7)
    for a, lean, y, h, r in ((20, 42, 0.42, 0.34, 0.034), (140, 50, 0.36, 0.30, 0.030), (255, 36, 0.48, 0.38, 0.034), (330, 62, 0.28, 0.20, 0.022)):
        p.rod(c, r, r * 0.45, h, (0, y, 0), (lean, a, 0), sides=6)
        t, l = math.radians(a), math.radians(lean)
        e = (h * math.sin(l) * math.sin(t), y + h * math.cos(l), h * math.sin(l) * math.cos(t))
        for da in (-38, 34):
            p.rod(c, r * 0.45, 0.004, h * 0.55, e, (lean + 12, a + da, 0), sides=5)


@piece
def crypt_isle(p):
    p.ball((66, 74, 62), (0, -0.08, 0), (0.92, 0.22, 0.80), sides=14, rings=6)
    p.box(MOON, (0.70, 0.52, 0.60), (0, 0.10, 0))
    p.lathe([(0.60, 0.62), (0, 0.98)], (92, 98, 122), (0, 0, 0), (0, 45, 0), sides=4)
    p.box((40, 34, 52), (0.24, 0.36, 0.03), (0, 0.10, 0.305))
    p.ball(VIOLET, (0, 0.30, 0.32), (0.05, 0.05, 0.03), sides=8, rings=5, glow='violet')
    p.box(MOON, (0.04, 0.20, 0.04), (0, 0.96, 0))
    p.box(MOON, (0.14, 0.04, 0.04), (0, 1.05, 0))


@piece
def planet_ring(p):
    p.ball((236, 170, 110), (0, 0.72, 0), 0.40, sides=18, rings=11)
    p.lathe([(0.402, 0.69), (0.404, 0.75)], (200, 118, 84), sides=18)
    p.lathe([(0.52, -0.006), (0.74, -0.006), (0.74, 0.006), (0.52, 0.006), (0.52, -0.006)], (250, 220, 170), (0, 0.72, 0), (0, 0, 18), sides=26, glow='warm')


@piece
def moon_isle(p):
    p.ball(MOON, (0, 0.52, 0), 0.46, sides=16, rings=10)
    for x, y, z, r in ((0.18, 0.74, 0.33, 0.10), (-0.2, 0.60, 0.38, 0.13), (0.10, 0.40, 0.43, 0.07), (-0.05, 0.93, 0.14, 0.11), (0.36, 0.52, 0.24, 0.08)):
        p.ball((128, 138, 172), (x, y, z), (r, r, r * 0.42) if z > 0.2 else (r, r * 0.4, r), sides=9, rings=5)


@piece
def comet(p):
    p.ball(YELLOW, (0, 0.5, 0.2), 0.13, sides=10, rings=7, glow='warm')
    p.rod(SKY, 0.105, 0.01, 0.95, (0, 0.5, 0.2), (-68, 0, 0), sides=9, glow='cool')


@piece
def star_shards(p):
    for c, x, z, r, h, tx, tz, g in ((YELLOW, 0, 0, 0.055, 0.30, 4, 6, 'warm'), (SKY, 0.11, 0.05, 0.045, 0.21, 14, -20, 'cool'), (VIOLET, -0.10, 0.06, 0.045, 0.23, 10, 20, 'violet'), (YELLOW, 0.02, -0.11, 0.035, 0.14, -20, 0, 'warm')):
        p.gem(c, r, h, (x, 0, z), (tx, 0, tz), glow=g)


@piece
def armillary(p):
    p.rod(GOLD, 0.11, 0.08, 0.05, sides=10)
    p.rod(GOLD, 0.022, 0.02, 0.24, (0, 0.05, 0), sides=7)
    for turn in ((0, 0, 0), (70, 0, 20), (90, 60, 0)):
        p.lathe([(0.185, -0.010), (0.205, -0.010), (0.205, 0.010), (0.185, 0.010), (0.185, -0.010)], GOLD, (0, 0.48, 0), turn, sides=20)
    p.ball(SKY, (0, 0.48, 0), 0.075, sides=10, rings=7, glow='cool')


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


def write_cloud():
    """A sea of clouds seen from above: soft heaps, no lines (noise of some sizes, each fitting the picture a whole number of times)."""
    n = 256
    rng = np.random.default_rng(11)
    f = np.fft.fftfreq(n) * n
    r = np.hypot(f[None, :], f[:, None])
    amp = np.where((r >= 1) & (r < 40), 1.0 / np.maximum(r, 1.5) ** 1.9, 0.0)
    h = np.fft.ifft2(np.fft.fft2(rng.normal(size=(n, n))) * amp).real
    h = (h - h.min()) / (h.max() - h.min())
    k = np.clip((h - 0.30) / 0.32, 0, 1)
    k = (k * k * (3 - 2 * k))[..., None]   # 0: the blue far below, 1: a cloud's white top
    c = np.clip(np.array([0.36, 0.60, 0.94]) * (1 - k) + np.array([0.97, 0.98, 1.0]) * k * (0.86 + 0.14 * h[..., None]), 0, 1)
    Image.fromarray((c * 255).astype(np.uint8)).save(OUT / 'cloud_c.jpg', quality=88)
    m = np.clip(np.array([0.09, 0.13, 0.17]) * (1 - k) + np.array([0.62, 0.70, 0.70]) * k * (0.7 + 0.3 * h[..., None]), 0, 1)   # the graveyard's mist, by night
    Image.fromarray((m * 255).astype(np.uint8)).save(OUT / 'mist_c.jpg', quality=88)
    gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 14, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 14
    v = np.stack([-gx, gy, np.ones_like(h)], -1)
    v /= np.linalg.norm(v, axis=-1, keepdims=True)
    Image.fromarray(((v * 0.5 + 0.5) * 255).astype(np.uint8)).save(OUT / 'cloud_n.jpg', quality=90)


def normal_of(h, strength, name):
    gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * strength, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * strength
    v = np.stack([-gx, gy, np.ones_like(h)], -1)
    v /= np.linalg.norm(v, axis=-1, keepdims=True)
    Image.fromarray(((v * 0.5 + 0.5) * 255).astype(np.uint8)).save(OUT / name, quality=90)


def write_dunes():
    """The desert round the desert floor: wind ripples on long dunes; both fit the picture a whole number of times."""
    n = 256
    y, x = np.mgrid[0:n, 0:n] / n
    bend = 0.05 * np.sin(2 * math.pi * x) + 0.025 * np.sin(2 * math.pi * (2 * x + y))
    dune = 0.5 + 0.5 * np.sin(2 * math.pi * (2 * y + 2 * bend))
    ripple = 0.5 + 0.5 * np.sin(2 * math.pi * (18 * y + 6 * bend + 0.35 * np.sin(2 * math.pi * 3 * x)))
    h = 0.7 * dune + 0.3 * ripple * (0.4 + 0.6 * dune)
    c = np.clip(np.array([0.66, 0.48, 0.30]) * (1 - h[..., None]) + np.array([1.0, 0.86, 0.60]) * h[..., None], 0, 1)
    Image.fromarray((c * 255).astype(np.uint8)).save(OUT / 'dune_c.jpg', quality=88)
    normal_of(h, 5, 'dune_n.jpg')


def write_stars():
    """The sea of stars: a dark violet and blue mist with stars of some sizes; no waves."""
    n = 512
    rng = np.random.default_rng(23)
    f = np.fft.fftfreq(n) * n
    r = np.hypot(f[None, :], f[:, None])
    amp = np.where((r >= 1) & (r < 60), 1.0 / np.maximum(r, 1.0) ** 1.8, 0.0)
    a, b = (np.fft.ifft2(np.fft.fft2(rng.normal(size=(n, n))) * amp).real for _ in range(2))
    a, b = ((m - m.min()) / (m.max() - m.min()) for m in (a, b))
    c = np.array([0.03, 0.04, 0.12]) + (np.clip(a - 0.35, 0, 1) ** 1.4)[..., None] * np.array([0.55, 0.20, 0.95]) + (np.clip(b - 0.45, 0, 1) ** 1.4)[..., None] * np.array([0.10, 0.65, 1.0])
    y, x = np.mgrid[0:n, 0:n]
    for size, count in ((0.7, 520), (1.2, 90), (2.0, 20)):
        for _ in range(count):
            sx, sy = rng.integers(0, n, 2)
            dx, dy = (x - sx + n // 2) % n - n // 2, (y - sy + n // 2) % n - n // 2
            near = (abs(dx) < 12) & (abs(dy) < 12)
            tint = np.array(((1.0, 0.95, 0.8), (0.8, 0.9, 1.0), (1.0, 0.8, 0.95))[rng.integers(0, 3)])
            c[near] += np.exp(-(dx[near] ** 2 + dy[near] ** 2) / (2 * size ** 2))[..., None] * tint * rng.uniform(0.5, 1.1)
    Image.fromarray((np.clip(c, 0, 1) * 255).astype(np.uint8)).save(OUT / 'star_c.jpg', quality=90)
    normal_of(np.zeros((n // 8, n // 8)), 1, 'star_n.jpg')


def main():
    check_facing()
    for name, p in PIECES.items():
        print('%-16s %5d triangles' % (name, p.triangles()))
    if '--list' in sys.argv:
        return
    OUT.mkdir(parents=True, exist_ok=True)
    write_glb(OUT / 'things.glb')
    write_liquid()
    write_cloud()
    write_dunes()
    write_stars()
    print('[scenery] %d pieces -> %s' % (len(PIECES), OUT.relative_to(ROOT)))


if __name__ == '__main__':
    main()
