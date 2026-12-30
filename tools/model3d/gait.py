"""gait.py -- how the hero and the town's people walk and run (docs/engine/29_3D_HERO.md section 3b). hero_poses.py and folk_poses.py call it.

A step is worked out, not posed: the ground passes under the hips at one speed, and the foot on it goes with it, first on its heel,
then flat, then rolled over its ball until the toes let go. The hips are lowest just after a foot lands and highest over the
standing leg, move over that leg and drop a little on the other side; the shoulders turn against them; the arms hang and swing.

PACE is how far the clip carries him, in his heights a second. The game plays it faster or slower by it, so that his feet stay
where they are put: "pace" in assets/data/actors3d.json says the same numbers (actor3d_test measures it).
"""
from math import cos, pi, radians, sin

FPS = 30
# seconds: two steps; stride: how far they carry him, in heights; stand: how much of it a foot is on the ground;
# land: where the ball of the foot comes down, before the hips
WALK = dict(seconds=0.8, stride=0.76, stand=0.62, land=0.235)
RUN = dict(seconds=0.6, stride=1.35, stand=0.31, land=0.175)
PACE = {'walk': round(WALK['stride'] / WALK['seconds'], 3), 'run': round(RUN['stride'] / RUN['seconds'], 3)}

ANKLE = 0.063            # the ankle's height when the foot is flat
BALL, HEEL = 0.085, 0.035   # from under the ankle forward to the ball of the foot, back to the heel


def curve(points, t):
    """Smooth through (t, value) points, never past one."""
    i = max(0, min(len(points) - 2, sum(1 for p in points if p[0] <= t) - 1))

    def slope(j):
        if j <= 0 or j >= len(points) - 1:
            a, b = (points[0], points[1]) if j <= 0 else (points[-2], points[-1])
            return (b[1] - a[1]) / (b[0] - a[0])
        d0 = (points[j][1] - points[j - 1][1]) / (points[j][0] - points[j - 1][0])
        d1 = (points[j + 1][1] - points[j][1]) / (points[j + 1][0] - points[j][0])
        return 0.0 if d0 * d1 <= 0 else 2 * d0 * d1 / (d0 + d1)
    (t0, a), (t1, b) = points[i], points[i + 1]
    h, u = t1 - t0, min(1.0, max(0.0, (t - t0) / (t1 - t0)))
    return (2 * u**3 - 3 * u**2 + 1) * a + (u**3 - 2 * u**2 + u) * h * slope(i) + (3 * u**2 - 2 * u**3) * b + (u**3 - u**2) * h * slope(i + 1)


def rolled(ball, toes):
    """The ankle (forward, up) of a foot whose ball or heel, whichever is lower, is on the ground; toes: degrees down."""
    a, over = radians(toes), 0.037 * min(1.0, max(0.0, toes) / 35)   # (the boot does not bend: it rolls on over its toes)
    off = -BALL - over if toes > 0 else HEEL
    pivot = ball + over if toes > 0 else ball - BALL - HEEL
    return pivot + off * cos(a) + ANKLE * sin(a), -off * sin(a) + ANKLE * cos(a)


def foot(g, phase, run):
    """One foot at that part (0 to 1) of its own two steps, which start as it lands: (forward, up, toes down)."""
    phase %= 1.0
    stand, stride, land = g['stand'], g['stride'], g['land']
    if run:
        roll = [(0, -6), (0.06, 0), (0.15, 0), (0.24, 26), (stand, 56)]
    else:
        roll = [(0, -20), (0.05, -7), (0.10, 0), (0.33, 0), (0.48, 17), (stand, 54)]
    if phase <= stand:
        toes = curve(roll, phase)
        x, z = rolled(land - stride * phase, toes)
        return x, z, toes
    u = (phase - stand) / (1 - stand)
    (x0, z0), (x1, z1) = rolled(land - stride * stand, roll[-1][1]), rolled(land, roll[0][1])
    out, back = -stride * (1 - stand) * (0.2 if run else 0.35), -stride * (1 - stand) * (0.7 if run else 0.5)   # it leaves and lands with the ground's own speed, nearly
    x = (2 * u**3 - 3 * u**2 + 1) * x0 + (u**3 - 2 * u**2 + u) * out + (3 * u**2 - 2 * u**3) * x1 + (u**3 - u**2) * back
    if run:   # the heel up behind, then the knee forward
        z = curve([(0, z0), (0.22, 0.25), (0.42, 0.285), (0.68, 0.19), (0.88, 0.105), (1, z1)], u)
        toes = curve([(0, roll[-1][1]), (0.25, 72), (0.5, 48), (0.75, 8), (1, roll[0][1])], u)
    else:
        z = curve([(0, z0), (0.2, 0.132), (0.45, 0.108), (0.72, 0.086), (1, z1)], u)
        toes = curve([(0, roll[-1][1]), (0.2, 50), (0.5, 12), (0.75, -12), (1, roll[0][1])], u)
    return x, z, toes


def arm(sign, phase, run, swing, still=False):
    """A fist and its thumb's way. sign: 1 the left. phase: 0 as the other side's foot lands, when this arm is farthest forward."""
    way = cos(2 * pi * (phase - 0.04))   # (the arm is a little late, it hangs)
    way *= swing
    if run:   # the elbow bent: the fist goes from beside the hip to before the chest
        x, z = 0.055 + 0.125 * way, 0.565 + 0.075 * way
        y = 0.165 - 0.045 * way
        tilt = 38 + 24 * way
    else:
        turn = radians(6 + 27 * way)   # from straight down, forward
        long = 0.276 - 0.012 * max(0.0, way)
        x, z = 0.012 + long * sin(turn), 0.712 - long * cos(turn)
        y = 0.158 - 0.018 * max(0.0, way)
        tilt = -8 + 20 * way
    if still:   # it carries something long: only the arm's place moves
        tilt = 0
    return (x, sign * y, z), (cos(radians(tilt)), -sign * 0.12, sin(radians(tilt)))


def gait(run=False, arms=None, wide=0.0):
    """A clip: (seconds, loops, keys), one key a frame. arms(run, fists) may change the fists: a weapon in one; wide: the hands farther out."""
    g = RUN if run else WALK
    count = round(g['seconds'] * FPS)
    keys = []
    for n in range(count + 1):
        p = n / count                      # 0: the right foot lands, 0.5: the left one
        a = 2 * pi * p
        rx, rz, rt = foot(g, p, run)
        lx, lz, lt = foot(g, p + 0.5, run)
        if run:
            mid = g['stand'] / 2
            up = -0.044 - 0.026 * cos(2 * (a - 2 * pi * mid))   # lowest over the standing leg, highest in the air
            side, drop, yaw, lean = 0.008, 4, 9, 10 + 1.5 * cos(2 * a)
            feet = 0.045
        else:
            up = -0.016 - 0.011 * cos(2 * (a - 2 * pi * 0.05))
            side, drop, yaw, lean = 0.016, 3.5, 7, 3 + 0.8 * cos(2 * a)
            feet = 0.060
        over = sin(a + (0.35 if run else 0.0))   # 1: all on the right leg
        ahead = cos(a - 0.12)                    # 1: the right hip in front
        fists = {}
        for hand, sign, part in (('r', -1, p + 0.5), ('l', 1, p)):
            at, thumb = arm(sign, part, run, 1.0)
            fists[hand] = (at[0], at[1] + sign * wide, at[2])
            fists[hand + 'w'] = thumb
        if arms:
            arms(run, fists, p)
        for hand in 'rl':                        # the arms hang from a chest that moves with the hips
            x, y, z = fists[hand]
            fists[hand] = (x, y - side * over * 0.7, z + up + 0.02)
        keys.append((g['seconds'] * p, dict(
            hip=(0.0, -side * over, up), turn=(lean, yaw * ahead, drop * over), chest=(2 if run else 0, -(yaw * 2.1) * ahead, -drop * 1.3 * over),
            head=(1.5 * cos(2 * a), 0, 0), grip=0.0, draw=0.0, arrow=0.0, aim=0.0,
            rf=(rx, -feet, rz), lf=(lx, feet, lz), rt=(rt, -7, 0), lt=(lt, 7, 0), **fists)))
    return g['seconds'], True, keys
