"""make_sky.py -- paints the town's daytime sky, assets/media/town/sky_day.jpg (docs/gameplay/39_TOWN_3D.md): all round, twice as
wide as high: blue above, hazy at the horizon, soft clouds, green below. Ours, made by this script from noise.

  python tools/town/make_sky.py
"""
import os
import numpy as np
from PIL import Image

W, H = 2048, 1024


def noise(p, seed):
    """Smooth 3D value noise at p (..., 3), 0..1."""
    grid = np.random.default_rng(seed).random((32, 32, 32))
    i = np.floor(p).astype(int)
    f = p - i
    f = f * f * (3 - 2 * f)
    out = 0
    for c in range(8):
        o = [(c >> k) & 1 for k in range(3)]
        w = 1
        for k in range(3):
            w = w * (f[..., k] if o[k] else 1 - f[..., k])
        out = out + w * grid[(i[..., 0] + o[0]) % 32, (i[..., 1] + o[1]) % 32, (i[..., 2] + o[2]) % 32]
    return out


def main():
    lat = (0.5 - (np.arange(H) + 0.5) / H) * np.pi
    lon = (np.arange(W) + 0.5) / W * 2 * np.pi
    lon, lat = np.meshgrid(lon, lat)
    y = np.sin(lat)
    d = np.stack([np.cos(lat) * np.sin(lon), y, np.cos(lat) * np.cos(lon)], -1)   # (round the sphere: no seam)
    top, low, ground = np.array([0.24, 0.50, 0.86]), np.array([0.78, 0.89, 0.97]), np.array([0.36, 0.47, 0.27])
    up = np.clip(y, 0, 1)[..., None] ** 0.55
    img = low * (1 - up) + top * up
    q = d / (0.35 + np.abs(y)[..., None]) * np.array([2.2, 1.0, 2.2]) + 9.0       # clouds: flat layers, thinner far away
    n = sum(noise(q * 2 ** k, k + 3) * 0.5 ** k for k in range(5)) / 1.9375
    c = (np.clip((n - 0.50) / 0.17, 0, 1) * np.clip((y - 0.03) / 0.15, 0, 1))[..., None]
    shade = 0.86 + 0.14 * np.clip((n - 0.5) / 0.25, 0, 1)[..., None]
    img = img * (1 - c * 0.9) + np.array([1.0, 0.99, 0.97]) * shade * c * 0.9
    below = np.clip(-y / 0.03, 0, 1)[..., None]
    img = img * (1 - below) + ground * below
    out = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "media", "town", "sky_day.jpg")
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).save(out, quality=90)
    print(os.path.normpath(out), os.path.getsize(out) // 1024, "KB")


if __name__ == "__main__":
    main()
