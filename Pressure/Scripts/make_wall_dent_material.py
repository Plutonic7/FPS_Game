"""
Creates /Game/Pressure/Effects/M_WallDent: the slash a melee weapon cuts into a wall (a deferred decal projected on the surface).
A thin slit, widest in the middle and pointed at both ends: a dark core with a lighter lip, like a knife cut. No textures.
The decal is long along its local Y axis; the game rolls it to a slash angle.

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
x = [-1400]


def node(cls, **props):
    n = lib.create_material_expression(mat, cls, x[0], 0)
    x[0] += 150
    for k, v in props.items():
        n.set_editor_property(k, v)
    return n


def link(a, b, pin=""):
    lib.connect_material_expressions(a, "", b, pin)
    return b


uv = node(unreal.MaterialExpressionTextureCoordinate)
u = link(uv, node(unreal.MaterialExpressionComponentMask, r=True, g=False, b=False, a=False))
v = link(uv, node(unreal.MaterialExpressionComponentMask, r=False, g=True, b=False, a=False))


def centred(src):  # |2 * (c - 0.5)|: 0 in the middle, 1 at the edge of the decal box
    s = link(src, node(unreal.MaterialExpressionSubtract, const_b=0.5), "A")
    m = link(s, node(unreal.MaterialExpressionMultiply, const_b=2.0), "A")
    return link(m, node(unreal.MaterialExpressionAbs))


along = centred(u)
across = centred(v)
taper = link(link(along, node(unreal.MaterialExpressionOneMinus)), node(unreal.MaterialExpressionPower, const_exponent=0.7), "Base")
half = link(link(taper, node(unreal.MaterialExpressionMultiply, const_b=0.09), "A"), node(unreal.MaterialExpressionMax, const_b=0.004), "A")
ratio = node(unreal.MaterialExpressionDivide)
lib.connect_material_expressions(across, "", ratio, "A")
lib.connect_material_expressions(half, "", ratio, "B")
cut = link(link(ratio, node(unreal.MaterialExpressionOneMinus)), node(unreal.MaterialExpressionSaturate))  # 1 in the slit, 0 outside

opacity = link(link(cut, node(unreal.MaterialExpressionMultiply, const_b=3.0), "A"), node(unreal.MaterialExpressionSaturate))
lib.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)

lip = node(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.55, 0.42, 0.38, 1.0))
core = node(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.004, 0.004, 0.005, 1.0))
depth = link(link(cut, node(unreal.MaterialExpressionMultiply, const_b=2.5), "A"), node(unreal.MaterialExpressionSaturate))
colour = node(unreal.MaterialExpressionLinearInterpolate)
lib.connect_material_expressions(lip, "", colour, "A")
lib.connect_material_expressions(core, "", colour, "B")
lib.connect_material_expressions(depth, "", colour, "Alpha")
lib.connect_material_property(colour, "", unreal.MaterialProperty.MP_BASE_COLOR)

lib.recompile_material(mat)
unreal.EditorAssetLibrary.save_asset(path)
unreal.log_warning("Created {}".format(path))
