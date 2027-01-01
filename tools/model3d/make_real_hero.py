#!/usr/bin/env python3
"""make_real_hero.py -- the hero for the realistic look: the same body and the same blue clothes, in real materials (docs/engine/34 section 9).

    python tools/model3d/make_real_hero.py [hero_battle] [hero_walk]

Reads assets/media/actors3d/<name>.glb and writes <name>_real.glb: the same mesh, skeleton and colours; its cloth, linen and leather get
the weave and the grain of CC0 scans (polyhaven.com), folds and edges get their wear, and boots and hems the dust of the road; its hair gets strands (grow_strands.py).
Each part is found by its colour (the hair and the leather share one: the hair is what is high up).
"""
import io
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'stage3d'))
from make_lava_ground import noise  # noqa: E402
from grow_strands import grow  # noqa: E402
from make_metal import GAME, Glb  # noqa: E402
from match_colours import numbers, read_glb  # noqa: E402
from pack_surfaces import scan  # noqa: E402

SIDE = 2048
# scan, how many heights of the hero one picture of it covers, how deep its relief is, how much of its light and dark is kept,
# the colour's share of itself (below 1: paler dye), a tone over all, roughness least and most, how much dust sticks
PARTS = {
    'cloth': ('rough_linen', 0.32, 1.15, 0.9, 0.74, (0.80, 0.80, 0.84), (0.78, 0.97), 0.75),
    'linen': ('rough_linen', 0.28, 0.95, 0.7, 1.0, (0.50, 0.46, 0.39), (0.80, 0.97), 0.45),
    'leather': ('brown_leather', 0.24, 1.3, 1.0, 0.85, (1.0, 0.95, 0.90), (0.38, 0.72), 0.55),
    'trousers': ('denim_fabric_03', 0.20, 1.0, 0.8, 0.8, (1.10, 1.02, 0.92), (0.80, 0.97), 0.8),
}
DUST = np.array([0.115, 0.078, 0.055])   # linear


def soft(a, radius):
    return np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(radius)), np.float32) / 255


def step(a, low, high):
    t = np.clip((a - low) / (high - low), 0, 1)
    return t * t * (3 - 2 * t)


def over_layout(places, uv, triangles, side):
    """Where on the body each pixel of the layout is (its place in the model), with nan where nothing is, and pixels a height of 1 covers."""
    out = np.full((side, side, 3), np.nan, np.float32)
    at = uv * side - 0.5
    a, b, c = at[triangles[:, 0]], at[triangles[:, 1]], at[triangles[:, 2]]
    area = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (b[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0])
    real = np.linalg.norm(np.cross(places[triangles[:, 1]] - places[triangles[:, 0]], places[triangles[:, 2]] - places[triangles[:, 0]]), axis=1)
    for t in np.flatnonzero(np.abs(area) > 1e-6):
        p = np.stack([a[t], b[t], c[t]])
        x0, y0 = np.maximum(np.floor(p.min(0)).astype(int) - 1, 0)
        x1, y1 = np.minimum(np.ceil(p.max(0)).astype(int) + 2, side)
        if x0 >= x1 or y0 >= y1:
            continue
        x, y = np.meshgrid(np.arange(x0, x1), np.arange(y0, y1))
        v = ((x - p[0, 0]) * (p[2, 1] - p[0, 1]) - (y - p[0, 1]) * (p[2, 0] - p[0, 0])) / area[t]
        w = ((p[1, 0] - p[0, 0]) * (y - p[0, 1]) - (p[1, 1] - p[0, 1]) * (x - p[0, 0])) / area[t]
        inside = (v > -0.15) & (w > -0.15) & (v + w < 1.15)
        q = places[triangles[t]]
        out[y[inside], x[inside]] = q[0] + v[inside][:, None] * (q[1] - q[0]) + w[inside][:, None] * (q[2] - q[0])
    good = real > 1e-9
    return out, float(np.sqrt(np.median(np.abs(area[good]) / real[good])))


def folds(where, dense, rng):
    """Creases in the cloth, by the place on the body, so that they run on over the layout's cuts: 0..1, and their relief"""
    p = np.where(np.isnan(where), 0, where)
    lump = np.zeros(p.shape[:2], np.float32)
    bend = sum(np.sin(p @ rng.normal(0, 9, 3) + rng.uniform(0, 6.28)) for _ in range(5)) * 0.55
    for cells, tall in ((34, 1.0), (58, 0.6), (105, 0.32)):
        wave = sum(np.sin(p @ (rng.normal(0, 1, 3) * (0.8, 1.25, 0.8) * cells) + bend * 2.2 + rng.uniform(0, 6.28)) for _ in range(3)) / 1.9
        lump += tall * (1 - np.abs(wave)) ** 2                # sharp along the crease, flat between
    lump = soft(lump / 1.92, 1.2)
    across, down = np.gradient(lump, axis=1), np.gradient(lump, axis=0)
    jump = (np.abs(across) > 0.10) | (np.abs(down) > 0.10)    # over a cut in the layout there is no slope
    return lump, np.where(jump, 0, across) * dense * 0.011, np.where(jump, 0, down) * dense * 0.011


def is_hair(colour, place):
    return (place[..., 1] > 0.855) & (colour.max(-1) < 0.42) & (colour[..., 0] > colour[..., 2] * 1.25)


def combed(p, n, rng, tall):
    """Along each tuft to its tip: away from the middle of the head, as the surface runs"""
    out = p - np.array([0, 0.885 * tall, 0.0])
    along = out - (out * n).sum(1, keepdims=True) * n
    along /= np.maximum(np.linalg.norm(along, axis=1, keepdims=True), 1e-6)
    return along + 0.30 * n + rng.normal(0, 0.20, n.shape)


def parts_of(rgb, high):
    """Which pixels are cloth, linen, leather and trousers, 0..1, with soft borders"""
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    most, least = rgb.max(-1), rgb.min(-1)
    pale = (most - least) / np.maximum(most, 1e-3)
    out = {
        'cloth': (b > r * 1.35) & (b > g * 1.15) & (most > 0.15),
        'linen': (most > 0.55) & (pale < 0.20),
        'leather': (r > g * 1.28) & (r > b * 1.5) & (most < 0.62) & (most > 0.10) & (high < 0.845),
        'trousers': (most < 0.34) & (most > 0.07) & (pale < 0.42) & (high < 0.60) & (high > 0.08),
    }
    return {k: soft(v.astype(np.float32), 1.6) for k, v in out.items()}


def dress(name):
    glb = Glb(GAME / (name + '.glb'))
    g, binary = read_glb(GAME / (name + '.glb'))
    at = g['meshes'][0]['primitives'][0]
    places, uv = numbers(g, binary, at['attributes']['POSITION']), numbers(g, binary, at['attributes']['TEXCOORD_0'])
    where, dense = over_layout(places, uv, numbers(g, binary, at['indices']).reshape(-1, 3), SIDE)
    used = ~np.isnan(where[..., 1])
    high = np.where(used, where[..., 1], 0.5)
    material = glb.j['materials'][0]
    m = material['pbrMetallicRoughness']

    def picture(number):
        return np.asarray(glb.picture(number).convert('RGB').resize((SIDE, SIDE), Image.LANCZOS), np.float32) / 255
    rgb = picture(m['baseColorTexture']['index'])
    relief = picture(material['normalTexture']['index']) * 2 - 1
    metal = picture(m['metallicRoughnessTexture']['index'])[..., 2] if 'metallicRoughnessTexture' in m else np.zeros((SIDE, SIDE), np.float32)
    parts = parts_of(rgb, high)
    light = np.power(rgb, 2.2)
    rng = np.random.default_rng(7)
    stain = noise(rng, SIDE, 14, 5, 0.6)                       # worn in patches, not evenly
    fine = noise(rng, SIDE, 70, 4, 0.6)
    grey = rgb.mean(-1)
    edge = np.clip((grey - soft(grey, 5)) * 9, -1, 1)          # the painting's own folds and seams
    rough = np.full((SIDE, SIDE), 0.62, np.float32) + 0.1 * fine
    rough = np.where(high > 0.845, 0.74 + 0.10 * fine, rough)
    crease, slope_x, slope_y = folds(where, dense, rng)
    ease = {'cloth': 1.0, 'linen': 1.25, 'leather': 0.45, 'trousers': 1.0}
    low = 1 - step(high, 0.02, 0.40)                           # the dust of the road: most on the boots
    for part, (source, covers, deep, keep, own, tone, (least, most), dusty) in PARTS.items():
        mask = parts[part][..., None]
        side = max(64, int(round(dense * covers)))
        have = scan(source)
        tile = {k: np.asarray(have[k].convert('RGB').resize((side, side), Image.LANCZOS), np.float32) / 255 for k in ('c', 'n', 'arm')}
        n = SIDE // side + 1
        tile = {k: np.tile(v, (n, n, 1))[:SIDE, :SIDE] for k, v in tile.items()}
        weave = np.power(tile['c'].mean(-1), 2.2)
        weave = np.clip(weave / weave.mean(), 0.25, 2.2) ** keep
        mean = light.mean(-1, keepdims=True)
        dyed = (mean + (light - mean) * own) * np.array(tone, np.float32)
        dyed = dyed * (weave * (1 + 0.26 * stain + 0.12 * fine) * (1 + 0.30 * edge) * (1 - ease[part] * 0.42 * (crease - 0.35)))[..., None]
        worn = np.clip(edge, 0, 1) * step(stain, -0.2, 0.5)
        dyed += (worn * (0.05 if part == 'leather' else 0.03))[..., None] * np.array([1.0, 0.8, 0.6])
        dust = np.clip(dusty * (0.85 * low * step(stain + 0.6 * fine + 0.9 * low, 0.1, 1.1) + 0.28 * step(stain + 0.5 * fine, 0.35, 1.0)), 0, 1)[..., None]
        dyed = dyed * (1 - dust) + DUST * (0.6 + 0.5 * weave[..., None]) * dust
        light = light * (1 - mask) + dyed * mask
        grain = tile['n'] * 2 - 1
        relief[..., :2] += grain[..., :2] * deep * mask
        relief[..., 0] += slope_x * ease[part] * mask[..., 0]
        relief[..., 1] -= slope_y * ease[part] * mask[..., 0]     # (the picture's rows run down, the relief's green up)
        r = least + (most - least) * np.clip(tile['arm'][..., 1] * 0.6 + 0.3 + 0.25 * stain, 0, 1)
        rough = rough * (1 - mask[..., 0]) + np.maximum(r, dust[..., 0] * 0.9) * mask[..., 0]
    relief /= np.maximum(np.linalg.norm(relief, axis=-1, keepdims=True), 1e-4)
    colour = np.power(np.clip(light, 0, 1), 1 / 2.2)

    def put(number, a, quality):
        data = io.BytesIO()
        Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)).save(data, 'JPEG', quality=quality, optimize=True, subsampling=0)
        image = glb.j['images'][glb.j['textures'][number]['source']]
        image['mimeType'] = 'image/jpeg'
        glb.views[image['bufferView']] = data.getvalue()
    put(m['baseColorTexture']['index'], colour, 90)
    put(material['normalTexture']['index'], relief * 0.5 + 0.5, 90)
    look = Image.fromarray((np.clip(np.stack([np.ones_like(rough), rough, metal], -1), 0, 1) * 255).astype(np.uint8)).resize((1024, 1024), Image.LANCZOS)
    m['metallicRoughnessTexture'] = {'index': glb.put('metal', look, 90)}
    m['metallicFactor'] = m['roughnessFactor'] = 1.0
    out = GAME / (name + '_real.glb')
    hair = grow(glb, 9000 if name == 'hero_battle' else 3000, 0.030, 0.0011, is_hair, combed)
    glb.write(out)
    print('%s: %.1f MB, %d hairs; %s' % (out.name, out.stat().st_size / 1e6, hair, ', '.join('%s %.0f%%' % (k, 100 * v[used].mean()) for k, v in parts.items())))
    return colour


if __name__ == '__main__':
    for who in sys.argv[1:] or ('hero_battle', 'hero_walk'):
        dress(who)
