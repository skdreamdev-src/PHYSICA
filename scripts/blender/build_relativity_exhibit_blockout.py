"""PHYSICA REL-001 blockout starter for Blender.

This creates a graybox/proof-of-pipeline only. It is NOT a final hero model.
Run with a Blender installation matching the script's supported Python API:
  blender --background --python build_relativity_exhibit_blockout.py
Claude Code must inspect the installed Blender version, then refine this into the
unique, production-ready Mass-Energy Observatory asset defined in the asset brief.
"""
import bpy
import math
from mathutils import Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1.0

root = bpy.data.collections.new('PH_REL_001_MassEnergyObservatory')
scene.collection.children.link(root)

def move_to_root(obj):
    for collection in list(obj.users_collection):
        collection.objects.unlink(obj)
    root.objects.link(obj)
    return obj

def mat(name, color, metallic=0.0, roughness=0.45, emission=0.0):
    material = bpy.data.materials.new(name)
    material.diffuse_color = (*color, 1.0)
    material.use_nodes = True
    bsdf = material.node_tree.nodes.get('Principled BSDF')
    if bsdf:
        bsdf.inputs['Base Color'].default_value = (*color, 1.0)
        bsdf.inputs['Metallic'].default_value = metallic
        bsdf.inputs['Roughness'].default_value = roughness
        if emission > 0:
            socket = bsdf.inputs.get('Emission Color') or bsdf.inputs.get('Emission')
            if socket:
                socket.default_value = (*color, 1.0)
            strength = bsdf.inputs.get('Emission Strength')
            if strength:
                strength.default_value = emission
    return material

metal = mat('MAT_Graphite_Metal_Blockout', (0.055, 0.07, 0.09), 0.75, 0.28)
trim = mat('MAT_Satin_Titanium_Blockout', (0.35, 0.42, 0.48), 0.8, 0.25)
glow = mat('MAT_Energy_Arc_Blockout', (0.03, 0.45, 0.85), 0.25, 0.22, 1.5)
ceramic = mat('MAT_Ceramic_Blockout', (0.8, 0.82, 0.84), 0.15, 0.32)

def cylinder(name, radius, depth, location, material, vertices=96):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth, location=location)
    obj = move_to_root(bpy.context.object)
    obj.name = name
    if material:
        obj.data.materials.append(material)
    return obj

def torus(name, major, minor, location, material, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_torus_add(major_radius=major, minor_radius=minor,
                                     major_segments=128, minor_segments=16,
                                     location=location, rotation=rotation)
    obj = move_to_root(bpy.context.object)
    obj.name = name
    if material:
        obj.data.materials.append(material)
    return obj

# Platform and calibrated instrument rings (graybox dimensions in meters).
cylinder('GEO_Base_Plinth', 2.1, 0.22, (0, 0, 0.11), metal)
torus('GEO_Outer_Calibration_Ring', 1.78, 0.035, (0, 0, 0.32), trim)
torus('GEO_Energy_Arc_Blockout', 1.48, 0.055, (0, 0, 0.52), glow)
torus('GEO_Inner_Mass_Ring', 1.12, 0.045, (0, 0, 0.72), trim)

cylinder('GEO_Capsule_Pedestal', 0.36, 0.55, (0, 0, 0.95), ceramic, 64)
bpy.ops.mesh.primitive_uv_sphere_add(segments=48, ring_count=24, radius=0.33, location=(0, 0, 1.42))
capsule = move_to_root(bpy.context.object)
capsule.name = 'GEO_Sample_Capsule_Blockout'
capsule.scale.z = 1.25
capsule.data.materials.append(glow)

for index, angle in enumerate((0, 2 * math.pi / 3, 4 * math.pi / 3), start=1):
    x, y = 1.65 * math.cos(angle), 1.65 * math.sin(angle)
    cylinder(f'GEO_Support_Pillar_{index:02d}', 0.075, 1.0, (x, y, 0.82), trim, 32)
    cylinder(f'GEO_Control_Pod_{index:02d}', 0.22, 0.12,
             (1.35 * math.cos(angle), 1.35 * math.sin(angle), 0.88), ceramic, 48)

bpy.ops.mesh.primitive_cube_add(size=1, location=(0, -2.25, 0.65))
console = move_to_root(bpy.context.object)
console.name = 'GEO_Control_Console_Blockout'
console.dimensions = (1.35, 0.42, 0.85)
console.data.materials.append(metal)
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)

bpy.ops.object.camera_add(location=(5.8, -7.2, 5.0))
camera = move_to_root(bpy.context.object)
camera.name = 'CAM_Preview'
camera.rotation_euler = (Vector((0, 0, 0.8)) - camera.location).to_track_quat('-Z', 'Y').to_euler()
scene.camera = camera

for name, location, energy, size in [
    ('KEY', (4, -4, 6), 1800, 5),
    ('FILL', (-4, -2, 3), 900, 4),
    ('RIM', (0, 4, 5), 1400, 3)
]:
    bpy.ops.object.light_add(type='AREA', location=location)
    light = move_to_root(bpy.context.object)
    light.name = f'LIGHT_{name}'
    light.data.energy = energy
    light.data.shape = 'DISK'
    light.data.size = size
    light.rotation_euler = (Vector((0, 0, 0.8)) - light.location).to_track_quat('-Z', 'Y').to_euler()

# Engine ID varies across Blender releases; try the current EEVEE engine then fallback.
try:
    scene.render.engine = 'BLENDER_EEVEE_NEXT'
except Exception:
    try:
        scene.render.engine = 'BLENDER_EEVEE'
    except Exception:
        pass
scene.render.resolution_x = 1280
scene.render.resolution_y = 720
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'PNG'
scene.render.filepath = '//REL001_Blockout_Preview.png'

bpy.ops.object.select_all(action='DESELECT')
for obj in root.objects:
    if obj.type == 'MESH':
        obj.select_set(True)
print('PHYSICA REL-001 graybox created. This is a pipeline blockout, not final art.')
