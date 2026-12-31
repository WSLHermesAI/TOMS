#!/usr/bin/env python3
"""make_metal.py -- real metal, wet skin and glowing parts for the 3D fighters (docs/gameplay/42_MODERN_BATTLE.md section 5).

    python tools/model3d/make_metal.py [boss_gearjaw] [mon_slime] ... [--again]        (everyone in LOOKS without a name)

The full models TRELLIS.2 made have a metal and a roughness picture; lighten.py leaves them out of the light copy. This bakes them
onto the light copy's layout (Blender, on the processor, about 6 s each), corrects them with the model's line in LOOKS (the AI calls
some fur and feathers metal), and puts them into the game's file in assets/media/actors3d as "metal" and "glow" pictures. Run again
after changing a line; the bakes are kept in Build/art_out/models/metal, unless --again or the light copy is newer. make_actors_3d.py runs it for what it made.

A line: metal  'baked': as baked; 'gold' / 'steel' / 'gold steel': only where the painting has that colour; 0: none
        rough  (least, most): the roughness is kept between these; a wet slime 0.12-0.3, fur 0.8-1
        parts  True: a material for each part instead (metal_parts.py): the painting itself changes too, and corners get their shade
        glow   (hue from, hue to in degrees, least saturation, least brightness, how strong): the painting's own colour shines there
"""
import argparse
import io
import json
import struct
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

from lighten import blender
from make_model import OUT as MODELS, ROOT
from metal_parts import PARTS, materials

GAME = ROOT / 'assets' / 'media' / 'actors3d'
BAKES = MODELS / 'metal'

ORANGE, CYAN, GREEN, VIOLET, PINK = (12, 48, 0.75, 0.80), (165, 205, 0.45, 0.72), (95, 170, 0.5, 0.62), (255, 290, 0.5, 0.75), (300, 345, 0.5, 0.8)
MACHINE = {'metal': 'baked', 'most': 0.6, 'rough': (0.22, 0.75)}   # most: a full metal is black where nothing bright is round it
BEAST = {'metal': 'gold', 'rough': (0.35, 0.95)}          # fur, feathers, cloth: only its jewels are metal
STONE = {'metal': 0, 'rough': (0.55, 0.95)}
WET = {'metal': 0, 'rough': (0.10, 0.30)}
ARMOUR = {'metal': 'baked', 'most': 0.6, 'rough': (0.25, 0.85)}

LOOKS = {
    **{name: {'parts': True} for name in PARTS},   # every boss and what it holds
    'mon_slime': dict(WET), 'mon_ice_slime': dict(WET), 'mon_gem_slime': dict(WET), 'mon_magma_slime': dict(WET, glow=(*ORANGE, 1.5)),
    'mon_ice_golem': {'metal': 0, 'rough': (0.12, 0.45)}, 'mon_lava_golem': dict(STONE, glow=(*ORANGE, 2.0)),
    'mon_ore_golem': {'metal': 'gold', 'rough': (0.3, 0.9)},
    'mon_crystal_serpent': {'metal': 0, 'rough': (0.12, 0.45)}, 'mon_crystal_spider': {'metal': 0, 'rough': (0.12, 0.45)},
    'mon_dark_knight': dict(ARMOUR), 'mon_skull_knight': dict(ARMOUR), 'mon_penguin_knight': dict(ARMOUR), 'mon_armored_ogre': dict(ARMOUR),
    'hero_battle': {'metal': 'gold steel', 'rough': (0.35, 0.95)},
}
FULL = {'hero_battle': ('hero_v2.glb', 'hero_v2_30000.glb')}   # the others: <name>.glb and <name>_<triangles>.glb


def sources(name):
    if name in FULL:
        return tuple(MODELS / f for f in FULL[name])
    mine = points(GAME / (name + '.glb'))   # (the light copy the game's model was made from: the one with its layout)
    lights = [p for p in MODELS.glob(name + '_*.glb') if p.stem[len(name) + 1:].isdigit()]
    if not lights:
        raise SystemExit('%s: no light copy in %s' % (name, MODELS))
    return MODELS / (name + '.glb'), max(lights, key=lambda p: len(mine & points(p)))


def points(path):
    return {tuple(p) for p in np.round(Glb(path).uvs(), 4)}


def usable(name, out):
    """Is this kept bake there, and not older than the light copy? A model made again has another layout: an old bake puts metal on its face."""
    return out.is_file() and out.stat().st_mtime >= sources(name)[1].stat().st_mtime


def bake(name, again):
    out = BAKES / (name + '.png')
    if again or not usable(name, out):
        BAKES.mkdir(parents=True, exist_ok=True)
        out.unlink(missing_ok=True)
        full, light = sources(name)
        done = subprocess.run([blender(), '-b', '--factory-startup', '-P', str(Path(__file__).with_name('metal_blender.py')), '--', str(full),
                               str(light), str(out), '512' if name.startswith('mon_') else '1024'], capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=600)
        if not out.is_file():
            raise SystemExit('%s: Blender could not do it:\n%s' % (name, (done.stdout + done.stderr)[-1500:]))
    return out


def shade(name, again):
    """How open each point of the light copy is, as a picture (kept like the bakes)."""
    out = BAKES / (name + '_shade.png')
    if again or not usable(name, out):
        out.unlink(missing_ok=True)
        done = subprocess.run([blender(), '-b', '--factory-startup', '-P', str(Path(__file__).with_name('shade_blender.py')), '--', str(sources(name)[1]),
                               str(out), '1024'], capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=600)
        if not out.is_file():
            raise SystemExit('%s: Blender could not do its shade:\n%s' % (name, (done.stdout + done.stderr)[-1500:]))
    return out


def painting(name, glb, texture):
    """The model's painting as it was before its parts changed it: kept beside the bakes the first time."""
    kept = BAKES / (name + '_painting.png')
    if not glb.j['asset'].get('extras', {}).get('parts'):   # (a model made anew has its own painting again)
        glb.picture(texture).save(kept)
    elif not kept.is_file():
        raise SystemExit('%s: its painting was changed and %s is gone: make the model again (make_actors_3d.py)' % (name, kept))
    return Image.open(kept).convert('RGB')


def dress_parts(name, glb, baked, again):
    material = glb.j['materials'][0]
    m = material['pbrMetallicRoughness']
    texture = m['baseColorTexture']['index']
    colour = painting(name, glb, texture)
    hsv = np.asarray(colour.convert('HSV'), float)
    maps = np.asarray(Image.open(baked).convert('RGB').resize(colour.size, Image.BILINEAR), float) / 255
    new, rough, metal, lit, strong = materials(name, np.asarray(colour, float) / 255, (hsv[..., 0] * 360 / 255, hsv[..., 1] / 255, hsv[..., 2] / 255), maps[..., 1], maps[..., 2])
    small = Image.open(baked).size
    look = Image.fromarray((np.clip(np.stack([np.ones_like(rough), rough, metal], -1), 0, 1) * 255).astype(np.uint8)).resize(small, Image.LANCZOS)
    open_sky = Image.open(shade(name, again)).convert('L').resize(small, Image.LANCZOS)
    look = Image.merge('RGB', (open_sky, *look.split()[1:]))   # glTF: red shade, green roughness, blue metal
    number = glb.put('metal', look, 90)
    m['metallicRoughnessTexture'] = {'index': number}
    material['occlusionTexture'] = {'index': number}
    m['metallicFactor'] = m['roughnessFactor'] = 1.0
    data = io.BytesIO()
    Image.fromarray((new * 255).astype(np.uint8)).save(data, 'JPEG', quality=88, optimize=True)
    image = glb.j['images'][glb.j['textures'][texture]['source']]
    image['mimeType'] = 'image/jpeg'
    glb.views[image['bufferView']] = data.getvalue()
    for field in ('emissiveTexture', 'emissiveFactor', 'extensions'):
        material.pop(field, None)
    if strong > 0:
        soft = Image.fromarray((lit * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1)).resize((512, 512), Image.LANCZOS)
        material['emissiveTexture'] = {'index': glb.put('glow', soft, 88)}
        material['emissiveFactor'] = [1.0, 1.0, 1.0]
        if strong != 1:
            material['extensions'] = {'KHR_materials_emissive_strength': {'emissiveStrength': strong}}
            glb.j['extensionsUsed'] = sorted({*glb.j.get('extensionsUsed', []), 'KHR_materials_emissive_strength'})
    glb.j['asset'].setdefault('extras', {})['parts'] = True
    return metal.mean(), rough.mean()


class Glb:
    """A .glb taken apart: its JSON and each bufferView's bytes, so that a picture can be put in or changed."""

    def __init__(self, path):
        data = path.read_bytes()
        n = struct.unpack('<I', data[12:16])[0]
        self.j = json.loads(data[20:20 + n])
        rest = data[28 + n:]
        self.views = [rest[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']] for v in self.j['bufferViews']]

    def picture(self, texture):
        image = self.j['images'][self.j['textures'][texture]['source']]
        return Image.open(io.BytesIO(self.views[image['bufferView']])).convert('RGB')

    def uvs(self):
        a = self.j['accessors'][self.j['meshes'][0]['primitives'][0]['attributes']['TEXCOORD_0']]
        return np.frombuffer(self.views[a['bufferView']], '<f4', a['count'] * 2, a.get('byteOffset', 0)).reshape(-1, 2)

    def put(self, name, picture, quality):
        """The picture under this name (the one there before is replaced); returns its texture's number."""
        f = io.BytesIO()
        picture.save(f, 'JPEG', quality=quality, optimize=True)
        for i, image in enumerate(self.j['images']):
            if image.get('name') == name:
                self.views[image['bufferView']] = f.getvalue()
                return next(t for t, x in enumerate(self.j['textures']) if x['source'] == i)
        self.views.append(f.getvalue())
        self.j['bufferViews'].append({'buffer': 0, 'byteLength': 0})
        self.j['images'].append({'bufferView': len(self.views) - 1, 'mimeType': 'image/jpeg', 'name': name})
        self.j['textures'].append(dict(self.j['textures'][0], source=len(self.j['images']) - 1))
        return len(self.j['textures']) - 1

    def write(self, path):
        blob = bytearray()
        for v, b in zip(self.j['bufferViews'], self.views):
            blob += b'\0' * (-len(blob) % 4)
            v['byteOffset'], v['byteLength'] = len(blob), len(b)
            blob += b
        blob += b'\0' * (-len(blob) % 4)
        self.j['buffers'] = [{'byteLength': len(blob)}]
        text = json.dumps(self.j, separators=(',', ':')).encode()
        text += b' ' * (-len(text) % 4)
        path.write_bytes(struct.pack('<III', 0x46546C67, 2, 28 + len(text) + len(blob)) + struct.pack('<II', len(text), 0x4E4F534A) + text +
                         struct.pack('<II', len(blob), 0x004E4942) + bytes(blob))


def between(v, low, high, soft):
    """1 inside low..high, down to 0 over `soft` past each end."""
    return np.clip((v - low) / soft + 1, 0, 1) * np.clip((high - v) / soft + 1, 0, 1)


def dress(name, baked, again=False):
    look, path = LOOKS[name], GAME / (name + '.glb')
    glb = Glb(path)
    light, mine = points(sources(name)[1]), points(path)
    if len(mine & light) < len(mine) * 0.9:
        return '%s: NOT DONE, its layout is not the light copy\'s (%d of %d points)' % (name, len(mine & light), len(mine))
    if look.get('parts'):
        before = path.stat().st_size
        metal, rough = dress_parts(name, glb, baked, again)
        glb.write(path)
        return '%-28s by parts: metal %.2f  roughness %.2f  %.2f -> %.2f MB' % (name, metal, rough, before / 1e6, path.stat().st_size / 1e6)
    material = glb.j['materials'][0]
    maps = Image.open(baked).convert('RGB')
    size = maps.size
    colour = glb.picture(material['pbrMetallicRoughness']['baseColorTexture']['index']).resize(size, Image.LANCZOS)
    hsv = np.asarray(colour.convert('HSV'), float)
    hue, sat, val = hsv[..., 0] * 360 / 255, hsv[..., 1] / 255, hsv[..., 2] / 255
    rough, metal = (np.asarray(maps, float)[..., c] / 255 for c in (1, 2))
    kind = look['metal']
    if kind == 0:
        metal = metal * 0
    elif kind != 'baked':
        mask = np.zeros_like(metal)
        if 'gold' in kind:
            mask = np.maximum(mask, between(hue, 28, 56, 6) * between(sat, 0.5, 1, 0.1) * between(val, 0.45, 1, 0.15))
        if 'steel' in kind:
            mask = np.maximum(mask, between(sat, 0, 0.16, 0.06) * between(val, 0.35, 0.8, 0.1))
        metal = np.minimum(np.maximum(metal, 0.85 if kind == 'gold' else 0), mask)
    metal = metal * look.get('most', 1.0)
    low, high = look['rough']
    pbr = np.stack([np.ones_like(rough), np.clip(rough, low, high), metal], -1)
    m = material['pbrMetallicRoughness']
    m['metallicRoughnessTexture'] = {'index': glb.put('metal', Image.fromarray((pbr * 255).astype(np.uint8)), 85)}
    m['metallicFactor'] = m['roughnessFactor'] = 1.0
    shine = 0.0
    material.pop('emissiveTexture', None)
    material.pop('emissiveFactor', None)
    material.pop('extensions', None)
    if 'glow' in look:
        a, b, s, v, strong = look['glow']
        mask = Image.fromarray((between(hue, a, b, 5) * between(sat, s, 1, 0.08) * between(val, v, 1, 0.08) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1))
        mask = np.asarray(mask, float) / 255
        shine = mask.mean()
        glow = np.asarray(colour, float) * mask[..., None]
        material['emissiveTexture'] = {'index': glb.put('glow', Image.fromarray(glow.astype(np.uint8)).resize((size[0] // 2,) * 2, Image.LANCZOS), 85)}
        material['emissiveFactor'] = [1.0, 1.0, 1.0]
        if strong != 1:
            material['extensions'] = {'KHR_materials_emissive_strength': {'emissiveStrength': strong}}
            glb.j['extensionsUsed'] = sorted({*glb.j.get('extensionsUsed', []), 'KHR_materials_emissive_strength'})
    before = path.stat().st_size
    glb.write(path)
    return '%-28s metal %.2f  roughness %.2f  glowing %.3f  %.2f -> %.2f MB' % (name, metal.mean(), np.clip(rough, low, high).mean(), shine, before / 1e6, path.stat().st_size / 1e6)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='*', metavar='name')
    p.add_argument('--again', action='store_true', help='bake them anew')
    a = p.parse_args()
    names = [n for n in (a.names or LOOKS) if n in LOOKS]

    def one(name):
        return dress(name, bake(name, a.again), a.again)

    with ThreadPoolExecutor(4) as pool:
        for line in pool.map(one, names):
            print(line, flush=True)


if __name__ == '__main__':
    main()
