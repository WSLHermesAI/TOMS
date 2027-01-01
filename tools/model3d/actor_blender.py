"""actor_blender.py -- run inside Blender by make_actors_3d.py: a fighter's model, his clips and his weapons, each in its own
file (docs/engine/29_3D_HERO.md).

    blender -b --factory-startup -P actor_blender.py -- <settings.json>
"""
import importlib
import json
import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Quaternion, Vector

sys.path.insert(0, str(Path(__file__).parent))
import motion

FPS = 30
S = json.loads(Path(sys.argv[sys.argv.index('--') + 1]).read_text(encoding='utf-8'))
CLIPS = importlib.import_module(S['poses']).CLIPS
BONES = S['bones']
UP = Vector((0, 0, 1))


def only(obj):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def turn_between(a, b):
    return a.rotation_difference(b)


def euler(lean, left, tilt):
    """Degrees: leaning forward, turning to his left, tilting to his left; in his own directions after the turn."""
    r = math.radians
    return Quaternion(UP, r(left)) @ Quaternion((0, 1, 0), r(tilt)) @ Quaternion((1, 0, 0), r(lean))


def frame(up, side):
    """The turn that brings z to `up` and x as near as it can to `side`."""
    z = up.normalized()
    x = (side - z * side.dot(z)).normalized()
    return Matrix((x, z.cross(x), z)).transposed().to_quaternion()


# ---- between the key poses ----
def spline(keys, t, name, base):
    """The value of one part of the pose at second t: smooth through the keys, and still where two keys are equal."""
    values = [(k, p.get(name, base[name])) for k, p in keys]
    i = max(0, min(len(values) - 2, sum(1 for k, _ in values if k <= t) - 1))
    many = lambda v: v if isinstance(v, tuple) else (v,)
    (t0, a), (t1, b) = values[i], values[i + 1]
    a, b = many(a), many(b)
    u = min(1.0, max(0.0, (t - t0) / (t1 - t0)))
    if name == 'arrow':
        return Vector((a[0] if u < 1 else b[0], 0, 0))

    def slope(j):
        if j <= 0 or j >= len(values) - 1:
            return [0.0] * len(a)
        (ta, p), (tb, q), (tc, r) = values[j - 1], values[j], values[j + 1]
        p, q, r = many(p), many(q), many(r)
        out = []
        for x, y, z in zip(p, q, r):
            d0, d1 = (y - x) / (tb - ta), (z - y) / (tc - tb)
            out.append(0.0 if d0 * d1 <= 0 else 2 * d0 * d1 / (d0 + d1))   # never past a key
        return out
    m0, m1, h = slope(i), slope(i + 1), t1 - t0
    out = [(2 * u**3 - 3 * u**2 + 1) * a[n] + (u**3 - 2 * u**2 + u) * h * m0[n] + (3 * u**2 - 2 * u**3) * b[n] + (u**3 - u**2) * h * m1[n] for n in range(len(a))]
    return Vector((out + [0, 0])[:3])


def as_vector(value):
    return Vector((tuple(value) if isinstance(value, tuple) else (value, 0, 0)))


def between(keys, t):
    """Which key second t follows, and how far it is to the next one: smooth, without stopping at the keys passed."""
    count = [(k, {'n': float(i)}) for i, (k, _) in enumerate(keys)]
    n = spline(count, t, 'n', {'n': 0.0}).x
    i = min(len(keys) - 2, int(n + 1e-9))
    return i, max(0.0, min(1.0, n - i))


class Hero:
    def __init__(self, model):
        bpy.ops.import_scene.gltf(filepath=model)
        self.arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
        self.skin = next(o for o in bpy.data.objects if o.type == 'MESH' and o.vertex_groups)
        for o in list(bpy.data.objects):
            if o.type == 'MESH' and o is not self.skin:
                bpy.data.objects.remove(o)   # the importer's bone shape
        only(self.arm)
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        self.arm.name, self.skin.name = 'hero', 'hero_skin'
        low = min((self.skin.matrix_world @ v.co).z for v in self.skin.data.vertices)
        middle = self.arm.data.bones[BONES['hips']].head_local.x
        grow = 1.0 / S.get('tall', 1.0)
        to_ground = Matrix.Scale(grow, 4) @ Matrix.Translation(Vector((-middle, 0, -low)))   # the feet at the origin, 1 tall
        self.arm.data.transform(to_ground)
        self.skin.data.transform(to_ground)
        self.floor = 0.0
        self.drop_bones(S.get('drop', []))
        self.add_sockets()
        self.rest = {b.name: b.matrix_local.copy() for b in self.arm.data.bones}
        self.head = {n: m.to_translation() for n, m in self.rest.items()}
        self.parent = {b.name: b.parent.name if b.parent else None for b in self.arm.data.bones}
        self.order = [b.name for b in self.arm.data.bones]   # parents first
        for b in self.arm.pose.bones:
            b.rotation_mode = 'QUATERNION'
        self.middle = self.head[BONES['hips']].x

    def drop_bones(self, names):
        """Bones a phone cannot afford (48 at most): what they moved goes with their parent."""
        if not names:
            return
        groups = self.skin.vertex_groups
        parent = {b.name: b.parent.name for b in self.arm.data.bones if b.parent}
        for name in names:
            up = parent[name]
            while up in names:
                up = parent[up]
            if name in groups:
                old, new = groups[name], groups.get(up) or groups.new(name=up)
                for v in self.skin.data.vertices:
                    for g in v.groups:
                        if g.group == old.index:
                            new.add([v.index], g.weight, 'ADD')
                            break
                groups.remove(old)
        only(self.arm)
        bpy.ops.object.mode_set(mode='EDIT')
        for name in names:
            self.arm.data.edit_bones.remove(self.arm.data.edit_bones[name])
        bpy.ops.object.mode_set(mode='OBJECT')

    def add_sockets(self):
        """hand_r and hand_l: where a weapon's grip goes. y (up in the .glb) is the weapon's long way."""
        only(self.arm)
        bpy.ops.object.mode_set(mode='EDIT')
        eb = self.arm.data.edit_bones
        for side in 'rl':
            b = eb.new('hand_' + side)
            at = Vector(S['fist'])
            at.x *= -1 if side == 'r' else 1
            b.head, b.tail = at, at + Vector((0, -0.05, 0))
            b.parent = eb[BONES['arm_' + side][3]]
            fore = eb[BONES['arm_' + side][3]].head - eb[BONES['arm_' + side][2]].head
            b.align_roll(-Vector((0, -1, 0)).cross(fore))   # the bone's x: along the forearm, away from the elbow
        for name, (bone, at) in S.get('sockets', {}).items():   # where effects start and weapons land: y up, z forward
            b = eb.new(name)
            b.head, b.tail = Vector(at), Vector(at) + Vector((0, 0, 0.05))
            b.parent = eb[bone]
            b.align_roll(Vector((0, -1, 0)))
        bpy.ops.object.mode_set(mode='OBJECT')

    def place(self, p):
        return Vector((p[1] + self.middle, -p[0], p[2] + self.floor))

    @staticmethod
    def way(p):
        return Vector((p[1], -p[0], p[2])).normalized()

    def solve(self, pose, bow, guide=None):
        """Every bone's turn (from rest, in the model's directions) and the hips' place.

        A key pose works its arms out alone. A frame between two is given the arms' turns halfway (guide) and only
        corrects them, so that an arm never rolls over between two frames.
        """
        D, P, head = {}, {}, self.head
        hips = BONES['hips']
        for name in BONES.get('still', []):
            D[name], P[name] = Quaternion(), head[name].copy()
        place, way = self.place, self.way
        D[hips] = euler(*pose['turn'])
        P[hips] = head[hips] + Vector((pose['hip'][1], -pose['hip'][0], pose['hip'][2]))

        def follow(name, turn=None):
            up = self.parent[name]
            P[name] = P[up] + D[up] @ (head[name] - head[up])
            D[name] = turn if turn is not None else D[up].copy()

        spine = BONES['spine']
        chest = pose['chest']
        for i, name in enumerate(spine):
            follow(name, euler(*(pose['turn'] + chest * ((i + 1) / len(spine)))))
        look = euler(*pose['head'])
        follow(BONES['neck'], D[spine[-1]].slerp(look, 0.5))
        follow(BONES['head'], look)

        def limb(names, target, pole, stretch, rest_pole=None):
            """Two bones to a target: the knee or elbow goes toward the pole."""
            a, b, c = names
            l1, l2 = (head[b] - head[a]).length, (head[c] - head[b]).length
            start = P[a]
            far = target - start
            d = min(far.length, (l1 + l2) * stretch)
            far = far.normalized()
            cos = max(-1.0, min(1.0, (l1 * l1 + d * d - l2 * l2) / (2 * l1 * d)))
            side = (pole - far * pole.dot(far)).normalized()
            joint = start + far * (l1 * cos) + side * (l1 * math.sqrt(1 - cos * cos))
            end = start + far * d
            if rest_pole:   # an arm: its roll is the elbow's side, so it never flips when the arm swings overhead
                D[a] = frame(joint - start, side) @ frame(head[b] - head[a], rest_pole).inverted()
                D[b] = frame(end - joint, side) @ frame(head[c] - head[b], rest_pole).inverted()
                P[b], P[c] = joint, end
                return
            base = D[self.parent[a]]
            D[a] = turn_between(base @ (head[b] - head[a]), joint - start) @ base
            D[b] = turn_between(D[a] @ (head[c] - head[b]), end - joint) @ D[a]
            P[b], P[c] = joint, end

        body = D[spine[-1]]
        both = (('l', 1), ('r', -1))
        for side, sign in both if bow else both[::-1]:   # first the hand with the weapon: the other one follows it
            clav, up, fore, hand = BONES['arm_' + side]
            follow(clav)
            follow(up)
            fist = place(pose[side])
            thumb = way(pose[side + 'w'])
            if side == 'l' and pose['grip'].x > 0.001:
                right = BONES['arm_r'][3]
                along = D[right] @ Vector((0, -1, 0))
                other = P[right] + D[right] @ (head['hand_r'] - head[right])
                fist = fist.lerp(other + along * pose['hold'].x, pose['grip'].x)
                thumb = thumb.lerp(along, pose['grip'].x).normalized()
            if side == 'r' and bow and pose['draw'].x > 0.0:
                fist = fist.lerp(self.string(pose, P, D, bow), min(1.0, pose['draw'].x * 20))
            reach = (fist - P[up]).normalized()
            # lifting the shoulder a little with a high hand keeps the arm from folding into the neck
            lift = max(0.0, reach.z) * 0.35
            D[clav] = Quaternion((0, 1, 0), -sign * lift) @ D[clav]
            follow(up)
            rest_pole = Vector((sign * 0.55, 0.6, -0.6))
            way_in = body.inverted() @ (fist - P[up])   # where the hand is, seen from the chest
            pole = body @ (rest_pole + Vector((0, 0, min(1.3, 7 * max(0.0, way_in.y + 0.04)))))   # a hand behind him: the elbow goes up
            grip_rest = frame(Vector((0, -1, 0)), head[hand] - head[fore])
            offset = self.head['hand_' + side] - head[hand]
            if guide:
                turn = guide[hand]
                if side == 'l' and pose['grip'].x > 0.001:
                    turn = turn_between(turn @ Vector((0, -1, 0)), thumb).slerp(Quaternion(), 1 - pose['grip'].x) @ turn
                limb((up, fore, hand), fist - turn @ offset, guide[up] @ rest_pole, 0.998, rest_pole)
                for a, b in ((up, fore), (fore, hand)):
                    D[a] = turn_between(guide[a] @ (head[b] - head[a]), P[b] - P[a]) @ guide[a]
                D[hand] = turn
                continue
            wrist, turn = fist - (fist - P[up]).normalized() * offset.length, None
            for _ in range(6):   # the wrist's place hangs on the hand's turn, and that on the forearm
                limb((up, fore, hand), wrist, pole, 0.998, rest_pole)
                if bow:   # the string looks back along the forearm, and the drawing hand's knuckles forward along its own
                    along = (P[hand] - P[fore]).normalized()
                    if side == 'l':
                        along = along.lerp(Vector((0, -1, 0)), pose['aim'].x)
                    turn = frame(thumb, along) @ grip_rest.inverted()
                else:   # the hand leans from the forearm to where the weapon points
                    turn = turn_between(D[fore] @ Vector((0, -1, 0)), thumb) @ D[fore]
                wrist = fist - turn @ offset
            limb((up, fore, hand), wrist, pole, 0.998, rest_pole)
            # half the wrist's twist belongs to the forearm
            axis = (P[hand] - P[fore]).normalized()
            rest = turn @ D[fore].inverted()
            twist = 2 * math.atan2(Vector((rest.x, rest.y, rest.z)).dot(axis), rest.w)
            twist = (twist + math.pi) % (2 * math.pi) - math.pi
            D[fore] = Quaternion(axis, twist * 0.55) @ D[fore]
            D[hand] = turn
        for side, sign in (('l', 1), ('r', -1)):
            thigh, shin, foot = BONES['leg_' + side]
            follow(thigh)
            toes, left, tilt = pose[side + 't']
            turn = euler(toes, left, tilt) @ Quaternion(UP, -sign * math.radians(S['splay']))
            knee = (euler(0, left * 0.6 + pose['turn'].y * 0.4, 0) @ Vector((0, -1, 0))) + UP * 0.15
            limb((thigh, shin, foot), place(pose[side + 'f']), knee, 0.995)
            D[foot] = turn
        for name in self.order:
            if name not in D:
                follow(name)
        return D, P

    def string(self, pose, P, D, bow):
        """Where the string is, from the bow in the left hand."""
        hand = BONES['arm_l'][3]
        at = P[hand] + D[hand] @ (self.head['hand_l'] - self.head[hand])
        return at + self.held(D, 'l') @ Vector((bow['rest'] + (bow['full'] - bow['rest']) * pose['draw'].x, 0, 0))

    def held(self, D, side):
        """A weapon's turn in that hand: its z along the grip, its x toward the elbow."""
        fore, hand = BONES['arm_' + side][2:4]
        return D[hand] @ frame(Vector((0, -1, 0)), self.head[fore] - self.head[hand])

    def key(self, D, P, number):
        done = {}
        for name in self.order:
            rest = self.rest[name]
            pose = Matrix.Translation(P[name]) @ D[name].to_matrix().to_4x4() @ Matrix.Translation(-self.head[name]) @ rest
            up = self.parent[name]
            local = (done[up] @ self.rest[up].inverted() @ rest if up else rest).inverted() @ pose
            done[name] = pose
            b = self.arm.pose.bones[name]
            q = local.to_quaternion()
            if number and b.rotation_quaternion.dot(q) < 0:
                q.negate()
            b.rotation_quaternion = q
            b.keyframe_insert('rotation_quaternion', frame=number)
            if name == BONES['hips']:
                b.location = local.to_translation()
                b.keyframe_insert('location', frame=number)


# ---- the weapons: the grip at the middle of the world, the upper end along z ----
def weapon(name, w):
    old = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=w['model'])
    new = [o for o in bpy.data.objects if o not in old]
    obj = next(o for o in new if o.type == 'MESH')
    only(obj)
    bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for o in new:
        if o is not obj:
            bpy.data.objects.remove(o)
    tip = Vector(w['tip'])
    turn = frame(tip, Vector(w['side'])).inverted().to_matrix().to_4x4()
    obj.data.transform(Matrix.Scale(w['length'], 4) @ turn @ Matrix.Translation(-Vector(w['grip'])))
    if w.get('curve'):
        for v in obj.data.vertices:
            v.co.x += w['curve'] * (v.co.z / (w['length'] / 2)) ** 2
    obj.name = obj.data.name = name
    return obj


def solid(name, colour, points, faces):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(points, [], faces)
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    look = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    look.inputs['Base Color'].default_value = (*colour, 1)
    look.inputs['Roughness'].default_value = 0.7
    mat.use_backface_culling = False
    mesh.materials.append(mat)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


def rod(a, b, r, sides=5):
    a, b = Vector(a), Vector(b)
    q = Vector((0, 0, 1)).rotation_difference(b - a)
    ring = [q @ Vector((math.cos(i * math.tau / sides) * r, math.sin(i * math.tau / sides) * r, 0)) for i in range(sides)]
    points = [a + p for p in ring] + [b + p for p in ring]
    faces = [(i, (i + 1) % sides, (i + 1) % sides + sides, i + sides) for i in range(sides)] + [tuple(range(sides))[::-1], tuple(range(sides, 2 * sides))]
    return points, faces


def join(parts):
    points, faces = [], []
    for p, f in parts:
        faces += [tuple(i + len(points) for i in one) for one in f]
        points += p
    return points, faces


def bow_parts(bow, w):
    """The bow's own skeleton: `string` is the middle of the string. The arrow is not here: the game puts it there."""
    zs = [v.co.z for v in bow.data.vertices]
    ends = []
    for z in (min(zs), max(zs)):
        near = [v.co for v in bow.data.vertices if abs(v.co.z - z) < 0.02 * w['length']]
        ends.append(sum(near, Vector()) / len(near))
    rest = sum(e.x for e in ends) / 2
    string = solid('string', (0.85, 0.8, 0.7), *join([rod(ends[0], (rest, 0, 0), 0.0022, 4), rod((rest, 0, 0), ends[1], 0.0022, 4)]))
    bones = bpy.data.objects.new('bow_bones', bpy.data.armatures.new('bow_bones'))
    bpy.context.collection.objects.link(bones)
    only(bones)
    bpy.ops.object.mode_set(mode='EDIT')
    for name, x, up in (('bow', 0, None), ('string', rest, 'bow')):
        b = bones.data.edit_bones.new(name)
        b.head, b.tail = (x, 0, 0), (x, 0, 0.05)
        if up:
            b.parent = bones.data.edit_bones[up]
    bpy.ops.object.mode_set(mode='OBJECT')
    for obj in (bow, string):
        for v in obj.data.vertices:
            name = 'string' if obj is string and abs(v.co.z) < 0.01 else 'bow'
            group = obj.vertex_groups.get(name) or obj.vertex_groups.new(name=name)
            group.add([v.index], 1.0, 'REPLACE')
        obj.modifiers.new('bones', 'ARMATURE').object = bones
        obj.parent = bones
    for b in bones.pose.bones:
        b.rotation_mode = 'QUATERNION'
    return bones, rest


def arrow_parts(long):
    """The arrow: its nock at the origin, flying along its -y (forward, +Z, in the .glb)."""
    tip = Vector((0, -long, 0))
    return [solid('arrow', (0.45, 0.27, 0.12), *rod((0, 0, 0), tip, 0.0045)),
            solid('arrow_head', (0.55, 0.57, 0.6), [tip + Vector(p) for p in ((0, -0.045, 0), (0.013, 0, 0), (0, 0, 0.013), (-0.013, 0, 0), (0, 0, -0.013))],
                  [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 1), (4, 3, 2, 1)]),
            solid('arrow_feathers', (0.75, 0.12, 0.1), [Vector((x, -a, z)) for x, z in ((1, 0), (-0.5, 0.87), (-0.5, -0.87))
                                                        for a, x, z in ((0.012, 0, 0), (0.075, 0, 0), (0.06, x * 0.02, z * 0.02), (0.005, x * 0.02, z * 0.02))],
                  [(0, 1, 2, 3), (4, 5, 6, 7), (8, 9, 10, 11)])]


def new_action(obj, name):
    obj.animation_data_create()
    action = bpy.data.actions.new(name + '|' + obj.name)
    action.use_fake_user = True
    obj.animation_data.action = action
    return action


def export(path, objects, animated=True):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objects:
        o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=str(path), export_format='GLB', use_selection=True, export_image_format='JPEG', export_image_quality=90,
                              export_animations=animated, export_animation_mode='NLA_TRACKS', export_force_sampling=False, export_optimize_animation_size=True)
    print('HERO wrote %s %.1f MB' % (path, Path(path).stat().st_size / 1e6))


def set_tracks(obj, made, family):
    """The clips an export takes: one family's, by their plain names."""
    obj.animation_data.action = None
    for t in list(obj.animation_data.nla_tracks):
        obj.animation_data.nla_tracks.remove(t)
    for (kind, clip), action in made.items():
        if kind == family:
            track = obj.animation_data.nla_tracks.new()
            track.name = clip
            track.strips.new(clip, 0, action)


def export_model(hero, path, look):
    """The model alone: its skin and skeleton. `triangles`, `texture` and `head` make a lighter one for a far camera."""
    skin, copy = hero.skin, None
    if look:
        copy = skin.copy()
        copy.data = skin.data.copy()
        bpy.context.collection.objects.link(copy)
        skin.hide_set(True)
        only(copy)
        grow = look.get('head', 1.0)   # a bigger head reads better from far above
        if grow != 1.0:
            names = {BONES['head']} | {b.name for b in hero.arm.data.bones[BONES['head']].children_recursive}
            index = {g.index for g in copy.vertex_groups if g.name in names}
            at = hero.head[BONES['head']]
            for v in copy.data.vertices:
                share = sum(g.weight for g in v.groups if g.group in index)
                v.co += (v.co - at) * (grow - 1) * share
        # a .glb has a corner twice where its painting is cut: joined first (each face keeps its place in the painting), or
        # thinning pulls the two sides apart and the model is full of slits
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.mesh.remove_doubles(threshold=1e-5)
        bpy.ops.object.mode_set(mode='OBJECT')
        have = sum(len(p.vertices) - 2 for p in copy.data.polygons)
        thin = copy.modifiers.new('thin', 'DECIMATE')
        thin.ratio = min(1.0, look['triangles'] / have)
        bpy.ops.object.modifier_move_to_index(modifier='thin', index=0)
        bpy.ops.object.modifier_apply(modifier='thin')
        if copy.data.has_custom_normals:
            bpy.ops.mesh.customdata_custom_splitnormals_clear()   # (the full model's do not fit any more)
        copy.data.polygons.foreach_set('use_smooth', [True] * len(copy.data.polygons))
        for slot in copy.material_slots:
            slot.material = slot.material.copy()
            for node in slot.material.node_tree.nodes:
                if node.type == 'TEX_IMAGE' and node.image and node.image.size[0] > look['texture']:
                    node.image = node.image.copy()
                    node.image.scale(look['texture'], look['texture'])
                    node.image.pack()
        skin = copy
    export(path, [hero.arm, skin], False)
    print('HERO triangles %d, bones %d' % (sum(len(p.vertices) - 2 for p in skin.data.polygons), len(hero.arm.data.bones)))
    if copy:
        bpy.data.objects.remove(copy)
        hero.skin.hide_set(False)


def main():
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    bpy.context.scene.render.fps = FPS
    hero = Hero(S['model'])
    out = Path(S['out'])
    held = {n: weapon(n, w) for n, w in S.get('weapons', {}).items()}
    bones = bow = None
    if 'bow' in held:
        bones, rest = bow_parts(held['bow'], S['weapons']['bow'])
        bow = {'rest': rest, 'full': rest + S['weapons']['bow']['pull']}
    worst, made, made_bow = {}, {}, {}
    motions = S.get('motions', {})   # clips made from text instead of key poses (motion.py)
    for family, (base, clips) in CLIPS.items():
        for clip, (seconds, loops, keys) in clips.items():
            with_bow = bow if family == 'bow' else None
            tracks = [(hero.arm, new_action(hero.arm, family + '_' + clip))]
            if with_bow:
                tracks.append((bones, new_action(bones, 'bow_' + clip)))
            spec = motions.get(family, {}).get(clip)
            seconds = spec['seconds'] if spec else seconds
            count = round(seconds * FPS)
            arm_bones = BONES['arm_l'][1:] + BONES['arm_r'][1:]
            solved = []
            for _, change in keys:
                D, _ = hero.solve({k: as_vector(change.get(k, v)) for k, v in base.items()}, with_bow)
                solved.append({n: D[n].copy() for n in arm_bones})
            if spec:
                stance = hero.solve({k: as_vector(v) for k, v in base.items()}, None)
                for n, (D, P) in enumerate(motion.clip(hero, BONES, spec, stance, frame, S['splay'])):
                    hero.key(D, P, n)
            for n in range(0 if spec else count + 1):
                t = seconds * n / count
                pose = {k: spline(keys, t, k, base) for k in base}
                i, u = between(keys, t)
                guide = {n: solved[i][n].slerp(solved[i + 1][n], u) for n in arm_bones}
                D, P = hero.solve(pose, with_bow, guide)
                hero.key(D, P, n)
                hand = BONES['arm_r'][3]
                fist = P[hand] + D[hand] @ (hero.head['hand_r'] - hero.head[hand])
                if not (with_bow and pose['draw'].x > 0):
                    gap = (fist - hero.place(pose['r'])).length
                    if gap > worst.get(family + '_' + clip, (0.02,))[0]:
                        worst[family + '_' + clip] = (round(gap, 3), round(t, 2))
                if with_bow:
                    s = bones.pose.bones['string']
                    s.location = s.bone.matrix_local.to_3x3().inverted() @ Vector((bow['full'] - bow['rest'], 0, 0)) * pose['draw'].x
                    s.keyframe_insert('location', frame=n)
            for obj, action in tracks:
                for layer in action.layers:
                    for strip in layer.strips:
                        for bag in strip.channelbags:
                            for curve in bag.fcurves:
                                for k in curve.keyframe_points:
                                    k.interpolation = 'LINEAR'
                (made if obj is hero.arm else made_bow)[family, clip] = action
                obj.animation_data.action = None
    if worst:
        print('HERO right hand short of its place (heights, second):', worst)
    for b in list(hero.arm.pose.bones) + (list(bones.pose.bones) if bones else []):
        b.matrix_basis = Matrix()
    # each on its own: the models without clips, the clips without a model
    for name, look in S['models'].items():
        export_model(hero, out / (name + '.glb'), look)
    for family in CLIPS if S['clips'] else ():   # (none: it plays another's)
        set_tracks(hero.arm, made, family)
        export(out / (S['clips'] % family + '.glb'), [hero.arm])
    if S.get('borrowed'):   # the weapons are another actor's files
        return
    for name, obj in held.items():
        export(out / (S.get('weapon_name', 'weapon_%s') % name + '.glb'), [bones, *bones.children] if name == 'bow' else [obj], False)
    if bow:
        set_tracks(bones, made_bow, 'bow')
        export(out / 'weapon_bow_clips.glb', [bones])
        export(out / 'arrow.glb', arrow_parts(S['weapons']['bow']['arrow']), False)


if __name__ == '__main__':   # (person_blender.py takes the hero's skeleton from here)
    main()
