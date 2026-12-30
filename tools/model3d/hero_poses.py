"""hero_poses.py -- the 3D hero's key poses (docs/engine/29_3D_HERO.md). Plain data: change a number, run make_actors_3d.py hero.

Places are (forward, left, up) in hero heights, from the ground under him: he is about 1 tall, his shoulders are at 0.71 and
his hips at 0.5. An arm reaches about 0.28 from its shoulder. Turns are in degrees.

A pose:
  hip   the hips' move from standing            turn  the hips: (lean forward, turn to his left, tilt to his left)
  chest the chest on top of the hips' turn      head  where the head turns, from the enemy's direction
  r, l  the fists' places                       rw, lw  where the thumb side of a fist points: the weapon's upper end
  grip  0 to 1: the left hand holds the weapon in the right one, `hold` below (-) or above (+) the right hand
  draw  0 to 1: the right hand holds the bow's string; 1 is fully drawn      arrow  0 or 1: an arrow is on the string
  aim   0 to 1: the bow looks at the enemy, not along the forearm
  rf, lf  the ankles (standing: 0.07 up)        rt, lt  the feet: (toes down, turned to his left)
A clip is (seconds, loops, [(second, changes to the family's base pose), ...]).
"""
from math import cos, pi

from gait import gait

BASE = dict(hip=(0, 0, -0.035), turn=(0, 0, 0), chest=(0, 0, 0), head=(0, 0, 0), r=(0.12, -0.16, 0.5), l=(0.12, 0.16, 0.5),
            rw=(1, 0, 0.4), lw=(1, 0, 0.4), grip=0.0, hold=-0.1, draw=0.0, arrow=0.0, aim=0.0,
            rf=(0.09, -0.09, 0.07), lf=(-0.10, 0.10, 0.07), rt=(0, -10, 0), lt=(0, 35, 0))

SWORD = dict(BASE, turn=(4, 22, 0), chest=(4, 6, 0), r=(0.20, -0.09, 0.53), rw=(0.45, 0.2, 0.85), l=(0.06, 0.19, 0.53), lw=(0.9, -0.3, 0.3))
STAFF = dict(BASE, turn=(2, -20, 0), chest=(2, -6, 0), r=(0.12, -0.17, 0.54), rw=(0.18, 0.06, 1), l=(0.15, 0.15, 0.55), lw=(0.8, -0.4, 0.4),
             rf=(-0.09, -0.10, 0.07), lf=(0.09, 0.08, 0.07), rt=(0, -35, 0), lt=(0, 8, 0))
BOW = dict(BASE, turn=(3, -42, 0), chest=(3, -10, 0), l=(0.23, 0.03, 0.53), lw=(0.35, -0.45, 0.8), r=(0.10, -0.10, 0.50), rw=(0.7, 0.5, 0.4),
           rf=(-0.10, -0.09, 0.07), lf=(0.10, 0.06, 0.07), rt=(0, -60, 0), lt=(0, -5, 0))


def breathe(base, seconds):
    """Standing: the chest and hands rise a little and settle."""
    up = lambda p, d: (p[0], p[1], p[2] + d)
    high = dict(hip=up(base['hip'], -0.008), chest=(base['chest'][0] - 2.5,) + base['chest'][1:], r=up(base['r'], 0.010), l=up(base['l'], 0.012))
    return (seconds, True, [(0, {}), (seconds / 2, high), (seconds, {})])


def hurt(base):
    back = dict(hip=(-0.07, 0, -0.05), turn=(-14, base['turn'][1] + 8, 0), chest=(-14, base['chest'][1] + 6, 4), head=(-16, 10, 6),
                r=(0.10, -0.22, 0.62), l=(0.10, 0.22, 0.60))
    return (0.5, False, [(0, {}), (0.09, back), (0.2, back), (0.5, {})])


def die(base):
    knees = dict(hip=(-0.02, 0, -0.20), turn=(8, base['turn'][1], 0), chest=(18, 0, 0), head=(28, 0, 0), r=(0.10, -0.18, 0.30), l=(0.12, 0.17, 0.32),
                 rw=(0.9, -0.2, 0), rf=(-0.16, -0.09, 0.07), lf=(-0.18, 0.09, 0.07), rt=(45, -8, 0), lt=(45, 10, 0))
    lying = dict(hip=(0.02, 0, -0.41), turn=(84, 0, 0), chest=(2, 0, 0), head=(74, 28, 0), r=(0.38, -0.19, 0.045), l=(0.40, 0.16, 0.045),
                 rw=(0.8, 0.6, 0.02), lw=(0.9, -0.4, 0), rf=(-0.40, -0.09, 0.07), lf=(-0.41, 0.08, 0.07), rt=(82, -8, 0), lt=(82, 10, 0))
    return (1.3, False, [(0, {}), (0.12, dict(hurt(base)[2][1][1])), (0.5, knees), (0.68, knees), (0.98, lying), (1.3, lying)])


def hurt_big(base):
    """Knocked back onto one knee, then up again."""
    flung = dict(hip=(-0.14, 0, -0.03), turn=(-24, base['turn'][1] + 10, 0), chest=(-20, 8, 6), head=(-22, 12, 8), r=(0.12, -0.26, 0.72), l=(0.14, 0.24, 0.70),
                 rf=(-0.02, -0.09, 0.12), lf=(-0.20, 0.10, 0.07))
    knee = dict(hip=(-0.10, 0, -0.21), turn=(16, base['turn'][1], 0), chest=(18, 0, 0), head=(16, 0, 0), r=(0.13, -0.17, 0.30), l=(0.12, 0.15, 0.34), rw=(0.8, -0.2, 0.2),
                rf=(0.09, -0.09, 0.07), lf=(-0.26, 0.09, 0.08), lt=(45, 12, 0))
    return (1.6, False, [(0, {}), (0.12, flung), (0.24, flung), (0.5, knee), (1.05, knee), (1.6, {})])


def win(base):
    """The weapon up to the sky, held."""
    side, other = ('l', 'r') if base is BOW else ('r', 'l')
    out = -1 if side == 'r' else 1
    dip = dict(hip=(0, 0, -0.10), turn=(10, 0, 0), chest=(8, 0, 0), head=(6, 0, 0), **{side: (0.16, 0.16 * out, 0.46), side + 'w': (0.8, 0, 0.6)})
    up = dict(hip=(0, 0, 0.0), turn=(-4, 0, 0), chest=(-8, 0, 0), head=(-10, 0, 0), **{side: (0.06, 0.15 * out, 0.96), side + 'w': (0.05, 0.05 * out, 1), other: (0.02, -0.17 * out, 0.52)})
    return (1.4, False, [(0, {}), (0.28, dip), (0.55, up), (1.4, up)])


# ---- the sword ----
_raised = dict(hip=(-0.05, 0, -0.06), turn=(-5, -12, 0), chest=(-8, -18, 0), r=(-0.05, -0.17, 0.88), rw=(-0.55, 0.15, 0.75), l=(0.20, 0.10, 0.62))
_cut_top = dict(hip=(0.04, 0, -0.04), turn=(6, 8, 0), chest=(4, 4, 0), r=(0.17, -0.09, 0.86), rw=(0.45, 0.05, 0.9), l=(0.10, 0.18, 0.58), rf=(0.17, -0.09, 0.10))
_cut_mid = dict(hip=(0.08, 0, -0.07), turn=(12, 28, 0), chest=(10, 14, 0), r=(0.31, 0.0, 0.62), rw=(0.95, 0.2, 0.05), l=(-0.02, 0.22, 0.54), rf=(0.22, -0.09, 0.07))
_cut_low = dict(hip=(0.08, 0, -0.09), turn=(14, 40, 0), chest=(14, 22, 0), r=(0.24, 0.15, 0.42), rw=(0.55, 0.65, -0.45), l=(-0.08, 0.20, 0.56), rf=(0.22, -0.09, 0.07))

_big_crouch = dict(hip=(-0.05, 0, -0.13), turn=(10, -8, 0), chest=(10, -12, 0), r=(-0.02, -0.17, 0.52), rw=(-0.5, -0.3, 0.8), l=(0.04, -0.06, 0.44), grip=1)
_big_air = dict(hip=(0.08, 0, 0.20), turn=(-10, 4, 0), chest=(-16, 0, 0), r=(0.0, -0.02, 1.16), rw=(-0.75, 0.05, 0.62), grip=1,
                rf=(0.05, -0.09, 0.34), lf=(-0.06, 0.09, 0.24), rt=(30, -8, 0), lt=(45, 15, 0))
_big_top = dict(_big_air, hip=(0.16, 0, 0.13), turn=(4, 6, 0), chest=(4, 0, 0), r=(0.27, -0.01, 1.03), rw=(0.35, 0.02, 0.93), rf=(0.24, -0.09, 0.24), lf=(0.02, 0.09, 0.17))
_big_slam = dict(hip=(0.20, 0, -0.15), turn=(24, 14, 0), chest=(20, 2, 0), head=(6, 0, 0), r=(0.45, 0.0, 0.38), rw=(0.88, 0.05, -0.32), grip=1,
                 rf=(0.36, -0.09, 0.07), lf=(0.03, 0.10, 0.08), lt=(30, 25, 0))

# The jump to a monster and back (docs/gameplay/41 §4). The way and its arc are the program's (hero_approach.h); here only the body moves.
_jump_low = dict(hip=(-0.03, 0, -0.17), turn=(20, 6, 0), chest=(16, -8, 0), head=(4, 0, 0), r=(-0.10, -0.20, 0.44), rw=(-0.7, -0.2, 0.55), l=(-0.08, 0.20, 0.44))
_jump_off = dict(hip=(0.10, 0, 0.03), turn=(20, 0, 0), chest=(2, -10, 0), head=(-4, 0, 0), r=(-0.04, -0.20, 0.74), rw=(-0.65, 0, 0.7), l=(0.22, 0.14, 0.72),
                 rf=(0.10, -0.09, 0.20), rt=(5, -8, 0), lf=(-0.22, 0.09, 0.13), lt=(60, 12, 0))
_jump_air = dict(hip=(0.03, 0, 0.04), turn=(6, -8, 0), chest=(-8, -14, 0), head=(4, 0, 0), r=(-0.05, -0.15, 0.96), rw=(-0.7, 0.1, 0.68), l=(0.20, 0.16, 0.66),
                 rf=(0.16, -0.10, 0.32), rt=(12, -8, 0), lf=(-0.12, 0.09, 0.26), lt=(55, 12, 0))
_jump_down = dict(hip=(-0.03, 0, 0.02), turn=(4, -8, 0), chest=(2, -14, 0), head=(8, 0, 0), r=(-0.03, -0.16, 0.93), rw=(-0.6, 0.1, 0.75), l=(0.18, 0.18, 0.62),
                  rf=(0.18, -0.10, 0.12), rt=(-12, -8, 0), lf=(-0.02, 0.10, 0.14), lt=(20, 18, 0))
_jump_land = dict(hip=(0.02, 0, -0.18), turn=(20, 4, 0), chest=(12, -10, 0), head=(2, 0, 0), r=(0.02, -0.21, 0.60), rw=(-0.45, -0.1, 0.85), l=(0.18, 0.21, 0.42),
                  rf=(0.20, -0.10, 0.07), lf=(-0.12, 0.11, 0.07), lt=(15, 30, 0))
_hop_low = dict(hip=(0.03, 0, -0.14), turn=(14, 14, 0), chest=(12, 4, 0), r=(0.18, -0.12, 0.44), l=(0.08, 0.20, 0.46), rf=(0.14, -0.09, 0.07), lf=(-0.08, 0.10, 0.07))
_hop_air = dict(hip=(-0.06, 0, 0.03), turn=(-8, 16, 0), chest=(6, 4, 0), head=(6, 0, 0), r=(0.20, -0.14, 0.62), rw=(0.6, 0.1, 0.75), l=(0.10, 0.24, 0.66),
                rf=(0.16, -0.09, 0.24), rt=(-8, -8, 0), lf=(0.02, 0.10, 0.20), lt=(25, 18, 0))
_hop_land = dict(hip=(-0.05, 0, -0.14), turn=(14, 18, 0), chest=(10, 6, 0), head=(4, 0, 0), r=(0.20, -0.13, 0.46), l=(0.10, 0.22, 0.44), rf=(0.10, -0.09, 0.07), lf=(-0.18, 0.10, 0.07), lt=(12, 32, 0))

# ---- the staff ----
_st_gather = dict(hip=(-0.04, 0, -0.06), turn=(-3, -30, 0), chest=(-4, -12, 0), r=(0.03, -0.15, 0.62), rw=(-0.12, 0.05, 1), l=(0.16, -0.02, 0.76), lw=(0.4, -0.6, 0.7))
_st_wind = dict(hip=(-0.06, 0, -0.07), turn=(-6, -40, 0), chest=(-8, -20, 0), r=(-0.03, -0.20, 0.68), rw=(-0.45, 0.0, 0.9), l=(0.20, 0.08, 0.70))
_st_thrust = dict(hip=(0.08, 0, -0.07), turn=(10, 14, 0), chest=(8, 14, 0), r=(0.29, -0.06, 0.68), rw=(0.72, 0.1, 0.68), l=(0.05, 0.23, 0.55), lf=(0.18, 0.08, 0.07))
_st_lift = dict(hip=(0.0, 0, 0.0), turn=(-6, -12, 0), chest=(-12, -4, 0), head=(-14, 0, 0), r=(0.10, -0.08, 0.97), rw=(0.05, 0.02, 1), l=(0.14, 0.20, 0.86), lw=(0.2, 0.3, 0.9))
_st_low = dict(hip=(0.06, 0, -0.14), turn=(16, 8, 0), chest=(16, 6, 0), head=(4, 0, 0), r=(0.26, -0.05, 0.46), rw=(0.50, 0.04, 0.87), l=(0.27, 0.17, 0.52), lf=(0.18, 0.08, 0.07))

# ---- the bow ----
_aim = dict(turn=(0, -58, 0), chest=(0, -14, 0), l=(0.31, 0.03, 0.715), lw=(0.0, -0.12, 1), rw=(0.05, 0.25, 1), arrow=1, aim=1)
_nock = dict(_aim, draw=0.05)
_full = dict(_aim, hip=(-0.02, 0, -0.045), draw=1.0)
_loose = dict(_full, draw=0.0, arrow=0, r=(0.02, 0.033, 0.715))   # one frame later: the string is gone, the hand still there
_away = dict(_aim, l=(0.315, 0.05, 0.71), lw=(0.25, -0.15, 0.95), r=(0.0, -0.05, 0.73), rw=(0.05, 0.25, 1), arrow=0, chest=(-2, -20, 0))
_high = dict(_full, hip=(-0.05, 0, -0.09), turn=(-8, -58, 0), chest=(-8, -14, 0), head=(-10, 0, 0), l=(0.27, 0.03, 0.83), lw=(-0.38, -0.1, 0.92), rw=(-0.3, 0.25, 0.9))
_high_loose = dict(_high, draw=0.0, arrow=0, r=(-0.044, 0.053, 0.684))
_high_away = dict(_away, hip=(-0.05, 0, -0.06), turn=(-8, -58, 0), l=(0.27, 0.04, 0.83), lw=(-0.2, -0.1, 0.95), r=(-0.10, -0.19, 0.69), rw=(-0.3, 0.25, 0.9))


def loop_hold(pose, seconds, lift=0.006):
    more = dict(pose)
    more['hip'] = tuple(a + b for a, b in zip(pose.get('hip', BASE['hip']), (0, 0, -lift)))
    more['chest'] = tuple(a + b for a, b in zip(pose.get('chest', (0, 0, 0)), (-1.5, 0, 0)))
    return (seconds, True, [(0, pose), (seconds / 2, more), (seconds, pose)])


def step(base, seconds, run):
    """A stomp on the spot: 4 poses, the second half mirrors the first. The bosses' walk is made of it; the hero and the people walk by gait.py."""
    s, lift, lean = (0.21, 0.17, 12) if run else (0.13, 0.05, 3)
    down, high = (-0.06, -0.005) if run else (-0.035, -0.012)
    arm = 0.17 if run else 0.10
    up = 0.60 if run else 0.48
    front, back = (-12, 0, 0), (32 if run else 22, 0, 0)

    def half(sign):   # sign 1: the right foot in front
        a, b = ('rf', 'lf') if sign > 0 else ('lf', 'rf')
        at, bt = ('rt', 'lt') if sign > 0 else ('lt', 'rt')
        sa, sb = (-0.07, 0.07) if sign > 0 else (0.07, -0.07)
        reach = {a: (s, sa, 0.08), b: (-s, sb, 0.12 if run else 0.10), at: front, bt: back,
                 'hip': (0, 0, down), 'turn': (lean, 7 * sign, 0), 'chest': (2, -14 * sign, 0),
                 'r': (-arm * sign + 0.03, -0.17, up), 'l': (arm * sign + 0.03, 0.17, up)}
        middle = {a: (-0.01, sa, 0.07), b: (0.03 if run else 0.0, sb, 0.07 + lift), at: (0, 0, 0), bt: (25, 0, 0),
                  'hip': (0, 0, high), 'turn': (lean, 0, 0), 'chest': (2, 0, 0), 'r': (0.05, -0.18, up - 0.03), 'l': (0.05, 0.18, up - 0.03)}
        return reach, middle
    r1, m1 = half(1)
    r2, m2 = half(-1)
    return (seconds, True, [(0, r1), (seconds / 4, m1), (seconds / 2, r2), (seconds * 3 / 4, m2), (seconds, r1)])


# ---- walking and running with a weapon (gait.py): the arm that holds it swings less ----
def _carried(fists, hand, way, less, place, thumb):
    """That fist nearer to a place of its own: less 0 swings as the other one, 1 stays there."""
    fists[hand] = tuple(a + (b - a) * less for a, b in zip(fists[hand], place))
    fists[hand + 'w'] = (thumb[0], thumb[1], thumb[2] + 0.16 * way * (1 - less))


def sword_arm(run, fists, p):
    way = -cos(2 * pi * p)   # 1: the right arm in front
    _carried(fists, 'r', way, 0.35 if run else 0.25, (0.05, -0.19, 0.53) if run else (0.03, -0.185, 0.46), (1, -0.12, 0.45) if run else (1, -0.10, -0.22))


def staff_arm(run, fists, p):
    way = -cos(2 * pi * p)
    if run:   # along his side
        _carried(fists, 'r', way, 0.5, (0.04, -0.20, 0.52), (1, -0.06, 0.28))
    else:     # upright, as a walking staff
        _carried(fists, 'r', way, 0.55, (0.10, -0.20, 0.53), (0.10 - 0.10 * way, -0.05, 1))


def bow_arm(run, fists, p):
    way = cos(2 * pi * p)    # 1: the left arm in front
    _carried(fists, 'l', way, 0.45 if run else 0.30, (0.05, 0.195, 0.52) if run else (0.03, 0.185, 0.455), (1, 0.10, 0.32) if run else (1, 0.10, 0.02))


# At ease, his hands empty and low: the story's cinematics (docs/gameplay/48), the weapon put away. The same for every weapon
def ease(base):
    pose = dict(hip=(0, 0, 0.004), turn=(0, 0, 0), chest=(0, 0, 0), head=(0, 0, 0), r=(0.03, -0.17, 0.445), l=(0.03, 0.17, 0.445), rw=(1, 0.15, 0.1), lw=(1, -0.15, 0.1),
                grip=0.0, draw=0.0, arrow=0.0, aim=0.0, rf=(0.005, -0.075, 0.07), lf=(-0.02, 0.08, 0.07), rt=(0, -12, 0), lt=(0, 14, 0))
    out = dict(pose, chest=(-2.5, 0, 0), r=(0.03, -0.173, 0.453), l=(0.03, 0.173, 0.453))
    return (2.6, True, [(0, pose), (1.3, out), (2.6, pose)])


CLIPS = {
    'sword': (SWORD, {
        'idle': breathe(SWORD, 1.8),
        'charge': loop_hold(_raised, 0.8),
        'attack': (0.75, False, [(0, _raised), (0.09, _cut_top), (0.15, _cut_mid), (0.22, _cut_low), (0.40, _cut_low), (0.75, {})]),
        'attack_big': (1.25, False, [(0, {}), (0.20, _big_crouch), (0.42, _big_air), (0.52, _big_top), (0.62, _big_slam), (0.92, _big_slam), (1.25, {})]),
        'miss': (0.85, False, [(0, _raised), (0.12, _cut_top), (0.20, _cut_mid), (0.30, dict(_cut_low, hip=(0.12, 0.03, -0.11), turn=(24, 48, 6), chest=(20, 26, 0), head=(14, 10, 0))),
                               (0.50, dict(_cut_low, hip=(0.12, 0.03, -0.10), turn=(22, 44, 4), chest=(18, 24, 0), head=(16, 8, 0))), (0.85, {})]),
        'jump_in': (0.60, False, [(0, {}), (0.17, _jump_low), (0.23, _jump_low), (0.30, _jump_off), (0.44, _jump_air), (0.60, _jump_down)]),
        'land': (0.33, False, [(0, _jump_down), (0.07, _jump_land), (0.13, _jump_land), (0.33, _raised)]),
        'jump_back': (0.60, False, [(0, {}), (0.08, _hop_low), (0.21, _hop_air), (0.29, _hop_air), (0.37, _hop_land), (0.60, {})]),
        'hurt': hurt(SWORD), 'hurt_big': hurt_big(SWORD), 'die': die(SWORD), 'win': win(SWORD),
        'walk': gait(False, sword_arm), 'run': gait(True, sword_arm), 'ease': ease(SWORD)}),
    'staff': (STAFF, {
        'idle': breathe(STAFF, 2.0),
        'charge': loop_hold(_st_gather, 0.9),
        'attack': (0.80, False, [(0, _st_gather), (0.14, _st_wind), (0.26, _st_thrust), (0.48, _st_thrust), (0.80, {})]),
        'attack_big': (1.35, False, [(0, {}), (0.25, _st_low), (0.55, _st_lift), (0.78, _st_lift), (0.92, _st_thrust), (1.08, _st_thrust), (1.35, {})]),
        'miss': (0.90, False, [(0, _st_gather), (0.14, _st_wind), (0.28, _st_thrust), (0.45, dict(_st_low, head=(24, 0, 0))), (0.62, dict(_st_low, head=(24, 0, 0))), (0.90, {})]),
        'hurt': hurt(STAFF), 'hurt_big': hurt_big(STAFF), 'die': die(STAFF), 'win': win(STAFF),
        'walk': gait(False, staff_arm), 'run': gait(True, staff_arm), 'ease': ease(STAFF)}),
    'bow': (BOW, {
        'idle': breathe(BOW, 1.9),
        'charge': (1.0, False, [(0, {}), (0.22, _nock), (0.34, _nock), (0.75, _full), (1.0, _full)]),
        'attack': (0.70, False, [(0, _full), (2 / 30, _full), (3 / 30, _loose), (0.2, _away), (0.34, _away), (0.70, {})]),
        'attack_big': (1.30, False, [(0, {}), (0.20, _nock), (0.60, _high), (25 / 30, _high), (26 / 30, _high_loose), (0.96, _high_away), (1.05, _high_away), (1.30, {})]),
        'miss': (0.9, False, [(0, _full), (2 / 30, _full), (3 / 30, _loose), (0.2, _away), (0.30, dict(_away, head=(18, 0, 0), l=(0.26, 0.06, 0.60))), (0.55, dict(_away, head=(18, 0, 0), l=(0.25, 0.06, 0.58))), (0.9, {})]),
        'hurt': hurt(BOW), 'hurt_big': hurt_big(BOW), 'die': die(BOW), 'win': win(BOW),
        'walk': gait(False, bow_arm), 'run': gait(True, bow_arm), 'ease': ease(BOW)}),
}
