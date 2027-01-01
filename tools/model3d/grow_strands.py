#!/usr/bin/env python3
"""grow_strands.py -- moss and hair of real strands for the models of the realistic look (docs/engine/34 section 9).

    python tools/model3d/grow_strands.py [mon_mossling_real]        (make_real_hero.py grows the hero's hair itself)

Changes assets/media/actors3d/<name>.glb: each strand is one thin triangle with the colour, the bones and the weights of the spot it stands
on, so it moves with the body. Run again after make_actors_3d.py made the model anew; a model that already has its strands is left alone.
"""
import io
import sys

import numpy as np
from PIL import Image, ImageFilter

from make_metal import GAME, Glb

KINDS = {5126: '<f4', 5125: '<u4', 5123: '<u2', 5121: 'u1'}
WIDE = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}


OLIVE = np.array([0.150, 0.175, 0.030], np.float32)   # the moss in a good light (linear)


def is_moss(colour, _place):
    r, g, b = colour[..., 0], colour[..., 1], colour[..., 2]
    return (g > r * 1.0) & (g > b * 1.25) & (g > 0.03)


def outward(p, n, rng, _tall):                       # moss: every way, a little hanging
    return n + rng.normal(0, 0.42, n.shape) + np.array([0, -0.18, 0])


def brighten(glb):
    """The moss's picture came out nearly black: its own light and dark round a real olive green."""
    number = glb.j['materials'][0]['pbrMetallicRoughness']['baseColorTexture']['index']
    a = np.asarray(glb.picture(number)).astype(np.float32) / 255
    moss = Image.fromarray((is_moss(a, None) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.5))
    moss = np.asarray(moss, np.float32)[..., None] / 255
    light = np.power(a, 2.2)
    own = light.mean(-1, keepdims=True)
    own = np.clip(own / np.median(own[moss > 0.9]), 0.15, 6) ** 0.45
    new = np.power(np.clip(light * (1 - moss) + OLIVE * own * moss, 0, 1), 1 / 2.2)
    data = io.BytesIO()
    Image.fromarray((new * 255).astype(np.uint8)).save(data, 'JPEG', quality=90)
    glb.views[glb.j['images'][glb.j['textures'][number]['source']]['bufferView']] = data.getvalue()


def grow(glb, strands, long, wide, where, way_of):
    """Strands on the spots `where`(colour, place) is true; way_of: which way each one points."""
    extras = glb.j['asset'].setdefault('extras', {})
    if extras.get('strands'):
        return 0
    at = glb.j['meshes'][0]['primitives'][0]

    def numbers(accessor):
        a = glb.j['accessors'][accessor]
        return np.frombuffer(glb.views[a['bufferView']], KINDS[a['componentType']], a['count'] * WIDE[a['type']], a.get('byteOffset', 0)).reshape(-1, WIDE[a['type']])
    have = {k: numbers(v) for k, v in at['attributes'].items()}
    tri = numbers(at['indices']).reshape(-1, 3).astype(np.int64)
    pos, nor, uv = have['POSITION'], have['NORMAL'], have['TEXCOORD_0']
    rng = np.random.default_rng(11)
    tall = np.ptp(pos[:, 1])
    area = np.linalg.norm(np.cross(pos[tri[:, 1]] - pos[tri[:, 0]], pos[tri[:, 2]] - pos[tri[:, 0]]), axis=1)

    picture = np.asarray(glb.picture(glb.j['materials'][0]['pbrMetallicRoughness']['baseColorTexture']['index'])).astype(np.float32) / 255
    pick = rng.choice(len(tri), strands * 4, p=area / area.sum())
    w = rng.dirichlet((1, 1, 1), len(pick)).astype(np.float32)

    def mix(a):
        return (a[tri[pick]] * w[..., None]).sum(1)
    spot = mix(uv)
    texel = picture[np.clip((spot[:, 1] % 1 * picture.shape[0]).astype(int), 0, picture.shape[0] - 1), np.clip((spot[:, 0] % 1 * picture.shape[1]).astype(int), 0, picture.shape[1] - 1)]
    chosen = np.flatnonzero(where(texel, mix(pos) / tall))[:strands]
    p, n, spot = mix(pos)[chosen], mix(nor)[chosen], spot[chosen]
    corner = tri[pick[chosen], w[chosen].argmax(1)]                # whose bones it has
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-6)
    way = way_of(p, n, rng, tall)
    way /= np.linalg.norm(way, axis=1, keepdims=True)
    side = np.cross(way, rng.normal(0, 1, n.shape))
    side /= np.maximum(np.linalg.norm(side, axis=1, keepdims=True), 1e-6)
    size = (rng.uniform(0.55, 1.3, len(chosen)) * tall)[:, None]
    foot = p - n * 0.002 * tall
    new = np.stack([foot - side * wide * size, foot + side * wide * size, foot + way * long * size], 1).reshape(-1, 3)
    # Lit as the surface it stands on, its tip a little more outward: a soft cover, not single straws
    lit = np.stack([n, n, n * 0.6 + way * 0.4], 1)
    lit = (lit / np.linalg.norm(lit, axis=2, keepdims=True)).reshape(-1, 3)
    add = {'POSITION': new, 'NORMAL': lit, 'TEXCOORD_0': np.repeat(spot, 3, 0)}
    for field, old in have.items():
        more = add[field] if field in add else np.repeat(old[corner], 3, 0)
        whole = np.concatenate([old, more.astype(old.dtype)])
        a = glb.j['accessors'][at['attributes'][field]]
        glb.views[a['bufferView']] = whole.tobytes()
        a['count'], a['byteOffset'] = len(whole), 0
        if 'min' in a:
            a['min'], a['max'] = whole.min(0).tolist(), whole.max(0).tolist()
    whole = np.concatenate([tri.reshape(-1), np.arange(len(new)) + len(pos)]).astype('<u4')
    a = glb.j['accessors'][at['indices']]
    glb.views[a['bufferView']] = whole.tobytes()
    a.update(count=len(whole), componentType=5125, byteOffset=0)
    extras['strands'] = len(chosen)
    return len(chosen)


if __name__ == '__main__':
    for who in sys.argv[1:] or ['mon_mossling_real']:
        path = GAME / (who + '.glb')
        model = Glb(path)
        if not model.j['asset'].get('extras', {}).get('strands'):
            brighten(model)
        print('%s: %d strands grown' % (who, grow(model, 26000, 0.026, 0.0026, is_moss, outward)))
        model.write(path)
