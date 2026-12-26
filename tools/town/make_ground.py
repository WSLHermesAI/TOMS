#!/usr/bin/env python3
"""make_ground.py -- the town's three ground pictures from their paintings (docs/gameplay/39_TOWN_3D.md section 9.9).

    python tools/town/make_ground.py GRASS.png EARTH.png PAVING.png

Writes assets/media/town/ground_{grass,earth,paving}.jpg and ground_bumps.jpg (the paving's normal map). Each picture's slow
light and dark is taken out, and its edges are joined along the line where the two sides differ least, so it repeats
without a seam and without half-transparent stones.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/stage3d'))
from paint_looks import normal_map  # noqa: E402

OUT = ROOT / 'assets/media/town'
SIZE = 1024
# How much of the slow light is taken out; the colour (red, green, blue) it is multiplied by; its contrast
LOOKS = {'grass': (0.9, (0.80, 0.93, 1.05), 1.0), 'earth': (0.9, (0.92, 0.88, 0.84), 0.85), 'paving': (0.6, (1.0, 0.96, 0.90), 0.9)}


def even(a, share):
    """The picture without its slow light and dark"""
    pic = Image.fromarray(a.astype(np.uint8))
    slow = np.asarray(pic.resize((32, 32), Image.BOX).filter(ImageFilter.GaussianBlur(3)).resize(pic.size, Image.BICUBIC), np.float32)
    return np.clip(a - share * (slow - slow.mean((0, 1))), 0, 255)


def join(a, over):
    """The left edge laid over the right one, cut along the line where they differ least: repeats sideways"""
    h, w = a.shape[:2]
    left, right = a[:, w - over:], a[:, :over]
    cost = ((left - right) ** 2).sum(-1)
    cost = np.concatenate([cost, cost, cost])          # three times over itself: the line of the middle one meets its own start
    best = cost.copy()
    for y in range(1, len(cost)):
        up = best[y - 1]
        best[y] += np.minimum(up, np.minimum(np.r_[1e18, up[:-1]], np.r_[up[1:], 1e18]))
    at = int(best[-1].argmin())
    line = np.zeros(len(cost), int)
    for y in range(len(cost) - 1, -1, -1):
        if y < len(cost) - 1:
            lo, hi = max(0, at - 1), min(over, at + 2)
            at = lo + int(best[y, lo:hi].argmin())
        line[y] = at
    mask = np.clip((np.arange(over)[None] - line[h:2 * h, None]) / 3.0 + 0.5, 0, 1)[..., None]
    out = a[:, :w - over].copy()
    out[:, :over] = left * (1 - mask) + right * mask
    return out


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    for (name, (share, colour, contrast)), path in zip(LOOKS.items(), sys.argv[1:]):
        a = even(np.asarray(Image.open(path).convert('RGB'), np.float32), share)
        over = a.shape[1] // 5
        a = join(a, over)
        a = join(a.transpose(1, 0, 2), over).transpose(1, 0, 2)
        mean = a.mean((0, 1))
        pic = Image.fromarray(np.clip((mean + (a - mean) * contrast) * colour, 0, 255).astype(np.uint8)).resize((SIZE, SIZE), Image.LANCZOS)
        pic.save(OUT / f'ground_{name}.jpg', quality=90)
        if name == 'paving':
            normal_map(pic, 2.2).save(OUT / 'ground_bumps.jpg', quality=92)
        print(name, 'mean', [round(float(m)) for m in np.asarray(pic).mean((0, 1))])


main()
