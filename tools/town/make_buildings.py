#!/usr/bin/env python3
"""make_buildings.py -- the town's new buildings: the game's files from the full models (docs/gameplay/39_TOWN_3D.md section 9.9).

    python tools/town/make_buildings.py FOLDER [smith house_tall ...]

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

GAME, WEB = ROOT / 'assets/media/town', ROOT / 'tools/town/web'

# source: the full model's name. glow: hue from, hue to (degrees), least saturation, least brightness, how much of it (0 .. 1).
# strong: x the glow. windows: the colour of dark panes that get a light: hue from, to, least saturation, least and most brightness. paint: the colours of one hue moved: hue from, to, least saturation, least and most brightness -> hue, x saturation, x brightness
LOOKS = {
    'smith': {'source': 'smith', 'glow': [(166, 196, 0.45, 0.55, 0.7), (12, 56, 0.55, 0.72, 1.0)], 'strong': 3.0},
    'house_tall': {'source': 'tall', 'glow': [], 'strong': 2.2, 'windows': (62, 112, 0.42, 0.10, 0.40),
                   'paint': [((150, 185), 0.45, (0.0, 1.0), 196, 0.52, 0.80)]},
    'house_cottage': {'source': 'cottage', 'glow': [(166, 200, 0.35, 0.60, 0.7), (18, 34, 0.76, 0.66, 1.0)], 'strong': 2.2},
}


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
    material['pbrMetallicRoughness'].update(metallicFactor=0.0)
    glb_out.parent.mkdir(parents=True, exist_ok=True)
    glb.write(glb_out)
    print('%-14s %-40s glowing %.3f  %.2f MB' % (name, glb_out.relative_to(ROOT), (glow.max(-1) > 0.2).mean(), glb_out.stat().st_size / 1e6))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    for name in sys.argv[2:] or LOOKS:
        look = LOOKS[name]
        dress(name, folder / (look['source'] + '_24000.glb'), GAME / (name + '.glb'), look)
        dress(name, folder / (look['source'] + '_7000.glb'), WEB / (name + '.glb'), look)


if __name__ == '__main__':
    main()
