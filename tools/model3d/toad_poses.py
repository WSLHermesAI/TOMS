"""toad_poses.py -- the 3D Thicketoad's key poses (docs/engine/29_3D_HERO.md §7). Plain data: change a number, run
make_actors_3d.py thicketoad. The pose keys are hero_poses.py's; places are (forward, left, up) in its own heights: its shoulders
are at 0.52 and 0.13 to the side, an arm reaches 0.33, its hips are at 0.2 and its feet stay on the ground."""

BASE = dict(hip=(0, 0, 0), turn=(0, 0, 0), chest=(0, 0, 0), head=(0, 0, 0), r=(0.13, -0.36, 0.33), l=(0.13, 0.36, 0.33),
            rw=(1, 0, 0), lw=(1, 0, 0), grip=0.0, hold=0.0, draw=0.0, arrow=0.0, aim=0.0,
            rf=(0.03, -0.15, 0.045), lf=(0.03, 0.15, 0.045), rt=(0, 0, 0), lt=(0, 0, 0))

# Waiting, never a statue (boss_poses.py): it squats onto one leg and comes up, then onto the other, its arms swinging with it
_sway_r = dict(hip=(0.01, -0.03, -0.045), turn=(7, -8, 4), chest=(6, -6, 3), head=(-3, 10, -3), r=(0.14, -0.37, 0.28), l=(0.15, 0.37, 0.42))
_sway_l = dict(hip=(0.01, 0.03, -0.045), turn=(7, 8, -4), chest=(6, 6, -3), head=(-3, -10, 3), r=(0.15, -0.37, 0.42), l=(0.14, 0.37, 0.28))
_rise = dict(hip=(-0.005, 0, 0.008), turn=(-2, 0, 0), chest=(-4, 0, 0), head=(-5, 0, 0), r=(0.11, -0.38, 0.39), l=(0.11, 0.38, 0.39))
_low = dict(hip=(-0.03, 0, -0.035), turn=(8, 0, 0), chest=(10, 0, 0), head=(-6, 0, 0), r=(0.10, -0.34, 0.24), l=(0.10, 0.34, 0.24))
_tall = dict(hip=(-0.01, 0, 0.02), turn=(-8, 0, 0), chest=(-10, 0, 0), head=(-8, 0, 0), r=(0.10, -0.31, 0.72), l=(0.10, 0.31, 0.72), rw=(0.4, 0, 1), lw=(0.4, 0, 1))
_down = dict(hip=(0.05, 0, -0.04), turn=(18, 0, 0), chest=(18, 0, 0), head=(-10, 0, 0), r=(0.36, -0.16, 0.20), l=(0.36, 0.16, 0.20), rw=(0.8, 0, -0.6), lw=(0.8, 0, -0.6))

_wind = dict(hip=(-0.03, 0, -0.02), turn=(-4, -26, 0), chest=(-4, -20, 0), r=(-0.10, -0.32, 0.62), rw=(0.3, -0.3, 1), l=(0.22, 0.28, 0.42))
_swipe = dict(hip=(0.05, 0, -0.03), turn=(12, 22, 0), chest=(10, 18, 0), r=(0.38, 0.0, 0.36), rw=(0.9, 0.5, -0.2), l=(-0.02, 0.36, 0.38))
_through = dict(hip=(0.04, 0, -0.03), turn=(12, 34, 0), chest=(10, 26, 0), r=(0.28, 0.18, 0.26), rw=(0.4, 0.9, -0.3), l=(-0.06, 0.34, 0.40))

_low_wind = dict(hip=(-0.02, 0, -0.04), turn=(14, -34, 0), chest=(14, -22, 0), r=(-0.02, -0.40, 0.22), l=(0.24, 0.24, 0.30))
_low_through = dict(hip=(0.03, 0, -0.045), turn=(16, 36, 0), chest=(16, 26, 0), r=(0.36, 0.16, 0.13), rw=(0.4, 0.9, 0), l=(-0.10, 0.32, 0.34))
_high_wind = dict(hip=(-0.02, 0, 0.0), turn=(-6, -34, 0), chest=(-6, -24, 0), r=(-0.08, -0.36, 0.66), l=(0.20, 0.28, 0.50))
_high_through = dict(hip=(0.03, 0, 0.0), turn=(2, 36, 0), chest=(2, 26, 0), r=(0.33, 0.16, 0.62), rw=(0.4, 0.9, 0.2), l=(-0.08, 0.34, 0.44))

_gather = dict(hip=(0, 0, -0.03), turn=(6, 0, 0), chest=(8, 0, 0), head=(4, 0, 0), r=(0.31, -0.10, 0.40), l=(0.31, 0.10, 0.40), rw=(0.4, 0.9, 0), lw=(0.4, -0.9, 0))
_cast = dict(hip=(0.03, 0, 0.0), turn=(2, 0, 0), chest=(-4, 0, 0), head=(-8, 0, 0), r=(0.38, -0.20, 0.56), l=(0.38, 0.20, 0.56), rw=(0.7, 0, 0.8), lw=(0.7, 0, 0.8))

_leap = dict(hip=(0.10, 0, 0.16), turn=(16, 0, 0), chest=(10, 0, 0), head=(-14, 0, 0), r=(0.34, -0.24, 0.70), l=(0.34, 0.24, 0.70), rw=(0.7, 0, 0.7), lw=(0.7, 0, 0.7),
             rf=(-0.02, -0.15, 0.16), lf=(-0.02, 0.15, 0.16), rt=(35, 0, 0), lt=(35, 0, 0))
_land = dict(_down, hip=(0.12, 0, -0.05), rf=(0.10, -0.16, 0.045), lf=(0.10, 0.16, 0.045))


def shake(pose, seconds, count, more=1.0):
    """Trembling with the power it holds, harder toward the end."""
    keys, n = [(0, pose)], count * 2
    for i in range(1, n):
        k = (1 if i % 2 else -1) * more
        now = dict(pose)
        now['turn'] = tuple(a + b for a, b in zip(pose['turn'], (0, 2.5 * k, 2.0 * k)))
        now['hip'] = tuple(a + b for a, b in zip(pose['hip'], (0, 0, -0.006 if i % 2 else 0.0)))
        keys.append((seconds * i / n, now))
    return keys + [(seconds, pose)]


def power(seconds):
    crouch = dict(_low, hip=(-0.04, 0, -0.05), turn=(14, 0, 0), chest=(16, 0, 0), r=(0.18, -0.30, 0.20), l=(0.18, 0.30, 0.20))
    trembling = [(0.5 + t, p) for t, p in shake(crouch, 2.3, 10, 1.4)]
    return (seconds, False, [(0, {})] + trembling + [(3.05, _tall), (3.35, _tall), (seconds, _low)])


CLIPS = {'thicketoad': (BASE, {
    'idle': (2.0, True, [(0, _rise), (0.5, _sway_r), (1.0, _rise), (1.5, _sway_l), (2.0, _rise)]),
    'charge': (0.5, True, shake(_low, 0.5, 2)),
    'attack': (0.70, False, [(0, {}), (0.18, _wind), (0.28, _swipe), (0.36, _through), (0.46, _through), (0.70, {})]),
    'attack_lunge': (0.90, False, [(0, {}), (0.22, _low), (0.40, _leap), (0.52, _land), (0.68, _land), (0.90, {})]),
    'attack_sweep_low': (0.80, False, [(0, {}), (0.24, _low_wind), (0.42, _low_through), (0.56, _low_through), (0.80, {})]),
    'attack_sweep_high': (0.80, False, [(0, {}), (0.24, _high_wind), (0.42, _high_through), (0.56, _high_through), (0.80, {})]),
    'attack_slam': (0.95, False, [(0, {}), (0.30, _tall), (0.42, _tall), (0.54, _down), (0.72, _down), (0.95, {})]),
    'attack_cast': (1.00, False, [(0, {}), (0.35, _gather), (0.50, _gather), (0.62, _cast), (0.80, _cast), (1.00, {})]),
    'special': (0.90, False, [(0, {}), (0.22, _low), (0.42, _tall), (0.54, _down), (0.72, _down), (0.90, {})]),
    'power': power(3.5),
    'transform': (1.0, False, [(0, {}), (0.25, _low), (0.55, _tall), (0.75, _tall), (1.0, {})]),
    'hurt': (0.40, False, [(0, {}), (0.08, dict(hip=(-0.05, 0, -0.01), turn=(-12, 6, 5), chest=(-12, 4, 4), head=(-14, 6, 6), r=(0.04, -0.38, 0.52), l=(0.04, 0.38, 0.50))),
                           (0.18, dict(hip=(-0.05, 0, -0.02), turn=(-10, 5, 4), chest=(-10, 4, 3), head=(-12, 5, 5), r=(0.04, -0.38, 0.50), l=(0.04, 0.38, 0.48))), (0.40, {})]),
    'die': (1.1, False, [(0, {}), (0.14, dict(hip=(-0.04, 0, 0.0), turn=(-16, 0, 8), chest=(-12, 0, 6), head=(-14, 0, 8), r=(0.02, -0.36, 0.58), l=(0.02, 0.36, 0.56))),
                         (0.55, dict(hip=(0.0, 0, -0.06), turn=(18, 0, 0), chest=(22, 0, 0), head=(20, 0, 0), r=(0.22, -0.34, 0.12), l=(0.22, 0.34, 0.12))),
                         (0.90, dict(hip=(0.02, 0, -0.09), turn=(34, 0, 0), chest=(26, 0, 0), head=(26, 0, 0), r=(0.38, -0.30, 0.06), l=(0.38, 0.30, 0.06))),
                         (1.1, dict(hip=(0.02, 0, -0.09), turn=(34, 0, 0), chest=(26, 0, 0), head=(26, 0, 0), r=(0.38, -0.30, 0.06), l=(0.38, 0.30, 0.06)))]),
})}
