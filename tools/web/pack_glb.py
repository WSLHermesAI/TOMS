#!/usr/bin/env python3
"""pack_glb.py -- the web build's 3D models, packed (docs/engine/32_SMALLER_DOWNLOADS.md §6; the owner, 2026-12-25, Q270).

    python tools/web/pack_glb.py <media folder> <out folder> [--texturec <exe>] [--astc-cache <folder>] [--stamp <file>]

Every .glb web_parts.json "models" names is written to <out folder> at its own path, once for each quality of "quality":

    actors3d/x.glb              high, pictures as WebP (every device)
    actors3d/x.high-astc.glb    high, for a device with ASTC: only when a picture is smaller that way
    actors3d/x.full.glb         full (the PC's: "pictures" and "instead" do not count), only where it differs from high; WebP
    actors3d/x.small.glb        small, WebP
    actors3d/x.small-astc.glb   small, ASTC where it is smaller

A packed file is "TOMSG1", the unpacked size (8 bytes) and a zlib stream; src/core/engine/gltf/packed_model.cpp turns it back
into a plain .glb in memory. What makes it small: each list of numbers in the model is stored as the difference from the
number before, a byte column at a time; positions, normals, turns and weights are rounded first, far finer than a pixel
(BITS). The files in the repo stay the source: the desktop game and the editors never see these.

A file is made again when it, these tools or web_parts.json is newer; one whose source is gone is deleted. Needs Pillow, NumPy.
"""
import argparse
import fnmatch
import io
import json
import os
import struct
import sys
import zlib
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pictures  # noqa: E402
import shared_folder  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
CONFIG = os.path.join(HERE, 'web_parts.json')
ROOT = os.path.dirname(os.path.dirname(HERE))
MAGIC = b'TOMSG1'
COMPONENTS = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
WIDTH = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
# how finely the numbers are kept: a model is about 1 unit high, so 14 bits of its box are under a tenth of a millimetre
BITS = {'POSITION': 14, 'NORMAL': 8, 'TANGENT': 8, 'TEXCOORD_0': 13, 'TEXCOORD_1': 13, 'WEIGHTS_0': 8,
        'rotation': 14, 'translation': 14, 'scale': 14}
RAW, WHOLE, ROUNDED = 0, 1, 2   # a stream's kind (packed_model.cpp eStream)


def read_glb(path):
    """(the JSON, the binary part) of a .glb."""
    d = open(path, 'rb').read()
    if d[:4] != b'glTF':
        raise ValueError('%s is not a .glb' % path)
    n = struct.unpack('<I', d[12:16])[0]
    g = json.loads(d[20:20 + n].decode('utf-8'))
    at = 20 + n
    return g, d[at + 8:at + 8 + struct.unpack('<I', d[at:at + 4])[0]] if at < len(d) else b''


def columns(values, width):
    """Whole numbers (count x components) as differences from the row before, each column's bytes together."""
    import numpy as np
    bits = width * 8
    v = values.astype(np.int64)
    d = np.diff(v, axis=0, prepend=np.zeros((1, v.shape[1]), np.int64))
    d = (d + (1 << (bits - 1))) % (1 << bits) - (1 << (bits - 1))          # the shorter way round
    z = np.where(d >= 0, d * 2, -d * 2 - 1).astype(np.uint64)               # small either way -> small and positive
    return b''.join(((z[:, c] >> np.uint64(8 * b)) & np.uint64(255)).astype(np.uint8).tobytes()
                    for c in range(v.shape[1]) for b in range(width))


def stream(kind, comps, width, count, extra, body):
    return struct.pack('<BBBxII', kind, comps, width, count, len(body)) + extra + body


def pack_view(data, accessor, use):
    """One bufferView's bytes as a stream. use: what its accessor is for ('POSITION', 'rotation', ...), or None."""
    import numpy as np
    if accessor is None:
        return stream(RAW, 0, 0, 0, b'', data)
    comps, width, count = COMPONENTS[accessor['type']], WIDTH[accessor['componentType']], accessor['count']
    if accessor['componentType'] == 5126 and use in BITS:
        v = np.frombuffer(data, '<f4').reshape(count, comps).astype(np.float64)
        bits = BITS[use]
        lo, hi = v.min(0), v.max(0)
        if use == 'WEIGHTS_0':
            lo, hi = np.zeros(comps), np.ones(comps)      # 0 stays 0: a bone that does not pull a point does not start to
        step = (hi - lo) / ((1 << bits) - 1)
        q = np.rint((v - lo) / np.where(step > 0, step, 1)).astype(np.int64)
        w = 1 if bits <= 8 else 2
        extra = np.stack([lo, step], 1).astype('<f4').tobytes()
        return stream(ROUNDED, comps, w, count, extra, columns(q, w))
    v = np.frombuffer(data, {1: '<u1', 2: '<u2', 4: '<u4'}[width]).reshape(count, comps)
    return stream(WHOLE, comps, width, count, b'', columns(v, width))


def uses(g):
    """{bufferView: (its one accessor, what it is for)}; a view shared by several, or strided, is not in it."""
    what = {}
    for m in g.get('meshes', []):
        for p in m['primitives']:
            for name, i in p['attributes'].items():
                what[i] = name
    for a in g.get('animations', []):
        for c in a['channels']:
            what[a['samplers'][c['sampler']]['output']] = c['target']['path']
    seen, out = {}, {}
    for i, a in enumerate(g.get('accessors', [])):
        if 'bufferView' in a:
            seen.setdefault(a['bufferView'], []).append(i)
    for v, users in seen.items():
        a, view = g['accessors'][users[0]], g['bufferViews'][v]
        size = COMPONENTS.get(a['type'], 0) * WIDTH[a['componentType']] * a['count']
        if len(users) == 1 and not a.get('byteOffset') and 'byteStride' not in view and size and size == view['byteLength']:
            out[v] = (a, what.get(users[0]))
    return out


def shrink(image, side):
    from PIL import Image
    if max(image.size) <= side:
        return image
    k = side / max(image.size)
    return image.resize((max(1, round(image.width * k)), max(1, round(image.height * k))), Image.LANCZOS)


def largest(g, binary):
    """The longest side of a model's pictures, in pixels."""
    from PIL import Image
    out = 0
    for img in g.get('images', []):
        if 'bufferView' in img:
            v = g['bufferViews'][img['bufferView']]
            at = v.get('byteOffset', 0)
            out = max(out, *Image.open(io.BytesIO(binary[at:at + v['byteLength']])).size)
    return out


def pack(g, binary, side, quality, astc=None):
    """(the packed file, how many of its pictures are ASTC). side: the longest side of a picture; quality: web_parts.json "quality"."""
    from PIL import Image
    g = json.loads(json.dumps(g))
    views = g.get('bufferViews', [])
    parts = [binary[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']] for v in views]
    tex = g.get('textures', [])
    normals = {tex[m['normalTexture']['index']].get('source') for m in g.get('materials', []) if 'normalTexture' in m}
    used, astcs = uses(g), 0
    for i, img in enumerate(g.get('images', [])):
        if 'bufferView' not in img:
            continue
        im = Image.open(io.BytesIO(parts[img['bufferView']]))
        im = im.convert('RGBA' if 'A' in im.getbands() else 'RGB')
        bump = i in normals
        im = shrink(im, int(side * (quality.get('bump', 1) if bump else 1)))
        new, kind = pictures.webp(im, quality['bumpWebp' if bump else 'webp']), 'image/webp'
        if astc and not bump:   # (a bump map loses its shape in blocks this large, and is never smaller)
            got = astc.smaller(im, len(new), quality['astcDb'], mips=True)
            if got:
                new, kind, astcs = got[0], 'image/ktx', astcs + 1
        if len(new) < len(parts[img['bufferView']]):
            parts[img['bufferView']], img['mimeType'] = new, kind
    at, streams = 0, []
    for i, (v, p) in enumerate(zip(views, parts)):
        at += -at % 4
        v['byteOffset'], v['byteLength'] = at, len(p)
        at += len(p)
        streams.append(pack_view(p, *used.get(i, (None, None))))
    if g.get('buffers'):
        g['buffers'][0]['byteLength'] = at
    j = json.dumps(g, separators=(',', ':'), ensure_ascii=False).encode('utf-8')
    raw = struct.pack('<II', len(j), len(streams)) + j + b''.join(streams)
    return MAGIC + struct.pack('<Q', len(raw)) + zlib.compress(raw, 9), astcs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('src')
    ap.add_argument('out')
    ap.add_argument('--texturec')
    ap.add_argument('--astc-cache')
    ap.add_argument('--stamp')
    a = ap.parse_args(argv)
    with shared_folder.cOnlyOne(a.out):   # both web builds pack into one folder
        return pack_all(a)


def pack_all(a):
    cfg = json.load(open(CONFIG, encoding='utf-8'))
    sizes, qualities = cfg.get('pictures', {}), cfg['quality']
    astc = pictures.cPictures(a.texturec, a.astc_cache or os.path.join(a.out, '..', 'astc_models'))
    names = []
    for dp, _, fns in os.walk(a.src):
        for n in fns:
            rel = os.path.relpath(os.path.join(dp, n), a.src).replace(os.sep, '/')
            if any(fnmatch.fnmatch(rel, p) for p in cfg['models']) and not any(fnmatch.fnmatch(rel, p) for p in cfg.get('exclude', [])):
                names.append(rel)
    rules = max(os.path.getmtime(p) for p in (CONFIG, os.path.abspath(__file__), pictures.__file__))
    keep = set()

    def one(rel):
        src, base = os.path.join(a.src, rel), os.path.join(a.out, rel[:-4])
        if rel in cfg.get('instead', {}):   # a lighter model made for the web
            src = os.path.join(ROOT, cfg['instead'][rel])
        note = base + '.made'
        done = json.load(open(note)) if os.path.isfile(note) and os.path.getmtime(note) >= max(os.path.getmtime(src), rules) else None
        if done is None or (astc.texturec and not done['astc']):
            os.makedirs(os.path.dirname(base), exist_ok=True)
            g, binary = read_glb(src)
            side = sizes.get(os.path.basename(rel), sizes.get('default', 1024))
            files = {}
            for q, rule in qualities.items():
                if q == 'full':
                    if rel in cfg.get('instead', {}) or largest(g, binary) > side:
                        files['.full'], _ = pack(*read_glb(os.path.join(a.src, rel)), rule['side'], rule)
                    continue
                s = min(side, rule.get('side', side))
                files['' if q == 'high' else '.' + q], _ = pack(g, binary, s, rule)
                if astc.texturec:
                    data, n = pack(g, binary, s, rule, astc)
                    if n:
                        files['.%s-astc' % q] = data
            for tail, data in files.items():
                with open(base + tail + '.glb.tmp', 'wb') as f:
                    f.write(data)
                os.replace(base + tail + '.glb.tmp', base + tail + '.glb')   # (the other web build may be reading it)
            done = {'files': sorted(files), 'astc': bool(astc.texturec)}
            with open(note, 'w') as f:
                json.dump(done, f)
            done['new'] = True
        out = {t: os.path.getsize(base + t + '.glb') for t in done['files']}
        return rel, os.path.getsize(src), out, 'new' in done

    with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as pool:
        rows = list(pool.map(one, sorted(names)))
    for rel, _, out, _ in rows:
        keep |= {os.path.normcase(os.path.normpath(os.path.join(a.out, rel[:-4] + t))) for t in ['.made'] + [t + '.glb' for t in out]}
    for dp, _, fns in os.walk(a.out):
        for n in fns:
            p = os.path.join(dp, n)
            if n.endswith(('.glb', '.made')) and os.path.normcase(os.path.normpath(p)) not in keep:
                os.remove(p)
    mb = lambda n: n / 1048576   # noqa: E731
    total = {'full': 0, 'high': 0, 'high, ASTC': 0, 'small': 0, 'small, ASTC': 0}
    for _, _, o, _ in rows:
        for k, tails in (('full', ['.full', '']), ('high', ['']), ('high, ASTC', ['.high-astc', '']), ('small', ['.small', '']), ('small, ASTC', ['.small-astc', '.small', ''])):
            total[k] += next(o[t] for t in tails if t in o)
    print('[pack_glb] %d models (%d made): %.2f MB -> %s' % (len(rows), sum(r[3] for r in rows), mb(sum(r[1] for r in rows)),
                                                             '; '.join('%s %.2f MB' % (k, mb(v)) for k, v in total.items())))
    if a.stamp:
        with open(a.stamp, 'w') as f:
            f.write('%d\n' % len(names))
    return 0


if __name__ == '__main__':
    sys.exit(main())
