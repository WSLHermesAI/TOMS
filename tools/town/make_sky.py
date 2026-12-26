"""make_sky.py -- paints the town's sky, assets/media/town/sky_afternoon.jpg (docs/gameplay/39_TOWN_3D.md §9.2): all round, twice
as wide as high: the late afternoon, its sun where town.json's light comes from, soft clouds, green below. Ours, made by this
script from noise. (The sun's disc itself is drawn by the game: fs_sky.sc.)

  python tools/town/make_sky.py
"""
import json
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


def rays():
    """Each pixel's direction in the game's world (gltf_environment.cpp f_Sample): x east, y up, z south."""
    lat = (0.5 - (np.arange(H) + 0.5) / H) * np.pi
    lon = (np.arange(W) + 0.5) / W * 2 * np.pi
    lon, lat = np.meshgrid(lon, lat)
    return np.stack([np.cos(lat) * np.sin(lon), np.sin(lat), -np.cos(lat) * np.cos(lon)], -1)   # (round the sphere: no seam)


def clouds(d, seed):
    """0..1 how much cloud, 0..1 how thick: flat layers, thinner far away."""
    q = d / (0.35 + np.abs(d[..., 1:2])) * np.array([2.2, 1.0, 2.2]) + 9.0
    n = sum(noise(q * 2 ** k, k + seed) * 0.5 ** k for k in range(5)) / 1.9375
    return np.clip((n - 0.50) / 0.17, 0, 1) * np.clip((d[..., 1] - 0.03) / 0.15, 0, 1), np.clip((n - 0.5) / 0.25, 0, 1)


def afternoon(sun):
    """The late afternoon: gold round the sun, rose at the horizon, blue above; the clouds lit from its side."""
    d = rays()
    y = d[..., 1]
    s = np.clip((d * sun).sum(-1), -1, 1)
    near = (0.5 + 0.5 * s)[..., None]
    top = np.array([0.20, 0.38, 0.72]) * (1 - near) + np.array([0.34, 0.50, 0.74]) * near
    low = np.array([0.84, 0.54, 0.60]) * (1 - near) + np.array([1.0, 0.62, 0.30]) * near
    up = np.clip(y, 0, 1)[..., None] ** 0.36
    img = low * (1 - up) + top * up
    glow = np.exp((s - 1) * 9)[..., None] * 0.5
    img = img * (1 - glow) + np.array([1.0, 0.74, 0.34]) * glow
    c, thick = clouds(d, 3)
    c, thick = c[..., None] * 0.85, thick[..., None]
    lit = np.array([1.0, 0.86, 0.70]) * near + np.array([0.90, 0.74, 0.74]) * (1 - near)
    dark = np.array([0.62, 0.53, 0.62])
    img = img * (1 - c) + (lit * (1 - 0.6 * thick) + dark * 0.6 * thick) * c
    below = np.clip(-y / 0.03, 0, 1)[..., None]
    return img * (1 - below) + np.array([0.30, 0.31, 0.20]) * below


def main():
    media = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "media", "town")
    with open(os.path.join(media, "..", "..", "data", "town.json"), encoding="utf-8") as f:
        sun = -np.array(json.load(f)["stage"]["light"]["dir"], dtype=float)   # (the painted glow is where the light comes from)
    out = os.path.join(media, "sky_afternoon.jpg")
    img = afternoon(sun / np.linalg.norm(sun))
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).save(out, quality=90)
    print(os.path.normpath(out), os.path.getsize(out) // 1024, "KB")


if __name__ == "__main__":
    main()
