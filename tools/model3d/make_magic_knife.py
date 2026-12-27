#!/usr/bin/env python3
"""make_magic_knife.py -- the 3D model of Qingxiao, the magic knife in the hero's hand (docs/gameplay/47_MAGIC_KNIFE.md).

    python tools/model3d/make_magic_knife.py [--picture D:/.../knife.png]

Built from curves here, no AI model: a broad curved blade of dark blue steel, a jade edge and six runes that glow, a gold crescent guard
with a jade eye, a wrapped grip. Writes assets/media/actors3d/weapon_magic_knife.glb, held as every weapon is (make_actors_3d.py): the
grip at the middle of the world, the blade up. Runs Blender without a window. --picture also renders it, to look at.
"""
import argparse
import math
import subprocess
import sys
from pathlib import Path

OUT = Path(__file__).resolve().parents[2] / 'assets' / 'media' / 'actors3d' / 'weapon_magic_knife.glb'

# material: colour, metal, roughness, glow (0: none)
LOOKS = {'steel': ((0.10, 0.20, 0.30), 0.55, 0.32, 0), 'spine': ((0.035, 0.07, 0.13), 0.5, 0.45, 0), 'edge': ((0.12, 0.85, 0.62), 0.0, 0.3, 0.9),
         'rune': ((0.16, 1.0, 0.62), 0.0, 0.3, 1.5), 'gold': ((0.90, 0.62, 0.20), 0.6, 0.35, 0), 'gem': ((0.04, 0.90, 0.48), 0.0, 0.12, 0.9),
         'grip': ((0.11, 0.06, 0.17), 0.0, 0.8, 0), 'wrap': ((0.16, 0.42, 0.46), 0.0, 0.7, 0)}
BASE, TIP = 0.062, 0.47   # the blade, from the guard to its point


def middle(t):
    """The blade's middle line at t 0..1: it bends back to the edge's side, more to the tip."""
    return -0.012 + 0.03 * math.sin(math.pi * t * 0.9) - 0.055 * t ** 2.6


def spine(t):
    back = 0.030 + 0.008 * math.sin(math.pi * t)
    return middle(t) - back * (1 - max(0.0, (t - 0.72) / 0.28) ** 1.6)


def edge(t):
    belly = 0.032 + 0.034 * math.sin(math.pi * min(1.0, t * 0.92 + 0.10)) ** 1.3
    return middle(t) + belly * (1 - max(0.0, (t - 0.60) / 0.40) ** 2.2)


def build(picture):
    import bpy
    from mathutils import Matrix, Vector
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    mats = {}
    for name, (colour, metal, rough, glow) in LOOKS.items():
        m = bpy.data.materials.new('knife_' + name)
        m.use_nodes = True
        look = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
        look.inputs['Base Color'].default_value = (*colour, 1)
        look.inputs['Metallic'].default_value = metal
        look.inputs['Roughness'].default_value = rough
        if glow:
            look.inputs['Emission Color'].default_value = (*colour, 1)
            look.inputs['Emission Strength'].default_value = glow
        mats[name] = m
    parts = []

    def solid(points, faces, look):
        mesh = bpy.data.meshes.new(look)
        mesh.from_pydata(points, [], faces)
        mesh.materials.append(mats[look])
        obj = bpy.data.objects.new(look, mesh)
        bpy.context.collection.objects.link(obj)
        parts.append(obj)
        return obj

    def made(look, matrix=None):
        obj = bpy.context.object
        obj.data.materials.clear()
        obj.data.materials.append(mats[look])
        if matrix is not None:
            obj.data.transform(matrix)
        parts.append(obj)

    # the blade: spine, ridge (both sides), where the sharp part starts, the sharp edge; one row for each step up
    steps, half = 22, 0.0125
    rows = []
    for k in range(steps + 1):
        t = k / steps
        z, s, e = BASE + (TIP - BASE) * t, spine(t), edge(t)
        w, thick = e - s, half * (1 - 0.75 * t)
        rows.append([(s, 0, z), (s + 0.30 * w, thick, z), (s + 0.72 * w, thick * 0.62, z), (e, 0, z), (s + 0.72 * w, -thick * 0.62, z), (s + 0.30 * w, -thick, z)])
    points = [p for r in rows for p in r]
    bands = {'spine': (0, 5), 'steel': (1, 4), 'edge': (2, 3)}
    for look, columns in bands.items():
        solid(points, [(6 * k + c, 6 * k + (c + 1) % 6, 6 * k + 6 + (c + 1) % 6, 6 * k + 6 + c) for k in range(steps) for c in columns], look)
    # six runes up both sides, one for each point of the star
    for k in range(6):
        t = 0.12 + 0.118 * k
        z, s, e = BASE + (TIP - BASE) * t, spine(t), edge(t)
        w = e - s
        x, thick, size = s + 0.47 * w, half * (1 - 0.75 * t) * 0.86, 0.0125 * (1 - 0.35 * t)
        for side in (1, -1):
            y = side * (thick + 0.0008)
            tall = size * (1.7 if k % 2 == 0 else 1.15)
            solid([(x, y, z + tall), (x + size * 0.8, y, z), (x, y, z - tall), (x - size * 0.8, y, z), (x, y + side * 0.003, z)],
                  [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], 'rune')
    # the guard: a crescent opening to the blade, thick in the middle
    ring, around = [], 8
    turns = 14
    for k in range(turns + 1):
        a = math.radians(200 + 140 * k / turns)
        r = 0.004 + 0.0135 * math.sin(math.pi * k / turns) ** 0.7
        c = Vector((0.074 * math.cos(a), 0, 0.105 + 0.062 * math.sin(a)))
        out = Vector((math.cos(a), 0, math.sin(a)))
        for n in range(around):
            b = 2 * math.pi * n / around
            ring.append(tuple(c + out * (r * math.cos(b)) + Vector((0, 1.15 * r * math.sin(b), 0))))
    solid(ring, [(around * k + n, around * k + (n + 1) % around, around * (k + 1) + (n + 1) % around, around * (k + 1) + n) for k in range(turns) for n in range(around)]
          + [tuple(range(around)), tuple(range(around * turns, around * (turns + 1)))], 'gold')
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=0.0185)
    made('gem', Matrix.Translation((0, 0, 0.048)) @ Matrix.Diagonal((1, 1.25, 1.15, 1)))
    # the grip, wrapped, and the end of it
    bpy.ops.mesh.primitive_cone_add(vertices=10, radius1=0.0135, radius2=0.0165, depth=0.135)
    made('grip', Matrix.Translation((0, 0, -0.03)))
    for k in range(5):
        bpy.ops.mesh.primitive_torus_add(major_segments=10, minor_segments=5, major_radius=0.0155, minor_radius=0.0042)
        made('wrap', Matrix.Translation((0, 0, -0.082 + 0.026 * k)) @ Matrix.Rotation(math.radians(18), 4, 'Y'))
    bpy.ops.mesh.primitive_uv_sphere_add(segments=10, ring_count=6, radius=0.021)
    made('gold', Matrix.Translation((0, 0, -0.106)))
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=0.0145)
    made('gem', Matrix.Translation((0, 0, -0.128)))

    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    knife = bpy.context.object
    knife.name = knife.data.name = 'magic_knife'
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.remove_doubles(threshold=0.0002)
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.shade_auto_smooth(angle=math.radians(32))
    for m in list(knife.modifiers):
        bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.ops.export_scene.gltf(filepath=str(OUT), export_format='GLB', use_selection=True, export_animations=False, export_texcoords=False)
    print('KNIFE', len(knife.data.loop_triangles) or sum(len(p.vertices) - 2 for p in knife.data.polygons), 'triangles', [round(v, 3) for v in knife.dimensions], OUT.stat().st_size)
    if picture:
        scene = bpy.context.scene
        for place, power in (((1.2, -1.5, 1.4), 60), ((-1.4, -1.0, 0.5), 25)):
            bpy.ops.object.light_add(type='POINT', location=place)
            bpy.context.object.data.energy = power
        bpy.ops.object.camera_add(location=(0.35, -1.6, 0.35))
        cam = bpy.context.object
        cam.rotation_euler = (Vector((0, 0, 0.21)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
        cam.data.lens = 78
        scene.camera = cam
        scene.render.resolution_x, scene.render.resolution_y, scene.render.filepath = 480, 640, picture
        scene.world = bpy.data.worlds.new('w')
        scene.world.use_nodes = True
        scene.world.node_tree.nodes['Background'].inputs[0].default_value = (0.16, 0.18, 0.24, 1)
        bpy.ops.render.render(write_still=True)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--picture', default='')
    a = p.parse_args()
    from lighten import blender
    done = subprocess.run([blender(), '-b', '--factory-startup', '-P', str(Path(__file__).resolve()), '--', 'build', a.picture], capture_output=True, text=True,
                          encoding='utf-8', errors='replace', timeout=600)
    said = [l for l in (done.stdout + done.stderr).splitlines() if 'KNIFE' in l or 'Error' in l or 'File "' in l]
    print('\n'.join(said))
    if not any('KNIFE' in l for l in said):
        sys.exit('the knife was not made')


if __name__ == '__main__':
    if 'bpy' in sys.modules or '--' in sys.argv:
        build(sys.argv[-1] if sys.argv[-1] != 'build' else '')
    else:
        main()
