#!/usr/bin/env python3
"""arm_weights.py -- after UniRig: the arms let go of the head, the collar and the body (docs/engine/28_AI_3D_MODELS.md §7).

    python tools/model3d/arm_weights.py rigged.glb fixed.glb --arms bone_7,bone_26 --spine bone_3,bone_4,bone_5,bone_6 \
        --body 0.17 --arm 0.25 --top 0.045 --head 0.085

UniRig gives the shoulder bones a share of what is near them, so raising an arm lifts the collar and opens the back. Here
that share goes to the spine bone at the same height. The numbers are in the model's own units, across (from the middle)
and up: nearer than --body nothing follows the arm, past --arm all of it does; the same upward from --top to --head.
It runs itself in Blender. The numbers above are the Thicketoad's.
"""
import argparse
import subprocess
import sys


def ramp(value, low, high):
    t = min(1.0, max(0.0, (value - low) / (high - low)))
    return t * t * (3 - 2 * t)


def fix(a):
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=a.source)
    skeleton = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
    mesh = next(o for o in bpy.data.objects if o.type == 'MESH' and o.vertex_groups)
    bones = skeleton.data.bones
    arms = set()
    for root in a.arms.split(','):
        arms |= {root} | {b.name for b in bones[root].children_recursive}
    spine = a.spine.split(',')
    height = {n: (skeleton.matrix_world @ bones[n].head_local).z for n in spine}
    groups, changed = mesh.vertex_groups, 0
    for v in mesh.data.vertices:
        p = mesh.matrix_world @ v.co
        if abs(p.x) >= 1.28 * a.arm:   # the arm itself, at any height
            continue
        keep = ramp(abs(p.x), a.body, a.arm) * (1 - ramp(p.z, a.top, a.head))
        if keep >= 1:
            continue
        cut = 0.0
        for g in list(v.groups):
            if groups[g.group].name in arms and g.weight > 0:
                cut += g.weight * (1 - keep)
                groups[g.group].add([v.index], g.weight * keep, 'REPLACE')
        if cut > 0:
            below = [n for n in spine if height[n] <= p.z + 0.02] or spine[:1]
            groups[below[-1]].add([v.index], cut, 'ADD')
            changed += 1
    bpy.ops.export_scene.gltf(filepath=a.result)
    print(f'{a.result}: {changed} vertices changed')


def main():
    inside = '--' in sys.argv   # started again by Blender
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('source')
    p.add_argument('result')
    p.add_argument('--arms', required=True, help='the first bone of each arm')
    p.add_argument('--spine', required=True, help='the spine bones, lowest first')
    p.add_argument('--body', type=float, default=0.17)
    p.add_argument('--arm', type=float, default=0.25)
    p.add_argument('--top', type=float, default=0.045)
    p.add_argument('--head', type=float, default=0.085)
    a = p.parse_args(sys.argv[sys.argv.index('--') + 1:] if inside else None)
    if inside:
        fix(a)
        return 0
    from lighten import blender
    done = subprocess.run([blender(), '-b', '--python-exit-code', '1', '-P', __file__, '--', *sys.argv[1:]], capture_output=True, text=True, encoding='utf-8', errors='replace')
    lines = [x for x in done.stdout.splitlines() if 'vertices changed' in x]
    print(lines[-1] if lines else done.stdout[-2000:] + done.stderr[-2000:])
    return done.returncode


if __name__ == '__main__':
    sys.exit(main())
