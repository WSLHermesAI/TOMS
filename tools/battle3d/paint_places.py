#!/usr/bin/env python3
"""paint_places.py -- the far view of each battle place, painted by AI on this PC (docs/gameplay/42_MODERN_BATTLE.md section 4).

    python tools/battle3d/paint_places.py [village] [forest] ... [--seeds 1,2,3]        (every place without a name)

ComfyUI (127.0.0.1:8188), SDXL. Writes Build/art_out/places/<place>_<seed>.png; make_places.py takes the one named in its CHOSEN
and puts it on an arc behind the place's 3D things.
"""
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Build' / 'art_out' / 'places'
SIZE = (1536, 640)

VIEWS = {
    'village': 'medieval village burning at dusk, broken timber houses in silhouette, thatched roofs on fire, smoke columns, orange glow on the horizon, dark violet evening sky with clouds',
    'forest': 'deep enchanted forest, giant mossy trees, soft green light beams falling through leaves, misty distance, ferns',
    'crypt': 'vast underground crypt hall, rows of stone pillars and arches fading into blue mist, stone sarcophagi, pale blue candle light, dark ceiling',
    'cave': 'huge underground cavern, stone columns and stalactites, teal glowing mushrooms far away, still underground lake, dark ceiling',
    'crystal': 'crystal cavern sanctum, giant violet and cyan crystals glowing softly, tall temple columns of pale stone, dark purple distance',
    'shadow': 'dark throne realm, black jagged towers and floating rocks, torn violet sky with a glowing rift, purple fire far away',
    'lava': 'volcanic land, black mountains, rivers and falls of glowing lava, red smoke sky',
    'sand': 'desert temple ruins at golden sunset, huge sandstone columns and statues, dunes, dust haze',
    'ice': 'frozen valley at night, tall ice cliffs and snowy pines, green aurora in a starry sky',
    'ocean': 'tropical sea on a bright sunny day, turquoise water to the horizon, small green palm islands and rock arches far away, a sailing ship, big white clouds, blue sky',
    'sky': 'heavenly realm high above the clouds, endless sea of white clouds, floating islands with waterfalls and white marble temples far away, bright blue sky, golden sunlight',
}
STYLE = 'wide panoramic game background, hand painted fantasy matte painting, stylized, clean shapes, soft atmospheric depth, flat empty ground in front, eye level horizon in the middle, no characters'
NEGATIVE = 'people, person, character, animal, monster, text, watermark, logo, signature, frame, border, photo, close-up object, split image, collage'


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('places', nargs='*', metavar='place', help=', '.join(VIEWS))
    ap.add_argument('--seeds', default='1,2')
    a = ap.parse_args()
    sys.path[:0] = [str(ROOT / 'tools' / 'art'), str(ROOT / 'tools' / 'stage3d')]
    from make_brawler_art import run
    from paint_looks import wait_for_server, workflow
    wait_for_server()
    OUT.mkdir(parents=True, exist_ok=True)
    for place in a.places or VIEWS:
        for seed in map(int, a.seeds.split(',')):
            w = workflow('', seed, 'place_%s_%d' % (place, seed))
            w['2']['inputs']['text'] = VIEWS[place] + ', ' + STYLE
            w['3']['inputs']['text'] = NEGATIVE
            w['4']['inputs'].update(width=SIZE[0], height=SIZE[1])
            run(w)[0].convert('RGB').save(OUT / ('%s_%d.png' % (place, seed)))
            print('painted %s_%d.png' % (place, seed), flush=True)


if __name__ == '__main__':
    main()
