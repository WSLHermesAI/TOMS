#!/usr/bin/env python3
"""pack_surfaces.py -- the photographed surfaces of the realistic look (docs/engine/34_REALISTIC_ART.md R0).

    python tools/stage3d/pack_surfaces.py [name ...]        (every one without a name)

Each is a free (CC0) scan from polyhaven.com, got once into Build/art_cache/polyhaven/surfaces/<scan>/ and packed for the graphics card:
assets/media/stage3d/looks/real/<name>_c.ktx (colour), _n.ktx (normals, green up) and _r.ktx (red: shade in the cracks, green: roughness,
blue: how high, for the wet ground's puddles), BC7 with every smaller size in the file: a quarter of the memory of a plain picture, and
nothing to decode or shrink when a place loads. For the PC only (the web and phones keep the painted look).
"""
import json
import sys
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

import bc7

ROOT = Path(__file__).resolve().parents[2]
CACHE = ROOT / 'Build' / 'art_cache' / 'polyhaven' / 'surfaces'
OUT = ROOT / 'assets' / 'media' / 'stage3d' / 'looks' / 'real'
# name: the scan; size: the picture's side; tone: its colours times this (the scans are of pale, dry wood)
SURFACES = {
    'planks': {'scan': 'weathered_brown_planks', 'size': 2048, 'tone': (1.0, 1.0, 1.0)},
    'mud': {'scan': 'brown_mud_03', 'size': 2048, 'tone': (0.62, 0.58, 0.56)},
    'stones': {'scan': 'mossy_rock', 'size': 1024, 'tone': (1.0, 1.0, 1.0)},
}
MAPS = (('Diffuse', 'c', 'jpg'), ('nor_gl', 'n', 'jpg'), ('arm', 'arm', 'jpg'), ('Displacement', 'h', 'png'))


def get(url):
    return urllib.request.urlopen(urllib.request.Request(url, headers={'User-Agent': 'asset-fetch/1.0'}), timeout=120).read()


def scan(name):
    """The scan's four pictures, downloaded when they are not there."""
    folder, out, files = CACHE / name, {}, None
    for kind, short, suffix in MAPS:
        path = folder / ('%s.%s' % (short, suffix))
        if not path.is_file():
            files = files or json.loads(get('https://api.polyhaven.com/files/' + name))
            folder.mkdir(parents=True, exist_ok=True)
            path.write_bytes(get(files[kind]['2k'][suffix]['url']))
        out[short] = Image.open(path)
    return out


def grey(picture, side):
    a = np.asarray(picture).astype(np.float32)
    a = a[..., 0] if a.ndim == 3 else a
    a = (a - a.min()) / max(1e-6, a.max() - a.min())
    return np.asarray(Image.fromarray((a * 255).astype(np.uint8)).resize((side, side), Image.LANCZOS))


def make(name):
    row = SURFACES[name]
    side, have = row['size'], scan(row['scan'])
    small = {k: np.asarray(have[k].convert('RGB').resize((side, side), Image.LANCZOS)) for k in ('c', 'n', 'arm')}
    light = np.power(small['c'] / 255.0, 2.2) * np.array(row['tone'])
    maps = {'c': (np.power(np.clip(light, 0, 1), 1 / 2.2) * 255).astype(np.uint8), 'n': small['n'],
            'r': np.dstack([small['arm'][..., 0], small['arm'][..., 1], grey(have['h'], side)])}
    for short, pixels in maps.items():
        bc7.save(OUT / ('%s_%s.ktx' % (name, short)), pixels, srgb=short == 'c', normal=short == 'n')
    return '%s: %s' % (name, ', '.join('%.1f MB' % ((OUT / ('%s_%s.ktx' % (name, s))).stat().st_size / 1e6) for s in maps))


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(3) as pool:
        for line in pool.map(make, sys.argv[1:] or SURFACES):
            print(line, flush=True)
