#!/usr/bin/env python3
"""paint_real_places.py -- the far view of a battle place in the realistic look (docs/engine/34_REALISTIC_ART.md R3), painted on this PC.

    python tools/battle3d/paint_real_places.py [village] [lava] [--seeds 1 2 3]

ComfyUI (127.0.0.1:8188), Z-Image Turbo, then four times as big by RealESRGAN. Writes Build/art_out/places/real_<place>_<seed>.png;
make_real_places.py takes the one named there and puts it on an arc behind the place's 3D things, and makes the place's light from it.
"""
import argparse
import json
import sys
import time
import urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools' / 'model3d'))
from paint_people import answering, ask, start_server  # noqa: E402

OUT = ROOT / 'Build' / 'art_out' / 'places'
SIZE = (1536, 960)
VIEWS = {
    'village': 'Cinematic wide photograph of a burning medieval mountain village at sunset, seen from a muddy open square. The sun sits low on the horizon in the left third of the picture, '
               'behind soft layered blue-purple hills, glowing yellow-orange. In the middle distance a row of ruined wooden watchtowers and steep-roofed timber houses, black in silhouette, '
               'charred beams, torn dark red cloth banners, small fires burning in windows and on roofs, more of them and taller on the right. Thick dark smoke rises from the right side. '
               'A huge dramatic evening sky fills the upper two thirds: heavy grey-violet clouds lit orange and red from below, dark at the top. The lowest part is dark empty wet mud. '
               'No people, no animals. Photorealistic, natural light, fine detail, shot on a 24 mm lens, deep dusk colours, film still.',
    'lava': 'Cinematic fantasy film still, a volcanic underworld at dusk, everything bathed in deep crimson and orange light. A vast flooded plain of glowing molten lava with islands of low black '
            'rock reaches into the distance under a thick red haze. Behind it, filling the width, a huge dark jagged mountain ridge, hazy and layered, with one thin tall bright waterfall of lava falling '
            'from its high cliff a little right of the middle. At the far left and far right edges gigantic near-vertical dark rock cliffs rise out of the top of the picture with thin streams of glowing '
            'lava running down them. Heavy smoky clouds of dark maroon and dusty red fill the sky, glowing pale orange and peach at the upper right where the low sun is hidden. The lowest part is flat '
            'black cracked rock. No people, no animals, no buildings, no blue. Photorealistic, volumetric light, strong atmospheric depth, fine detail, 35 mm lens, filmic colour grading.',
}


def node(kind, **inputs):
    return {'class_type': kind, 'inputs': inputs}


def graph(text, seed):
    return {
        '1': node('UNETLoader', unet_name='z_image_turbo_bf16.safetensors', weight_dtype='default'),
        '2': node('CLIPLoader', clip_name='qwen_3_4b.safetensors', type='lumina2', device='default'),
        '3': node('VAELoader', vae_name='ae.safetensors'),
        '4': node('ModelSamplingAuraFlow', model=['1', 0], shift=3.0),
        '5': node('CLIPTextEncode', clip=['2', 0], text=text),
        '6': node('ConditioningZeroOut', conditioning=['5', 0]),
        '7': node('EmptySD3LatentImage', width=SIZE[0], height=SIZE[1], batch_size=1),
        '8': node('KSampler', model=['4', 0], positive=['5', 0], negative=['6', 0], latent_image=['7', 0], seed=seed, steps=9, cfg=1.0, sampler_name='res_multistep', scheduler='simple', denoise=1.0),
        '9': node('VAEDecode', samples=['8', 0], vae=['3', 0]),
        '10': node('UpscaleModelLoader', model_name='RealESRGAN_x4plus.safetensors'),
        '11': node('ImageUpscaleWithModel', upscale_model=['10', 0], image=['9', 0]),
        '12': node('ImageScale', image=['11', 0], upscale_method='lanczos', width=4096, height=2560, crop='disabled'),
        '13': node('SaveImage', images=['12', 0], filename_prefix='places/p'),
    }


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('places', nargs='*', metavar='place', help=', '.join(VIEWS))
    p.add_argument('--seeds', nargs='*', type=int, default=[1, 2, 3])
    a = p.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    if not answering():
        start_server()
    jobs = []
    for place in a.places or VIEWS:
        for seed in a.seeds:
            body = json.dumps({'prompt': graph(VIEWS[place], seed)}).encode()
            jobs.append((OUT / ('real_%s_%d.png' % (place, seed)), json.loads(ask('/prompt', body, {'Content-Type': 'application/json'}))['prompt_id']))
    for target, job in jobs:
        done = {}
        while job not in done:
            time.sleep(0.5)
            done = json.loads(ask('/history/' + job))
        if done[job]['status']['status_str'] != 'success':
            raise SystemExit('%s: %s' % (target.name, str(done[job]['status'])[-700:]))
        image = done[job]['outputs']['13']['images'][0]
        target.write_bytes(ask('/view?' + urllib.parse.urlencode({k: image[k] for k in ('filename', 'subfolder', 'type')})))
        print(target, flush=True)


if __name__ == '__main__':
    main()
