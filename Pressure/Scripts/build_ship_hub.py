"""
Generates /Game/Maps/Lvl_ShipHub, the player's ship in orbit (Plan.md section 11), and imports its
art from ArtSource/Ship into /Game/Pressure/Ship. Edit this script, not the map, and re-run it:

  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<path to this file> -unattended -nullrhi

Textures come from ArtSource/Ship/build_ship_textures.py. Uses the emissive / glass master materials
made by build_reactor_map.py.

Interior (cm, floor top Z 0, ceiling Z 400, +X = forward, +Y = starboard):
  bridge          X  800..2000, Y -700..700   windows onto the planet
  hallway         X -1600..800, Y -150..150
  bedroom 0 / 2   starboard side, X -1600..-1000 and -1000..-400
  bedroom 1       port side, X -1600..-1000
  map room        port side, X -1000..100     the launch table (force start)
  training bay    port side, X 100..800
  customization   starboard side, X -400..800
  storage locker  bridge, starboard
Lower deck (floor top Z -400), down the ladder at the back of the hallway:
  ladder bay      X -1600..-900
  workshop        port wall, X -420..-160
  cargo access    starboard wall, X 200..800
  front ramp      X 1600 (shut in orbit; build_reactor_map.py opens it on the docked ship)
"""
import math
import os

import unreal

MAP_PATH = "/Game/Maps/Lvl_ShipHub"
SHIP_DIR = "/Game/Pressure/Ship"
MAT_DIR = "/Game/Pressure/Maps/Materials"
SRC = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Ship")

CUBE = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cube")          # 100 cm, pivot at min corner
CYLINDER = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cylinder")  # r 50, h 100, pivot at bottom centre

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
M = {}
TEX = {}

H = 400  # ceiling
LOWER = -400  # lower deck floor top
HATCH = (-1560, -1390, 85)  # the ladder hole in the main floor: x0, x1, half width
RAMP_RUN, RAMP_DROP = 800.0, 400.0
DOCKED = False  # True while build_reactor_map.py builds the ship into the match map
LIGHT_SCALE = 3.6  # dark ship: pools of light, readable at the fixed exposure


# ================================================================ import

def import_file(filename, name, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(SRC, filename))
    task.set_editor_property("destination_path", SHIP_DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    if options:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])
    asset = unreal.load_asset(SHIP_DIR + "/" + name)
    if not asset:
        raise RuntimeError("Import of {} failed".format(filename))
    return asset


def mesh_options():
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_as_skeletal", False)
    o.set_editor_property("import_animations", False)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    return o


def anim_options():
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", False)
    o.set_editor_property("import_animations", True)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("skeleton", unreal.load_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin"))
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    data = o.get_editor_property("anim_sequence_import_data")
    data.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    data.set_editor_property("remove_redundant_keys", False)
    return o


# ================================================================ materials

def _lc(c, a=1.0):
    return unreal.LinearColor(c[0], c[1], c[2], a)


def _instance(name, parent):
    path = MAT_DIR + "/" + name
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(
        name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    return mi


def texture(name, normal=False):
    asset = import_file(name + ".png", name)
    if normal:
        asset.set_editor_property("srgb", False)
        asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
        eal.save_loaded_asset(asset)
    return asset


def new_material(name):
    path = SHIP_DIR + "/" + name
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    return tools.create_asset(name, SHIP_DIR, unreal.Material, unreal.MaterialFactoryNew())


def node(m, cls, y, **props):
    expr = mel.create_material_expression(m, cls, -800, y)
    for key, value in props.items():
        expr.set_editor_property(key, value)
    return expr


def custom(m, code, sources, prop, y):
    c = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -300, y)
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    c.set_editor_property("code", code)
    inputs = []
    for input_name, _, _ in sources:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", input_name)
        inputs.append(ci)
    c.set_editor_property("inputs", inputs)
    for input_name, expr, out in sources:
        mel.connect_material_expressions(expr, out, c, input_name)
    mel.connect_material_property(c, "", prop)


# Projects the texture along whichever world axis the face points down, so scaled boxes never stretch it.
PROJECT = """
float3 a = abs(N);
float3 T = float3(1, 0, 0);
float3 B = float3(0, 0, -1);
if (a.z > a.x && a.z > a.y) B = float3(0, 1, 0);
else if (a.x > a.y) T = float3(0, 1, 0);
float2 uv = float2(dot(P, T), dot(P, B)) / %f;
"""


def textured(name, tex, tile, tint=(1.0, 1.0, 1.0), rough=0.5, metal=0.0):
    """Lit world-projected material: tex is the T_<tex>_D / _N pair, tile its size in cm."""
    m = new_material(name)
    m.set_editor_property("tangent_space_normal", False)
    pos = node(m, unreal.MaterialExpressionWorldPosition, 0)
    nrm = node(m, unreal.MaterialExpressionVertexNormalWS, 150)
    base = node(m, unreal.MaterialExpressionTextureObject, 300, texture=TEX[tex + "_D"])
    bump = node(m, unreal.MaterialExpressionTextureObject, 450, texture=TEX[tex + "_N"],
                sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    project = PROJECT % tile
    custom(m, project + "return Texture2DSample(Tex, TexSampler, uv).rgb * float3(%f, %f, %f);" % tint,
           [("P", pos, ""), ("N", nrm, ""), ("Tex", base, "")], unreal.MaterialProperty.MP_BASE_COLOR, 0)
    custom(m, project + "float3 n = Texture2DSample(Tex, TexSampler, uv).rgb * 2 - 1; return normalize(T * n.x + B * n.y + N * n.z);",
           [("P", pos, ""), ("N", nrm, ""), ("Tex", bump, "")], unreal.MaterialProperty.MP_NORMAL, 300)
    for value, prop, y in ((rough, unreal.MaterialProperty.MP_ROUGHNESS, 600), (metal, unreal.MaterialProperty.MP_METALLIC, 700)):
        mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, y, r=value), "", prop)
    if name.startswith("M_SH_Suit"):
        m.set_editor_property("used_with_skeletal_mesh", True)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def uv_material(name, tex, emissive=0.0):
    """Uses the mesh's own UVs: the door face, or a glowing screen."""
    m = new_material(name)
    sample = node(m, unreal.MaterialExpressionTextureSample, 0, texture=TEX[tex])
    if emissive:
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        mul = node(m, unreal.MaterialExpressionMultiply, 200, const_b=emissive)
        mel.connect_material_expressions(sample, "RGB", mul, "A")
        mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        mel.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, 300, r=0.45), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def glow(name, parent_name, color, intensity):
    parent = unreal.load_asset(MAT_DIR + "/" + parent_name)
    if not parent:
        raise RuntimeError(parent_name + " missing: run build_reactor_map.py first")
    mi = _instance(name, parent)
    mel.set_material_instance_vector_parameter_value(mi, "Color", _lc(color))
    mel.set_material_instance_scalar_parameter_value(mi, "Intensity", intensity)
    eal.save_loaded_asset(mi)
    return mi


def custom_material(name, texture, code, additive=False, two_sided=False):
    """Unlit material whose emissive colour is a few lines of HLSL (inputs Tex, N, V)."""
    path = SHIP_DIR + "/" + name
    if DOCKED:  # never remake it: the ship hub map points at this asset
        return unreal.load_asset(path)
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    m = tools.create_asset(name, SHIP_DIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", two_sided)
    if additive:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    node = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
    node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    node.set_editor_property("code", code)
    sources = []
    if texture:
        t = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -700, 0)
        t.set_editor_property("texture", texture)
        sources.append(("Tex", t, "RGB"))
    sources.append(("N", mel.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -700, 250), ""))
    sources.append(("V", mel.create_material_expression(m, unreal.MaterialExpressionCameraVectorWS, -700, 350), ""))
    inputs = []
    for input_name, _, _ in sources:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", input_name)
        inputs.append(ci)
    node.set_editor_property("inputs", inputs)
    for input_name, expr, out in sources:
        mel.connect_material_expressions(expr, out, node, input_name)
    mel.connect_material_property(node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def build_materials():
    for name in ("Wall", "Trim", "Ceiling", "Floor", "Fabric", "Door"):
        TEX[name + "_D"] = texture("T_{}_D".format(name))
        TEX[name + "_N"] = texture("T_{}_N".format(name), normal=True)
    TEX["Screen_D"] = texture("T_Screen_D")
    M["floor"] = textured("M_SH_Floor", "Floor", 300, (1.0, 1.0, 1.05), 0.22, 0.35)
    M["wall"] = textured("M_SH_Wall", "Wall", 400, rough=0.45, metal=0.15)
    M["panel"] = textured("M_SH_Panel", "Wall", 220, (1.5, 1.55, 1.65), 0.4, 0.4)
    M["trim"] = textured("M_SH_Trim", "Trim", 200, rough=0.35, metal=0.3)
    M["ceiling"] = textured("M_SH_Ceiling", "Ceiling", 300, rough=0.55, metal=0.4)
    M["fabric"] = textured("M_SH_Fabric", "Fabric", 120, rough=0.95)
    M["pillow"] = textured("M_SH_Pillow", "Fabric", 80, (2.6, 2.5, 2.4), 0.95)
    M["hull"] = textured("M_SH_Hull", "Trim", 900, (1.8, 1.9, 2.1), 0.32, 0.7)
    M["suit_vesper"] = textured("M_SH_SuitVesper", "Trim", 60, (2.0, 7.0, 9.0), 0.35, 0.5)
    M["suit_loom"] = textured("M_SH_SuitLoom", "Trim", 60, (6.5, 2.5, 9.0), 0.35, 0.5)
    M["suit_brace"] = textured("M_SH_SuitBrace", "Trim", 60, (11.0, 4.0, 1.2), 0.35, 0.5)
    M["door"] = uv_material("M_SH_Door", "Door_D")
    M["screen"] = uv_material("M_SH_Screen", "Screen_D", emissive=1.1)
    M["e_cool"] = glow("MI_SH_E_Cool", "M_PX_Emissive", [0.35, 0.65, 1.0], 2.0)
    M["e_white"] = glow("MI_SH_E_White", "M_PX_Emissive", [0.8, 0.88, 1.0], 3.5)
    M["e_screen"] = glow("MI_SH_E_Screen", "M_PX_Emissive", [0.04, 0.2, 0.4], 0.45)
    M["e_red"] = glow("MI_SH_E_Red", "M_PX_Emissive", [1.0, 0.08, 0.1], 3.0)
    M["e_engine"] = glow("MI_SH_E_Engine", "M_PX_Emissive", [0.3, 0.7, 1.0], 14.0)
    glass = _instance("MI_SH_Glass", unreal.load_asset(MAT_DIR + "/M_PX_Glass"))
    mel.set_material_instance_vector_parameter_value(glass, "Color", _lc([0.02, 0.03, 0.04]))
    mel.set_material_instance_scalar_parameter_value(glass, "Opacity", 0.05)
    eal.save_loaded_asset(glass)
    M["glass"] = glass


# ================================================================ geometry helpers

def place(actor, label, folder):
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def mesh(asset, loc, scale, mat, label, folder, collision=True, shadows=True, rot=None):
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot or unreal.Rotator(0, 0, 0))
    comp = actor.static_mesh_component
    comp.set_static_mesh(asset)
    comp.set_world_scale3d(scale)
    if mat:
        comp.set_material(0, mat)
    if not collision:
        # Imported meshes ignore the component's setting unless default collision is off.
        comp.set_editor_property("use_default_collision", False)
        comp.set_collision_profile_name("NoCollision")
    if not shadows:
        comp.set_editor_property("cast_shadow", False)
    return place(actor, label, folder)


def box(x0, x1, y0, y1, z0, z1, label, folder, mat="wall", **kw):
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    return mesh(CUBE, unreal.Vector(x0, y0, z0), unreal.Vector((x1 - x0) / 100.0, (y1 - y0) / 100.0, (z1 - z0) / 100.0),
                M[mat], label, folder, **kw)


def strip(x0, x1, y0, y1, z0, z1, label, mat="e_cool"):
    return box(x0, x1, y0, y1, z0, z1, label, "Strips", mat, collision=False, shadows=False)


def cyl(x, y, z, r, h, label, folder, mat="panel", **kw):
    return mesh(CYLINDER, unreal.Vector(x, y, z), unreal.Vector(r / 50.0, r / 50.0, h / 100.0), M[mat], label, folder, **kw)


def wall_x(y0, y1, x0, x1, openings, label):
    """A wall running along X, with door openings (centre x, width, height)."""
    cursor = x0
    for i, (cx, width, height) in enumerate(sorted(openings)):
        box(cursor, cx - width / 2.0, y0, y1, 0, H, "{}_{}".format(label, i), "Walls")
        box(cx - width / 2.0, cx + width / 2.0, y0, y1, height, H, "{}_Lintel{}".format(label, i), "Walls")
        cursor = cx + width / 2.0
    box(cursor, x1, y0, y1, 0, H, label + "_End", "Walls")


def sign_font(size):
    """The game font; big signs get the detailed title weight."""
    name = "F_PressureTitle" if size >= 60 else "F_PressureSolid"
    return unreal.load_asset("/Game/Pressure/Fonts/" + name)


def sign(text, x, y, z, yaw, size=30.0, color=(150, 210, 235)):
    actor = actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    tr = actor.text_render
    tr.set_text(text)
    tr.set_world_size(size)
    tr.set_font(sign_font(size))
    tr.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    tr.set_vertical_alignment(unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
    tr.set_text_render_color(unreal.Color(color[0], color[1], color[2], 255))
    return place(actor, "Sign_" + text.split("\n")[0].replace(" ", "_"), "Signs")


def light(x, y, z, color, intensity, radius, label="Light", shadows=False):
    actor = actors.spawn_actor_from_class(unreal.PointLight, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    lc = actor.light_component
    lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    lc.set_intensity(intensity * LIGHT_SCALE)
    lc.set_light_color(_lc(color))
    lc.set_attenuation_radius(radius)
    lc.set_cast_shadows(shadows)
    return place(actor, label, "Lighting")


COOL = (0.78, 0.86, 1.0)
WARM = (1.0, 0.8, 0.6)
CYAN = (0.3, 0.85, 1.0)


# ================================================================ the ship

def build_shell():
    x0, x1, half = HATCH
    box(-1630, x0, -730, 730, -40, 0, "Floor_Aft", "Shell", "floor")
    for side in (1, -1):
        box(x0, x1, side * half, side * 730, -40, 0, "Floor_Hatch{}".format(side), "Shell", "floor")
    box(x1, 2030, -730, 730, -40, 0, "Floor", "Shell", "floor")
    box(-1630, 2030, -730, 730, H, H + 40, "Ceiling", "Shell", "ceiling")
    box(-1630, -1600, -730, 730, 0, H, "Wall_Aft", "Shell")
    for side, name in ((1, "Stbd"), (-1, "Port")):
        y0, y1 = side * 700, side * 730
        box(-1600, 1300, y0, y1, 0, H, name + "_Wall", "Shell")
        box(1300, 1900, y0, y1, 0, 80, name + "_Sill", "Shell")
        box(1300, 1900, y0, y1, 340, H, name + "_Head", "Shell")
        box(1900, 2000, y0, y1, 0, H, name + "_Pillar", "Shell")
        box(1300, 1900, side * 712, side * 718, 80, 340, name + "_Glass", "Shell", "glass", shadows=False)
        strip(1300, 1900, side * 694, side * 700, 76, 80, name + "_SillLight")
    # Front: one wide window.
    box(2000, 2030, -730, 730, 0, 50, "Front_Sill", "Shell")
    box(2000, 2030, -730, 730, 365, H, "Front_Head", "Shell")
    for side in (1, -1):
        box(2000, 2030, side * 640, side * 730, 50, 365, "Front_Side{}".format(side), "Shell")
        box(2000, 2030, side * 218, side * 232, 50, 365, "Front_Mullion{}".format(side), "Shell", "trim")
    box(2012, 2018, -640, 640, 50, 365, "Front_Glass", "Shell", "glass", shadows=False)
    strip(1994, 2000, -640, 640, 46, 50, "Front_SillLight")


def build_walls():
    wall_x(150, 180, -1600, 800, [(-1300, 170, 300), (-700, 170, 300), (200, 520, 330)], "Hall_Stbd")
    wall_x(-180, -150, -1600, 800, [(-1300, 170, 300), (-450, 360, 330), (450, 300, 330)], "Hall_Port")
    # Room dividers.
    for x in (-1000, -400):
        box(x - 15, x + 15, 180, 700, 0, H, "Div_Stbd{}".format(x), "Walls")
    for x in (-1000, 100):
        box(x - 15, x + 15, -700, -180, 0, H, "Div_Port{}".format(x), "Walls")
    # Bridge bulkhead with an arch as wide as the hallway, so it meets the hall walls with no gaps.
    for side in (1, -1):
        box(800, 830, side * 150, side * 700, 0, H, "Bulkhead{}".format(side), "Walls")
        strip(796, 834, side * 146, side * 150, 0, 340, "Arch{}".format(side))
    box(800, 830, -150, 150, 340, H, "Bulkhead_Top", "Walls")
    # Floor and ceiling light lines down the hallway.
    for y in (-146, 142):
        strip(-1580, 790, y, y + 4, 2, 5, "Hall_FloorLine{}".format(y))
    for x in range(-1500, 800, 300):
        strip(x, x + 120, -4, 4, H - 4, H - 1, "Hall_Ceil{}".format(x), "e_white")
        light(x + 60, 0, H - 50, COOL, 7.0, 420)


def station(x, y, kind, label, bay_class=None, reach=180.0, z=0):
    """An [E] station (Source/Pressure/Weapons/PressureStation.h)."""
    actor = actors.spawn_actor_from_class(unreal.PressureStation, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    actor.set_editor_property("kind", getattr(unreal.PressureStationKind, kind))
    if bay_class:
        actor.set_editor_property("bay_class", getattr(unreal.PressureClass, bay_class))
    actor.set_editor_property("reach", reach)
    place(actor, label, "Gameplay")


def build_bedrooms():
    rooms = ((0, -1300, 1), (1, -1300, -1), (2, -700, 1))
    for index, x, side in rooms:
        yaw = -90 if side > 0 else 90  # standing up you face the door
        # Bed behind the standing spot: 100 deep x 220 long x 50 high.
        box(x - 110, x + 110, side * 580, side * 690, 0, 36, "Bed{}_Frame".format(index), "Bedrooms", "trim")
        box(x - 105, x + 105, side * 582, side * 686, 36, 50, "Bed{}_Mattress".format(index), "Bedrooms", "fabric")
        box(x - 100, x - 55, side * 600, side * 668, 50, 60, "Bed{}_Pillow".format(index), "Bedrooms", "pillow")
        quarters(index, x, side)
        strip(x - 110, x + 110, side * 578, side * 580, 4, 8, "Bed{}_Glow".format(index))
        box(x + 170, x + 270, side * 200, side * 330, 0, 90, "Bed{}_Locker".format(index), "Bedrooms", "panel")
        sign("LOCKER", x + 168, side * 265, 70, 180, 16)
        station(x + 220, side * 265, "LOCKER", "Station_Locker{}".format(index))
        light(x, side * 400, 320, COOL, 8.0, 520, "Bedroom{}_Light".format(index), shadows=True)
        light(x, side * 640, 160, WARM, 2.5, 220, "Bedroom{}_NookLow".format(index))
        light(x, side * 640, 300, WARM, 2.0, 220, "Bedroom{}_NookHigh".format(index))

        # Capsule radius 55: spawn clear of the bed.
        if not DOCKED:  # docked, the party arrives on the bridge
            start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(x, side * 520, 98), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
            start.set_editor_property("player_start_tag", "Bedroom{}".format(index))
            place(start, "Start_Bedroom{}".format(index), "Gameplay")

        door = actors.spawn_actor_from_class(unreal.PressureShipDoor, unreal.Vector(x, side * 165, 0), unreal.Rotator(0, 0, 0))
        door.set_editor_property("bedroom_index", index)
        for comp in door.get_components_by_class(unreal.StaticMeshComponent):
            comp.set_material(0, M["door"])
        place(door, "Door_Bedroom{}".format(index), "Gameplay")
        sign("QUARTERS {}".format(index + 1), x, side * 146, 360, yaw, 26)


def build_map_room():
    x, y = -450, -440
    cyl(x, y, 0, 55, 80, "Table_Base", "MapRoom", "trim")
    cyl(x, y, 80, 135, 18, "Table_Top", "MapRoom", "panel")
    cyl(x, y, 98, 118, 2, "Table_Screen", "MapRoom", "e_screen", collision=False, shadows=False)
    planet = unreal.load_asset(SHIP_DIR + "/SM_Planet")
    holo = custom_material("M_SH_HoloPlanet", unreal.load_asset(SHIP_DIR + "/T_Planet"),
                           "return Tex * float3(0.5, 1.4, 1.6) + float3(0.0, 0.25, 0.3) * pow(1.0 - saturate(dot(N, V)), 2.0);",
                           additive=True)
    mesh(planet, unreal.Vector(x, y, 165), unreal.Vector(0.46, 0.46, 0.46), holo, "Holo_Planet", "MapRoom",
         collision=False, shadows=False)
    if not DOCKED:  # no launching from inside a match
        table = actors.spawn_actor_from_class(unreal.PressureLaunchTable, unreal.Vector(x, y, 0), unreal.Rotator(0, 0, 0))
        place(table, "LaunchTable", "Gameplay")
    sign("MAP ROOM", x, -184, 365, 90, 26)
    sign("DESTINATION\nVESPER REACTOR-9", x, -694, 260, 90, 30)
    strip(-940, 40, -700, -696, 190, 193, "Map_WallLine")
    light(x, y, 330, CYAN, 10.0, 560, "Map_Light", shadows=True)
    light(x, y, 150, CYAN, 4.0, 300, "Map_Holo")


def screen(x0, x1, y0, y1, z0, z1, label, folder="Screens"):
    return box(x0, x1, y0, y1, z0, z1, label, folder, "screen", collision=False, shadows=False)


def quarters(index, x, side):
    """Bunk above the bed, nook light bars, and a desk on the left wall."""
    f = "Bedrooms"
    box(x - 125, x + 125, side * 580, side * 700, 182, 198, "Bunk{}_Deck".format(index), f, "trim")
    box(x - 105, x + 105, side * 584, side * 696, 198, 214, "Bunk{}_Mattress".format(index), f, "fabric")
    box(x - 100, x - 55, side * 610, side * 678, 214, 226, "Bunk{}_Pillow".format(index), f, "pillow")
    for dx in (-125, 115):
        box(x + dx, x + dx + 10, side * 580, side * 700, 0, 330, "Bunk{}_Side{}".format(index, dx), f, "panel")
    box(x - 125, x + 125, side * 580, side * 700, 320, 336, "Bunk{}_Top".format(index), f, "trim")
    for z in (168, 304):
        for dx in (-100, 6):
            strip(x + dx, x + dx + 94, side * 694, side * 699, z, z + 10, "Bunk{}_Bar{}_{}".format(index, z, dx), "e_white")
    box(x - 285, x - 225, side * 250, side * 450, 78, 90, "Desk{}".format(index), f, "trim")
    box(x - 280, x - 235, side * 255, side * 290, 0, 78, "Desk{}_Leg".format(index), f, "panel")
    screen(x - 285, x - 279, side * 300, side * 400, 115, 190, "Desk{}_Screen".format(index))
    strip(x - 285, x - 280, side * 230, side * 238, 80, 300, "Desk{}_Bar".format(index), "e_white")
    box(x - 280, x - 215, side * 470, side * 540, 0, 45, "Case{}".format(index), f, "trim")


def alcove(x, name, number, suit, color):
    """A class bay: a suit on a lit plinth between two frames, with a numbered name plate."""
    f = "ClassBays"
    for dx in (-100, 80):
        box(x + dx, x + dx + 20, 610, 700, 0, 300, "Bay{}_Frame{}".format(name, dx), f, "trim")
        for z in (40, 150, 260):
            strip(x + dx + 6, x + dx + 14, 606, 610, z, z + 18, "Bay{}_Lamp{}_{}".format(name, dx, z), "e_white")
    box(x - 100, x + 100, 610, 700, 300, 345, "Bay{}_Head".format(name), f, "trim")
    box(x - 80, x + 80, 692, 700, 0, 300, "Bay{}_Back".format(name), f, "ceiling")
    cyl(x, 650, 0, 55, 18, "Bay{}_Plinth".format(name), f, "panel")
    cyl(x, 650, 18, 48, 2, "Bay{}_Ring".format(name), f, "e_cool", collision=False, shadows=False)
    sign("0{}  {}".format(number, name), x, 607, 322, -90, 22, color)

    body = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(x, 650, 20), unreal.Rotator(0, 0, 0))
    comp = body.skeletal_mesh_component
    comp.set_skinned_asset_and_update(unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"))
    for slot in range(comp.get_num_materials()):
        comp.set_material(slot, M[suit])
    comp.set_collision_profile_name("NoCollision")
    comp.set_editor_property("animation_mode", unreal.AnimationMode.ANIMATION_SINGLE_NODE)
    comp.override_animation_data(unreal.load_asset("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"), True, True, 0.0, 1.0)
    body.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=180), False)  # mesh faces +Y; turn to the room
    place(body, "Suit_" + name, f)
    light(x, 585, 280, (color[0] / 255.0, color[1] / 255.0, color[2] / 255.0), 3.0, 320, "Bay{}_Light".format(name))
    light(x, 540, 230, COOL, 5.0, 300, "Bay{}_Key".format(name))


def marker(x, y, z, code, label, color):
    if DOCKED:
        return
    actor = actors.spawn_actor_from_class(unreal.PressureObjectiveMarker, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    actor.set_editor_property("code", code)
    actor.set_editor_property("label", label)
    actor.set_editor_property("color", _lc(color))
    place(actor, "Marker_" + code, "Gameplay")


def build_stations():
    # Customization (starboard): class bays on the far wall. Visual only until classes exist.
    for x, name, number, suit, color in ((-180, "VESPER", 1, "suit_vesper", (90, 220, 255)),
                                         (200, "LOOM", 2, "suit_loom", (190, 120, 255)),
                                         (580, "BRACE", 3, "suit_brace", (255, 150, 70))):
        alcove(x, name, number, suit, color)
        station(x, 560, "CLASS_BAY", "Station_" + name, name, 150.0)
    sign("LOADOUT BAY", 200, 146, 365, -90, 26)
    light(200, 360, 350, COOL, 5.0, 520)

    # Skills and equipment terminal on the other end wall.
    box(-385, -320, 290, 530, 0, 95, "SkillDesk", "Skills", "trim")
    screen(-385, -378, 300, 520, 120, 275, "SkillScreen", "Skills")
    sign("SKILLS & EQUIPMENT", -376, 410, 305, 0, 18)
    light(-300, 410, 220, (0.7, 0.4, 1.0), 3.0, 280, "Skill_Light")

    # Training bay (port): strikes on the dummy feed the combo meter, which shows while you're near.
    cyl(450, -560, 0, 45, 8, "Dummy_Base", "Stations", "trim")
    cyl(450, -560, 8, 9, 70, "Dummy_Post", "Stations", "trim")
    cyl(450, -560, 78, 30, 80, "Dummy_Torso", "Stations", "panel")
    cyl(450, -560, 162, 17, 30, "Dummy_Head", "Stations", "panel")
    cyl(450, -560, 110, 31, 8, "Dummy_Band", "Stations", "e_red", collision=False, shadows=False)
    strip(240, 660, -400, -394, 0, 2, "Range_Line", "e_red")
    for i, (x, y) in enumerate(((150, -690), (150, -600), (720, -690))):
        box(x, x + 70, y, y + 70, 0, 60, "Crate{}".format(i), "Stations", "trim")
    station(450, -560, "DUMMY", "Station_Dummy", reach=350.0)
    sign("TRAINING BAY", 450, -184, 365, 90, 26)
    light(450, -480, 330, WARM, 6.0, 480, "Training_Light", shadows=True)

    marker(-450, -440, 200, "DEPLOY", "LAUNCH TABLE", (0.25, 0.8, 1.0))
    marker(200, 620, 200, "CLASS", "CLASS BAYS", (1.0, 0.25, 0.2))
    marker(-290, -370, LOWER + 200, "BUILD", "WORKSHOP", (1.0, 0.25, 0.2))
    marker(-340, 410, 200, "SKILL", "SKILLS", (1.0, 0.25, 0.2))
    marker(450, -560, 200, "TRAIN", "TRAINING", (1.0, 0.25, 0.2))


def build_detail():
    """Ribs, door frames, light bars, ceiling beams, wall screens and painted numbers."""
    f = "Detail"
    deco = dict(collision=False)
    ribs = {1: (-1580, -1480, -1100, -920, -480, -220, 620, 780), -1: (-1580, -1480, -1100, -900, -700, -180, 40, 740)}
    for side, xs in ribs.items():
        for x in xs:
            box(x - 9, x + 9, side * 140, side * 150, 0, H, "Rib{}_{}".format(side, x), f, "trim", **deco)
        box(-1600, 800, side * 128, side * 150, 362, 378, "Duct{}".format(side), f, "ceiling", **deco)
    # Frames and a light bar beside each doorway.
    for side, cx, width, height in ((1, -1300, 170, 300), (1, -700, 170, 300), (1, 200, 520, 330),
                                    (-1, -1300, 170, 300), (-1, -450, 360, 330), (-1, 450, 300, 330)):
        for edge in (-1, 1):
            x = cx + edge * (width / 2.0 + 7)
            box(x - 7, x + 7, side * 138, side * 150, 0, height + 14, "Jamb{}_{}_{}".format(side, cx, edge), f, "panel", **deco)
        box(cx - width / 2.0, cx + width / 2.0, side * 138, side * 150, height, height + 14, "Head{}_{}".format(side, cx), f, "panel", **deco)
        x = cx + width / 2.0 + 30
        strip(x, x + 9, side * 144, side * 150, 70, 270, "DoorBar{}_{}".format(side, cx), "e_white")
    # Ceiling beams.
    for x in range(-1450, 800, 300):
        box(x - 20, x + 20, -150, 150, 376, H, "HallBeam{}".format(x), f, "ceiling", **deco)
    for x in (-850, -250, 250, 650, 950, 1350, 1750):
        for y0, y1 in ((180, 700), (-700, -180)):
            box(x - 15, x + 15, y0, y1, 372, H, "Beam{}_{}".format(x, y0), f, "ceiling", **deco)
    # Wall screens and keypads.
    screen(-1596, -1590, -60, 60, 140, 230, "AftScreen")
    screen(-900, -700, -699, -694, 130, 250, "MapScreenL")
    screen(-200, 0, -699, -694, 130, 250, "MapScreenR")
    for y in (-470, 470):
        screen(830, 836, y - 90, y + 90, 140, 260, "BridgeScreen{}".format(y))
    for x in (-1190, -590, -240, 620):
        screen(x, x + 34, 146, 149, 120, 150, "Keypad{}".format(x))
    sign("337", -990, 146, 200, -90, 110, (70, 80, 95))
    sign("R-9", 826, -330, 200, 0, 90, (70, 80, 95))


def cockpit_piece(name, x, y, z, yaw, label, collision=True):
    """One of the Blender cockpit meshes; its slots are metal, dark and glow."""
    asset = unreal.load_asset(SHIP_DIR + "/" + name)
    actor = mesh(asset, unreal.Vector(x, y, z), unreal.Vector(1, 1, 1), None, label, "Bridge",
                 collision=collision, rot=unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    comp = actor.static_mesh_component
    mats = {"metal": M["panel"], "dark": M["fabric"] if name == "SM_PilotSeat" else M["trim"], "glow": M["e_cool"]}
    for index, slot in enumerate(comp.get_material_slot_names()):
        comp.set_material(index, mats[str(slot)])


def build_storage():
    """The storage locker at the front of the ship: stored furniture and lighting."""
    f = "Storage"
    box(920, 1080, 640, 700, 0, 230, "StorageLocker", f, "panel")
    for i, x in enumerate((924, 1004)):
        box(x, x + 72, 634, 640, 8, 222, "StorageDoor{}".format(i), f, "trim")
        strip(x + (60 if i == 0 else 6), x + (66 if i == 0 else 12), 630, 634, 90, 140, "StorageHandle{}".format(i), "e_white")
    strip(920, 1080, 636, 640, 224, 230, "StorageLamp")
    sign("STORAGE", 1000, 632, 258, -90, 22)
    station(1000, 590, "STORAGE", "Station_Storage", reach=170.0)
    light(1000, 540, 260, COOL, 3.0, 300, "Storage_Light")
    marker(1000, 640, 180, "STORE", "STORAGE", (0.25, 0.8, 1.0))


def build_bridge():
    # Cockpit: two pilot stations, a crew seat at the port instrument wall, one behind the pilots,
    # and canopy ribs over it all.
    for y in (-230, 230):
        cockpit_piece("SM_PilotConsole", 1735, y, 0, 0, "Console{}".format(y))
        cockpit_piece("SM_PilotSeat", 1625, y, 0, 0, "Seat{}".format(y))
        light(1680, y, 170, CYAN, 2.5, 260)
    cockpit_piece("SM_InstrumentPanel", 1100, -699, 0, -90, "InstrumentPanel")
    cockpit_piece("SM_PilotSeat", 1100, -560, 0, -90, "Seat_Engineer")
    cockpit_piece("SM_PilotSeat", 1380, 430, 0, 0, "Seat_Crew")
    light(1100, -600, 260, CYAN, 3.0, 320, "Panel_Light")
    for x in (1270, 1620, 1975):
        cockpit_piece("SM_CanopyRib", x, 0, 0, 0, "Rib_Canopy{}".format(x), collision=False)
    for side in (1, -1):
        box(1270, 1975, side * 668, side * 690, 296, 316, "Canopy_Rail{}".format(side), "Bridge", "panel", collision=False)
    for y in (-400, 0, 400):
        strip(900, 1900, y - 3, y + 3, H - 4, H - 1, "Bridge_Ceil{}".format(y))
    for x in (1050, 1600):
        for y in (-350, 350):
            light(x, y, 330, COOL, 8.0, 700, "Bridge_Light{}_{}".format(x, y))
    sign("BRIDGE", 796, 0, 372, 180, 26)
    for y in (0, -200, 200):
        start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(1100, y, 98), unreal.Rotator(0, 0, 0))
        start.set_editor_property("player_start_tag", "Bridge")
        place(start, "Start_Bridge{}".format(y), "Gameplay")


def build_ladder():
    """The ladder at the back of the hallway, down through the hatch."""
    f = "Ladder"
    x0, x1, half = HATCH
    for side in (1, -1):
        box(-1560, -1548, side * 38, side * 48, LOWER, 100, "Ladder_Rail{}".format(side), f, "panel", collision=False)
        strip(x0, x1, side * half, side * (half + 5), 0, 3, "Hatch_Edge{}".format(side), "e_red")
    strip(x1, x1 + 5, -half - 5, half + 5, 0, 3, "Hatch_Edge_Front", "e_red")
    for z in range(LOWER + 30, 30, 36):
        box(-1558, -1550, -38, 38, z, z + 6, "Ladder_Rung{}".format(z), f, "trim", collision=False)
    ladder = actors.spawn_actor_from_class(unreal.PressureLadder, unreal.Vector(-1500, 0, LOWER), unreal.Rotator(0, 0, 0))
    ladder.set_editor_property("height", -float(LOWER))
    place(ladder, "Ladder", "Gameplay")
    sign("LOWER DECK", -1596, 0, 290, 0, 24)
    sign("UPPER DECK", -1596, 200, LOWER + 300, 0, 24)  # beside the rungs, not behind them


def build_lower_deck():
    f = "LowerDeck"
    box(-1630, 1630, -480, 480, LOWER - 40, LOWER, "Lower_Floor", f, "floor")
    # Ceiling skin under the main floor, with the same hatch.
    x0, x1, half = HATCH
    box(-1600, x0, -450, 450, -46, -40, "Ceiling_Lower_Aft", f, "ceiling")
    box(x1, 1600, -450, 450, -46, -40, "Ceiling_Lower", f, "ceiling")
    for side in (1, -1):
        box(x0, x1, side * half, side * 450, -46, -40, "Ceiling_Lower_Hatch{}".format(side), f, "ceiling")
        box(-1600, 1600, side * 450, side * 480, LOWER, -40, "Lower_Wall{}".format(side), f)
        strip(-1580, 1580, side * 446, side * 450, LOWER + 2, LOWER + 5, "Lower_Line{}".format(side))
        box(1600, 1630, side * 250, side * 480, LOWER, -40, "Lower_Front{}".format(side), f)
    box(-1630, -1600, -480, 480, LOWER, -40, "Lower_Aft", f)
    box(1600, 1630, -250, 250, -90, -40, "Lower_Front_Head", f)
    for x in range(-1300, 1600, 400):
        strip(x, x + 120, -4, 4, -50, -47, "Lower_Lamp{}".format(x), "e_white")
        light(x + 60, 0, -100, COOL, 8.0, 620, "Lower_Light{}".format(x))
        for side in (1, -1):
            box(x - 60, x - 42, side * 438, side * 450, LOWER, -46, "Lower_Rib{}_{}".format(side, x), f, "trim", collision=False)
    light(-1480, 0, -100, COOL, 6.0, 420, "Ladder_Light")

    # Workshop on the port wall, showing the real item models.
    box(-420, -160, -450, -385, LOWER, LOWER + 90, "ArmoryBench", "Armory", "trim")
    box(-430, -150, -450, -440, LOWER + 100, LOWER + 300, "ArmoryRack", "Armory", "ceiling")
    for i, x in enumerate((-370, -290, -210)):
        for kind, z, s in (("Yoyo", 240, 5.0), ("Grapple", 150, 3.0)):
            item = unreal.load_asset("/Game/Pressure/Weapons/{0}/SM_{0}_L{1}".format(kind, i + 1))
            mesh(item, unreal.Vector(x, -426, LOWER + z), unreal.Vector(s, s, s), None, "{}_L{}".format(kind, i + 1), "Armory",
                 collision=False)
        strip(x - 30, x + 30, -440, -436, LOWER + 292, LOWER + 297, "ArmoryLamp{}".format(i), "e_white")
    sign("WORKSHOP", -290, -436, LOWER + 322, 90, 22)
    station(-290, -350, "WORKSHOP", "Station_Workshop", z=LOWER)
    light(-290, -340, LOWER + 270, CYAN, 4.0, 340, "Armory_Light")

    # Cargo access: the big shuttered doors on the starboard side, with crates waiting.
    for i, x in enumerate((220, 510)):
        box(x, x + 270, 442, 450, LOWER, LOWER + 270, "Cargo_Door{}".format(i), f, "trim")
        for z in (60, 140, 220):
            box(x + 12, x + 258, 438, 442, LOWER + z, LOWER + z + 10, "Cargo_Slat{}_{}".format(i, z), f, "panel", collision=False)
    for x in (206, 498, 790):
        strip(x, x + 10, 436, 442, LOWER, LOWER + 280, "Cargo_Warn{}".format(x), "e_red")
    sign("CARGO ACCESS", 505, 436, LOWER + 312, -90, 28)
    for i, (x, y, z, s) in enumerate(((860, 320, 0, 110), (990, 350, 0, 90), (880, 340, 110, 70), (-760, 330, 0, 100), (-900, 340, 0, 90))):
        box(x, x + s, y, y + s, LOWER + z, LOWER + z + s, "Cargo_Crate{}".format(i), f, "trim")
    light(505, 300, -110, WARM, 5.0, 480, "Cargo_Light")


def build_ramp():
    """The front ramp: shut in orbit, lowered through the hull when the ship is docked."""
    f = "Ramp"
    for side in (1, -1):
        strip(1590, 1600, side * 250, side * 262, LOWER, -90, "Ramp_Warn{}".format(side), "e_red")
    sign("FRONT RAMP", 1594, 0, -68, 180, 26)
    light(1450, 0, -110, WARM, 5.0, 460, "Ramp_Light")
    if not DOCKED:
        box(1604, 1626, -250, 250, LOWER, -90, "Ramp_Door", f, "trim")
        for z in (80, 160, 240):
            box(1600, 1604, -236, 236, LOWER + z, LOWER + z + 8, "Ramp_Door_Bar{}".format(z), f, "panel", collision=False)
        return
    angle = math.atan2(RAMP_DROP, RAMP_RUN)
    length = math.hypot(RAMP_RUN, RAMP_DROP)
    tilt = unreal.Rotator(roll=0, pitch=-math.degrees(angle), yaw=0)

    def slab(y0, width, height, lift, label, mat, collision=True):
        # The cube pivots on its low corner: put its top face `lift` above the slope.
        down = height - lift
        origin = unreal.Vector(1600 - math.sin(angle) * down, y0, LOWER - math.cos(angle) * down)
        mesh(CUBE, origin, unreal.Vector(length / 100.0, width / 100.0, height / 100.0), M[mat], label, f,
             collision=collision, shadows=False, rot=tilt)

    slab(-250, 500, 24, 0, "Ramp_Deck", "floor")
    for side, y0 in ((1, 238), (-1, -250)):
        slab(y0, 12, 4, 4, "Ramp_Edge{}".format(side), "e_cool", collision=False)
    light(1600 + RAMP_RUN / 2, 0, -300, COOL, 8.0, 700, "Ramp_Down_Light")


def build_zone():
    """Marks the ship's interior: you walk slower inside (PressureMovementComponent::ShipWalkSpeed)."""
    zone = actors.spawn_actor_from_class(unreal.PressureMapZone, unreal.Vector(200, 0, 0), unreal.Rotator(0, 0, 0))
    zone.set_editor_property("extent", unreal.Vector(1830, 730, 440))
    zone.set_editor_property("zone_name", "YOUR SHIP")
    zone.set_editor_property("sector_code", "SHIP")
    zone.set_editor_property("level", "DOCKED" if DOCKED else "IN ORBIT")
    place(zone, "Zone_Ship", "Gameplay")


def build_interior():
    for step in (build_shell, build_walls, build_bedrooms, build_map_room, build_stations, build_storage,
                 build_bridge, build_detail, build_ladder, build_lower_deck, build_ramp, build_zone):
        step()


def load_materials():
    """The materials a previous run of this script made, without rebuilding them."""
    for key, name in (("floor", "Floor"), ("wall", "Wall"), ("panel", "Panel"), ("trim", "Trim"), ("ceiling", "Ceiling"),
                      ("fabric", "Fabric"), ("pillow", "Pillow"), ("hull", "Hull"), ("suit_vesper", "SuitVesper"),
                      ("suit_loom", "SuitLoom"), ("suit_brace", "SuitBrace"), ("door", "Door"), ("screen", "Screen")):
        M[key] = unreal.load_asset(SHIP_DIR + "/M_SH_" + name)
    for key, name in (("e_cool", "E_Cool"), ("e_white", "E_White"), ("e_screen", "E_Screen"), ("e_red", "E_Red"),
                      ("e_engine", "E_Engine"), ("glass", "Glass")):
        M[key] = unreal.load_asset(MAT_DIR + "/MI_SH_" + name)
    missing = [key for key, asset in M.items() if not asset]
    if missing:
        raise RuntimeError("Run build_ship_hub.py first, missing materials: {}".format(missing))


def build_docked_exposure():
    """The ship is lit for its own fixed exposure; without this the match map's blows it out."""
    ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(200, 0, 0))
    ppv.set_actor_scale3d(unreal.Vector(18.3, 7.3, 4.4))  # the spawned box is 200 cm across
    ppv.set_editor_property("unbound", False)
    ppv.set_editor_property("priority", 1.0)
    ppv.set_editor_property("blend_radius", 150.0)
    place(ppv, "ShipExposure", "Lighting")
    set_exposure(ppv)


def build_docked(offset):
    """The same ship built into the open level, ramp down, moved by offset. For build_reactor_map.py."""
    global DOCKED
    DOCKED = True
    load_materials()
    before = {a.get_path_name() for a in actors.get_all_level_actors()}
    build_interior()
    build_docked_exposure()
    hull = unreal.load_asset(SHIP_DIR + "/SM_ShipHull")
    mesh(hull, unreal.Vector(0, 0, 0), unreal.Vector(1, 1, 1), M["hull"], "Hull", "Exterior", collision=False, shadows=False)
    ship = [a for a in actors.get_all_level_actors() if a.get_path_name() not in before]
    for actor in ship:
        actor.set_actor_location(actor.get_actor_location() + offset, False, True)
        label = actor.get_actor_label()
        actor.set_folder_path("DockedShip/{}".format(actor.get_folder_path()))
        if label.startswith(("Ceiling", "Hull", "Beam", "HallBeam", "Rib_Canopy", "Canopy")):  # keep the minimap see-through
            actor.set_editor_property("tags", [unreal.Name("MinimapHide")])
    unreal.log_warning("SHIP docked at {} with {} actors".format(offset, len(ship)))


def build_space(planet_tex, star_tex, planet_mesh, hull_mesh):
    stars = custom_material("M_SH_Stars", star_tex, "return Tex * 1.6;", two_sided=True)
    surface_mat = custom_material("M_SH_Planet", planet_tex, """
float d = saturate(dot(N, normalize(float3(-0.55, 0.55, 0.45))));
float rim = pow(1.0 - saturate(dot(N, V)), 2.5);
return Tex * (0.03 + 1.25 * d) + float3(0.12, 0.42, 1.0) * rim * (0.15 + d);
""")
    halo = custom_material("M_SH_Atmosphere", None, """
float c = saturate(dot(N, V));
float a = pow(saturate(c / 0.26), 2.0) * (1.0 - saturate((c - 0.26) / 0.3));
float d = saturate(dot(N, normalize(float3(-0.55, 0.55, 0.45))) + 0.35);
return float3(0.15, 0.5, 1.0) * a * d * 1.3;
""", additive=True)
    centre = unreal.Vector(120000, -22000, -17000)
    for label, asset, loc, s, mat in (("Planet", planet_mesh, centre, 460.0, surface_mat),
                                      ("Atmosphere", planet_mesh, centre, 475.0, halo),
                                      ("Stars", planet_mesh, unreal.Vector(0, 0, 0), 4000.0, stars)):
        mesh(asset, loc, unreal.Vector(s, s, s), mat, label, "Space", collision=False, shadows=False)

    mesh(hull_mesh, unreal.Vector(0, 0, 0), unreal.Vector(1, 1, 1), M["hull"], "Hull", "Exterior", collision=False, shadows=False)
    for side in (1, -1):
        y = side * 1500
        box(-2620, -2600, y - 150, y + 150, -40, 220, "Engine{}".format(side), "Exterior", "e_engine", collision=False, shadows=False)
        strip(-1700, 900, side * 998, side * 1004, 150, 165, "Hull_Line{}".format(side))

    # A low sun for the hull outside.
    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 3000), unreal.Rotator(roll=0, pitch=-35, yaw=-35))
    sun.light_component.set_intensity(6.0)
    sun.light_component.set_light_color(_lc((1.0, 0.93, 0.85)))
    sun.light_component.set_editor_property("forward_shading_priority", 1)
    place(sun, "Sun", "Lighting")
    fill = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 3200), unreal.Rotator(roll=0, pitch=-20, yaw=50))
    fill.light_component.set_intensity(2.0)
    fill.light_component.set_light_color(_lc((0.4, 0.6, 1.0)))
    place(fill, "PlanetFill", "Lighting")


def build_post():
    ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_editor_property("unbound", True)
    place(ppv, "PostProcess", "Lighting")
    set_exposure(ppv)


def set_exposure(ppv):
    s = ppv.settings
    # Fixed exposure: no pumping when you look from the dark ship at the bright planet.
    # Tune from an in-game screenshot; editor scene captures come out about 2.5 stops darker.
    for name, value in (("auto_exposure_min_brightness", 0.0), ("auto_exposure_max_brightness", 0.0),
                        ("auto_exposure_bias", -1.6), ("bloom_intensity", 0.7), ("vignette_intensity", 0.25),
                        ("motion_blur_amount", 0.0)):
        s.set_editor_property("override_" + name, True)
        s.set_editor_property(name, value)
    ppv.set_editor_property("settings", s)


def main():
    planet_tex = import_file("T_Planet.png", "T_Planet")
    star_tex = import_file("T_Stars.png", "T_Stars")
    planet_mesh = import_file("SM_Planet.fbx", "SM_Planet", mesh_options())
    hull_mesh = import_file("SM_ShipHull.fbx", "SM_ShipHull", mesh_options())
    for name in ("SM_PilotSeat", "SM_PilotConsole", "SM_InstrumentPanel", "SM_CanopyRib"):
        import_file(name + ".fbx", name, mesh_options())
    wake = import_file("A_WakeUp.fbx", "A_WakeUp", anim_options())
    unreal.log_warning("SHIP wake-up clip {:.2f} s".format(wake.get_play_length()))
    unreal.log_warning("SHIP planet bounds {} hull bounds {}".format(planet_mesh.get_bounds().box_extent, hull_mesh.get_bounds().box_extent))
    build_materials()

    if eal.does_asset_exist(MAP_PATH):
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
        eal.delete_asset(MAP_PATH)
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)

    build_interior()
    build_space(planet_tex, star_tex, planet_mesh, hull_mesh)
    build_post()

    settings = world.get_world_settings() if hasattr(world, "get_world_settings") else world.k2_get_world_settings()
    settings.set_editor_property("default_game_mode", unreal.PressureShipGameMode.static_class())
    settings.set_editor_property("kill_z", -3000.0)
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH):
        raise RuntimeError("Saving {} failed".format(MAP_PATH))
    unreal.log_warning("SHIP saved {} with {} actors".format(MAP_PATH, len(actors.get_all_level_actors())))


if __name__ == "__main__":
    main()
