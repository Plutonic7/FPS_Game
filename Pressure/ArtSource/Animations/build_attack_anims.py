"""
Builds the first-person attack clips on the UE mannequin and exports them for Unreal.

  blender -b --factory-startup --python Pressure/ArtSource/Animations/build_attack_anims.py [-- A_Name ...]

The punch chain is A_Punch (right jab), A_PunchLeft (left jab), A_PunchOverhead (right, from above).
A_Punch      0.6 s: chamber at the ribs, straight jab, back.
A_YoyoThrow  1.33 s, the "forward pass": hand swings back past the hip palm-back, whips forward and
             lets go at frame 9 (FPressureLoadoutRules::YoyoRelease), waits out front, tugs at
             frame 24 and catches palm-up at frame 29 (YoyoCatch), back to idle.
Both start and end on MM_Idle's first frame, like the inspect clips.
"""
import math
import os
import sys

import bpy
from mathutils import Matrix

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_inspect_anims as rig  # noqa: E402


ONLY = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


def curl_fingers(arm, frame, degrees, side):
    """Closes a hand into a fist: each finger joint turns about the knuckle line."""
    w = arm.matrix_world
    pb = arm.pose.bones
    knuckles = (w @ pb["pinky_01_" + side].head - w @ pb["index_01_" + side].head).normalized()

    def turn(bone, axis_world, deg):
        axis = (w.to_3x3().inverted() @ axis_world).normalized()
        m = pb[bone].matrix.copy()
        pivot = m.to_translation()
        pb[bone].matrix = Matrix.Translation(pivot) @ Matrix.Rotation(math.radians(deg), 4, axis) @ Matrix.Translation(-pivot) @ m
        bpy.context.view_layer.update()

    # Which way is "closed": the one that brings the fingertip toward the wrist.
    reach = lambda: (w @ pb["index_03_" + side].head - w @ pb["hand_" + side].head).length
    before = reach()
    turn("index_01_" + side, knuckles, 40.0)
    sign = 1.0 if reach() < before else -1.0
    turn("index_01_" + side, knuckles, -40.0)
    for finger in ("index", "middle", "ring", "pinky"):
        for joint in (1, 2, 3):
            bone = "{}_0{}_{}".format(finger, joint, side)
            turn(bone, knuckles, sign * degrees)
            pb[bone].keyframe_insert("rotation_quaternion", frame=frame)


def build(name, end, keys, fist_frames=(), side="r", elbow=(0.6, -0.8, -0.2)):
    """keys: (frame, wrist offset or None for idle, wrist twist deg). Offsets are (out, up, forward)
    metres from that arm's shoulder, "out" being away from the body (negative = across it), so the
    same numbers work for either arm. elbow: which way the elbow points, same axes."""
    if ONLY and name not in ONLY:
        return
    mirror = 1.0 if side == "r" else -1.0
    arm, base = rig.load_rig()
    scene = bpy.context.scene
    right, up, forward = rig.frame_axes(arm)
    w = arm.matrix_world
    pb = arm.pose.bones
    for b in pb:
        b.rotation_mode = "QUATERNION"
    chain = tuple(bone + side for bone in ("upperarm_", "lowerarm_", "hand_"))
    shoulder = w @ pb[chain[0]].head
    upper = (w @ pb[chain[1]].head - shoulder).length
    fore = (w @ pb[chain[2]].head - w @ pb[chain[1]].head).length
    pole = (right * mirror * elbow[0] + up * elbow[1] + forward * elbow[2]).normalized()

    rig.key_base(arm, base, 0)
    rig.key_base(arm, base, end)
    for frame, offset, twist in keys:
        scene.frame_set(frame)
        for bone in chain:
            pb[bone].matrix_basis = base[bone]
        bpy.context.view_layer.update()
        if offset:
            r, u, f = offset
            rig.solve_two_bone(arm, side, shoulder + right * mirror * r + up * u + forward * f, pole, upper, fore)
        if twist:
            hand = pb[chain[2]]
            axis = (w.to_3x3().inverted() @ (w @ hand.head - w @ pb[chain[1]].head)).normalized()
            m = hand.matrix.copy()
            pivot = m.to_translation()
            hand.matrix = Matrix.Translation(pivot) @ Matrix.Rotation(math.radians(twist * mirror), 4, axis) @ Matrix.Translation(-pivot) @ m
            bpy.context.view_layer.update()
        for bone in chain:
            pb[bone].keyframe_insert("rotation_quaternion", frame=frame)

    for frame in fist_frames:
        scene.frame_set(frame)
        bpy.context.view_layer.update()
        curl_fingers(arm, frame, 70.0, side)

    action = arm.animation_data.action
    action.name = name
    scene.frame_start, scene.frame_end = 0, end
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=os.path.join(HERE, name + ".fbx"), use_selection=True, object_types={"ARMATURE"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False,
                             bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
                             bake_anim_simplify_factor=0.0, armature_nodetype="NULL",
                             primary_bone_axis="Y", secondary_bone_axis="X")
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, name + ".blend"))
    print("BUILT", name)


JAB = (
    (3, (0.02, -0.22, 0.12), 0.0),
    (7, (-0.14, 0.12, 0.54), -70.0),
    (10, (-0.14, 0.12, 0.53), -70.0),
)
build("A_Punch", 18, JAB, fist_frames=(3, 7, 10))
build("A_PunchLeft", 18, JAB, fist_frames=(3, 7, 10), side="l")
build("A_PunchOverhead", 24, (
    (6, (0.00, 0.36, 0.30), -20.0),    # fist cocked high, still in your view
    (9, (-0.12, 0.30, 0.44), -70.0),   # coming over the top
    (12, (-0.16, -0.04, 0.52), -90.0),  # hammered down in front
    (16, (-0.15, -0.14, 0.46), -90.0),
), fist_frames=(6, 9, 12, 16), elbow=(1.0, 0.1, -0.1))
build("A_YoyoThrow", 40, (
    (4, (0.10, -0.46, -0.20), 60.0),    # wound back past the hip, palm back
    (7, (0.02, -0.40, 0.25), 30.0),     # swinging through
    (9, (-0.08, 0.06, 0.50), -60.0),   # release: arm out in front, palm down
    (22, (-0.08, 0.06, 0.48), -60.0),  # waiting on the string
    (24, (-0.06, 0.07, 0.38), 40.0),   # tug
    (29, (-0.08, 0.05, 0.43), 100.0),  # catch, palm up
    (34, (-0.06, -0.12, 0.30), 80.0),
))

# The Shoto draw, seen on the body in third person (0.5 s at 30 fps = the 0.12 s draw, 0.22 s cut, 0.16 s sheathe):
# the LEFT hand reaches across the belly to the handle on the right hip, pulls the blade out, cuts right-to-left, and sheathes it again.
SHOTO_DRAW = (
    (3, (-0.30, -0.45, -0.10), 0.0),   # the hand closes on the handle at the right hip
    (5, (-0.22, -0.15, 0.30), 0.0),    # the blade comes out across the belly
    (6, (-0.30, 0.15, 0.42), 0.0),     # raised, the cut starts on the right
    (10, (0.25, 0.05, 0.48), 0.0),     # the cut ends out on the left
    (12, (-0.25, -0.40, 0.0), 0.0),    # back across to the hip
    (14, (-0.30, -0.45, -0.10), 0.0),  # the blade is home
)
build("A_ShotoDraw", 15, SHOTO_DRAW, fist_frames=(3, 5, 6, 10, 12, 14), side="l")
