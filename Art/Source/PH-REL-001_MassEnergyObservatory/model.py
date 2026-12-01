"""PH-REL-001 Mass-Energy Observatory: procedural detail blockout (v0.2) for Blender 5.3.

Run (headless):
  blender -b --factory-startup --python-exit-code 1 --python Art/Source/PH-REL-001_MassEnergyObservatory/model.py

Writes next to this script:
  source.blend                                  editable source
  export/SM_REL001_MassEnergyObservatory.fbx     Unreal import (UCX_ collision included)
  export/SM_REL001_MassEnergyObservatory.glb     glTF review copy
  preview/preview.png                            Cycles CPU render, three-quarter view
  validation.json                                geometry/material report

Deterministic: no randomness; rerunning reproduces the same files.
STATUS: procedural blockout with functional detail, NOT final hero art (CLAUDE.md 1.1, docs/10).
Brief: docs/assets/CUSTOM_MODEL_BRIEFS.md PH-REL-001; this folder's brief.md.
"""
import json
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
ASSET = "SM_REL001_MassEnergyObservatory"
TAU = 2.0 * math.pi

# ---------------------------------------------------------------- scene setup

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 1.0

COLLECTIONS = {}
for name in ("GEO", "DETAIL", "COLLISION", "LIGHTS", "CAMERAS"):
    collection = bpy.data.collections.new(name)
    scene.collection.children.link(collection)
    COLLECTIONS[name] = collection
# Collision proxies are for the engine only; never render them.
COLLECTIONS["COLLISION"].hide_render = True


def link(obj, collection="GEO"):
    for owner in list(obj.users_collection):
        owner.objects.unlink(obj)
    COLLECTIONS[collection].objects.link(obj)
    return obj


# ---------------------------------------------------------------- materials

def material(name, color, metallic=0.0, roughness=0.5, transmission=0.0, emission=0.0, emission_color=None, ior=1.45):
    mat = bpy.data.materials.new(name)
    if mat.node_tree is None:  # older defaults
        mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["IOR"].default_value = ior
    if transmission:
        bsdf.inputs["Transmission Weight"].default_value = transmission
    if emission:
        bsdf.inputs["Emission Color"].default_value = (*(emission_color or color), 1.0)
        bsdf.inputs["Emission Strength"].default_value = emission
    mat.diffuse_color = (*color, 1.0)
    return mat


# Relativity palette (docs/03): deep blue environment, gold accents; emission only for active data.
M_GRAPHITE = material("M_REL001_GraphiteComposite", (0.035, 0.045, 0.06), metallic=0.2, roughness=0.55)
M_TITANIUM = material("M_REL001_SatinTitanium", (0.55, 0.57, 0.6), metallic=1.0, roughness=0.32)
M_GOLD = material("M_REL001_EngravedGold", (0.83, 0.62, 0.27), metallic=1.0, roughness=0.28)
M_CERAMIC = material("M_REL001_Ceramic", (0.82, 0.83, 0.85), metallic=0.0, roughness=0.38)
M_POLYMER = material("M_REL001_TactilePolymer", (0.09, 0.1, 0.12), metallic=0.0, roughness=0.75)
M_GLASS = material("M_REL001_ProtectiveGlass", (0.92, 0.95, 1.0), roughness=0.03, transmission=1.0, ior=1.5)
M_ARC = material("M_REL001_EnergyArcData", (0.05, 0.25, 0.55), roughness=0.3, emission=2.5, emission_color=(0.25, 0.55, 1.0))
M_SCREEN = material("M_REL001_ConsoleScreen", (0.01, 0.02, 0.04), roughness=0.15, emission=1.2, emission_color=(0.2, 0.35, 0.6))


# ---------------------------------------------------------------- helpers

def finish(obj, mat, collection="GEO", bevel=0.0, smooth_angle=35.0):
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    if bevel > 0.0:
        mod = obj.modifiers.new("Bevel", "BEVEL")
        mod.width = bevel
        mod.segments = 2
        mod.limit_method = "ANGLE"
        mod.angle_limit = math.radians(40.0)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    try:
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(smooth_angle))
    except (AttributeError, RuntimeError):
        bpy.ops.object.shade_flat()
    obj.select_set(False)
    return link(obj, collection)


def cylinder(name, radius, depth, location, mat, vertices=64, collection="GEO", bevel=0.004, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth, location=location, rotation=rotation)
    obj = bpy.context.active_object
    obj.name = name
    return finish(obj, mat, collection, bevel)


def box(name, size, location, mat, collection="GEO", bevel=0.004, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=location, rotation=rotation)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(obj, mat, collection, bevel)


def torus(name, major, minor, location, mat, collection="GEO", major_segments=128, minor_segments=16):
    bpy.ops.mesh.primitive_torus_add(major_radius=major, minor_radius=minor, major_segments=major_segments,
                                     minor_segments=minor_segments, location=location)
    obj = bpy.context.active_object
    obj.name = name
    return finish(obj, mat, collection, 0.0)


def annular_sector(name, r_in, r_out, z0, z1, a0, a1, steps, mat, collection="GEO", bevel=0.003):
    """Closed curved block between two radii, two heights and two angles (radians)."""
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    rings = []
    for i in range(steps + 1):
        a = a0 + (a1 - a0) * i / steps
        c, s = math.cos(a), math.sin(a)
        rings.append([bm.verts.new((r * c, r * s, z)) for r, z in ((r_in, z0), (r_out, z0), (r_out, z1), (r_in, z1))])
    for i in range(steps):
        for k in range(4):
            bm.faces.new((rings[i][k], rings[i][(k + 1) % 4], rings[i + 1][(k + 1) % 4], rings[i + 1][k]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    return finish(obj, mat, collection, bevel)


def tick_ring(name, radius, z, count, major_every, mat, collection="DETAIL"):
    """Engraved calibration scale: one mesh of small radial bars, every Nth longer."""
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    for i in range(count):
        a = TAU * i / count
        length = 0.07 if i % major_every == 0 else 0.035
        scale = Matrix.Diagonal((length, 0.006, 0.004, 1.0))
        place = Matrix.Translation((math.cos(a) * (radius - length / 2), math.sin(a) * (radius - length / 2), z))
        bmesh.ops.create_cube(bm, size=1.0, matrix=place @ Matrix.Rotation(a, 4, "Z") @ scale)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    return finish(obj, mat, collection, 0.0)


# ---------------------------------------------------------------- base and rings

PLINTH_R = 2.1
cylinder("GEO_Plinth", PLINTH_R, 0.22, (0, 0, 0.11), M_GRAPHITE, vertices=128, bevel=0.012)
cylinder("GEO_PlinthDeck", PLINTH_R - 0.12, 0.02, (0, 0, 0.23), M_CERAMIC, vertices=128, bevel=0.004)
tick_ring("DETAIL_PlinthScale", PLINTH_R - 0.14, 0.243, 180, 10, M_GOLD)

for i in range(4):  # four ring support posts at 45 degree offsets
    a = TAU * (i + 0.5) / 4
    cylinder(f"GEO_RingPost_{i + 1:02d}", 0.045, 1.25, (math.cos(a) * 1.85, math.sin(a) * 1.85, 0.865), M_TITANIUM, vertices=24)
torus("GEO_CalibrationRing", 1.85, 0.035, (0, 0, 1.5), M_TITANIUM)
tick_ring("DETAIL_CalibrationRingScale", 1.82, 1.54, 120, 6, M_GOLD)

# Segmented energy arc: 24 segments over 270 degrees, open towards the console (visitors stand at -Y).
ARC_START, ARC_SPAN, SEGMENTS, GAP = math.radians(-45), math.radians(270), 24, math.radians(1.6)
for i in range(SEGMENTS):
    a0 = ARC_START + ARC_SPAN * i / SEGMENTS + GAP / 2
    a1 = ARC_START + ARC_SPAN * (i + 1) / SEGMENTS - GAP / 2
    annular_sector(f"GEO_EnergyArc_{i + 1:02d}", 1.48, 1.58, 1.02, 1.16, a0, a1, 6, M_ARC)
annular_sector("GEO_EnergyArcCarrier", 1.45, 1.61, 0.96, 1.02, ARC_START, ARC_START + ARC_SPAN, 96, M_GRAPHITE)

# ---------------------------------------------------------------- balance, carousel, capsule chamber

cylinder("GEO_CentralColumn", 0.13, 0.9, (0, 0, 0.69), M_TITANIUM, vertices=48)
cylinder("GEO_ColumnCollar", 0.18, 0.06, (0, 0, 1.14), M_GRAPHITE, vertices=48)

# Sample carousel: separate object, pivot on the column axis so it can rotate in Unreal.
cylinder("GEO_SampleCarousel", 0.62, 0.035, (0, 0, 0.62), M_CERAMIC, vertices=96, bevel=0.003)
carousel = bpy.data.objects["GEO_SampleCarousel"]
for i in range(6):
    a = TAU * i / 6
    holder = cylinder(f"DETAIL_CarouselHolder_{i + 1:02d}", 0.055, 0.06, (math.cos(a) * 0.5, math.sin(a) * 0.5, 0.665), M_TITANIUM,
                      vertices=24, collection="DETAIL")
    holder.parent = carousel
    holder.matrix_parent_inverse = carousel.matrix_world.inverted()

# Balance beam: separate object pivoting at the column top (tilt shows initial vs final mass).
beam = box("GEO_BalanceBeam", (1.3, 0.06, 0.05), (0, 0, 1.22), M_TITANIUM, bevel=0.006)
# Each pan hangs from a hook under the beam end. The pans are separate objects, not children of
# the beam: on a real balance they hang straight down whatever the beam angle, so in Unreal they
# follow the hook's position but never its rotation (visual review 2026-12-01, D-017).
PAN_HOOK_Z = 1.21
for side, x in (("L", -0.6), ("R", 0.6)):
    counterweight = cylinder(f"GEO_Counterweight_{side}", 0.05, 0.09, (x * 1.08, 0, 1.22), M_GRAPHITE, vertices=32,
                             rotation=(0, math.radians(90), 0))
    counterweight.parent = beam
    counterweight.matrix_parent_inverse = beam.matrix_world.inverted()
    pan = cylinder(f"GEO_BalancePan_{side}", 0.16, 0.025, (x, 0, 0.94), M_TITANIUM, vertices=48)
    hanger = cylinder(f"DETAIL_PanHanger_{side}", 0.006, 0.26, (x, 0, 1.08), M_TITANIUM, vertices=12, collection="DETAIL", bevel=0.0)
    hanger.parent = pan
    hanger.matrix_parent_inverse = pan.matrix_world.inverted()

# Capsule chamber: transparent protective enclosure over the sample, with metal end caps.
cylinder("GEO_ChamberBaseCap", 0.34, 0.05, (0, 0, 1.30), M_GRAPHITE, vertices=64)
# Thin-walled tube (open ends, 8 mm wall) so it reads as an enclosure, not a solid glass rod.
bpy.ops.mesh.primitive_cylinder_add(vertices=64, radius=0.32, depth=0.5, location=(0, 0, 1.575), end_fill_type="NOTHING")
chamber_glass = bpy.context.active_object
chamber_glass.name = "GEO_ChamberGlass"
wall = chamber_glass.modifiers.new("Wall", "SOLIDIFY")
wall.thickness = 0.008
wall.offset = -1.0
finish(chamber_glass, M_GLASS)
cylinder("GEO_ChamberTopCap", 0.34, 0.05, (0, 0, 1.85), M_GRAPHITE, vertices=64)
for i in range(3):
    a = TAU * i / 3
    cylinder(f"DETAIL_ChamberStay_{i + 1:02d}", 0.012, 0.5, (math.cos(a) * 0.335, math.sin(a) * 0.335, 1.575), M_TITANIUM,
             vertices=12, collection="DETAIL", bevel=0.0)
bpy.ops.mesh.primitive_uv_sphere_add(segments=48, ring_count=24, radius=0.07, location=(0, 0, 1.55))
capsule = bpy.context.active_object
capsule.name = "GEO_SampleCapsule"
capsule.scale = (1.0, 1.0, 1.6)
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
finish(capsule, M_CERAMIC)

# ---------------------------------------------------------------- tactile control console (accessible)

CONSOLE_Y = -2.75
# Desk at 0.85 m with open knee space beneath, so it can be used standing or seated (docs/06, World 06 "accessible console").
box("GEO_ConsoleDesk", (1.4, 0.55, 0.06), (0, CONSOLE_Y, 0.85), M_GRAPHITE, bevel=0.008)
for x in (-0.62, 0.62):
    box(f"GEO_ConsoleLeg_{'L' if x < 0 else 'R'}", (0.08, 0.45, 0.82), (x, CONSOLE_Y, 0.41), M_GRAPHITE, bevel=0.006)
panel_tilt = math.radians(20)
box("GEO_ConsolePanel", (1.25, 0.42, 0.03), (0, CONSOLE_Y + 0.02, 0.9), M_POLYMER, bevel=0.006, rotation=(panel_tilt, 0, 0))
box("GEO_ConsoleScreen", (0.56, 0.26, 0.012), (-0.28, CONSOLE_Y + 0.05, 0.925), M_SCREEN, bevel=0.002, rotation=(panel_tilt, 0, 0))
for i in range(4):  # mass dial, unit selector, mode selector, precision dial
    x = 0.12 + 0.13 * i
    cylinder(f"GEO_ConsoleDial_{i + 1:02d}", 0.04, 0.035, (x, CONSOLE_Y + 0.04, 0.935), M_TITANIUM, vertices=32,
             rotation=(panel_tilt, 0, 0))
for i, label in enumerate(("Run", "Reset")):
    box(f"GEO_ConsoleButton_{label}", (0.11, 0.07, 0.02), (0.18 + 0.2 * i, CONSOLE_Y - 0.1, 0.9), M_CERAMIC, bevel=0.004,
        rotation=(panel_tilt, 0, 0))

# ---------------------------------------------------------------- collision proxies (Unreal UCX_ convention)

def collision(index, owner, size=None, cyl=None, location=(0, 0, 0)):
    # Unreal matches UCX_<render mesh>_NN to a render mesh by name, also when it combines
    # the meshes into one asset, so each proxy is named after the part it encloses.
    name = f"UCX_{owner}_{index:02d}"
    if cyl:
        bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=cyl[0], depth=cyl[1], location=location)
    else:
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=location)
        bpy.context.active_object.scale = size
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj = bpy.context.active_object
    obj.name = name
    obj.display_type = "WIRE"
    return link(obj, "COLLISION")


collision(0, "GEO_Plinth", cyl=(PLINTH_R, 0.24), location=(0, 0, 0.12))
collision(1, "GEO_CentralColumn", cyl=(0.35, 1.75), location=(0, 0, 0.975))
collision(2, "GEO_ConsoleDesk", size=(1.4, 0.55, 0.95), location=(0, CONSOLE_Y, 0.475))

# ---------------------------------------------------------------- UVs

for obj in [o for o in scene.objects if o.type == "MESH" and not o.name.startswith("UCX_")]:
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")
bpy.ops.object.select_all(action="DESELECT")

# ---------------------------------------------------------------- lights, camera, world, render

world = bpy.data.worlds.new("W_REL001_Preview")
if world.node_tree is None:
    world.use_nodes = True
background = world.node_tree.nodes.get("Background")
background.inputs["Color"].default_value = (0.012, 0.018, 0.04, 1.0)  # deep blue gallery
background.inputs["Strength"].default_value = 1.0
scene.world = world

for name, location, energy, size in (("KEY", (4.5, -5.0, 6.0), 450, 2.5), ("FILL", (-5.0, -2.5, 3.5), 150, 4.0), ("RIM", (0.5, 5.5, 5.0), 400, 2.0)):
    light_data = bpy.data.lights.new(f"L_{name}", "AREA")
    light_data.energy = energy
    light_data.shape = "DISK"
    light_data.size = size
    light = bpy.data.objects.new(f"LIGHT_{name}", light_data)
    light.location = location
    light.rotation_euler = (Vector((0, 0, 0.9)) - Vector(location)).to_track_quat("-Z", "Y").to_euler()
    COLLECTIONS["LIGHTS"].objects.link(light)

camera_data = bpy.data.cameras.new("C_Preview")
camera_data.lens = 32
camera = bpy.data.objects.new("CAM_Preview", camera_data)
camera.location = (5.4, -6.6, 3.6)
camera.rotation_euler = (Vector((0, -0.4, 0.95)) - camera.location).to_track_quat("-Z", "Y").to_euler()
COLLECTIONS["CAMERAS"].objects.link(camera)
scene.camera = camera

scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = 48
scene.cycles.use_denoising = True
scene.render.resolution_x = 1280
scene.render.resolution_y = 720
scene.render.image_settings.file_format = "PNG"
scene.view_settings.view_transform = "AgX"

# ---------------------------------------------------------------- moving parts and sockets

# The carousel, the balance beam and the pans move in Unreal, so each is exported as its own mesh
# with its pivot at the origin. The base mesh carries a SOCKET_ empty at each pivot; Unreal's FBX
# importer turns these into static mesh sockets the exhibit places the moving parts at.
# export name: (root object, socket name, pivot). The two pans are identical, so one mesh serves
# both; the right pan is not exported but still has its own hook socket.
MOVING_PARTS = {
    "SM_REL001_SampleCarousel": ("GEO_SampleCarousel", "Carousel", bpy.data.objects["GEO_SampleCarousel"].location.copy()),
    "SM_REL001_BalanceBeam": ("GEO_BalanceBeam", "BalancePivot", bpy.data.objects["GEO_BalanceBeam"].location.copy()),
    "SM_REL001_BalancePan": ("GEO_BalancePan_L", "PanHook_L", Vector((-0.6, 0, PAN_HOOK_Z))),
}
EXTRA_SOCKETS = {"PanHook_R": ("GEO_BalancePan_R", Vector((0.6, 0, PAN_HOOK_Z)))}
# Fixed points: the centre of the console screen's top face, 1 mm above it, where Unreal shows the
# exhibit panel. The screen is tilted by panel_tilt towards the visitor; Unreal uses that angle too.
SCREEN_NORMAL = Vector((0, -math.sin(panel_tilt), math.cos(panel_tilt)))
STATIC_SOCKETS = {"ConsoleScreen": Vector((-0.28, CONSOLE_Y + 0.05, 0.925)) + SCREEN_NORMAL * (0.006 + 0.001)}


def family(root_name):
    root = bpy.data.objects[root_name]
    return [root] + [o for o in root.children_recursive if o.type == "MESH"]


sockets = []
for socket_name, location in ([(n, pivot) for _, n, pivot in MOVING_PARTS.values()]
                              + [(n, loc) for n, (_, loc) in EXTRA_SOCKETS.items()] + list(STATIC_SOCKETS.items())):
    socket = bpy.data.objects.new(f"SOCKET_{socket_name}", None)
    socket.empty_display_type = "ARROWS"
    socket.empty_display_size = 0.15
    socket.location = location
    link(socket, "COLLISION")
    sockets.append(socket)

# ---------------------------------------------------------------- validation report

def mesh_report(obj):
    bm = bmesh.new()
    bm.from_mesh(obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh())
    tris = sum(len(f.verts) - 2 for f in bm.faces)
    non_manifold = sum(1 for e in bm.edges if not e.is_manifold)
    bm.free()
    obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh_clear()
    return tris, non_manifold


report = {"asset": ASSET, "blender": bpy.app.version_string, "status": "procedural detail blockout v0.2 - not final art",
          "objects": {}, "totals": {}, "problems": []}
min_corner = Vector((1e9, 1e9, 1e9))
max_corner = Vector((-1e9, -1e9, -1e9))
total_tris = 0
for obj in sorted((o for o in scene.objects if o.type == "MESH"), key=lambda o: o.name):
    tris, non_manifold = mesh_report(obj)
    collection = obj.users_collection[0].name
    scale_ok = all(abs(s - 1.0) < 1e-6 for s in obj.scale)
    report["objects"][obj.name] = {"collection": collection, "tris": tris, "non_manifold_edges": non_manifold,
                                   "materials": [m.name for m in obj.data.materials if m], "uv_layers": len(obj.data.uv_layers),
                                   "scale_applied": scale_ok}
    if not obj.name.startswith("UCX_"):
        total_tris += tris
        for corner in obj.bound_box:
            world_corner = obj.matrix_world @ Vector(corner)
            min_corner = Vector(map(min, min_corner, world_corner))
            max_corner = Vector(map(max, max_corner, world_corner))
        if not obj.data.materials:
            report["problems"].append(f"{obj.name}: no material")
        if not obj.data.uv_layers:
            report["problems"].append(f"{obj.name}: no UVs")
        if non_manifold:
            report["problems"].append(f"{obj.name}: {non_manifold} non-manifold edges")
    if not scale_ok:
        report["problems"].append(f"{obj.name}: unapplied scale {tuple(obj.scale)}")
size = max_corner - min_corner
report["totals"] = {"render_tris": total_tris, "mesh_objects": len(report["objects"]),
                    "collision_proxies": sum(1 for n in report["objects"] if n.startswith("UCX_")),
                    "bounds_m": [round(v, 3) for v in size], "materials": sorted(m.name for m in bpy.data.materials)}


def export_report(objects, pivot):
    """Triangles, size, materials and bounds minimum relative to the export's pivot."""
    lo, hi, tris, mats = Vector((1e9, 1e9, 1e9)), Vector((-1e9, -1e9, -1e9)), 0, set()
    for o in objects:
        if o.name.startswith("UCX_"):
            continue
        tris += report["objects"][o.name]["tris"]
        mats.update(m.name for m in o.data.materials if m)
        for corner in o.bound_box:
            w = o.matrix_world @ Vector(corner) - pivot
            lo, hi = Vector(map(min, lo, w)), Vector(map(max, hi, w))
    return {"render_tris": tris, "bounds_m": [round(v, 3) for v in hi - lo], "bounds_min_m": [round(v, 3) for v in lo],
            "materials": sorted(mats),
            "collision_proxies": sum(1 for o in objects if o.name.startswith("UCX_"))}


moving_roots = [root_name for root_name, _, _ in MOVING_PARTS.values()] + [root for root, _ in EXTRA_SOCKETS.values()]
moving_names = {o.name for root_name in moving_roots for o in family(root_name)}
base_objects = [o for o in scene.objects if o.type == "MESH" and o.name not in moving_names]
report["exports"] = {ASSET: export_report(base_objects, Vector((0, 0, 0)))}
for export_name, (root_name, _, pivot) in MOVING_PARTS.items():
    report["exports"][export_name] = export_report(family(root_name), pivot)
# How many times Unreal places each mesh: the pan mesh serves both pans.
for export_name, entry in report["exports"].items():
    entry["instances"] = 2 if export_name == "SM_REL001_BalancePan" else 1
report["sockets"] = {s.name[len("SOCKET_"):]: [round(v, 4) for v in s.location] for s in sockets}

# ---------------------------------------------------------------- save, export, render

(HERE / "export").mkdir(exist_ok=True)
(HERE / "preview").mkdir(exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(HERE / "source.blend"), compress=True)

def export_fbx(name, objects):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(HERE / "export" / f"{name}.fbx"), use_selection=True,
                             object_types={"MESH", "EMPTY"}, use_mesh_modifiers=True,
                             apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE",
                             use_tspace=True, add_leaf_bones=False, bake_anim=False,
                             # Blender's own axes (Z up, -Y forward). The default converts to Y up
                             # and stores that as a rotation on every node, which Unreal then
                             # carries into the sockets.
                             axis_forward="-Y", axis_up="Z")


export_fbx(ASSET, base_objects + sockets)
for export_name, (root_name, _, pivot) in MOVING_PARTS.items():
    root = bpy.data.objects[root_name]
    original = root.location.copy()
    root.location = original - pivot  # pivot to the origin; children follow their parent
    bpy.context.view_layer.update()
    export_fbx(export_name, family(root_name))
    root.location = original
    bpy.context.view_layer.update()

export_objects = [o for o in scene.objects if o.type == "MESH"]
for obj in export_objects:
    obj.select_set(not obj.name.startswith("UCX_"))
bpy.ops.export_scene.gltf(filepath=str(HERE / "export" / f"{ASSET}.glb"), export_format="GLB", use_selection=True,
                          export_apply=True)

scene.render.filepath = str(HERE / "preview" / "preview.png")
bpy.ops.render.render(write_still=True)

# Technical "clay" view: one neutral diffuse material, closer camera, to judge form without materials.
clay = material("M_Preview_Clay", (0.5, 0.5, 0.5), roughness=0.8)
bpy.context.view_layer.material_override = clay
camera.location = (3.0, -3.9, 2.4)
camera.rotation_euler = (Vector((0, -0.2, 1.0)) - camera.location).to_track_quat("-Z", "Y").to_euler()
scene.render.filepath = str(HERE / "preview" / "preview_clay.png")
bpy.ops.render.render(write_still=True)
bpy.context.view_layer.material_override = None
bpy.data.materials.remove(clay)

for name in ([f"export/{n}.fbx" for n in report["exports"]] +
             [f"export/{ASSET}.glb", "preview/preview.png", "preview/preview_clay.png", "source.blend"]):
    path = HERE / name
    report["totals"][name] = path.stat().st_size if path.exists() else None
    if not path.exists() or path.stat().st_size == 0:
        report["problems"].append(f"missing output {name}")
(HERE / "validation.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
print(f"PH-REL-001: {report['totals']['mesh_objects']} meshes, {total_tris} render tris, bounds {report['totals']['bounds_m']} m, "
      f"{len(report['problems'])} problem(s)")
for problem in report["problems"]:
    print("PROBLEM:", problem)
sys.exit(1 if any(p.startswith("missing output") for p in report["problems"]) else 0)
