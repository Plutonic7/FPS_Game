"""Checks the exported inspect clips. Run inside Blender:
  blender -b --factory-startup --python Pressure/ArtSource/Animations/tests/check_inspect_anims.py
Exits 0 when every check passes.
"""
import math
import os
import sys

import bpy

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
IDLE = os.path.join(ROOT, "Mannequin", "MM_Idle.fbx")
CLIPS = {"Left": "A_Inspect_LeftHand", "Right": "A_Inspect_RightHand"}
WATCH = ("pelvis", "spine_05", "neck_01", "head", "upperarm_l", "lowerarm_l", "hand_l", "upperarm_r", "lowerarm_r", "hand_r")


def load(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.render.fps = 30
    bpy.ops.import_scene.fbx(filepath=path, use_anim=True, ignore_leaf_bones=False, automatic_bone_orientation=False)
    arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
    return arm


def pose_at(arm, frame):
    bpy.context.scene.frame_set(frame)
    bpy.context.view_layer.update()
    w = arm.matrix_world
    return {b: (w @ arm.pose.bones[b].matrix) for b in WATCH if b in arm.pose.bones}


def angle_between(m1, m2):
    return math.degrees(m1.to_quaternion().rotation_difference(m2.to_quaternion()).angle)


def main():
    errors = []
    idle_arm = load(IDLE)
    a = idle_arm.animation_data.action
    idle = pose_at(idle_arm, int(a.frame_range[0]))
    for side, name in CLIPS.items():
        path = os.path.join(ROOT, name + ".fbx")
        if not os.path.isfile(path):
            errors.append("{}: missing {}".format(name, path))
            continue
        arm = load(path)
        act = arm.animation_data.action if arm.animation_data else None
        if act is None:
            errors.append(name + ": no action")
            continue
        f0, f1 = int(act.frame_range[0]), int(act.frame_range[1])
        seconds = (f1 - f0) / 30.0
        if not 1.8 <= seconds <= 2.4:
            errors.append("{}: length {:.2f} s not in 1.8-2.4".format(name, seconds))
        first, last = pose_at(arm, f0), pose_at(arm, f1)
        for b in WATCH:
            for label, pose in (("first", first), ("last", last)):
                d_rot = angle_between(pose[b], idle[b])
                d_loc = (pose[b].to_translation() - idle[b].to_translation()).length
                if d_rot > 0.5 or d_loc > 0.005:
                    errors.append("{}: {} frame {} differs from idle ({:.2f} deg, {:.3f} m)".format(name, label, b, d_rot, d_loc))
        s = "l" if side == "Left" else "r"
        mid = pose_at(arm, f0 + (f1 - f0) // 3)
        rise = mid["hand_" + s].to_translation().z - first["hand_" + s].to_translation().z
        if rise < 0.25:
            errors.append("{}: hand only rises {:.3f} m (< 0.25)".format(name, rise))
        # The hand must come up IN FRONT of the chest, between chest and chin height (not over the
        # head or behind it). Forward comes from the toes (ball - foot), which always point forward.
        w = arm.matrix_world
        bpy.context.scene.frame_set(f0)
        fwd = (w @ arm.pose.bones["ball_l"].head) - (w @ arm.pose.bones["foot_l"].head)
        fwd.z = 0.0
        fwd.normalize()
        hand = mid["hand_" + s].to_translation()
        chest = mid["spine_05"].to_translation()
        head_z = mid["head"].to_translation().z
        ahead = (hand - chest).dot(fwd)
        if ahead < 0.2:
            errors.append("{}: hand is {:.2f} m in front of the chest (< 0.2: behind or too close)".format(name, ahead))
        if not chest.z - 0.05 <= hand.z <= head_z - 0.05:
            errors.append("{}: hand height {:.2f} m not between chest {:.2f} and chin {:.2f}".format(name, hand.z, chest.z - 0.05, head_z - 0.05))
        head_max = max(angle_between(pose_at(arm, f)["head"], first["head"]) for f in range(f0, f1 + 1, 3))
        if head_max > 5.5:
            errors.append("{}: head turns {:.1f} deg (> 5.5)".format(name, head_max))
        print("{}: {:.2f} s, hand rise {:.3f} m, head max {:.1f} deg".format(name, seconds, rise, head_max))
    for e in errors:
        print("FAIL", e)
    print("RESULT", "PASS" if not errors else "FAIL")
    sys.exit(1 if errors else 0)


main()
