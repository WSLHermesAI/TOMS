#!/usr/bin/env python3
"""paint_people.py -- paints the pictures the town's 3D people are made from (docs/engine/29_3D_HERO.md section 9).

    python tools/model3d/paint_people.py [baker] [village_boy] [blacksmith] [mira] [--seeds 1 2]      (all of them without a name)

Each is the hero's own picture repainted as somebody else by Qwen Image in ComfyUI (it must be running, or make_model.py's way of
starting it is used): the same painter's hand, and the same pose, arms and legs apart, which the skeleton needs.
Writes Build/art_out/people/<name>_<seed>.png. The next step is make_model.py with the picture you like.
"""
import argparse
import json
import time
import urllib.parse

from make_model import ROOT, answering, ask, start_server, upload

HERO = ROOT / 'Build' / 'art_out' / 'hero3' / 'pictures' / 'hero_b1.png'
OUT = ROOT / 'Build' / 'art_out' / 'people'
POSE = ('A character sheet front view for 3D modelling, in the same painting style as the picture and in the same A-pose: both arms straight, held out '
        'sideways and slightly down, far from the body, with wide white gaps between each arm and the body; both hands closed into fists, empty. Legs '
        'straight and apart with a clear white gap between them. Replace the person by a completely different one: ')
END = ' Nothing in the hands. No shadow, no ground. Clean even light, full body in frame, plain white background.'
PEOPLE = {
    'baker': 'a cheerful plump middle-aged village baker with rosy cheeks, a friendly smile, a short brown moustache and a tall white chef hat, a white '
             'double-breasted baker shirt with rolled-up sleeves, a red neckerchief, a white apron that ends above the knees and is dusted with flour, brown trousers, brown shoes.',
    'village_boy': 'a cheeky happy little village boy of eight, small with a big head and short legs, messy grey-brown bowl-cut hair, a wide grin with a missing '
                   'tooth, a patched dark red vest over a cream long-sleeved shirt, brown knee-length trousers with a patch, grey socks, brown shoes.',
    'blacksmith': 'a stocky broad-shouldered middle-aged village blacksmith with a big head, a warm proud smile, short reddish brown hair, a full reddish brown beard, '
                  'strong bare arms, a cream sleeveless shirt, a bright red leather apron with a square bib that ends above the knees, a wide brown belt, '
                  'brown leather wrist bands, grey-brown trousers, heavy dark red-brown boots.',
    'mira': 'a determined young squire girl with a confident smile, long auburn hair tied in a high ponytail, a dark green padded tunic that ends at the '
            'knees with a brown leather chest guard, one steel shoulder plate, brown leather gloves, dark brown trousers, tall brown boots.',
}


def node(kind, **inputs):
    return {'class_type': kind, 'inputs': inputs}


def graph(picture, text, seed):
    return {
        '1': node('UNETLoader', unet_name='qwen-image-2.1-turbo-int8_convrot.safetensors', weight_dtype='default'),
        '2': node('CLIPLoader', clip_name='qwen3vl_8b_int8_convrot.safetensors', type='qwen_image', device='default'),
        '3': node('VAELoader', vae_name='qwen_image_2.1_vae_bf16.safetensors'),
        '4': node('LoadImage', image=picture),
        '5': node('TextEncodeQwenImage21', **{'clip': ['2', 0], 'vae': ['3', 0], 'prompt': text, 'negative_prompt': '', 'resolution': 1024, 'images.image_1': ['4', 0]}),
        '6': node('QwenImage21Cache', model=['1', 0], device='auto', dtype='default'),
        '7': node('ManualSigmas', sigmas='1.0, 0.978453, 0.95418, 0.926626, 0.89508, 0.845148, 0.704534, 0.414568, 0'),
        '8': node('KSamplerSelect', sampler_name='euler'),
        '9': node('RandomNoise', noise_seed=seed),
        '10': node('CFGGuider', model=['6', 0], positive=['5', 0], negative=['5', 1], cfg=1),
        '11': node('SamplerCustomAdvanced', noise=['9', 0], guider=['10', 0], sampler=['8', 0], sigmas=['7', 0], latent_image=['5', 2]),
        '12': node('VAEDecode', samples=['11', 0], vae=['3', 0]),
        '13': node('SaveImage', images=['12', 0], filename_prefix='people/p'),
    }


def paint(jobs):
    """Each job: (the file to write, the picture it starts from, the words, a number that varies it)."""
    if not answering():
        start_server()
    sources, asked = {}, []
    for target, source, text, seed in jobs:
        if source not in sources:
            sources[source] = upload(source)
        body = json.dumps({'prompt': graph(sources[source], text, seed)}).encode()
        asked.append((target, json.loads(ask('/prompt', body, {'Content-Type': 'application/json'}))['prompt_id']))
    for target, job in asked:
        done = {}
        while job not in done:
            time.sleep(0.5)
            done = json.loads(ask('/history/' + job))
        out = done[job]
        if out['status']['status_str'] != 'success':
            raise SystemExit('%s: %s' % (target.name, str(out['status'])[-700:]))
        image = out['outputs']['13']['images'][0]
        target.write_bytes(ask('/view?' + urllib.parse.urlencode({k: image[k] for k in ('filename', 'subfolder', 'type')})))
        print(target, flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='*', metavar='name', help=', '.join(PEOPLE))
    p.add_argument('--seeds', nargs='*', type=int, default=[1, 2])
    a = p.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    paint([(OUT / ('%s_%d.png' % (name, seed)), HERO, POSE + PEOPLE[name] + END, seed) for name in a.names or PEOPLE for seed in a.seeds])


if __name__ == '__main__':
    main()
