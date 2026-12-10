"""
Builds the first-person "inspect" clips on the UE mannequin skeleton and exports them for Unreal.

  blender -b --factory-startup --python Pressure/ArtSource/Animations/build_inspect_anims.py

Needs Mannequin/SKM_Manny_Simple.fbx and Mannequin/MM_Idle.fbx (Scripts/export_mannequin.py).
Writes A_Inspect_LeftHand.fbx / A_Inspect_RightHand.fbx (+ a .blend) next to this script.

Each clip (2.0 s at 30 fps):
  0  idle pose (MM_Idle frame 0, so the head bone - and the camera on it - doesn't jump)
  12 forearm up in front of the chest, back of the wrist toward the eyes (the grapple faces you)
  22 wrist turned palm-down, 36 turned palm-up (shows both sides of the device), 46 back to centre
  60 idle pose again
The arm pose at 12-46 comes from an analytic two-bone solve on the real joint positions (FBX has
no bone tails, so Blender IK aims made-up points); frames 0 and 60 are the idle pose. The head tips
at most ~5 degrees toward the hand.
"""
import math
import os

import bpy
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
MANNY = os.path.join(HERE, "Mannequin", "SKM_Manny_Simple.fbx")
IDLE = os.path.join(HERE, "Mannequin", "MM_Idle.fbx")
FPS = 30
END = 60
HEAD_TILT_DEG = 5.0
TWIST_DEG = 75.0


def load_rig():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.fps = FPS
    bpy.ops.import_scene.fbx(filepath=IDLE, use_anim=True, ignore_leaf_bones=False, automatic_bone_orientation=False)
    arm = next(o for o in scene.objects if o.type == "ARMATURE")
    idle_action = arm.animation_data.action if arm.animation_data else None
    # Freeze MM_Idle's first frame as the base pose, then drop the idle action.
    scene.frame_set(0 if idle_action is None else int(idle_action.frame_range[0]))
    base = {pb.name: pb.matrix_basis.copy() for pb in arm.pose.bones}
    if arm.animation_data:
        arm.animation_data.action = None
    for pb in arm.pose.bones:
        pb.matrix_basis = base[pb.name]
    bpy.context.view_layer.update()
    for o in [o for o in scene.objects if o is not arm and o.type == "MESH"]:
        bpy.data.objects.remove(o)
    return arm, base


def frame_axes(arm):
    """Character axes in world space, measured from the rig (robust to how the FBX was oriented)."""
    pb = arm.pose.bones
    w = arm.matrix_world
    up = Vector((0, 0, 1))
    # Toes always point forward (the head bone points up, so it can't tell front from back).
    forward = (w @ pb["ball_l"].head) - (w @ pb["foot_l"].head)
    forward.z = 0.0
    forward.normalize()
    right = forward.cross(up).normalized()  # character's right
    return right, up, forward


def key_base(arm, base, frame):
    for pb in arm.pose.bones:
        pb.matrix_basis = base[pb.name]
        pb.keyframe_insert("location", frame=frame)
        pb.keyframe_insert("rotation_quaternion", frame=frame)
        pb.keyframe_insert("scale", frame=frame)




def aim_bone(arm, bone_name, child_name, target_world):
    """Rotates bone_name about its head so its child's head points at target_world (FK, real joints)."""
    w = arm.matrix_world
    pb = arm.pose.bones[bone_name]
    pivot_w = w @ pb.head
    cur = (w @ arm.pose.bones[child_name].head) - pivot_w
    want = target_world - pivot_w
    q_world = cur.rotation_difference(want)
    w3 = w.to_3x3().normalized()
    q_arm = (w3.inverted() @ q_world.to_matrix() @ w3).to_4x4()
    m = pb.matrix.copy()
    pivot = m.to_translation()
    pb.matrix = Matrix.Translation(pivot) @ q_arm @ Matrix.Translation(-pivot) @ m
    bpy.context.view_layer.update()


def solve_two_bone(arm, s, wrist_target, pole_dir, upper_len, fore_len):
    """Analytic two-bone IK: places the elbow in the plane of shoulder, target and pole direction."""
    w = arm.matrix_world
    shoulder = w @ arm.pose.bones["upperarm_" + s].head
    to_t = wrist_target - shoulder
    d = min(to_t.length, (upper_len + fore_len) * 0.999)
    direction = to_t.normalized()
    a = (upper_len ** 2 - fore_len ** 2 + d ** 2) / (2 * d)
    h = math.sqrt(max(0.0, upper_len ** 2 - a ** 2))
    perp = (pole_dir - direction * pole_dir.dot(direction)).normalized()
    elbow = shoulder + direction * a + perp * h
    aim_bone(arm, "upperarm_" + s, "lowerarm_" + s, elbow)
    aim_bone(arm, "lowerarm_" + s, "hand_" + s, shoulder + direction * d)


def build_clip(side):
    arm, base = load_rig()
    scene = bpy.context.scene
    s = "l" if side == "Left" else "r"
    sign = -1.0 if side == "Left" else 1.0  # character's left is -right
    right, up, forward = frame_axes(arm)
    w = arm.matrix_world
    pb = arm.pose.bones
    for b in arm.pose.bones:
        b.rotation_mode = "QUATERNION"

    chest = w @ pb["spine_05"].head
    shoulder = w @ pb["upperarm_" + s].head
    elbow_idle = w @ pb["lowerarm_" + s].head
    hand_idle = w @ pb["hand_" + s].head
    # Real joint positions only: FBX stores no bone tails, Blender invents them.
    upper_len = (elbow_idle - shoulder).length
    fore_len = (hand_idle - elbow_idle).length

    # Wrist target: in front of the chest, a little toward the middle, between chest and chin height.
    show = chest + forward * 0.32 + up * 0.08 - right * sign * 0.06
    # Elbow hangs down and out to the side.
    pole_dir = (right * sign * 0.6 - up * 0.8).normalized()

    key_base(arm, base, 0)
    key_base(arm, base, END)
    for f, lift in ((12, 0.0), (46, 0.01)):
        scene.frame_set(f)
        for name in ("upperarm_" + s, "lowerarm_" + s):
            pb[name].matrix_basis = base[name]
        bpy.context.view_layer.update()
        solve_two_bone(arm, s, show + up * lift, pole_dir, upper_len, fore_len)
        for name in ("upperarm_" + s, "lowerarm_" + s):
            pb[name].keyframe_insert("rotation_quaternion", frame=f)

    # Wrist turn: rotate the hand about the forearm axis (local Y of an FBX bone runs head -> tail
    # only with automatic orientation, so compute the axis in world space and convert).
    hand = pb["hand_" + s]
    for f, deg in ((0, 0.0), (12, 0.0), (22, -TWIST_DEG), (36, TWIST_DEG), (46, 0.0), (END, 0.0)):
        scene.frame_set(f)
        bpy.context.view_layer.update()
        hand.matrix_basis = base[hand.name]
        bpy.context.view_layer.update()
        if deg:
            fore = pb["lowerarm_" + s]
            axis_world = (w @ hand.head - w @ fore.head).normalized()  # real joints: elbow -> wrist
            axis_arm = (w.to_3x3().inverted() @ axis_world).normalized()
            m = hand.matrix.copy()  # armature space
            rot = Matrix.Rotation(math.radians(deg), 4, axis_arm)
            pivot = m.to_translation()
            hand.matrix = Matrix.Translation(pivot) @ rot @ Matrix.Translation(-pivot) @ m
            bpy.context.view_layer.update()
        hand.keyframe_insert("rotation_quaternion", frame=f)

    # Head: a small nod toward the hand, at most HEAD_TILT_DEG.
    head = pb["head"]
    for f, k in ((0, 0.0), (12, 1.0), (46, 1.0), (END, 0.0)):
        scene.frame_set(f)
        head.matrix_basis = base[head.name]
        bpy.context.view_layer.update()
        if k:
            axis_arm = (w.to_3x3().inverted() @ (right + forward * 0.0)).normalized()
            pivot = head.matrix.to_translation()
            yaw_axis = (w.to_3x3().inverted() @ up).normalized()
            rot = (Matrix.Rotation(math.radians(HEAD_TILT_DEG * 0.8 * k), 4, axis_arm)
                   @ Matrix.Rotation(math.radians(-sign * HEAD_TILT_DEG * 0.5 * k), 4, yaw_axis))
            head.matrix = Matrix.Translation(pivot) @ rot @ Matrix.Translation(-pivot) @ head.matrix
            bpy.context.view_layer.update()
        head.keyframe_insert("rotation_quaternion", frame=f)

    action = arm.animation_data.action
    action.name = "A_Inspect_{}Hand".format(side)
    for fc in getattr(action, "fcurves", []):
        for kp in fc.keyframe_points:
            kp.interpolation = "BEZIER"
    scene.frame_start, scene.frame_end = 0, END

    out = os.path.join(HERE, action.name + ".fbx")
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=out, use_selection=True, object_types={"ARMATURE"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False,
                             bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
                             bake_anim_simplify_factor=0.0, armature_nodetype="NULL",
                             primary_bone_axis="Y", secondary_bone_axis="X")
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, action.name + ".blend"))
    print("BUILT", action.name, out)


if __name__ == "__main__":  # build_attack_anims.py reuses the helpers above
    build_clip("Left")
    build_clip("Right")
