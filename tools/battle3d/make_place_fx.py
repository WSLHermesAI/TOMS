"""make_place_fx.py -- what moves in the battle's 3D places (docs/gameplay/42_MODERN_BATTLE.md section 4), in battle.particle:

    place_smoke       a tall dark column of smoke, lit from below       place_fire        a wide fire: a burning roof
    place_embers      embers drifting through the air                   place_leaves      falling leaves
    place_beams       soft beams of light                               place_mist        mist lying on the ground
    place_drips       drops falling from a cave's ceiling               place_glints      slow lights over crystals
    place_purple      a purple fire                                     place_ash         ash and sparks rising
    place_dust        blown sand                                        place_snow        falling snow
    place_sea         sun on the waves and a little spray               place_sky         wisps of cloud and golden motes

100 px are a metre; battle.json "stages3d" "fires" puts them at their places. Only these effects are written: every other one in the
file stays as it is. Run again after changing one; open the file in particle_editor to look at it.
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'assets', 'media', 'fx', 'battle.particle')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'particle'))
from particle_file import f_save  # noqa: E402


def life(*steps):
    return [{'t': t, 'v': [r, g, b, a]} for t, r, g, b, a in steps]


IN_OUT = life((0, 1, 1, 1, 0), (0.2, 1, 1, 1, 1), (0.75, 1, 1, 1, 1), (1, 1, 1, 1, 0))


def emitter(name, most, rate, area, lives, speed, size, colours, sprite, way, spread, over=None, blend='add', order=0, **more):
    e = {'name': name, 'maxParticles': most, 'emission': {'rate': rate}, 'shape': {'type': 'box', 'size': list(area)}, 'life': list(lives), 'speed': list(speed),
         'direction': way, 'spread': spread, 'size': list(size), 'color': [list(c) for c in colours], 'sprite': 'fx:' + sprite,
         'overLife': {'color': over or IN_OUT}, 'render': {'blend': blend, 'order': order}}
    grow = more.pop('grow', None)
    if grow:
        e['overLife']['size'] = [{'t': 0, 'v': grow[0]}, {'t': 1, 'v': grow[1]}]
    e.update(more)
    return e


def flames(w, tall, low, high, rate=70):
    return [emitter('flame', 110, rate, (w, 12), (0.45, 0.8), (tall * 0.6, tall * 1.3), (tall * 0.45, tall * 0.8), (low, high), 'glow', -90, 14,
                    life((0, 1, 1, 0.85, 0.2), (0.15, 1, 1, 1, 1), (0.6, 1, 0.7, 0.6, 0.7), (1, 0.8, 0.35, 0.3, 0)), order=1, grow=(1, 0.25), rotation=[0, 360], forces={'drag': 1.0, 'gravity': [0, -70]}),
            emitter('sparks', 40, 12, (w, 10), (1.0, 2.2), (70, 180), (3, 7), (low, high), 'glow', -90, 30, order=2, forces={'drag': 0.9, 'gravity': [0, -30]})]


def effects():
    smoke = emitter('smoke', 60, 9, (90, 20), (4.5, 7.0), (75, 120), (110, 170), ([0.16, 0.12, 0.13, 0.5], [0.24, 0.15, 0.12, 0.45]), 'smoke', -84, 9,
                    life((0, 2.4, 1.1, 0.5, 0), (0.12, 1.8, 0.9, 0.55, 1), (0.4, 1, 1, 1, 0.85), (1, 0.8, 0.8, 1, 0)), 'normal', grow=(0.7, 3.4), rotation=[0, 360], spin=[-14, 14])
    leaf = [[0.55, 0.75, 0.2, 0.95], [0.85, 0.7, 0.2, 0.95]]
    return {
        'place_smoke': [smoke],
        'place_fire': flames(150, 95, [1, 0.62, 0.22, 0.9], [1, 0.42, 0.10, 0.85]),
        'place_embers': [emitter('embers', 90, 15, (1500, 500), (3.0, 6.0), (25, 80), (3, 7), ([1, 0.7, 0.25, 1], [1, 0.42, 0.12, 1]), 'glow', -65, 40, forces={'drag': 0.2, 'gravity': [6, -6]})],
        'place_leaves': [emitter('leaves', 40, 5, (1400, 60), (5.0, 8.0), (35, 65), (9, 15), leaf, 'spark', 75, 30, blend='normal', rotation=[0, 360], spin=[-150, 150]),
                         emitter('pollen', 60, 9, (1400, 700), (4, 7), (5, 20), (3, 6), ([0.9, 1, 0.55, 0.7], [0.7, 1, 0.5, 0.6]), 'glow', -60, 80)],
        'place_beams': [emitter('beams', 7, 0.9, (900, 40), (5, 8), (2, 6), (200, 330), ([0.75, 1, 0.55, 0.16], [0.9, 1, 0.65, 0.13]), 'glow', 20, 20, stretch=None, rotation=[20, 28])],
        'place_mist': [emitter('mist', 40, 5.5, (1500, 20), (6, 10), (10, 28), (130, 190), ([0.45, 0.6, 0.85, 0.17], [0.35, 0.5, 0.8, 0.14]), 'smoke', 0, 10, blend='normal', grow=(0.8, 1.15), rotation=[0, 360], spin=[-5, 5])],
        'place_drips': [emitter('drops', 26, 5, (1300, 30), (0.9, 1.2), (40, 80), (4, 6), ([0.6, 1, 1, 0.9], [0.5, 0.9, 1, 0.8]), 'glow', 90, 2, forces={'gravity': [0, 700]}),
                        emitter('spores', 50, 7, (1300, 600), (4, 8), (6, 18), (3, 6), ([0.3, 1, 0.9, 0.8], [0.4, 0.8, 1, 0.7]), 'glow', -90, 70)],
        'place_glints': [emitter('glints', 60, 9, (1400, 800), (2.5, 5), (6, 20), (4, 9), ([0.8, 0.5, 1, 0.9], [0.4, 0.9, 1, 0.9]), 'star', -90, 60, spin=[-40, 40], rotation=[0, 360])],
        'place_purple': flames(46, 62, [0.75, 0.3, 1, 0.9], [0.45, 0.15, 1, 0.85], 60),
        'place_ash': [emitter('ash', 70, 12, (1500, 600), (3.5, 6), (20, 60), (4, 8), ([0.25, 0.22, 0.24, 0.8], [0.4, 0.3, 0.3, 0.7]), 'dot', 60, 40, blend='normal'),
                      emitter('sparks', 50, 9, (1500, 200), (2.5, 4.5), (50, 120), (3, 7), ([1, 0.6, 0.15, 1], [1, 0.3, 0.08, 1]), 'glow', -80, 35)],
        'place_dust': [emitter('dust', 30, 5, (300, 420), (4, 6.5), (190, 300), (160, 300), ([0.95, 0.75, 0.45, 0.13], [0.9, 0.65, 0.4, 0.10]), 'smoke', 3, 6, blend='normal', grow=(0.8, 1.6), rotation=[0, 360], spin=[-10, 10]),
                       emitter('grains', 60, 16, (300, 420), (2, 3.5), (330, 520), (2, 4), ([1, 0.85, 0.55, 0.8], [1, 0.75, 0.45, 0.7]), 'dot', 4, 5, blend='normal')],
        'place_snow': [emitter('snow', 160, 26, (1600, 60), (5, 8), (60, 110), (4, 9), ([1, 1, 1, 0.9], [0.8, 0.9, 1, 0.8]), 'glow', 100, 14, blend='normal')],
        'place_sea': [emitter('sun', 60, 22, (2200, 40), (0.7, 1.6), (2, 8), (8, 20), ([1, 1, 0.92, 0.9], [0.75, 1, 1, 0.8]), 'star', 0, 20),
                      emitter('spray', 40, 7, (1800, 30), (1.6, 2.8), (20, 55), (30, 70), ([0.9, 1, 1, 0.16], [0.8, 0.95, 1, 0.12]), 'smoke', -75, 30, blend='normal', grow=(0.5, 1.5), rotation=[0, 360])],
        'place_sky': [emitter('wisps', 22, 2.6, (1700, 160), (6, 9), (25, 60), (170, 300), ([1, 1, 1, 0.13], [0.88, 0.94, 1, 0.11]), 'smoke', 4, 8, blend='normal', grow=(0.8, 1.4), rotation=[0, 360], spin=[-6, 6]),
                      emitter('motes', 50, 8, (1500, 600), (4, 7), (8, 24), (3, 7), ([1, 0.88, 0.5, 0.9], [1, 0.97, 0.8, 0.8]), 'glow', -70, 50)],
    }


def main():
    with open(OUT, encoding='utf-8') as f:
        data = json.load(f)
    at = {e['name']: i for i, e in enumerate(data['effects'])}
    for name, emitters in effects().items():
        for e in emitters:
            e.pop('stretch', None)
        made = {'name': name, 'duration': 6, 'loop': True, 'emitters': emitters}
        if name in at:
            data['effects'][at[name]] = made
        else:
            data['effects'].append(made)
    f_save(OUT, data)
    print('%s: %s' % (os.path.relpath(OUT, ROOT), ', '.join(effects())))


if __name__ == '__main__':
    main()
