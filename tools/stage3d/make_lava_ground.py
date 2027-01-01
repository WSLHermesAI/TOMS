#!/usr/bin/env python3
"""make_lava_ground.py -- the volcano's surfaces for the realistic look (docs/engine/34_REALISTIC_ART.md section 9).

    python tools/stage3d/make_lava_ground.py [embers] [basalt] [magma] [--side 2048]

Writes assets/media/stage3d/looks/real/ (BC7, for the PC only):
    embers_{c,n,r}.ktx  a ground of cooled plates, 6 m of it: a CC0 scan of dark rock (polyhaven.com) broken into plates with warped
                        edges. r: red the shade in the cracks, green the roughness, blue how near a glowing crack's middle is (1: in it);
                        the cracks that have closed stay low. fs_mesh.sh makes the glow of it (eSurface::Embers)
    basalt_{c,n,r}.ktx  the same kind of rock without cracks: cliffs, boulders, spikes (blue: 0)
    magma_r.ktx         what flowing lava is made of (eSurface::Magma): red slow clouds, green bright veins, blue plates of crust; not a colour
Everything repeats without a seam.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bc7  # noqa: E402
import pack_surfaces  # noqa: E402

OUT = pack_surfaces.OUT
METRES, SIDE = 6.0, 2048


def noise(rng, side, cells, octaves=4, fall=0.5):
    """Smooth, -1..1, repeating; `cells` lumps across."""
    out, tall, total = np.zeros((side, side), np.float32), 1.0, 0.0
    for o in range(octaves):
        n = cells * 2 ** o
        if n * 2 > side:
            break
        grid = np.pad(rng.uniform(-1, 1, (n, n)).astype(np.float32), ((1, 2), (1, 2)), mode='wrap')
        t = (np.arange(side) + 0.5) / side * n
        i = t.astype(int)
        f = (t - i).astype(np.float32)
        w = np.stack([(1 - f) ** 3, 3 * f ** 3 - 6 * f ** 2 + 4, -3 * f ** 3 + 3 * f ** 2 + 3 * f + 1, f ** 3]) / 6   # (a cubic B-spline)
        rows = sum(w[k][:, None] * grid[i + k] for k in range(4))
        out += tall * sum(w[k][None, :] * rows[:, i + k] for k in range(4))
        total += tall * 0.45
        tall *= fall
    return np.clip(out / total, -1.5, 1.5)


def plates(rng, side, count, warp, warp_cells):
    """A jittered grid of `count` x `count` plates: how far each pixel is from its plate's edge (1: a plate's half width), which
    plate, and which two plates the edge is between (a number 0..1 for the pair)."""
    wx, wy = noise(rng, side, warp_cells, 5, 0.55) * warp, noise(rng, side, warp_cells, 5, 0.55) * warp
    t = (np.arange(side, dtype=np.float32) + 0.5) / side * count
    x, y = t[None, :] + wx, t[:, None] + wy
    jitter = rng.uniform(0.08, 0.92, (count, count, 2)).astype(np.float32)
    ix, iy = np.floor(x).astype(int), np.floor(y).astype(int)
    best = np.full((side, side), 9.0, np.float32)
    near, who = np.zeros((side, side, 2), np.float32), np.zeros((side, side), int)
    spots = []
    for dy in range(-2, 3):
        for dx in range(-2, 3):
            cx, cy = ix + dx, iy + dy
            k = jitter[cy % count, cx % count]
            v = np.stack([cx + k[..., 0] - x, cy + k[..., 1] - y], -1)
            d = (v ** 2).sum(-1)
            closer = d < best
            best = np.where(closer, d, best)
            near[closer], who[closer] = v[closer], ((cy % count) * count + cx % count)[closer]
            spots.append((dx, dy))
    edge, other = np.full((side, side), 9.0, np.float32), np.zeros((side, side), int)
    for dx, dy in spots:
        cx, cy = ix + dx, iy + dy
        k = jitter[cy % count, cx % count]
        v = np.stack([cx + k[..., 0] - x, cy + k[..., 1] - y], -1)
        way = v - near
        long = np.sqrt((way ** 2).sum(-1))
        d = np.where(long > 1e-4, ((v + near) * 0.5 * way).sum(-1) / np.maximum(long, 1e-4), 9.0)
        closer = d < edge
        edge = np.where(closer, d, edge)
        other[closer] = ((cy % count) * count + cx % count)[closer]
    pair = np.random.default_rng(3).random((count * count, count * count)).astype(np.float32)
    pair = np.minimum(pair, pair.T)
    return edge, who, pair[who, other]


def smooth(a, lo, hi):
    t = np.clip((a - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)


def blur(a, pixels):
    """Repeating, by the Fourier way"""
    f = np.fft.rfft2(a)
    fy, fx = np.fft.fftfreq(a.shape[0])[:, None], np.fft.rfftfreq(a.shape[1])[None, :]
    return np.fft.irfft2(f * np.exp(-2 * (np.pi * pixels) ** 2 * (fx ** 2 + fy ** 2)), a.shape).astype(np.float32)


def normals(high, metre, strength=1.0):
    """high: metres; metre: pixels a metre. OpenGL's way (green up)."""
    dx = (np.roll(high, -1, 1) - np.roll(high, 1, 1)) * 0.5 * metre * strength
    dy = (np.roll(high, -1, 0) - np.roll(high, 1, 0)) * 0.5 * metre * strength
    n = np.stack([-dx, dy, np.ones_like(dx)], -1)
    return n / np.linalg.norm(n, axis=-1, keepdims=True)


def rock(name, side, times):
    """A scan repeated `times` across the picture: colour (linear), height 0..1, roughness, shade, its normals"""
    have, each = pack_surfaces.scan(name), side // times
    get = lambda p: np.tile(np.asarray(p.resize((each, each), Image.LANCZOS)), (times, times, 1)).astype(np.float32) / 255
    arm, high = get(have['arm'].convert('RGB')), np.tile(pack_surfaces.grey(have['h'], each), (times, times)).astype(np.float32) / 255
    return np.power(get(have['c'].convert('RGB')), 2.2), high, arm[..., 1], arm[..., 0], get(have['n'].convert('RGB')) * 2 - 1


def save(name, **maps):
    for short, a in maps.items():
        a = np.clip(a, 0, 1)
        if short == 'c':
            a = np.power(a, 1 / 2.2)
        bc7.save(OUT / ('%s_%s.ktx' % (name, short)), (a * 255 + 0.5).astype(np.uint8), srgb=short == 'c', normal=short == 'n')
        print('%s_%s.ktx' % (name, short), a.shape[0], '%.1f MB' % ((OUT / ('%s_%s.ktx' % (name, short))).stat().st_size / 1e6), flush=True)


def embers():
    rng, side, metre = np.random.default_rng(7), SIDE, SIDE / METRES
    color, high, rough, shade, scan_n = rock('dark_rock', side, 4)
    color2, high2, rough2, shade2, scan_n2 = rock('dark_rock_02', side, 2)
    edge, who, pair = plates(rng, side, 6, 0.34, 11)                      # plates about a metre wide, their edges torn
    edge2, _, pair2 = plates(rng, side, 15, 0.42, 23)                     # each broken again, a few of these open too
    edge3, _, pair3 = plates(rng, side, 41, 0.5, 53)                      # and hair cracks
    d, d2, d3 = edge * METRES / 6, edge2 * METRES / 15, edge3 * METRES / 41
    k = np.random.default_rng(11)
    which = smooth(k.random(36).astype(np.float32)[who] + 0.35 * noise(rng, side, 16, 4), 0.35, 0.65)   # two kinds of rock
    mix = lambda a, b: a * (1 - which) + b * which
    w3 = which[..., None]
    c = color / color.mean() * (1 - w3) + color2 / color2.mean() * 1.25 * w3
    c = c.mean(-1, keepdims=True) * 0.6 + c * 0.4                         # nearly grey, a little brown
    c = np.power(c / c.mean(), 1.2) * 0.030
    grain = noise(rng, side, 70, 4, 0.7)
    h = (mix(high, high2) - 0.5) * 0.06 + 0.012 * noise(rng, side, 13, 5, 0.6) + 0.004 * grain
    open_ = smooth(1 - pair, 0.30, 0.75)                                  # which edges are open
    wide = 0.010 + 0.020 * open_ * np.clip(1 + 1.3 * noise(rng, side, 17, 3), 0.25, 2.2)
    lip = d + 0.010 * noise(rng, side, 80, 3)
    open2 = smooth(1 - pair2, 0.68, 0.9)
    wide2 = 0.005 + 0.008 * open2 * np.clip(1 + noise(rng, side, 29, 3), 0.3, 2)
    lip2 = d2 + 0.006 * noise(rng, side, 110, 3)
    h += 0.022 * smooth(d, 0, 0.07) + (k.random(36).astype(np.float32)[who] - 0.5) * 0.03 * smooth(d, 0, 0.05)
    h -= 0.055 * (1 - smooth(lip, wide * 0.5, wide * 1.8))
    h -= 0.020 * (1 - smooth(lip2, wide2 * 0.5, wide2 * 2.0)) * (0.45 + 0.55 * open2)
    h -= 0.006 * (1 - smooth(d3 + 0.004 * grain, 0.001, 0.007)) * smooth(1 - pair3, 0.35, 0.6)
    n = normals(h, metre, 1.15)
    n[..., :2] += 0.8 * (scan_n * (1 - w3) + scan_n2 * w3)[..., :2]       # the scan's own fine relief on top
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    hollow = np.clip((blur(h, 0.03 * metre) - h) / 0.022, 0, 1)
    ao = np.clip(mix(shade, shade2) * (1 - 0.8 * hollow), 0, 1)
    ridge = np.clip((h - blur(h, 0.012 * metre)) / 0.006, 0, 1)           # worn edges: paler
    tone = (0.85 + 0.3 * k.random(36).astype(np.float32)[who]) * (1 + 0.45 * noise(rng, side, 7, 5)) * (1 - 0.5 * hollow) * (1 + 0.8 * ridge) * (1 + 0.25 * grain)
    c = c * tone[..., None] * np.array([1.06, 0.98, 0.97], np.float32)
    near = np.maximum(np.clip(1 - lip / (wide * 6.0), 0, 1) * (0.25 + 0.75 * open_), np.clip(1 - lip2 / (wide2 * 6.0), 0, 1) * (0.15 + 0.75 * open2))
    r = np.clip(mix(rough, rough2) * 0.85 + 0.06 - 0.22 * ridge, 0.28, 1)
    save('embers', c=c, n=n * 0.5 + 0.5, r=np.stack([ao, r, near], -1))


def basalt():
    color, high, rough, shade, n = rock('dark_rock_02', 2048, 1)
    c = color.mean(-1, keepdims=True) * 0.5 + color * 0.5
    c = np.power(c / c.mean(), 1.2) * 0.034 * np.array([1.08, 0.98, 0.94])
    save('basalt', c=c, n=n * 0.5 + 0.5, r=np.stack([shade, rough * 0.92, np.zeros_like(rough)], -1))


def magma():
    rng, side = np.random.default_rng(17), 1024
    slow = noise(rng, side, 3, 6, 0.55)
    wx, wy = noise(rng, side, 4, 4) * 60, noise(rng, side, 4, 4) * 60
    y, x = np.mgrid[0:side, 0:side]
    bend = lambda a: a[(y + wy).astype(int) % side, (x + wx).astype(int) % side]
    vein = bend(1 - np.abs(noise(rng, side, 5, 6, 0.6)))                  # ridges of a noise, pulled about
    vein = smooth(vein, 0.72, 1.0) ** 1.5
    vein = np.clip(vein + 0.5 * smooth(bend(1 - np.abs(noise(rng, side, 13, 5, 0.6))), 0.8, 1.0), 0, 1)
    edge, _, _ = plates(rng, side, 9, 0.35, 7)
    crust = smooth(edge + 0.10 * noise(rng, side, 40, 3), 0.06, 0.34)
    save('magma', r=np.stack([bend(slow) * 0.5 + 0.5, vein, crust], -1))


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    words = sys.argv[1:]
    if '--side' in words:                                                 # (a smaller one, to look at)
        k = words.index('--side')
        SIDE = int(words[k + 1])
        del words[k:k + 2]
    for name in words or ('embers', 'basalt', 'magma'):
        {'embers': embers, 'basalt': basalt, 'magma': magma}[name]()
