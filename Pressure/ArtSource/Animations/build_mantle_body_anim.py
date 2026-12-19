"""
Builds the whole-body mantle other players see (and you in the debug third person): the upper body is
the first-person mantle exactly (A_Mantle_FP: reach, plant, push), the legs are the vault from the
GASP mantle (A_Mantle: knees up and over), so both views show the same arms.

  blender -b --factory-startup --python Pressure/ArtSource/Animations/build_mantle_body_anim.py

Needs A_Mantle_FP.blend (build_mantle_fp_anim.py) and Source/A_Mantle.fbx (exported from Unreal by
Scripts/export_anim_fbx.py: the GASP source is not on disk). Writes A_Mantle_Body.fbx (+ a .blend).

A_Mantle is a running vault with its travel baked into the pelvis (it runs ~11 m and climbs ~1 m),
which pulled the body out of the capsule in game. Only its leg ROTATIONS over the vault are used
(source frames VAULT_START..VAULT_END mapped onto clip frames 0..LEGS_FULL_UNTIL); the pelvis stays
where the idle pose has it (the capsule does the climbing) and takes PELVIS_TILT of the vault's tilt.
After LEGS_FULL_UNTIL the legs blend back to idle by the last frame, like the arms.
"""
import os

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
FP_BLEND = os.path.join(HERE, "A_Mantle_FP.blend")
SOURCE = os.path.join(HERE, "Source", "A_Mantle.fbx")
NAME = "A_Mantle_Body"

VAULT_START = 13.0     # source frame: last run step, about to jump
VAULT_END = 29.0       # source frame: standing on top
LEGS_FULL_UNTIL = 13   # clip frame the vault ends on; then the legs blend back to idle
PELVIS_TILT = 0.5      # share of the vault's pelvis rotation (the upper body is the first-person clip)
LEGS = ("thigh_", "calf_", "foot_", "ball_")
EASE_IN = 3            # clip frames over which the legs blend in from idle


def main():
    bpy.ops.wm.open_mainfile(filepath=FP_BLEND)
    scene = bpy.context.scene
    dst = next(o for o in scene.objects if o.type == "ARMATURE")
    end = int(scene.frame_end)
    bpy.ops.import_scene.fbx(filepath=SOURCE, use_anim=True, ignore_leaf_bones=False, automatic_bone_orientation=False)
    src = next(o for o in scene.objects if o.type == "ARMATURE" and o is not dst)

    # Work on a copy, so A_Mantle_FP itself is untouched.
    action = dst.animation_data.action.copy()
    action.name = NAME
    action.use_fake_user = True
    dst.animation_data.action = action

    scene.frame_set(0)
    base = {pb.name: pb.matrix_basis.copy() for pb in dst.pose.bones}
    legs = [pb for pb in dst.pose.bones if pb.name.startswith(LEGS)]
    pelvis = dst.pose.bones["pelvis"]

    for f in range(0, end + 1):
        k = 1.0 if f <= LEGS_FULL_UNTIL else max(0.0, 1.0 - (f - LEGS_FULL_UNTIL) / float(end - LEGS_FULL_UNTIL))
        k *= min(1.0, f / float(EASE_IN))  # ease in from whatever the legs were doing (no pop into a stride)
        s = VAULT_START + (VAULT_END - VAULT_START) * min(f, LEGS_FULL_UNTIL) / float(LEGS_FULL_UNTIL)
        scene.frame_set(int(s), subframe=s - int(s))
        sampled = {pb.name: src.pose.bones[pb.name].matrix_basis.to_quaternion() for pb in legs + [pelvis]}
        for pb in legs:
            pb.rotation_mode = "QUATERNION"
            pb.rotation_quaternion = base[pb.name].to_quaternion().slerp(sampled[pb.name], k)
            pb.keyframe_insert("rotation_quaternion", frame=f)
        pelvis.rotation_mode = "QUATERNION"
        pelvis.rotation_quaternion = base["pelvis"].to_quaternion().slerp(sampled["pelvis"], k * PELVIS_TILT)
        pelvis.location = base["pelvis"].to_translation()
        pelvis.keyframe_insert("rotation_quaternion", frame=f)
        pelvis.keyframe_insert("location", frame=f)

    # The source armature only lent its pose.
    for o in [src] + list(src.children_recursive):
        bpy.data.objects.remove(o)
    for a in [a for a in bpy.data.actions if a is not action and a.name != "A_Mantle_FP"]:
        bpy.data.actions.remove(a)

    out = os.path.join(HERE, NAME + ".fbx")
    bpy.ops.object.select_all(action="DESELECT")
    dst.select_set(True)
    bpy.context.view_layer.objects.active = dst
    bpy.ops.export_scene.fbx(filepath=out, use_selection=True, object_types={"ARMATURE"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False,
                             bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
                             bake_anim_simplify_factor=0.0, armature_nodetype="NULL",
                             primary_bone_axis="Y", secondary_bone_axis="X")
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, NAME + ".blend"))
    print("BUILT", NAME, out)


main()
