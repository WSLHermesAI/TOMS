#!/usr/bin/env python3
"""match_colours.py -- gives a monster's 3D model the colours of its painting (docs/engine/31_LOW_POLY_MONSTERS.md §4).

    python tools/model3d/match_colours.py [capling] [mittenpip] [bonekit]        (all of them without a name)

The AI that makes the model changes the hues: a golden mushroom came out red-orange. The light copy (mon_<name>_800.glb, still in the
painting's pose) is drawn from the front over its painting (<name>_1.png); each main colour of the model is compared with what the
painting has at the same places, and the model's colour picture is moved by the difference. Only the colour picture of
assets/media/actors3d/mon_<name>.glb changes, and it is always made from the light copy's, so running it twice changes nothing more.
make_actors_3d.py runs it by itself for the monsters. Needs numpy and Pillow.
"""
import io
import json
import struct
import sys
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

import paint_face
from monster_designs import CONCEPTS, DESIGNS

ROOT = Path(__file__).resolve().parents[2]
MODELS = ROOT / 'Build/art_out/models'
PICTURES = ROOT / 'Build/art_out/bosses'
ACTORS = ROOT / 'assets/media/actors3d'
NAMES = ('capling', 'mittenpip', 'bonekit', *DESIGNS, *CONCEPTS)
HEIGHT = 420      # pixels: the drawing compared with the painting
COLOURS = 14      # the model's main colours
SMALL = 0.02      # a colour of less than this share of the figure keeps its place
DARK = 22         # and so does one darker than this (L of Lab)
MOST = 45         # no colour moves farther
QUALITY = 92

WHITE = np.array([0.95047, 1.0, 1.08883])
TO_XYZ = np.array([[0.4124564, 0.3575761, 0.1804375], [0.2126729, 0.7151522, 0.0721750], [0.0193339, 0.1191920, 0.9503041]])


def to_lab(rgb):
    c = np.asarray(rgb, float) / 255
    c = np.where(c > 0.04045, ((c + 0.055) / 1.055) ** 2.4, c / 12.92) @ TO_XYZ.T / WHITE
    f = np.where(c > 0.008856, np.cbrt(np.maximum(c, 0)), 7.787 * c + 16 / 116)
    return np.stack([116 * f[..., 1] - 16, 500 * (f[..., 0] - f[..., 1]), 200 * (f[..., 1] - f[..., 2])], -1)


def to_rgb(lab):
    y = (lab[..., 0] + 16) / 116
    f = np.stack([y + lab[..., 1] / 500, y, y - lab[..., 2] / 200], -1)
    c = np.where(f > 0.206893, f ** 3, (f - 16 / 116) / 7.787) * WHITE @ np.linalg.inv(TO_XYZ).T
    c = np.where(c > 0.0031308, 1.055 * np.maximum(c, 0) ** (1 / 2.4) - 0.055, 12.92 * c)
    return (np.clip(c, 0, 1) * 255 + 0.5).astype(np.uint8)


def read_glb(path):
    d = Path(path).read_bytes()
    n = struct.unpack('<I', d[12:16])[0]
    return json.loads(d[20:20 + n]), d[28 + n:]


def part(g, binary, view):
    v = g['bufferViews'][view]
    return binary[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']]


def colour_view(g):
    """The bufferView and the image of the model's colour picture."""
    texture = g['materials'][0]['pbrMetallicRoughness']['baseColorTexture']['index']
    image = g['images'][g['textures'][texture]['source']]
    return image['bufferView'], image


def numbers(g, binary, at):
    a = g['accessors'][at]
    kind = {5126: '<f4', 5125: '<u4', 5123: '<u2', 5121: 'u1'}[a['componentType']]
    wide = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3}[a['type']]
    return np.frombuffer(part(g, binary, a['bufferView']), kind, a['count'] * wide, a.get('byteOffset', 0)).reshape(-1, wide)


def from_front(g, binary, picture, tall=HEIGHT):
    """The model from the front, only its colours: the image and where the model is."""
    p = g['meshes'][0]['primitives'][0]
    at, uv = numbers(g, binary, p['attributes']['POSITION']), numbers(g, binary, p['attributes']['TEXCOORD_0'])
    low, high = at.min(0), at.max(0)
    scale = (tall - 1) / (high[1] - low[1])
    x, y = (at[:, 0] - low[0]) * scale, (high[1] - at[:, 1]) * scale
    width = int(x.max()) + 1
    depth, image, there = np.full((tall, width), -1e9), np.zeros((tall, width, 3), np.uint8), np.zeros((tall, width), bool)
    side_v, side_u = picture.shape[:2]
    for a, b, c in numbers(g, binary, p['indices']).reshape(-1, 3):
        area = (y[b] - y[c]) * (x[a] - x[c]) + (x[c] - x[b]) * (y[a] - y[c])
        if abs(area) < 1e-6:
            continue
        yy, xx = np.mgrid[int(min(y[a], y[b], y[c])):min(tall, int(max(y[a], y[b], y[c])) + 2), int(min(x[a], x[b], x[c])):min(width, int(max(x[a], x[b], x[c])) + 2)]
        wa = ((y[b] - y[c]) * (xx - x[c]) + (x[c] - x[b]) * (yy - y[c])) / area
        wb = ((y[c] - y[a]) * (xx - x[c]) + (x[a] - x[c]) * (yy - y[c])) / area
        wc = 1 - wa - wb
        z = wa * at[a, 2] + wb * at[b, 2] + wc * at[c, 2]
        on = (wa >= 0) & (wb >= 0) & (wc >= 0) & (z > depth[yy, xx])
        t = wa[on][:, None] * uv[a] + wb[on][:, None] * uv[b] + wc[on][:, None] * uv[c]
        py, px = yy[on], xx[on]
        depth[py, px], there[py, px] = z[on], True
        image[py, px] = picture[np.minimum((t[:, 1] % 1 * side_v).astype(int), side_v - 1), np.minimum((t[:, 0] % 1 * side_u).astype(int), side_u - 1)]
    return image, there


def painting(path, size):
    """The painting cut to its figure and made as big as the drawing; and where its white background is not."""
    im = Image.open(path).convert('RGB')
    ys, xs = np.where(np.asarray(im).min(2) < 225)
    box = [int(v) for v in (*np.percentile(xs, [0.05, 99.95]), *np.percentile(ys, [0.05, 99.95]))]
    out = np.asarray(im.crop((box[0], box[2], box[1] + 1, box[3] + 1)).resize(size, Image.LANCZOS))
    white = (out.min(2) >= 250).astype(np.uint8)   # its background; but a small white place inside the figure is a white eye or the light in one
    _, spots, sizes, _ = cv2.connectedComponentsWithStats(white)
    edge = np.unique(np.r_[spots[0], spots[-1], spots[:, 0], spots[:, -1]])
    inside = sizes[:, 4] < 0.015 * white.size
    inside[edge] = False
    return out, (white == 0) | inside[spots]


def main_colours(lab, count):
    """The k-means middles of the colours, always the same ones."""
    middles = [lab.mean(0)]
    for _ in range(count - 1):   # the first ones: each the farthest from those before
        middles.append(lab[np.argmax(np.min([((lab - m) ** 2).sum(1) for m in middles], 0))])
    middles = np.array(middles)
    for _ in range(30):
        near = np.argmin(((lab[:, None] - middles) ** 2).sum(2), 1)
        middles = np.array([lab[near == i].mean(0) if (near == i).any() else m for i, m in enumerate(middles)])
    return middles, near


def match(name, target=None):
    target = Path(target or ACTORS / ('mon_%s.glb' % name))
    g, binary = read_glb(MODELS / ('mon_%s_800.glb' % name))
    source = np.asarray(Image.open(io.BytesIO(part(g, binary, colour_view(g)[0]))).convert('RGB'))
    drawn, there = from_front(g, binary, source)
    painted, figure = painting(PICTURES / (name + '_1.png'), (drawn.shape[1], drawn.shape[0]))
    use = there & figure
    ours, theirs = to_lab(drawn[use]), to_lab(painted[use])
    middles, near = main_colours(ours, COLOURS)
    dark = np.median(theirs[:, 0]) < 2 * DARK   # a black bat: there the dark is its skin, not only its eyes
    keys, moves = [], []
    for i, m in enumerate(middles):
        mine, other = ours[near == i], theirs[near == i]
        if len(mine) < SMALL * len(ours) or (m[0] < DARK and not dark):   # an eye, its light, a line: they never lie over the painting's; as they are
            keys.append(m)
            moves.append(np.zeros(3))
            continue
        # The two never lie quite over each other: of the painting's colours there, the nearest half counts
        off = np.linalg.norm((other - m) * [0.6, 1, 1], axis=1)
        other = other[off <= np.median(off)]
        move = np.median(other, 0) - np.median(mine, 0)
        spread = np.linalg.norm(np.median(np.abs(other - np.median(other, 0)), 0))
        trust = min(1.0, 9.0 / max(1.0, spread), MOST / max(1.0, np.linalg.norm(move)))
        keys.append(m)
        moves.append(move * trust)
        print('MATCH %s: %s %5.1f%% -> %s' % (name, to_rgb(m[None])[0], 100 * len(mine) / len(ours), to_rgb((m + move * trust)[None])[0]))
    keys, moves = np.array(keys), np.array(moves)
    lab = to_lab(source).reshape(-1, 3)
    far = ((lab[:, None] - keys) ** 2).sum(2)
    weight = np.exp(-(far - far.min(1, keepdims=True)) / (2 * 11.0 ** 2))
    moved = lab + (weight @ moves) / weight.sum(1, keepdims=True) * np.exp(-far.min(1, keepdims=True) / (2 * 40.0 ** 2))
    result = to_rgb(moved).reshape(source.shape)
    head = MODELS / ('mon_%s_head.json' % name)   # where its head begins (person_blender.py)
    if head.is_file():
        drawn, there = from_front(g, binary, result, paint_face.HEIGHT)
        painted, figure = painting(PICTURES / (name + '_1.png'), (drawn.shape[1], drawn.shape[0]))
        p = g['meshes'][0]['primitives'][0]
        result = paint_face.paint_face(name, result, numbers(g, binary, p['attributes']['POSITION']), numbers(g, binary, p['attributes']['TEXCOORD_0']),
                                       numbers(g, binary, p['indices']).reshape(-1, 3).astype(int), drawn, there, painted, figure, json.loads(head.read_text()))

    g, binary = read_glb(target)
    view, image = colour_view(g)
    out = io.BytesIO()
    Image.fromarray(result).save(out, 'JPEG', quality=QUALITY, optimize=True, subsampling=0)
    parts = [out.getvalue() if i == view else part(g, binary, i) for i in range(len(g['bufferViews']))]
    image['mimeType'] = 'image/jpeg'
    body = b''
    for v, p in zip(g['bufferViews'], parts):
        body += b'\0' * (-len(body) % 4)
        v['byteOffset'], v['byteLength'] = len(body), len(p)
        body += p
    body += b'\0' * (-len(body) % 4)
    g['buffers'][0]['byteLength'] = len(body)
    text = json.dumps(g, separators=(',', ':')).encode('utf-8')
    text += b' ' * (-len(text) % 4)
    target.write_bytes(struct.pack('<4sII', b'glTF', 2, 28 + len(text) + len(body)) + struct.pack('<II', len(text), 0x4E4F534A) + text
                       + struct.pack('<II', len(body), 0x004E4942) + body)


if __name__ == '__main__':
    for one in sys.argv[1:] or NAMES:
        match(one)
