#!/usr/bin/env python3
"""make_lava_place.py -- the volcano's battle place in the realistic look (docs/engine/34_REALISTIC_ART.md section 9), made from code and scans.

    python tools/battle3d/make_lava_place.py

Writes assets/media/battle3d/lava_real/:
    far.glb, far_c.ktx, sky.jpg   the painting on its arc and the light all round (make_real_places.py make_far)
    ground.glb           cooled lava, flat where the fighters stand, broken by pools beside them and by a lake with islands behind; the
                         lava itself is the material "liquid" (battle.json "real" "surfaces": magma), the ground "embers"
    kit.glb              hewn spikes, boulders, crystals with fire inside
"""
import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'stage3d'))
import make_real_places as places  # noqa: E402
import make_real_things as things  # noqa: E402
from make_real_things import Plant  # noqa: E402
from make_volcano_things import boulder, cluster, crystal, rubble  # noqa: E402

AT = {'view': 13, 'horizon': 0.655, 'sun': (0.90, 0.36), 'turn': -5.0, 'deg': 58.0, 'bright': 0.80, 'flat': ((-1.9, 2.2, 1.3), (0.5, -1.5, 1.7), (2.3, -1.8, 1.6))}
OUT = places.OUT / 'lava_real'
LEVEL, EMBERS_M = -0.10, 6.0                                   # where the lava stands; the metres the ground's picture covers
POOLS = ((4.5, -5.6, 1.9, 1.0), (-4.2, -7.8, 1.7, 1.1), (7.5, -2.2, 1.0, 1.5), (-7.6, -1.6, 1.1, 1.7))   # x, z, half its width, half its depth
things.MATERIALS.update({'embers': {'pictures': 'embers'}, 'liquid': {'pictures': 'basalt', 'rough': 'magma'}})


def line(near, far, first, grow):
    """Places from `near` on, closer together at the beginning"""
    out, step = [near], first
    while out[-1] < far:
        out.append(out[-1] + step)
        step *= grow
    return np.array(out)


def height(x, z):
    rng = np.random.default_rng(23)
    n = lambda size: places.noise(rng, x, z, size)
    h = 0.05 * n(2.4) + 0.03 * n(1.0) + 0.016 * n(0.45)
    lake = np.clip((-z - 8.5) / 9.0, 0, 1)                                 # behind, more and more lava: islands in a lake
    deep = np.clip((0.75 * n(5.5) + 0.35 * n(2.1) + lake * 2.0 - 1.0) * 1.1, 0, 1)
    ragged = 0.22 * n(0.9) + 0.14 * n(0.4)
    for px, pz, w, d in POOLS:
        r = np.sqrt(((x - px) / w) ** 2 + ((z - pz) / d) ** 2) + ragged
        deep = np.maximum(deep, np.clip((1.12 - r) * 3.0, 0, 1))
        h += 0.10 * np.exp(-((r - 1.25) / 0.22) ** 2)                      # its rim is a little higher
    flat = np.zeros_like(h)
    for fx, fz, r in AT['flat']:
        flat = np.maximum(flat, np.clip(1.5 - np.hypot(x - fx, z - fz) / r, 0, 1))
    return h * (1 - 0.85 * flat) + (1 - flat) * (lake * 0.10 - deep * 0.42)


def sheet(xs, zs, high, keep):
    x, z = np.meshgrid(xs, zs)
    n = len(xs)
    q = (np.arange(len(zs) - 1)[:, None] * n + np.arange(n - 1))
    q = q[keep].reshape(-1)
    idx = np.stack([q, q + n, q + n + 1, q, q + n + 1, q + 1], 1).reshape(-1)
    return x, z, idx


def make_ground():
    half = line(0, 24, 0.08, 1.016)
    xs = np.concatenate([-half[:0:-1], half])
    zs = np.unique(np.concatenate([2.0 - line(0, 40, 0.08, 1.014), 2.0 + line(0, 7, 0.08, 1.012)]))
    x, z = np.meshgrid(xs, zs)
    h = height(x, z)
    dz, dx = np.gradient(h, zs, xs)
    nor = np.stack([-dx, np.ones_like(h), -dz], -1)
    p = things.Piece()
    four = lambda a: np.stack([a[:-1, :-1], a[1:, :-1], a[:-1, 1:], a[1:, 1:]])
    _, _, idx = sheet(xs, zs, h, four(h).max(0) > LEVEL - 0.12)
    shade = np.clip(1.0 + (h - 0.02) * 2.5, 0.55, 1.3)
    p.add('embers', np.stack([x, h, z], -1).reshape(-1, 3), nor.reshape(-1, 3), np.repeat(shade.reshape(-1, 1), 3, 1), np.stack([x, z], -1).reshape(-1, 2) / EMBERS_M, idx)
    _, _, idx = sheet(xs, zs, h, four(h).min(0) < LEVEL)
    shore = np.clip(1 - (LEVEL - h) / 0.16, 0, 1)                          # green: how near the shore (fs_mesh.sh)
    col = np.stack([1 - 0.5 * shore, shore, np.zeros_like(h)], -1).reshape(-1, 3)
    flat = np.stack([x, np.full_like(h, LEVEL), z], -1).reshape(-1, 3)
    p.add('liquid', flat, np.tile((0, 1, 0), (len(flat), 1)), col, flat[:, [0, 2]] / 2, idx)
    far, top, back = 80.0, zs.max(), zs.min()
    for look, x0, x1, z0, z1, y in (('liquid', -far, far, -far, back, LEVEL), ('liquid', -far, xs.min(), back, -4, LEVEL), ('liquid', xs.max(), far, back, -4, LEVEL),
                                    ('embers', -far, xs.min(), -4, top, 0), ('embers', xs.max(), far, -4, top, 0), ('embers', -far, far, top, 40, 0)):
        c = np.array([(x0, y, z0), (x0, y, z1), (x1, y, z1), (x1, y, z0)], float)
        p.add(look, c, np.tile((0, 1, 0), (4, 1)), (1, 0, 0) if look == 'liquid' else (1, 1, 1), c[:, [0, 2]] / EMBERS_M, [0, 1, 2, 0, 2, 3])
    w = things.Writer(places.LOOKS)
    w.node('ground', p.arrays())
    w.save(OUT / 'ground.glb')
    return p.triangles()


PIECES = {}


def piece(seed):
    def keep(make):
        p = Plant(seed)
        make(p, p.rng)
        PIECES[make.__name__] = p
        return make
    return keep


def spike(p, r, at, tall, radius, way=(0, 1, 0), tone=0.42):
    crystal(p, r, at, way, tall, radius, look='basalt', sides=6, tone=tone, rough=0.085, repeat=1.5, steps=26, tip=0.40)


@piece(201)
def spikes(p, r):                 # two tall ones and a small one before them
    spike(p, r, (0, -0.1, 0), 4.3, 0.86, (0.02, 1, 0.01))
    spike(p, r, (1.55, -0.1, -0.9), 3.9, 0.72, (0.05, 1, 0))
    spike(p, r, (-1.15, -0.1, 0.75), 1.75, 0.46, (-0.08, 1, 0.03))
    spike(p, r, (2.15, -0.1, 0.1), 1.5, 0.34, (0.14, 1, 0.02))
    boulder(p, r, (1.9, 1.15, 1.5), (-0.1, 0, 1.35), detail=2.0, repeat=2.0)
    boulder(p, r, (1.0, 0.6, 0.9), (1.35, 0, 1.15), detail=1.6, repeat=2.0)
    rubble(p, r, 26, 2.5, 0.05, 0.22)


@piece(202)
def spikes_far(p, r):
    spike(p, r, (0, -0.1, 0), 3.7, 0.62, (0.03, 1, 0))
    spike(p, r, (0.95, -0.1, 0.2), 2.3, 0.44, (0.08, 1, 0))
    spike(p, r, (-0.9, -0.1, 0.3), 2.6, 0.42, (-0.06, 1, 0))
    boulder(p, r, (1.3, 0.7, 1.0), (0.3, 0, 0.9), detail=1.5, repeat=2.0)
    rubble(p, r, 14, 1.7, 0.05, 0.2)


@piece(203)
def rocks(p, r):
    boulder(p, r, (1.55, 0.95, 1.25), (0, 0, 0), detail=2.0, repeat=2.0)
    boulder(p, r, (0.85, 0.50, 0.75), (1.05, 0, 0.35), detail=1.6, repeat=2.0)
    boulder(p, r, (0.55, 0.36, 0.5), (-0.95, 0, 0.5), detail=1.4, repeat=2.0)
    rubble(p, r, 22, 1.7, 0.04, 0.18)


@piece(204)
def stones(p, r):                 # small ones, for the ground before the eye
    for _ in range(5):
        s = r.uniform(0.10, 0.26)
        boulder(p, r, (s * 1.4, s * 0.8, s * 1.1), (r.normal(0, 0.55), 0, r.normal(0, 0.45)), repeat=1.5)
    rubble(p, r, 20, 1.1, 0.02, 0.07)


@piece(205)
def crystals(p, r):
    cluster(p, r, 8, 0.95, 0.12, 1.0, 0.24)
    rubble(p, r, 12, 0.5, 0.03, 0.1)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    print('ground: %d triangles' % make_ground())
    w = things.Writer(places.LOOKS)
    for name, p in PIECES.items():
        print('%-10s %6d triangles' % (name, p.triangles()))
        w.node(name, p.arrays())
    w.save(OUT / 'kit.glb')
    if '--no-far' not in sys.argv:
        places.make_far('lava', AT, OUT)


if __name__ == '__main__':
    main()
