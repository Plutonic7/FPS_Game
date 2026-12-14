"""
Creates /Game/Pressure/Effects/M_WallDent: the dark, soft-edged dent a melee weapon leaves in a wall (a deferred decal, projected on the surface).
Round, darkest in the middle, fading to nothing at the rim. No textures.

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import unreal

DEST = "/Game/Pressure/Effects"
NAME = "M_WallDent"

unreal.EditorAssetLibrary.make_directory(DEST)
path = "{}/{}".format(DEST, NAME)
if unreal.EditorAssetLibrary.does_asset_exist(path):
    unreal.EditorAssetLibrary.delete_asset(path)

mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, DEST, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)

lib = unreal.MaterialEditingLibrary
colour = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -900, -200)
colour.set_editor_property("constant", unreal.LinearColor(0.02, 0.02, 0.025, 1.0))
lib.connect_material_property(colour, "", unreal.MaterialProperty.MP_BASE_COLOR)

uv = lib.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -1200, 100)
centre = lib.create_material_expression(mat, unreal.MaterialExpressionConstant2Vector, -1200, 250)
centre.set_editor_property("r", 0.5)
centre.set_editor_property("g", 0.5)
dist = lib.create_material_expression(mat, unreal.MaterialExpressionDistance, -1000, 150)
lib.connect_material_expressions(uv, "", dist, "A")
lib.connect_material_expressions(centre, "", dist, "B")
wide = lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -800, 150)
wide.set_editor_property("const_b", 2.0)  # 0 in the middle, 1 at the rim of the decal box
lib.connect_material_expressions(dist, "", wide, "A")
inv = lib.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -650, 150)
lib.connect_material_expressions(wide, "", inv, "")
sat = lib.create_material_expression(mat, unreal.MaterialExpressionSaturate, -500, 150)
lib.connect_material_expressions(inv, "", sat, "")
soft = lib.create_material_expression(mat, unreal.MaterialExpressionPower, -350, 150)
soft.set_editor_property("const_exponent", 1.6)
lib.connect_material_expressions(sat, "", soft, "Base")
strength = lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -200, 150)
strength.set_editor_property("const_b", 0.92)
lib.connect_material_expressions(soft, "", strength, "A")
lib.connect_material_property(strength, "", unreal.MaterialProperty.MP_OPACITY)

lib.recompile_material(mat)
unreal.EditorAssetLibrary.save_asset(path)
unreal.log_warning("Created {}".format(path))
