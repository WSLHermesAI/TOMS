"""motion.py -- a motion made from text (Kimodo, docs/engine/28_AI_3D_MODELS.md section 9) as one of the hero's clips. actor_blender.py calls it.

motions/<name>.json holds the picked part of a motion: 30 joints of NVIDIA's SOMA skeleton at 30 frames a second. A clip's settings
("motions" of an actor in make_actors_3d.py) say how it is fitted:

  motion    the file's name
  seconds   how long the clip is
  times     [[second, frame of the motion], ...]: which frame is shown when; the blow's frame goes to the blow's time
  back      from this second on he goes back to the family's stance
  start     how many seconds he takes from the stance into the motion; 0: he is in it at once
  turn      degrees the whole motion is turned to his left
  hips      [forward, left]: where his hips are at `anchor`, a frame of the motion, in his heights
  stay      0 to 1: how much of the way the motion walks is taken out, evenly
  arms      0 to 1: 1 the motion's own arms; less: the stance's arms, moved by that part of what the motion's arms do
"""
import json
import math
from pathlib import Path

from mathutils import Quaternion, Vector

UP, AHEAD = Vector((0, 0, 1)), Vector((0, -1, 0))
NAMES = ('Hips Spine1 Spine2 Chest Neck1 Neck2 Head Jaw LEye REye LShoulder LArm LForeArm LHand LThumb LMiddle '
         'RShoulder RArm RForeArm RHand RThumb RMiddle LLeg LShin LFoot LToe RLeg RShin RFoot RToe').split()
PARENTS = [-1, 0, 1, 2, 3, 4, 5, 6, 6, 6, 3, 10, 11, 12, 13, 13, 3, 16, 17, 18, 19, 19, 0, 22, 23, 24, 0, 26, 27, 28]
# from its parent, in metres, y up and z forward (kimodo.cpp src/skeleton.hpp, Apache-2.0); the eyes, jaw and fingers are not used
OFFSETS = [(0, 0, 0), (0, .05004, -.00054), (0, .07125, -.0003), (0, .0755, -.00816), (-.00182, .26311, -.00553), (0, .07709, .02303), (0, .06129, .01954),
           (0, 0, 0), (0, 0, 0), (0, 0, 0), (.01622, .23237, .05113), (.1492, 0, -.05502), (.28739, 0, 0), (.27094, 0, 0), (0, 0, 0), (0, 0, 0),
           (-.0138, .2318, .05214), (-.15037, 0, -.05546), (-.28737, 0, 0), (-.27134, 0, 0), (0, 0, 0), (0, 0, 0),
           (.10043, -.08435, .02596), (0, -.43222, -.00803), (0, -.42155, -.03482), (0, -.05059, .13232),
           (-.10047, -.08295, .0262), (0, -.43362, -.00806), (0, -.42117, -.03478), (0, -.0508, .13284)]
J = {n: i for i, n in enumerate(NAMES)}


def blender_way(v):
    return Vector((v[0], -v[2], v[1]))


def read(name):
    """Every frame: the joints' turns and places in Blender's directions, he faces -y at first."""
    data = json.loads((Path(__file__).parent / 'motions' / (name + '.json')).read_text(encoding='utf-8'))
    frames = []
    for root, turns in zip(data['root'], data['turns']):
        G, X = [], []
        for j, up in enumerate(PARENTS):
            x, y, z, w = turns[j * 4:j * 4 + 4]
            own = Quaternion((w, *blender_way((x, y, z)))).normalized()
            G.append(own if up < 0 else G[up] @ own)
            X.append(blender_way(root) if up < 0 else X[up] + G[up] @ blender_way(OFFSETS[j]))
        frames.append((G, X))
    return frames, data['first']


def between(frames, n):
    i = max(0, min(len(frames) - 2, int(n)))
    u = max(0.0, min(1.0, n - i))
    (G, X), (H, Y) = frames[i], frames[i + 1]
    return [g.slerp(h, u) for g, h in zip(G, H)], [a.lerp(b, u) for a, b in zip(X, Y)]


def at_time(points, t):
    for (t0, a), (t1, b) in zip(points, points[1:]):
        if t <= t1:
            return a + (b - a) * max(0.0, t - t0) / (t1 - t0)
    return points[-1][1]


def smooth(u):
    u = max(0.0, min(1.0, u))
    return u * u * (3 - 2 * u)


def clip(hero, bones, spec, stance, frame, splay):
    """[(every bone's turn, every bone's place)], one a frame at 30 a second. stance: that of the weapon, solved; frame: actor_blender's."""
    head = hero.head
    motion, first = read(spec['motion'])
    face = Quaternion(UP, math.radians(spec.get('turn', 0)))
    side = motion[0][1][J['LLeg']] - motion[0][1][J['RLeg']]
    face = face @ Quaternion(UP, -math.atan2(side.y, side.x))
    motion = [([face @ g for g in G], [face @ x for x in X]) for G, X in motion]
    rest = {}
    for name, turned in (('l', 1), ('r', -1)):   # from his own rest pose to the motion's, where the arms are held out
        clav, upper, fore, hand = bones['arm_' + name]
        out, pole = Vector((turned, 0, 0)), Vector((turned * 0.55, 0.6, -0.6))
        rest[upper] = frame(out, -AHEAD) @ frame(head[fore] - head[upper], pole).inverted()
        rest[fore] = frame(out, -AHEAD) @ frame(head[hand] - head[fore], pole).inverted()
        rest[hand] = frame(out, AHEAD) @ frame(head[hand] - head[fore], AHEAD).inverted()
        rest[bones['leg_' + name][2]] = Quaternion(UP, -turned * math.radians(splay))
    joints = dict(zip([*bones['spine'], bones['neck'], bones['head']], ('Spine1', 'Spine2', 'Chest', 'Neck2', 'Head')), **{bones['hips']: 'Hips'})
    for name, big in (('l', 'L'), ('r', 'R')):
        joints.update(zip(bones['arm_' + name], (big + 'Shoulder', big + 'Arm', big + 'ForeArm', big + 'Hand')))
        joints.update(zip(bones['leg_' + name], (big + 'Leg', big + 'Shin', big + 'Foot')))
    legs = {n: bones['leg_' + n] for n in 'lr'}
    long = lambda a, b, c: (b - a).length + (c - b).length
    grow = long(*(head[b] for b in legs['l'])) / (Vector(OFFSETS[J['LShin']]).length + Vector(OFFSETS[J['LFoot']]).length)
    low = min(X[J[foot]].z for _, X in motion for foot in ('LFoot', 'RFoot'))   # the lower foot of the whole motion stands
    hips, chest = bones['hips'], bones['spine'][-1]
    middle = (head[legs['l'][0]] + head[legs['r'][0]]) / 2 - head[hips]
    way = motion[-1][1][0] - motion[0][1][0]

    def place(n, X, x):
        return (x - Vector((way.x, way.y, 0)) * spec.get('stay', 0) * n / (len(motion) - 1)) * grow

    def posed(n):
        """The motion's frame n on him: turns, the hips' place, the ankles' places."""
        G, X = between(motion, n)
        D = {b: G[J[j]] @ rest.get(b, Quaternion()) for b, j in joints.items()}
        at = place(n, X, (X[J['LLeg']] + X[J['RLeg']]) / 2) - D[hips] @ middle
        feet = {}
        for name, big in (('l', 'L'), ('r', 'R')):
            hip = at + D[hips] @ (head[legs[name][0]] - head[hips])
            feet[name] = hip + (X[J[big + 'Foot']] - X[J[big + 'Leg']]) * grow
        return D, at, feet

    D0, P0 = stance
    arms = [b for n in 'lr' for b in bones['arm_' + n]]
    own = spec.get('arms', 1)
    start = posed(0)[0]
    if own < 1:
        begin = {b: start[chest].inverted() @ start[b] for b in arms}
        held = {b: D0[chest].inverted() @ D0[b] for b in arms}
    _, at, _ = posed(spec['anchor'] - first)
    want = Vector((spec['hips'][1] + hero.middle, -spec['hips'][0], 0))
    ground = head[legs['l'][2]].z - low * grow
    shift = Vector((want.x - at.x, want.y - at.y, ground))
    out, count = [], round(spec['seconds'] * 30)
    for k in range(count + 1):
        t = spec['seconds'] * k / count
        D, at, feet = posed(at_time(spec['times'], t) - first)
        if own < 1:
            for b in arms:
                moved = (D[chest].inverted() @ D[b]) @ begin[b].inverted()
                D[b] = D[chest] @ Quaternion().slerp(moved, own) @ held[b]
        share = 1 - smooth((t - spec['back']) / (spec['seconds'] - spec['back']))
        if spec.get('start'):
            share = min(share, smooth(t / spec['start']))
        turn = {b: D0[b].slerp(D[b], share) for b in D}
        P = {hips: P0[hips].lerp(at + shift, share)}
        done = {hips: turn[hips]}

        def follow(b):
            up = hero.parent[b]
            P[b] = P[up] + done[up] @ (head[b] - head[up])
            done[b] = turn.get(b, done[up]).copy()
        thighs = {b for n in 'lr' for b in legs[n][:3]}
        for b in hero.order:
            if b == hips or b in thighs or (hero.parent[b] and hero.parent[b] not in done):
                continue
            if not hero.parent[b]:
                P[b], done[b] = head[b].copy(), Quaternion()
                continue
            follow(b)
        for n in 'lr':   # the ankle where it belongs, the knee the way it bends
            thigh, shin, foot = legs[n]
            follow(thigh)
            goal = P0[foot].lerp(feet[n] + shift, share)
            a, b = head[shin] - head[thigh], head[foot] - head[shin]
            far = goal - P[thigh]
            d = min(far.length, (a.length + b.length) * 0.998)
            far.normalize()
            knee = done[thigh] @ a
            pole = knee - far * knee.dot(far)
            if pole.length < 0.02:
                pole = done[thigh] @ AHEAD
            pole = (pole - far * pole.dot(far)).normalized()
            c = max(-1.0, min(1.0, (a.length_squared + d * d - b.length_squared) / (2 * a.length * d)))
            joint, end = P[thigh] + far * (a.length * c) + pole * (a.length * math.sqrt(1 - c * c)), P[thigh] + far * d
            done[thigh] = (done[thigh] @ a).rotation_difference(joint - P[thigh]) @ done[thigh]
            done[shin] = (done[thigh] @ b).rotation_difference(end - joint) @ done[thigh]
            done[foot] = turn[foot]
            P[shin], P[foot] = joint, end
        for b in hero.order:   # the toes, after the feet
            if b not in done:
                follow(b)
        out.append((done, P))
    return out
