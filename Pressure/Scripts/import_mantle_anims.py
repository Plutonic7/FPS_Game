"""
Imports the Blender-built mantle clips onto the UE mannequin skeleton:
  Pressure/ArtSource/Animations/A_Mantle_FP.fbx   -> /Game/Pressure/Animations/A_Mantle_FP   (your first-person arms)
  Pressure/ArtSource/Animations/A_Mantle_Body.fbx -> /Game/Pressure/Animations/A_Mantle_Body (the body others see)
(built by ArtSource/Animations/build_mantle_fp_anim.py and build_mantle_body_anim.py).

Then checks, in Unreal, that each clip's pelvis / spine / head bones on the first and last frames match
MM_Idle's first frame (the arms return to the normal pose after the clip, so a mismatch would pop).
Logs "MANTLE_FP OK" or "MANTLE_FP FAIL" lines; raises on failure.

Run:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import os

import unreal

SRC = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Animations")
DEST = "/Game/Pressure/Animations"
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
IDLE = "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"
CLIPS = ("A_Mantle_FP", "A_Mantle_Body")
CHECK_BONES = ("pelvis", "spine_05", "neck_01", "head")
MAX_CM = 0.5
MAX_DEG = 0.5


def import_clip(NAME, skeleton):
    opts = unreal.FbxImportUI()
    opts.set_editor_property("import_mesh", False)
    opts.set_editor_property("import_animations", True)
    opts.set_editor_property("import_materials", False)
    opts.set_editor_property("import_textures", False)
    opts.set_editor_property("skeleton", skeleton)
    opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    anim = opts.get_editor_property("anim_sequence_import_data")
    anim.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    anim.set_editor_property("import_bone_tracks", True)
    anim.set_editor_property("remove_redundant_keys", False)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(SRC, NAME + ".fbx"))
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", NAME)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", opts)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    seq = unreal.load_asset(DEST + "/" + NAME)
    if not isinstance(seq, unreal.AnimSequence):
        raise RuntimeError("Import of {} did not produce an AnimSequence (got {})".format(NAME, seq))
    return seq


def compare(a, b):
    dist = (a.translation - b.translation).length()
    qa, qb = a.rotation, b.rotation
    dot = abs(qa.x * qb.x + qa.y * qb.y + qa.z * qb.z + qa.w * qb.w)
    deg = 2.0 * unreal.MathLibrary.radians_to_degrees(unreal.MathLibrary.acos(min(1.0, dot)))
    return dist, deg


def main():
    skeleton = unreal.load_asset(SKELETON)
    idle = unreal.load_asset(IDLE)
    failures = []
    for name in CLIPS:
        seq = import_clip(name, skeleton)
        frames = unreal.AnimationLibrary.get_num_frames(seq)
        unreal.log_warning("MANTLE_FP imported {} ({:.3f} s, {} frames)".format(name, seq.get_play_length(), frames))
        for bone in CHECK_BONES:
            ref = unreal.AnimationLibrary.get_bone_pose_for_frame(idle, bone, 0, False)
            for frame in (0, frames):  # get_num_frames counts intervals: the last key is at index frames
                dist, deg = compare(unreal.AnimationLibrary.get_bone_pose_for_frame(seq, bone, frame, False), ref)
                line = "{} {} frame {}: {:.2f} cm, {:.2f} deg vs idle".format(name, bone, frame, dist, deg)
                if dist > MAX_CM or deg > MAX_DEG:
                    failures.append(line)
                    unreal.log_error("MANTLE_FP FAIL " + line)
                else:
                    unreal.log_warning("MANTLE_FP OK " + line)
    if failures:
        raise RuntimeError("{} mantle pose checks failed".format(len(failures)))


main()
