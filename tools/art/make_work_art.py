#!/usr/bin/env python3
"""make_work_art.py -- the photo-like pictures of the town's jobs and its board (docs/gameplay/50_TOWN_WORK.md §6), by the local
ComfyUI (Juggernaut XL; the things are cut out by InspyrenetRembg).

  python tools/art/make_work_art.py draw [name ...] [--seeds 1,2,3,4]   Build/art_out/town_work/<name>_<seed>.png + a sheet of each kind
  python tools/art/make_work_art.py pack                               the picked ones (PICK) -> ui/photo/work/ (the board), work/ (the places), atlas/work.atlas (the things)

Starts ComfyUI hidden when it does not answer; it is left running.
"""
import argparse
import json
import subprocess
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter, ImageOps

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_brawler_art import CHECKPOINT, http, run

ROOT = Path(__file__).resolve().parents[2]
COMFY = ROOT / 'AIGamestyle' / '_comfyui' / 'ComfyUI'
WORK = ROOT / 'Build' / 'art_out' / 'town_work'
OUT = ROOT / 'assets' / 'media' / 'ui' / 'photo' / 'work'   # (a /photo/ folder: drawn smooth, rml_ui.cpp)
PLACE_DIR = ROOT / 'assets' / 'media' / 'work'                # a job's place, and it blurred for behind (job_view.cpp)
ATLAS = ROOT / 'assets' / 'media' / 'atlas' / 'work.atlas'

PHOTO = ', photograph, natural light, realistic, highly detailed, 35mm photo, sharp focus'
THING = ', studio product photograph, single object, centered, whole object visible, plain light grey background, soft light, realistic, highly detailed'
NO = ('cartoon, painting, drawing, illustration, anime, 3d render, cgi, toy, text, watermark, logo, frame, blurry, low quality, '
      'modern building, car, plastic')
NO_THING = NO + ', people, hands, two objects, several objects, cropped, cut off, scenery'

# name: (prompt, what it must not have, width, height)
PLACES = {
    'place_chop': ('an empty clearing at the edge of a pine forest, trampled earth in the foreground, stacks of split firewood at the far left and right, '
                   'a wooden cabin behind the trees, late afternoon sun, medieval countryside, eye level' + PHOTO, NO + ', people, axe, tree stump', 1216, 768),
    'place_water': ('a straight cobbled dirt path leading into a medieval village seen from the middle of the path, timber framed houses on both sides, '
                    'a stone well beside the path, morning sun, eye level, symmetrical' + PHOTO, NO + ', people, animals', 1216, 768),
    'place_fruit': ('in an apple orchard, leafy branches with ripe red apples across the whole top of the picture, open grass below, '
                    'rows of apple trees far behind, warm sunlight, eye level' + PHOTO, NO + ', people, basket, ladder', 1216, 768),
    'place_mine': ('an open stone quarry beside a hill in medieval countryside, bare rocky ground in the foreground, grey rock walls with rusty iron ore veins at the far left and right, '
                   'a wooden mine entrance with timber posts in the middle distance, a wooden ore cart, warm afternoon light, eye level' + PHOTO, NO + ', people, pickaxe, rails in front', 1216, 768),
    'place_hunt': ('a wide grassy clearing at the edge of an old oak and pine forest, tall grass and bushes at the far left and right, flat open meadow across the middle, misty morning sun, '
                   'medieval countryside, eye level' + PHOTO, NO + ', people, animals, buildings, path, road, fence', 1216, 768),
    'card_build': ('a carpenter building a wooden bench in a medieval village square, planks, saw and wood shavings, warm light' + PHOTO, NO, 1024, 768),
    'card_help': ('a friendly old villager woman in simple medieval clothes at the door of her cottage, basket on her arm, warm light' + PHOTO, NO, 1024, 768),
    'card_weapon': ('a blacksmith forge, a glowing hot steel sword blade on an anvil, sparks, dark workshop' + PHOTO, NO, 1024, 768),
    'card_tower': ('a tall ancient stone tower on a hill under dramatic clouds at dusk, a path leading to its gate, epic, medieval' + PHOTO, NO + ', people', 1024, 768),
    'board': ('a flat old wooden notice board of dark weathered oak planks, horizontal planks, iron nails, filling the whole picture, seen straight from the front, even light' + PHOTO,
              NO + ', people, paper, sky', 1216, 768),
    'paper': ('a blank sheet of old parchment paper filling the whole picture, light cream colour, faint stains and fibres, seen straight from above, even light, macro' + PHOTO,
              NO + ', writing, letters, edges, table, dark', 1024, 768),
}
THINGS = {
    'stump': ('an old broad tree stump cut off low, standing on its spreading roots, thick rough bark on its side, flat pale cut top, side view at eye level' + THING, NO_THING + ', axe, top view, slice, disc', 1216, 832),
    'log': ('a short thick round firewood log standing upright on its end, brown bark all around, pale cut top, seen from the front' + THING, NO_THING + ', axe, lying down', 832, 1216),
    'log_half': ('one split half of a firewood log standing upright, showing its flat pale inner wood with grain, bark on one side' + THING, NO_THING + ', axe, round', 832, 1216),
    'axe': ('a medieval woodcutter axe standing straight up, steel axe head at the top, long straight wooden handle down to the bottom, side view, vertical' + THING, NO_THING + ', diagonal, lying', 832, 1216),
    'carrier': ('full body photograph of a young medieval villager seen from behind, T-pose, both arms stretched out straight and level to the left and the right, open empty hands, '
                'brown hair, linen shirt, leather vest, brown trousers and boots, standing, plain light grey background, studio light, realistic, highly detailed',
                NO + ', face, front view, two people, bag, cropped, cut off hands, cut off feet, scenery, arms down, hands on head', 1024, 1024),
    'bucket': ('an old wooden bucket with iron hoops and a rope handle standing up above it, full of clear water to the rim, seen from the front slightly from above' + THING, NO_THING, 1024, 1024),
    'bucket_empty': ('an old empty wooden bucket with iron hoops and a rope handle standing up above it, seen from the front slightly from above' + THING, NO_THING + ', water', 1024, 1024),
    'apple': ('one fresh ripe red apple with a stem and a green leaf' + THING, NO_THING, 1024, 1024),
    'golden': ('one apple made of shining polished gold with a golden stem and a golden leaf' + THING, NO_THING + ', red, green', 1024, 1024),
    'rotten': ('one rotten brown apple, wrinkled skin, black spots and mould' + THING, NO_THING + ', fresh, red, leaf', 1024, 1024),
    'basket': ('a deep woven wicker harvest basket standing on the floor, its tall woven side seen from the front, side view at eye level, the rim a thin ellipse' + THING, NO_THING + ', fruit, top view, from above, plate, bowl, inside', 1024, 1024),
    'rock': ('one big rough boulder of dark grey rock with rusty orange iron ore veins and small shining metal specks, taller than wide, standing on the floor, side view at eye level' + THING, NO_THING + ', moss, grass, top view, sculpture, face, crystal', 1024, 1024),
    'rock_half': ('one split half of a grey boulder standing upright, its flat freshly broken face full of shining silver and rusty orange iron ore, rough rock on its other side' + THING, NO_THING + ', moss, grass, sculpture, face', 832, 1216),
    'pickaxe': ('a medieval miner\'s pickaxe standing straight up, curved forged steel pick head with two points at the top, long straight wooden handle down to the bottom, front view, vertical, symmetrical' + THING, NO_THING + ', diagonal, lying, axe blade, hammer', 832, 1216),
    'shard': ('one small sharp broken splinter of grey stone, seen from above' + THING, NO_THING + ', wood, crystal, tool', 1024, 1024),
    'keg': ('one small old wooden gunpowder keg standing upright, dark iron hoops, a short thick rope fuse sticking out of its top, black powder on the lid, seen from the front' + THING, NO_THING + ', tap, wine, text, label, dynamite', 1024, 1024),
    'rabbit': ('one wild brown hare running, long ears, legs stretched out' + ', wildlife photograph, exact side view facing right, single animal, whole body and all legs visible, centered, plain light grey background, soft light, realistic, highly detailed', NO + ', two animals, front view, cropped, cut off, scenery, grass, extra legs', 1216, 832),
    'pheasant': ('one male ring-necked pheasant walking, long tail, colourful feathers' + ', wildlife photograph, exact side view facing right, single animal, whole body and all legs visible, centered, plain light grey background, soft light, realistic, highly detailed', NO + ', two animals, front view, cropped, cut off, scenery, grass, extra legs', 1216, 832),
    'deer': ('one red deer stag with antlers leaping, front legs lifted' + ', wildlife photograph, exact side view facing right, single animal, whole body and all legs visible, centered, plain light grey background, soft light, realistic, highly detailed', NO + ', two animals, front view, cropped, cut off, scenery, grass, extra legs', 1216, 832),
    'fox': ('one red fox running, bushy tail stretched behind' + ', wildlife photograph, exact side view facing right, single animal, whole body and all legs visible, centered, plain light grey background, soft light, realistic, highly detailed', NO + ', two animals, front view, cropped, cut off, scenery, grass, extra legs', 1216, 832),
    'boar': ('one big dark wild boar with tusks charging at a run' + ', wildlife photograph, exact side view facing right, single animal, whole body and all legs visible, centered, plain light grey background, soft light, realistic, highly detailed', NO + ', two animals, front view, cropped, cut off, scenery, grass, extra legs', 1216, 832),
    'wolf': ('one grey wolf running fast' + ', wildlife photograph, exact side view facing right, single animal, whole body and all legs visible, centered, plain light grey background, soft light, realistic, highly detailed', NO + ', two animals, front view, cropped, cut off, scenery, grass, extra legs', 1216, 832),
    'shaft': ('one medieval wooden hunting arrow lying exactly horizontal, iron arrowhead at the right end, grey feather fletching at the left end, side view' + THING, NO_THING + ', bow, diagonal, two arrows', 1536, 640),
    'bow': ('one simple medieval wooden longbow standing upright, curved to the left, thin bowstring on its right side, leather grip in the middle, side view, vertical' + THING, NO_THING + ', arrow, modern bow, diagonal', 832, 1216),
    'pole': ('one long straight wooden carrying pole lying horizontally, smooth worn brown wood, side view' + THING, NO_THING + ', knife', 1536, 640),
    'leaf': ('one single fresh green apple tree leaf lying flat, seen from above' + THING, NO_THING + ', stem with many leaves, branch, fruit', 1024, 1024),
    'chip': ('one small split splinter of fresh pine wood, sharp torn edges, pale wood grain, seen from above' + THING, NO_THING + ', log, bark, tool', 1024, 1024),
    'drop': ('one single splash of clear water in the air, drops of water' + THING, NO_THING, 1024, 1024),
}
PICK = {   # name: seed (chosen by looking at the sheets)
    'place_chop': 3, 'place_water': 3, 'place_fruit': 1, 'card_build': 1, 'card_help': 2, 'card_weapon': 3, 'card_tower': 1, 'board': 2, 'paper': 4,
    'stump': 3, 'log': 2, 'log_half': 1, 'axe': 2, 'carrier': 4, 'bucket': 4, 'bucket_empty': 4, 'apple': 1, 'golden': 1, 'rotten': 4, 'basket': 3, 'pole': 2, 'drop': 1, 'leaf': 1, 'chip': 1,
    'place_mine': 2, 'rock': 1, 'rock_half': 4, 'pickaxe': 2, 'shard': 2, 'keg': 3, 'place_hunt': 1, 'rabbit': 1, 'pheasant': 3, 'deer': 3, 'fox': 3, 'boar': 3, 'wolf': 1, 'shaft': 1, 'bow': 1,
}
MIRROR = ('deer', 'bow')   # drawn looking left: the game wants them to the right
SIZE = {   # a thing's longest side on the page: about twice what the field shows (job_play.cpp)
    'stump': 480, 'log': 300, 'log_half': 300, 'carrier': 620, 'bucket': 260, 'bucket_empty': 260, 'apple': 128, 'golden': 128, 'rotten': 128, 'basket': 340, 'pole': 780, 'drop': 96, 'axe': 330, 'leaf': 64, 'chip': 72,
    'rock': 340, 'rock_half': 300, 'pickaxe': 380, 'shard': 72, 'keg': 220, 'rabbit': 240, 'pheasant': 260, 'deer': 360, 'fox': 300, 'boar': 320, 'wolf': 330, 'shaft': 260, 'bow': 420,
}


def answering():
    try:
        http('/system_stats')
        return True
    except OSError:
        return False


def start_server():
    if answering():
        return
    print('starting ComfyUI (hidden) ...', flush=True)
    log = open(WORK / 'comfyui.log', 'w', encoding='utf-8', errors='replace')
    process = subprocess.Popen([str(COMFY / '.venv' / 'Scripts' / 'python.exe'), 'main.py', '--disable-auto-launch', '--listen', '127.0.0.1', '--port', '8188'],
                               cwd=COMFY, stdout=log, stderr=log, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    end = time.time() + 300
    while time.time() < end:
        if process.poll() is not None:
            sys.exit('ComfyUI stopped while starting: see %s' % (WORK / 'comfyui.log'))
        if answering():
            return
        time.sleep(1)
    process.terminate()
    sys.exit('ComfyUI did not answer in 5 minutes')


def workflow(prompt, negative, w, h, seed, cut):
    wf = {
        '1': {'class_type': 'CheckpointLoaderSimple', 'inputs': {'ckpt_name': CHECKPOINT}},
        '2': {'class_type': 'CLIPTextEncode', 'inputs': {'text': prompt, 'clip': ['1', 1]}},
        '3': {'class_type': 'CLIPTextEncode', 'inputs': {'text': negative, 'clip': ['1', 1]}},
        '4': {'class_type': 'EmptyLatentImage', 'inputs': {'width': w, 'height': h, 'batch_size': 1}},
        '5': {'class_type': 'KSampler', 'inputs': {'model': ['1', 0], 'positive': ['2', 0], 'negative': ['3', 0], 'latent_image': ['4', 0], 'seed': seed,
                                                   'steps': 28, 'cfg': 5.0, 'sampler_name': 'dpmpp_2m', 'scheduler': 'karras', 'denoise': 1.0}},
        '6': {'class_type': 'VAEDecode', 'inputs': {'samples': ['5', 0], 'vae': ['1', 2]}},
        '8': {'class_type': 'PreviewImage', 'inputs': {'images': ['6', 0]}},
    }
    if cut:
        wf['7'] = {'class_type': 'InspyrenetRembg', 'inputs': {'image': ['6', 0], 'torchscript_jit': 'default'}}
        wf['8']['inputs']['images'] = ['7', 0]
    return wf


def sheet(name, seeds):
    tiles = []
    for seed in seeds:
        im = Image.open(WORK / f'{name}_{seed}.png').convert('RGBA')
        tile = Image.new('RGBA', (300, 300), (90, 130, 90, 255))
        im.thumbnail((300, 300))
        tile.alpha_composite(im, ((300 - im.width) // 2, (300 - im.height) // 2))
        tiles.append(tile)
    out = Image.new('RGB', (300 * len(tiles), 300))
    for i, t in enumerate(tiles):
        out.paste(t.convert('RGB'), (300 * i, 0))
    return out


def draw(names, seeds):
    WORK.mkdir(parents=True, exist_ok=True)
    start_server()
    for name in names:
        prompt, negative, w, h = PLACES.get(name) or THINGS[name]
        for seed in seeds:
            to = WORK / f'{name}_{seed}.png'
            if not to.exists():
                run(workflow(prompt, negative, w, h, seed, name in THINGS))[0].save(to)
        sheet(name, seeds).save(WORK / f'sheet_{name}.png')
        print(name, flush=True)
    rows = [Image.open(WORK / f'sheet_{n}.png') for n in names]
    for k in range(0, len(rows), 5):
        part = rows[k:k + 5]
        page = Image.new('RGB', (part[0].width, 300 * len(part)))
        for i, r in enumerate(part):
            page.paste(r, (0, 300 * i))
        page.save(WORK / f'page_{k // 5}.png')


def cut(name):
    """A picked thing without the empty border round it (and without the faint dust the cutter leaves)."""
    im = Image.open(WORK / f'{name}_{PICK[name]}.png').convert('RGBA')
    im.putalpha(im.getchannel('A').point(lambda a: 0 if a < 24 else a))
    return im.crop(im.getchannel('A').point(lambda a: 255 if a > 60 else 0).getbbox())


def keep(im, to, quality=86):
    to.parent.mkdir(parents=True, exist_ok=True)
    im.save(to, quality=quality, method=6, exact=True)
    print('%-22s %4d x %-4d %6.1f KB' % (to.name, im.width, im.height, to.stat().st_size / 1024))


def bleed(im):
    """The colour of the edge carried on under the see-through pixels: smoothed drawing shows no pale line round a thing."""
    a = np.asarray(im, dtype=np.float32) / 255.0
    near = np.asarray(Image.fromarray((np.dstack([a[..., :3] * a[..., 3:], a[..., 3]]) * 255).astype(np.uint8), 'RGBA').filter(ImageFilter.GaussianBlur(3)), dtype=np.float32) / 255.0
    rgb = near[..., :3] / np.maximum(near[..., 3:], 1 / 255)
    solid = np.clip((a[..., 3:] - 0.75) * 4, 0, 1)
    return Image.fromarray((np.clip(np.dstack([a[..., :3] * solid + rgb * (1 - solid), a[..., 3]]), 0, 1) * 255).astype(np.uint8), 'RGBA')


def soft_shapes():
    """Drawn, not photographed: light, dust, a shadow, a rounded bar. White, coloured where they are used."""
    y, x = np.mgrid[0:128, 0:128]
    r = np.hypot(x - 63.5, y - 63.5) / 64.0

    def white(alpha):
        alpha = np.clip(alpha, 0, 1)
        return Image.fromarray(np.dstack([np.full((*alpha.shape, 3), 255, np.uint8), (alpha * 255).astype(np.uint8)]), 'RGBA')
    rng = np.random.default_rng(5)
    noise = sum(np.asarray(Image.fromarray((rng.random((n, n)) * 255).astype(np.uint8)).resize((128, 128), Image.BICUBIC), dtype=np.float32) / 255 * w for n, w in ((4, .5), (8, .3), (16, .2)))
    star = np.maximum(np.exp(-np.abs(x - 63.5) / 2.2) * (1 - np.abs(y - 63.5) / 64) ** 2, np.exp(-np.abs(y - 63.5) / 2.2) * (1 - np.abs(x - 63.5) / 64) ** 2)
    yd, xd = np.mgrid[0:24, 0:56]   # a drop in flight, to the right: round before, thin behind
    thick = 10.0 * np.sqrt(np.clip(1 - ((xd - 44) / 11) ** 2, 0, 1)) * (xd >= 44) + 10.0 * np.clip(xd / 44, 0, 1) ** 1.5 * (xd < 44)
    drop = np.clip(thick - np.abs(yd - 11.5) + 0.5, 0, 1) * (0.55 + 0.45 * np.clip((np.abs(yd - 9) < 2.5) * (xd > 22), 0, 1))
    shadow = white(np.clip(1 - r, 0, 1) ** 1.2 * 0.9)
    arrow = Image.new('L', (640, 320), 0)   # the wind's, to the right
    ImageDraw.Draw(arrow).polygon([(16, 112), (340, 112), (340, 20), (624, 160), (340, 300), (340, 208), (16, 208)], fill=255)
    arrow = white(np.asarray(arrow.filter(ImageFilter.GaussianBlur(5)).resize((160, 80), Image.LANCZOS), dtype=np.float32) / 255)
    yb, xb = np.mgrid[0:32, 0:96]
    d = np.hypot(np.maximum(np.abs(xb - 47.5) - 32, 0), yb - 15.5)
    yg = np.linspace(1, 0, 64)[:, None].repeat(8, 1)
    return {
        'glow': white(np.clip(1 - r, 0, 1) ** 3), 'dust': white(np.clip(1 - r, 0, 1) ** 0.9 * np.clip(noise * 1.9 - 0.45, 0, 1)), 'ring': white(np.exp(-((r - 0.86) / 0.055) ** 2)),
        'star': white(star + np.clip(1 - r * 5, 0, 1)), 'shadow': shadow.resize((128, 40), Image.LANCZOS), 'bar': white(16.2 - d), 'shade': white(yg ** 1.5),
        'streak': white((np.clip(1 - np.abs(np.mgrid[0:16, 0:96][0] - 7.5) / 8, 0, 1) ** 1.6) * np.sin(np.mgrid[0:16, 0:96][1] / 95 * np.pi)),
        'bead': white(drop), 'arrow': arrow,
    }


def sheet_of_things():
    """Every thing and every particle on one page (atlas/work.atlas), so a job is drawn in a few calls."""
    parts = {}
    for name, longest in SIZE.items():
        im = ImageOps.mirror(cut(name)) if name in MIRROR else cut(name)
        im.thumbnail((longest, longest), Image.LANCZOS)
        if name.endswith('_half'):   # the two halves: one picture, turned over
            parts[name[:-4] + 'left'], parts[name[:-4] + 'right'] = bleed(im), bleed(ImageOps.mirror(im))
            continue
        if name == 'rotten':   # told apart from a good one at a glance
            dark = ImageEnhance.Brightness(ImageEnhance.Color(im.convert('RGB')).enhance(0.7)).enhance(0.62)
            dark.putalpha(im.getchannel('A'))
            im = dark
        parts[name] = bleed(im)
    front = parts['basket'].copy()   # the basket before what lies in it: all of it below the front of its rim
    mask = Image.new('L', (1020, 825), 0)
    ImageDraw.Draw(mask).polygon([(0, 130), (90, 160), (200, 187), (350, 200), (500, 205), (620, 198), (760, 182), (880, 162), (940, 145), (1020, 120), (1020, 825), (0, 825)], fill=255)
    front.putalpha(ImageChops.multiply(front.getchannel('A'), mask.resize(front.size, Image.LANCZOS)))
    parts['basket_front'] = front
    parts.update(soft_shapes())
    page, x, y, row, lines = Image.new('RGBA', (1024, 4096)), 2, 2, 0, []
    for name, im in sorted(parts.items(), key=lambda kv: -kv[1].height):
        if x + im.width + 2 > page.width:
            x, y, row = 2, y + row + 4, 0
        if y + im.height + 2 > page.height:
            sys.exit('the page is too small')
        page.paste(im, (x, y))
        lines.append(f'{name}\n  bounds: {x}, {y}, {im.width}, {im.height}')
        x, row = x + im.width + 4, max(row, im.height)
    page = page.crop((0, 0, 1024, (y + row + 2 + 3) // 4 * 4))
    keep(page, ATLAS.with_suffix('.webp'), 92)
    ATLAS.write_text(f'{ATLAS.stem}.webp\nsize: {page.width}, {page.height}\nformat: RGBA8888\nfilter: Linear, Linear\nrepeat: none\n' + '\n'.join(lines) + '\n', encoding='utf-8', newline='\n')


def pack():
    for name in PLACES:
        im = Image.open(WORK / f'{name}_{PICK[name]}.png').convert('RGB')
        if name.startswith('place_'):
            job = name[6:]
            keep(ImageOps.fit(im, (1200, 720), Image.LANCZOS), PLACE_DIR / f'{job}.webp', 82)
            soft = ImageOps.fit(im, (320, 320), Image.LANCZOS).filter(ImageFilter.GaussianBlur(9))   # behind it, the whole screen
            keep(ImageEnhance.Brightness(soft).enhance(0.55), PLACE_DIR / f'{job}_soft.webp', 82)
            keep(ImageOps.fit(im, (560, 260), Image.LANCZOS), OUT / f'card_{job}.webp', 80)
        else:
            keep(ImageOps.fit(im, (400, 300) if name.startswith('card') else (940, 600), Image.LANCZOS), OUT / f'{name}.webp', 80)
    sheet_of_things()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('do', choices=('draw', 'pack'))
    ap.add_argument('names', nargs='*')
    ap.add_argument('--seeds', default='1,2,3,4')
    a = ap.parse_args()
    if a.do == 'draw':
        draw(a.names or [*PLACES, *THINGS], [int(s) for s in a.seeds.split(',')])
    else:
        pack()


if __name__ == '__main__':
    main()
