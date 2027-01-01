"""boss_poses.py -- the key poses all the 3D bosses share (docs/engine/29_3D_HERO.md section 10). Plain data, written as hero_poses.py
says: change a number, run make_actors_3d.py boss. The clips have the Thicketoad's names (toad_poses.py) and land their blows at its
times, so battle.json fits both. The right hand's thumb side (rw) is where a spear, a staff or a mace points.
"""
from hero_poses import BASE, step
from ultimate_poses import ULTIMATES

# Broad and sure of itself: feet wide, both hands low before it, clear of a round body
BOSS = dict(BASE, hip=(0, 0, -0.045), turn=(4, 0, 0), chest=(4, 0, 0), head=(-4, 0, 0), r=(0.11, -0.25, 0.53), l=(0.11, 0.25, 0.53), rw=(0.5, -0.1, 1), lw=(0.8, -0.1, 0.5),
            rf=(-0.03, -0.13, 0.07), lf=(0.04, 0.13, 0.07), rt=(0, -14, 0), lt=(0, 14, 0))

# Waiting, never a statue (the owner, 2027-01-01): it sinks onto one leg and rises again, then onto the other; its hands come up and
# fall in turn, its head looks about. Seen from the stage's camera: a tenth of its height at the hands, a twentieth at the hips
_sway_r = dict(hip=(0.01, -0.035, -0.095), turn=(9, -9, 4), chest=(8, -6, 3), head=(-2, 12, -4), r=(0.13, -0.28, 0.47), l=(0.14, 0.27, 0.60))
_sway_l = dict(hip=(0.01, 0.035, -0.095), turn=(9, 9, -4), chest=(8, 6, -3), head=(-2, -12, 4), r=(0.14, -0.27, 0.60), l=(0.13, 0.28, 0.47))
_rise = dict(hip=(-0.01, 0, -0.025), turn=(0, 0, 0), chest=(-3, 0, 0), head=(-6, 0, 0), r=(0.10, -0.28, 0.58), l=(0.10, 0.28, 0.58))
_low = dict(hip=(-0.04, 0, -0.10), turn=(12, 0, 0), chest=(12, 0, 0), head=(-4, 0, 0), r=(0.06, -0.27, 0.44), l=(0.06, 0.27, 0.44))
_tall = dict(hip=(-0.02, 0, 0.0), turn=(-8, 0, 0), chest=(-10, 0, 0), head=(-10, 0, 0), r=(0.06, -0.27, 0.93), l=(0.06, 0.27, 0.93), rw=(0.3, 0, 1), lw=(0.3, 0, 1))
_down = dict(hip=(0.06, 0, -0.13), turn=(22, 0, 0), chest=(20, 0, 0), head=(2, 0, 0), r=(0.36, -0.12, 0.37), l=(0.36, 0.12, 0.37), rw=(1, 0, -0.3), lw=(1, 0, -0.3))

_wind = dict(hip=(-0.04, 0, -0.05), turn=(-2, -26, 0), chest=(-4, -20, 0), r=(-0.10, -0.27, 0.80), rw=(-0.2, -0.3, 1), l=(0.20, 0.18, 0.58))
_swipe = dict(hip=(0.06, 0, -0.07), turn=(12, 20, 0), chest=(10, 16, 0), r=(0.33, -0.04, 0.55), rw=(1, 0.3, 0.1), l=(-0.04, 0.27, 0.52))
_through = dict(hip=(0.05, 0, -0.07), turn=(13, 34, 0), chest=(11, 24, 0), r=(0.25, 0.13, 0.44), rw=(0.6, 0.8, -0.3), l=(-0.09, 0.26, 0.54))

_low_wind = dict(hip=(-0.02, 0, -0.12), turn=(14, -34, 0), chest=(14, -22, 0), r=(-0.06, -0.30, 0.42), rw=(-0.2, -1, 0.1), l=(0.22, 0.16, 0.48))
_low_through = dict(hip=(0.04, 0, -0.14), turn=(18, 34, 0), chest=(16, 24, 0), r=(0.31, 0.13, 0.28), rw=(0.5, 0.9, 0), l=(-0.12, 0.25, 0.48))
_high_wind = dict(hip=(-0.02, 0, -0.03), turn=(-4, -34, 0), chest=(-6, -24, 0), r=(-0.08, -0.31, 0.82), rw=(-0.3, -0.8, 0.5), l=(0.18, 0.20, 0.62))
_high_through = dict(hip=(0.04, 0, -0.03), turn=(3, 34, 0), chest=(2, 26, 0), r=(0.27, 0.14, 0.74), rw=(0.5, 0.9, 0.2), l=(-0.10, 0.27, 0.56))

_gather = dict(hip=(0, 0, -0.08), turn=(6, 0, 0), chest=(8, 0, 0), head=(6, 0, 0), r=(0.27, -0.10, 0.56), l=(0.27, 0.10, 0.56), rw=(0.2, 0.2, 1), lw=(0.4, -0.4, 0.8))
_cast = dict(hip=(0.04, 0, -0.03), turn=(2, 0, 0), chest=(-4, 0, 0), head=(-8, 0, 0), r=(0.29, -0.17, 0.80), l=(0.29, 0.17, 0.80), rw=(0.8, 0, 0.7), lw=(0.8, 0, 0.7))

_leap = dict(hip=(0.10, 0, 0.12), turn=(14, 0, 0), chest=(8, 0, 0), head=(-4, 0, 0), r=(0.16, -0.24, 0.93), l=(0.16, 0.24, 0.93), rw=(0.3, 0, 1), lw=(0.3, 0, 1),
             rf=(-0.10, -0.13, 0.20), lf=(-0.02, 0.13, 0.24), rt=(35, -14, 0), lt=(30, 14, 0))
_land = dict(_down, hip=(0.12, 0, -0.14), rf=(0.0, -0.14, 0.07), lf=(0.16, 0.13, 0.07))

_struck = dict(hip=(-0.06, 0, -0.05), turn=(-12, 6, 5), chest=(-12, 4, 4), head=(-16, 6, 6), r=(0.02, -0.28, 0.66), l=(0.02, 0.28, 0.64))
# falling: to its knees, then forward onto its hands and down
_reel = dict(hip=(-0.05, 0, -0.04), turn=(-16, 0, 7), chest=(-12, 0, 5), head=(-16, 0, 8), r=(0.02, -0.28, 0.72), l=(0.02, 0.28, 0.70))
_knees = dict(hip=(0.0, 0, -0.27), turn=(14, 0, 0), chest=(20, 0, 0), head=(24, 0, 0), r=(0.10, -0.24, 0.26), l=(0.10, 0.24, 0.26), rw=(1, 0, 0), lw=(1, 0, 0),
              rf=(-0.24, -0.12, 0.09), lf=(-0.24, 0.12, 0.09), rt=(75, -6, 0), lt=(75, 6, 0))
_fallen = dict(_knees, hip=(0.03, 0, -0.32), turn=(38, 0, 4), chest=(32, 0, 4), head=(40, 0, 8), r=(0.32, -0.20, 0.07), l=(0.32, 0.20, 0.07))


# ---- the cinematics (docs/gameplay/48) ----
# The weapon hand up before the face, then its point at somebody; laughing with the whole body
_lift = dict(hip=(0.01, 0, -0.05), turn=(4, -10, 0), chest=(2, -8, 0), head=(2, 8, 0), r=(0.16, -0.24, 0.80), rw=(0.35, 0.1, 1), l=(0.05, 0.27, 0.50))
_point = dict(hip=(0.06, 0, -0.08), turn=(14, 14, 0), chest=(12, 10, 0), head=(-2, -10, 0), r=(0.36, -0.10, 0.66), rw=(1, 0.1, 0.25), l=(-0.04, 0.28, 0.50))
# The weapon high over the shoulder, about to come down
_raise = dict(hip=(-0.03, 0, -0.03), turn=(-4, -24, 0), chest=(-8, -18, 0), head=(4, 30, 0), r=(0.08, -0.40, 0.80), rw=(0.45, -0.55, 1), l=(0.22, 0.20, 0.58), lw=(0.8, -0.2, 0.5))
_laugh_up = dict(hip=(-0.03, 0, -0.03), turn=(-10, 0, 0), chest=(-12, 0, 0), head=(-20, 0, 0), r=(0.10, -0.26, 0.49), l=(0.10, 0.26, 0.49))
_laugh_in = dict(hip=(-0.02, 0, -0.06), turn=(-3, 0, 0), chest=(-2, 0, 0), head=(-10, 0, 0), r=(0.13, -0.25, 0.53), l=(0.13, 0.25, 0.53))


def stomp(seconds):
    """A heavy walk: the hero's steps, wider and lower, the hands kept off the body."""
    whole, loops, keys = step(BOSS, seconds, False)
    out = []
    for t, pose in keys:
        p = dict(pose, hip=(0, 0, pose['hip'][2] - 0.03), turn=(pose['turn'][0] + 4, pose['turn'][1] * 1.5, 0))
        for foot, side in (('rf', -1), ('lf', 1)):
            p[foot] = (p[foot][0], side * 0.12, p[foot][2])
        for hand, side in (('r', -1), ('l', 1)):
            p[hand] = (p[hand][0] * 0.8 + 0.04, side * 0.26, p[hand][2] + 0.03)
        out.append((t, p))
    return (whole, loops, out)


def shake(pose, seconds, count, more=1.0):
    """Trembling with the power it holds, harder toward the end."""
    keys, n = [(0, pose)], count * 2
    for i in range(1, n):
        k = (1 if i % 2 else -1) * more
        now = dict(pose)
        now['turn'] = tuple(a + b for a, b in zip(pose['turn'], (0, 2.0 * k, 1.5 * k)))
        now['hip'] = tuple(a + b for a, b in zip(pose['hip'], (0, 0, -0.008 if i % 2 else 0.0)))
        keys.append((seconds * i / n, now))
    return keys + [(seconds, pose)]


def power(seconds):
    crouch = dict(_low, hip=(-0.05, 0, -0.14), turn=(18, 0, 0), chest=(18, 0, 0), head=(-2, 0, 0), r=(0.10, -0.27, 0.40), l=(0.10, 0.27, 0.40))
    trembling = [(0.5 + t, p) for t, p in shake(crouch, 2.3, 10, 1.4)]
    return (seconds, False, [(0, {})] + trembling + [(3.05, _tall), (3.35, _tall), (seconds, _low)])


CLIPS = {'boss': (BOSS, {
    'idle': (2.4, True, [(0, _rise), (0.6, _sway_r), (1.2, _rise), (1.8, _sway_l), (2.4, _rise)]),
    'charge': (0.5, True, shake(_low, 0.5, 2)),
    'attack': (0.70, False, [(0, {}), (0.18, _wind), (0.30, _swipe), (0.38, _through), (0.46, _through), (0.70, {})]),
    'attack_lunge': (0.90, False, [(0, {}), (0.22, _low), (0.40, _leap), (0.52, _land), (0.68, _land), (0.90, {})]),
    'attack_sweep_low': (0.80, False, [(0, {}), (0.24, _low_wind), (0.42, _low_through), (0.56, _low_through), (0.80, {})]),
    'attack_sweep_high': (0.80, False, [(0, {}), (0.24, _high_wind), (0.42, _high_through), (0.56, _high_through), (0.80, {})]),
    'attack_slam': (0.95, False, [(0, {}), (0.30, _tall), (0.42, _tall), (0.54, _down), (0.72, _down), (0.95, {})]),
    'attack_cast': (1.00, False, [(0, {}), (0.35, _gather), (0.50, _gather), (0.62, _cast), (0.80, _cast), (1.00, {})]),
    'special': (0.90, False, [(0, {}), (0.22, _low), (0.42, _tall), (0.54, _down), (0.72, _down), (0.90, {})]),
    'power': power(3.5),
    'transform': (1.0, False, [(0, {}), (0.25, _low), (0.55, _tall), (0.75, _tall), (1.0, {})]),
    'walk': stomp(0.95),
    'threaten': (1.9, False, [(0, {}), (0.35, _lift), (0.70, _lift), (0.92, _point), (1.55, _point), (1.9, {})]),
    'raise': (0.6, True, shake(_raise, 0.6, 2, 0.7)),
    'laugh': (0.64, True, [(0, _laugh_in), (0.16, _laugh_up), (0.32, _laugh_in), (0.48, _laugh_up), (0.64, _laugh_in)]),
    'hurt': (0.40, False, [(0, {}), (0.08, _struck), (0.18, _struck), (0.40, {})]),
    'die': (1.2, False, [(0, {}), (0.14, _reel), (0.55, _knees), (0.70, _knees), (1.0, _fallen), (1.2, _fallen)]),
}), 'boss_ult': (BOSS, ULTIMATES)}   # each boss's own, a file only the bosses read (docs/gameplay/56)
