#!/usr/bin/env python3
"""make_work_fx.py -- the particle effects of the town's jobs (docs/gameplay/50_TOWN_WORK.md §6): assets/media/fx/town_work.particle,
drawn with the shapes and pictures of atlas/work.atlas (make_work_art.py). Lengths are pixels of the job's field (700 x 420).

  python tools/art/make_work_fx.py

Played by systems/town/job_view.cpp (its table: which effect for which cue). They can be opened in the particle editor too;
what is kept there is lost when this runs again.
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'assets' / 'media' / 'fx' / 'town_work.particle'

GOLD = [[1, 0.93, 0.6, 1], [1, 0.72, 0.25, 1]]
WARM = [1, 0.9, 0.66, 1]
EARTH = [[0.62, 0.5, 0.36, 0.6], [0.78, 0.68, 0.52, 0.6]]
GREY = [[0.5, 0.48, 0.45, 0.65], [0.72, 0.7, 0.66, 0.65]]
WATER = [[0.75, 0.9, 1, 0.95], [0.95, 1, 1, 0.95]]
WHITE = [[1, 1, 1, 1], [0.86, 0.86, 0.8, 1]]


def linear(color):
    """As seen on a screen -> the linear light the game multiplies by (it would look washed out)."""
    if isinstance(color[0], list):
        return [linear(k) for k in color]
    return [round(v ** 2.2, 3) for v in color[:3]] + color[3:]


def fade(*keys):
    return [{'t': t, 'v': [1, 1, 1, a]} for t, a in keys]


def em(name, sprite, count, life, speed, size, color, *, direction=-90, spread=180, gravity=0, wind=0, drag=0, add=False, align=False, order=0, shape=None,
       rate=0, grow=None, alpha=None, spin=0, turn=None, at=0, repeat=0, every=0.05, offset=None):
    e = {'name': name, 'maxParticles': 200 if rate else 80, 'emission': {'rate': rate}, 'shape': shape or {'type': 'point'}, 'life': life, 'speed': speed,
         'size': size, 'color': linear(color), 'sprite': f'work:{sprite}', 'direction': direction, 'spread': spread,
         'overLife': {'color': alpha or fade((0, 1), (0.6, 1), (1, 0))}, 'forces': {'drag': drag, 'gravity': [wind, gravity]},
         'render': {'blend': 'add' if add else 'normal', 'alignToVelocity': align, 'order': order}}
    if count:
        burst = {'t': at, 'count': count}
        if repeat:
            burst.update(repeat=repeat, interval=every)
        e['emission']['bursts'] = [burst]
    if grow:
        e['overLife']['size'] = [{'t': t, 'v': v} for t, v in grow]
    if spin:
        e['spin'] = [-spin, spin]
        e['rotation'] = [0, 360]
    if turn is not None:
        e['rotation'] = turn
    if offset:
        e['offset'] = offset
    return e


def ring(size, color, life=0.35, order=3, at=0):
    return em('ring_after' if at else 'ring', 'ring', 1, life, 0, size, color, add=True, grow=[(0, 0.15), (0.4, 0.75), (1, 1)], alpha=fade((0, 1), (0.4, 0.7), (1, 0)), order=order, at=at)


def flash(size, color, life=0.22, order=2):
    return em('flash', 'glow', 1, life, 0, size, color, add=True, grow=[(0, 0.5), (0.3, 1), (1, 1.15)], alpha=fade((0, 1), (0.3, 0.8), (1, 0)), order=order)


def dust(count, size, life=(0.5, 0.9), speed=(20, 90), color=EARTH, direction=-90, spread=80, shape=None, rise=-20, order=0):
    return em('dust', 'dust', count, list(life), list(speed), list(size), color, direction=direction, spread=spread, drag=3.2, gravity=rise, spin=40,
              grow=[(0, 0.35), (0.3, 0.85), (1, 1.3)], alpha=fade((0, 0), (0.12, 0.8), (0.5, 0.45), (1, 0)), order=order, shape=shape)


def chips(count, speed, size=(9, 24), spread=70, order=4):
    return em('chips', 'chip', count, [0.7, 1.15], list(speed), list(size), WHITE, direction=-90, spread=spread, gravity=1000, drag=0.5, spin=900, order=order,
              alpha=fade((0, 1), (0.8, 1), (1, 0)))


def shards(count, speed, size=(9, 24), spread=70, order=4):
    return dict(chips(count, speed, size, spread, order), name='shards', sprite='work:shard')


def sparks(count, speed, size=(26, 60), spread=80):   # iron on stone
    return em('sparks', 'streak', count, [0.18, 0.42], list(speed), list(size), [[1, 0.86, 0.45, 1], [1, 0.62, 0.2, 1]], direction=-90, spread=spread, gravity=700, drag=1.2, add=True, align=True, order=6)


def leaves(count, speed, size=(12, 24), life=(1.2, 2.0), direction=90, spread=70, gravity=60, order=1, wind=0, shape=None, rate=0, spin=220):
    return em('leaves', 'leaf', count, list(life), list(speed), list(size), WHITE, direction=direction, spread=spread, gravity=gravity, wind=wind, drag=0.8, spin=spin, order=order,
              alpha=fade((0, 0), (0.08, 1), (0.75, 1), (1, 0)), shape=shape, rate=rate)


def stars(count, speed, size, color=GOLD, life=(0.35, 0.8), gravity=120, spread=180, shape=None, order=5, drag=2.2):
    return em('stars', 'star', count, list(life), list(speed), list(size), color, spread=spread, gravity=gravity, drag=drag, add=True, spin=120, order=order, shape=shape,
              grow=[(0, 0.4), (0.25, 1), (1, 0.2)])


def beads(count, speed, size, color, life=(0.4, 0.75), direction=-90, spread=60, gravity=900, order=3, shape=None):
    return em('beads', 'bead', count, list(life), list(speed), list(size), color, direction=direction, spread=spread, gravity=gravity, order=order, shape=shape, align=True,
              alpha=fade((0, 1), (0.75, 0.9), (1, 0)))


def gust(way):
    side = -390 * way
    box = {'type': 'box', 'size': [40, 300]}
    toward = 0 if way > 0 else 180
    wind = 320 * way
    return [em('streaks', 'streak', [2, 3], [0.45, 0.7], [700, 980], [90, 170], [1, 1, 1, 0.4], direction=toward, spread=4, shape=box, add=True, align=True, offset=[side, 210], repeat=3, every=0.09,
               alpha=fade((0, 0), (0.3, 1), (1, 0))),
            em('leaves', 'leaf', [2, 3], [1.0, 1.5], [420, 720], [13, 26], WHITE, direction=toward, spread=14, shape=box, wind=wind, gravity=70, spin=520, order=2, offset=[side, 190], repeat=2, every=0.12,
               alpha=fade((0, 1), (0.8, 1), (1, 0)))]


def field(height=420):
    return {'type': 'box', 'size': [760, height]}


EFFECTS = {   # name: (seconds, [emitters], loops)
    'tap': (0.35, [ring(74, WARM, 0.32), stars([5, 7], (70, 150), (10, 18), life=(0.2, 0.38), gravity=0)]),
    'chop_good': (0.5, [flash(170, [1, 0.88, 0.6, 0.9]), ring(170, [1, 0.9, 0.65, 0.8], 0.3), chips([13, 17], (260, 620)), dust([6, 8], (46, 90))]),
    'chop_perfect': (0.6, [flash(330, [1, 0.8, 0.38, 1], 0.3), ring(300, GOLD[0], 0.42), ring(200, [1, 1, 1, 0.9], 0.34, at=0.05), chips([24, 30], (320, 820), (9, 30), 80),
                           stars([18, 24], (180, 460), (20, 46)), dust([8, 10], (56, 110))]),
    'chop_miss': (0.4, [dust([7, 9], (40, 84), color=[0.6, 0.56, 0.5, 0.7]), chips([3, 5], (140, 320), (7, 13))]),
    'log_in': (0.4, [dust([5, 7], (26, 52), (0.35, 0.6), (50, 130), direction=-90, spread=90, shape={'type': 'line', 'length': 90})]),
    'land': (0.5, [dust([7, 9], (40, 80), (0.45, 0.85), (40, 140), spread=85, shape={'type': 'line', 'length': 110}), chips([3, 5], (120, 260), (7, 14), 50)]),
    # the mine's own: "<play>_<effect>" is played there instead of the shared one (job_view.cpp)
    'mine_chop_good': (0.5, [flash(150, [1, 0.86, 0.6, 0.9]), ring(150, [1, 0.9, 0.7, 0.7], 0.3), shards([10, 14], (240, 560)), sparks([10, 14], (260, 620)), dust([6, 8], (46, 90), color=GREY)]),
    'mine_log_in': (0.4, [dust([7, 9], (34, 70), (0.35, 0.7), (50, 150), color=GREY, direction=-90, spread=90, shape={'type': 'line', 'length': 130})]),
    'mine_land': (0.5, [dust([7, 9], (40, 80), (0.45, 0.85), (40, 140), color=GREY, spread=85, shape={'type': 'line', 'length': 110}), shards([3, 5], (120, 260), (7, 14), 50)]),
    'step': (0.4, [dust([3, 4], (24, 48), (0.4, 0.7), (20, 70), spread=70)]),
    'push_l': (0.25, [em('streaks', 'streak', [4, 6], [0.18, 0.32], [260, 420], [40, 80], [1, 0.95, 0.75, 0.8], direction=180, spread=6, shape={'type': 'box', 'size': [30, 90]}, add=True, align=True)]),
    'push_r': (0.25, [em('streaks', 'streak', [4, 6], [0.18, 0.32], [260, 420], [40, 80], [1, 0.95, 0.75, 0.8], direction=0, spread=6, shape={'type': 'box', 'size': [30, 90]}, add=True, align=True)]),
    'spill_l': (0.12, [beads([8, 11], (90, 230), (11, 30), WATER, direction=-125, spread=34), dust([1, 1], (30, 50), (0.3, 0.5), (30, 60), [0.8, 0.92, 1, 0.6], direction=-140, spread=20)]),
    'spill_r': (0.12, [beads([8, 11], (90, 230), (11, 30), WATER, direction=-55, spread=34), dust([1, 1], (30, 50), (0.3, 0.5), (30, 60), [0.8, 0.92, 1, 0.6], direction=-40, spread=20)]),
    'splash': (0.3, [beads([4, 6], (60, 170), (7, 15), WATER, (0.25, 0.45), spread=55, gravity=700), ring(46, [0.8, 0.92, 1, 0.55], 0.3)]),
    'gust_l': (0.5, gust(-1)),
    'gust_r': (0.5, gust(1)),
    'fall': (0.4, [leaves([3, 5], (20, 90), (11, 22))]),
    'trail': (0.1, [stars([1, 2], (5, 30), (12, 26), life=(0.3, 0.55), gravity=40, shape={'type': 'circle', 'radius': 16})]),
    'catch': (0.4, [ring(110, [1, 0.92, 0.7, 0.9], 0.3), flash(110, [1, 0.75, 0.5, 0.7]), stars([7, 10], (110, 260), (14, 28), life=(0.25, 0.5)), leaves([1, 2], (120, 220), (11, 18), (0.6, 0.9), -90, 40, 500)]),
    'golden_catch': (0.6, [flash(280, [1, 0.8, 0.3, 1], 0.32), ring(230, GOLD[0], 0.42), ring(150, [1, 1, 0.9, 0.9], 0.32, at=0.06), stars([24, 30], (150, 470), (18, 46), life=(0.4, 0.95)),
                           beads([9, 12], (200, 430), (8, 17), GOLD, (0.5, 0.9), spread=50)]),
    'rotten_catch': (0.5, [dust([9, 12], (44, 92), (0.6, 1.1), (30, 130), [[0.42, 0.46, 0.2, 0.9], [0.3, 0.26, 0.14, 0.9]], spread=120, rise=-60, order=4),
                           beads([6, 9], (120, 260), (9, 18), [[0.4, 0.36, 0.14, 1], [0.28, 0.2, 0.1, 1]], spread=70)]),
    'ground': (0.4, [dust([5, 6], (28, 56), (0.35, 0.65), (30, 110), spread=85), beads([5, 7], (90, 220), (7, 15), [[0.86, 0.16, 0.1, 1], [1, 0.9, 0.66, 1]], (0.25, 0.5), spread=65, gravity=800),
                     leaves([0, 1], (60, 140), (10, 16), (0.5, 0.8), -90, 60, 300)]),
    'hit': (0.3, [flash(80, [1, 0.86, 0.6, 0.8], 0.12), sparks([5, 8], (180, 440), (18, 42)), shards([3, 5], (160, 380), (7, 15)), dust([1, 2], (26, 44), (0.25, 0.45), color=GREY)]),
    'steam': (0.7, [dust([8, 11], (34, 70), (0.6, 1.1), (50, 130), [[0.95, 0.95, 0.95, 0.75], [0.8, 0.8, 0.8, 0.75]], spread=30, rise=-90, order=4), sparks([6, 9], (120, 300), (16, 34))]),
    'boom': (0.9, [flash(460, [1, 0.5, 0.15, 1], 0.34), ring(380, [1, 0.6, 0.25, 0.9], 0.4), shards([22, 28], (320, 820), (10, 30), 150), sparks([18, 24], (300, 760), spread=180),
                   dust([14, 18], (80, 170), (0.8, 1.5), (60, 260), [[0.12, 0.11, 0.1, 0.9], [0.3, 0.26, 0.22, 0.9]], spread=180, rise=-50, order=4)]),
    'blast': (0.9, [flash(680, [1, 0.78, 0.34, 1], 0.36), ring(620, GOLD[0], 0.5), ring(400, [1, 1, 1, 0.9], 0.36, at=0.05), sparks([24, 30], (420, 980), spread=180), stars([18, 24], (220, 620), (20, 48)),
                    dust([12, 16], (90, 190), (0.6, 1.2), (90, 320), GREY, spread=180)]),
    'rustle': (0.5, [leaves([9, 13], (60, 210), (12, 26), (0.6, 1.2), -90, 80, 260), dust([2, 3], (40, 70), (0.4, 0.7), color=EARTH)]),
    'hunt_chop_good': (0.5, [flash(150, [1, 0.88, 0.6, 0.9]), ring(170, [1, 0.9, 0.65, 0.8], 0.3), leaves([5, 8], (120, 320), (11, 22), (0.5, 0.9), -90, 90, 400), dust([5, 7], (40, 80))]),
    'hunt_chop_perfect': (0.6, [flash(300, [1, 0.8, 0.38, 1], 0.3), ring(280, GOLD[0], 0.42), ring(180, [1, 1, 1, 0.9], 0.34, at=0.05), stars([18, 24], (180, 460), (20, 46)), leaves([6, 9], (140, 360), (11, 22), (0.5, 0.9), -90, 90, 400), dust([5, 7], (40, 80))]),
    'hunt_chop_miss': (0.4, [dust([6, 8], (30, 60)), leaves([2, 4], (80, 200), (9, 16), (0.4, 0.7), -90, 60, 400)]),
    'finish': (2.0, [em('gold', 'chip', [16, 20], [1.6, 2.6], [40, 160], [9, 19], [[1, 0.86, 0.4, 1], [1, 0.62, 0.28, 1]], direction=90, spread=60, gravity=170, drag=0.9, spin=640, shape=field(20), repeat=3, every=0.25, order=5),
                     leaves([7, 9], (40, 150), (13, 26), (1.8, 2.8), 90, 60, 90, order=5, shape=field(20)),
                     em('light', 'star', [10, 14], [0.5, 1.0], [10, 60], [20, 52], GOLD, gravity=0, shape=field(20), add=True, repeat=4, every=0.22, offset=[0, 120], order=6, grow=[(0, 0.2), (0.3, 1), (1, 0.1)])]),
    'air_chop': (0, [em('motes', 'glow', 0, [3, 6], [6, 22], [4, 11], [[1, 0.88, 0.6, 0.6], [1, 0.95, 0.8, 0.5]], rate=9, shape=field(), add=True, wind=5, gravity=-3, alpha=fade((0, 0), (0.3, 1), (0.7, 0.8), (1, 0)))]),
    'air_hunt': (0, [em('motes', 'glow', 0, [3, 6], [6, 22], [4, 10], [[1, 0.95, 0.75, 0.5], [1, 1, 0.9, 0.45]], rate=8, shape=field(), add=True, wind=6, gravity=-2, alpha=fade((0, 0), (0.3, 1), (0.7, 0.8), (1, 0))),
                     em('haze', 'dust', 0, [5, 8], [6, 20], [90, 180], [[0.86, 0.9, 0.92, 0.15], [0.95, 0.96, 0.96, 0.15]], rate=1.4, shape=field(160), wind=9, spin=6, offset=[0, 60], alpha=fade((0, 0), (0.4, 1), (1, 0)))]),
    'air_mine': (0, [em('motes', 'glow', 0, [3, 6], [6, 22], [4, 10], [[1, 0.9, 0.7, 0.55], [1, 0.96, 0.85, 0.45]], rate=8, shape=field(), add=True, wind=7, gravity=-2, alpha=fade((0, 0), (0.3, 1), (0.7, 0.8), (1, 0))),
                     em('haze', 'dust', 0, [4, 7], [8, 24], [70, 150], [[0.7, 0.62, 0.5, 0.16], [0.8, 0.72, 0.6, 0.16]], rate=1.2, shape=field(160), wind=10, spin=8, offset=[0, 120], alpha=fade((0, 0), (0.4, 1), (1, 0)))]),
    'air_water': (0, [em('motes', 'glow', 0, [3, 5], [6, 20], [4, 10], [1, 0.93, 0.75, 0.55], rate=7, shape=field(), add=True, wind=-6, alpha=fade((0, 0), (0.3, 1), (0.7, 0.8), (1, 0))),
                      leaves(0, (30, 70), (10, 17), (4, 6), 150, 30, 12, wind=-14, shape=field(120), rate=0.5, spin=90)]),
    'air_fruit': (0, [em('motes', 'glow', 0, [3, 5], [6, 20], [4, 10], [1, 0.95, 0.7, 0.55], rate=8, shape=field(), add=True, alpha=fade((0, 0), (0.3, 1), (0.7, 0.8), (1, 0))),
                      leaves(0, (20, 50), (10, 19), (4, 6), 90, 40, 16, wind=8, shape=field(100), rate=0.9, spin=110)]),
}

OUT.write_text(json.dumps({'version': 1, 'atlases': [{'id': 'work', 'path': '../atlas/work.atlas'}],
                           'effects': [{'name': n, 'duration': e[0], 'loop': False, 'emitters': e[1]} for n, e in EFFECTS.items()]}, indent=1) + '\n', encoding='utf-8', newline='\n')
print(f'{OUT.relative_to(ROOT)}: {len(EFFECTS)} effects')
