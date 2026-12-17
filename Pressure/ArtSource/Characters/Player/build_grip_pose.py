"""Adds a posed copy of the player mannequin to Player.blend, its fingers curled round the kusarigama's handle (right hand) and loosely round
its coil (left hand), and writes the curl numbers the game uses (Source/Pressure/PressureGripPose.h).

Run (Blender 5.3, headless):
    blender -b ArtSource/Characters/Player/Player.blend --python ArtSource/Characters/Player/build_grip_pose.py
Writes GripPreview_*.png beside this file and saves Player.blend. Re-running replaces the "Grip preview" collection.

The solver is the same one PressureBodyMesh.cpp runs on the live mannequin bones (ApplyGrip): fingers flex about the knuckle line, towards the palm,
by Grip.finger[] degrees per joint; the thumb joints turn part of the way towards the middle finger's middle joint.
Units: the armature is in cm (the object is scaled 0.01).
"""
import math
import os
import bpy
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(bpy.data.filepath))
FINGER_DEG = (50.0, 55.0, 40.0)   # joints 01, 02, 03 of index/middle/ring/pinky for a closed grip (curl 1)
THUMB_FRACTION = (0.35, 0.5, 0.5)  # thumb joints 01..03: share of the way their segment turns to point at the middle finger's middle joint
HANDLE_RADIUS = 2.6                # cm, the kusarigama handle (0.026 m in build_weapon_blockouts.py)
FINGERS = ("index", "middle", "ring", "pinky")


def head(arm, name):
    return arm.pose.bones[name].head.copy()


def rot_about(arm, pb, point, axis, angle):
    t = Matrix.Translation(point)
    pb.matrix = t @ Matrix.Rotation(angle, 4, axis) @ t.inverted() @ pb.matrix
    bpy.context.view_layer.update()


def palm_frame(arm, side):
    """(flex axis a, finger direction f, palm point c, sign s): rotating about a by s*angle curls the fingers into the palm."""
    h = lambda n: head(arm, n.format(side))
    a = (h("pinky_01_{}") - h("index_01_{}")).normalized()
    f = sum(((h(f"{n}_03_{{}}") - h(f"{n}_01_{{}}")).normalized() for n in FINGERS), Vector()).normalized()
    c = (h("hand_{}") + h("middle_01_{}")) / 2.0
    tip, knuckle = h("index_03_{}"), h("index_01_{}")
    best = None
    for s in (1.0, -1.0):
        moved = knuckle + Matrix.Rotation(s * math.radians(60.0), 3, a) @ (tip - knuckle)
        d = (moved - c).length
        if best is None or d < best[0]:
            best = (d, s)
    return a, f, c, best[1]


def grip(arm, side, curl):
    a, f, c, s = palm_frame(arm, side)
    for n in FINGERS:
        for joint, deg in zip(("01", "02", "03"), FINGER_DEG):
            pb = arm.pose.bones[f"{n}_{joint}_{side}"]
            rot_about(arm, pb, pb.head.copy(), a, s * math.radians(deg) * curl)
    target = head(arm, f"middle_02_{side}")
    for joint, share in zip(("01", "02", "03"), THUMB_FRACTION):
        pb = arm.pose.bones[f"thumb_{joint}_{side}"]
        nxt = arm.pose.bones[f"thumb_{int(joint) + 1:02d}_{side}"].head if joint != "03" else pb.tail
        seg = (nxt - pb.head).normalized() if joint != "03" else (pb.head - arm.pose.bones[f"thumb_02_{side}"].head).normalized()
        want = (target - pb.head).normalized()
        q = seg.rotation_difference(want)
        axis, ang = q.to_axis_angle()
        rot_about(arm, pb, pb.head.copy(), axis, ang * share * curl)
    return a, f, c, s


def duplicate(collection):
    arm0, mesh0 = bpy.data.objects["root"], bpy.data.objects["SKM_Manny_Simple.001"]
    arm, mesh = arm0.copy(), mesh0.copy()
    arm.data, mesh.data = arm0.data.copy(), mesh0.data
    arm.name, mesh.name = "Player_Grip_Kusa", "Player_Grip_Kusa_Mesh"
    arm.animation_data_clear()
    mesh.parent = arm
    for mod in mesh.modifiers:
        if mod.type == "ARMATURE":
            mod.object = arm
    for ob in (arm, mesh):
        collection.objects.link(ob)
    return arm, mesh


def render_preview(arm):
    """GripPreview.png: the right hand round the handle section, seen from the side (hides the original mannequin only while rendering)."""
    sc = bpy.context.scene
    hidden = {n: bpy.data.objects[n].hide_render for n in ("root", "SKM_Manny_Simple.001")}
    old = (sc.render.engine, sc.render.resolution_x, sc.render.resolution_y, sc.render.filepath, sc.camera)
    for n in hidden:
        bpy.data.objects[n].hide_render = True
    sc.render.engine, sc.render.resolution_x, sc.render.resolution_y = "BLENDER_WORKBENCH", 700, 700
    focus = arm.matrix_world @ arm.pose.bones["middle_01_r"].head
    cam = bpy.data.objects.new("GripPreviewCam", bpy.data.cameras.new("GripPreviewCam"))
    sc.collection.objects.link(cam)
    cam.data.lens = 60
    cam.location = focus + Vector((0.3, 0.0, 0.05))
    cam.rotation_euler = (focus - cam.location).to_track_quat("-Z", "Y").to_euler()
    sc.camera = cam
    sc.render.filepath = os.path.join(HERE, "GripPreview.png")
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(cam)
    for n, v in hidden.items():
        bpy.data.objects[n].hide_render = v
    sc.render.engine, sc.render.resolution_x, sc.render.resolution_y, sc.render.filepath, sc.camera = old


def main():
    for old in [c for c in bpy.data.collections if c.name == "Grip preview"]:
        for ob in list(old.objects):
            bpy.data.objects.remove(ob, do_unlink=True)
        bpy.data.collections.remove(old)
    col = bpy.data.collections.new("Grip preview")
    bpy.context.scene.collection.children.link(col)
    arm, mesh = duplicate(col)
    arm.matrix_world = bpy.data.objects["root"].matrix_world
    bpy.context.view_layer.update()
    # Leave the copy at rest pose, then curl the hands.
    for pb in arm.pose.bones:
        pb.rotation_mode = "QUATERNION"
    a, f, c, s = grip(arm, "r", 1.0)
    grip(arm, "l", 0.6)
    # The handle: a cylinder (radius HANDLE_RADIUS cm) along the knuckle line through the middle of the closed fist (the armature is scaled 0.01 in the world).
    world = arm.matrix_world
    centre = (arm.pose.bones["middle_01_r"].head + arm.pose.bones["middle_03_r"].head) / 2.0
    bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=HANDLE_RADIUS * 0.01, depth=0.12, location=world @ centre)
    handle = bpy.context.active_object
    handle.name = "Grip_Handle_Ref"
    handle.rotation_euler = Vector((0, 0, 1)).rotation_difference(world.to_3x3() @ a).to_euler()
    for o in list(handle.users_collection):
        o.objects.unlink(handle)
    col.objects.link(handle)
    # Key the pose so it is an action too.
    for pb in arm.pose.bones:
        if any(k in pb.name for k in ("thumb", "index", "middle", "ring", "pinky")):
            pb.keyframe_insert("rotation_quaternion", frame=1)
    arm.animation_data.action.name = "Grip_Kusa"
    print("GRIP axis", tuple(round(x, 3) for x in a), "sign", s)
    render_preview(arm)
    bpy.ops.wm.save_mainfile()


main()
