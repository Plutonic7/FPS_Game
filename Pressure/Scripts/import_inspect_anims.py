"""
Imports the Blender-built inspect clips onto the UE mannequin skeleton:
  Pressure/ArtSource/Animations/A_Inspect_LeftHand.fbx  -> /Game/Pressure/Animations/A_Inspect_LeftHand
  Pressure/ArtSource/Animations/A_Inspect_RightHand.fbx -> /Game/Pressure/Animations/A_Inspect_RightHand

Then checks, in Unreal, that each clip's head / spine bones on the first and last frames match
MM_Idle's first frame (the camera rides the head bone, so a mismatch would make the view jump).
Logs "INSPECT OK" or "INSPECT FAIL" lines; raises on failure.

Run:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import os

import unreal

SRC = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Animations")
DEST = "/Game/Pressure/Animations"
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
IDLE = "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"
CLIPS = ("A_Inspect_LeftHand", "A_Inspect_RightHand")
CHECK_BONES = ("pelvis", "spine_05", "neck_01", "head")
MAX_CM = 0.5
MAX_DEG = 0.5


def import_clip(name, skeleton):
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
    task.set_editor_property("filename", os.path.join(SRC, name + ".fbx"))
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", opts)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    seq = unreal.load_asset(DEST + "/" + name)
    if not isinstance(seq, unreal.AnimSequence):
        raise RuntimeError("Import of {} did not produce an AnimSequence (got {})".format(name, seq))
    return seq


def bone_pose(seq, bone, frame):
    return unreal.AnimationLibrary.get_bone_pose_for_frame(seq, bone, frame, False)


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
        length = seq.get_play_length()
        unreal.log_warning("INSPECT imported {} ({:.2f} s, {} frames)".format(name, length, frames))
        for bone in CHECK_BONES:
            ref = bone_pose(idle, bone, 0)
            for frame in (0, frames - 1):
                dist, deg = compare(bone_pose(seq, bone, frame), ref)
                line = "{} {} frame {}: {:.2f} cm, {:.2f} deg vs idle".format(name, bone, frame, dist, deg)
                if dist > MAX_CM or deg > MAX_DEG:
                    failures.append(line)
                    unreal.log_error("INSPECT FAIL " + line)
                else:
                    unreal.log_warning("INSPECT OK " + line)
    if failures:
        raise RuntimeError("{} inspect pose checks failed".format(len(failures)))


main()
