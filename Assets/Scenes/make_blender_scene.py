# Builds chapter 14's Blender test scene and exports it as USD.
# Blender: Scripting workspace, Open this file, set EXPORT_PATH, Run Script.
import math
import bpy
from mathutils import Vector

EXPORT_PATH = "C:/PillowFort/Assets/Scenes/BlenderScene.usdc"   # change to your checkout

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.resolution_x, scene.render.resolution_y = 1280, 720   # the camera's aperture follows this aspect

def material(name, rgb):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*rgb, 1.0)
    m.use_backface_culling = True          # exported as doubleSided = 0
    return m

bpy.ops.mesh.primitive_plane_add(size=10)
ground = bpy.context.object
ground.name = "Ground"
ground.data.materials.append(material("Grey", (0.5, 0.5, 0.5)))

rig = bpy.data.objects.new("Rig", None)          # an empty: a transform with no geometry
scene.collection.objects.link(rig)
rig.rotation_euler = (0, 0, math.radians(30))

bpy.ops.mesh.primitive_cube_add(size=1)
crate = bpy.context.object
crate.name = "Crate"
crate.parent = rig
crate.location = (1.5, 0, 0.5)
crate.data.materials.append(material("Red", (0.8, 0.05, 0.05)))
crate.data.materials.append(material("Blue", (0.05, 0.1, 0.8)))
for polygon in crate.data.polygons:              # top and bottom blue, sides red: two GeomSubsets
    polygon.material_index = 1 if abs(polygon.normal.z) > 0.5 else 0

bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, radius=1, location=(-1.5, 0, 0.6))
ball = bpy.context.object
ball.name = "Ball"
ball.scale = (0.6, 0.6, 0.6)
bpy.ops.object.shade_smooth()
ball.data.materials.append(material("Yellow", (0.8, 0.6, 0.05)))

bpy.ops.mesh.primitive_cone_add(vertices=16, radius1=0.5, depth=1.0, location=(0, 2, 0.5))
cone = bpy.context.object
cone.name = "MirroredCone"
cone.scale = (-1, 1, 1)                          # a mirror: the renderer picks the other front face
cone.data.materials.append(material("Green", (0.1, 0.6, 0.1)))

camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("CameraData"))
camera.data.lens = 35
camera.data.clip_start, camera.data.clip_end = 0.1, 100
scene.collection.objects.link(camera)
camera.location = (0, -7, 3)
camera.rotation_euler = (Vector((0, 0, 0.5)) - camera.location).to_track_quat('-Z', 'Y').to_euler()
scene.camera = camera

bpy.ops.wm.usd_export(
    filepath=EXPORT_PATH,
    selected_objects_only=False, visible_objects_only=True,
    export_animation=False,          # default-time values only
    export_meshes=True, export_cameras=True, export_lights=True,
    export_normals=True, export_uvmaps=True, rename_uvmaps=True,   # primvars:st
    export_materials=True, generate_preview_surface=True,
    export_subdivision='TESSELLATE', triangulate_meshes=False,
    use_instancing=False, convert_orientation=False,
    convert_scene_units='METERS')
