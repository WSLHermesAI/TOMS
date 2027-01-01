#!/usr/bin/env python3
"""refine_model.py -- a sharper model from a TRELLIS.2 one with Direct3D-V3 1.1, on the skeleton it already had (docs/engine/28_AI_3D_MODELS.md section 10).

    python tools/model3d/refine_model.py hero leo gearjaw vorkath ...  [--again] [--triangles n] [--seed n]      (all of them without a name)

For each: the full model and its picture -> the shape and the colours made again, finer -> a light copy with the fine shape in its normal
map -> the skeleton of the light copy before, held by the new skin. The new model stands exactly where the old one did, so the clips and
the settings in make_actors_3d.py stay as they are. The next step is make_actors_3d.py <name>.

Reads and writes Build/art_out/models/. What it replaces is kept in Build/art_out/models/before_refine/, and is what it always starts from.
Needs the second, newer ComfyUI at port 8190 (TOMS_NEW_COMFY, default D:/Work/AI/ComfyUI-d3d); it is started when it does not answer.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

import make_model as maker
from lighten import blender
from make_bosses import CHOSEN
from paint_bosses import BOSSES, OUT as PICTURES

MODELS = maker.OUT
KEPT, WORK = MODELS / 'before_refine', MODELS / 'refine'
HERO = MODELS.parent / 'hero4'
# full: the TRELLIS.2 model; light, rigged: the copies to replace; face: a painted front view, its middle (x, height) and width in the model
JOBS = {
    'hero': {'full': 'hero_v2', 'light': 'hero_v2_30000', 'rigged': 'hero_v2_rigged', 'picture': HERO / 'a_2_kind.png', 'triangles': 30000,
             'face': [HERO / 'face_a_1.png', 0.0, 0.38, 0.26]},
    'leo': {'full': 'hero_grown', 'light': 'hero_grown_30000', 'rigged': 'hero_grown_rigged', 'picture': HERO / 'grown_3_kind.png', 'triangles': 30000,
            'face': [HERO / 'face_grown_a_1.png', 0.0, 0.41, 0.20]},
    **{n: {'full': 'boss_' + n, 'light': 'boss_%s_14000' % n, 'rigged': 'boss_%s_rigged' % n, 'picture': PICTURES / ('%s_%d.png' % (n, CHOSEN.get(n, 1))),
           'triangles': 20000} for n in BOSSES},
    # the realistic Thicketoad (docs/engine/34): a copy of today's model is its start, and today's stays as it is
    'thicketoad_real': {'full': 'toad_arms', 'light': 'toad_real_3000', 'rigged': 'toad_real_rigged', 'picture': MODELS.parent / 'real' / 'toad' / 'real_1.png', 'triangles': 50000},
    'mossling_real': {'full': 'mon_mossling', 'light': 'mossling_real_800', 'rigged': 'mossling_real_rigged', 'picture': PICTURES / 'mossling_real_3.png', 'triangles': 24000},
}
SIDES = ('back', 'left', 'right')
# whose sides take the picture's colours by histogram: what the front teaches corner by corner went wrong there (white fur yellow, gold purple)
BY_HISTOGRAM = {'golem', 'slime_king', 'hoardmaw', 'gravewarden', 'vorkath', 'bat_matron', 'cragtortle'}


def in_blender(*args):
    done = subprocess.run([blender(), '-b', '--factory-startup', '--python-exit-code', '1', '-P', str(Path(__file__).with_name('refine_blender.py')), '--', *map(str, args)],
                          capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=1200)
    if 'REFINE done' not in done.stdout:
        raise RuntimeError('Blender could not do it:\n' + (done.stdout + done.stderr)[-2500:])
    return [l[7:] for l in done.stdout.splitlines() if l.startswith('REFINE ') and 'done' not in l]


def cut_out(image):
    """The figure of a picture on a white ground (or on nothing), its box filled: colours and where it is."""
    image = image.convert('RGBA')
    a = np.asarray(image, float)
    here = (a[..., 3] > 128) & (a[..., :3].min(-1) < 236)
    ys, xs = np.nonzero(here)
    box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1)
    size = (512, 512)
    return np.asarray(image.convert('RGB').crop(box).resize(size, Image.LANCZOS), float), np.asarray(Image.fromarray(here).crop(box).resize(size)) > 0


def only_the_head(source, target):
    """The painted face without its white ground, which else lands on the neck and behind the ears."""
    image = Image.open(source).convert('RGB')
    white = (np.asarray(image).min(-1) > 215).astype(np.uint8) * 255
    ground = Image.fromarray(np.pad(white, 1, constant_values=255)).copy()   # (what of the white is joined to the edge, so not the eyes)
    ImageDraw.floodfill(ground, (0, 0), 128)
    here = Image.fromarray(((np.asarray(ground)[1:-1, 1:-1] != 128) * 255).astype(np.uint8))
    image.putalpha(here.filter(ImageFilter.MinFilter(13)).filter(ImageFilter.GaussianBlur(3)))
    image.save(target)
    return target


def by_histogram(name, folder, picture):
    """side_pictures, simpler: each of red, green and blue is moved so that the old front would have as much of each value as the picture has."""
    old, old_here = cut_out(Image.open(folder / 'front.png'))
    new, new_here = cut_out(Image.open(picture))
    steps = np.linspace(0, 1, 257)
    out = {}
    for side in SIDES:
        pixels = np.asarray(Image.open(folder / (side + '.png')).convert('RGBA'), float).copy()
        for c in range(3):
            have, want = np.quantile(old[old_here][:, c], steps), np.quantile(new[new_here][:, c], steps)
            pixels[..., c] = (pixels[..., c] + np.interp(pixels[..., c], have + steps * 1e-6, want)) / 2   # half of the way: all of it tints gold and white
        out[side] = folder / ('%s_%s.png' % (name, side))
        Image.fromarray(pixels.astype(np.uint8)).save(out[side])
    return out


def side_pictures(name, folder, picture):
    """The old model from the back and the sides, in the picture's colours: what the picture does not show comes out plain, or takes the light
    painted along its edge. Which colour becomes which is learnt from the front, where both are seen."""
    old, old_here = cut_out(Image.open(folder / 'front.png'))
    new, new_here = cut_out(Image.open(picture))
    both = old_here & new_here
    edge = both.copy()   # not the edge: they do not meet there, and that is where the painted light is
    for _ in range(14):
        edge = edge & np.roll(edge, 1, 0) & np.roll(edge, -1, 0) & np.roll(edge, 1, 1) & np.roll(edge, -1, 1)
    a, b = old[edge], new[edge]
    pick = np.random.default_rng(1).permutation(len(a))[:6000]
    a, b = a[pick], b[pick]
    bright = np.linalg.norm(a, axis=1, keepdims=True) + 1e-6
    tints, shares = np.concatenate([a / bright, bright / 1500], 1), b / bright
    out = {}
    for side in SIDES:
        image = Image.open(folder / (side + '.png')).convert('RGBA')
        pixels = np.asarray(image, float).copy()
        colours = pixels[..., :3].reshape(-1, 3)
        few, back = np.unique((colours // 6).astype(int), axis=0, return_inverse=True)
        centre = few * 6 + 3.0
        light = np.linalg.norm(centre, axis=1)
        # alike in tint first, in brightness second: a dark blue back becomes what the bright blue front became, darker
        mine = np.concatenate([centre / light[:, None], light[:, None] / 1500], 1)
        changed = np.empty_like(centre)
        for i in range(0, len(centre), 512):
            d = ((mine[i:i + 512, None] - tints[None]) ** 2).sum(-1)
            near = np.argpartition(d, 200, 1)[:, :200]
            share = np.median(shares[near], 1)
            grey = np.clip((0.25 - np.ptp(centre[i:i + 512], axis=1) / centre[i:i + 512].max(1)) / 0.1, 0, 1)[:, None]   # white stays white: no tint from a painted shadow
            share = share * (1 - grey) + share.mean(1, keepdims=True) * grey
            changed[i:i + 512] = share * light[i:i + 512, None]
        changed *= np.minimum(1, 245 / changed.max(1, keepdims=True))
        pixels[..., :3] = np.clip(changed[back.ravel()] + (colours - centre[back.ravel()]) * 0.7, 0, 255).reshape(pixels.shape[:2] + (3,))
        out[side] = folder / ('%s_%s.png' % (name, side))
        Image.fromarray(pixels.astype(np.uint8)).save(out[side])
    return out


def graph(name, coarse, picture, sides, triangles, seed):
    """ComfyUI's own workflow (3d_direct3d_v3_refine) with its settings, the colours after it, and a light copy."""
    given = maker.COMFY / 'input'
    (given / '3d').mkdir(parents=True, exist_ok=True)

    def put(source, place=''):
        shutil.copyfile(source, given / place / ('toms_%s_%s' % (name, Path(source).name)))
        return (place + '/' if place else '') + 'toms_%s_%s' % (name, Path(source).name)
    g = {}

    def node(key, kind, **inputs):
        g[key] = {'class_type': kind, 'inputs': inputs}
        return [key, 0]
    node('file', 'Load3DAdvanced', model_file=put(coarse, '3d'), viewport_state='', width=1024, height=1024)
    mesh = node('mesh', 'Get3DComponents', model_3d=['file', 0])
    node('ground', 'LoadBackgroundRemovalModel', bg_removal_name='birefnet.safetensors')
    front = {'front_image': node('front', 'LoadImage', image=put(picture)), 'front_mask': node('front_mask', 'RemoveBackground', image=['front', 0], bg_removal_model=['ground', 0])}
    reader = node('reader', 'CLIPVisionLoader', clip_name='dino_v3_vit_h_bf16.safetensors')
    last = 'shape'
    node('shape', 'Direct3DV3Conditioning', clip_vision=reader, resolution='512', mesh=mesh, **front)
    for size in ('512', '1024', '1536'):
        model = node('model' + size, 'UNETLoader', unet_name='direct3d_v3_1.1_%s_int8_convrot.safetensors' % size, weight_dtype='default')
        if size == '1536':
            model = node('attention', 'ModelAttentionBackend', model=model, attention='comfy kitchen attention')
        model = node('cfg' + size, 'CFGOverride', model=model, cfg=4.0, start_percent=0.1, end_percent=0.9)
        if size != '512':
            node('up' + size, 'Direct3DV3UpsampleStage', positive=[last, 0], samples=samples, resolution=size)
            last = 'up' + size
        samples = node('sample' + size, 'KSampler', model=model, positive=[last, 0], negative=[last, 1], latent_image=[last, 2], seed=seed, steps=15, cfg=1.0,
                       sampler_name='lcm', scheduler='simple', denoise=1.0)
    raw = node('raw', 'Direct3DV3Decode', samples=samples)
    # closed, or the light copy has holes; at the workflow's own 384 the face is gone
    closed = node('closed', 'RemeshMesh', mesh=raw, resolution=1024, sign_mode='solid', **{'sign_mode.fill': 20, 'sign_mode.qef': False}, band=2.5, project_back=0, fix_poles=False,
                  smooth_iters=4, drop_small_components=0.01, precluster_max_verts=20000000)
    fine = node('fine', 'DecimateMesh', mesh=closed, target_face_count=1000000, placement_mode='midpoint')
    less = node('less', 'DecimateMesh', mesh=fine, target_face_count=triangles, placement_mode='qem',
                **{'placement_mode.line_quadric_weight': 0.0, 'placement_mode.feature_edge_quadric_weight': 0.0, 'placement_mode.feature_edge_min_dihedral_deg': 30.0, 'placement_mode.clamp_v_to_edge': True})
    light = node('light', 'UnwrapMesh', mesh=less, segmenter='pec', resolution=2048, padding=3, weld_distance=0.0)
    seen = dict(front)
    for side, path in sides.items():
        seen[side + '_image'] = node(side, 'LoadImage', image=put(path))
        seen[side + '_mask'] = node(side + '_mask', 'InvertMask', mask=[side, 1])   # (LoadImage's mask is what is empty)
    node('paint', 'Direct3DV3TextureConditioning', clip_vision=reader, mesh=fine, **seen)
    painter = node('painter', 'UNETLoader', unet_name='direct3d_v3_1.1_texture_1024_int8_convrot.safetensors', weight_dtype='default')
    painted = node('painted', 'KSampler', model=painter, positive=['paint', 0], negative=['paint', 1], latent_image=['paint', 2], seed=seed, steps=15, cfg=2.0,
                   sampler_name='euler', scheduler='simple', denoise=1.0)
    colour = node('colour', 'Direct3DV3BakeTexture', samples=painted, mesh=light, texture_size=2048)
    normal = node('normal', 'BakeNormalMapFromMesh', low_poly=light, high_poly=fine, resolution=2048, cage_distance=0.01, ignore_backfaces=True)
    done = node('done', 'ApplyTextureToMesh', mesh=light, base_color=colour, normal_map=normal)
    node('save', 'SaveGLB', mesh=done, filename_prefix='toms_refine/' + name)
    return g


def finish(name, job, made):
    """On the processor: the face, and the skeleton."""
    said = []
    if 'face' in job:
        said += in_blender('face', made, made.with_name(name + '_face.glb'), only_the_head(job['face'][0], made.with_name('face.png')), *job['face'][1:])
        made = made.with_name(name + '_face.glb')
    rigged = made.with_name(name + '_rigged.glb')
    said += in_blender('rig', KEPT / (job['light'] + '.glb'), KEPT / (job['rigged'] + '.glb'), made, rigged)
    stem = job['light'].rsplit('_', 1)[0]
    shutil.copyfile(made, MODELS / ('%s_%d.glb' % (stem, job['triangles'])))
    shutil.copyfile(rigged, MODELS / (job['rigged'] + '.glb'))
    game = {'hero': 'hero_battle', 'leo': 'leo_battle'}.get(name, 'boss_' + name)
    for old in (MODELS / 'metal').glob(game + '*.png'):   # make_metal.py's bakes lie on the old layout
        if old.stem in (game, game + '_shade', game + '_painting'):
            old.unlink()
    return '%s: ' % name + '; '.join(said)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='*', metavar='name', help=', '.join(JOBS))
    p.add_argument('--again', action='store_true', help='make them anew, also when made before')
    p.add_argument('--triangles', type=int)
    p.add_argument('--seed', type=int, default=2026, help='another number: another try')
    a = p.parse_args()
    if any(n not in JOBS for n in a.names):
        p.error('unknown name; known: ' + ', '.join(JOBS))
    maker.SERVER = 'http://127.0.0.1:8190'
    maker.COMFY = Path(os.environ.get('TOMS_NEW_COMFY', 'D:/Work/AI/ComfyUI-d3d'))
    maker.VENV_PY = maker.COMFY / '.venv' / 'Scripts' / 'python.exe'
    if not maker.answering():
        maker.start_server()
    KEPT.mkdir(parents=True, exist_ok=True)
    failed = []
    with ThreadPoolExecutor(3) as pool:
        ends = {}
        for name in a.names or JOBS:
            job, folder = dict(JOBS[name]), WORK / name
            job['triangles'] = a.triangles or job['triangles']
            folder.mkdir(parents=True, exist_ok=True)
            for part in ('light', 'rigged'):
                if not (KEPT / (job[part] + '.glb')).is_file():
                    shutil.copyfile(MODELS / (job[part] + '.glb'), KEPT / (job[part] + '.glb'))
            made, start = folder / (name + '.glb'), time.time()
            try:
                if a.again or not made.is_file():
                    in_blender('views', MODELS / (job['full'] + '.glb'), folder)
                    sides = (by_histogram if name in BY_HISTOGRAM else side_pictures)(name, folder, job['picture'])
                    glb, seconds = maker.run(graph(name, MODELS / (job['full'] + '.glb'), job['picture'], sides, job['triangles'], a.seed))
                    made.write_bytes(glb)
                    print('%s: made in %.0f s (%.0f s with its pictures)' % (name, seconds, time.time() - start), flush=True)
                ends[name] = pool.submit(finish, name, job, made)
            except (SystemExit, RuntimeError, subprocess.TimeoutExpired) as e:
                failed.append(name)
                print('%s: FAILED: %s' % (name, e), flush=True)
        for name, end in ends.items():
            try:
                print(end.result(), flush=True)
            except (RuntimeError, subprocess.TimeoutExpired) as e:
                failed.append(name)
                print('%s: FAILED: %s' % (name, e), flush=True)
    sys.exit('failed: ' + ', '.join(failed) if failed else 0)


if __name__ == '__main__':
    main()
