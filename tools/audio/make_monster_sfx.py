#!/usr/bin/env python3
"""make_monster_sfx.py -- what a monster sounds like (docs/gameplay/42_MODERN_BATTLE.md section 9), by plain maths as make_sfx.py:

    hit_<material>_1..3     what it is made of, under the weapon's own sound: battle.json "materials"
    cry_<voice>_1..2        hurt badly      die_<voice>     it falls      roar_<voice>    its shout: battle.json "voices"
    heartbeat               the hero nearly beaten: battle.json "music" "lowHp"

    python tools/audio/make_monster_sfx.py              all, into Build/art_out/audio/sfx to listen to
    python tools/audio/make_monster_sfx.py --to-game    into assets/media/sfx, and their keys into resources.json
                                                        (then: python tools/make_res_keys.py)
A variation is the same recipe with another seed and a slightly other pitch.
"""
import argparse
import copy
import re
from concurrent.futures import ProcessPoolExecutor

import make_sfx

NOISE, SINE, SAW, SQUARE = 'noise', 'sine', 'saw', 'square'


def s(wave, ms, gain, pitch=None, **more):
    out = {'wave': wave, 'ms': ms, 'gain': gain, **more}
    if pitch:
        out['pitch'] = pitch
    return out


MATERIALS = {
    'jelly': [s(SINE, 170, 0.9, [210, 70], curve=1.6), s(NOISE, 130, 0.5, low=[1500, 350], curve=2.4), s(SINE, 120, 0.5, [330, 150], at=60, curve=2)],
    'flesh': [s(SINE, 130, 1.0, [150, 55], curve=2), s(NOISE, 90, 0.7, low=[1700, 500], curve=3), s(NOISE, 45, 0.3, high=1200, low=4200, curve=3)],
    'stone': [s(NOISE, 100, 0.9, low=[2600, 700], curve=3), s(SINE, 120, 0.8, [120, 60], curve=2), s(NOISE, 260, 0.28, at=70, low=[2200, 900], high=500, curve=1.6), s(SQUARE, 40, 0.2, [420, 260], curve=3)],
    'metal': [s(SINE, 520, 0.45, [1870, 1850], curve=3), s(SINE, 460, 0.35, [2790, 2770], curve=3.4), s(SINE, 380, 0.25, [4310, 4300], curve=4), s(NOISE, 50, 0.8, high=1800, curve=3), s(SINE, 110, 0.6, [190, 90], curve=2)],
    'bone': [s(SQUARE, 45, 0.5, [900, 620], low=3500, curve=3), s(NOISE, 50, 0.7, high=900, low=5000, curve=3), s(SQUARE, 40, 0.3, [1250, 900], at=55, low=3800, curve=3), s(SQUARE, 35, 0.2, [760, 560], at=105, low=3200, curve=3)],
    'ghost': [s(SINE, 420, 0.7, [620, 300], attack=25, curve=1.6), s(SINE, 420, 0.4, [655, 312], attack=25, curve=1.6), s(NOISE, 380, 0.4, low=[3000, 700], high=500, attack=30, curve=1.7)],
    'crystal': [s(SINE, 420, 0.5, [2350, 2340], curve=3), s(SINE, 360, 0.4, [3520, 3500], at=18, curve=3), s(SINE, 330, 0.3, [4700, 4680], at=45, curve=3.4), s(NOISE, 170, 0.5, high=3000, curve=2.6)],
    'wood': [s(SQUARE, 60, 0.5, [310, 210], low=1700, curve=3), s(SINE, 110, 0.9, [240, 130], curve=2.2), s(NOISE, 170, 0.35, at=25, high=900, low=3800, curve=2.4)],
}
# a voice: [pitch, how rough, how breathy]; its cry, its fall and its roar are made from them
VOICES = {
    'beast': (170, SAW, 0.45), 'small': (620, SQUARE, 0.12), 'jelly': (330, SINE, 0.25), 'stone': (74, SAW, 0.9),
    'ghost': (470, SINE, 0.7), 'bug': (260, SQUARE, 0.55), 'demon': (96, SAW, 0.6), 'human': (210, SAW, 0.3), 'machine': (120, SQUARE, 0.35),
}


def voice(name, kind):
    f, wave, air = VOICES[name]
    b = {'low': [min(5200, f * 14), min(2600, f * 5)]} if wave != SINE else {}
    if kind == 'cry':
        return [s(wave, 240, 0.7, [f * 1.55, f * 0.95], attack=12, curve=1.7, **b), s(SINE, 230, 0.5, [f * 1.57, f * 0.93], attack=12, curve=1.6),
                s(NOISE, 200, air, low=[f * 12, f * 4], attack=10, curve=2)]
    if kind == 'die':
        return [s(wave, 620, 0.7, [f * 1.4, f * 0.42], attack=15, curve=1.4, **b), s(SINE, 640, 0.55, [f * 1.42, f * 0.4], attack=15, curve=1.4),
                s(NOISE, 560, air, low=[f * 12, f * 2.5], attack=15, curve=1.6), s(SINE, 200, 0.7, [110, 45], at=430, curve=2)]
    return [s(wave, 900, 0.75, [f * 0.95, f * 0.5], attack=60, curve=1.4, **b), s(wave, 860, 0.4, [f * 0.99, f * 0.47], attack=80, curve=1.5, **b),
            s(NOISE, 850, max(0.35, air), low=[f * 14, f * 4], attack=50, curve=1.5), s(SINE, 1000, 0.6, [max(50, f * 0.5), 42], attack=30, curve=1.5)]


def turned(layers, k):
    """The same recipe, every pitch times k."""
    out = copy.deepcopy(layers)
    for one in out:
        if 'pitch' in one:
            one['pitch'] = [p * k for p in one['pitch']]
    return out


def everything():
    made = {f'hit_{m}_{i + 1}': (turned(layers, k), i + 1) for m, layers in MATERIALS.items() for i, k in enumerate((1.0, 0.9, 1.12))}
    for v in VOICES:
        made.update({f'cry_{v}_{i + 1}': (turned(voice(v, 'cry'), k), i + 1) for i, k in enumerate((1.0, 0.88))})
        made[f'die_{v}'] = (voice(v, 'die'), 1)
        made[f'roar_{v}'] = (voice(v, 'roar'), 1)
    made['heartbeat'] = ([s(SINE, 170, 1.0, [78, 44], attack=6, curve=1.8), s(SINE, 200, 0.75, [66, 40], at=230, attack=6, curve=1.8)], 1)
    return made


def make_one(job):
    name, (layers, seed), to_game = job
    make_sfx.write(name, make_sfx.render(layers, seed, make_sfx.GAME_PEAK if to_game else make_sfx.PEAK), make_sfx.GAME_SFX if to_game else make_sfx.OUT)


def add_keys(names):
    path = make_sfx.ROOT / 'assets' / 'media' / 'resources.json'
    text = path.read_bytes().decode('utf-8')
    nl = '\r\n' if '\r\n' in text else '\n'
    new = [n for n in names if f'"sfx.{n}"' not in text]
    after = re.search(r'    "sfx\.walk":[^\n]*\n', text)
    lines = ''.join(f'    {json_key(n)} {{ "type": "file",     "path": "sfx/{n}.ogg" }},{nl}' for n in new)
    path.write_bytes((text[:after.end()] + lines + text[after.end():]).encode('utf-8'))
    print(f'{len(new)} new keys')


def json_key(name):
    return f'"sfx.{name}":'.ljust(23)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--to-game', action='store_true')
    args = p.parse_args()
    made = everything()
    with ProcessPoolExecutor(6) as pool:
        list(pool.map(make_one, [(n, r, args.to_game) for n, r in made.items()]))
    if args.to_game:
        add_keys(made)


if __name__ == '__main__':
    main()
