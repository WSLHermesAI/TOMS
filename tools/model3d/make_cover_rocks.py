"""make_cover_rocks.py -- the standing stones the hero hides behind (docs/gameplay/57_DODGE_GAMES.md): one rock each out of the battle
places' own scanned rocks (battle3d/moonlit_ruins), stood on end, 1 tall, its foot at the origin. The scans are open below, where they
lay on the ground: that side is closed here.

    python tools/model3d/make_cover_rocks.py        writes assets/media/actors3d/prop_cover_rock_<a, b, c>.glb
"""
import io
import json
import pathlib
import struct

import numpy as np
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[2]
FROM = ROOT / 'assets' / 'media' / 'battle3d' / 'moonlit_ruins' / 'rock_moss_set_01.glb'
TO = ROOT / 'assets' / 'media' / 'actors3d'
ROCKS = {'a': 'rock01', 'b': 'rock02', 'c': 'rock05'}
TEXTURE = 1024
SUNK = 0.06   # this share of it is under the ground, so no gap shows under its rounded end


def view(doc, rest, index):
    v = doc['bufferViews'][index]
    at = v.get('byteOffset', 0)
    return rest[at:at + v['byteLength']]


def floats(doc, rest, index, n):
    a = doc['accessors'][index]
    v = doc['bufferViews'][a['bufferView']]
    step, at = v.get('byteStride', 4 * n), v.get('byteOffset', 0) + a.get('byteOffset', 0)
    return [struct.unpack_from('<%df' % n, rest, at + i * step) for i in range(a['count'])]


def indices(doc, rest, index):
    a = doc['accessors'][index]
    kind, size = {5121: ('B', 1), 5123: ('H', 2), 5125: ('I', 4)}[a['componentType']]
    at = doc['bufferViews'][a['bufferView']].get('byteOffset', 0) + a.get('byteOffset', 0)
    return list(struct.unpack_from('<%d%s' % (a['count'], kind), rest, at))


def close(points, normals, uvs, tris):
    """The open side of a scan: from its edge inward in rings, bulging out a little, with the rock's own texture."""
    points, normals, uvs, tris = [np.array(x, dtype=float) for x in (points, normals, uvs, tris)]
    tris = tris.astype(int).reshape(-1, 3)
    _, weld = np.unique(np.round(points, 4), axis=0, return_inverse=True)
    weld = weld.ravel()
    at = {}
    for i, w in enumerate(weld):
        at.setdefault(w, i)
    edges = [(weld[t[a]], weld[t[b]]) for t in tris for a, b in ((0, 1), (1, 2), (2, 0))]
    used = set(edges)
    open_edges = [(a, b) for a, b in edges if (b, a) not in used and a != b]   # used one way only: the edge of a hole
    home = {w: w for e in open_edges for w in e}

    def root(w):
        while home[w] != w:
            w = home[w]
        return w
    for a, b in open_edges:
        home[root(a)] = root(b)
    middle_uv, steps = np.median(uvs, 0), 5
    rough = np.random.default_rng(5).random((steps + 1, len(at) + 1)) - 0.5
    for hole in {root(a) for a, _ in open_edges}:
        rim = [e for e in open_edges if root(e[0]) == hole]
        ring = points[[at[w] for w in sorted({w for e in rim for w in e})]]
        centre = ring.mean(0)
        out = sum(np.cross(points[at[b]] - centre, points[at[a]] - centre) for a, b in rim)
        if np.linalg.norm(out) < 1e-6:   # a seam, not a hole
            continue
        out = out / (np.linalg.norm(out) + 1e-9)
        across = np.linalg.norm(ring - centre, axis=1).max()
        side = np.cross(out, [0.3, 0.9, 0.2])
        side /= np.linalg.norm(side)
        up = np.cross(out, side)

        def place(w, k):
            s, p = k / steps, points[at[w]]
            q = p * (1 - s) + centre * s + out * across * (0.28 * (1 - (1 - s) ** 2) + (0.10 * rough[k][w] if 0 < k < steps else 0))
            n = (p - centre) / (np.linalg.norm(p - centre) + 1e-9) * (1 - s) * 0.8 + out
            return q, n / np.linalg.norm(n), middle_uv + np.array([(q - centre) @ side, (q - centre) @ up]) / across * 0.10
        new, new_tris, start, index = [], [], len(points), {}
        for a, b in rim:
            for k in range(steps):
                four = []
                for w, j in ((b, k), (a, k), (a, k + 1), (b, k + 1)):
                    if (w, j) not in index:
                        index[(w, j)] = start + len(new)
                        new.append(place(w, j))
                    four.append(index[(w, j)])
                new_tris += [[four[0], four[1], four[2]], [four[0], four[2], four[3]]]
        points, normals, uvs = [np.vstack([old, [x[i] for x in new]]) for i, old in enumerate((points, normals, uvs))]
        tris = np.vstack([tris, new_tris])
    return points.tolist(), normals.tolist(), uvs.tolist(), tris.ravel().tolist()


def main():
    raw = FROM.read_bytes()
    n = struct.unpack('<I', raw[12:16])[0]
    doc, rest = json.loads(raw[20:20 + n]), raw[28 + n:]
    pictures = []
    for image in doc['images']:
        picture = Image.open(io.BytesIO(view(doc, rest, image['bufferView']))).convert('RGB').resize((TEXTURE, TEXTURE), Image.LANCZOS)
        out = io.BytesIO()
        picture.save(out, 'JPEG', quality=88)
        pictures.append(out.getvalue())
    for letter, rock in ROCKS.items():
        node = next(x for x in doc['nodes'] if x.get('name', '').endswith(rock))
        prim = doc['meshes'][node['mesh']]['primitives'][0]
        raw_points = np.array(floats(doc, rest, prim['attributes']['POSITION'], 3))
        axes = np.linalg.svd(raw_points - raw_points.mean(0), full_matrices=False)[2]   # its longest, middle and thinnest way
        turn = np.array([axes[1], axes[0], np.cross(axes[1], axes[0])])   # the longest up, the thinnest toward the monster
        points = (raw_points @ turn.T).tolist()
        normals = (np.array(floats(doc, rest, prim['attributes']['NORMAL'], 3)) @ turn.T).tolist()
        uvs = floats(doc, rest, prim['attributes']['TEXCOORD_0'], 2)
        points, normals, uvs, tris = close(points, normals, uvs, indices(doc, rest, prim['indices']))
        low, high = [min(p[k] for p in points) for k in range(3)], [max(p[k] for p in points) for k in range(3)]
        size = 1 / ((high[1] - low[1]) * (1 - SUNK))
        foot = low[1] + (high[1] - low[1]) * SUNK
        points = [((p[0] - (low[0] + high[0]) / 2) * size, (p[1] - foot) * size, (p[2] - (low[2] + high[2]) / 2) * size) for p in points]
        blobs = [b''.join(struct.pack('<3f', *p) for p in points), b''.join(struct.pack('<3f', *p) for p in normals),
                 b''.join(struct.pack('<2f', *p) for p in uvs), struct.pack('<%dH' % len(tris), *tris)] + pictures
        views, data = [], b''
        for k, blob in enumerate(blobs):
            views.append({'buffer': 0, 'byteOffset': len(data), 'byteLength': len(blob), **({'target': 34963 if k == 3 else 34962} if k < 4 else {})})
            data += blob + b'\0' * (-len(blob) % 4)
        count = len(points)
        name = 'prop_cover_rock_' + letter
        out = {'asset': {'version': '2.0', 'generator': 'make_cover_rocks.py'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': name}],
               'meshes': [{'name': name, 'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1, 'TEXCOORD_0': 2}, 'indices': 3, 'material': 0}]}],
               'materials': [doc['materials'][prim['material']]], 'textures': doc['textures'], 'samplers': doc['samplers'],
               'images': [{'mimeType': 'image/jpeg', 'name': x['name'], 'bufferView': 4 + k} for k, x in enumerate(doc['images'])],
               'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': count, 'type': 'VEC3', 'min': [min(p[k] for p in points) for k in range(3)],
                              'max': [max(p[k] for p in points) for k in range(3)]},
                             {'bufferView': 1, 'componentType': 5126, 'count': count, 'type': 'VEC3'},
                             {'bufferView': 2, 'componentType': 5126, 'count': count, 'type': 'VEC2'},
                             {'bufferView': 3, 'componentType': 5123, 'count': len(tris), 'type': 'SCALAR'}],
               'bufferViews': views, 'buffers': [{'byteLength': len(data)}]}
        text = json.dumps(out, separators=(',', ':')).encode()
        text += b' ' * (-len(text) % 4)
        target = TO / (name + '.glb')
        target.write_bytes(struct.pack('<III', 0x46546C67, 2, 28 + len(text) + len(data)) + struct.pack('<II', len(text), 0x4E4F534A) + text +
                           struct.pack('<II', len(data), 0x004E4942) + data)
        print('%s: %.2f wide, %.2f deep for 1 tall, %d KB' % (target.name, (high[0] - low[0]) * size, (high[2] - low[2]) * size, target.stat().st_size // 1000))


if __name__ == '__main__':
    main()
