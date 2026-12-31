#!/usr/bin/env python3
"""make_buildings.py -- the town's buildings: the game's files from the full models (docs/gameplay/39_TOWN_3D.md sections 9.9 and 9.10).

    python tools/town/make_buildings.py FOLDER [smith house_tall ...]        FOLDER: Build/art_out/town_v3 (the first three), Build/art_out/town_v4 (the rest)
    python tools/town/make_buildings.py --light FOLDER [inn mill ...]        first the light copies (tools/model3d/lighten.py, two at a time)

FOLDER holds the light copies tools/model3d/lighten.py made of the full models (docs/engine/28), <name>_24000.glb with 2048
pictures and <name>_7000.glb with 1024 ones. Writes assets/media/town/<name>.glb (the PC's) and tools/town/web/<name>.glb (the
one the web and phones get in its place: tools/web/web_parts.json "instead"). In both the painting's windows, fire and magic
lines glow: a picture of their own ("glow"), made from their colours by the building's line in LOOKS.
"""
import io
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/model3d'))
from make_metal import Glb, between  # noqa: E402

PANES, LINES = (30, 56, 0.62, 0.78, 1.0), (166, 196, 0.40, 0.55, 0.7)   # lit windows; the cyan lines and crystals
GAME, WEB = ROOT / 'assets/media/town', ROOT / 'tools/town/web'

# source: the full model's name. glow: hue from, hue to (degrees), least saturation, least brightness, how much of it (0 .. 1).
# most: its colour picture no bigger than this. strong: x the glow. windows: the colour of dark panes that get a light: hue from, to, least saturation, least and most brightness. paint: the colours of one hue moved: hue from, to, least saturation, least and most brightness -> hue, x saturation, x brightness
LOOKS = {
    'smith': {'source': 'smith', 'glow': [(166, 196, 0.45, 0.55, 0.7), (12, 56, 0.55, 0.72, 1.0)], 'strong': 3.0},
    'house_tall': {'source': 'tall', 'glow': [], 'strong': 2.2, 'windows': (62, 112, 0.42, 0.10, 0.40),
                   'paint': [((150, 185), 0.45, (0.0, 1.0), 196, 0.52, 0.80)]},
    'house_cottage': {'source': 'cottage', 'glow': [(166, 200, 0.35, 0.60, 0.7), (18, 34, 0.76, 0.66, 1.0)], 'strong': 2.2},
    'castle': {'source': 'castle', 'glow': [LINES, PANES], 'strong': 2.4},
    'tower': {'source': 'tower', 'glow': [(166, 200, 0.40, 0.45, 1.0), PANES], 'strong': 3.0},
    'village_hall': {'source': 'village_hall', 'glow': [LINES, PANES], 'strong': 2.2},
    'shop': {'source': 'shop', 'glow': [LINES, PANES], 'strong': 2.2},
    'inn': {'source': 'inn', 'glow': [LINES, PANES], 'strong': 2.4},
    'bakery': {'source': 'bakery', 'glow': [LINES, PANES, (18, 40, 0.75, 0.90, 1.0)], 'strong': 2.4},
    'clinic': {'source': 'clinic', 'glow': [LINES, PANES], 'strong': 2.2},
    'library': {'source': 'library', 'glow': [LINES, PANES], 'strong': 2.2},
    'mill': {'source': 'mill', 'glow': [LINES], 'strong': 2.2},
    'weavers': {'source': 'weavers', 'glow': [LINES, PANES], 'strong': 2.2},
    'farmhouse': {'source': 'farmhouse', 'glow': [LINES, PANES], 'strong': 2.2},
    'house_blue': {'source': 'house_blue', 'glow': [LINES, PANES], 'strong': 2.2},
    'ruin': {'source': 'ruin', 'glow': [], 'strong': 1.0, 'most': 1024},
    'ruin_low': {'source': 'ruin_low', 'glow': [], 'strong': 1.0, 'most': 1024},
    'ruin_tall': {'source': 'ruin_tall', 'glow': [], 'strong': 1.0, 'most': 1024},
    'rubble': {'source': 'rubble', 'glow': [], 'strong': 1.0, 'most': 1024, 'small': True},   # small: many of them, the light copy everywhere
    'site': {'source': 'site', 'glow': [], 'strong': 1.0, 'most': 1024},
    'fountain': {'source': 'fountain', 'glow': [(170, 200, 0.55, 0.80, 1.0)], 'strong': 2.0, 'most': 1024},
    'stall': {'source': 'stall', 'glow': [LINES], 'strong': 2.0, 'most': 1024},
    'cart': {'source': 'cart', 'glow': [], 'strong': 1.0, 'most': 1024},
}


def shrink(glb, texture, most):
    """One of the model's pictures, no bigger than this."""
    picture = glb.picture(texture).convert('RGB')
    if picture.size[0] > most:
        f = io.BytesIO()
        picture.resize((most, most), Image.LANCZOS).save(f, 'JPEG', quality=90, optimize=True)
        glb.views[glb.j['images'][glb.j['textures'][texture]['source']]['bufferView']] = f.getvalue()


def dress(name, glb_in, glb_out, look):
    glb = Glb(glb_in)
    material = glb.j['materials'][0]
    base = material['pbrMetallicRoughness']['baseColorTexture']['index']
    a = np.asarray(glb.picture(base).convert('RGB'), float) / 255
    hsv = np.asarray(Image.fromarray((a * 255).astype(np.uint8)).convert('HSV'), float)
    hue, sat, val = hsv[..., 0] * 360 / 255, hsv[..., 1] / 255, hsv[..., 2] / 255
    if look.get('paint'):
        for (h0, h1), s0, (v0, v1), to, more, light in look['paint']:
            mask = between(hue, h0, h1, 6) * between(sat, s0, 1, 0.12) * between(val, v0, v1, 0.05)
            new = np.stack([(hue * 0 + to + (hue - (h0 + h1) / 2) * 0.5) * 255 / 360, sat * more * 255, val * light * 255], -1)
            new = np.asarray(Image.fromarray(np.clip(new, 0, 255).astype(np.uint8), 'HSV').convert('RGB'), float) / 255
            a = a * (1 - mask[..., None]) + new * mask[..., None]
    glow = np.zeros_like(a)
    if look.get('windows'):            # panes painted dark: a warm light behind them
        h0, h1, s0, v0, v1 = look['windows']
        mask = between(hue, h0, h1, 6) * between(sat, s0, 1, 0.08) * between(val, v0, v1, 0.04)
        mask = np.asarray(Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.MedianFilter(7)), float)[..., None] / 255
        warm = np.array([1.0, 0.60, 0.20]) * np.clip(0.55 + val[..., None] * 1.1, 0, 1)
        a = a * (1 - mask) + warm * mask
        glow = warm * mask
    if look.get('paint') or look.get('windows'):
        f = io.BytesIO()
        Image.fromarray((a * 255).astype(np.uint8)).save(f, 'JPEG', quality=90, optimize=True)
        glb.views[glb.j['images'][glb.j['textures'][base]['source']]['bufferView']] = f.getvalue()
    for h0, h1, s0, v0, share in look['glow']:
        mask = between(hue, h0, h1, 5) * between(sat, s0, 1, 0.08) * between(val, v0, 1, 0.08)
        soft = np.asarray(Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.GaussianBlur(1)), float) / 255
        glow = np.maximum(glow, a * soft[..., None] * share)
    if glow.any():
        size = a.shape[0] // 2
        material['emissiveTexture'] = {'index': glb.put('glow', Image.fromarray((glow * 255).astype(np.uint8)).resize((size, size), Image.LANCZOS), 88)}
        material['emissiveFactor'] = [1.0, 1.0, 1.0]
        material['extensions'] = {'KHR_materials_emissive_strength': {'emissiveStrength': look['strong']}}
        glb.j['extensionsUsed'] = sorted({*glb.j.get('extensionsUsed', []), 'KHR_materials_emissive_strength'})
    surface = material['pbrMetallicRoughness']
    surface.update(metallicFactor=0.0)
    if 'metallicRoughnessTexture' in surface:   # how rough: nobody sees it at half the size, and a town's pictures fill a graphics card
        shrink(glb, surface['metallicRoughnessTexture']['index'], 1024)
    if 'normalTexture' in material:
        shrink(glb, material['normalTexture']['index'], 1024)
    shrink(glb, base, look.get('most', 2048))
    glb_out.parent.mkdir(parents=True, exist_ok=True)
    glb.write(glb_out)
    print('%-14s %-40s glowing %.3f  %.2f MB' % (name, glb_out.relative_to(ROOT), (glow.max(-1) > 0.2).mean(), glb_out.stat().st_size / 1e6))


def light(folder, names):
    from concurrent.futures import ThreadPoolExecutor
    from lighten import lighten
    with ThreadPoolExecutor(2) as pool:
        for path in pool.map(lambda job: lighten(folder / (LOOKS[job[0]]['source'] + '.glb'), 'building', job[1], job[2]), [(n, *size) for n in names for size in ((24000, 2048), (7000, 1024))]):
            print(path.name, flush=True)


def main():
    words = [w for w in sys.argv[1:] if w != '--light']
    if not words:
        sys.exit(__doc__)
    folder = Path(words[0])
    if '--light' in sys.argv:
        light(folder, words[1:])
    for name in words[1:] or LOOKS:
        look = LOOKS[name]
        dress(name, folder / (look['source'] + ('_7000.glb' if look.get('small') else '_24000.glb')), GAME / (name + '.glb'), look)
        dress(name, folder / (look['source'] + '_7000.glb'), WEB / (name + '.glb'), look)


if __name__ == '__main__':
    main()
