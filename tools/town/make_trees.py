#!/usr/bin/env python3
"""make_trees.py -- the town's trees made by rule (docs/gameplay/39_TOWN_3D.md section 9.10).

    python tools/town/make_trees.py          writes assets/media/town/trees.glb

Each kind is two nodes: <kind> (near: a dark crown under hundreds of leaves) and <kind>_far (the crown alone, a few hundred
triangles). Colours in the vertices, how much a point moves in the wind in the second uv, as grass.glb (make_pieces.py). The
material "leaves" moves and lets the sun through; "bark" stands still. Where they stand: town.json "trees" and "woods" (tree_field.h).
"""
import math
import random

import numpy as np
from make_pieces import OUT, Part, write_glb

BARK, BARK_DARK, BIRCH = np.array([0.120, 0.070, 0.036]), np.array([0.045, 0.027, 0.016]), np.array([0.50, 0.47, 0.41])
UP = np.array([0.0, 1.0, 0.0])


def unit(v):
    return v / max(np.linalg.norm(v), 1e-6)


def lump(a):
    """A ball's surface made uneven, the same way for the near and the far crown"""
    return 1 + 0.07 * math.sin(a[0] * 5.1 + a[1] * 3.7) + 0.06 * math.sin(a[2] * 6.3 - a[1] * 4.1)


def shade(at, crown, low, high):
    """A leaf's colour: dark below and inside, light on top"""
    (y0, y1) = crown
    t = min(1.0, max(0.0, (at[1] - y0) / (y1 - y0)))
    return np.asarray(low) + (np.asarray(high) - np.asarray(low)) * t ** 1.2


def ball(part, mid, size, crown, low, high, rows, sides, dark=1.0):
    ids = []
    for i in range(rows + 1):
        p = math.pi * i / rows
        ring = []
        for k in range(sides if 0 < i < rows else 1):
            a = (k + 0.5 * (i % 2)) / sides * math.tau
            n = np.array([math.sin(p) * math.cos(a), math.cos(p), math.sin(p) * math.sin(a)])
            at = mid + n * size * lump(n)
            ring.append(part.point(at, n + UP * 0.25, shade(at, crown, low, high) * dark, 0.55))
        ids.append(ring)
    for a, b in zip(ids, ids[1:]):
        m = max(len(a), len(b))
        for k in range(m):
            A, A2, B, B2 = a[k % len(a)], a[(k + 1) % len(a)], b[k % len(b)], b[(k + 1) % len(b)]
            if len(a) > 1: part.triangle(A, A2, B if len(b) == 1 else B2)
            if len(b) > 1: part.triangle(A, B, B2)


def leaves(part, dice, mid, size, crown, low, high, count, length, others):
    """Leaves lying on a ball like shingles, their tips lifted; none inside another ball"""
    for _ in range(count):
        for _try in range(6):
            n = unit(np.array([dice.gauss(0, 1), dice.gauss(0.12, 1), dice.gauss(0, 1)]))
            at = mid + n * size * lump(n) * dice.uniform(0.96, 1.07)
            if all(np.linalg.norm((at - m) / s) > 0.95 for m, s in others):
                break
        else:
            continue
        along = unit(np.cross(n, [dice.gauss(0, 1), dice.gauss(0, 1), dice.gauss(0, 1)]) - UP * 0.35)
        along = unit(along - n * np.dot(along, n) + n * dice.uniform(0.15, 0.55))
        side = unit(np.cross(along, n))
        l, w = length * dice.uniform(0.75, 1.25), length * dice.uniform(0.36, 0.5)
        colour = shade(at, crown, low, high) * dice.uniform(0.82, 1.22)
        soft = n + UP * 0.25
        q = [part.point(at - along * l * 0.4, soft, colour * 0.72, 0.8), part.point(at + side * w + along * l * 0.05, soft, colour, 0.9),
             part.point(at + along * l * 0.6, soft, colour * 1.12, 1.0), part.point(at - side * w + along * l * 0.05, soft, colour, 0.9)]
        part.triangle(q[0], q[1], q[2]); part.triangle(q[0], q[2], q[3])


def branch(part, line, radii, colour, sides):
    line = [np.asarray(p, float) for p in line]
    rows = []
    for i, p in enumerate(line):
        d = unit(line[min(i + 1, len(line) - 1)] - line[max(i - 1, 0)])
        u = unit(np.cross(d, [0.02, 0.01, 1.0])); v = np.cross(d, u)
        ring = []
        for k in range(sides):
            a = k / sides * math.tau
            n = u * math.cos(a) + v * math.sin(a)
            c = colour(p, k) if callable(colour) else colour
            ring.append(part.point(p + n * radii[i] * (1 + 0.10 * math.sin(3 * a + i)), n, c))
        rows.append(ring)
    for a, b in zip(rows, rows[1:]):
        for k in range(sides):
            n = (k + 1) % sides
            part.triangle(a[k], a[n], b[n]); part.triangle(a[k], b[n], b[k])


def bark(p, k):
    return BARK_DARK + (BARK - BARK_DARK) * (0.45 + 0.55 * (k % 2)) * min(1.0, 0.45 + p[1] * 0.5)


def birch(p, k):
    return BIRCH * (0.16 if (int(p[1] * 5.0) * 7 + k * 3) % 11 == 0 else 1.0)


def leafy(name, seed, trunk, balls, low, high, count, length, colour=bark, limbs=()):
    """trunk: [(point, radius)]; balls: [(middle, size (one number or three))]"""
    out = []
    balls = [(np.asarray(m, float), np.asarray(s, float) * np.ones(3)) for m, s in balls]
    crown = (min(m[1] - s[1] for m, s in balls), max(m[1] + s[1] for m, s in balls))
    area = sum(s[0] * s[1] + s[1] * s[2] for _, s in balls)
    for far in (False, True):
        dice = random.Random(seed)
        green, wood = Part(), Part()
        for i, (m, s) in enumerate(balls):
            ball(green, m, s * (1.03 if far else 0.93), crown, low, high, 5 if far else 7, 8 if far else 11, 0.95 if far else 0.55)
            if not far:
                leaves(green, dice, m, s, crown, low, high, int(count * (s[0] * s[1] + s[1] * s[2]) / area), length, balls[:i] + balls[i + 1:])
        branch(wood, [p for p, _ in trunk], [r for _, r in trunk], colour, 5 if far else 9)
        if not far:
            for line, radii in limbs:
                branch(wood, line, radii, colour, 6)
        out.append((name + ('_far' if far else ''), [(green, 0), (wood, 1)]))
    return out


def pine(name, seed, height, tiers, wide, low, high):
    """Skirts of needles one over another, each a ring of long points"""
    out = []
    for far in (False, True):
        dice = random.Random(seed)
        green, wood = Part(), Part()
        crown = (height * 0.16, height)
        for t in range(tiers):
            f = t / (tiers - 1)
            y, r = height * (0.24 + 0.60 * f), wide * (1 - f) ** 0.85 + 0.20
            top = np.array([0, y + height * 0.80 / tiers + 0.35, 0])
            layers = 1 if far else 3
            for layer in range(layers):
                n = max(6, int((9 if far else 17) * (0.55 + 0.45 * (1 - f))))
                turn, rr = dice.random() * math.tau, r * (1 - 0.13 * layer)
                for k in range(n):
                    a, w = turn + (k + dice.uniform(-0.2, 0.2)) / n * math.tau, math.tau / n * (0.62 if far else 0.72)
                    rk = rr * dice.uniform(0.86, 1.1)
                    d = lambda b: np.array([math.cos(b), 0, math.sin(b)])
                    tip = d(a) * rk + UP * (y - rk * 0.30 + layer * 0.10)
                    m1, m2 = d(a - w) * rk * 0.66 + UP * (y + layer * 0.10), d(a + w) * rk * 0.66 + UP * (y + layer * 0.10)
                    n1 = d(a) + UP * 0.8
                    c = lambda p, s: shade(p, crown, low, high) * s * v
                    v = dice.uniform(0.85, 1.18)
                    ids = [green.point(top, n1, c(top, 0.42), 0.3 + 0.3 * f), green.point(m1, d(a - w) + UP * 0.7, c(m1, 0.72), 0.5 + 0.3 * f),
                           green.point(tip, n1, c(tip, 1.25), 0.7 + 0.3 * f), green.point(m2, d(a + w) + UP * 0.7, c(m2, 0.72), 0.5 + 0.3 * f)]
                    green.triangle(ids[0], ids[1], ids[2]); green.triangle(ids[0], ids[2], ids[3])
        branch(wood, [(0, -0.3, 0), (0, height * 0.3, 0), (0, height * 0.9, 0)], [wide * 0.13, wide * 0.09, 0.02], bark, 5 if far else 8)
        out.append((name + ('_far' if far else ''), [(green, 0), (wood, 1)]))
    return out


def main():
    g0, g1 = (0.028, 0.060, 0.010), (0.200, 0.270, 0.040)
    kinds = []
    kinds += leafy('oak', 1, [((0, -0.3, 0), 0.42), ((0, 0.25, 0), 0.27), ((0.05, 1.5, 0), 0.20), ((0, 2.6, 0.05), 0.15)],
                   [((0, 4.0, 0), (1.55, 1.35, 1.55)), ((1.15, 3.35, 0.35), 1.02), ((-1.05, 3.45, 0.55), 1.08), ((0.1, 3.3, -1.15), 1.05), ((0.25, 4.95, 0.1), 0.95)],
                   g0, g1, 820, 0.36, limbs=[([(0, 1.6, 0), (0.6, 2.5, 0.2), (1.1, 3.2, 0.3)], (0.12, 0.09, 0.05)), ([(0, 1.4, 0), (-0.6, 2.4, 0.3), (-1.0, 3.2, 0.5)], (0.12, 0.09, 0.05))])
    kinds += leafy('birch', 2, [((0, -0.3, 0), 0.17), ((0.04, 1.2, 0), 0.115), ((-0.05, 2.6, 0.03), 0.095), ((0.03, 5.0, 0), 0.05)],
                   [((0.0, 4.3, 0), (0.95, 1.35, 0.95)), ((0.45, 3.35, 0.25), (0.72, 0.8, 0.72)), ((-0.4, 3.6, -0.3), (0.72, 0.85, 0.72)), ((0.05, 5.5, 0), (0.6, 0.85, 0.6))],
                   (0.070, 0.085, 0.010), (0.420, 0.360, 0.045), 620, 0.27, birch)
    kinds += leafy('blossom', 3, [((0, -0.3, 0), 0.30), ((0.06, 0.4, 0), 0.19), ((0.2, 1.2, 0.05), 0.15), ((0.05, 2.1, 0), 0.10)],
                   [((0, 3.1, 0), (1.35, 0.95, 1.35)), ((1.15, 2.65, 0.2), (0.95, 0.7, 0.95)), ((-1.05, 2.75, 0.4), (1.0, 0.72, 1.0)), ((-0.1, 2.6, -1.05), (0.95, 0.7, 0.95))],
                   (0.200, 0.050, 0.070), (0.760, 0.380, 0.400), 760, 0.25,
                   limbs=[([(0.15, 1.1, 0), (0.7, 1.9, 0.1), (1.1, 2.5, 0.2)], (0.10, 0.07, 0.04)), ([(0.15, 1.0, 0), (-0.5, 1.9, 0.2), (-1.0, 2.6, 0.4)], (0.10, 0.07, 0.04))])
    kinds += pine('pine', 4, 7.0, 7, 1.75, (0.010, 0.032, 0.014), (0.080, 0.150, 0.050))
    kinds += leafy('old_oak', 5, [((0, -0.4, 0), 1.25), ((0, 0.25, 0), 0.78), ((0.1, 1.3, 0), 0.58), ((0.0, 2.6, 0.1), 0.55), ((0.0, 3.6, 0.1), 0.35)],
                   [((0, 6.6, 0), (2.5, 2.0, 2.5)), ((2.5, 5.3, 0.6), (1.9, 1.5, 1.9)), ((-2.4, 5.5, 0.9), (2.0, 1.55, 2.0)), ((0.4, 5.2, -2.4), (1.95, 1.5, 1.95)),
                    ((0.0, 5.0, 2.3), (1.75, 1.3, 1.75)), ((0.9, 8.0, 0.2), (1.5, 1.2, 1.5))],
                   g0, (0.230, 0.270, 0.036), 2300, 0.42,
                   limbs=[([(0, 2.2, 0), (1.2, 3.6, 0.3), (2.3, 5.0, 0.5)], (0.34, 0.25, 0.14)), ([(0, 2.0, 0), (-1.2, 3.6, 0.5), (-2.2, 5.2, 0.8)], (0.34, 0.26, 0.14)),
                          ([(0, 2.4, 0), (0.2, 3.8, -1.1), (0.4, 5.0, -2.2)], (0.30, 0.22, 0.12)), ([(0, 2.4, 0.1), (0, 3.6, 1.1), (0, 4.8, 2.1)], (0.28, 0.20, 0.12))])
    kinds += leafy('bush', 6, [((0, -0.2, 0), 0.05), ((0, 0.3, 0), 0.03)],
                   [((0, 0.42, 0), (0.62, 0.52, 0.55)), ((0.5, 0.32, 0.12), (0.42, 0.38, 0.4)), ((-0.42, 0.34, -0.1), (0.45, 0.42, 0.42))], g0, (0.170, 0.240, 0.045), 230, 0.17)
    write_glb(OUT / 'trees.glb', kinds, [{'name': n, 'doubleSided': True, 'pbrMetallicRoughness': {'metallicFactor': 0, 'roughnessFactor': 0.9}} for n in ('leaves', 'bark')])
    for name, parts in kinds:
        print('  %-12s %5d triangles' % (name, sum(len(p.idx) // 3 for p, _ in parts)))


if __name__ == '__main__':
    main()
