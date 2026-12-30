"""refine_blender.py -- run inside Blender by refine_model.py (docs/engine/28_AI_3D_MODELS.md section 10).

    blender -b --factory-startup -P refine_blender.py -- views <model.glb> <folder>
        front.png, back.png, left.png, right.png: the model's colours without light, square on, on nothing
    blender -b --factory-startup -P refine_blender.py -- rig <old light.glb> <old rigged.glb> <new light.glb> <new rigged.glb>
        the old skeleton and its hold on the skin, on the new skin: both models stand in the same place
    blender -b --factory-startup -P refine_blender.py -- face <light.glb> <done.glb> <picture> <x> <z> <width>
        a painted front view over the face of the light copy's own picture
"""
import math
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

sys.path.insert(0, str(Path(__file__).parent))


def load(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    return new, next(o for o in new if o.type == 'MESH' and (o.vertex_groups or not any(n.type == 'ARMATURE' for n in new)))


def corners(obj):
    at = np.array([obj.matrix_world @ v.co for v in obj.data.vertices])
    return at.min(0), at.max(0)


def views(path, folder):
    _, model = load(path)
    scene, low, high = bpy.context.scene, *corners(model)
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light, scene.display.shading.color_type = 'FLAT', 'TEXTURE'
    scene.view_settings.view_transform = 'Standard'
    scene.render.film_transparent = True
    scene.render.resolution_x = scene.render.resolution_y = 1024
    camera = bpy.data.objects.new('camera', bpy.data.cameras.new('camera'))
    scene.collection.objects.link(camera)
    scene.camera = camera
    camera.data.type, camera.data.ortho_scale = 'ORTHO', float((high - low).max()) * 1.06
    middle = Vector((low + high) / 2)
    for name, way in (('front', (0, -1, 0)), ('back', (0, 1, 0)), ('left', (1, 0, 0)), ('right', (-1, 0, 0))):   # its own left: +X
        camera.location = middle + Vector(way) * 5
        camera.rotation_euler = (-Vector(way)).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = str(Path(folder) / (name + '.png'))
        bpy.ops.render.render(write_still=True)


def rig(old_light, old_rigged, new_light, target):
    _, light = load(old_light)
    made, skin = load(old_rigged)
    arm = next(o for o in made if o.type == 'ARMATURE')
    _, new = load(new_light)
    a, b = corners(light), corners(skin)
    size = float(((b[1] - b[0]) / (a[1] - a[0])).mean())   # (UniRig can give the model another size and place)
    off = np.abs((b[1] - b[0]) / (a[1] - a[0]) - size).max()
    move = Vector((b[0] + b[1]) / 2) - Vector((a[0] + a[1]) / 2) * size
    print('REFINE skeleton: size %.4f, moved %s, off by %.4f' % (size, [round(x, 4) for x in move], off))
    if off > 0.02:
        sys.exit('the old skeleton does not stand as the old light copy does')
    into = skin.matrix_world.inverted() @ Matrix.Translation(move) @ Matrix.Scale(size, 4) @ new.matrix_world
    mesh = new.data.copy()
    mesh.transform(into)
    # each new corner takes the hold of the nearest place on the old skin, blended over that triangle
    old = skin.data
    old.calc_loop_triangles()
    places, faces = [v.co.copy() for v in old.vertices], [tuple(t.vertices) for t in old.loop_triangles]
    normals = [t.normal.copy() for t in old.loop_triangles]
    tree = BVHTree.FromPolygons(places, faces)
    names = [g.name for g in skin.vertex_groups]
    hold = np.zeros((len(places), len(names)), np.float32)
    for v in old.vertices:
        for g in v.groups:
            hold[v.index, g.group] = g.weight
    new_hold, far = np.zeros((len(mesh.vertices), len(names)), np.float32), []
    tall = max(skin.dimensions)
    for v in mesh.vertices:
        # of the places about as near as the nearest, one whose skin looks the same way: not the inner side of a cape, or the other leg
        at, _, face, away = tree.find_nearest(v.co)
        best = None
        for p, _, f, d in tree.find_nearest_range(v.co, away + 0.012 * tall):
            cost = d + 0.03 * tall * max(0.0, 0.3 - normals[f].dot(v.normal))
            if best is None or cost < best[0]:
                best = (cost, p, f)
        if best:
            at, face = best[1], best[2]
        i, j, k = faces[face]
        e0, e1, e2 = places[j] - places[i], places[k] - places[i], at - places[i]
        d00, d01, d11, d20, d21 = e0.dot(e0), e0.dot(e1), e1.dot(e1), e2.dot(e0), e2.dot(e1)
        under = d00 * d11 - d01 * d01
        s, t = ((d11 * d20 - d01 * d21) / under, (d00 * d21 - d01 * d20) / under) if under > 1e-18 else (0, 0)
        s, t = min(1, max(0, s)), min(1, max(0, t))
        new_hold[v.index] = max(0, 1 - s - t) * hold[i] + s * hold[j] + t * hold[k]
        far.append(away)
    # neighbours agree: two soft passes along the edges (corners split for the picture's layout count as one)
    where = np.array([v.co for v in mesh.vertices])
    _, one = np.unique(np.round(where / tall, 6), axis=0, return_inverse=True)
    one = one.ravel()
    ends = one[np.array([e.vertices[:] for e in mesh.edges])]
    ends = np.unique(np.sort(ends[ends[:, 0] != ends[:, 1]], 1), axis=0)
    n = one.max() + 1
    joined = np.zeros((n, len(names)), np.float32)
    joined[one] = new_hold
    for _ in range(2):
        total, count = np.zeros_like(joined), np.zeros((n, 1), np.float32)
        for x, y in ((0, 1), (1, 0)):
            np.add.at(total, ends[:, x], joined[ends[:, y]])
            np.add.at(count, ends[:, x], 1)
        joined = 0.5 * joined + 0.5 * total / np.maximum(count, 1)
    new_hold = joined[one]
    # at most four bones hold a corner, as the engine has it
    least = np.sort(new_hold, 1)[:, -4:-3] if len(names) > 4 else 0
    new_hold = np.where(new_hold >= np.maximum(least, 1e-4), new_hold, 0)
    new_hold /= np.maximum(new_hold.sum(1, keepdims=True), 1e-9)
    skin.data = mesh
    skin.vertex_groups.clear()
    for g, name in enumerate(names):
        group = skin.vertex_groups.new(name=name)
        for i in np.nonzero(new_hold[:, g])[0]:
            group.add([int(i)], float(new_hold[i, g]), 'REPLACE')
    print('REFINE skin: %d corners, %.4f away on average, %.4f at most (model %.3f)' % (len(far), np.mean(far), np.max(far), tall))
    for o in (light, new):
        bpy.data.objects.remove(o)
    bpy.ops.object.select_all(action='DESELECT')
    for o in made:
        if o.name in bpy.data.objects:
            o.select_set(o in (arm, skin) or o.type == 'EMPTY')
    bpy.ops.export_scene.gltf(filepath=target, export_format='GLB', use_selection=True, export_image_format='JPEG', export_image_quality=92, export_animations=False)


def face(source, target, *picture):
    from lighten_blender import face_colour, only
    _, model = load(source)
    low, high = corners(model)
    material = model.data.materials[0]
    tree = material.node_tree
    nodes, links = tree.nodes, tree.links
    look = next(n for n in nodes if n.type == 'BSDF_PRINCIPLED')
    colour = look.inputs['Base Color'].links[0].from_socket
    old = colour.node.image if colour.node.type == 'TEX_IMAGE' else next(n for n in nodes if n.type == 'TEX_IMAGE' and n.image.colorspace_settings.name == 'sRGB').image
    glow, out = nodes.new('ShaderNodeEmission'), next(n for n in nodes if n.type == 'OUTPUT_MATERIAL')
    surface = out.inputs[0].links[0].from_socket
    links.new(face_colour(tree, colour, picture, float(low[1] + high[1]) / 2), glow.inputs[0])
    links.new(glow.outputs[0], out.inputs[0])
    image = bpy.data.images.new('colour', *old.size)
    node = nodes.new('ShaderNodeTexImage')
    node.image = image
    nodes.active = node
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device, scene.cycles.samples = 'CPU', 4
    only(model)
    bpy.ops.object.bake(type='EMIT', margin=8)
    image.pack()
    links.new(surface, out.inputs[0])
    links.new(node.outputs[0], look.inputs['Base Color'])
    only(model)
    bpy.ops.export_scene.gltf(filepath=target, export_format='GLB', use_selection=True, export_image_format='JPEG', export_image_quality=92)


bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
what, *rest = sys.argv[sys.argv.index('--') + 1:]
{'views': views, 'rig': rig, 'face': face}[what](*rest)
print('REFINE done')
