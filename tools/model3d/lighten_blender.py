"""lighten_blender.py -- run inside Blender by lighten.py: cuts a model down (docs/engine/28_AI_3D_MODELS.md section 4).

    blender -b --factory-startup -P lighten_blender.py -- in.glb out.glb building|creature <triangles> <texture size> <detail> <thin 0|1> [<face picture> <x> <z> <width>]
"""
import math
import sys

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


def only(obj):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def modify(obj, kind, **options):
    only(obj)
    m = obj.modifiers.new('m', kind)
    for name, value in options.items():
        setattr(m, name, value)
    bpy.ops.object.modifier_apply(modifier='m')


def triangles(obj):
    return sum(len(f.vertices) - 2 for f in obj.data.polygons)


def cut(obj, count):
    modify(obj, 'DECIMATE', ratio=min(1.0, count / triangles(obj)))


def drop_hidden(obj):
    """Takes away the faces nobody outside can see: the inner walls the AI makes, about half of a house."""
    b = bmesh.new()
    b.from_mesh(obj.data)
    bmesh.ops.remove_doubles(b, verts=b.verts, dist=1e-5)
    tree = BVHTree.FromBMesh(b)
    step = max(obj.dimensions) * 1e-4
    ways = []
    for i in range(48):   # spread evenly over a ball; not from far below, under the ground
        z = 1 - 2 * (i + 0.5) / 48
        r = math.sqrt(1 - z * z)
        if z > -0.35:
            ways.append(Vector((r * math.cos(i * 2.39996323), r * math.sin(i * 2.39996323), z)))

    def seen(f):
        at = f.calc_center_median() + f.normal * step
        return any(f.normal.dot(w) > 0.05 and tree.ray_cast(at + w * step, w)[0] is None for w in ways)

    hidden = [f for f in b.faces if not seen(f)]
    print('LIGHTEN hidden faces dropped: %d of %d' % (len(hidden), len(b.faces)))
    bmesh.ops.delete(b, geom=hidden, context='FACES')
    b.to_mesh(obj.data)
    b.free()


def drop_crumbs(obj):
    """Takes away the loose pieces much smaller than the biggest one."""
    b = bmesh.new()
    b.from_mesh(obj.data)
    done, parts = set(), []
    for v in b.verts:
        if v in done:
            continue
        done.add(v)
        part, todo = [], [v]
        while todo:
            at = todo.pop()
            part.append(at)
            for e in at.link_edges:
                other = e.other_vert(at)
                if other not in done:
                    done.add(other)
                    todo.append(other)
        parts.append(part)
    small = max(map(len, parts)) * 0.004
    bmesh.ops.delete(b, geom=[v for p in parts if len(p) < small for v in p], context='VERTS')
    b.to_mesh(obj.data)
    b.free()


def building(obj, count, size):
    drop_hidden(obj)
    cut(obj, count)
    for image in bpy.data.images:
        if image.size[0] > size:
            image.scale(size, size)
    return obj


def face_colour(tree, colour, face, middle):
    """The model's colour with a painted front view over the face: only what looks forward, fading out toward the ears."""
    nodes, links = tree.nodes, tree.links
    x, z, width = map(float, face[1:])

    def maths(kind, a, b, c=None):
        n = nodes.new('ShaderNodeMath')
        n.operation = kind
        for i, v in enumerate((a, b, c)):
            if hasattr(v, 'links'):
                links.new(v, n.inputs[i])
            elif v is not None:
                n.inputs[i].default_value = v
        return n.outputs[0]

    def ramp(value, zero, one):
        n = nodes.new('ShaderNodeMapRange')
        n.interpolation_type = 'SMOOTHSTEP'
        links.new(value, n.inputs['Value'])
        n.inputs['From Min'].default_value, n.inputs['From Max'].default_value = min(zero, one), max(zero, one)
        n.inputs['To Min'].default_value, n.inputs['To Max'].default_value = (0, 1) if zero < one else (1, 0)
        return n.outputs['Result']

    where = nodes.new('ShaderNodeNewGeometry')
    at, way = nodes.new('ShaderNodeSeparateXYZ'), nodes.new('ShaderNodeSeparateXYZ')
    links.new(where.outputs['Position'], at.inputs[0])
    links.new(where.outputs['Normal'], way.inputs[0])
    u = maths('ADD', maths('DIVIDE', maths('SUBTRACT', at.outputs[0], x), width), 0.5)
    v = maths('ADD', maths('DIVIDE', maths('SUBTRACT', at.outputs[2], z), width), 0.5)
    uv = nodes.new('ShaderNodeCombineXYZ')
    links.new(u, uv.inputs[0])
    links.new(v, uv.inputs[1])
    picture = nodes.new('ShaderNodeTexImage')
    picture.image = bpy.data.images.load(face[0])
    picture.extension = 'EXTEND'
    links.new(uv.outputs[0], picture.inputs[0])
    away = maths('SQRT', maths('ADD', maths('POWER', maths('DIVIDE', maths('SUBTRACT', u, 0.515), 0.25), 2.0),
                               maths('POWER', maths('DIVIDE', maths('SUBTRACT', v, 0.40), 0.27), 2.0)), 0.0)
    share = maths('MULTIPLY', ramp(away, 1.0, 0.8), ramp(way.outputs[1], -0.05, -0.35))
    share = maths('MULTIPLY', share, ramp(at.outputs[1], middle + width * 0.08, middle - width * 0.04))   # not the hood behind
    share = maths('MULTIPLY', share, picture.outputs[1])   # nothing where the picture is cut out
    mix = nodes.new('ShaderNodeMix')
    mix.data_type = 'RGBA'
    links.new(share, mix.inputs[0])
    links.new(colour, mix.inputs[6])
    links.new(picture.outputs[0], mix.inputs[7])
    return mix.outputs[2]


def creature(full, count, size, detail, thin, face):
    """One closed skin round the model (it can bend), with the model's colour and small shapes baked into its textures."""
    skin = full.copy()
    skin.data = full.data.copy()
    bpy.context.collection.objects.link(skin)
    big = max(full.dimensions)
    if thin:   # cloth that is one sheet has no inside, and the new skin would leave it out
        modify(skin, 'WELD', merge_threshold=big * 1e-5)
        modify(skin, 'SOLIDIFY', thickness=big / detail * 3, offset=0)
    modify(skin, 'REMESH', mode='VOXEL', voxel_size=big / detail)
    drop_crumbs(skin)
    cut(skin, count)
    only(skin)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.15, island_margin=0.004)
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.shade_smooth()

    skin.data.materials.clear()
    material = bpy.data.materials.new('skin')
    material.use_nodes = True
    skin.data.materials.append(material)
    nodes, links = material.node_tree.nodes, material.node_tree.links
    look = next(n for n in nodes if n.type == 'BSDF_PRINCIPLED')
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'   # the graphics card may be busy with ComfyUI
    scene.cycles.samples = 4

    def bake(kind, name, is_colour):
        image = bpy.data.images.new(name, size, size)
        if not is_colour:
            image.colorspace_settings.name = 'Non-Color'
        node = nodes.new('ShaderNodeTexImage')
        node.image = image
        nodes.active = node
        only(skin)
        full.select_set(True)
        bpy.ops.object.bake(type=kind, use_selected_to_active=True, cage_extrusion=big * 0.02, max_ray_distance=big * 0.06, margin=8)
        image.pack()
        return node

    middle = sum((full.matrix_world @ Vector(c)).y for c in full.bound_box) / 8
    normal = bake('NORMAL', 'normal', False)
    # the colour alone, without light: the full model glows with it while it is baked
    for m in full.data.materials:
        tree = m.node_tree
        colour = next(n for n in tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color']
        glow = tree.nodes.new('ShaderNodeEmission')
        glow.inputs[0].default_value = colour.default_value
        if colour.links:
            source = colour.links[0].from_socket
            tree.links.new(face_colour(tree, source, face, middle) if face else source, glow.inputs[0])
        tree.links.new(glow.outputs[0], next(n for n in tree.nodes if n.type == 'OUTPUT_MATERIAL').inputs[0])
    colour = bake('EMIT', 'colour', True)
    bump = nodes.new('ShaderNodeNormalMap')
    links.new(normal.outputs[0], bump.inputs['Color'])
    links.new(bump.outputs[0], look.inputs['Normal'])
    links.new(colour.outputs[0], look.inputs['Base Color'])
    look.inputs['Metallic'].default_value = 0.0
    look.inputs['Roughness'].default_value = 0.75
    return skin


def main():
    source, target, kind, count, size, detail, thin, *face = sys.argv[sys.argv.index('--') + 1:]
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    bpy.ops.import_scene.gltf(filepath=source)
    meshes = [o for o in bpy.data.objects if o.type == 'MESH']
    only(meshes[0])
    for m in meshes[1:]:
        m.select_set(True)
    if len(meshes) > 1:
        bpy.ops.object.join()
    if kind == 'building':
        made = building(meshes[0], int(count), int(size))
    else:
        made = creature(meshes[0], int(count), int(size), int(detail), thin == '1', face)
    only(made)
    bpy.ops.export_scene.gltf(filepath=target, export_format='GLB', export_image_format='JPEG', export_image_quality=90, use_selection=True)
    print('LIGHTEN triangles: %d' % triangles(made))


if __name__ == '__main__':
    main()
