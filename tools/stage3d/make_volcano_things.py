#!/usr/bin/env python3
"""make_volcano_things.py -- the volcano floors' small things in the realistic look (docs/engine/34_REALISTIC_ART.md section 9), one kit.

    python tools/stage3d/make_volcano_things.py            write assets/media/stage3d/scenery/things_volcano.glb
    python tools/stage3d/make_volcano_things.py --list     the pieces and their triangles; writes nothing

Dark crystals with fire inside, boulders, slabs of rock and a far volcano, all with the scan of looks/real/basalt_*; a floor's look puts
them in place of the plain pieces ("real" "pieces" in stage3d.json). The kit has every piece of things_real.glb too (the boxes, the
nooks' figures, the bones). tools/battle3d/make_lava_place.py builds the battle's big ones with the same functions.
A crystal's vertex colour is not a colour: red how light its rock is, green the fire inside (GLOW_LOW: none; fs_mesh.sh eSurface::Embers).
"""
import math
import sys

import numpy as np

import make_real_things as things
from make_real_things import Plant, turned, unit

OUT = things.ROOT / 'assets' / 'media' / 'stage3d' / 'scenery' / 'things_volcano.glb'
GLOW_LOW = 0.05
things.MATERIALS.update({'crystal': {'pictures': 'basalt'}, 'basalt': {'pictures': 'basalt'}})


def waves(rng, count=5):
    """A smooth number about -1..1 for each place, for uneven rock."""
    way, at = rng.normal(size=(count, 3)), rng.uniform(0, 6.28, count)
    return lambda p, f: np.sin(p @ (way * f).T + at).sum(1) / count * 1.6


def crystal(p, rng, at, way, long, radius, glow=0.0, look='crystal', sides=6, tone=1.0, rough=0.0, repeat=0.9, steps=9, tip=0.34):
    """A prism that widens a little, then closes to a point: flat faces, a few of them lit from inside. `way`: where it points."""
    at, y = np.asarray(at, float), unit(way)
    x = unit(np.cross(y, (0.31, 0.11, 0.94)))
    m = np.stack([x, y, np.cross(x, y)], 1)
    turn = rng.uniform(0, 6.28)
    angle = turn + (np.arange(sides) + rng.uniform(-0.22, 0.22, sides)) / sides * 2 * math.pi
    wide = radius * rng.uniform(0.82, 1.12, sides)
    top = np.array([rng.normal(0, 0.16) * radius, long, rng.normal(0, 0.16) * radius])
    shoulder = long * (1 - tip * rng.uniform(0.8, 1.15, sides))           # each edge turns to the point at its own height
    bump = waves(rng, 7)

    def rim(k, t):                                                        # the edge k at the height share t
        d = np.array([math.cos(angle[k % sides]), 0, math.sin(angle[k % sides])]) * wide[k % sides]
        s = shoulder[k % sides]
        h = t * long
        if h <= s:
            return d * (0.80 + 0.20 * min(1, h / s * 1.6)) + (0, h, 0)
        return (d + (0, s, 0)) * (1 - (h - s) / (long - s)) + top * ((h - s) / (long - s))
    across = 4 if rough or glow else 2
    for k in range(sides):
        fire = glow * (1.0 if rng.random() < 0.7 else rng.uniform(0.2, 0.6))
        shade = tone * rng.uniform(0.75, 1.25)
        pos, col, uv = [], [], []
        t = np.linspace(-0.06, 1, steps + 1)
        for i in range(steps + 1):
            a, b = rim(k, t[i]), rim(k + 1, t[i])
            for j in range(across + 1):
                f = j / across
                q = a * (1 - f) + b * f
                pos.append(q)
                inner = (1 - abs(2 * f - 1) ** 1.6) * math.exp(-((t[i] - 0.34) / 0.36) ** 2)
                g = fire * inner * rng.uniform(0.7, 1.15)
                worn = 1.0 + 0.55 * (j in (0, across)) + 0.35 * max(0, t[i] - 0.8)      # its edges are paler
                col.append((shade * worn * (0.6 + 0.4 * min(1, max(t[i], 0) * 4)), GLOW_LOW + (1 - GLOW_LOW) * min(1, g), 0.3))
                uv.append((f * np.linalg.norm(a - b) / repeat + k * 0.37, q[1] / repeat))
        pos = np.array(pos)
        n = unit(np.cross(rim(k, 0.5) - rim(k, 0.1), rim(k + 1, 0.1) - rim(k, 0.1)))
        n = n if np.dot(n, rim(k, 0.3) + rim(k + 1, 0.3) - (0, 0.6 * long, 0)) > 0 else -n
        if rough:                                                          # hewn, not ground: dents, more in the middle of a face than at its edges
            pos = pos + n * (bump(pos, 2.2 / radius) * rough * radius)[:, None]
        idx = []
        for i in range(steps):
            for j in range(across):
                a, b, c, d = i * (across + 1) + j, i * (across + 1) + j + 1, (i + 1) * (across + 1) + j + 1, (i + 1) * (across + 1) + j
                idx += [(a, b, c), (a, c, d)]
        idx = np.array(idx)
        if np.dot(np.cross(pos[idx[0, 1]] - pos[idx[0, 0]], pos[idx[0, 2]] - pos[idx[0, 0]]), n) < 0:
            idx = idx[:, ::-1]
        nor = np.tile(n, (len(pos), 1))
        if rough:
            face = np.cross(pos[idx[:, 1]] - pos[idx[:, 0]], pos[idx[:, 2]] - pos[idx[:, 0]])
            nor = np.zeros_like(pos)
            for c in range(3):
                np.add.at(nor, idx[:, c], face)
            nor = unit(nor)
        col = np.array(col)
        if look != 'crystal':                                              # plain rock: its colour is its shade
            col = np.repeat(col[:, :1], 3, 1)
        p.add(look, pos @ m.T + at, nor @ m.T, col, uv, idx.reshape(-1))


def boulder(p, rng, size, at=(0, 0, 0), tone=1.0, detail=1.0, repeat=1.1):
    """A broken rock: a ball cut by many planes, its faces uneven."""
    things.stone(p, rng, size, at, look='basalt', tone=(tone, tone, tone), cuts=16, rough=0.035, rings=int(16 * detail), sides=int(24 * detail), repeat=repeat)


def rubble(p, rng, count, wide, small=0.02, big=0.07):
    for _ in range(count):
        a, d, s = rng.uniform(0, 6.28), wide * math.sqrt(rng.random()), rng.uniform(small, big)
        things.stone(p, rng, (s * 1.3, s * 0.8, s), (d * math.cos(a), 0, d * math.sin(a)), look='basalt', tone=(0.9, 0.9, 0.9), cuts=8, rough=0.05, rings=6, sides=8, repeat=0.7)


def cluster(p, rng, count, tall, radius, glow, wide):
    """Crystals out of one root, the middle one the tallest and the hottest"""
    for k in range(count):
        a, d = k * 2.4 + rng.uniform(-0.3, 0.3), 0 if k == 0 else wide * rng.uniform(0.55, 1.0)
        lean = d / wide * rng.uniform(0.18, 0.5) if k else rng.uniform(0, 0.1)
        h = tall * (1.0 if k == 0 else rng.uniform(0.38, 0.8))
        crystal(p, rng, (d * math.cos(a), -0.02, d * math.sin(a)), (lean * math.cos(a), 1, lean * math.sin(a)), h, radius * (0.55 + 0.45 * h / tall) * rng.uniform(0.85, 1.15),
                glow * (1.0 if k == 0 else rng.choice([0.15, 0.6, 0.95])), tone=0.6)


PIECES = {}


def piece(seed):
    def keep(make):
        p = Plant(seed)
        make(p, p.rng)
        PIECES[make.__name__] = p
        return make
    return keep


@piece(101)
def crystals_big(p, r):
    cluster(p, r, 9, 0.78, 0.095, 1.0, 0.20)
    for a in (0.6, 2.5, 4.4):
        boulder(p, r, (0.24, 0.16, 0.20), (0.26 * math.cos(a), 0, 0.26 * math.sin(a)))
    rubble(p, r, 8, 0.38)


@piece(102)
def crystals_mid(p, r):
    cluster(p, r, 7, 0.52, 0.075, 0.95, 0.15)
    boulder(p, r, (0.26, 0.15, 0.20), (0.17, 0, 0.10))
    rubble(p, r, 7, 0.30)


@piece(103)
def crystals_small(p, r):
    cluster(p, r, 5, 0.34, 0.055, 0.9, 0.10)
    rubble(p, r, 6, 0.22)


@piece(104)
def shards(p, r):                 # three long ones that lean out, two of them burning
    for a, lean, h, g in ((0.4, 0.35, 0.72, 1.0), (2.3, 0.75, 0.46, 0.9), (4.5, 0.9, 0.40, 0.3)):
        crystal(p, r, (0.07 * math.cos(a), -0.03, 0.07 * math.sin(a)), (lean * math.cos(a), 1, lean * math.sin(a)), h, 0.10, g, tone=0.6, tip=0.42)
    boulder(p, r, (0.34, 0.20, 0.27), (-0.16, 0, -0.12))
    rubble(p, r, 9, 0.34)


@piece(105)
def boulders_a(p, r):
    boulder(p, r, (0.46, 0.34, 0.38), (0, 0, 0), detail=1.3)
    boulder(p, r, (0.24, 0.17, 0.20), (0.28, 0, 0.13))
    rubble(p, r, 9, 0.40)


@piece(106)
def boulders_b(p, r):
    boulder(p, r, (0.34, 0.22, 0.42), (0.02, 0, 0), detail=1.2)
    boulder(p, r, (0.19, 0.13, 0.16), (-0.22, 0, 0.17))
    boulder(p, r, (0.13, 0.10, 0.12), (0.20, 0, -0.24))
    rubble(p, r, 7, 0.36)


@piece(107)
def slabs(p, r):                  # broken plates, one on the other
    for k in range(4):
        boulder(p, r, (0.60 - 0.09 * k, 0.17, 0.46 - 0.05 * k), (r.normal(0, 0.05), 0.085 * k, r.normal(0, 0.05)), detail=1.2)
    rubble(p, r, 8, 0.42)


@piece(108)
def volcano_far(p, r):            # about 1.9 wide, seen from far: gullies, a broken rim, lava down three of them
    rings, sides = 44, 96
    bump = waves(r, 9)
    a = np.arange(sides) / sides * 2 * math.pi
    pos, col = [], []
    for i in range(rings + 1):
        t = i / rings                                      # 0 foot .. 0.86 rim .. 1 the crater's middle
        if t <= 0.86:
            s = t / 0.86
            rad, y = 0.95 * (1 - s) ** 1.25 + 0.19, 0.92 * s ** 1.25 - 0.12
        else:
            s = (t - 0.86) / 0.14
            rad, y = 0.19 * (1 - s), 0.80 - 0.12 * s
        d = np.stack([np.cos(a) * rad, np.full(sides, y), np.sin(a) * rad], 1)
        gully = np.abs(np.sin(a * 6.5 + 1.1 * np.sin(a * 2 + 1) + 0.4 * bump(d, 2.0))) ** 0.6
        out = (0.05 * (gully - 0.6) + 0.03 * bump(d, 7.0) + 0.014 * bump(d, 19.0)) * min(1, t * 6) * (1 if t <= 0.9 else 0.3)
        d[:, 1] += out * 1.3 + (0.05 * bump(np.stack([np.cos(a), a * 0, np.sin(a)], 1), 3.0) if 0.75 < t < 0.92 else 0)
        d[:, [0, 2]] *= (1 + out[:, None] * 0.8)
        hot = np.zeros(sides)
        for at, wide in ((0.5, 0.10), (2.3, 0.13), (4.1, 0.08)):
            bend = at + 0.22 * np.sin(t * 9 + at)
            away = np.abs((a - bend + math.pi) % (2 * math.pi) - math.pi)
            hot = np.maximum(hot, np.exp(-(away / (wide * (1.3 - t))) ** 2) * np.clip((t - 0.12) * 3, 0, 1))
        if t > 0.9:
            hot[:] = 0.95
        pos.append(d)
        col.append(np.stack([0.20 + 0.24 * gully, GLOW_LOW + (1 - GLOW_LOW) * np.clip(hot, 0, 1), np.full(sides, 0.3)], 1))
    pos, col = np.concatenate(pos), np.concatenate(col)
    idx = np.array([v for i in range(rings) for k in range(sides) for a0, b0 in [(i * sides + k, i * sides + (k + 1) % sides)]
                    for v in ((a0, b0 + sides, b0), (a0, a0 + sides, b0 + sides))])
    face = np.cross(pos[idx[:, 1]] - pos[idx[:, 0]], pos[idx[:, 2]] - pos[idx[:, 0]])
    nor = np.zeros_like(pos)
    for c in range(3):
        np.add.at(nor, idx[:, c], face)
    p.add('crystal', pos, nor, col, np.stack([np.tile(a, rings + 1) / (2 * math.pi) * 5, pos[:, 1] * 1.6], 1), idx.reshape(-1))


def main():
    w = things.Writer()
    for name, p in PIECES.items():
        print('%-14s %6d triangles' % (name, p.triangles()))
        w.node(name, p.arrays())
    things.fill(w)
    if '--list' in sys.argv:
        return
    w.save(OUT)
    print('%d pieces -> %s (%.1f MB)' % (len(w.doc['nodes']), OUT.relative_to(things.ROOT), OUT.stat().st_size / 1e6))


if __name__ == '__main__':
    main()
