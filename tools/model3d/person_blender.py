"""person_blender.py -- run inside Blender by make_actors_3d.py: gives a townsperson's or a boss's model the hero's skeleton, so
the clips all of them share fit it (docs/engine/29_3D_HERO.md sections 9 and 10).

    blender -b --factory-startup -P person_blender.py -- <settings.json>

UniRig names and turns each skeleton its own way. Here each bone is found by its place, gets the hero's name and rest turn, the
arms and legs are bent into the hero's rest pose, and the model is scaled so that its hips are as high as his.
"""
import json
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree

S = json.loads(Path(sys.argv[sys.argv.index('--') + 1]).read_text(encoding='utf-8'))
NAMES = S['bones']   # the hero's: hips, spine, neck, head, arm_l, ...


def only(obj):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def load(path):
    """The skeleton and its skin, 1 tall, the feet at the origin."""
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    arm = next(o for o in new if o.type == 'ARMATURE')
    skin = next(o for o in new if o.type == 'MESH' and o.vertex_groups)
    for o in new:
        if o.type == 'MESH' and o is not skin:
            bpy.data.objects.remove(o)
    only(arm)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    only(skin)
    bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    z = [v.co.z for v in skin.data.vertices]
    root = next(b for b in arm.data.bones if not b.parent)
    fit = Matrix.Scale(1.0 / (max(z) - min(z)), 4) @ Matrix.Translation(Vector((-root.head_local.x, 0, -min(z))))
    arm.data.transform(fit)
    skin.data.transform(fit)
    return arm, skin


def trunk(arm):
    """The skeleton's parts by where they are: hips, spine (the last one is the chest), neck, and the first bone of each arm and leg."""
    bones = arm.data.bones
    top = lambda b: max([b.head_local.z] + [c.head_local.z for c in b.children_recursive])
    low = lambda b: min([b.head_local.z] + [c.head_local.z for c in b.children_recursive])
    out = lambda b: max([b.head_local.x] + [c.head_local.x for c in b.children_recursive], key=abs)
    hips = next(b for b in bones if not b.parent)
    while len(hips.children) == 1:   # (a root under the hips)
        hips = hips.children[0]
    side = lambda c, sign: out(c) * sign > 0.03
    down = lambda b, most: sorted((c for c in b.children if low(c) < most), key=out)
    def pair(b):   # its legs, or None: one on each side
        found = down(b, min(0.2, b.head_local.z - 0.01))
        if len(found) < 2 or not (side(found[0], -1) and side(found[-1], 1)):   # legs so short that they begin at their feet
            found = [c for c in down(b, 0.2) if not c.children]
        return found if len(found) > 1 and side(found[0], -1) and side(found[-1], 1) else None
    if not pair(hips):   # a tail beside the hips: they are the next bone
        hips = next((c for c in hips.children if pair(c)), hips)
    legs = pair(hips) or down(hips, min(0.2, hips.head_local.z - 0.01))
    legs = [legs[0], legs[-1]]   # (a tail or a coat between them)
    up = max((c for c in hips.children if c not in legs), key=top)
    spine = [up]
    while len(spine[-1].children) == 1 or (len(spine) < 2 and max(abs(out(c)) for c in spine[-1].children) < 0.15):
        spine.append(max(spine[-1].children, key=top))
    ends = lambda b: [c for c in b.children if not c.children and abs(c.head_local.x) > 0.25]   # arms of one bone
    while sum(bool(c.children) for c in spine[-1].children) == 1 and (S.get('wings') or len(ends(spine[-1])) != 2):   # (small ends beside the way up: wings)
        spine.append(next(c for c in spine[-1].children if c.children))
    while S.get('wings') and not S.get('wings_high'):   # wings lower than the arms: the chest is the bone the arms are on
        c = max((c for c in spine[-1].children if abs(c.head_local.x) < 0.06), key=top, default=None)
        if not c or sum(abs(out(k)) > 0.2 for k in c.children) < 2:
            break
        spine.append(c)
    kids = list(spine[-1].children)
    neck = max((c for c in kids if abs(c.head_local.x) < 0.06), key=top)
    arms = sorted((c for c in kids if c is not neck and abs(out(c)) > 0.2), key=out)
    if S.get('wings') and len(arms) > 2:   # wings with bones of their own: the arms are the ones in front of them
        front = lambda b: min([b.head_local.y] + [c.head_local.y for c in b.children_recursive])
        arms = sorted((min((c for c in arms if out(c) * sign > 0), key=front) for sign in (-1, 1)), key=out)
    assert len(arms) >= 2, [b.name for b in arms]
    return hips, spine, neck, [arms[0], arms[-1]], legs


def limb(b, count):
    """A limb's bones from its first one: the way with the most bones after it."""
    chain = [b]
    while len(chain) < count and chain[-1].children:
        chain.append(max(chain[-1].children, key=lambda c: len(c.children_recursive)))
    return chain


def complete(arm):
    """UniRig gives a round body fewer bones: the missing spine bones, collar bones, hands and head are put in, moving nothing yet."""
    hips, spine, neck, arms, legs = trunk(arm)
    place = {b.name: b.head_local.copy() for b in arm.data.bones}
    new = []   # (name, its place, its parent, the bones that become its children)
    missing = len(NAMES['spine']) - len(spine)
    for i in range(missing):   # below the chest
        at = place[hips.name].lerp(place[spine[0].name], (i + 1) / (missing + 1))
        new.append(('more_spine_%d' % i, at, hips.name if not i else 'more_spine_%d' % (i - 1), [spine[0].name] if i == missing - 1 else []))
    if not neck.children:
        new.append(('more_head', place[neck.name] + Vector((0, 0, 0.05)), neck.name, []))
    for side, first in zip('rl', arms):
        chain = limb(first, 9)
        fingers = next((i for i, b in enumerate(chain) if len(b.children) > 1), None)
        before = fingers if fingers is not None else min(3, len(chain) - 1)   # the bones before the hand
        if before == 1:   # a flipper: no elbow
            new.append(('more_elbow_' + side, place[first.name].lerp(place[chain[1].name], 0.5), first.name, [chain[1].name]))
        if before in (1, 2):
            at = place[first.name].copy()
            at.x *= 0.35
            new.append(('more_collar_' + side, at, spine[-1].name, [first.name]))
        if before == 0:   # an arm of one bone: its elbow and hand on the way to the farthest place on that side
            sign = 1 if place[first.name].x > 0 else -1
            tip = max((v.co for v in skin.data.vertices), key=lambda p: p.x * sign)
            at = place[first.name].copy()
            at.x *= 0.7
            new.append(('more_collar_' + side, at, spine[-1].name, [first.name]))
            new.append(('more_elbow_' + side, place[first.name].lerp(tip, 0.4), first.name, []))
            new.append(('more_hand_' + side, place[first.name].lerp(tip, 0.8), 'more_elbow_' + side, []))
    for side, first in zip('rl', legs):
        chain = limb(first, 3)
        if len(chain) == 2:   # a short leg: hip and foot, no knee
            new.append(('more_knee_' + side, place[first.name].lerp(place[chain[1].name], 0.5), first.name, [chain[1].name]))
        if len(chain) == 1:   # a leg of one bone
            foot = place[first.name].copy()
            foot.z = 0.02
            new.append(('more_knee_' + side, place[first.name].lerp(foot, 0.5), first.name, []))
            new.append(('more_foot_' + side, foot, 'more_knee_' + side, []))
    if not new:
        return
    only(arm)
    bpy.ops.object.mode_set(mode='EDIT')
    eb = arm.data.edit_bones
    for name, at, up, kids in new:
        b = eb.new(name)
        b.head, b.tail, b.parent = at, at + Vector((0, 0, 0.03)), eb[up]
        for kid in kids:
            eb[kid].use_connect = False
            eb[kid].parent = b
    bpy.ops.object.mode_set(mode='OBJECT')
    print('HERO bones put in:', [n[0] for n in new])


def find_bones(arm):
    """Which bone is which: {the hero's name: this skeleton's}."""
    hips, spine, neck, arms, legs = trunk(arm)
    head = max(neck.children, key=lambda c: max([c.head_local.z] + [k.head_local.z for k in c.children_recursive]))
    found = {NAMES['hips']: hips, NAMES['neck']: neck, NAMES['head']: head}
    count = len(NAMES['spine'])
    for i, name in enumerate(NAMES['spine']):   # another number of them: the nearest ones, the last always the chest
        found[name] = spine[len(spine) - count + i]
    for side, arm_top, leg_top in (('r', arms[0], legs[0]), ('l', arms[1], legs[1])):
        for name, b in zip(NAMES['arm_' + side], limb(arm_top, 4), strict=True):
            found[name] = b
        for name, b in zip(NAMES['leg_' + side], limb(leg_top, 3), strict=True):
            found[name] = b
    print('HERO found', {k: v.name for k, v in found.items()})
    return {k: v.name for k, v in found.items()}


def keep_only(arm, skin, found):
    """The bones the clips do not move go into their parents; the others get the hero's names."""
    keep = set(found.values())
    parent = {b.name: b.parent.name if b.parent else None for b in arm.data.bones}
    groups = skin.vertex_groups
    for name in [b.name for b in arm.data.bones if b.name not in keep]:
        up = parent[name]
        while up and up not in keep:
            up = parent[up]
        up = up or found[NAMES['hips']]
        if name in groups:
            old, new = groups[name], groups.get(up) or groups.new(name=up)
            for v in skin.data.vertices:
                share = next((g.weight for g in v.groups if g.group == old.index), 0.0)
                if share:
                    new.add([v.index], share, 'ADD')
            groups.remove(old)
    only(arm)
    bpy.ops.object.mode_set(mode='EDIT')
    eb = arm.data.edit_bones
    for name in [b.name for b in eb if b.name not in keep]:
        eb.remove(eb[name])
    bpy.ops.object.mode_set(mode='OBJECT')
    back = {v: k for k, v in found.items()}
    for names in (lambda n: 'x_' + n, lambda n: back[n[2:]]):   # (in two steps: the two skeletons use the same names)
        for b in arm.data.bones:
            group = groups.get(b.name)
            new = names(b.name)
            old = b.name
            b.name = new
            group = group or groups.get(old)
            if group:
                group.name = new


def solid(skin, name, low, high, side=9.0, top=9.0, front=None):
    """A big head, a helmet or a stove round the body moves as one piece: from `low` to `high` (model heights) the skin goes over to that
    bone alone. Not what is farther out than `side`, shoulder plates and arms for example, or above `top`. `front`: only what is that far
    in front of the body."""
    mine = skin.vertex_groups.get(name) or skin.vertex_groups.new(name=name)
    part = lambda t: min(1.0, max(0.0, t))
    for v in skin.data.vertices:
        t = part((v.co.z - low) / (high - low)) * part(1 - (abs(v.co.x) - side) / 0.04) * part(1 - (v.co.z - top) / 0.04)
        t *= 1.0 if front is None else part((-v.co.y - front) / 0.06 + 1)
        if t <= 0:
            continue
        have = [(g.group, g.weight) for g in v.groups]
        for g, w in have:
            skin.vertex_groups[g].add([v.index], w * (1 - t), 'REPLACE')
        mine.add([v.index], t + (1 - t) * next((w for g, w in have if g == mine.index), 0.0), 'REPLACE')


def move_to(skin, name, shares):
    """The skin goes over to that bone: {vertex index: how much of it}."""
    groups = skin.vertex_groups
    mine = groups.get(name) or groups.new(name=name)
    for i, t in shares.items():
        have = [(g.group, g.weight) for g in skin.data.vertices[i].groups]
        for g, w in have:
            groups[g].add([i], w * (1 - t), 'REPLACE')
        mine.add([i], t + (1 - t) * next((w for g, w in have if g == mine.index), 0.0), 'REPLACE')


def wings(arm, skin, thick, high):
    """Wings stay with the back when the arms move: what is out at the side, over the hips and farther than an arm's thickness from the
    arm's bones, follows the chest."""
    at = {b.name: b.head_local.copy() for b in arm.data.bones}
    shares = {}
    for side, sign in (('l', 1), ('r', -1)):
        _, up, fore, hand = (at[n] for n in NAMES['arm_' + side])
        ends = [(up, fore), (fore, hand), (hand, hand + (hand - fore) * 1.2)]
        for v in skin.data.vertices:
            p = v.co
            if p.x * sign <= abs(up.x) * 0.6 or p.z < high:
                continue
            near = min((a + (b - a) * min(1.0, max(0.0, (p - a).dot(b - a) / max(1e-9, (b - a).length_squared))) for a, b in ends), key=lambda q: (p - q).length)
            t = ((p - near).length - thick) / 0.025
            if t > 0:
                shares[v.index] = min(1.0, t)
    move_to(skin, NAMES['spine'][-1], shares)
    print('HERO wings: %d places follow the chest' % len(shares))


def drop(skin, boxes):
    """Parts nobody wants, a loose stick for example: what is wholly inside a box (x0, x1, y0, y1, z0, z1) goes."""
    mesh = bmesh.new()
    mesh.from_mesh(skin.data)
    gone = [v for v in mesh.verts if any(b[0] <= v.co.x <= b[1] and b[2] <= v.co.y <= b[3] and b[4] <= v.co.z <= b[5] for b in boxes)]
    print('HERO dropped: %d places' % len(gone))
    bmesh.ops.delete(mesh, geom=gone, context='VERTS')
    mesh.to_mesh(skin.data)
    mesh.free()


def pose_as(arm, skin, hero, arms_out):
    """Arms and legs into the hero's rest directions; the mesh goes along, and that is the new rest pose."""
    rest = {b.name: b.head_local.copy() for b in arm.data.bones}
    want = {b.name: b.head_local.copy() for b in hero.data.bones}
    kids = {b.name: [c.name for c in b.children] for b in hero.data.bones}
    turn = {}
    for side, sign in (('l', 1), ('r', -1)):
        clav, up, fore, hand = NAMES['arm_' + side]
        thigh, shin, foot = NAMES['leg_' + side]
        away = Quaternion((0, 1, 0), -sign * math.radians(arms_out))   # a wide body: every clip holds the arms this much farther out
        for a, b, more in ((up, fore, away), (fore, hand, away), (thigh, shin, Quaternion()), (shin, foot, Quaternion())):
            turn[a] = (rest[b] - rest[a]).rotation_difference(more @ (want[b] - want[a]))
        turn[hand] = turn[fore]
        turn[foot] = Quaternion()
    done, place = {}, {}
    for b in arm.data.bones:   # parents first
        up = b.parent.name if b.parent else None
        done[b.name] = turn.get(b.name, Quaternion())
        place[b.name] = place[up] + done[up] @ (rest[b.name] - rest[up]) if up else rest[b.name].copy()
    for b in arm.pose.bones:
        b.matrix = Matrix.Translation(place[b.name]) @ done[b.name].to_matrix().to_4x4() @ Matrix.Translation(-rest[b.name]) @ b.bone.matrix_local
        bpy.context.view_layer.update()
    only(skin)
    for m in list(skin.modifiers):
        skin.modifiers.remove(m)
    m = skin.modifiers.new('bones', 'ARMATURE')
    m.object = arm
    bpy.ops.object.modifier_apply(modifier='bones')
    return place


def take_skeleton(arm, skin, hero, place):
    """The hero's bones where this body's joints are: the same names, parents and rest turns. Returns the model's height."""
    hips = NAMES['hips']
    tall = hero.data.bones[hips].head_local.z / place[hips].z
    grow = Matrix.Scale(tall, 4)
    skin.data.transform(grow)
    low = min(v.co.z for v in skin.data.vertices)
    skin.data.transform(Matrix.Translation((0, 0, -low)))
    place = {n: p * tall - Vector((0, 0, low)) for n, p in place.items()}
    want = {b.name: b.head_local.copy() for b in hero.data.bones}
    place[hips].z = want[hips].z   # the hips' way up and down is in the clips, for his height
    for side in 'lr':   # his legs' lengths, or the feet slide
        thigh, shin, foot = NAMES['leg_' + side]
        place[thigh].z = want[thigh].z
        place[shin] = place[thigh] + want[shin] - want[thigh]
        place[foot] = place[shin] + want[foot] - want[shin]
    only(hero)
    bpy.ops.object.mode_set(mode='EDIT')
    eb = hero.data.edit_bones
    move = {}
    for b in eb:
        up = b
        while up.name not in place:
            up = up.parent
        move[b.name] = place[up.name] - want[up.name]
    for b in eb:
        b.use_connect = False
    for b in eb:
        length = b.tail - b.head
        b.head = b.head + move[b.name]
        b.tail = b.head + length
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.data.objects.remove(arm)
    skin.parent = hero
    skin.modifiers.new('bones', 'ARMATURE').object = hero
    return max(v.co.z for v in skin.data.vertices)


def drop_hidden(skin, low, high):
    """Under an apron: its inner side and the trousers behind it, which nobody sees and which come through it when it moves."""
    mesh = bmesh.new()
    mesh.from_mesh(skin.data)
    tree = BVHTree.FromBMesh(mesh)

    def unseen(f):
        at, n = f.calc_center_median(), f.normal
        if not (low - 0.03 < at.z < high and at.y < 0):
            return False
        if n.y > 0.1 and tree.ray_cast(at - n * 0.002, -n, 0.04)[0] is not None:   # the cloth's back: its front is just behind
            return True
        return at.z > low and tree.ray_cast(at + n * 0.002, n, 0.09)[0] is not None
    hidden = [f for f in mesh.faces if unseen(f)]
    bmesh.ops.delete(mesh, geom=hidden, context='FACES')
    mesh.to_mesh(skin.data)
    mesh.free()
    print('HERO hidden faces dropped: %d' % len(hidden))


def hero_skeleton():
    """The hero's own, as make_actors_3d.py's clips have it (actor_blender.py Hero: 1 tall, the hand and head places added)."""
    sys.argv = sys.argv[:sys.argv.index('--') + 1] + [S['hero']]
    sys.path.insert(0, str(Path(__file__).parent))
    import actor_blender
    hero = actor_blender.Hero(actor_blender.S['model'])
    bpy.data.objects.remove(hero.skin)
    return hero.arm, actor_blender


bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
hero, shared = hero_skeleton()
hero.name = 'person'
arm, skin = load(S['model'])
complete(arm)
found = find_bones(arm)
if S.get('head') == 'neck':   # from the neck up; a neck high inside a big head: from just over the shoulders
    high = lambda name: arm.data.bones[found[name]].head_local.z
    low = min(high(NAMES['neck']), high(NAMES['arm_l'][1]) + 0.09, high(NAMES['arm_r'][1]) + 0.09) + 0.02
    S['head'] = [low, low + 0.055, S.get('head_side', 9.0)]
    print('HERO head from %.3f to %.3f' % tuple(S['head'][:2]))
keep_only(arm, skin, found)
if S.get('drop'):
    drop(skin, S['drop'])
if S.get('body'):
    solid(skin, NAMES['spine'][-1], *S['body'])
if S.get('head'):
    solid(skin, NAMES['head'], *S['head'])
if S['name'].startswith('mon_') and (S.get('face') or S.get('head')):
    (Path(S['model']).parent / (S['name'] + '_head.json')).write_text(json.dumps(S.get('face') or S['head'][0]))   # for match_colours.py: its face
if S.get('chin'):   # a chin lower than the shoulders: it must not follow the arms
    solid(skin, NAMES['head'], *S['chin'][:2], front=S['chin'][2])
if S.get('wings'):   # an arm's thickness, and from how high up
    wings(arm, skin, *S['wings'])
place = pose_as(arm, skin, hero, S.get('arms_out', 0))
tall = take_skeleton(arm, skin, hero, place)
if S.get('apron'):
    drop_hidden(skin, *S['apron'])
have = sum(len(p.vertices) - 2 for p in skin.data.polygons)
if have > S['triangles']:
    thin = skin.modifiers.new('thin', 'DECIMATE')
    thin.ratio = S['triangles'] / have
    only(skin)
    bpy.ops.object.modifier_move_to_index(modifier='thin', index=0)
    bpy.ops.object.modifier_apply(modifier='thin')
skin.name = 'person_skin'
shared.export(Path(S['out']) / (S['name'] + '.glb'), [hero, skin], False)
print('HERO %s: scale %.3f in actors3d.json, triangles %d, bones %d' % (S['name'], 1.0 / tall, sum(len(p.vertices) - 2 for p in skin.data.polygons), len(hero.data.bones)))
