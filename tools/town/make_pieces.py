#!/usr/bin/env python3
"""make_pieces.py -- the town's small pieces made by rule: the meadow's kit, the street lamp (docs/gameplay/39 section 9.9), and
walls, fences, benches, barrels, flower tubs, a signpost and the windmill's sails (section 9.10).

    python tools/town/make_pieces.py          writes assets/media/town/grass.glb, lamp.glb and pieces.glb

grass.glb: tufts (grass_a ..) and flowers (flower_a ..), each a node; the colours in the vertices, how much a point moves in
the wind (0 at the root, 1 at the tip) in the second uv. Its thousands of places are the game's (src/game/src/grass_field.h).
lamp.glb: a stone foot, an iron post with a hook, a lantern that glows.
"""
import json
import math
import random
import struct
from pathlib import Path

import numpy as np

OUT = Path(__file__).resolve().parents[2] / 'assets/media/town'
TALL = 0.34          # metres: the height that moves fully in the wind


class Part:
    """Triangles of one material: place, normal, colour (linear), sway"""
    def __init__(self):
        self.pos, self.nor, self.col, self.sway, self.idx = [], [], [], [], []

    def point(self, p, n, c, sway=0.0):
        n = np.asarray(n, float)
        self.pos.append(tuple(p)); self.nor.append(tuple(n / max(np.linalg.norm(n), 1e-6))); self.col.append(tuple(c)); self.sway.append((sway, 0.0))
        return len(self.pos) - 1

    def triangle(self, a, b, c):
        p = [np.asarray(self.pos[i]) for i in (a, b, c)]
        if np.dot(np.cross(p[1] - p[0], p[2] - p[0]), np.asarray(self.nor[a]) + self.nor[b] + self.nor[c]) < 0:
            b, c = c, b
        self.idx += [a, b, c]


def write_glb(path, meshes, materials):
    """meshes: [(node name, [(Part, material index)])]"""
    data, views, accs, out_meshes, nodes = b'', [], [], [], []

    def add(a, kind, comp, target, box=False):
        nonlocal data
        data += b'\0' * (-len(data) % 4)
        views.append({'buffer': 0, 'byteOffset': len(data), 'byteLength': a.nbytes, 'target': target})
        data += a.tobytes()
        accs.append({'bufferView': len(views) - 1, 'componentType': comp, 'count': len(a), 'type': kind,
                     **({'min': a.min(0).tolist(), 'max': a.max(0).tolist()} if box else {})})
        return len(accs) - 1
    for name, parts in meshes:
        prims = []
        for part, material in parts:
            at = {'POSITION': add(np.array(part.pos, '<f4'), 'VEC3', 5126, 34962, True), 'NORMAL': add(np.array(part.nor, '<f4'), 'VEC3', 5126, 34962),
                  'COLOR_0': add(np.array(part.col, '<f4'), 'VEC3', 5126, 34962)}
            if any(s[0] for s in part.sway):
                at['TEXCOORD_0'] = at['TEXCOORD_1'] = add(np.array(part.sway, '<f4'), 'VEC2', 5126, 34962)
            prims.append({'attributes': at, 'indices': add(np.array(part.idx, '<u2'), 'SCALAR', 5123, 34963), 'material': material})
        out_meshes.append({'name': name, 'primitives': prims})
        nodes.append({'name': name, 'mesh': len(out_meshes) - 1})
    data += b'\0' * (-len(data) % 4)
    head = json.dumps({'asset': {'version': '2.0', 'generator': 'TOMS make_pieces.py'}, 'scene': 0, 'scenes': [{'nodes': list(range(len(nodes)))}],
                       'nodes': nodes, 'meshes': out_meshes, 'materials': materials, 'accessors': accs, 'bufferViews': views,
                       'buffers': [{'byteLength': len(data)}]}, separators=(',', ':')).encode()
    head += b' ' * (-len(head) % 4)
    path.write_bytes(struct.pack('<III', 0x46546C67, 2, 28 + len(head) + len(data)) + struct.pack('<II', len(head), 0x4E4F534A) + head
                     + struct.pack('<II', len(data), 0x004E4942) + data)
    print('%s: %d triangles, %.0f KB' % (path.name, sum(len(p.idx) // 3 for _, ps in meshes for p, _ in ps), path.stat().st_size / 1e3))


# ---- the meadow ----
ROOT_GREEN, TIP_GREEN, TIP_DRY = np.array([0.055, 0.095, 0.014]), np.array([0.165, 0.275, 0.036]), np.array([0.300, 0.310, 0.055])


def blade(part, at, way, height, width, lean, tip):
    """One blade: two pieces and a point, bent the way it leans"""
    side = np.array([-way[1], 0, way[0]])
    out = np.array([way[0], 0, way[1]])
    rows = []
    for t, w in ((0.0, 1.0), (0.5, 0.8), (1.0, 0.0)):
        mid = np.array([at[0], 0, at[1]]) + out * lean * t * t + np.array([0, height * (t - 0.12 * t * t * lean / max(height, 0.01)), 0])
        colour = ROOT_GREEN * (1 - t) ** 1.3 + tip * (1 - (1 - t) ** 1.3)
        normal = np.array([0, 1, 0]) + out * 0.35 * t + side * 0.1
        sway = min(1.0, mid[1] / TALL)
        rows.append([part.point(mid + side * width * w * s, normal + side * s * 0.25, colour, sway) for s in ((-0.5, 0.5) if w else (0.0,))])
    part.triangle(rows[0][0], rows[0][1], rows[1][0]); part.triangle(rows[0][1], rows[1][1], rows[1][0]); part.triangle(rows[1][0], rows[1][1], rows[2][0])


def tuft(dice, blades, spread, tall):
    part = Part()
    for _ in range(blades):
        a, r = dice.random() * math.tau, spread * math.sqrt(dice.random())
        way = (math.cos(a + dice.uniform(-0.8, 0.8)), math.sin(a + dice.uniform(-0.8, 0.8)))
        height = tall * dice.uniform(0.6, 1.0)
        tip = TIP_GREEN + (TIP_DRY - TIP_GREEN) * dice.random() ** 2
        blade(part, (math.cos(a) * r, math.sin(a) * r), way, height, dice.uniform(0.022, 0.036), height * dice.uniform(0.25, 0.75), tip)
    return part


def flowers(dice, petal, heart, count, size, petals):
    part = tuft(dice, 6, 0.09, 0.20)
    for _ in range(count):
        a, r = dice.random() * math.tau, 0.13 * math.sqrt(dice.random())
        at, height = np.array([math.cos(a) * r, math.sin(a) * r]), dice.uniform(0.22, 0.34)
        blade(part, at, (1, 0), height, 0.012, 0.0, TIP_GREEN)
        top, tilt = np.array([at[0], height, at[1]]), np.array([dice.uniform(-0.3, 0.3), 1, dice.uniform(-0.3, 0.3)])
        sway, turn, s = min(1.0, height / TALL), dice.random(), size * dice.uniform(0.8, 1.2)
        mid = part.point(top + [0, 0.004, 0], tilt, heart, sway)
        for k in range(petals):
            b = (k + turn) / petals * math.tau
            d, e = np.array([math.cos(b), 0, math.sin(b)]), np.array([-math.sin(b), 0, math.cos(b)])
            lift = np.array([0, s * 0.25, 0]) - np.array([0, 1, 0]) * (tilt[0] * d[0] + tilt[2] * d[2]) * s
            w = s * 2.6 / petals
            c = np.asarray(petal) * dice.uniform(0.85, 1.05)
            p = [part.point(top + d * s * 0.55 + e * w * 0.5 + lift * 0.5, tilt, c, sway), part.point(top + d * s + lift, tilt, c, sway), part.point(top + d * s * 0.55 - e * w * 0.5 + lift * 0.5, tilt, c, sway)]
            part.triangle(mid, p[0], p[1]); part.triangle(mid, p[1], p[2])
    return part


def make_grass():
    dice = random.Random(7)
    pieces = [('grass_a', tuft(dice, 15, 0.17, 0.27)), ('grass_b', tuft(dice, 13, 0.15, 0.22)), ('grass_c', tuft(dice, 12, 0.12, 0.34)),
              ('flower_a', flowers(dice, (0.82, 0.80, 0.74), (0.85, 0.50, 0.03), 4, 0.040, 7)),
              ('flower_b', flowers(dice, (0.90, 0.52, 0.03), (0.55, 0.22, 0.01), 4, 0.034, 6)),
              ('flower_c', flowers(dice, (0.16, 0.42, 0.85), (0.85, 0.80, 0.45), 4, 0.036, 5))]
    write_glb(OUT / 'grass.glb', [(n, [(p, 0)]) for n, p in pieces],
              [{'name': 'grass', 'doubleSided': True, 'pbrMetallicRoughness': {'metallicFactor': 0, 'roughnessFactor': 0.9}}])


# ---- the lamp ----
def turned(part, rings, colour, sides=8, at=(0, 0, 0), along=None, flat=True):
    """A turned shape: rings of (height, radius) round an upright line"""
    for (y0, r0), (y1, r1) in zip(rings, rings[1:]):
        for k in range(sides):
            a, b = (k / sides) * math.tau, ((k + 1) / sides) * math.tau
            m = (a + b) / 2
            slope = (r0 - r1) / max(abs(y1 - y0), 1e-4)
            def corner(ang, y, r):
                n = (math.cos(m if flat else ang), slope if y1 >= y0 else -slope, math.sin(m if flat else ang))
                if abs(y1 - y0) < 1e-4:
                    n = (0, 1 if r1 < r0 else -1, 0)
                return part.point((at[0] + math.cos(ang) * r, at[1] + y, at[2] + math.sin(ang) * r), n, colour)
            q = [corner(a, y0, r0), corner(b, y0, r0), corner(b, y1, r1), corner(a, y1, r1)]
            if r0 > 1e-5: part.triangle(q[0], q[1], q[2])
            if r1 > 1e-5: part.triangle(q[0], q[2], q[3])


def tube(part, line, radius, colour, sides=6):
    line = [np.asarray(p, float) for p in line]
    rows = []
    for i, p in enumerate(line):
        d = line[min(i + 1, len(line) - 1)] - line[max(i - 1, 0)]
        d /= np.linalg.norm(d)
        u = np.cross(d, [0, 0, 1.0]); u /= np.linalg.norm(u)
        v = np.cross(d, u)
        rows.append([part.point(p + (u * math.cos(k / sides * math.tau) + v * math.sin(k / sides * math.tau)) * radius, u * math.cos(k / sides * math.tau) + v * math.sin(k / sides * math.tau), colour) for k in range(sides)])
    for a, b in zip(rows, rows[1:]):
        for k in range(sides):
            n = (k + 1) % sides
            part.triangle(a[k], a[n], b[n]); part.triangle(a[k], b[n], b[k])


def make_lamp():
    stone, iron, trim, warm, cyan = Part(), Part(), Part(), Part(), Part()
    grey, dark, brass = (0.20, 0.19, 0.17), (0.030, 0.034, 0.045), (0.42, 0.25, 0.07)
    turned(stone, [(-0.1, 0.20), (0.10, 0.20), (0.14, 0.165), (0.30, 0.145), (0.36, 0.10), (0.36, 0.0)], grey, 12)
    turned(iron, [(0.34, 0.085), (0.50, 0.056), (2.45, 0.040), (2.45, 0.0)], dark, 12)
    for y in (0.62, 1.55, 2.38):
        turned(trim, [(y - 0.035, 0.05), (y - 0.02, 0.075), (y + 0.02, 0.075), (y + 0.035, 0.05)], brass, 10)
    arm = [(0.0, 2.42, 0)] + [(0.27 - 0.27 * math.cos(t), 2.42 + 0.30 * math.sin(t), 0) for t in np.linspace(0.25, math.pi * 0.93, 9)]
    tube(iron, arm, 0.026, dark)
    tube(iron, [(0.0, 2.05, 0), (0.10, 2.22, 0), (0.05, 2.42, 0), (0.03, 2.50, 0)], 0.016, dark)
    x, y = arm[-1][0], arm[-1][1]
    tube(iron, [(x, y, 0), (x + 0.004, y - 0.12, 0)], 0.012, dark)
    top = y - 0.10                                                       # the lantern hangs from here
    turned(iron, [(top + 0.02, 0.0), (top, 0.035), (top - 0.10, 0.185), (top - 0.13, 0.185), (top - 0.13, 0.0)], dark, 6, (x, 0, 0))
    turned(warm, [(top - 0.13, 0.115), (top - 0.40, 0.095)], (1, 1, 1), 6, (x, 0, 0))
    turned(stone, [(-0.1, 0.31), (0.035, 0.31), (0.05, 0.29), (0.05, 0.0)], (0.15, 0.145, 0.13), 12)
    for k in range(6):
        a = k / 6 * math.tau
        tube(iron, [(x + math.cos(a) * 0.135, top - 0.12, math.sin(a) * 0.135), (x + math.cos(a) * 0.112, top - 0.41, math.sin(a) * 0.112)], 0.011, dark, 4)
    turned(iron, [(top - 0.50, 0.0), (top - 0.47, 0.05), (top - 0.44, 0.125), (top - 0.40, 0.125), (top - 0.40, 0.0)], dark, 6, (x, 0, 0))
    turned(cyan, [(1.98, 0.050), (2.00, 0.062), (2.05, 0.062), (2.07, 0.050)], (1, 1, 1), 10)   # the ring of its magic
    metal = lambda name, rough, m: {'name': name, 'pbrMetallicRoughness': {'metallicFactor': m, 'roughnessFactor': rough}}
    glow = lambda name, c, s: {'name': name, 'pbrMetallicRoughness': {'baseColorFactor': [c[0], c[1], c[2], 1], 'metallicFactor': 0, 'roughnessFactor': 0.6}, 'emissiveFactor': list(c),
                               'extensions': {'KHR_materials_emissive_strength': {'emissiveStrength': s}}}
    write_glb(OUT / 'lamp.glb', [('lamp', [(stone, 0), (iron, 1), (trim, 2), (warm, 3), (cyan, 4)])],
              [metal('stone', 0.9, 0), metal('iron', 0.5, 0.3), metal('brass', 0.35, 0.8), glow('flame', (1.0, 0.42, 0.09), 3.2), glow('magic', (0.10, 0.75, 1.0), 2.5)])
    print('the light: at', [round(x, 2), round(top - 0.27, 2), 0])


# ---- walls, fences, a bench ----
STONE, WOOD, IRON, SOIL = np.array([0.30, 0.27, 0.22]), np.array([0.150, 0.078, 0.038]), np.array([0.040, 0.044, 0.055]), np.array([0.060, 0.035, 0.018])


def hewn(part, mid, size, colour, dice, turn=0.0, tilt=0.0, rough=0.03, edge=0.16):
    """A block with cut edges, a little crooked: a stone or a plank. turn: round the upright, tilt: along its length"""
    h = np.asarray(size, float) / 2
    e = min(h) * edge * 2
    ca, sa, ct, st = math.cos(turn), math.sin(turn), math.cos(tilt), math.sin(tilt)

    def out(v):
        v = np.array([v[0] * ct - v[1] * st, v[0] * st + v[1] * ct, v[2]])
        return np.array([v[0] * ca + v[2] * sa, v[1], -v[0] * sa + v[2] * ca])
    push = {}
    def corner(s, axis):   # the corner s (-1 .. 1 each way) as the face of this axis has it: drawn in by the cut edge
        if s not in push:
            push[s] = np.array([dice.uniform(-rough, rough) for _ in range(3)])
        v = np.array([s[i] * (h[i] if i == axis else h[i] - e) for i in range(3)]) + push[s]
        return out(v) + mid
    shade = dice.uniform(0.82, 1.18)
    def quad(points, normal, light):
        n = out(np.asarray(normal, float))
        ids = [part.point(p, n, colour * shade * light * (0.72 + 0.28 * min(1.0, max(0.0, p[1]) / 0.35)), 0) for p in points]
        part.triangle(ids[0], ids[1], ids[2]); part.triangle(ids[0], ids[2], ids[3])
    for axis in range(3):
        a, b = [i for i in range(3) if i != axis]
        for s in (-1, 1):
            ring = []
            for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                c = [0, 0, 0]; c[axis], c[a], c[b] = s, u, v
                ring.append(tuple(c))
            n = [0, 0, 0]; n[axis] = s
            quad([corner(c, axis) for c in ring], n, 1.0)
        for u in (-1, 1):   # the cut edges between the faces of a and b
            for v in (-1, 1):
                c0, c1 = [0, 0, 0], [0, 0, 0]
                c0[a] = c1[a] = u; c0[b] = c1[b] = v; c0[axis], c1[axis] = -1, 1
                n = [0, 0, 0]; n[a], n[b] = u, v
                quad([corner(tuple(c0), a), corner(tuple(c1), a), corner(tuple(c1), b), corner(tuple(c0), b)], n, 1.3)
    for c in ((x, y, z) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)):
        ids = [part.point(corner(c, k), out(np.asarray(c, float)), colour * shade * 1.3, 0) for k in range(3)]
        part.triangle(*ids)


def low_wall(dice, length=2.4):
    part = Part()
    for row, (y, high, n) in enumerate(((0.10, 0.30, 4), (0.36, 0.25, 5))):
        at, cuts = -length / 2, [dice.uniform(0.8, 1.2) for _ in range(n)]
        for w in (c / sum(cuts) * length for c in cuts):
            hewn(part, np.array([at + w / 2, y, dice.uniform(-0.02, 0.02)]), (w - 0.02, high, 0.40), STONE, dice, dice.uniform(-0.04, 0.04))
            at += w
    for k in range(4):
        w = length / 4
        hewn(part, np.array([-length / 2 + w * (k + 0.5), 0.545, 0]), (w - 0.015, 0.12, 0.50), STONE * 1.18, dice, dice.uniform(-0.03, 0.03), dice.uniform(-0.015, 0.015))
    return part


def fence(dice, length=2.4):
    part = Part()
    for x in (-length / 2 + 0.08, 0.0, length / 2 - 0.08):
        hewn(part, np.array([x, 0.40, 0]), (0.13, 1.0, 0.13), WOOD * 0.85, dice, dice.uniform(-0.1, 0.1), dice.uniform(-0.05, 0.05))
    for y in (0.36, 0.70):
        hewn(part, np.array([0, y, 0.09]), (length, 0.13, 0.055), WOOD * 1.1, dice, 0, dice.uniform(-0.02, 0.02))
    return part


def barrel(part, dice, at, r=0.30, high=0.78, open_with=None):
    turned(part, [(0.0, r * 0.80), (high * 0.18, r * 0.93), (high * 0.5, r), (high * 0.82, r * 0.93), (high, r * 0.82), (high, r * 0.70), (high - 0.05, r * 0.68), (high - 0.05, 0.0)], WOOD * dice.uniform(0.9, 1.15), 12, at)
    for y in (0.14, 0.36, 0.64, 0.86):
        rr = r * (1.0 - 0.36 * (y - 0.5) ** 2 / 0.25 * 0.5) + 0.012
        turned(part, [(high * y - 0.028, rr - 0.03), (high * y - 0.024, rr), (high * y + 0.024, rr), (high * y + 0.028, rr - 0.03)], IRON * 1.6, 12, at)


def flower_tub(dice):
    wood, green = Part(), tuft(dice, 26, 0.24, 0.26)
    turned(wood, [(0.0, 0.25), (0.40, 0.33), (0.40, 0.28), (0.34, 0.27)], WOOD * 1.05, 12)
    turned(wood, [(0.34, 0.275), (0.34, 0.0)], SOIL, 12)
    for y in (0.09, 0.30):
        turned(wood, [(y - 0.02, 0.23), (y - 0.018, 0.27 + y * 0.2), (y + 0.018, 0.275 + y * 0.2), (y + 0.02, 0.23)], IRON * 1.6, 12)
    for petal, heart, n in (((0.85, 0.10, 0.08), (0.85, 0.55, 0.05), 6), ((0.88, 0.62, 0.05), (0.45, 0.16, 0.01), 6), ((0.78, 0.74, 0.80), (0.85, 0.55, 0.05), 5)):
        more = flowers(dice, petal, heart, n, 0.062, 6)
        base = len(green.pos)
        green.pos += more.pos; green.nor += more.nor; green.col += more.col; green.sway += more.sway; green.idx += [i + base for i in more.idx]
    green.pos = [(x * 1.25, y + 0.33, z * 1.25) for x, y, z in green.pos]
    green.sway = [(0.0, 0.0)] * len(green.sway)
    return [(wood, 0), (green, 1)]


def bench(dice):
    part = Part()
    for x in (-0.62, 0.62):
        hewn(part, np.array([x, 0.19, 0]), (0.16, 0.40, 0.40), STONE, dice)
    for z in (-0.125, 0.125):
        hewn(part, np.array([0, 0.43, z]), (1.65, 0.085, 0.225), WOOD * 1.15, dice, 0, 0, 0.008)
    return part


def signpost(dice):
    part = Part()
    hewn(part, np.array([0, 1.05, 0]), (0.15, 2.3, 0.15), WOOD * 0.8, dice, 0.1, 0, 0.012)
    hewn(part, np.array([0, 0.06, 0]), (0.46, 0.22, 0.46), STONE, dice, 0.4)
    for y, turn, way in ((1.92, 0.25, 1), (1.62, -0.55, -1), (1.32, 1.2, 1)):
        d = np.array([math.cos(turn), 0, -math.sin(turn)]) * way
        hewn(part, np.array([0, y, 0]) + d * 0.34, (0.78, 0.20, 0.055), WOOD * 1.25, dice, turn, 0.04 * way, 0.01)
    return part


def sails(dice):
    """A windmill's four sails round z, their front to +z (town.json "spin" turns them)"""
    wood, cloth = Part(), Part()
    hewn(wood, np.array([0, 0, 0.05]), (0.44, 0.44, 0.34), WOOD * 0.8, dice, 0, math.pi / 4, 0.01)
    for k in range(4):
        a = k * math.pi / 2
        d, e = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0])
        def beam(r0, r1, s0, s1, w, z, c):
            """a flat batten from (r0, s0) to (r1, s1) in the sail's own plane"""
            p, q = d * r0 + e * s0, d * r1 + e * s1
            u = (q - p) / np.linalg.norm(q - p); v = np.array([-u[1], u[0], 0]) * w / 2
            for n, zz in ((1, z + 0.03), (-1, z - 0.03)):
                ids = [wood.point(x + [0, 0, zz], (0, 0, n), c) for x in (p - v, q - v, q + v, p + v)]
                wood.triangle(ids[0], ids[1], ids[2]); wood.triangle(ids[0], ids[2], ids[3])
            for s in (-1, 1):
                ids = [wood.point(x + [0, 0, zz], v * s, c * 0.7) for x, zz in ((p + v * s, z - 0.03), (q + v * s, z - 0.03), (q + v * s, z + 0.03), (p + v * s, z + 0.03))]
                wood.triangle(ids[0], ids[1], ids[2]); wood.triangle(ids[0], ids[2], ids[3])
        beam(0.0, 3.35, 0, 0, 0.15, 0.10, WOOD * 0.95)
        beam(0.95, 3.25, 0.74, 0.74, 0.07, 0.10, WOOD * 1.2)
        for r in (0.95, 1.72, 2.49, 3.25):
            beam(r, r, -0.10, 0.76, 0.07, 0.11, WOOD * 1.2)
        rows = [[(r, s, 0.10 + 0.13 * math.sin(math.pi * (s - 0.03) / 0.70) * math.sin(math.pi * (r - 0.95) / 2.3)) for s in np.linspace(0.03, 0.73, 5)] for r in np.linspace(0.97, 3.23, 8)]
        grid = [[cloth.point(d * r + e * s + [0, 0, z], [0, 0, 1], np.array([0.62, 0.52, 0.36]) * (0.86 + 0.14 * math.sin(r * 9)) * (0.8 + 0.5 * (z - 0.1) / 0.13), 0) for r, s, z in row] for row in rows]
        for A, C in zip(grid, grid[1:]):
            for i in range(4):
                cloth.triangle(A[i], A[i + 1], C[i + 1]); cloth.triangle(A[i], C[i + 1], C[i])
    return [(wood, 0), (cloth, 1)]


def make_kit():
    dice = random.Random(12)
    barrels = Part()
    barrel(barrels, dice, (0, 0, 0)); barrel(barrels, dice, (0.66, 0, 0.12), 0.27, 0.70); barrel(barrels, dice, (0.30, 0, 0.60), 0.24, 0.58)
    write_glb(OUT / 'pieces.glb', [('wall', [(low_wall(dice), 0)]), ('fence', [(fence(dice), 0)]), ('barrels', [(barrels, 0)]), ('tub', flower_tub(dice)),
                                   ('bench', [(bench(dice), 0)]), ('signpost', [(signpost(dice), 0)]), ('sails', sails(dice))],
              [{'name': 'worn', 'pbrMetallicRoughness': {'metallicFactor': 0, 'roughnessFactor': 0.85}},
               {'name': 'plants', 'doubleSided': True, 'pbrMetallicRoughness': {'metallicFactor': 0, 'roughnessFactor': 0.9}}])


if __name__ == '__main__':
    make_grass()
    make_lamp()
    make_kit()
