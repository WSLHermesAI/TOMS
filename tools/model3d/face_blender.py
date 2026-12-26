"""face_blender.py -- run inside Blender by make_hero.py: a model's face from the front, evenly lit, without perspective.

    blender -b -P face_blender.py -- <model.glb> <picture.png> <x> <height> <width>
"""
import math
import sys

import bpy

source, out, *numbers = sys.argv[sys.argv.index('--') + 1:]
x, z, width = map(float, numbers)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=source)
scene = bpy.context.scene
scene.render.engine = 'BLENDER_EEVEE'
scene.world = bpy.data.worlds.new('white')
scene.world.use_nodes = True
light = scene.world.node_tree.nodes['Background']
light.inputs[0].default_value = (1, 1, 1, 1)
light.inputs[1].default_value = 1.0
for material in bpy.data.materials:
    if not material.use_nodes:
        continue
    for node in material.node_tree.nodes:
        if node.type == 'BSDF_PRINCIPLED':
            for name, value in (('Metallic', 0), ('Roughness', 1), ('Specular IOR Level', 0)):
                for link in list(node.inputs[name].links):
                    material.node_tree.links.remove(link)
                node.inputs[name].default_value = value
scene.view_settings.view_transform = 'Standard'
camera = bpy.data.objects.new('front', bpy.data.cameras.new('front'))
camera.data.type = 'ORTHO'
camera.data.ortho_scale = width
camera.location = (x, -3, z)
camera.rotation_euler = (math.pi / 2, 0, 0)
scene.collection.objects.link(camera)
scene.camera = camera
scene.render.resolution_x = scene.render.resolution_y = 1024
scene.render.filepath = out
bpy.ops.render.render(write_still=True)
