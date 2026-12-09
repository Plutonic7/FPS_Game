"""
Imports the Blender-built weapon models (Pressure/ArtSource/Weapons/<Item>/SM_<Item>_L<n>.fbx) into
/Game/Pressure/Weapons/<Item>/ and gives them PRESSURE's flat-colour materials:

  M_Weapon_Base       one master material: BaseColor/Metallic/Roughness + Emissive (= Glow x GlowStrength)
  MI_Weapon_Body      gunmetal
  MI_Weapon_Trim      worn safety orange
  MI_Weapon_Glow_L1   amber   (level 1 glow)
  MI_Weapon_Glow_L2   teal    (level 2 glow)
  MI_Weapon_Glow_L3   hot pink (level 3 glow)

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
Rebuild the FBX first with Pressure/ArtSource/Weapons/build_weapons.py (Blender).
"""
import os

import unreal

ART = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Weapons")
DEST_ROOT = "/Game/Pressure/Weapons"
MAT_DIR = DEST_ROOT + "/Materials"
ITEMS = ("Grapple", "Yoyo")
LEVELS = (1, 2, 3)

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def master_material():
    path = MAT_DIR + "/M_Weapon_Base"
    if eal.does_asset_exist(path):
        return unreal.load_asset(path)
    mat = asset_tools.create_asset("M_Weapon_Base", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    P = unreal.MaterialProperty

    def vec(name, default, x, y):
        node = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, x, y)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", unreal.LinearColor(*default))
        return node

    def scalar(name, default, x, y):
        node = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, x, y)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", default)
        return node

    colour = vec("Colour", (0.09, 0.1, 0.11, 1.0), -600, -200)
    metallic = scalar("Metallic", 0.8, -600, 0)
    rough = scalar("Roughness", 0.5, -600, 100)
    glow = scalar("GlowStrength", 0.0, -600, 250)
    mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 200)
    mel.connect_material_expressions(colour, "", mul, "A")
    mel.connect_material_expressions(glow, "", mul, "B")
    mel.connect_material_property(colour, "", P.MP_BASE_COLOR)
    mel.connect_material_property(metallic, "", P.MP_METALLIC)
    mel.connect_material_property(rough, "", P.MP_ROUGHNESS)
    mel.connect_material_property(mul, "", P.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


def instance(name, parent, colour, metallic, roughness, glow):
    path = MAT_DIR + "/" + name
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(
        name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    mel.set_material_instance_vector_parameter_value(mi, "Colour", unreal.LinearColor(*colour))
    mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metallic)
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", roughness)
    mel.set_material_instance_scalar_parameter_value(mi, "GlowStrength", glow)
    eal.save_loaded_asset(mi)
    return mi


def import_mesh(fbx, dest, name):
    opts = unreal.FbxImportUI()
    opts.set_editor_property("import_mesh", True)
    opts.set_editor_property("import_as_skeletal", False)
    opts.set_editor_property("import_materials", False)
    opts.set_editor_property("import_textures", False)
    opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    sm = opts.get_editor_property("static_mesh_import_data")
    sm.set_editor_property("combine_meshes", True)
    sm.set_editor_property("auto_generate_collision", False)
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
    base = master_material()
    body = instance("MI_Weapon_Body", base, (0.09, 0.1, 0.11, 1.0), 0.85, 0.45, 0.0)
    trim = instance("MI_Weapon_Trim", base, (0.85, 0.36, 0.08, 1.0), 0.6, 0.35, 0.0)
    glows = {
        1: instance("MI_Weapon_Glow_L1", base, (1.0, 0.55, 0.1, 1.0), 0.0, 0.5, 8.0),
        2: instance("MI_Weapon_Glow_L2", base, (0.1, 0.95, 0.85, 1.0), 0.0, 0.5, 10.0),
        3: instance("MI_Weapon_Glow_L3", base, (1.0, 0.15, 0.6, 1.0), 0.0, 0.5, 12.0),
    }
    for item in ITEMS:
        for level in LEVELS:
            name = "SM_{}_L{}".format(item, level)
            fbx = os.path.join(ART, item, name + ".fbx")
            dest = "{}/{}".format(DEST_ROOT, item)
            mesh = import_mesh(fbx, dest, name)
            by_slot = {"body": body, "trim": trim, "glow": glows[level]}
            for i, slot in enumerate(mesh.get_editor_property("static_materials")):
                key = str(slot.get_editor_property("material_slot_name")).lower()
                key = next((k for k in by_slot if key.startswith(k)), None)
                if key is None:
                    raise RuntimeError("{}: unexpected material slot {}".format(name, slot))
                mesh.set_material(i, by_slot[key])
            eal.save_loaded_asset(mesh)
            unreal.log_warning("WEAPON imported {}/{} ({} slots)".format(dest, name, len(mesh.get_editor_property("static_materials"))))


main()
