"""ultimate_poses.py -- the bosses' ultimates as key poses (docs/gameplay/56_BOSS_ULTIMATES.md), written as hero_poses.py says. Each is a
way to gather its strength (0 to 1.7 s, under the introduction) and a blow that lands at 2.6 s; tools/battle3d/ultimates.py says which two go
together for which boss, no two bosses the same. boss_poses.py adds them to the bosses' shared clips: run make_actors_3d.py boss."""
import sys
from math import cos, radians, sin
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'battle3d'))
from ultimates import HIT_MS, MS, TABLE, clip  # noqa: E402

HIT, END = HIT_MS / 1000, MS / 1000


def P(hip=(0, 0, -0.045), turn=(4, 0, 0), chest=(4, 0, 0), head=(-4, 0, 0), r=(0.11, -0.25, 0.53), l=None, rw=(0.5, -0.1, 1), lw=None, rf=(-0.03, -0.13, 0.07), lf=(0.04, 0.13, 0.07), rt=(0, -14, 0), lt=(0, 14, 0)):
    """A whole pose; the left hand does as the right one unless it is given."""
    other = lambda p: (p[0], -p[1], p[2])
    return dict(hip=hip, turn=turn, chest=chest, head=head, r=r, l=l or other(r), rw=rw, lw=lw or other(rw), rf=rf, lf=lf, rt=rt, lt=lt)


def round_(p, deg):
    """The whole pose turned to its left: the feet and hands too."""
    a = radians(deg)
    at = lambda v: (v[0] * cos(a) - v[1] * sin(a), v[0] * sin(a) + v[1] * cos(a), v[2])
    out = {k: at(p[k]) for k in ('hip', 'r', 'l', 'rw', 'lw', 'rf', 'lf')}
    yaw = lambda v: (v[0], v[1] + deg, v[2])
    return dict(out, turn=yaw(p['turn']), chest=p['chest'], head=yaw(p['head']), rt=yaw(p['rt']), lt=yaw(p['lt']))


def up(p, by, tuck=0.0):
    """Off the ground: the whole body higher, the feet hanging or drawn in."""
    f = lambda v, s: (v[0] - 0.04, v[1] * 0.8, v[2] + by + tuck)
    lift = lambda v: (v[0], v[1], v[2] + by)
    return dict(p, hip=lift(p['hip']), r=lift(p['r']), l=lift(p['l']), rf=f(p['rf'], -1), lf=f(p['lf'], 1), rt=(35, -10, 0), lt=(30, 10, 0))


def shaking(t0, t1, pose, step=0.11, deg=2.0):
    out, t, k = [], t0, 1
    while t < t1:
        a = pose['turn']
        out.append((round(t, 3), dict(pose, turn=(a[0], a[1] + deg * k, a[2] + deg * 0.7 * k))))
        t, k = t + step, -k
    return out + [(t1, pose)]


STAND = P()
LOW = P(hip=(-0.04, 0, -0.13), turn=(17, 0, 0), chest=(17, 0, 0), head=(-6, 0, 0), r=(0.10, -0.27, 0.40))
WIDE = P(hip=(-0.02, 0, -0.03), turn=(-8, 0, 0), chest=(-12, 0, 0), head=(-14, 0, 0), r=(0.03, -0.36, 0.72), rw=(0.2, -0.6, 1))
HIGH = P(hip=(-0.02, 0, 0), turn=(-8, 0, 0), chest=(-10, 0, 0), head=(-12, 0, 0), r=(0.05, -0.24, 0.95), rw=(0.2, 0, 1))
BALL = P(hip=(-0.02, 0, -0.17), turn=(26, 0, 0), chest=(30, 0, 0), head=(18, 0, 0), r=(0.20, -0.09, 0.42), rw=(0.3, 0.5, 1))
DOWN = P(hip=(0.06, 0, -0.14), turn=(24, 0, 0), chest=(22, 0, 0), head=(2, 0, 0), r=(0.36, -0.12, 0.33), rw=(1, 0, -0.3))
FORE = P(hip=(0.05, 0, -0.05), turn=(8, 0, 0), chest=(4, 0, 0), head=(-6, 0, 0), r=(0.34, -0.13, 0.66), rw=(0.8, 0, 0.7))
DUCKED = P(hip=(0.05, 0, -0.16), turn=(20, 0, 0), chest=(16, 0, 0), head=(-4, 0, 0), r=(0.28, -0.18, 0.36))

R_BACK = P(hip=(-0.05, 0, -0.06), turn=(0, -34, 0), chest=(-4, -24, 0), head=(0, 30, 0), r=(-0.12, -0.30, 0.76), l=(0.22, 0.18, 0.60), rw=(-0.3, -0.4, 1), lw=(0.8, -0.1, 0.5))
R_THROUGH = P(hip=(0.07, 0, -0.08), turn=(14, 36, 0), chest=(12, 26, 0), head=(0, -30, 0), r=(0.27, 0.14, 0.44), l=(-0.10, 0.27, 0.55), rw=(0.6, 0.8, -0.3), lw=(0.8, -0.1, 0.5))
L_BACK = P(hip=(-0.04, 0, -0.06), turn=(0, 34, 0), chest=(-4, 24, 0), head=(0, -30, 0), r=(0.22, -0.18, 0.60), l=(-0.12, 0.30, 0.78), rw=(0.8, 0.1, 0.5), lw=(-0.3, 0.4, 1))
L_THROUGH = P(hip=(0.07, 0, -0.08), turn=(14, -36, 0), chest=(12, -26, 0), head=(0, 30, 0), r=(-0.10, -0.27, 0.55), l=(0.27, -0.14, 0.44), rw=(0.8, 0.1, 0.5), lw=(0.6, -0.8, -0.3))
R_UP = P(hip=(0.01, 0, -0.03), turn=(0, -12, 0), chest=(-8, -8, 0), head=(-18, 8, 0), r=(0.06, -0.20, 0.97), l=(0.06, 0.28, 0.48), rw=(0.05, 0, 1), lw=(0.8, 0.1, 0.5))
R_POINT = P(hip=(0.07, 0, -0.07), turn=(12, 16, 0), chest=(10, 10, 0), head=(-4, -12, 0), r=(0.38, -0.08, 0.68), l=(-0.06, 0.28, 0.50), rw=(1, 0.1, 0.2), lw=(0.8, 0.1, 0.5))
THRUST = P(hip=(0.12, 0, -0.10), turn=(16, 30, 0), chest=(10, 14, 0), head=(-4, -24, 0), r=(0.43, -0.03, 0.60), l=(-0.12, 0.26, 0.56), rw=(1, 0, 0.05), lw=(0.8, 0.1, 0.5), rf=(0.14, -0.13, 0.07), lf=(-0.12, 0.14, 0.07))
AT_HIP = P(hip=(-0.03, 0, -0.13), turn=(14, 38, 0), chest=(12, 16, 0), head=(0, -36, 0), r=(0.09, 0.15, 0.44), l=(0.03, 0.22, 0.44), rw=(0.9, -0.3, 0.1), lw=(0.9, -0.3, 0.1), rf=(0.10, -0.13, 0.07), lf=(-0.12, 0.14, 0.07))
PRAY = P(hip=(0, 0, -0.05), turn=(4, 0, 0), chest=(8, 0, 0), head=(20, 0, 0), r=(0.20, -0.03, 0.62), rw=(0.1, 0.1, 1))
BOOK = P(hip=(0, 0, -0.05), turn=(4, 0, 0), chest=(10, 0, 0), head=(18, 0, 0), r=(0.25, -0.11, 0.55), rw=(0.6, 0.6, 0.6))
CROSSED = P(hip=(-0.02, 0, -0.08), turn=(12, 0, 0), chest=(14, 0, 0), head=(14, 0, 0), r=(0.19, 0.10, 0.60), rw=(0.1, 0.5, 1))
HANDS_DOWN = P(hip=(0.05, 0, -0.24), turn=(36, 0, 0), chest=(28, 0, 0), head=(-16, 0, 0), r=(0.33, -0.14, 0.13), rw=(1, 0, 0), rf=(-0.10, -0.14, 0.07), lf=(0.06, 0.14, 0.07))


def leaning(p, side, lean=0):
    t = p['turn']
    return dict(p, hip=(p['hip'][0], 0.05 * side, p['hip'][2]), turn=(t[0] + lean, t[1], t[2] + 12 * side))


def spins(p, t0, t1, turns, last=None):
    """Round and round, a step for each sixth of a turn."""
    n = 6 * turns
    return [(t0 + (t1 - t0) * i / n, round_(last if last and i == n else p, 360 * i / 6)) for i in range(n + 1)]


_one_up = lambda a: dict(WIDE, r=(0.05, -0.27, 0.52 + 0.42 * a), l=(0.05, 0.27, 0.94 - 0.42 * a), turn=(-2, 0, -8 + 16 * a))

GATHERS = {
    'pound': [(0.30, HIGH), (0.50, DOWN), (0.80, HIGH), (1.0, DOWN), (1.35, HIGH), (1.7, HIGH)],
    'rise': [(0.30, LOW), (0.8, up(WIDE, 0.16)), (1.2, up(WIDE, 0.20)), (1.7, up(WIDE, 0.17))],
    'chest': [(0.25, WIDE), (0.42, CROSSED), (0.60, leaning(R_BACK, -1)), (0.78, CROSSED), (0.96, leaning(L_BACK, 1)), (1.14, CROSSED), (1.4, WIDE), (1.7, WIDE)],
    'swell': [(0.35, BALL), *shaking(0.5, 1.2, BALL, deg=3.0), (1.45, dict(WIDE, turn=(-16, 0, 0))), (1.7, dict(WIDE, turn=(-18, 0, 0)))],
    'curl': [(0.4, LOW), (0.75, BALL), *shaking(0.9, 1.7, BALL, 0.09, 4.0)],
    'dig': [(0.35, HIGH), (0.65, HANDS_DOWN), *shaking(0.75, 1.7, HANDS_DOWN, 0.1, 3.0)],
    'read': [(0.35, BOOK), (0.75, dict(BOOK, l=(0.24, 0.02, 0.66), head=(18, 10, 0))), (1.0, dict(BOOK, l=(0.20, 0.20, 0.52), head=(18, -12, 0))), (1.3, dict(BOOK, l=(0.24, 0.02, 0.66), head=(18, 10, 0))), (1.7, dict(BOOK, l=(0.14, 0.28, 0.74), head=(-8, 0, 0)))],
    'torch': [(0.4, dict(R_UP, r=(0.20, -0.20, 0.62))), (0.8, R_UP), (1.1, leaning(R_UP, 1)), (1.4, leaning(R_UP, -1)), (1.7, R_UP)],
    'coil': [(0.3, dict(DUCKED, turn=(28, 20, 0))), (0.7, dict(DUCKED, turn=(28, -20, 0))), (1.1, dict(DUCKED, turn=(28, 20, 0))), *shaking(1.25, 1.7, dict(DUCKED, hip=(-0.06, 0, -0.20), turn=(32, 0, 0)))],
    'riddle': [(0.4, leaning(BOOK, 1)), (0.8, dict(leaning(BOOK, -1), r=(0.14, -0.06, 0.74))), (1.25, dict(leaning(BOOK, 1), r=(0.14, -0.06, 0.74), head=(0, 0, 24))), (1.7, R_UP)],
    'breath': [(0.4, dict(WIDE, turn=(-16, 0, 0), chest=(-18, 0, 0), head=(-26, 0, 0))), (0.8, dict(WIDE, turn=(-18, 0, 0), chest=(-20, 0, 0), head=(-30, 0, 0))), (1.05, dict(DUCKED, r=(0.02, -0.34, 0.50))), (1.7, dict(DUCKED, turn=(16, 0, 0), r=(-0.02, -0.36, 0.56)))],
    'wings': [(0.25, CROSSED), (0.5, WIDE), (0.75, LOW), (1.0, up(WIDE, 0.10)), (1.25, up(LOW, 0.06)), (1.5, up(WIDE, 0.20)), (1.7, up(WIDE, 0.20))],
    'clock': [(0.3, R_UP), (0.55, dict(R_UP, r=(0.10, -0.34, 0.80))), (0.80, dict(STAND, r=(0.14, -0.36, 0.56))), (1.05, dict(LOW, r=(0.20, -0.18, 0.36))), (1.30, dict(STAND, r=(0.24, 0.04, 0.50))), (1.7, dict(R_BACK, r=(-0.04, -0.28, 0.66)))],
    'bow': [(0.35, dict(STAND, r=(0.16, 0.10, 0.60), l=(-0.10, 0.34, 0.60))), (0.8, dict(DOWN, turn=(40, 0, 0), chest=(20, 0, 0), head=(20, 0, 0), r=(0.18, 0.12, 0.42), l=(-0.10, 0.34, 0.62))), (1.25, dict(DOWN, turn=(40, 0, 0), chest=(20, 0, 0), head=(20, 0, 0), r=(0.18, 0.12, 0.42), l=(-0.10, 0.34, 0.62))), (1.7, AT_HIP)],
    'squash': [(0.25, LOW), (0.45, up(HIGH, 0.14)), (0.65, BALL), (0.90, up(HIGH, 0.22)), (1.1, BALL), (1.7, dict(BALL, hip=(0, 0, -0.24)))],
    'wrap': [(0.45, CROSSED), (0.9, dict(CROSSED, hip=(-0.02, 0, -0.12), turn=(20, 30, 0), head=(20, -30, 0))), (1.35, dict(CROSSED, hip=(-0.02, 0, -0.12), turn=(20, -30, 0), head=(20, 30, 0))), (1.7, BALL)],
    'lecture': [(0.35, dict(BOOK, r=(0.16, -0.16, 0.80), head=(0, 0, 0))), (0.55, dict(BOOK, r=(0.22, -0.16, 0.70), head=(8, 0, 0))), (0.75, dict(BOOK, r=(0.16, -0.16, 0.84), head=(-4, 0, 0))), (1.1, dict(R_POINT, turn=(4, 16, 0))), (1.4, dict(BOOK, head=(20, 0, 10))), (1.7, dict(R_UP, head=(-4, 0, 0)))],
    'conduct': [(0.25, WIDE), (0.5, dict(FORE, r=(0.24, -0.06, 0.50))), (0.75, leaning(HIGH, 1)), (1.0, dict(FORE, r=(0.24, -0.06, 0.50))), (1.25, leaning(HIGH, -1)), (1.7, up(HIGH, 0.08))],
    'weigh': [(0.35, _one_up(1)), (0.7, _one_up(0)), (1.05, _one_up(1)), (1.35, _one_up(0)), (1.7, WIDE)],
    'salute': [(0.35, dict(STAND, r=(0.16, -0.06, 0.78), hip=(0, 0, -0.02))), (0.8, dict(STAND, r=(0.16, -0.06, 0.78), hip=(0, 0, -0.02))), (1.05, dict(R_UP, r=(0.26, -0.26, 0.84))), (1.4, dict(R_BACK, hip=(-0.07, 0, -0.10))), (1.7, dict(R_BACK, hip=(-0.07, 0, -0.10)))],
    'toll': [(0.35, leaning(R_BACK, -1)), (0.65, leaning(L_THROUGH, 1)), (0.95, leaning(R_BACK, -1)), (1.25, leaning(L_THROUGH, 1)), (1.7, leaning(dict(R_BACK, turn=(-4, -56, 0)), -1))],
    'draw': [(0.35, dict(STAND, hip=(0, 0, -0.01), head=(12, 0, 0))), (0.8, AT_HIP), (1.7, dict(AT_HIP, hip=(-0.05, 0, -0.17), turn=(18, 42, 0)))],
    'juggle': [(0.25, dict(FORE, r=(0.20, -0.18, 0.72), l=(0.20, 0.18, 0.46))), (0.45, dict(FORE, r=(0.20, -0.18, 0.46), l=(0.20, 0.18, 0.72))), (0.65, dict(FORE, r=(0.20, -0.18, 0.72), l=(0.20, 0.18, 0.46))), (0.85, dict(FORE, r=(0.20, -0.18, 0.46), l=(0.20, 0.18, 0.72))), *[(1.0 + t * 0.5, p) for t, p in spins(FORE, 0, 1, 1)], (1.7, round_(HIGH, 360))],
    'sway': [(0.3, leaning(WIDE, 1)), (0.65, leaning(HIGH, -1)), (1.0, leaning(WIDE, 1)), (1.35, leaning(HIGH, -1)), (1.7, leaning(L_BACK, 1))],
    'split': [(0.3, CROSSED), (0.5, leaning(R_BACK, -1)), (0.65, CROSSED), (0.85, leaning(L_BACK, 1)), (1.0, CROSSED), *[(1.1 + t * 0.45, p) for t, p in spins(CROSSED, 0, 1, 1)], (1.7, round_(CROSSED, 360))],
    'gape': [(0.4, dict(WIDE, turn=(-14, 0, 0), head=(-30, 0, 0), r=(0.10, -0.32, 0.88))), *shaking(0.55, 1.2, dict(WIDE, turn=(-14, 0, 0), head=(-34, 0, 0), r=(0.14, -0.30, 0.90)), 0.1, 3.0), (1.7, dict(DUCKED, r=(0.18, -0.34, 0.60)))],
    'crank': [(0.25 + 0.16 * i, dict(FORE, r=(0.18 + 0.10 * cos(radians(90 * i)), -0.18, 0.56 + 0.13 * sin(radians(90 * i))), l=(0.18 - 0.10 * cos(radians(90 * i)), 0.18, 0.56 - 0.13 * sin(radians(90 * i))), turn=(8, 10 * cos(radians(90 * i)), 0))) for i in range(8)] + [(1.7, R_BACK)],
    'crown': [(0.35, dict(HIGH, r=(0.06, -0.14, 1.0))), (0.7, dict(HIGH, r=(0.03, -0.13, 0.93), head=(0, 0, 0))), (1.05, dict(WIDE, turn=(-10, 0, 0))), (1.35, LOW), *shaking(1.45, 1.7, LOW)],
    'duel_bow': [(0.35, dict(STAND, r=(0.22, -0.06, 0.70), hip=(0, 0, 0))), (0.7, dict(DOWN, turn=(26, 0, 0), chest=(14, 0, 0), head=(16, 0, 0), r=(0.20, -0.04, 0.46))), (1.05, dict(STAND, r=(0.22, -0.06, 0.76), hip=(0, 0, 0))), (1.4, dict(R_BACK, r=(-0.10, -0.24, 0.94))), (1.7, dict(R_BACK, r=(-0.10, -0.24, 0.94), l=(0.34, 0.08, 0.66)))],
    'cradle': [(0.45, dict(CROSSED, r=(0.20, 0.06, 0.52), head=(28, 0, 0))), (0.85, leaning(dict(CROSSED, r=(0.20, 0.06, 0.52), head=(28, 0, 8)), 1)), (1.25, leaning(dict(CROSSED, r=(0.20, 0.06, 0.52), head=(28, 0, -8)), -1)), (1.7, up(BALL, 0.12))],
    'pray': [(0.4, PRAY), (1.0, up(PRAY, 0.08)), (1.7, up(dict(PRAY, head=(-16, 0, 0), r=(0.16, -0.03, 0.80)), 0.16))],
    'throne': [(0.35, dict(STAND, hip=(-0.02, 0, -0.01), turn=(-6, 0, 0), head=(-10, 0, 0), r=(0.0, -0.30, 0.54))), (0.8, dict(STAND, hip=(-0.02, 0, -0.01), turn=(-8, 0, 0), head=(-8, 14, 0), r=(0.20, -0.22, 0.78), l=(0.0, 0.30, 0.52))), (1.2, dict(R_UP, head=(-6, 0, 0))), (1.7, dict(R_UP, head=(-6, 0, 0), turn=(-8, -12, 0)))],
}

_spin_low = P(hip=(0.02, 0, -0.12), turn=(16, 0, 0), chest=(12, 0, 0), r=(0.10, -0.36, 0.46), rw=(0.1, -1, 0.1))
BLOWS = {
    'slam': [(1.95, up(HIGH, 0.06)), (2.35, up(HIGH, 0.10)), (HIT, DOWN), (2.95, DOWN)],
    'clap': [(2.0, dict(WIDE, r=(-0.08, -0.40, 0.66))), (2.35, dict(WIDE, r=(-0.10, -0.40, 0.68), turn=(-12, 0, 0))), (HIT, dict(FORE, r=(0.36, -0.02, 0.60), turn=(14, 0, 0))), (2.95, dict(FORE, r=(0.36, -0.02, 0.60), turn=(16, 0, 0)))],
    'fling': [(1.95, L_BACK), (2.15, L_THROUGH), (2.35, R_BACK), (HIT, R_THROUGH), (2.95, R_THROUGH)],
    'burst': [(2.0, BALL), (2.4, dict(BALL, hip=(-0.02, 0, -0.21))), (HIT, up(dict(WIDE, r=(0.05, -0.40, 0.84), turn=(-14, 0, 0)), 0.07)), (2.95, dict(WIDE, r=(0.05, -0.40, 0.80), turn=(-12, 0, 0)))],
    'whirl': [*spins(_spin_low, 1.85, 2.65, 3), (2.95, round_(_spin_low, 1080))],
    'heave': [(2.0, HANDS_DOWN), (2.35, dict(HANDS_DOWN, hip=(0.0, 0, -0.26))), (HIT, dict(HIGH, r=(0.22, -0.20, 0.96), turn=(-6, 0, 0))), (2.95, dict(HIGH, r=(0.20, -0.22, 0.98), turn=(-10, 0, 0)))],
    'point': [(2.0, R_UP), (2.38, dict(R_UP, turn=(-8, -20, 0))), (HIT, R_POINT), (3.0, R_POINT)],
    'charge': [(2.0, dict(DUCKED, hip=(-0.08, 0, -0.16))), (2.3, dict(DUCKED, hip=(-0.08, 0, -0.18), turn=(30, 0, 0))), (HIT, dict(DOWN, hip=(0.16, 0, -0.12), turn=(42, 0, 0), chest=(20, 0, 0), head=(-10, 0, 0), r=(-0.02, -0.32, 0.56), rf=(0.12, -0.13, 0.07), lf=(-0.16, 0.14, 0.10))), (2.95, dict(DOWN, hip=(0.14, 0, -0.10), turn=(30, 0, 0), r=(0.0, -0.32, 0.56)))],
    'reap': [(2.0, dict(R_BACK, r=(-0.10, -0.32, 0.88), turn=(-4, -52, 0))), (2.35, dict(R_BACK, r=(-0.10, -0.32, 0.90), turn=(-6, -58, 0))), (HIT, dict(R_THROUGH, r=(0.34, 0.02, 0.50))), (2.72, dict(R_THROUGH, turn=(18, 58, 0))), (2.98, dict(R_THROUGH, turn=(18, 58, 0)))],
    'leap': [(1.95, LOW), (2.2, up(dict(HIGH, r=(-0.02, -0.22, 0.98)), 0.24)), (2.42, up(dict(HIGH, r=(0.10, -0.20, 1.0), turn=(12, 0, 0)), 0.20)), (HIT, dict(DOWN, hip=(0.12, 0, -0.18))), (2.98, dict(DOWN, hip=(0.12, 0, -0.18)))],
    'claws': [(1.95, R_BACK), (2.12, R_THROUGH), (2.28, L_BACK), (2.42, L_THROUGH), (HIT, dict(FORE, r=(0.34, -0.10, 0.44), turn=(20, 0, 0))), (2.95, dict(FORE, r=(0.32, -0.12, 0.38), turn=(22, 0, 0)))],
    'call_down': [(2.0, up(HIGH, 0.10)), (2.4, up(dict(HIGH, turn=(-14, 0, 0)), 0.12)), (HIT, dict(FORE, r=(0.30, -0.18, 0.42), turn=(16, 0, 0), head=(-2, 0, 0))), (2.98, dict(FORE, r=(0.30, -0.18, 0.40), turn=(16, 0, 0), head=(-2, 0, 0)))],
    'thrust': [(2.0, dict(R_BACK, r=(-0.16, -0.24, 0.60), rw=(1, 0.1, 0.1))), (2.42, dict(R_BACK, hip=(-0.08, 0, -0.10), r=(-0.18, -0.24, 0.60), rw=(1, 0.1, 0.1))), (HIT, THRUST), (2.98, THRUST)],
    'vanish': [(1.9, CROSSED), *spins(CROSSED, 1.95, 2.35, 1), (HIT, round_(dict(R_THROUGH, r=(0.36, 0.0, 0.56)), 360)), (2.98, round_(R_THROUGH, 360))],
    'flop': [(1.95, LOW), (2.25, up(WIDE, 0.26, 0.05)), (2.45, up(dict(WIDE, turn=(30, 0, 0)), 0.20)), (HIT, dict(HANDS_DOWN, hip=(0.12, 0, -0.28), turn=(58, 0, 0), chest=(14, 0, 0), head=(-30, 0, 0), r=(0.34, -0.30, 0.16))), (3.0, dict(HANDS_DOWN, hip=(0.12, 0, -0.27), turn=(54, 0, 0), chest=(14, 0, 0), head=(-30, 0, 0), r=(0.34, -0.30, 0.16)))],
    'wings_out': [(2.0, CROSSED), (2.4, dict(CROSSED, hip=(-0.02, 0, -0.14))), (HIT, up(dict(WIDE, r=(-0.02, -0.40, 0.90)), 0.16)), (2.98, up(dict(WIDE, r=(-0.02, -0.40, 0.80)), 0.12))],
    'snap': [(2.0, dict(R_UP, r=(0.28, -0.16, 0.78), head=(-4, 0, 0))), (2.48, dict(R_UP, r=(0.28, -0.16, 0.80), head=(-4, 0, 0))), (HIT, dict(R_UP, r=(0.24, -0.20, 0.70), head=(8, 0, 0), turn=(6, 8, 0))), (3.0, dict(R_UP, r=(0.24, -0.22, 0.68), head=(8, 0, 6)))],
    'cross': [(1.95, R_BACK), (2.2, R_THROUGH), (2.42, dict(L_BACK, r=(-0.04, -0.28, 0.90))), (HIT, dict(THRUST, turn=(20, 34, 0), r=(0.38, 0.06, 0.42))), (2.98, dict(THRUST, turn=(20, 38, 0), r=(0.34, 0.10, 0.38)))],
    'swing': [(2.0, leaning(dict(R_BACK, turn=(0, -70, 0)), -1)), (2.38, leaning(dict(R_BACK, turn=(0, -76, 0)), -1)), (HIT, dict(R_THROUGH, r=(0.36, 0.0, 0.58), l=(0.30, 0.16, 0.56))), (2.75, dict(R_THROUGH, turn=(10, 70, 0))), (2.98, dict(R_THROUGH, turn=(10, 70, 0)))],
    'flash': [(2.0, AT_HIP), (2.50, dict(AT_HIP, hip=(-0.05, 0, -0.17), turn=(18, 42, 0))), (HIT, dict(THRUST, turn=(8, -24, 0), chest=(4, -20, 0), head=(0, 36, 0), r=(0.16, -0.38, 0.66), rw=(0.3, -1, 0.1))), (3.05, dict(THRUST, turn=(8, -28, 0), chest=(4, -22, 0), head=(0, 40, 0), r=(0.10, -0.39, 0.66), rw=(0.2, -1, 0.1)))],
    'toss': [(1.95, LOW), (2.2, HIGH), (2.4, dict(HIGH, turn=(-14, 0, 0))), (HIT, dict(WIDE, r=(0.26, -0.30, 0.66), turn=(10, 0, 0), head=(-4, 0, 0))), (2.98, dict(WIDE, r=(0.22, -0.34, 0.60), turn=(4, 0, 0), head=(-4, 0, 12)))],
    'sweep': [(2.0, dict(L_BACK, turn=(-4, 50, 0))), (2.35, dict(L_BACK, turn=(-6, 56, 0))), (HIT, dict(FORE, r=(0.30, -0.16, 0.56), turn=(12, 0, 0))), (2.78, dict(L_THROUGH, turn=(8, -46, 0), r=(-0.06, -0.38, 0.62))), (2.98, dict(L_THROUGH, turn=(8, -46, 0), r=(-0.06, -0.38, 0.62)))],
    'double': [*spins(dict(FORE, r=(0.12, -0.38, 0.62)), 1.85, 2.45, 2), (HIT, round_(dict(DOWN, r=(0.38, -0.06, 0.44)), 720)), (2.98, round_(dict(DOWN, r=(0.38, -0.06, 0.40)), 720))],
    'bite': [(2.0, dict(WIDE, r=(0.20, -0.32, 0.86), head=(-26, 0, 0))), (2.42, dict(WIDE, hip=(-0.06, 0, -0.08), r=(0.18, -0.34, 0.88), head=(-30, 0, 0))), (HIT, dict(DOWN, hip=(0.14, 0, -0.12), turn=(34, 0, 0), head=(14, 0, 0), r=(0.38, -0.05, 0.50))), (2.72, dict(DOWN, hip=(0.12, 0, -0.12), turn=(28, 0, 0), head=(-6, 0, 0), r=(0.38, -0.06, 0.52))), (2.98, dict(DOWN, hip=(0.12, 0, -0.12), turn=(34, 0, 0), head=(12, 0, 0), r=(0.36, -0.05, 0.46)))],
    'piston': [(1.88, R_BACK), (2.02, THRUST), (2.16, R_BACK), (2.30, THRUST), (2.46, dict(R_BACK, hip=(-0.08, 0, -0.10))), (HIT, dict(THRUST, hip=(0.15, 0, -0.12))), (2.98, THRUST)],
}


def ultimates():
    out = {}
    for row in TABLE:
        if not row['gather']:
            continue
        keys = [(0, {}), *GATHERS[row['gather']], *BLOWS[row['blow']]]
        whole = 360 * round(keys[-1][1]['turn'][1] / 360)   # it went round: it stands as it began, without turning back
        first = 360 * round(GATHERS[row['gather']][-1][1]['turn'][1] / 360)
        if first:
            keys = [k if i <= len(GATHERS[row['gather']]) else (k[0], round_(k[1], first)) for i, k in enumerate(keys)]
            whole += first
        keys.append((END, round_(STAND, whole)))
        assert all(a[0] < b[0] for a, b in zip(keys, keys[1:])), (row['move'], [round(k[0], 2) for k in keys])
        out[clip(row)] = (END, False, keys)
    return out


ULTIMATES = ultimates()
