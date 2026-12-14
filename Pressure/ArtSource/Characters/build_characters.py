"""
Builds the two character files you can edit by hand:

  blender -b --factory-startup --python Pressure/ArtSource/Characters/build_characters.py

  Dummy/Dummy.blend    the training dummy, every part its own named object (same names and sizes as the parts built in
                       Source/Pressure/Weapons/PressureTarget.cpp). Units are metres, origin on the floor, +X is the way it faces.
                       Also writes Dummy/SM_Dummy.fbx (the whole figure) and Dummy/Parts/SM_Dummy_<Part>.fbx (what the game imports).
  Player/Player.blend  the player body: the UE mannequin (SKM_Manny_Simple) with its armature, from
                       ArtSource/Animations/Mannequin/SKM_Manny_Simple.fbx (made by Scripts/export_mannequin.py).

The game builds the dummy from the part meshes imported by Scripts/import_dummy.py, so after editing Dummy.blend: export the parts (File > Export or
re-run this script if you only changed the build), then run the import script. The player file is for reference/editing; the game uses the mannequin asset.
Running this script overwrites both .blend files.
"""
import os

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
MANNY = os.path.normpath(os.path.join(HERE, "..", "Animations", "Mannequin", "SKM_Manny_Simple.fbx"))


def mat(name, colour):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = colour
    return m


def build_dummy():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    dark, orange = mat("Dark", (0.02, 0.02, 0.025, 1.0)), mat("BeltOrange", (0.95, 0.4, 0.05, 1.0))
    root = bpy.data.objects.new("Dummy", None)
    bpy.context.scene.collection.objects.link(root)

    def shape(kind, name, at, scale, parent=root, material=dark, rot=(0, 0, 0)):
        # Unreal basic shapes are 100 cm, so their scale factor is the size in metres. Unreal is X forward, Y right, Z up, in cm;
        # here Y is flipped for Blender's right-handed axes and cm become metres.
        if kind == "cyl":
            bpy.ops.mesh.primitive_cylinder_add(radius=0.5, depth=1.0, vertices=32)
        elif kind == "ball":
            bpy.ops.mesh.primitive_uv_sphere_add(radius=0.5, segments=32, ring_count=16)
        else:
            bpy.ops.mesh.primitive_cone_add(radius1=0.5, radius2=0.0, depth=1.0, vertices=32)
        o = bpy.context.object
        o.name = name
        o.data.name = name
        o.parent = parent
        o.location = (at[0] / 100.0, -at[1] / 100.0, at[2] / 100.0)
        o.scale = scale
        o.rotation_euler = rot
        o.data.materials.append(material)
        bpy.ops.object.shade_smooth()
        return o

    shape("cyl", "Torso", (0, 0, 118), (0.42, 0.32, 0.62))
    shape("cyl", "Belt", (0, 0, 96), (0.57, 0.47, 0.08), material=orange)
    shape("ball", "HeadBall", (0, 0, 168), (0.33, 0.33, 0.33))
    shape("cyl", "Robe", (0, 0, 76), (0.52, 0.42, 1.38))
    shape("cyl", "RobeHem", (0, 0, 14), (0.76, 0.62, 0.28))
    shape("cyl", "RobeSkirt", (0, 0, 48), (0.62, 0.5, 0.42))
    shape("ball", "Mantle", (0, 0, 143), (0.62, 0.5, 0.22))
    shape("ball", "HoodBack", (-6, 0, 167), (0.42, 0.4, 0.46))
    shape("ball", "HoodBrow", (5, 0, 171), (0.42, 0.4, 0.26))
    shape("cone", "HoodPeak", (-9, 0, 188), (0.3, 0.3, 0.26))
    shape("cyl", "LegL", (0, -11, 44), (0.15, 0.15, 0.88))
    shape("cyl", "LegR", (0, 11, 44), (0.15, 0.15, 0.88))
    for name, side in (("Left", -1), ("Right", 1)):  # the arms hang from a shoulder pivot, turned 8 degrees away from the body
        pivot = bpy.data.objects.new(name + "Shoulder", None)
        bpy.context.scene.collection.objects.link(pivot)
        pivot.parent = root
        pivot.location = (0, -27 * side / 100.0, 144 / 100.0)
        pivot.rotation_euler = (-0.1396 * side, 0, 0)  # 8 degrees, mirrored with the flipped Y axis
        shape("cyl", "Arm" + name[0], (0, 0, -30), (0.2, 0.2, 0.62), parent=pivot)
    out = os.path.join(HERE, "Dummy")
    os.makedirs(out, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Dummy.blend"))
    export_parts(out)
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.export_scene.fbx(filepath=os.path.join(out, "SM_Dummy.fbx"), use_selection=True, axis_forward="X", axis_up="Z", apply_scale_options="FBX_SCALE_UNITS",
                             bake_space_transform=True, add_leaf_bones=False)
    print("BUILT Dummy", len([o for o in bpy.data.objects if o.type == "MESH"]), "parts")


def export_parts(out):
    """One FBX per part, the way the game uses them: every part is its own mesh with its vertices already in place (origin on the floor),
    except the arms, which hang from a shoulder pivot (the game turns the pivot) so theirs are relative to it. Scripts/import_dummy.py
    imports these as /Game/Pressure/Dummy/SM_Dummy_<Part>."""
    folder = os.path.join(out, "Parts")
    os.makedirs(folder, exist_ok=True)
    for part in [o for o in bpy.data.objects if o.type == "MESH"]:
        copy = part.copy()
        copy.data = part.data.copy()
        copy.parent = None
        bpy.context.scene.collection.objects.link(copy)
        copy.matrix_world = part.matrix_basis.copy() if part.name.startswith("Arm") else part.matrix_world.copy()
        bpy.ops.object.select_all(action="DESELECT")
        copy.select_set(True)
        bpy.context.view_layer.objects.active = copy
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        copy.name = "SM_Dummy_" + part.name
        bpy.ops.export_scene.fbx(filepath=os.path.join(folder, copy.name + ".fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE",
                                 apply_scale_options="FBX_SCALE_UNITS", axis_forward="X", axis_up="Z", bake_space_transform=True, add_leaf_bones=False)
        bpy.data.objects.remove(copy)


def build_player():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=MANNY)
    out = os.path.join(HERE, "Player")
    os.makedirs(out, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "Player.blend"))
    print("BUILT Player", [o.name for o in bpy.data.objects])


build_dummy()
build_player()
