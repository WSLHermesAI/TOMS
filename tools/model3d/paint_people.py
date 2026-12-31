#!/usr/bin/env python3
"""paint_people.py -- paints the pictures the town's 3D people are made from (docs/engine/29_3D_HERO.md section 9).

    python tools/model3d/paint_people.py [baker] [village_boy] [healer] ... [--seeds 1 2]      (all of them without a name)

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
    'villager': 'a kind old village elder man with a long white beard and bushy white eyebrows, a warm wise smile, a simple grey hood pushed back, a dark red knee-length robe-coat with a '
                'wide light grey stripe down the front and a rope belt, loose grey trousers, simple brown leather shoes.',
    'weapon_master': 'a strong upright old retired hero man with thick swept-back silver grey hair, a short grey beard, a scar on one cheek and a stern friendly look, a dark red '
                     'coat to the hips over a cream shirt, a brown leather chest strap, a dark blue sash, dark red trousers, worn tall brown boots.',
    'healer': 'a gentle young woman healer with long dark red hair in two loose braids, a soft smile, a wide cream straw hat with a band of green leaves, a dark red knee-length dress '
              'under a clean grey-white apron, a small leather herb bag on the belt, brown stockings, brown ankle boots.',
    'chest_peddler': 'a sly funny young travelling trader man with shoulder-length dark red hair, a thin moustache and a big grin, a crooked pale grey-green top hat, a patched grey-green '
                     'long-sleeved jacket with many pockets, an orange scarf, baggy brown trousers, pointed brown shoes.',
    'cartographer': 'a neat clever woman cartographer about forty with short brown hair, round glasses and a curious look, a light brown travel coat to the hips with rolled map tubes on '
                    'the belt, a cream shirt, dark brown trousers, tall reddish brown boots.',
    'innkeeper': 'a hearty round middle-aged woman innkeeper with rosy cheeks and a broad warm smile, a big lilac purple head scarf, a bright red blouse with rolled-up sleeves, '
                 'a lilac collar, a purple knee-length skirt, a short cream apron, dark stockings, sturdy brown shoes.',
    'scholar': 'a thin absent-minded middle-aged man scholar with untidy grey-brown hair, square glasses and a little ink on the cheek, a dusty rose red short gown to the knees with '
               'wide cream trim, a cream shirt with a black ribbon tie, brown trousers, soft brown shoes.',
    'dwarf': 'a very short very broad proud dwarf man with a big head, an enormous white beard with two braids, thick eyebrows, a grey-purple steel cap, a dark purple tunic with a brick red '
             'shoulder cloak, a wide belt with a golden buckle, thick short legs, heavy iron-tipped boots.',
    'archer_scout': 'an alert slim young scout with an olive brown face, a leaf green hood worn up, a green leather tunic to the thighs, a brown belt with pouches, '
                    'brown arm guards, cream trousers, soft tall brown boots.',
    'miller': 'a sturdy cheerful miller man with a round face, a grey moustache and flour dust on cheeks and hair, a soft pale blue floppy cap, a pale blue shirt with rolled-up '
              'sleeves, a rust brown vest and rust brown trousers, brown shoes.',
    'weaver': 'an elegant quiet woman weaver with long straight pale lilac white hair, a gentle look, a dark grey short shawl, a deep crimson knee-length dress with a woven golden '
              'pattern at the hem, a golden belt, dark stockings, dark red shoes.',
    'fisherman': 'a lean weathered old fisherman man with a grey stubble beard and a calm smile, a floppy grey wide-brimmed hat, a cream shirt with rolled-up sleeves, brown braces, dark grey '
                 'trousers, tall red-brown rubber boots.',
    'tailor': 'a tidy slender man tailor with neatly combed silver grey hair and a small pointed beard, a tan jacket with a row of golden buttons, a white shirt, a yellow measuring tape round '
              'the neck, dark green knee breeches, white stockings, black buckle shoes.',
    'bran': 'a quiet broad-shouldered man about thirty with short messy grey-black hair, a scar across the nose and a sad gentle look, a dark red checked shirt with rolled-up sleeves, a grey wool cap, '
            'dark grey trousers, brown leather boots.',
    'farmer': 'a kind farmer man about forty, a father, with a tanned face, short brown hair and stubble, a wide golden brown straw hat, an orange brown shirt with rolled-up sleeves, grey-brown '
              'dungarees with a patch on the knee, brown boots.',
    'farmer_wife': 'a warm loving woman about forty, a mother, with auburn hair in a bun under a white head cloth, a soft smile, a cream blouse, a blue-grey knee-length dress, a '
                   'red-brown patterned short apron, brown stockings, brown shoes.',
    'children': 'a bright happy little village girl of seven, small with a big head and short legs, long reddish brown hair in two pigtails with ribbons, a big smile, a white blouse, a '
                'grey-blue pinafore dress to the knees, red-brown stockings, brown shoes.',
    'nia': 'a brave stubborn little girl of nine, small with a big head and short legs, dark brown hair in two short thick braids tied with yellow ribbons, big curious amber eyes, a determined '
           'little smile, a mustard yellow short hooded cape that ends at the elbows, a cream long-sleeved shirt, a dark teal knee-length tunic dress with small white stars sewn along the hem, a rope belt, '
           'dark brown leggings, sturdy brown ankle boots, a faint warm golden glow on both fists.',
    'liora': 'a brave gentle princess of about eighteen, long golden blonde hair loose behind the shoulders with a thin silver circlet and one small star jewel on the forehead, calm grey eyes, a soft '
             'smile, a rose pink knee-length royal dress with a fitted top, a high pale lilac grey collar and long sleeves, small silver stars embroidered along the hem, a narrow silver belt, white '
             'stockings, silver-grey ankle boots.',
    'kai': 'a proud loyal young royal knight of about twenty, no helmet, short messy auburn hair, a small scar on the chin and a confident half smile, polished silver-grey steel breastplate, round '
           'steel shoulder plates and arm guards, a dark red scarf at the neck, a dark red tunic skirt to the thighs under the armour, grey-purple trousers, dark red tall boots with steel shin plates.',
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
