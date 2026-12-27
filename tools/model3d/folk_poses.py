"""folk_poses.py -- the key poses all the town's people share (docs/engine/29_3D_HERO.md section 9). Plain data, written as hero_poses.py says:
change a number, run make_actors_3d.py folk. The clips' names are what they do in the town (town_cast.cpp): idle, walk, look,
talk, and a work's motion: nod, sway, hop; what the story's cinematics need (docs/gameplay/48): tied, struggle (as tied: a rope fits both),
scared, kneel, cheer, wave, run.
"""
from hero_poses import BASE, breathe, step

# At ease: the hands beside the hips, clear of a wide body
FOLK = dict(BASE, hip=(0, 0, -0.012), r=(0.04, -0.185, 0.445), l=(0.04, 0.185, 0.445), rw=(1, 0.15, 0.1), lw=(1, -0.15, 0.1),
            rf=(0.02, -0.085, 0.07), lf=(-0.02, 0.085, 0.07), rt=(0, -12, 0), lt=(0, 12, 0))


def walk(seconds):
    """The hero's walk, a little shorter, the hands lower and wider."""
    whole, loops, keys = step(FOLK, seconds, False)
    out = []
    for t, pose in keys:
        p = dict(pose)
        for hand, side in (('r', -1), ('l', 1)):
            x, _, z = p[hand]
            p[hand] = (x * 0.8 + 0.01, side * 0.19, z - 0.03)
        out.append((t, p))
    return (whole, loops, out)


_left = dict(head=(-4, 48, 0), chest=(0, 12, 0), turn=(0, 5, 0))
_right = dict(head=(2, -44, 0), chest=(0, -11, 0), turn=(0, -5, 0))
_down = dict(hip=(-0.05, 0, -0.07), turn=(24, 0, 0), chest=(20, 0, 0), head=(38, 0, 0), r=(0.27, -0.10, 0.36), l=(0.27, 0.10, 0.36), rw=(0.5, 0.6, 0.5), lw=(0.5, -0.6, 0.5))
_up = dict(hip=(-0.02, 0, -0.03), turn=(6, 0, 0), chest=(6, 0, 0), head=(18, 0, 0), r=(0.25, -0.12, 0.60), l=(0.25, 0.12, 0.60), rw=(0.2, 0.5, 0.8), lw=(0.2, -0.5, 0.8))
_open = dict(chest=(-2, 6, 0), head=(-4, 6, 4), r=(0.22, -0.20, 0.62), rw=(0.4, -0.4, 0.8), l=(0.16, 0.22, 0.52), lw=(0.6, 0.3, 0.6))
_shut = dict(chest=(3, -4, 0), head=(6, -4, -3), r=(0.24, -0.12, 0.56), rw=(0.3, 0.3, 0.9), l=(0.22, 0.17, 0.60), lw=(0.4, -0.2, 0.8))


# ---- the cinematics ----
# Tied to a post: the arms behind the back, the chest pushed out, pulling at the rope from side to side
def _bound(side, up=0.0):
    return dict(hip=(0.01, 0.012 * side, -0.02 + up), turn=(0, 6 * side, 3 * side), chest=(-6, 8 * side, 4 * side), head=(-6, 22 * side, -5 * side),
                r=(-0.13, -0.08, 0.46), l=(-0.13, 0.08, 0.46), rw=(0.1, 0.9, 0.2), lw=(0.1, -0.9, 0.2), rf=(0.03, -0.06, 0.07), lf=(0.03, 0.06, 0.07))


# Small and shaking: the shoulders up, the fists before the mouth
def _shiver(side):
    return dict(hip=(-0.05, 0.006 * side, -0.075), turn=(12, 3 * side, 0), chest=(18, 3 * side, 0), head=(-12, 5 * side, 3 * side), r=(0.15, -0.065, 0.655 + 0.006 * side), l=(0.15, 0.065, 0.655 - 0.006 * side),
                rw=(0.1, 0.4, 1), lw=(0.1, -0.4, 1), rf=(0.02, -0.055, 0.07), lf=(0.0, 0.055, 0.07), rt=(0, 14, 0), lt=(0, -14, 0))


_kneel = dict(hip=(0.02, 0, -0.27), turn=(12, 0, 0), chest=(16, 0, 0), head=(14, 0, 0), r=(0.17, -0.12, 0.27), l=(0.17, 0.12, 0.27), rw=(1, 0.2, 0), lw=(1, -0.2, 0),
              rf=(-0.23, -0.10, 0.09), lf=(-0.23, 0.10, 0.09), rt=(75, -4, 0), lt=(75, 4, 0))
_kneel_out = dict(_kneel, hip=(0.03, 0, -0.285), turn=(17, 0, 0), chest=(24, 0, 0), head=(24, 0, 0))
_fists_low = dict(hip=(0, 0, -0.06), turn=(5, 0, 0), chest=(3, 0, 0), head=(-4, 0, 0), r=(0.14, -0.20, 0.62), l=(0.14, 0.20, 0.62), rw=(0, 0.1, 1), lw=(0, -0.1, 1))
_fists_high = dict(hip=(0, 0, 0.0), turn=(-3, 0, 0), chest=(-7, 0, 0), head=(-12, 0, 0), r=(0.06, -0.21, 0.93), l=(0.06, 0.21, 0.93), rw=(0, 0.1, 1), lw=(0, -0.1, 1))


def _hail(side):
    return dict(chest=(-3, -4, 3), head=(-6, 0, 4), r=(0.06, -0.20 - 0.07 * side, 0.93), rw=(0, -0.4 * side, 1), l=(0.05, 0.19, 0.46))


def _stir(side):
    """Both hands before the body, going from side to side: sweeping, kneading, stirring."""
    return dict(hip=(0, 0.02 * side, -0.035), turn=(8, 14 * side, 0), chest=(8, 14 * side, 0), head=(20, 4 * side, 0),
                r=(0.25, -0.07 + 0.09 * side, 0.50), l=(0.25, 0.07 + 0.09 * side, 0.50), rw=(0.3, 0.5, 0.8), lw=(0.3, -0.5, 0.8))


CLIPS = {'folk': (FOLK, {
    'idle': breathe(FOLK, 2.4),
    'walk': walk(1.0),
    'look': (5.2, True, [(0, {}), (0.7, _left), (1.9, _left), (2.7, _right), (4.1, _right), (5.2, {})]),
    'talk': (2.6, True, [(0, _shut), (0.45, _open), (0.95, _open), (1.35, _shut), (1.75, dict(_open, r=(0.24, -0.17, 0.68), head=(-6, -4, -2))), (2.15, _shut), (2.6, _shut)]),
    'tied': (2.2, True, [(0, _bound(1)), (0.5, _bound(-1, 0.01)), (0.8, _bound(0.7)), (1.15, _bound(-0.4)), (1.6, _bound(-0.6)), (2.2, _bound(1))]),
    'struggle': (0.72, True, [(0, _bound(1)), (0.12, dict(_bound(-0.6, 0.012), head=(-14, -10, 6))), (0.24, _bound(0.8)), (0.38, dict(_bound(-1, 0.012), head=(-12, -26, 5))), (0.54, _bound(0.3)), (0.72, _bound(1))]),
    'scared': (0.36, True, [(0, _shiver(1)), (0.09, _shiver(-1)), (0.18, _shiver(1)), (0.27, _shiver(-1)), (0.36, _shiver(1))]),
    'kneel': (2.0, True, [(0, _kneel), (1.0, _kneel_out), (2.0, _kneel)]),
    'cheer': (0.9, True, [(0, _fists_low), (0.25, _fists_high), (0.45, _fists_low), (0.68, _fists_high), (0.9, _fists_low)]),
    'wave': (1.0, True, [(0, _hail(1)), (0.25, _hail(-1)), (0.5, _hail(1)), (0.75, _hail(-1)), (1.0, _hail(1))]),
    'run': step(FOLK, 0.58, True),
    'nod': (1.25, True, [(0, _up), (0.35, _up), (0.6, _down), (0.8, _down), (1.25, _up)]),
    'sway': (1.8, True, [(0, _stir(1)), (0.9, _stir(-1)), (1.8, _stir(1))]),
    'hop': (0.63, True, [(0, dict(hip=(0, 0, -0.07), r=(0.05, -0.23, 0.52), l=(0.05, 0.23, 0.52))),
                         (0.16, dict(hip=(0, 0, 0.02), rf=(0.0, -0.085, 0.10), lf=(-0.02, 0.085, 0.10), rt=(25, -12, 0), lt=(25, 12, 0), r=(0.08, -0.27, 0.78), l=(0.08, 0.27, 0.78), head=(-8, 0, 0))),
                         (0.32, dict(hip=(0, 0, 0.10), rf=(0.0, -0.085, 0.19), lf=(-0.02, 0.085, 0.19), rt=(30, -12, 0), lt=(30, 12, 0), r=(0.06, -0.25, 0.92), l=(0.06, 0.25, 0.92), head=(-10, 0, 0))),
                         (0.48, dict(hip=(0, 0, 0.0), rf=(0.0, -0.085, 0.09), lf=(-0.02, 0.085, 0.09), rt=(15, -12, 0), lt=(15, 12, 0), r=(0.08, -0.27, 0.76), l=(0.08, 0.27, 0.76))),
                         (0.63, dict(hip=(0, 0, -0.07), r=(0.05, -0.23, 0.52), l=(0.05, 0.23, 0.52)))]),
})}
