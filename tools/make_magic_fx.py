#!/usr/bin/env python3
"""make_magic_fx.py -- the magic's particle effects in assets/media/fx/battle.particle (docs/gameplay/33_MAGIC.md §7).

For each element (thunder, light, dark, poison) and level 1..5, the names magic.json uses:
  magic_<el>_cast_<lv>     on the caster as the spell is called (hero or monster): a ring at the feet, the element rising
  magic_<el>_bolt_<lv>     the flying bolt (moved by the game; endless until it lands), and ..._small for the extra ones
  magic_<el>_hit_<lv>      where it lands, and ..._small
  magic_<el>_trail, _corner, _step   the sign shown and drawn
  magic_<el>_finale        level 5's last blow
Built from the fx atlas's own sprites (spark, glow, ring, star, dot, smoke): no new art. Replaces its effects by name;
the others in the file stay as they are. Run: python tools/make_magic_fx.py
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'assets', 'media', 'fx', 'battle.particle')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'particle'))
from particle_file import f_save  # noqa: E402

FADE = [{'t': 0, 'v': [1, 1, 1, 1]}, {'t': 1, 'v': [1, 1, 1, 0], 'ease': 'quadraticIn'}]
FADE_LATE = [{'t': 0.5, 'v': [1, 1, 1, 1]}, {'t': 1, 'v': [1, 1, 1, 0]}]
FADE_IN_OUT = [{'t': 0, 'v': [1, 1, 1, 0]}, {'t': 0.2, 'v': [1, 1, 1, 1]}, {'t': 1, 'v': [1, 1, 1, 0]}]

# each element's colours: core (the hot middle), main, accent; dark and poison also a smoke (drawn normal, not added)
PAL = {
    'thunder': {'core': [1, 1, 0.85, 1], 'main': [1, 0.9, 0.3, 1], 'accent': [0.55, 0.78, 1, 1], 'smoke': None},
    'light':   {'core': [1, 1, 0.95, 1], 'main': [1, 0.88, 0.5, 1], 'accent': [1, 0.97, 0.75, 1], 'smoke': None},
    'dark':    {'core': [0.9, 0.6, 1, 1], 'main': [0.55, 0.22, 0.95, 1], 'accent': [0.95, 0.35, 0.8, 1], 'smoke': [0.16, 0.05, 0.26, 0.75]},
    'poison':  {'core': [0.85, 1, 0.6, 1], 'main': [0.4, 0.95, 0.3, 1], 'accent': [0.7, 0.3, 0.9, 1], 'smoke': [0.18, 0.4, 0.12, 0.6]},
}


def r(v, k):
    return [round(v[0] * k, 2), round(v[1] * k, 2)] if isinstance(v, list) else round(v * k, 2)


def burst(count, t=0.0):
    return {'rate': 0, 'bursts': [{'t': t, 'count': count}]}


def one(name, sprite, color, size, grow, life, order=0, t=0.0, blend='add', rotation=None):
    e = {'name': name, 'maxParticles': 1, 'emission': burst(1, t), 'life': life, 'speed': 0, 'size': size, 'color': color,
         'sprite': sprite, 'overLife': {'color': FADE, 'size': [{'t': 0, 'v': grow[0], 'ease': 'cubicOut'}, {'t': 1, 'v': grow[1]}]},
         'render': {'blend': blend, 'order': order}}
    if rotation:
        e['rotation'] = rotation
    return e


def spray(name, sprite, colors, count, speed, size, life, gravity=0, drag=2.5, order=1, align=True, direction=None, spread=None,
          t=0.0, blend='add', shape=None, spin=False):
    e = {'name': name, 'maxParticles': count[1] if isinstance(count, list) else count, 'emission': burst(count, t),
         'shape': shape or {'type': 'point', 'outward': direction is None}, 'life': life, 'speed': speed, 'size': size,
         'color': colors, 'sprite': sprite, 'overLife': {'color': FADE_LATE, 'size': [{'t': 0, 'v': 1}, {'t': 1, 'v': 0.3}]},
         'forces': {'drag': drag, 'gravity': [0, gravity]}, 'render': {'blend': blend, 'order': order}}
    if align:
        e['render']['alignToVelocity'] = True
    if direction is not None:
        e['direction'] = direction
        e['spread'] = spread if spread is not None else 30
    if spin:
        e['rotation'] = [0, 360]
        e['spin'] = [-180, 180]
    return e


def stream(name, sprite, colors, rate, speed, size, life, direction=180, spread=25, order=1, align=True, gravity=0, blend='add',
           drag=2, grow=(1, 0.3), shape=None):
    e = {'name': name, 'maxParticles': int(rate * (life[1] if isinstance(life, list) else life)) + 8, 'emission': {'rate': rate},
         'life': life, 'speed': speed, 'direction': direction, 'spread': spread, 'size': size, 'color': colors, 'sprite': sprite,
         'overLife': {'color': FADE, 'size': [{'t': 0, 'v': grow[0]}, {'t': 1, 'v': grow[1]}]},
         'forces': {'drag': drag, 'gravity': [0, gravity]}, 'render': {'blend': blend, 'order': order}}
    if align:
        e['render']['alignToVelocity'] = True
    if shape:
        e['shape'] = shape
    return e


# ---------- the cast: on the caster ----------
def cast(el, lv):
    p, k = PAL[el], 0.8 + 0.15 * lv
    dur = 1.4
    em = [
        one('ring', 'fx:ring', p['main'], r(50, k), (0.4, 4.0), 0.7, order=0),
        one('ring_2', 'fx:ring', p['accent'], r(40, k), (0.4, 3.2), 0.7, order=0, t=0.35),
        one('halo', 'fx:glow', p['main'], r(260, k), (0.3, 1.1), 1.2, order=0),
        {'name': 'rise', 'maxParticles': 120, 'emission': {'rate': 40 + 14 * lv}, 'stop': 1.1,
         'shape': {'type': 'box', 'size': [r(120, k), 20]}, 'life': [0.6, 1.1], 'speed': [r(90, k), r(220, k)], 'direction': -90,
         'spread': 12, 'size': r([10, 20], k), 'color': [p['main'], p['core']], 'sprite': 'fx:spark',
         'overLife': {'color': FADE, 'size': [{'t': 0, 'v': 1}, {'t': 1, 'v': 0.4}]}, 'forces': {'drag': 1},
         'render': {'blend': 'add', 'alignToVelocity': True, 'order': 2}},
    ]
    if el == 'light':
        em.append(spray('stars', 'fx:star', [p['core'], p['main']], [10 + 2 * lv, 14 + 3 * lv], r([80, 220], k), r([12, 22], k),
                        [0.6, 1.1], gravity=-40, align=False, spin=True, order=3, t=0.2))
    elif el == 'thunder':
        em.append(spray('arcs', 'fx:spark', [p['core'], p['accent']], [12 + 3 * lv, 18 + 4 * lv], r([260, 520], k), r([14, 26], k),
                        [0.12, 0.25], drag=1, order=3, t=0.25))
    elif el == 'dark':
        em.append({'name': 'shade', 'maxParticles': 40, 'emission': {'rate': 22}, 'stop': 1.2, 'shape': {'type': 'circle', 'radius': r(90, k)},
                   'life': [0.7, 1.2], 'speed': [10, 40], 'direction': -90, 'spread': 40, 'size': r([40, 70], k), 'rotation': [0, 360],
                   'color': p['smoke'], 'sprite': 'fx:smoke', 'overLife': {'color': FADE_IN_OUT, 'size': [{'t': 0, 'v': 0.7}, {'t': 1, 'v': 1.6}]},
                   'forces': {'drag': 1, 'gravity': [0, -30]}, 'render': {'blend': 'normal', 'order': 0}})
    else:
        em.append({'name': 'bubbles', 'maxParticles': 50, 'emission': {'rate': 30 + 6 * lv}, 'stop': 1.1,
                   'shape': {'type': 'box', 'size': [r(110, k), 10]}, 'life': [0.7, 1.2], 'speed': [40, 110], 'direction': -90,
                   'spread': 25, 'size': r([10, 22], k), 'color': [p['main'], p['core']], 'sprite': 'fx:ring',
                   'overLife': {'color': FADE_LATE, 'size': [{'t': 0, 'v': 0.6}, {'t': 1, 'v': 1.3}]}, 'forces': {'drag': 1, 'gravity': [0, -60]},
                   'render': {'blend': 'add', 'order': 3}})
    return {'name': f'magic_{el}_cast_{lv}', 'duration': dur, 'emitters': em}


# ---------- the bolt: flies (the game moves it), endless until it lands ----------
def bolt(el, lv, small=False):
    p, k = PAL[el], (0.8 + 0.15 * lv) * (0.55 if small else 1.0)
    em = [
        stream('head', 'fx:glow', [p['main'], p['core']], 90, 0.0, r([110, 130], k), 0.1, align=False, order=2, drag=0, grow=(1, 1)),
        stream('core', 'fx:glow', [p['core'], [1, 1, 1, 1]], 90, 0.0, r([48, 58], k), 0.08, align=False, order=3, drag=0, grow=(1, 1)),
    ]
    if el == 'thunder':   # a jagged streak: fast sparks thrown wide behind it, a few cracking out
        em += [stream('trail', 'fx:spark', [p['main'], p['core']], 260 + 40 * lv, r([60, 200], k), r([30, 56], k), [0.12, 0.22], spread=55, order=1),
               stream('crack', 'fx:spark', [p['accent'], p['core']], 50 + 10 * lv, r([300, 520], k), r([16, 28], k), [0.06, 0.12], direction=0, spread=180, order=1)]
    elif el == 'light':   # a clean beam: a straight trail of light, stars shed
        em += [stream('trail', 'fx:spark', [p['main'], p['core']], 300 + 40 * lv, r([20, 70], k), r([44, 70], k), [0.25, 0.4], spread=8, order=1),
               stream('stars', 'fx:star', [p['core'], p['main']], 30 + 6 * lv, r([30, 90], k), r([10, 18], k), [0.4, 0.7], spread=90, align=False, order=1, gravity=60)]
    elif el == 'dark':    # a shadow comet: smoke behind, a purple wake
        em += [stream('smoke', 'fx:smoke', p['smoke'], 60 + 10 * lv, r([20, 60], k), r([40, 70], k), [0.35, 0.6], spread=30, align=False, order=0,
                      blend='normal', grow=(0.8, 1.8)),
               stream('trail', 'fx:spark', [p['main'], p['accent']], 180 + 30 * lv, r([30, 100], k), r([26, 44], k), [0.2, 0.35], spread=20, order=1)]
    else:                 # a toxic blob: bubbles dripping behind it
        em += [stream('drip', 'fx:dot', [p['main'], p['core']], 120 + 20 * lv, r([30, 90], k), r([12, 22], k), [0.3, 0.55], spread=35, align=False, order=1,
                      gravity=160),
               stream('bubbles', 'fx:ring', [p['main'], p['accent']], 40 + 8 * lv, r([20, 70], k), r([10, 18], k), [0.3, 0.5], spread=60, align=False, order=1)]
    return {'name': f'magic_{el}_bolt_{lv}' + ('_small' if small else ''), 'duration': 0, 'emitters': em}


# ---------- the hit: where it lands ----------
def hit(el, lv, small=False):
    p, k = PAL[el], (0.8 + 0.18 * lv) * (0.55 if small else 1.0)
    n = (1 + lv) * (1 if not small else 0.5)
    em = [
        one('flash', 'fx:star', p['core'], r(120, k), (0.6, 1.6), 0.25, order=3, rotation=[0, 45]),
        one('halo', 'fx:glow', p['main'], r(300, k), (0.5, 1.3), 0.55, order=0),
        one('ring', 'fx:ring', p['main'], r(50, k), (1.0, 3.6), 0.45, order=1),
    ]
    if el == 'thunder':
        em += [spray('sparks', 'fx:spark', [p['core'], p['main']], [int(14 * n), int(20 * n)], r([300, 640], k), r([16, 30], k), [0.2, 0.45], gravity=120),
               spray('pillar', 'fx:spark', [p['core'], p['accent']], [int(6 * n), int(9 * n)], r([600, 1100], k), r([40, 70], k), [0.12, 0.2],
                     direction=-90, spread=8, drag=1, order=2),
               spray('arcs', 'fx:spark', [p['accent'], p['core']], [int(6 * n), int(10 * n)], r([200, 420], k), r([14, 22], k), [0.08, 0.16], t=0.12)]
    elif el == 'light':
        em += [spray('rays', 'fx:spark', [p['core'], p['accent']], [int(10 * n), int(14 * n)], r([380, 720], k), r([50, 90], k), [0.25, 0.4], drag=4),
               spray('stars', 'fx:star', [p['core'], p['main']], [int(6 * n), int(10 * n)], r([140, 320], k), r([14, 26], k), [0.5, 0.9], gravity=160,
                     align=False, spin=True),
               one('ring_2', 'fx:ring', p['accent'], r(40, k), (1.0, 5.0), 0.55, order=1, t=0.08)]
    elif el == 'dark':    # it closes in: a ring shrinking, then a burst of shadow
        em += [{'name': 'implode', 'maxParticles': 1, 'emission': burst(1), 'life': 0.35, 'speed': 0, 'size': r(60, k), 'color': p['accent'],
                'sprite': 'fx:ring', 'overLife': {'color': FADE, 'size': [{'t': 0, 'v': 4.0, 'ease': 'cubicIn'}, {'t': 1, 'v': 0.4}]},
                'render': {'blend': 'add', 'order': 2}},
               spray('shade', 'fx:smoke', p['smoke'], [int(6 * n), int(9 * n)], r([60, 160], k), r([50, 80], k), [0.6, 1.0], align=False, blend='normal',
                     order=0, t=0.25, gravity=-30, spin=True),
               spray('shards', 'fx:spark', [p['main'], p['accent']], [int(12 * n), int(18 * n)], r([260, 520], k), r([18, 32], k), [0.25, 0.5], t=0.3)]
    else:                 # a splash of venom, a cloud that lingers, bubbles rising
        em += [spray('splash', 'fx:dot', [p['main'], p['core']], [int(12 * n), int(18 * n)], r([200, 420], k), r([12, 22], k), [0.4, 0.7], gravity=500,
                     align=False),
               spray('cloud', 'fx:smoke', p['smoke'], [int(5 * n), int(8 * n)], r([30, 90], k), r([60, 100], k), [0.9, 1.4], align=False, blend='normal',
                     order=0, gravity=-20, spin=True),
               spray('bubbles', 'fx:ring', [p['main'], p['accent']], [int(6 * n), int(10 * n)], r([40, 120], k), r([10, 20], k), [0.6, 1.1], gravity=-120,
                     align=False, t=0.15)]
    return {'name': f'magic_{el}_hit_{lv}' + ('_small' if small else ''), 'duration': 1.4 if el == 'poison' else 1.0, 'emitters': em}


# ---------- the sign shown and drawn ----------
def trail(el):
    p = PAL[el]
    return {'name': f'magic_{el}_trail', 'duration': 0.8, 'emitters': [
        one('dot', 'fx:glow', p['main'], 46, (1.0, 0.4), 0.7, order=0),
        one('core', 'fx:glow', p['core'], 18, (1.0, 0.5), 0.5, order=1),
        spray('fleck', 'fx:spark', [p['core'], p['accent']], [2, 3], [40, 100], [8, 14], [0.3, 0.5], order=2)]}


def corner(el):
    p = PAL[el]
    return {'name': f'magic_{el}_corner', 'duration': 0.8, 'emitters': [
        one('flash', 'fx:star', p['core'], 54, (0.6, 1.4), 0.35, order=2),
        one('ring', 'fx:ring', p['main'], 22, (1.0, 3.0), 0.45, order=1),
        spray('sparks', 'fx:spark', [p['core'], p['main']], [8, 12], [140, 280], [10, 18], [0.25, 0.45], order=1)]}


def step(el):
    p = PAL[el]
    return {'name': f'magic_{el}_step', 'duration': 0.8, 'emitters': [
        one('flash', 'fx:star', p['core'], 64, (0.6, 1.5), 0.3, order=2, rotation=[0, 45]),
        one('ring', 'fx:ring', p['accent'], 26, (1.0, 3.4), 0.45, order=1),
        spray('sparks', 'fx:spark', [p['core'], p['main']], [10, 14], [180, 360], [12, 20], [0.25, 0.5], order=1)]}


def finale(el):
    p, k = PAL[el], 1.8
    return {'name': f'magic_{el}_finale', 'duration': 1.6, 'emitters': [
        one('flash', 'fx:glow', p['core'], 520, (0.3, 1.4), 0.5, order=3),
        one('ring', 'fx:ring', p['main'], 70, (1.0, 6.0), 0.7, order=1),
        one('ring_2', 'fx:ring', p['accent'], 60, (1.0, 7.5), 0.8, order=1, t=0.12),
        spray('burst', 'fx:spark', [p['core'], p['main']], [50, 70], r([400, 900], k / 1.5), [30, 56], [0.4, 0.8], gravity=120),
        spray('stars', 'fx:star', [p['core'], p['accent']], [20, 28], [200, 480], [18, 34], [0.7, 1.2], gravity=180, align=False, spin=True, t=0.1)]}


def all_effects():
    out = []
    for el in PAL:
        out += [trail(el), corner(el), step(el), finale(el)]
        for lv in range(1, 6):
            out += [cast(el, lv), bolt(el, lv), bolt(el, lv, True), hit(el, lv), hit(el, lv, True)]
    return out


def main():
    with open(OUT, encoding='utf-8') as f:
        data = json.load(f)
    made = all_effects()
    names = {e['name'] for e in made}
    data['effects'] = [e for e in data['effects'] if e['name'] not in names] + made
    f_save(OUT, data)
    print(f'{os.path.relpath(OUT, ROOT)}: {len(made)} magic effects made')


if __name__ == '__main__':
    main()
