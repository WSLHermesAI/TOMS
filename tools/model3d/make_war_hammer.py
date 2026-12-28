#!/usr/bin/env python3
"""make_war_hammer.py -- the 3D model of the war hammer in the hero's hand (docs/engine/29_3D_HERO.md).

    python tools/model3d/make_war_hammer.py [--picture D:/.../hammer.png]

Built from simple shapes, no AI model: a heavy eight-sided steel head with gold bands, a spike behind it and a red stone, a long
leather-wrapped shaft. Writes assets/media/actors3d/weapon_war_hammer.glb, held as every weapon is (make_actors_3d.py): the grip at
the middle of the world, the head up. Runs Blender without a window. --picture also renders it, to look at.
"""
import argparse
import math
import subprocess
import sys
from pathlib import Path

OUT = Path(__file__).resolve().parents[2] / 'assets' / 'media' / 'actors3d' / 'weapon_war_hammer.glb'

# material: colour, metal, roughness, glow (0: none)
LOOKS = {'steel': ((0.34, 0.38, 0.45), 0.6, 0.38, 0), 'dark': ((0.10, 0.11, 0.15), 0.5, 0.5, 0), 'gold': ((0.90, 0.62, 0.20), 0.6, 0.35, 0),
         'stone': ((1.0, 0.16, 0.08), 0.0, 0.15, 0.8), 'wood': ((0.20, 0.10, 0.05), 0.0, 0.75, 0), 'wrap': ((0.34, 0.12, 0.09), 0.0, 0.8, 0)}
HEAD = 0.46   # the head's middle above the grip


def build(picture):
    import bpy
    from mathutils import Matrix, Vector
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    mats = {}
    for name, (colour, metal, rough, glow) in LOOKS.items():
        m = bpy.data.materials.new('hammer_' + name)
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

    def made(look, matrix):
        obj = bpy.context.object
        obj.data.materials.clear()
        obj.data.materials.append(mats[look])
        obj.data.transform(matrix)
        parts.append(obj)

    def cone(look, r1, r2, depth, matrix, sides=8):
        bpy.ops.mesh.primitive_cone_add(vertices=sides, radius1=r1, radius2=r2, depth=depth)
        made(look, matrix)

    along = Matrix.Rotation(math.radians(90), 4, 'Y') @ Matrix.Rotation(math.radians(22.5), 4, 'Z')   # a cone lying along x, a flat side up

    def across(x, z=HEAD):
        return Matrix.Translation((x, 0, z)) @ along

    # the head: a narrow middle, the big striking block (+x, the edge's side), its face, the spike behind
    cone('dark', 0.052, 0.052, 0.12, across(0))
    cone('steel', 0.060, 0.086, 0.085, across(0.075))
    cone('steel', 0.086, 0.086, 0.045, across(0.140))
    cone('dark', 0.086, 0.068, 0.020, across(0.1725))
    cone('gold', 0.091, 0.091, 0.014, across(0.122))
    cone('gold', 0.062, 0.062, 0.014, across(0.036))
    cone('gold', 0.060, 0.060, 0.014, across(-0.052))
    cone('steel', 0.052, 0.004, 0.135, across(-0.118) @ Matrix.Rotation(math.pi, 4, 'X'))
    for side in (1, -1):
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=0.026)
        made('stone', Matrix.Translation((0, side * 0.050, HEAD)) @ Matrix.Diagonal((1, 0.55, 1, 1)))
    # the shaft, from its end through the head, and what holds it there
    cone('wood', 0.0155, 0.0155, 0.64, Matrix.Translation((0, 0, 0.17)), 10)
    cone('gold', 0.030, 0.022, 0.035, Matrix.Translation((0, 0, HEAD - 0.068)))
    cone('gold', 0.030, 0.008, 0.050, Matrix.Translation((0, 0, HEAD + 0.074)))
    for k in range(7):
        bpy.ops.mesh.primitive_torus_add(major_segments=10, minor_segments=5, major_radius=0.0165, minor_radius=0.0055)
        made('wrap', Matrix.Translation((0, 0, -0.085 + 0.028 * k)) @ Matrix.Rotation(math.radians(16), 4, 'Y'))
    cone('gold', 0.018, 0.027, 0.030, Matrix.Translation((0, 0, -0.155)))
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=0.018)
    made('stone', Matrix.Translation((0, 0, -0.176)))

    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    hammer = bpy.context.object
    hammer.name = hammer.data.name = 'war_hammer'
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.shade_auto_smooth(angle=math.radians(30))
    for m in list(hammer.modifiers):
        bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.ops.export_scene.gltf(filepath=str(OUT), export_format='GLB', use_selection=True, export_animations=False, export_texcoords=False)
    print('HAMMER', sum(len(p.vertices) - 2 for p in hammer.data.polygons), 'triangles', [round(v, 3) for v in hammer.dimensions], OUT.stat().st_size)
    if picture:
        scene = bpy.context.scene
        for place, power in (((1.2, -1.5, 1.4), 60), ((-1.4, -1.0, 0.5), 25)):
            bpy.ops.object.light_add(type='POINT', location=place)
            bpy.context.object.data.energy = power
        bpy.ops.object.camera_add(location=(0.55, -1.6, 0.45))
        cam = bpy.context.object
        cam.rotation_euler = (Vector((0, 0, 0.18)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
        cam.data.lens = 70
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
    said = [l for l in (done.stdout + done.stderr).splitlines() if 'HAMMER' in l or 'Error' in l or 'File "' in l]
    print('\n'.join(said))
    if not any('HAMMER' in l for l in said):
        sys.exit('the hammer was not made')


if __name__ == '__main__':
    if 'bpy' in sys.modules or '--' in sys.argv:
        build(sys.argv[-1] if sys.argv[-1] != 'build' else '')
    else:
        main()
