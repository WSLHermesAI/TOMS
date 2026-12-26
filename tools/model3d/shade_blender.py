"""shade_blender.py -- run inside Blender by make_metal.py: how much open sky each point of a light copy sees (ambient occlusion).

    blender -b --factory-startup -P shade_blender.py -- light.glb out.png <size>
"""
import sys

import bpy

light_path, target, size = sys.argv[sys.argv.index('--') + 1:]
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
bpy.ops.import_scene.gltf(filepath=light_path)
light = next(o for o in bpy.data.objects if o.type == 'MESH')
image = bpy.data.images.new('shade', int(size), int(size))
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
scene.cycles.samples = 48
if scene.world is None:
    scene.world = bpy.data.worlds.new('world')
scene.world.light_settings.distance = max(light.dimensions) * 0.18   # the shade between its own parts, not of an arm on a leg
bpy.ops.object.select_all(action='DESELECT')
light.select_set(True)
bpy.context.view_layer.objects.active = light
bpy.ops.object.bake(type='AO', margin=8)
image.filepath_raw = target
image.file_format = 'PNG'
image.save()
print('SHADE done')
