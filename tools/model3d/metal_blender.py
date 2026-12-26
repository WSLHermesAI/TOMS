"""metal_blender.py -- run inside Blender by make_metal.py: bakes a full model's metal and roughness onto its light copy's picture.

    blender -b --factory-startup -P metal_blender.py -- full.glb light.glb out.png <size>

out.png as glTF wants it: green = roughness, blue = metal (red stays 1: no shade of its own).
"""
import sys

import bpy

full_path, light_path, target, size = sys.argv[sys.argv.index('--') + 1:]
size = int(size)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()


def load(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [o for o in bpy.data.objects if o not in before and o.type == 'MESH']
    bpy.ops.object.select_all(action='DESELECT')
    for m in meshes:
        m.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    return bpy.context.view_layer.objects.active


full, light = load(full_path), load(light_path)
for m in full.data.materials:   # the full model glows with (1, roughness, metal)
    tree = m.node_tree
    look = next(n for n in tree.nodes if n.type == 'BSDF_PRINCIPLED')
    mix, glow = tree.nodes.new('ShaderNodeCombineColor'), tree.nodes.new('ShaderNodeEmission')
    mix.inputs[0].default_value = 1.0
    for slot, name in ((1, 'Roughness'), (2, 'Metallic')):
        socket = look.inputs[name]
        mix.inputs[slot].default_value = socket.default_value
        if socket.links:
            tree.links.new(socket.links[0].from_socket, mix.inputs[slot])
    tree.links.new(mix.outputs[0], glow.inputs[0])
    tree.links.new(glow.outputs[0], next(n for n in tree.nodes if n.type == 'OUTPUT_MATERIAL').inputs[0])

image = bpy.data.images.new('metal', size, size)
image.colorspace_settings.name = 'Non-Color'
light.data.materials.clear()
skin = bpy.data.materials.new('skin')
skin.use_nodes = True
light.data.materials.append(skin)
node = skin.node_tree.nodes.new('ShaderNodeTexImage')
node.image = image
skin.node_tree.nodes.active = node
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.device = 'CPU'   # the graphics card may be busy with ComfyUI
scene.cycles.samples = 2
bpy.ops.object.select_all(action='DESELECT')
full.select_set(True)
light.select_set(True)
bpy.context.view_layer.objects.active = light
big = max(full.dimensions)
bpy.ops.object.bake(type='EMIT', use_selected_to_active=True, cage_extrusion=big * 0.02, max_ray_distance=big * 0.06, margin=8)
image.filepath_raw = target
image.file_format = 'PNG'
image.save()
print('METAL done')
