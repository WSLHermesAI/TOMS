"""make_material_fx.py -- what flies off a monster when it is hit (docs/gameplay/42_MODERN_BATTLE.md section 6.1), in battle.particle:
mat_jelly, mat_flesh, mat_stone, mat_metal, mat_bone, mat_ghost, mat_crystal, mat_wood (battle.json "materials" "fx").
boss_land: a boss lands; phase_*: round a boss in its second phase (section 7). Only these are written, as make_place_fx.py does. Run again after changing one."""
import json

from make_place_fx import OUT, emitter, f_save, life

OUTWARD = life((0, 1, 1, 1, 1), (0.6, 1, 1, 1, 1), (1, 1, 1, 1, 0))


def burst(name, count, lives, speed, size, colours, sprite, gravity=900, blend='normal', spread=180, way=-90, order=1, align=False, drag=1.6, grow=(1, 0.5), spin=(-500, 500)):
    e = emitter(name, count, 0, (30, 40), lives, speed, size, colours, sprite, way, spread, OUTWARD, blend, order, grow=grow, forces={'drag': drag, 'gravity': [0, gravity]})
    e['emission'] = {'rate': 0, 'bursts': [{'t': 0, 'count': count}]}
    if align:
        e['render']['alignToVelocity'] = True
    else:
        e.update(rotation=[0, 360], spin=list(spin))
    return e


def puff(colour, size=(70, 110), count=3):
    return burst('puff', count, (0.35, 0.6), (20, 70), size, (colour, colour), 'smoke', gravity=-40, order=0, grow=(0.6, 1.5), spin=(-40, 40))


def effects():
    return {
        'mat_jelly': [burst('drops', 16, (0.4, 0.75), (180, 460), (9, 22), ([0.45, 1, 0.5, 0.9], [0.3, 0.85, 0.75, 0.9]), 'dot', 1100, spread=75), puff([0.6, 1, 0.7, 0.35])],
        'mat_flesh': [burst('tufts', 9, (0.35, 0.7), (120, 330), (8, 16), ([0.95, 0.9, 0.8, 0.9], [0.75, 0.62, 0.5, 0.9]), 'spark', 500, spread=90), puff([0.95, 0.9, 0.85, 0.4])],
        'mat_stone': [burst('chips', 14, (0.45, 0.9), (190, 480), (9, 22), ([0.62, 0.58, 0.54, 1], [0.35, 0.33, 0.33, 1]), 'square', 1300, spread=70), puff([0.6, 0.56, 0.52, 0.55], (90, 140), 4)],
        'mat_metal': [burst('sparks', 26, (0.25, 0.6), (380, 900), (12, 26), ([1, 0.85, 0.45, 1], [1, 0.6, 0.2, 1]), 'spark', 1200, 'add', 80, align=True, order=2), burst('ring', 1, (0.14, 0.14), (0, 0), (110, 110), ([1, 0.95, 0.8, 0.9],) * 2, 'star', 0, 'add', order=3, grow=(0.5, 1.4))],
        'mat_bone': [burst('splinters', 13, (0.4, 0.8), (200, 460), (10, 24), ([0.97, 0.94, 0.84, 1], [0.8, 0.76, 0.64, 1]), 'spark', 1200, spread=75), puff([0.95, 0.92, 0.85, 0.4])],
        'mat_ghost': [burst('wisps', 12, (0.5, 0.95), (60, 200), (30, 60), ([0.6, 0.75, 1, 0.55], [0.75, 0.5, 1, 0.5]), 'glow', -160, 'add', grow=(1, 0.2), spin=(-60, 60)), burst('ring', 1, (0.3, 0.3), (0, 0), (90, 90), ([0.7, 0.8, 1, 0.6],) * 2, 'ring', 0, 'add', grow=(0.5, 2.2))],
        'mat_crystal': [burst('shards', 16, (0.4, 0.8), (220, 560), (12, 26), ([0.65, 0.95, 1, 1], [0.8, 0.65, 1, 1]), 'spark', 1100, 'add', 80, order=2), burst('glints', 8, (0.3, 0.6), (60, 180), (12, 26), ([1, 1, 1, 1], [0.7, 0.95, 1, 1]), 'star', 0, 'add', order=3)],
        'mat_wood': [burst('bark', 11, (0.45, 0.9), (170, 400), (10, 22), ([0.55, 0.38, 0.2, 1], [0.35, 0.24, 0.14, 1]), 'spark', 1100, spread=75), burst('leaves', 8, (0.7, 1.2), (90, 230), (12, 20), ([0.5, 0.8, 0.25, 1], [0.35, 0.6, 0.2, 1]), 'spark', 260, drag=2.5)],
    }


def rising(low, high, sprite='glow', rate=26, size=(6, 14), blend='add', gravity=-60, speed=(60, 170), way=-90):
    """What rises round a boss in its second phase, until it falls: at its feet, 2.4 m wide."""
    return [emitter('rising', 70, rate, (240, 30), (0.9, 1.8), speed, size, (low, high), sprite, way, 25, blend=blend, order=1, forces={'drag': 0.5, 'gravity': [0, gravity]}, rotation=[0, 360], spin=[-160, 160]),
            emitter('ground', 14, 5, (200, 20), (1.0, 1.7), (5, 20), (120, 190), ([*low[:3], 0.22], [*high[:3], 0.16]), 'glow', -90, 30, order=0, grow=(0.7, 1.3))]


def phases():
    return {
        'phase_heat': rising([1, 0.55, 0.15, 1], [1, 0.25, 0.08, 1]),
        'phase_thorns': rising([0.5, 0.95, 0.25, 1], [0.25, 0.7, 0.15, 1], 'spark', size=(12, 22), blend='normal'),
        'phase_magic': rising([0.75, 0.45, 1, 1], [0.4, 0.7, 1, 1], 'star', size=(10, 22)),
        'phase_rocks': rising([0.6, 0.52, 0.45, 1], [0.4, 0.36, 0.34, 1], 'square', size=(8, 18), blend='normal', gravity=60, speed=(120, 260)),
        'echo_stars': rising([0.55, 0.8, 1, 1], [0.85, 0.95, 1, 1], 'star', rate=12, size=(7, 16), speed=(30, 100)),   # a remembered monster (docs/gameplay/49 §6.4)
        'phase_gold': rising([1, 0.85, 0.3, 1], [1, 0.7, 0.15, 1], 'dot', size=(8, 15), gravity=220, speed=(260, 420)),
    }


def landing():
    return [burst('dust', 14, (0.5, 0.95), (180, 420), (90, 160), ([0.72, 0.66, 0.6, 0.5], [0.5, 0.46, 0.44, 0.45]), 'smoke', -30, spread=88, order=0, drag=3, grow=(0.6, 1.6), spin=(-40, 40)),
            burst('stones', 16, (0.5, 0.95), (240, 560), (9, 20), ([0.6, 0.55, 0.5, 1], [0.35, 0.33, 0.33, 1]), 'square', 1300, spread=70)]


def main():
    with open(OUT, encoding='utf-8') as f:
        data = json.load(f)
    made = {name: {'name': name, 'duration': 1.3, 'emitters': e} for name, e in {**effects(), 'boss_land': landing()}.items()}
    made.update({name: {'name': name, 'duration': 6, 'loop': True, 'emitters': e} for name, e in phases().items()})
    names = list(made)
    data['effects'] = [made.pop(e['name'], e) for e in data['effects']] + [made[n] for n in names if n in made]
    f_save(OUT, data)
    print('battle.particle:', ', '.join(names))


if __name__ == '__main__':
    main()
