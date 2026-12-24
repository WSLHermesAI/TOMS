#!/usr/bin/env python3
"""pack_glb.py -- the web build's 3D fighters with smaller pictures (the owner, 2026-12-23, Q250; docs/engine/29_3D_HERO.md §8).

    python tools/web/pack_glb.py <glb folder> <out folder> [--quality 88] [--stamp <file>]

Each <glb folder>/*.glb is written to <out folder> with its pictures no larger than web_parts.json "pictures" says (by file
name, else "default") and saved as JPEG again; a picture that would not get smaller stays as it was. The shape, the bones and
the animations are not touched. The files in the repo stay the source: the desktop game and the editors never see these.

A file is made again when it, this tool or web_parts.json is newer; one whose source is gone is deleted. Needs Pillow.
"""
import argparse
import io
import json
import os
import struct
import sys

CONFIG = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'web_parts.json')


def read_glb(path):
    """(the JSON, the binary part) of a .glb."""
    d = open(path, 'rb').read()
    if d[:4] != b'glTF':
        raise ValueError('%s is not a .glb' % path)
    n = struct.unpack('<I', d[12:16])[0]
    g = json.loads(d[20:20 + n].decode('utf-8'))
    at = 20 + n
    return g, d[at + 8:at + 8 + struct.unpack('<I', d[at:at + 4])[0]] if at < len(d) else b''


def glb_bytes(g, binary):
    j = json.dumps(g, separators=(',', ':'), ensure_ascii=False).encode('utf-8')
    j += b' ' * (-len(j) % 4)
    binary += b'\0' * (-len(binary) % 4)
    body = struct.pack('<II', len(j), 0x4E4F534A) + j
    if binary:
        body += struct.pack('<II', len(binary), 0x004E4942) + binary
    return b'glTF' + struct.pack('<II', 2, 12 + len(body)) + body


def smaller(data, side, quality, is_data):
    """The picture at most `side` pixels, as JPEG; None when that is not smaller. is_data: a normal map (its colour is kept whole)."""
    from PIL import Image
    im = Image.open(io.BytesIO(data))
    if 'A' in im.getbands():
        return None   # (JPEG has no alpha)
    im = im.convert('RGB')
    if max(im.size) > side:
        k = side / max(im.size)
        im = im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS)
    out = io.BytesIO()
    im.save(out, 'JPEG', quality=quality, optimize=True, subsampling=0 if is_data else 2)
    return out.getvalue() if out.tell() < len(data) else None


def pack(g, binary, side, quality):
    """The same model with smaller pictures: every bufferView laid out again."""
    views = g.get('bufferViews', [])
    parts = [binary[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']] for v in views]
    tex = g.get('textures', [])
    normals = {tex[m['normalTexture']['index']].get('source') for m in g.get('materials', []) if 'normalTexture' in m}
    for i, img in enumerate(g.get('images', [])):
        if 'bufferView' not in img:
            continue
        new = smaller(parts[img['bufferView']], side, quality, i in normals)
        if new:
            parts[img['bufferView']] = new
            img['mimeType'] = 'image/jpeg'
    out = b''
    for v, p in zip(views, parts):
        out += b'\0' * (-len(out) % 4)
        v['byteOffset'], v['byteLength'] = len(out), len(p)
        out += p
    if g.get('buffers'):
        g['buffers'][0]['byteLength'] = len(out)
    return glb_bytes(g, out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('src')
    ap.add_argument('out')
    ap.add_argument('--quality', type=int, default=88)
    ap.add_argument('--stamp')
    a = ap.parse_args(argv)
    sizes = json.load(open(CONFIG, encoding='utf-8')).get('pictures', {})
    os.makedirs(a.out, exist_ok=True)
    names = sorted(n for n in os.listdir(a.src) if n.lower().endswith('.glb'))
    rules = max(os.path.getmtime(CONFIG), os.path.getmtime(os.path.abspath(__file__)))
    before = after = made = 0
    for n in names:
        src, dst = os.path.join(a.src, n), os.path.join(a.out, n)
        if not os.path.exists(dst) or os.path.getmtime(dst) < max(os.path.getmtime(src), rules):
            data = pack(*read_glb(src), sizes.get(n, sizes.get('default', 1024)), a.quality)
            with open(dst + '.tmp', 'wb') as f:
                f.write(data)
            os.replace(dst + '.tmp', dst)
            made += 1
        before += os.path.getsize(src)
        after += os.path.getsize(dst)
    for n in os.listdir(a.out):
        if n.endswith('.glb') and n not in names:
            os.remove(os.path.join(a.out, n))
    print('[pack_glb] %d files (%d made): %.2f MB -> %.2f MB' % (len(names), made, before / 1048576, after / 1048576))
    if a.stamp:
        with open(a.stamp, 'w') as f:
            f.write('%d\n' % len(names))
    return 0


if __name__ == '__main__':
    sys.exit(main())
