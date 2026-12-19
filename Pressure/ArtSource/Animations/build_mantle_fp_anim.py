"""
Builds the first-person mantle clip on the UE mannequin skeleton and exports it for Unreal.

  blender -b --factory-startup --python Pressure/ArtSource/Animations/build_mantle_fp_anim.py

Needs Mannequin/SKM_Manny_Simple.fbx and Mannequin/MM_Idle.fbx (Scripts/export_mannequin.py).
Writes A_Mantle_FP.fbx (+ a .blend) next to this script.

The game's mantle is a 0.35 s climb (UPressureMovementComponent::MantleDuration) plus a 0.3 s
recovery (APressureCharacter::MantleAnimRecoveryTime); the clip is play-rate scaled to that total,
so it is authored at 20 frames (0.67 s at 30 fps). The capsule does the rising, so in body space
the hands land almost at once (the capsule is already rising) and push DOWN, out of view, as you climb:
  0  idle pose (MM_Idle frame 0, so the head bone - and the camera on it - starts where it was)
  2  both hands thrown up and forward into view, reaching for the ledge (near eye level)
  4  palms planted on the ledge in front of the chest, at the bottom of the first-person view
  8  climbing: hands pushing down past the waist, out of view, elbows bent back; the head dips ~6 degrees
  11 push-off: arms nearly straight down at your sides
  20 idle pose again
The camera rides on the head bone, so the head only nods (at most HEAD_DIP_DEG) and the spine
leans at most SPINE_LEAN_DEG.
"""
import math
import os
import sys

import bpy
from mathutils import Matrix, Quaternion

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from build_inspect_anims import load_rig, frame_axes, key_base, solve_two_bone  # noqa: E402

FPS = 30
END = 20
HEAD_DIP_DEG = 6.0
SPINE_LEAN_DEG = 5.0
OPEN_HAND = 0.8     # 0 = idle finger curl, 1 = the reference pose's straight fingers
FINGERS = ("thumb_", "index_", "middle_", "ring_", "pinky_")

# Wrist targets relative to the chest (spine_05): (forward, up, out to the side), metres.
# Pole: elbow direction as (out to the side, up, forward).
# tilt: fingers below horizontal, degrees. flat: 1 = palm fully turned down, 0 = the arm solve's own wrist.
POSES = {
    2:  dict(wrist=(0.45, 0.24, 0.21), pole=(0.8, -0.3, 0.0), tilt=-10.0, flat=0.8),  # reach
    4:  dict(wrist=(0.48, 0.11, 0.21), pole=(0.8, -0.5, -0.1), tilt=10.0, flat=1.0),  # plant
    8:  dict(wrist=(0.30, -0.30, 0.23), pole=(0.5, 0.2, -0.8), tilt=15.0, flat=1.0),  # push at the hips
    11: dict(wrist=(0.08, -0.56, 0.22), pole=(0.6, 0.0, -0.7), tilt=30.0, flat=0.5),  # push-off, arms nearly straight
}


def orient_hand(arm, s, fingers_dir, thumb_dir, weight):
    """Turns hand_<s> about the wrist so its fingers point along fingers_dir and its thumb side
    faces thumb_dir (world), blended by weight. Directions come from the real finger joints."""
    w = arm.matrix_world
    pb = arm.pose.bones
    hand = pb["hand_" + s]
    wrist = w @ hand.head
    d = ((w @ pb["middle_01_" + s].head) - wrist).normalized()
    t = (w @ pb["thumb_01_" + s].head) - wrist
    t = (t - d * t.dot(d)).normalized()
    D = fingers_dir.normalized()
    T = (thumb_dir - D * thumb_dir.dot(D)).normalized()
    cur = Matrix((d, t, d.cross(t))).transposed()
    want = Matrix((D, T, D.cross(T))).transposed()
    q = (want @ cur.transposed()).to_quaternion()
    q = Quaternion().slerp(q, weight)
    w3 = w.to_3x3().normalized()
    r = (w3.inverted() @ q.to_matrix() @ w3).to_4x4()
    pivot = hand.matrix.to_translation()
    hand.matrix = Matrix.Translation(pivot) @ r @ Matrix.Translation(-pivot) @ hand.matrix
    bpy.context.view_layer.update()


def rotate_about(arm, pb, axis_world, deg, pivot_arm=None):
    w = arm.matrix_world
    axis_arm = (w.to_3x3().inverted() @ axis_world).normalized()
    pivot = pb.matrix.to_translation() if pivot_arm is None else pivot_arm
    pb.matrix = Matrix.Translation(pivot) @ Matrix.Rotation(math.radians(deg), 4, axis_arm) @ Matrix.Translation(-pivot) @ pb.matrix
    bpy.context.view_layer.update()


def build():
    arm, base = load_rig()
    scene = bpy.context.scene
    right, up, forward = frame_axes(arm)
    w = arm.matrix_world
    pb = arm.pose.bones
    for b in pb:
        b.rotation_mode = "QUATERNION"

    chest = w @ pb["spine_05"].head
    lengths = {}
    for s in ("l", "r"):
        shoulder = w @ pb["upperarm_" + s].head
        elbow = w @ pb["lowerarm_" + s].head
        hand = w @ pb["hand_" + s].head
        lengths[s] = ((elbow - shoulder).length, (hand - elbow).length)

    key_base(arm, base, 0)
    key_base(arm, base, END)

    # Spine lean and head dip first: the arms are solved on top of them, frame by frame.
    lean = {0: 0.0, 2: 0.2, 4: 0.6, 8: 1.0, 11: 0.7, END: 0.0}
    dip = {0: 0.0, 2: 0.0, 4: 0.5, 8: 1.0, 11: 0.6, END: 0.0}
    for f in sorted(lean):
        scene.frame_set(f)
        for name in ("spine_03", "head"):
            pb[name].matrix_basis = base[name]
        bpy.context.view_layer.update()
        if lean[f]:
            rotate_about(arm, pb["spine_03"], right, SPINE_LEAN_DEG * lean[f])
        if dip[f]:
            rotate_about(arm, pb["head"], right, HEAD_DIP_DEG * dip[f])
        pb["spine_03"].keyframe_insert("rotation_quaternion", frame=f)
        pb["head"].keyframe_insert("rotation_quaternion", frame=f)

    for f, pose in POSES.items():
        scene.frame_set(f)
        bpy.context.view_layer.update()
        chest = w @ pb["spine_05"].head
        for s, sign in (("l", -1.0), ("r", 1.0)):
            for name in ("upperarm_" + s, "lowerarm_" + s, "hand_" + s):
                pb[name].matrix_basis = base[name]
            bpy.context.view_layer.update()
            fwd, upd, out = pose["wrist"]
            target = chest + forward * fwd + up * upd + right * sign * out
            po, pu, pf = pose["pole"]
            pole = (right * sign * po + up * pu + forward * pf).normalized()
            solve_two_bone(arm, s, target, pole, *lengths[s])
            # Palm flat on the ledge: fingers forward (tilted down by "tilt"), thumb toward the middle.
            tilt = math.radians(pose["tilt"])
            orient_hand(arm, s, forward * math.cos(tilt) - up * math.sin(tilt), -right * sign, pose["flat"])
            for name in ("upperarm_" + s, "lowerarm_" + s, "hand_" + s):
                pb[name].keyframe_insert("rotation_quaternion", frame=f)

    # Open hands for the plant: the idle pose curls the fingers, so blend them toward the
    # mannequin's straight reference pose while the hands reach, land and push.
    fingers = [b for b in pb if b.name.startswith(FINGERS)]
    for f, k in ((0, 0.0), (2, OPEN_HAND), (8, OPEN_HAND), (11, 0.0), (END, 0.0)):
        for b in fingers:
            b.rotation_quaternion = base[b.name].to_quaternion().slerp(Matrix.Identity(3).to_quaternion(), k)
            b.keyframe_insert("rotation_quaternion", frame=f)

    action = arm.animation_data.action
    action.name = "A_Mantle_FP"
    action.use_fake_user = True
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


if __name__ == "__main__":
    build()
