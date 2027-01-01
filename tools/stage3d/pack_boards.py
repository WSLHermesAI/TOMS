#!/usr/bin/env python3
"""pack_boards.py -- the picture the realistic floors' boards are cut from (docs/engine/34_REALISTIC_ART.md §8.6).

    python tools/stage3d/pack_boards.py [--preview <folder>]

assets/media/stage3d/looks/real/boards_{c,n,r}.ktx: 16 single boards one under the other, each the whole picture long (1.7 m) and 256 pixels
high, cut between the gaps of CC0 scans from polyhaven.com. The last MOSSY are overgrown ones (stage3d.json "boards" "mossy"). Each is
worked over as old wood looks: dark down in its cracks, its long edges worn, chipped and dirty, its bumps a little deeper than scanned.
_r: red the shade in the cracks, green roughness, blue height.
"""
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

import bc7
from pack_surfaces import OUT, grey, scan

LONG, HIGH = 2048, 256
# scan, turned a quarter (its grain runs upright), where each board starts in it and how high it is (pixels of 2048)
CUTS = (('rough_wood', True, ((20, 270), (300, 290), (620, 280), (960, 270), (1240, 280), (1560, 290), (1760, 270))),
        ('brown_planks_09', False, ((138, 290), (444, 244), (702, 282), (1006, 290))),
        ('brown_planks_08', False, ((372, 212), (608, 230), (880, 250))))
MOSS = (('rough_wood', 500, 280), ('rough_wood', 1100, 280))   # the wood under it
MOSSY = len(MOSS)
TONE = np.array([0.150, 0.091, 0.055])   # the middle colour of them all, linear: old brown wood
CONTRAST, BUMPS = 1.45, 1.7


def noise(rng, h, w, cells_y, cells_x):
    a = Image.fromarray((rng.random((cells_y, cells_x)) * 255).astype(np.uint8))
    return np.asarray(a.resize((w, h), Image.BICUBIC)).astype(np.float32) / 255


def maps_of(name, turned):
    have = scan(name)
    c = np.asarray(have['c'].convert('RGB')).astype(np.float32) / 255
    n = np.asarray(have['n'].convert('RGB')).astype(np.float32) / 127.5 - 1
    arm = np.asarray(have['arm'].convert('RGB')).astype(np.float32) / 255
    h = grey(have['h'], c.shape[0]).astype(np.float32) / 255
    if turned:
        c, n, arm, h = (np.rot90(x).copy() for x in (c, n, arm, h))
        n = np.dstack([-n[..., 1], n[..., 0], n[..., 2]])   # the bumps' directions turn with it
    return np.power(c, 2.2), n, arm, h


def cut(x, top, high):
    part = x[top:top + high]
    planes = part if part.ndim == 3 else part[..., None]
    out = np.dstack([np.asarray(Image.fromarray(planes[..., k]).resize((LONG, HIGH), Image.LANCZOS)) for k in range(planes.shape[2])])
    return out if part.ndim == 3 else out[..., 0]


def blur(x, r):
    """over about r pixels up and down and along; along it goes round"""
    small = Image.fromarray(np.hstack([x[:, -64:], x, x[:, :64]])).resize(((LONG + 128) // r, max(2, HIGH // r)), Image.BOX)
    return np.asarray(small.resize((LONG + 128, HIGH), Image.BICUBIC))[:, 64:-64]


def old(c, n, arm, h, rng, moss=None, over=None):
    """over: a rougher board whose cracks and grain go into this one too"""
    light = c.mean(2)
    c = c / np.maximum(light.mean(), 1e-4)
    c = 0.55 * c + 0.45 * (light / light.mean())[..., None]       # (one wood, whatever the scans' colours)
    grain = light / np.maximum(blur(light, 24), 1e-4)             # the fine pattern: stronger than the scan's even light shows it
    c = c * np.power(np.clip(grain, 0.2, 2.5), CONTRAST - 1)[..., None]
    if over is not None:
        oc, on, oarm, oh = over
        ol = oc.mean(2)
        c = c * np.power(np.clip(ol / np.maximum(blur(ol, 24), 1e-4), 0.15, 2.5), 1.25)[..., None]
        n = np.dstack([n[..., :2] + on[..., :2], n[..., 2]])
        h, arm = h + (oh - blur(oh, 16)), np.minimum(arm, oarm)
    low = h - blur(h, 16)                                         # below what is round it: a crack, a hole
    crack = np.clip(-low * 9, 0, 1)
    # the long edges: dirt in the gap, then a line worn pale, chips where the wood broke out
    y = np.minimum(np.arange(HIGH), HIGH - 1 - np.arange(HIGH))[:, None] / HIGH
    rough_edge = noise(rng, HIGH, LONG, 3, 90) * 0.05 + noise(rng, HIGH, LONG, 4, 400) * 0.02
    dirt = np.clip(1 - (y - 0.16 + rough_edge) / 0.06, 0, 1)
    worn = np.exp(-((y - 0.24 - rough_edge) / 0.035) ** 2) * (0.35 + 0.65 * noise(rng, HIGH, LONG, 2, 40))
    stain = 0.72 + 0.5 * noise(rng, HIGH, LONG, 2, 9)             # water has stood here, feet have gone there
    shade = stain * (1 - 0.72 * crack) * (1 - 0.35 * dirt) * (1 + 0.35 * worn)
    c = c * TONE * shade[..., None]
    c = c * (1 + np.array([0.10, 0.0, -0.10]) * (noise(rng, HIGH, LONG, 3, 12)[..., None] - 0.5))
    rough = np.clip(arm[..., 1] * 0.9 + 0.12 * dirt - 0.10 * worn + 0.1, 0.35, 1)
    if moss is not None:
        mc, mn, mh = moss
        m = noise(rng, HIGH, LONG, 3, 14) * 0.55 + noise(rng, HIGH, LONG, 9, 70) * 0.3 + 0.5 * np.clip(0.3 - y, 0, 1) + 0.25 * crack
        m = np.clip((m - 0.42) / 0.16, 0, 1)
        green = mc * np.array([0.50, 0.42, 0.45])
        c = c * (1 - m[..., None]) + green * m[..., None]
        n = n * (1 - m[..., None]) + mn * 1.3 * m[..., None]
        rough, h = np.maximum(rough, m * 0.95), h * (1 - m) + (0.5 + 0.5 * mh) * m
    xy = n[..., :2] * BUMPS
    z = np.sqrt(np.clip(1 - (xy ** 2).sum(2), 0.12, 1))
    n = np.dstack([xy, z])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    shadow = np.clip(arm[..., 0] * (1 - 0.6 * crack), 0, 1)
    return c, n, np.dstack([shadow, rough, h])


def main():
    names = sorted({c[0] for c in CUTS} | {m[0] for m in MOSS} | {'moss_wood'})
    turned = {'rough_wood': True, 'moss_wood': True}
    with ThreadPoolExecutor(4) as pool:
        have = dict(zip(names, pool.map(lambda k: maps_of(k, turned.get(k, False)), names)))
    rows, rng = [], np.random.default_rng(34)
    for name, _, where in CUTS:
        for k, (top, high) in enumerate(where):
            over = None if name == 'rough_wood' else [np.roll(cut(x, 40 + 270 * (len(rows) % 7), 262), 700 + 190 * k, 1) for x in have['rough_wood']]
            rows.append(old(*(cut(x, top, high) for x in have[name]), rng, over=over))
    for k, (name, top, high) in enumerate(MOSS):
        mc, mn, _, mh = (cut(x, 260 + 700 * k, 300) for x in have['moss_wood'])
        rows.append(old(*(cut(x, top, high) for x in have[name]), rng, (mc, mn, mh)))
    assert len(rows) == 16, len(rows)
    color, normal, rough = (np.vstack([r[k] for r in rows]) for k in range(3))
    pictures = {'c': np.power(np.clip(color, 0, 1), 1 / 2.2), 'n': normal * 0.5 + 0.5, 'r': rough}
    for short, x in pictures.items():
        x = (np.clip(x, 0, 1) * 255).astype(np.uint8)
        bc7.save(OUT / ('boards_%s.ktx' % short), x, srgb=short == 'c', normal=short == 'n')
        if '--preview' in sys.argv:
            Image.fromarray(x).save(Path(sys.argv[sys.argv.index('--preview') + 1]) / ('boards_%s.png' % short))
    print('16 boards, %d of them mossy' % MOSSY)


if __name__ == '__main__':
    main()
