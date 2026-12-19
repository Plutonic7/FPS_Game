"""
Imports the hooded Fordkeeper stand-in meshes (on the existing SK_Mannequin skeleton):
  ArtSource/Characters/Knight/Fordkeeper_Hood/SK_Fordkeeper.fbx    -> /Game/Pressure/Characters/Fordkeeper/SK_Fordkeeper
  ArtSource/Characters/Knight/Fordkeeper_Hood/SK_Fordkeeper_FP.fbx -> /Game/Pressure/Characters/Fordkeeper/SK_Fordkeeper_FP
(built by ArtSource/Characters/Knight/scripts/fordkeeper_game_mesh.py; _FP has no hood, helmet or neck wrap).

The mesh uses the mannequin's own physics asset, so hit shapes and collision stay exactly as they were.
APressureCharacter::BodyMesh (body, and your own legs) and FirstPersonBodyMesh (first-person arms) point
at them. That is set in C++ because Blueprint edits to the inherited mesh components did not survive a
reload.

Logs "FORDKEEPER ..." lines; raises on failure.

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript "-script=<this file>" -unattended -nullrhi
"""
import os

import unreal

SRC_DIR = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Characters", "Knight", "Fordkeeper_Hood")
DEST = "/Game/Pressure/Characters/Fordkeeper"
NAMES = ("SK_Fordkeeper", "SK_Fordkeeper_FP")  # everyone else sees the first; first person uses the second
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MANNY = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"


def import_mesh(NAME):
    opts = unreal.FbxImportUI()
    opts.set_editor_property("import_mesh", True)
    opts.set_editor_property("import_as_skeletal", True)
    opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    opts.set_editor_property("import_animations", False)
    opts.set_editor_property("import_materials", True)
    opts.set_editor_property("import_textures", False)
    opts.set_editor_property("create_physics_asset", False)
    opts.set_editor_property("skeleton", unreal.load_asset(SKELETON))
    mesh_data = opts.get_editor_property("skeletal_mesh_import_data")
    mesh_data.set_editor_property("import_morph_targets", False)
    mesh_data.set_editor_property("update_skeleton_reference_pose", False)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(SRC_DIR, NAME + ".fbx"))
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", NAME)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", opts)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(DEST + "/" + NAME)
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise RuntimeError("Import did not produce a SkeletalMesh (got {})".format(mesh))
    return mesh


def main(NAME):
    # Start clean: reimporting over a bad asset can keep its old bone tree.
    if unreal.EditorAssetLibrary.does_asset_exist(DEST + "/" + NAME):
        unreal.EditorAssetLibrary.delete_asset(DEST + "/" + NAME)
    mesh = import_mesh(NAME)
    manny = unreal.load_asset(MANNY)
    mesh.set_editor_property("physics_asset", manny.get_editor_property("physics_asset"))
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    skel = mesh.get_editor_property("skeleton")
    if skel is None or skel.get_path_name() != unreal.load_asset(SKELETON).get_path_name():
        raise RuntimeError(NAME + " is not on SK_Mannequin (got {})".format(skel))
    probe = unreal.SkeletalMeshComponent()
    probe.set_skeletal_mesh_asset(mesh)
    if probe.get_num_bones() < 88 or probe.get_bone_index("hand_r") < 0:
        raise RuntimeError(NAME + " imported with {} bones: not skinned to the mannequin rig".format(probe.get_num_bones()))
    b = mesh.get_bounds()
    unreal.log_warning("FORDKEEPER imported {} | bones {} | skeleton {} | physics {} | bounds extent {} | materials {}".format(
        mesh.get_path_name(), probe.get_num_bones(), skel.get_name(), mesh.get_editor_property("physics_asset").get_name(),
        b.box_extent, len(mesh.get_editor_property("materials"))))



for n in NAMES:
    main(n)
