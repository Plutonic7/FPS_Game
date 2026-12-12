"""
Imports the rough weapon blockouts (ArtSource/Weapons/<Name>/SM_<Name>_Rough.fbx, from build_weapon_blockouts.py) into
/Game/Pressure/Arsenal/<Name>/SM_<Name>_Rough with the gunmetal / orange weapon materials. The game shows them in your hand
(and on other players) in place of the placeholder cubes. The Grapple uses its existing SM_Grapple_L1.

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import os

import unreal

ART = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Weapons")
DEST_ROOT = "/Game/Pressure/Arsenal"
NAMES = ("Saw", "HandCannon", "Shotgun", "SuperShotgun", "Nailgun", "RocketArm", "Railcannon", "Knives", "ChainWhip",
         "FlameArm", "Axe", "Coin", "Greatsword", "Shoto", "LeftHand")

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary


def import_mesh(fbx, dest, name):
    opts = unreal.FbxImportUI()
    opts.set_editor_property("import_mesh", True)
    opts.set_editor_property("import_as_skeletal", False)
    opts.set_editor_property("import_materials", False)
    opts.set_editor_property("import_textures", False)
    opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    data = opts.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx)
    task.set_editor_property("destination_path", dest)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", opts)
    asset_tools.import_asset_tasks([task])
    mesh = unreal.load_asset(dest + "/" + name)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError("Import of {} did not produce a StaticMesh (got {})".format(fbx, mesh))
    return mesh


def main():
    body = unreal.load_asset("/Game/Pressure/Weapons/Materials/MI_Weapon_Body")
    trim = unreal.load_asset("/Game/Pressure/Weapons/Materials/MI_Weapon_Trim")
    by_slot = {"body": body, "trim": trim}
    only = {s for s in os.environ.get("PRESSURE_BLOCKOUT_ONLY", "").split(",") if s}
    for item in NAMES:
        if only and item not in only:
            continue
        name = "SM_{}_Rough".format(item)
        mesh = import_mesh(os.path.join(ART, item, name + ".fbx"), "{}/{}".format(DEST_ROOT, item), name)
        for i, slot in enumerate(mesh.get_editor_property("static_materials")):
            key = str(slot.get_editor_property("material_slot_name")).lower()
            mesh.set_material(i, by_slot[next(k for k in by_slot if key.startswith(k))])
        eal.save_loaded_asset(mesh)
        unreal.log_warning("BLOCKOUT imported {}/{}/{}".format(DEST_ROOT, item, name))


main()
