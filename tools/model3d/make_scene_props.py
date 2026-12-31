#!/usr/bin/env python3
"""make_scene_props.py -- small things the story's cinematics need (docs/gameplay/48_CINEMATIC_STORY.md, docs/engine/29_3D_HERO.md).

    python tools/model3d/make_scene_props.py

Made from curves here, no AI model and no Blender. Writes into assets/media/actors3d:
    weapon_bandit_knife.glb   the forest bandit's knife, held as every weapon is: the grip at the origin, the blade up
    prop_post.glb             a wooden post, 1 tall, its foot at the origin
    prop_cage.glb             the blacksmith's iron cage on F02, 1 tall, its front to +z; prop_cage_bent.glb: two of its front bars bent apart
    prop_rope_hang.glb        a rope from the ceiling, 1 tall, its low end at the origin
    prop_rope_baker.glb       a rope wound round the baker's chest and arms as they are in the clip "tied" (or "struggle"). It is made
                              round his real outline, so another person needs a line in ROPES; prints the "attach" of actors3d.json
"""
import json
import math
import struct
from pathlib import Path

import numpy as np

OUT = Path(__file__).resolve().parents[2] / 'assets' / 'media' / 'actors3d'
# a person: model, the clip, the bone that carries the rope, its turns (heights, in the model's own units over its height), the rope's thickness
ROPES = {'prop_rope_baker': {'model': 'folk_baker', 'clips': 'folk_clips', 'clip': 'tied', 'bone': 'bone_2', 'turns': (0.40, 0.435, 0.47, 0.505), 'thick': 0.0135},
         'prop_rope_innkeeper': {'model': 'folk_innkeeper', 'clips': 'folk_clips', 'clip': 'tied', 'bone': 'bone_2', 'turns': (0.40, 0.435, 0.47, 0.505), 'thick': 0.0125},
         'prop_rope_dwarf': {'model': 'folk_dwarf', 'clips': 'folk_clips', 'clip': 'tied', 'bone': 'bone_2', 'turns': (0.40, 0.44, 0.48), 'thick': 0.015}}


class Mesh:
    """Triangles with flat or smooth normals, by material."""
    def __init__(self):
        self.parts = {}

    def add(self, look, points, faces, smooth=False):
        points = np.asarray(points, float)
        tris = [(f[0], f[i], f[i + 1]) for f in faces for i in range(1, len(f) - 1)]
        flat = np.array([np.cross(points[b] - points[a], points[c] - points[a]) for a, b, c in tris])
        soft = np.zeros_like(points)
        for (a, b, c), n in zip(tris, flat):
            for k in (a, b, c):
                soft[k] += n
        pos, nor = self.parts.setdefault(look, ([], []))
        for t, n in zip(tris, flat):
            for k in t:
                v = soft[k] if smooth else n
                pos.append(points[k])
                nor.append(v / max(1e-9, np.linalg.norm(v)))

    def tube(self, look, path, radius, sides=8, closed=False, twist=0.0):
        path = np.asarray(path, float)
        n = len(path)
        pts, up = [], None
        for i in range(n):
            a, b = (path[i - 1], path[(i + 1) % n]) if closed else (path[max(0, i - 1)], path[min(n - 1, i + 1)])
            way = (b - a) / max(1e-9, np.linalg.norm(b - a))
            if up is None:
                up = np.array([0, 1, 0]) if abs(way[1]) < 0.9 else np.array([1, 0, 0])
            side = np.cross(way, up)
            side /= max(1e-9, np.linalg.norm(side))
            up = np.cross(side, way)
            for k in range(sides):
                t = 2 * math.pi * k / sides + twist * i
                r = (radius[i] if hasattr(radius, '__len__') else radius) * (1.0 if k % 2 or not twist else 0.8)   # (a twisted rope: ridges)
                pts.append(path[i] + (side * math.cos(t) + up * math.sin(t)) * r)
        faces = [(sides * i + k, sides * i + (k + 1) % sides, sides * ((i + 1) % n) + (k + 1) % sides, sides * ((i + 1) % n) + k) for i in range(n if closed else n - 1) for k in range(sides)]
        if not closed:
            faces += [tuple(range(sides))[::-1], tuple(range(sides * (n - 1), sides * n))]
        self.add(look, pts, faces, smooth=not twist and sides > 6)

    def write(self, path, looks, name):
        blob, views, access, prims, mats = b'', [], [], [], []
        for look, (pos, nor) in self.parts.items():
            colour, metal, rough = looks[look]
            mats.append({'name': look, 'doubleSided': True, 'pbrMetallicRoughness': {'baseColorFactor': [*colour, 1], 'metallicFactor': metal, 'roughnessFactor': rough}})
            at = []
            for data in (np.asarray(pos, '<f4'), np.asarray(nor, '<f4')):
                views.append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': data.nbytes, 'target': 34962})
                access.append({'bufferView': len(views) - 1, 'componentType': 5126, 'count': len(data), 'type': 'VEC3', 'min': [float(v) for v in data.min(0)], 'max': [float(v) for v in data.max(0)]})
                blob += data.tobytes()
                at.append(len(access) - 1)
            index = np.arange(len(pos), dtype='<u4')
            views.append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': index.nbytes, 'target': 34963})
            access.append({'bufferView': len(views) - 1, 'componentType': 5125, 'count': len(index), 'type': 'SCALAR'})
            blob += index.tobytes()
            prims.append({'attributes': {'POSITION': at[0], 'NORMAL': at[1]}, 'indices': len(access) - 1, 'material': len(mats) - 1})
        doc = {'asset': {'version': '2.0', 'generator': 'make_scene_props.py'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'name': name, 'mesh': 0}],
               'meshes': [{'name': name, 'primitives': prims}], 'materials': mats, 'accessors': access, 'bufferViews': views, 'buffers': [{'byteLength': len(blob)}]}
        text = json.dumps(doc, separators=(',', ':')).encode()
        text += b' ' * (-len(text) % 4)
        path.write_bytes(struct.pack('<III', 0x46546C67, 2, 28 + len(text) + len(blob)) + struct.pack('<II', len(text), 0x4E4F534A) + text + struct.pack('<II', len(blob), 0x004E4942) + blob)
        print(path.name, sum(len(p) for p, _ in self.parts.values()) // 3, 'triangles', path.stat().st_size, 'bytes')


# ---- a model and its clip, read as far as the rope needs them ----
class Glb:
    KIND = {5121: '<u1', 5123: '<u2', 5125: '<u4', 5126: '<f4'}

    def __init__(self, path):
        raw = path.read_bytes()
        n = struct.unpack('<I', raw[12:16])[0]
        self.doc, self.blob = json.loads(raw[20:20 + n]), raw[28 + n:]

    def read(self, i):
        a = self.doc['accessors'][i]
        v = self.doc['bufferViews'][a['bufferView']]
        wide = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
        kind = np.dtype(self.KIND[a['componentType']])
        at, step = v.get('byteOffset', 0) + a.get('byteOffset', 0), v.get('byteStride', wide * kind.itemsize)
        return np.array([np.frombuffer(self.blob, kind, wide, at + step * k) for k in range(a['count'])])


def turned(q):
    x, y, z, w = q / np.linalg.norm(q)
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def posed(model, clips, clip):
    """The model's points at the clip's start, and each node's place."""
    local = {n.get('name'): [np.array(n.get('translation', (0, 0, 0)), float), np.array(n.get('rotation', (0, 0, 0, 1)), float), np.array(n.get('scale', (1, 1, 1)), float)] for n in model.doc['nodes']}
    move = next(a for a in clips.doc['animations'] if a['name'] == clip)
    for c in move['channels']:
        name = clips.doc['nodes'][c['target']['node']].get('name')
        slot = {'translation': 0, 'rotation': 1, 'scale': 2}.get(c['target']['path'])
        if name in local and slot is not None and (slot == 1 or name == 'bone_0'):   # (the program takes turns, and the hips' place)
            local[name][slot] = clips.read(move['samplers'][c['sampler']]['output'])[0].astype(float)
    world, nodes = {}, model.doc['nodes']
    up = {k: i for i, n in enumerate(nodes) for k in n.get('children', [])}

    def place(i):
        if i not in world:
            t, q, s = local[nodes[i].get('name')]
            m = np.eye(4)
            m[:3, :3], m[:3, 3] = turned(q) * s, t
            world[i] = place(up[i]) @ m if i in up else m
        return world[i]
    skinned = next(n for n in nodes if 'skin' in n and 'mesh' in n)
    skin = model.doc['skins'][skinned['skin']]
    bind = model.read(skin['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1)
    joint = np.array([place(j) @ b for j, b in zip(skin['joints'], bind)])
    out = []
    for p in model.doc['meshes'][skinned['mesh']]['primitives']:
        a = p['attributes']
        pts, j, w = model.read(a['POSITION']), model.read(a['JOINTS_0']).astype(int), model.read(a['WEIGHTS_0']).astype(float)
        if w.max() > 1.5:
            w /= w.sum(1, keepdims=True)
        out.append(np.einsum('nk,nkij,nj->ni', w, joint[j], np.c_[pts, np.ones(len(pts))])[:, :3])
    return np.concatenate(out), {n.get('name'): place(i) for i, n in enumerate(nodes)}


def outline(points, out):
    """Round these points, seen from above: their hull, `out` farther, in even steps."""
    pts = sorted(map(tuple, points))
    hull = []
    for side in (pts, pts[::-1]):
        part = []
        for p in side:
            while len(part) > 1 and (part[-1][0] - part[-2][0]) * (p[1] - part[-2][1]) - (part[-1][1] - part[-2][1]) * (p[0] - part[-2][0]) <= 0:
                part.pop()
            part.append(p)
        hull += part[:-1]
    hull = np.array(hull)
    mid = (hull.min(0) + hull.max(0)) / 2
    ring = []
    for k in range(40):   # how far the hull reaches each way
        a = 2 * math.pi * k / 40
        way = np.array([math.cos(a), math.sin(a)])
        best = 0.0
        for p, q in zip(hull, np.roll(hull, -1, 0)):
            m = np.array([way, p - q]).T
            if abs(np.linalg.det(m)) > 1e-12:
                r, s = np.linalg.solve(m, p - mid)
                if r > 0 and -1e-6 <= s <= 1 + 1e-6:
                    best = max(best, r)
        ring.append(mid + way * (best + out))
    return np.array(ring)


def rope(name, r):
    model = Glb(OUT / (r['model'] + '.glb'))
    pts, places = posed(model, Glb(OUT / (r['clips'] + '.glb')), r['clip'])
    tall = pts[:, 1].max()
    mesh, thick = Mesh(), r['thick'] * tall
    for i, h in enumerate(r['turns']):
        near = pts[np.abs(pts[:, 1] - h * tall) < 0.02 * tall]
        ring = outline(near[:, [0, 2]], thick * 0.55)
        lean = 0.012 * tall * (1 if i % 2 else -1)   # each turn a little aslant, as a hand winds it
        path = [(x, h * tall + lean * math.cos(2 * math.pi * k / len(ring) + i), z) for k, (x, z) in enumerate(ring)]
        path = [np.array(a) * (1 - t) + np.array(b) * t for a, b in zip(path, path[1:] + path[:1]) for t in (0,)]
        mesh.tube('rope', path, thick, 6, True, 0.5)
        if i == 1:
            front = max(path, key=lambda p: p[2] - abs(p[0]) * 0.5)
    for sx in (-1, 1):   # the knot and its two ends
        mesh.tube('rope', [front + np.array([0, 0, thick]) + np.array([sx * 0.9 * k, -0.35 * k * k, 0.25 * math.sin(k)]) * thick for k in np.linspace(0, 3.4, 6)], thick * 0.8, 6, False, 0.5)
    knot = [front + np.array([math.cos(a) * 1.3, math.sin(a) * 1.1, 1.0]) * thick for a in np.linspace(0, 2 * math.pi, 9)[:-1]]
    mesh.tube('rope', knot, thick, 6, True, 0.5)
    mesh.write(OUT / (name + '.glb'), {'rope': ((0.62, 0.45, 0.24), 0.0, 0.9)}, name)
    # carried by the bone, upright as it was made: the bone's place undone (actor3d.cpp f_AttachMatrix: at, then turns about z, y, x)
    m = places[r['bone']]
    turn = m[:3, :3] / np.linalg.norm(m[:3, :3], axis=0)
    back = turn.T
    at = -back @ m[:3, 3]
    x, y, z = math.atan2(back[2, 1], back[2, 2]), math.asin(max(-1, min(1, -back[2, 0]))), math.atan2(back[1, 0], back[0, 0])
    print('  "attach":', json.dumps([{'name': 'rope', 'model': 'actors3d/%s.glb' % name, 'bone': r['bone'], 'at': [round(float(v), 4) for v in at], 'turn': [round(math.degrees(v), 2) for v in (x, y, z)]}]))


def knife():
    mesh = Mesh()
    rows = []
    for k in range(13):   # the blade: a straight back, a belly, the point up
        t = k / 12
        z = 0.055 + 0.30 * t
        s = -0.026 + 0.018 * t ** 3
        e = 0.030 + 0.012 * math.sin(math.pi * min(1, t * 1.05)) - 0.062 * max(0, (t - 0.55) / 0.45) ** 1.8
        e = max(e, s + 0.001)
        half = 0.0085 * (1 - 0.6 * t)
        rows += [(0, z, s), (half, z, s + 0.35 * (e - s)), (0, z, e), (-half, z, s + 0.35 * (e - s))]
    faces = [(4 * k + c, 4 * k + (c + 1) % 4, 4 * k + 4 + (c + 1) % 4, 4 * k + 4 + c) for k in range(12) for c in range(4)]
    mesh.add('steel', rows, faces + [(0, 1, 2, 3)])
    mesh.tube('brass', [(0, 0.05, -0.062), (0, 0.044, -0.03), (0, 0.044, 0.03), (0, 0.05, 0.062)], [0.009, 0.013, 0.013, 0.009], 8)
    mesh.tube('leather', [(0, -0.075, 0), (0, -0.03, 0), (0, 0.01, 0), (0, 0.045, 0)], [0.018, 0.0155, 0.0165, 0.015], 8)
    mesh.tube('brass', [(0, -0.10, 0), (0, -0.092, 0), (0, -0.075, 0)], [0.012, 0.021, 0.019], 8)
    mesh.write(OUT / 'weapon_bandit_knife.glb', {'steel': ((0.72, 0.76, 0.80), 0.35, 0.28), 'brass': ((0.62, 0.44, 0.18), 0.5, 0.4), 'leather': ((0.20, 0.10, 0.06), 0.0, 0.85)}, 'bandit_knife')


def post():
    mesh, rng = Mesh(), np.random.default_rng(3)
    sides, rows = 9, []
    levels = [(-0.03, 1.12), (0.02, 1.08), (0.25, 1.0), (0.5, 0.97), (0.78, 1.0), (0.95, 0.96), (1.0, 0.82)]
    rough = rng.uniform(0.92, 1.08, sides)
    for h, r in levels:
        for k in range(sides):
            a = 2 * math.pi * k / sides + 0.15 * h
            rows.append((0.052 * r * rough[k] * math.cos(a), h + (rng.uniform(-0.008, 0.008) if h == 1.0 else 0), 0.052 * r * rough[k] * math.sin(a)))
    n = len(levels)
    mesh.add('wood', rows, [(sides * i + k, sides * i + (k + 1) % sides, sides * (i + 1) + (k + 1) % sides, sides * (i + 1) + k) for i in range(n - 1) for k in range(sides)])
    mesh.add('cut', rows[-sides:], [tuple(range(sides))[::-1]])
    mesh.write(OUT / 'prop_post.glb', {'wood': ((0.23, 0.14, 0.085), 0.0, 0.95), 'cut': ((0.50, 0.35, 0.20), 0.0, 0.9)}, 'post')


def hanging():
    mesh = Mesh()
    mesh.tube('rope', [(0.004 * math.sin(9 * t), t, 0.004 * math.cos(7 * t)) for t in np.linspace(0, 1, 40)], 0.011, 6, False, 0.5)
    for h in (0.0, 0.02, 0.04):   # the loops round what hangs in it
        mesh.tube('rope', [(0.035 * math.cos(a), h, 0.035 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 13)[:-1]], 0.010, 6, True, 0.5)
    mesh.write(OUT / 'prop_rope_hang.glb', {'rope': ((0.30, 0.38, 0.16), 0.0, 0.9)}, 'rope_hang')


def cage(name, bent):
    """Bars between a plate and a roof, bands round them, a lock at the front; bent: the two bars in the middle of the front pushed apart."""
    mesh, half, each = Mesh(), 0.31, 6
    def slab(low, high, wide):
        c = [(sx * wide, y, sz * wide) for y in (low, high) for sx, sz in ((-1, -1), (-1, 1), (1, 1), (1, -1))]
        mesh.add('plate', c, [(3, 2, 1, 0), (4, 5, 6, 7)] + [(k, (k + 1) % 4, 4 + (k + 1) % 4, 4 + k) for k in range(4)])
    slab(0.0, 0.03, half + 0.035)
    slab(0.95, 0.985, half + 0.035)
    ring = [(0.05 * math.cos(a), 1.01 + 0.05 * math.sin(a), 0) for a in np.linspace(0, 2 * math.pi, 13)[:-1]]
    mesh.tube('iron', ring, 0.011, 6, True)
    for side in range(4):
        turn = np.array([[math.cos(side * math.pi / 2), 0, math.sin(side * math.pi / 2)], [0, 1, 0], [-math.sin(side * math.pi / 2), 0, math.cos(side * math.pi / 2)]])
        for k in range(each):
            x = -half + 2 * half * k / each
            push = 0.0
            if bent and side == 0 and k in (2, 3, 4):
                push = {2: -0.115, 3: 0.075, 4: 0.055}[k]
            path = [turn @ np.array([x + push * math.sin(math.pi * t) ** 1.4, 0.02 + 0.94 * t, half + abs(push) * 0.35 * math.sin(math.pi * t)]) for t in np.linspace(0, 1, 13 if push else 5)]
            mesh.tube('iron', path, 0.0105, 7)
        for h in (0.16, 0.80):   # the bands: open at the front once it is bent
            for a, b in (((-half, -0.17), (0.17, half)) if bent and side == 0 else ((-half, half),)):
                mesh.tube('band', [turn @ np.array([x, h, half]) for x in (a, b)], 0.015, 6)
    if not bent:
        c = [(x, y, z) for z in (half + 0.012, half + 0.05) for x, y in ((0.06, 0.40), (0.15, 0.40), (0.15, 0.51), (0.06, 0.51))]
        mesh.add('brass', c, [(4, 5, 6, 7), (3, 2, 1, 0)] + [(k, (k + 1) % 4, 4 + (k + 1) % 4, 4 + k) for k in range(4)])
        mesh.tube('iron', [(0.075, 0.51, half + 0.03), (0.08, 0.55, half + 0.03), (0.105, 0.57, half + 0.03), (0.13, 0.55, half + 0.03), (0.135, 0.51, half + 0.03)], 0.009, 6)
        mesh.add('hole', [(0.096, 0.43, half + 0.052), (0.114, 0.43, half + 0.052), (0.110, 0.475, half + 0.052), (0.100, 0.475, half + 0.052)], [(0, 1, 2, 3)])
    mesh.write(OUT / (name + '.glb'), {'iron': ((0.095, 0.085, 0.080), 0.55, 0.62), 'band': ((0.085, 0.060, 0.045), 0.45, 0.8), 'plate': ((0.16, 0.13, 0.11), 0.5, 0.8),
                                       'brass': ((0.55, 0.38, 0.14), 0.7, 0.4), 'hole': ((0.02, 0.02, 0.02), 0.0, 1.0)}, name)


if __name__ == '__main__':
    knife()
    post()
    hanging()
    cage('prop_cage', False)
    cage('prop_cage_bent', True)
    for l_strName, l_mapR in ROPES.items():
        rope(l_strName, l_mapR)
