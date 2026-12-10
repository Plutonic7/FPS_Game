"""
Generates /Game/Maps/Lvl_ShipHub, the player's ship in orbit (Plan.md section 11), and imports its
art from ArtSource/Ship into /Game/Pressure/Ship. Edit this script, not the map, and re-run it:

  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<path to this file> -unattended -nullrhi

Uses the emissive / glass master materials made by build_reactor_map.py.

Interior (cm, floor top Z 0, ceiling Z 400, +X = forward, +Y = starboard):
  bridge          X  800..2000, Y -700..700   windows onto the planet
  hallway         X -1600..800, Y -150..150
  bedroom 0 / 2   starboard side, X -1600..-1000 and -1000..-400
  bedroom 1       port side, X -1600..-1000
  map room        port side, X -1000..100     the launch table (force start)
  training bay    port side, X 100..800
  customization   starboard side, X -400..800
"""
import os

import unreal

MAP_PATH = "/Game/Maps/Lvl_ShipHub"
SHIP_DIR = "/Game/Pressure/Ship"
MAT_DIR = "/Game/Pressure/Maps/Materials"
SRC = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Ship")

CUBE = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cube")          # 100 cm, pivot at min corner
CYLINDER = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cylinder")  # r 50, h 100, pivot at bottom centre
GRID = unreal.load_asset("/Game/LevelPrototyping/Materials/M_PrototypeGrid")

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
M = {}

H = 400  # ceiling
LIGHT_SCALE = 5.0  # dim, but readable at the fixed exposure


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


def surface(name, color, rough, grid=0.7):
    mi = _instance(name, GRID)
    for p, v in (("SurfaceColor", 1.0), ("TopSurfaceColor", 1.0), ("GridColor", grid), ("TopGridColor", grid),
                 ("SubGridColor", grid + 0.2), ("TopSubGridGridColor", grid + 0.2)):
        mel.set_material_instance_vector_parameter_value(mi, p, _lc([c * v for c in color]))
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
    eal.save_loaded_asset(mi)
    return mi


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
    M["floor"] = surface("MI_SH_Floor", [0.04, 0.043, 0.05], 0.2)
    M["wall"] = surface("MI_SH_Wall", [0.085, 0.09, 0.1], 0.5)
    M["trim"] = surface("MI_SH_Trim", [0.022, 0.023, 0.027], 0.3, grid=0.9)
    M["panel"] = surface("MI_SH_Panel", [0.14, 0.15, 0.165], 0.4)
    M["fabric"] = surface("MI_SH_Fabric", [0.09, 0.1, 0.13], 0.9, grid=0.95)
    M["hull"] = surface("MI_SH_Hull", [0.07, 0.075, 0.085], 0.32, grid=0.55)
    M["e_cool"] = glow("MI_SH_E_Cool", "M_PX_Emissive", [0.35, 0.65, 1.0], 2.0)
    M["e_white"] = glow("MI_SH_E_White", "M_PX_Emissive", [0.8, 0.88, 1.0], 1.4)
    M["e_screen"] = glow("MI_SH_E_Screen", "M_PX_Emissive", [0.04, 0.2, 0.4], 0.45)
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


def sign(text, x, y, z, yaw, size=30.0, color=(150, 210, 235)):
    actor = actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    tr = actor.text_render
    tr.set_text(text)
    tr.set_world_size(size)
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


COOL = (0.55, 0.7, 1.0)
WARM = (1.0, 0.8, 0.6)
CYAN = (0.3, 0.85, 1.0)


# ================================================================ the ship

def build_shell():
    box(-1630, 2030, -730, 730, -40, 0, "Floor", "Shell", "floor")
    box(-1630, 2030, -730, 730, H, H + 40, "Ceiling", "Shell", "trim")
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
    # Bridge bulkhead with a wide arch.
    for side in (1, -1):
        box(800, 830, side * 250, side * 700, 0, H, "Bulkhead{}".format(side), "Walls")
        strip(796, 834, side * 246, side * 250, 0, 340, "Arch{}".format(side))
    box(800, 830, -250, 250, 340, H, "Bulkhead_Top", "Walls")
    # Floor and ceiling light lines down the hallway.
    for y in (-146, 142):
        strip(-1580, 790, y, y + 4, 2, 5, "Hall_FloorLine{}".format(y))
    for x in range(-1500, 800, 300):
        strip(x, x + 120, -4, 4, H - 4, H - 1, "Hall_Ceil{}".format(x), "e_white")
        light(x + 60, 0, H - 50, COOL, 9.0, 450)


def build_bedrooms():
    rooms = ((0, -1300, 1), (1, -1300, -1), (2, -700, 1))
    for index, x, side in rooms:
        yaw = -90 if side > 0 else 90  # standing up you face the door
        # Bed behind the standing spot: 100 deep x 220 long x 50 high.
        box(x - 110, x + 110, side * 580, side * 690, 0, 36, "Bed{}_Frame".format(index), "Bedrooms", "trim")
        box(x - 105, x + 105, side * 582, side * 686, 36, 50, "Bed{}_Mattress".format(index), "Bedrooms", "fabric")
        box(x - 100, x - 55, side * 600, side * 668, 50, 60, "Bed{}_Pillow".format(index), "Bedrooms", "panel")
        strip(x - 110, x + 110, side * 578, side * 580, 4, 8, "Bed{}_Glow".format(index))
        strip(x - 200, x + 200, side * 696, side * 700, 230, 236, "Bed{}_WallLight".format(index))
        box(x + 170, x + 270, side * 200, side * 330, 0, 90, "Bed{}_Locker".format(index), "Bedrooms", "panel")
        light(x, side * 450, 300, COOL, 12.0, 520, "Bedroom{}_Light".format(index), shadows=True)
        light(x, side * 660, 215, WARM, 3.0, 260, "Bedroom{}_Warm".format(index))

        # Capsule radius 55: spawn clear of the bed.
        start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(x, side * 520, 98), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
        start.set_editor_property("player_start_tag", "Bedroom{}".format(index))
        place(start, "Start_Bedroom{}".format(index), "Gameplay")

        door = actors.spawn_actor_from_class(unreal.PressureShipDoor, unreal.Vector(x, side * 165, 0), unreal.Rotator(0, 0, 0))
        door.set_editor_property("bedroom_index", index)
        door.get_editor_property("root_component")
        for comp in door.get_components_by_class(unreal.StaticMeshComponent):
            comp.set_material(0, M["panel"])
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
    table = actors.spawn_actor_from_class(unreal.PressureLaunchTable, unreal.Vector(x, y, 0), unreal.Rotator(0, 0, 0))
    place(table, "LaunchTable", "Gameplay")
    sign("MAP ROOM", x, -184, 365, 90, 26)
    sign("DESTINATION\nVESPER REACTOR-9", x, -694, 260, 90, 30)
    strip(-940, 40, -700, -696, 190, 193, "Map_WallLine")
    light(x, y, 330, CYAN, 10.0, 560, "Map_Light", shadows=True)
    light(x, y, 150, CYAN, 4.0, 300, "Map_Holo")


def build_stations():
    # Customization (starboard): placeholders until the loadout screens exist.
    for x, text in ((-180, "CLASSES"), (200, "WEAPONS &\nATTACHMENTS"), (580, "SKILLS &\nEQUIPMENT")):
        box(x - 90, x + 90, 620, 690, 0, 95, "Station{}".format(x), "Stations", "panel")
        box(x - 80, x + 80, 694, 698, 130, 290, "Station{}_Screen".format(x), "Stations", "e_screen", shadows=False)
        sign(text, x, 692, 210, -90, 24, (225, 240, 255))
        light(x, 540, 250, CYAN, 4.0, 330)
    sign("LOADOUT BAY", 200, 146, 365, -90, 26)
    light(200, 380, 340, COOL, 10.0, 600)
    # Training bay (port): the dummy is a stand-in until weapons can hit it.
    cyl(450, -560, 0, 45, 8, "Dummy_Base", "Stations", "trim")
    cyl(450, -560, 8, 9, 70, "Dummy_Post", "Stations", "trim")
    cyl(450, -560, 78, 30, 80, "Dummy_Torso", "Stations", "panel")
    cyl(450, -560, 162, 17, 30, "Dummy_Head", "Stations", "panel")
    strip(240, 660, -400, -394, 0, 2, "Range_Line", "e_white")
    sign("TRAINING BAY", 450, -184, 365, 90, 26)
    light(450, -480, 330, WARM, 9.0, 520, "Training_Light", shadows=True)


def build_bridge():
    for y in (-280, 280):
        box(1700, 1800, y - 130, y + 130, 0, 75, "Console{}".format(y), "Bridge", "panel")
        box(1700, 1760, y - 120, y + 120, 75, 80, "Console{}_Screen".format(y), "Bridge", "e_screen", shadows=False)
        cyl(1580, y, 0, 14, 45, "Seat{}_Post".format(y), "Bridge", "trim")
        box(1540, 1620, y - 40, y + 40, 45, 60, "Seat{}".format(y), "Bridge", "fabric")
        box(1530, 1548, y - 40, y + 40, 60, 140, "Seat{}_Back".format(y), "Bridge", "fabric")
        light(1720, y, 140, CYAN, 2.5, 260)
    for y in (-400, 0, 400):
        strip(900, 1900, y - 3, y + 3, H - 4, H - 1, "Bridge_Ceil{}".format(y))
    for x in (1050, 1600):
        for y in (-350, 350):
            light(x, y, 330, COOL, 11.0, 750, "Bridge_Light{}_{}".format(x, y))
    sign("BRIDGE", 796, 0, 372, 180, 26)
    for y in (0, -200, 200):
        start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(1100, y, 98), unreal.Rotator(0, 0, 0))
        start.set_editor_property("player_start_tag", "Bridge")
        place(start, "Start_Bridge{}".format(y), "Gameplay")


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
    sun.light_component.set_intensity(2.5)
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
    s = ppv.settings
    # Fixed exposure: no pumping when you look from the dark ship at the bright planet.
    for name, value in (("auto_exposure_min_brightness", 0.0), ("auto_exposure_max_brightness", 0.0),
                        ("auto_exposure_bias", 0.6), ("bloom_intensity", 0.7), ("vignette_intensity", 0.4),
                        ("motion_blur_amount", 0.0)):
        s.set_editor_property("override_" + name, True)
        s.set_editor_property(name, value)
    ppv.set_editor_property("settings", s)


def main():
    planet_tex = import_file("T_Planet.png", "T_Planet")
    star_tex = import_file("T_Stars.png", "T_Stars")
    planet_mesh = import_file("SM_Planet.fbx", "SM_Planet", mesh_options())
    hull_mesh = import_file("SM_ShipHull.fbx", "SM_ShipHull", mesh_options())
    wake = import_file("A_WakeUp.fbx", "A_WakeUp", anim_options())
    unreal.log_warning("SHIP wake-up clip {:.2f} s".format(wake.get_play_length()))
    unreal.log_warning("SHIP planet bounds {} hull bounds {}".format(planet_mesh.get_bounds().box_extent, hull_mesh.get_bounds().box_extent))
    build_materials()

    if eal.does_asset_exist(MAP_PATH):
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
        eal.delete_asset(MAP_PATH)
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)

    build_shell()
    build_walls()
    build_bedrooms()
    build_map_room()
    build_stations()
    build_bridge()
    build_space(planet_tex, star_tex, planet_mesh, hull_mesh)
    build_post()

    settings = world.get_world_settings() if hasattr(world, "get_world_settings") else world.k2_get_world_settings()
    settings.set_editor_property("default_game_mode", unreal.PressureShipGameMode.static_class())
    settings.set_editor_property("kill_z", -3000.0)
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH):
        raise RuntimeError("Saving {} failed".format(MAP_PATH))
    unreal.log_warning("SHIP saved {} with {} actors".format(MAP_PATH, len(actors.get_all_level_actors())))


main()
