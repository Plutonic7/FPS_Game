"""
Creates /Game/Pressure/Effects/M_GrappleRope: the grapple cable. Unlit and glowing: a hot white core with bright bands that run along
the cable toward the hook, so it reads as a taut, charged chain instead of a plain cylinder.
Parameters: Colour (vector), Speed (scalar, bands per second).

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import unreal

DEST = "/Game/Pressure/Effects"
NAME = "M_GrappleRope"
unreal.EditorAssetLibrary.make_directory(DEST)
path = "{}/{}".format(DEST, NAME)
if unreal.EditorAssetLibrary.does_asset_exist(path):
    unreal.EditorAssetLibrary.delete_asset(path)

mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, DEST, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
lib = unreal.MaterialEditingLibrary


def node(cls, x, y):
    return lib.create_material_expression(mat, cls, x, y)


def link(a, b, pin="A"):
    lib.connect_material_expressions(a, "", b, pin)


uv = node(unreal.MaterialExpressionTextureCoordinate, -1200, 0)
along = node(unreal.MaterialExpressionComponentMask, -1000, 0)  # V runs along the cylinder
along.set_editor_property("g", True)
along.set_editor_property("r", False)
lib.connect_material_expressions(uv, "", along, "")
freq = node(unreal.MaterialExpressionConstant, -1000, 120)
freq.set_editor_property("r", 24.0)
scaled = node(unreal.MaterialExpressionMultiply, -800, 40)
link(along, scaled, "A")
link(freq, scaled, "B")
time = node(unreal.MaterialExpressionTime, -1000, 240)
speed = node(unreal.MaterialExpressionScalarParameter, -1000, 360)
speed.set_editor_property("parameter_name", "Speed")
speed.set_editor_property("default_value", 14.0)
moving = node(unreal.MaterialExpressionMultiply, -800, 280)
link(time, moving, "A")
link(speed, moving, "B")
phase = node(unreal.MaterialExpressionSubtract, -600, 120)
link(scaled, phase, "A")
link(moving, phase, "B")
wave = node(unreal.MaterialExpressionSine, -420, 120)
link(phase, wave, "")
half = node(unreal.MaterialExpressionConstant, -420, 260)
half.set_editor_property("r", 0.5)
wave2 = node(unreal.MaterialExpressionMultiply, -240, 120)  # sine * 0.5 ...
link(wave, wave2, "A")
link(half, wave2, "B")
lift = node(unreal.MaterialExpressionAdd, -60, 120)         # ... + 0.7 so the dark band is still lit
base = node(unreal.MaterialExpressionConstant, -240, 260)
base.set_editor_property("r", 0.7)
link(wave2, lift, "A")
link(base, lift, "B")
colour = node(unreal.MaterialExpressionVectorParameter, -240, -120)
colour.set_editor_property("parameter_name", "Colour")
colour.set_editor_property("default_value", unreal.LinearColor(1.0, 0.18, 0.1, 1.0))
tint = node(unreal.MaterialExpressionMultiply, 120, 0)
link(colour, tint, "A")
link(lift, tint, "B")
glow = node(unreal.MaterialExpressionConstant, 120, 160)
glow.set_editor_property("r", 2.4)
out = node(unreal.MaterialExpressionMultiply, 320, 60)
link(tint, out, "A")
link(glow, out, "B")
lib.connect_material_property(out, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

lib.recompile_material(mat)
unreal.EditorAssetLibrary.save_asset(path)
unreal.log_warning("Created {}".format(path))
