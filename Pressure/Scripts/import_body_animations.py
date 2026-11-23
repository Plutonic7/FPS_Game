"""
Imports the body animations other players see into /Game/Pressure/Animations, under the names
APressureCharacter loads (A_Slide, A_CrouchIdle, A_CrouchWalkFwd, A_Mantle).

The source FBX files come from the free Fab pack of Epic's Game Animation Sample (GASP) clips,
already retargeted to the UE5 Manny skeleton. The chosen clips are extracted from the pack's zip
and renamed to their target names (see projects/pressure in the vault for the exact source clips):

  A_Slide.fbx          Animations/Slide/M_Neutral_Slide_FootOut_Loop
  A_CrouchIdle.fbx     Animations/Idle/M_Neutral_Crouch_Idle_Loop
  A_CrouchWalkFwd.fbx  Animations/Crouch/M_Neutral_Crouch_Loop_F
  A_Mantle.fbx         Animations/Traversal/Mantle/M_Neutral_Traversal_Mantle_1_0_run_F_Lfoot

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript "-script=<this file> <folder>" -unattended -nullrhi
"""
import os
import sys
import unreal

DEFAULT_SOURCE = r"C:\Projects\FPS_Game\ExternalAssets\GASP_Manny\selected"
DEST = "/Game/Pressure/Animations"
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"


def import_fbx(path, name, skeleton):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", False)
    ui.set_editor_property("import_animations", True)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    ui.set_editor_property("skeleton", skeleton)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", ui)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    asset_path = "{}/{}".format(DEST, name)
    anim = unreal.load_asset(asset_path)
    if not isinstance(anim, unreal.AnimSequence):
        raise RuntimeError("Import of {} did not produce an AnimSequence (got {})".format(path, anim))
    # Play in place: the movement component moves the character, not the animation's root.
    anim.set_editor_property("force_root_lock", True)
    unreal.EditorAssetLibrary.save_asset(asset_path)
    unreal.log_warning("ANIM imported {} ({:.2f} s)".format(asset_path, anim.get_play_length()))


def main():
    args = [a for a in sys.argv[1:] if a.strip()]
    source = args[0] if args else DEFAULT_SOURCE
    files = sorted(f for f in os.listdir(source) if f.lower().endswith(".fbx") and f.startswith("A_"))
    if not files:
        raise RuntimeError("No A_*.fbx files in " + source)

    # The legacy FBX importer honours FbxImportUI (Interchange would ignore these options).
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX false")
    skeleton = unreal.load_asset(SKELETON)
    for f in files:
        import_fbx(os.path.join(source, f), os.path.splitext(f)[0], skeleton)


main()
