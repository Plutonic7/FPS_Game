"""
Creates /Game/Pressure/Effects/M_AirPuff: the soft grey-white translucent material of the double-jump air cloud
(APressureAirPuff). One flat colour, no textures.

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import unreal

DEST = "/Game/Pressure/Effects"
NAME = "M_AirPuff"

unreal.EditorAssetLibrary.make_directory(DEST)
path = "{}/{}".format(DEST, NAME)
if unreal.EditorAssetLibrary.does_asset_exist(path):
    unreal.EditorAssetLibrary.delete_asset(path)

mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, DEST, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("used_with_instanced_static_meshes", True)  # the puffs are instances: without this the game draws the default checker

lib = unreal.MaterialEditingLibrary
colour = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
colour.set_editor_property("constant", unreal.LinearColor(0.82, 0.86, 0.9, 1.0))
lib.connect_material_property(colour, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
opacity = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 200)
opacity.set_editor_property("r", 0.4)
lib.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)

lib.recompile_material(mat)
unreal.EditorAssetLibrary.save_asset(path)
unreal.log_warning("Created {}".format(path))
