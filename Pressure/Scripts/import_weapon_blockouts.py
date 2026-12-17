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
NAMES = ("AssaultRifle", "HandCannon", "Shotgun", "SuperShotgun", "Nailgun", "RocketArm", "Railcannon", "Knives", "ChainWhip",
         "FlameArm", "Axe", "Coin", "Greatsword", "Shoto", "ShotoSheath", "LeftHand", "KusaHandle", "KusaSickle", "KusaBall", "KusaLink", "KusaLinkGold",
         "LightningGun", "GrenadeLauncher", "StakeGun", "ReactorOrb", "TrickCleaver",
         "GrenadeShell", "Stake", "ReactorCore", "TrickCleaverLong")

PARENT = {"KusaHandle": "ChainWhip", "KusaSickle": "ChainWhip", "KusaBall": "ChainWhip", "KusaLink": "ChainWhip", "KusaLinkGold": "ChainWhip",
          "ShotoSheath": "Shoto", "LeftHand": "Shoto", "GrenadeShell": "GrenadeLauncher", "Stake": "StakeGun",
          "ReactorCore": "ReactorOrb", "TrickCleaverLong": "TrickCleaver"}  # a weapon's extra parts live in <Weapon>/Parts/<Part>/


def folder_of(root, name):
    return os.path.join(root, PARENT[name], "Parts", name) if name in PARENT else os.path.join(root, name)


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


def kusarigama_materials():
    """The kusarigama (item ChainWhip) is metal black and gold: two instances of the weapon master material."""
    base = unreal.load_asset("/Game/Pressure/Weapons/Materials/M_Weapon_Base")
    mat_dir = "/Game/Pressure/Weapons/Materials"
    # The chain is drawn as instanced meshes, which need the master material flagged for it (else the game shows a pale default material).
    base.set_editor_property("used_with_instanced_static_meshes", True)
    unreal.MaterialEditingLibrary.recompile_material(base)
    eal.save_loaded_asset(base)
    out = {}
    for name, slot, colour, metallic, rough in (("MI_Weapon_MetalBlack", "body", (0.012, 0.012, 0.016, 1.0), 0.95, 0.3), ("MI_Weapon_Gold", "trim", (1.0, 0.62, 0.08, 1.0), 1.0, 0.25)):
        path = mat_dir + "/" + name
        mi = unreal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(
            name, mat_dir, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel = unreal.MaterialEditingLibrary
        mel.set_material_instance_parent(mi, base)
        mel.set_material_instance_vector_parameter_value(mi, "Colour", unreal.LinearColor(*colour))
        mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metallic)
        mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
        mel.set_material_instance_scalar_parameter_value(mi, "GlowStrength", 0.0)
        eal.save_loaded_asset(mi)
        out[slot] = mi
    # The thrown sickle glows gold so it can be followed across 5 m.
    path = mat_dir + "/MI_Weapon_GoldGlow"
    glow = unreal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(
        "MI_Weapon_GoldGlow", mat_dir, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(glow, base)
    mel.set_material_instance_vector_parameter_value(glow, "Colour", unreal.LinearColor(1.0, 0.6, 0.08, 1.0))
    mel.set_material_instance_scalar_parameter_value(glow, "Metallic", 0.3)
    mel.set_material_instance_scalar_parameter_value(glow, "Roughness", 0.4)
    mel.set_material_instance_scalar_parameter_value(glow, "GlowStrength", 6.0)
    eal.save_loaded_asset(glow)
    return out


def main():
    body = unreal.load_asset("/Game/Pressure/Weapons/Materials/MI_Weapon_Body")
    trim = unreal.load_asset("/Game/Pressure/Weapons/Materials/MI_Weapon_Trim")
    by_slot = {"body": body, "trim": trim}
    only = {s for s in os.environ.get("PRESSURE_BLOCKOUT_ONLY", "").split(",") if s}
    for item in NAMES:
        if only and item not in only:
            continue
        name = "SM_{}_Rough".format(item)
        mesh = import_mesh(os.path.join(folder_of(ART, item), name + ".fbx"), "{}/{}".format(DEST_ROOT, item), name)
        slots = kusarigama_materials() if item in ("ChainWhip", "KusaHandle", "KusaSickle", "KusaBall", "KusaLink", "KusaLinkGold") else by_slot
        for i, slot in enumerate(mesh.get_editor_property("static_materials")):
            key = str(slot.get_editor_property("material_slot_name")).lower()
            mesh.set_material(i, slots[next(k for k in slots if key.startswith(k))])
        eal.save_loaded_asset(mesh)
        unreal.log_warning("BLOCKOUT imported {}/{}/{}".format(DEST_ROOT, item, name))


main()
