"""
Generates /Game/Maps/Lvl_VesperReactor: the PRESSURE match map, a round arena blockout.
Edit this script, not the map, and re-run it to rebuild:

  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<path to this file> -unattended -nullrhi

VESPER REACTOR-9: an abandoned, overgrown reactor atrium open to a red sky, 60 m across.
Three levels (floor, mid ring 4.5 m, top walk 9 m) plus a ring hung over the caged sphere in the
middle; two curved tracks, curved ramps, cover cubes, four floor jump pads. A ship from
build_ship_hub.py (run that first) is docked at the west (ALPHA, cyan) and east (OMEGA, red) ends;
everyone spawns aboard the west one. Arena fight only: no objectives or match phases.

Metrics (walk 650, gravity 0.65): double jump about 4.2 m, mantle 2 m, grapple 35 m, capsule radius 55.
"""
import importlib.util
import math
import os
import random

import unreal

MAP_PATH = "/Game/Maps/Lvl_VesperReactor"
MAT_DIR = "/Game/Pressure/Maps/Materials"

CUBE = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cube")          # 100 cm, pivot at min corner
RAMP = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Ramp")          # 100 cm wedge, high edge at y=0, falls toward +y
CYLINDER = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cylinder")  # r 50, h 100, pivot at bottom centre
JUMP_PAD = unreal.load_asset("/Game/LevelPrototyping/Interactable/JumpPad/BP_JumpPad").generated_class()
GAME_MODE = unreal.load_asset("/Game/FirstPerson/Blueprints/BP_FirstPersonGameMode").generated_class()
GRID = unreal.load_asset("/Game/LevelPrototyping/Materials/M_PrototypeGrid")

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary

P1 = "Phase1Only"
P2 = "Phase2Only"
HIDE = "MinimapHide"

# ================================================================ materials

def _master(name, kind):
    path = MAT_DIR + "/" + name
    if eal.does_asset_exist(path):
        return unreal.load_asset(path)
    m = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if kind in ("emissive", "additive"):
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        if kind == "additive":
            m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
        col = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 0)
        col.set_editor_property("parameter_name", "Color")
        col.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
        inten = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 200)
        inten.set_editor_property("parameter_name", "Intensity")
        inten.set_editor_property("default_value", 5.0)
        mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 100)
        mel.connect_material_expressions(col, "", mul, "A")
        mel.connect_material_expressions(inten, "", mul, "B")
        mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:  # glass
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        col = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 0)
        col.set_editor_property("parameter_name", "Color")
        col.set_editor_property("default_value", unreal.LinearColor(0.05, 0.08, 0.1, 1))
        op = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 200)
        op.set_editor_property("parameter_name", "Opacity")
        op.set_editor_property("default_value", 0.18)
        rough = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -500, 300)
        rough.set_editor_property("r", 0.04)
        mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
        mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def _instance(name, parent):
    path = MAT_DIR + "/" + name
    if eal.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        mi = tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    return mi


def _lc(c, a=1.0):
    return unreal.LinearColor(c[0], c[1], c[2], a)


def surface(name, color, top=None, rough=0.8, grid=0.6):
    """A tinted prototype-grid instance. grid scales the line colour relative to the surface."""
    mi = _instance(name, GRID)
    top = top or color
    mel.set_material_instance_vector_parameter_value(mi, "SurfaceColor", _lc(color))
    mel.set_material_instance_vector_parameter_value(mi, "TopSurfaceColor", _lc(top))
    mel.set_material_instance_vector_parameter_value(mi, "GridColor", _lc([v * grid for v in color]))
    mel.set_material_instance_vector_parameter_value(mi, "SubGridColor", _lc([v * (grid + 0.25) for v in color]))
    mel.set_material_instance_vector_parameter_value(mi, "TopGridColor", _lc([v * grid for v in top]))
    mel.set_material_instance_vector_parameter_value(mi, "TopSubGridGridColor", _lc([v * (grid + 0.25) for v in top]))
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
    eal.save_loaded_asset(mi)
    return mi


def glow(name, parent, color, intensity):
    mi = _instance(name, parent)
    mel.set_material_instance_vector_parameter_value(mi, "Color", _lc(color))
    mel.set_material_instance_scalar_parameter_value(mi, "Intensity", intensity)
    eal.save_loaded_asset(mi)
    return mi


def build_materials():
    em = _master("M_PX_Emissive", "emissive")
    add = _master("M_PX_Additive", "additive")
    gl = _master("M_PX_Glass", "glass")
    M = {}
    # Surfaces (base colours are linear).
    M["concrete"] = surface("MI_PX_Concrete", [0.06, 0.06, 0.065], [0.05, 0.05, 0.055])
    M["steel"] = surface("MI_PX_Steel", [0.045, 0.055, 0.07], [0.04, 0.05, 0.06], rough=0.45)
    M["wet"] = surface("MI_PX_WetFloor", [0.025, 0.03, 0.035], [0.02, 0.025, 0.03], rough=0.08, grid=0.4)
    M["canyonfloor"] = surface("MI_PX_CanyonFloor", [0.015, 0.035, 0.04], [0.012, 0.03, 0.035], rough=0.06, grid=0.5)
    M["teal"] = surface("MI_PX_TealWall", [0.02, 0.07, 0.075], [0.02, 0.06, 0.065], rough=0.55)
    M["rust"] = surface("MI_PX_Rust", [0.09, 0.04, 0.02], [0.08, 0.035, 0.018], rough=0.6)
    M["grate"] = surface("MI_PX_Grate", [0.05, 0.045, 0.04], [0.06, 0.05, 0.04], rough=0.5, grid=0.3)
    M["moss"] = surface("MI_PX_Overgrowth", [0.03, 0.08, 0.02], [0.04, 0.1, 0.025], rough=0.9)
    M["hazard"] = surface("MI_PX_Hazard", [0.3, 0.19, 0.01], [0.3, 0.19, 0.01], rough=0.5, grid=0.85)
    M["retract"] = surface("MI_PX_RetractPlate", [0.05, 0.05, 0.055], [0.11, 0.06, 0.02], rough=0.35, grid=0.5)
    M["west"] = surface("MI_PX_TeamWest", [0.02, 0.05, 0.09], [0.02, 0.045, 0.08], rough=0.5)
    M["east"] = surface("MI_PX_TeamEast", [0.09, 0.02, 0.025], [0.08, 0.02, 0.022], rough=0.5)
    M["dark"] = surface("MI_PX_Silhouette", [0.008, 0.008, 0.01], rough=1.0, grid=0.9)
    # Emissive (opaque, unlit).
    M["e_orange"] = glow("MI_PX_E_ReactorOrange", em, [1.0, 0.35, 0.05], 25.0)
    M["e_teal"] = glow("MI_PX_E_Teal", em, [0.1, 0.9, 0.85], 6.0)
    M["e_white"] = glow("MI_PX_E_Strip", em, [0.85, 0.9, 1.0], 6.0)
    M["e_red"] = glow("MI_PX_E_Red", em, [1.0, 0.05, 0.03], 10.0)
    M["e_blue"] = glow("MI_PX_E_ScreenBlue", em, [0.15, 0.5, 1.0], 0.6)
    M["e_purple"] = glow("MI_PX_E_Purple", em, [0.6, 0.15, 1.0], 5.0)
    M["e_yellow"] = glow("MI_PX_E_Yellow", em, [1.0, 0.75, 0.1], 6.0)
    M["e_green"] = glow("MI_PX_E_Grow", em, [0.5, 1.0, 0.2], 5.0)
    M["e_west"] = glow("MI_PX_E_West", em, [0.15, 0.7, 1.0], 10.0)
    M["e_east"] = glow("MI_PX_E_East", em, [1.0, 0.12, 0.18], 10.0)
    M["e_track"] = glow("MI_PX_E_Track", em, [1.0, 0.45, 0.08], 8.0)
    # Additive (beams, water, shields, hard light).
    M["a_beam"] = glow("MI_PX_A_BeamBlue", add, [0.2, 0.55, 1.0], 1.5)
    M["a_loot"] = glow("MI_PX_A_BeamPurple", add, [0.6, 0.2, 1.0], 1.5)
    M["a_water"] = glow("MI_PX_A_Water", add, [0.25, 0.45, 0.6], 0.35)
    M["a_hard"] = glow("MI_PX_A_HardLight", add, [0.1, 0.8, 1.0], 1.5)
    M["a_west"] = glow("MI_PX_A_ShieldWest", add, [0.1, 0.5, 1.0], 0.6)
    M["a_east"] = glow("MI_PX_A_ShieldEast", add, [1.0, 0.1, 0.15], 0.6)
    M["a_sky"] = glow("MI_PX_A_SkyShaft", add, [1.0, 0.35, 0.15], 0.15)
    gi = _instance("MI_PX_Glass", gl)
    mel.set_material_instance_vector_parameter_value(gi, "Color", _lc([0.04, 0.07, 0.08]))
    mel.set_material_instance_scalar_parameter_value(gi, "Opacity", 0.15)
    eal.save_loaded_asset(gi)
    M["glass"] = gi
    return M


M = {}

# ================================================================ geometry helpers

def _finish(actor, label, folder, tags, mobile):
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    if tags:
        actor.set_editor_property("tags", [unreal.Name(t) for t in tags])
    if mobile or (tags and (P1 in tags or P2 in tags)):
        root = actor.get_editor_property("root_component")
        if root:
            root.set_mobility(unreal.ComponentMobility.MOVABLE)
    return actor


def _mesh(mesh, loc, rot, scale, mat, label, folder, collision=True, tags=None, shadows=True, mobile=False):
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot)
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_world_scale3d(scale)
    if mat:
        comp.set_material(0, mat)
    if not collision:
        comp.set_collision_profile_name("NoCollision")  # the profile is what survives saving
    if not shadows:
        comp.set_editor_property("cast_shadow", False)
    return _finish(actor, label, folder, tags, mobile)


def box(x0, x1, y0, y1, z0, z1, label, folder, mat="concrete", **kw):
    """Axis-aligned box from min to max corner."""
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    return _mesh(CUBE, unreal.Vector(x0, y0, z0), unreal.Rotator(0, 0, 0),
                 unreal.Vector((x1 - x0) / 100.0, (y1 - y0) / 100.0, (z1 - z0) / 100.0),
                 M[mat] if isinstance(mat, str) else mat, label, folder, **kw)


def strip(x0, x1, y0, y1, z0, z1, label, folder, mat, **kw):
    """Decorative box: no collision, no shadow."""
    kw.setdefault("collision", False)
    kw.setdefault("shadows", False)
    return box(x0, x1, y0, y1, z0, z1, label, folder, mat, **kw)


def cyl(x, y, z, r, h, label, folder, mat="steel", **kw):
    return _mesh(CYLINDER, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0),
                 unreal.Vector(r / 50.0, r / 50.0, h / 100.0), M[mat], label, folder, **kw)


def line(ax, ay, bx, by, z, width, height, label, folder, mat, **kw):
    """A thin straight strip from point a to point b (any angle), centred on the line."""
    dx, dy = bx - ax, by - ay
    length = math.hypot(dx, dy)
    yaw = math.degrees(math.atan2(dy, dx))
    # Cube pivot is its min corner: shift so the strip is centred across its width.
    ox, oy = -math.sin(math.radians(yaw)) * width / 2.0, math.cos(math.radians(yaw)) * width / 2.0
    kw.setdefault("collision", False)
    kw.setdefault("shadows", False)
    return _mesh(CUBE, unreal.Vector(ax - ox, ay - oy, z), unreal.Rotator(roll=0, pitch=0, yaw=yaw),
                 unreal.Vector(length / 100.0, width / 100.0, height / 100.0), M[mat], label, folder, **kw)


def ring(x, y, z, radius, width, height, sides, label, folder, mat, **kw):
    """A polygonal ring of strips (gyroscope rings, opening trims)."""
    pts = [(x + radius * math.cos(2 * math.pi * i / sides), y + radius * math.sin(2 * math.pi * i / sides)) for i in range(sides + 1)]
    for i in range(sides):
        line(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], z, width, height, "{}_{}".format(label, i), folder, mat, **kw)


FACING = {"+X": 0, "-X": 180, "+Y": 90, "-Y": -90}


def sign_font(size):
    """The game font; big signs get the detailed title weight."""
    name = "F_PressureTitle" if size >= 60 else "F_PressureSolid"
    return unreal.load_asset("/Game/Pressure/Fonts/" + name)


def sign(text, x, y, z, facing, folder, size=60.0, color=(230, 230, 230), floor=False, tags=None):
    """Text facing a direction ('+X' = readable from +X). floor=True lays it on the ground."""
    rot = unreal.Rotator(roll=0, pitch=90 if floor else 0, yaw=FACING[facing])
    actor = actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z), rot)
    tr = actor.text_render
    tr.set_text(text)
    tr.set_world_size(size)
    tr.set_font(sign_font(size))
    tr.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    tr.set_vertical_alignment(unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
    tr.set_text_render_color(unreal.Color(color[0], color[1], color[2], 255))
    tr.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return _finish(actor, "Sign_" + text.split("\n")[0].replace(" ", "_")[:32], folder, tags, False)


def light(x, y, z, color, intensity, radius, folder, shadows=False, label="Light"):
    actor = actors.spawn_actor_from_class(unreal.PointLight, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    lc = actor.light_component
    lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    lc.set_intensity(intensity)
    lc.set_light_color(unreal.LinearColor(color[0], color[1], color[2], 1.0))
    lc.set_attenuation_radius(radius)
    lc.set_cast_shadows(shadows)
    actor.set_actor_label(label)
    actor.set_folder_path("Lighting/" + folder)
    return actor


def jump_pad(x, y, z, velocity, label, folder, tags=None):
    pad = actors.spawn_actor_from_class(JUMP_PAD, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    pad.set_editor_property("Velocity", unreal.Vector(*velocity))
    return _finish(pad, label, folder, tags, False)


def monkey_bar(x, y, z, length, label, folder):
    bar = actors.spawn_actor_from_class(unreal.PressureMonkeyBar, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    bar.set_editor_property("length", length)
    return _finish(bar, label, folder, None, False)


def zone(x0, x1, y0, y1, z0, z1, name, sector, level, color):
    x0, x1 = min(x0, x1), max(x0, x1)
    a = actors.spawn_actor_from_class(unreal.PressureMapZone, unreal.Vector((x0 + x1) / 2.0, (y0 + y1) / 2.0, (z0 + z1) / 2.0), unreal.Rotator(0, 0, 0))
    a.set_editor_property("extent", unreal.Vector((x1 - x0) / 2.0, (y1 - y0) / 2.0, (z1 - z0) / 2.0))
    a.set_editor_property("zone_name", name)
    a.set_editor_property("sector_code", sector)
    a.set_editor_property("level", level)
    a.set_editor_property("theme_color", unreal.LinearColor(color[0], color[1], color[2], 1.0))
    return _finish(a, "Zone_" + name.replace(" ", "_"), "Gameplay/Zones", None, False)


# ================================================================ arena layout
#
# Angles are degrees from +X (east), +Y is north. Curves are chains of straight boxes.

R_WALL = 3000                 # inner face of the round wall
ZM, ZT, ZROOF = 450, 900, 1900  # mid ring, top walk (and centre ring), roof
GRAVITY = 637.0               # cm/s2: 0.65 x Earth, matches the movement component
RAMP_TIP = 2900               # where each ship's ramp meets the mid ring
QUARTERS = ((1, 1), (-1, 1), (1, -1), (-1, -1))
WEST_RGB, EAST_RGB = (0.15, 0.6, 1.0), (1.0, 0.15, 0.2)
WARM, COLD, RED = (1.0, 0.55, 0.3), (0.75, 0.85, 1.0), (1.0, 0.08, 0.05)


def polar(radius, degrees):
    a = math.radians(degrees)
    return (radius * math.cos(a), radius * math.sin(a))


def beam3d(a, b, width, thick, label, folder, mat="steel", **kw):
    """A box whose top face runs from point a to point b, any direction."""
    dx, dy, dz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    yaw, pitch = math.atan2(dy, dx), math.atan2(dz, math.hypot(dx, dy))
    right = (-math.sin(yaw), math.cos(yaw), 0.0)
    up = (-math.sin(pitch) * math.cos(yaw), -math.sin(pitch) * math.sin(yaw), math.cos(pitch))
    origin = [a[i] - right[i] * width / 2.0 - up[i] * thick for i in range(3)]  # cube pivots on its min corner
    length = math.sqrt(dx * dx + dy * dy + dz * dz)
    return _mesh(CUBE, unreal.Vector(*origin), unreal.Rotator(roll=0, pitch=math.degrees(pitch), yaw=math.degrees(yaw)),
                 unreal.Vector(length / 100.0, width / 100.0, thick / 100.0), M[mat], label, folder, **kw)


def path(points, width, thick, label, folder, mat="steel", walkable=True, **kw):
    """beam3d through a list of points; each piece overlaps the next so bends leave no wedge-shaped gap."""
    for i, (a, b) in enumerate(zip(points, points[1:])):
        d = [b[k] - a[k] for k in range(3)]
        flat = math.hypot(d[0], d[1])
        if walkable:
            assert math.degrees(math.atan2(abs(d[2]), flat)) < 40, "{} too steep".format(label)
        length = math.sqrt(flat * flat + d[2] * d[2])
        extra = width * 0.05 / length  # width * tan(half the bend), bends are under 6 degrees
        lift = 0.4 * (i % 2)           # stop the overlaps z-fighting
        beam3d([a[k] - d[k] * extra + (lift if k == 2 else 0) for k in range(3)],
               [b[k] + d[k] * extra + (lift if k == 2 else 0) for k in range(3)],
               width, thick, "{}_{}".format(label, i), folder, mat, **kw)


def annulus(r0, r1, z, thick, label, folder, mat="steel", sides=32, **kw):
    """A flat ring-shaped floor with its top at z; side 0 is centred on +X."""
    step = 360.0 / sides
    mid = (r0 + r1) / 2.0
    half = r1 * math.tan(math.radians(step / 2.0))
    for i in range(sides):
        a = i * step
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        lift = 0.4 * (i % 2)
        beam3d((mid * c + half * s, mid * s - half * c, z + lift), (mid * c - half * s, mid * s + half * c, z + lift),
               r1 - r0, thick, "{}_{}".format(label, i), folder, mat, **kw)


def build_shell():
    f = "Shell"
    box(-3200, 3200, -3200, 3200, -100, 0, "Floor", f, "wet")
    # Round wall, with a doorway at due west and due east for the ship ramps.
    half = 3100 * math.tan(math.radians(180.0 / 32))
    for i in range(32):
        a = i * 360.0 / 32
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        spans = ((-100, ZM), (ZM + 500, ZROOF)) if i in (0, 16) else ((-100, ZROOF),)
        for z0, z1 in spans:
            beam3d((3050 * c + half * s, 3050 * s - half * c, z1), (3050 * c - half * s, 3050 * s + half * c, z1),
                   100, z1 - z0, "Wall_{}".format(i), f, "rust" if i % 4 == 2 else "concrete")
    # Roof ring around the open sky, with its trim and rusted ribs.
    annulus(1400, 3200, ZROOF + 80, 80, "Roof", f, "rust", tags=[HIDE])
    ring(0, 0, ZROOF - 60, 1420, 120, 60, 32, "SkyRim", f, "steel", tags=[HIDE])
    ring(0, 0, ZROOF - 70, 1370, 18, 10, 32, "SkyRimGlow", f, "e_orange", tags=[HIDE])
    for i in range(16):
        a = i * 22.5 + 11.25
        path([(*polar(1400, a), ZROOF + 220), (*polar(2300, a), ZROOF + 60)], 50, 50, "Rib_{}".format(i), f, "rust",
             walkable=False, collision=False, tags=[HIDE])
    ring(0, 0, ZROOF + 220, 1400, 60, 40, 32, "SkyCrown", f, "rust", tags=[HIDE])


def build_levels():
    f = "Levels"
    annulus(2200, 3000, ZM, 40, "MidRing", f, "grate")
    annulus(2500, 3000, ZT, 40, "TopWalk", f, "grate")
    annulus(650, 900, ZT, 40, "CentreRing", f, "steel", sides=24)
    ring(0, 0, ZT + 1, 895, 14, 3, 32, "CentreRingGlow", f, "e_orange")
    for sy in (1, -1):  # bridges from the top walk to the centre ring
        beam3d((0, sy * 880, ZT - 1), (0, sy * 2520, ZT - 1), 300, 40, "Bridge", f, "grate")
    for i in range(8):
        a = i * 45 + 22.5
        x, y = polar(2230, a)
        cyl(x, y, 0, 30, ZM - 40, "Pillar_Floor{}".format(i), f, "concrete")
        x, y = polar(2530, a)
        cyl(x, y, ZM, 30, ZT - ZM - 40, "Pillar_Mid{}".format(i), f, "concrete")
    # Balcony railings and white strip lights under each level's lip, broken up like a worn building.
    for i in range(32):
        a0, a1 = i * 11.25 - 4.0, i * 11.25 + 4.0
        for radius, z in ((2205, ZM), (2505, ZT)):
            line(*polar(radius, a0), *polar(radius, a1), z - 34, 8, 12, "LipLight", f, "e_white" if i % 3 else "dark")
        if i % 4 == 2:
            line(*polar(2510, a0), *polar(2510, a1), ZT + 95, 10, 10, "TopRail", f, "rust")
        if i % 5 == 1:
            line(*polar(2990, a0), *polar(2990, a1), ZT + 330, 10, 14, "HighStrip", f, "e_white")


def build_tracks():
    """The two curved raised walkways, mid ring to mid ring, bowing north and south of the centre."""
    for sy in (1, -1):
        p0, p1, p2 = (-2260, 300), (0, 2700), (2260, 300)
        points = []
        for i in range(33):
            t = i / 32.0
            x, y = (((1 - t) ** 2) * p0[k] + 2 * (1 - t) * t * p1[k] + t * t * p2[k] for k in (0, 1))
            points.append((x, sy * y, ZM - 2))
        path(points, 300, 40, "Track", "Levels/Tracks", "steel")
        for i, (a, b) in enumerate(zip(points, points[1:])):
            line(a[0], a[1], b[0], b[1], ZM, 12, 2, "TrackGlow", "Levels/Tracks", "e_west" if a[0] + b[0] < 0 else "e_east")


def curved_ramp(radius, a0, a1, z0, z1, sx, sy, label):
    """A ramp following the wall from angle a0 to a1, mirrored into quarter (sx, sy), with a landing."""
    def at(a, z):
        x, y = polar(radius, a)
        return (sx * x, sy * y, z)
    path([at(a0 + (a1 - a0) * i / 6.0, z0 + (z1 - z0) * i / 6.0) for i in range(7)], 300, 30, label, "Levels/Ramps", "steel")
    path([at(a1 + 2.0 * i, z1 - 0.5) for i in range(5)], 300, 30, label + "_Landing", "Levels/Ramps", "steel")
    for i in range(1, 12):  # tread lines so it reads as stairs
        t = i / 12.0
        a = a0 + (a1 - a0) * t
        x0, y0 = polar(radius - 140, a)
        x1, y1 = polar(radius + 140, a)
        line(sx * x0, sy * y0, sx * x1, sy * y1, z0 + (z1 - z0) * t + 1, 8, 2, label + "_Tread", "Levels/Ramps", "rust")


def pad_throw(v_out, v_up):
    """A floor pad at (400, 1850) throwing along +Y: landing radius, and height when crossing the mid ring's lip."""
    t_land = (v_up + math.sqrt(v_up ** 2 - 2 * GRAVITY * ZM)) / GRAVITY
    t_lip = (math.sqrt(2200 ** 2 - 400 ** 2) - 1850) / v_out
    return math.hypot(400, 1850 + v_out * t_land), v_up * t_lip - 0.5 * GRAVITY * t_lip ** 2


def build_routes():
    for sx, sy in QUARTERS:
        curved_ramp(2050, 40, 68, 0, ZM, sx, sy, "RampLow")
        curved_ramp(2350, 15, 40, ZM, ZT, sx, sy, "RampHigh")
    # Floor pads north and south throw you up to the balconies: the mid ring from a standstill, the top walk with a run-up.
    land, at_lip = pad_throw(150.0, 1250.0)       # standing on it
    assert 2250 < land < 2950 and at_lip > ZM, "standing pad throw misses: {} {}".format(land, at_lip)
    assert pad_throw(800.0, 1250.0)[1] > ZM - 100, "a running player would be too low to mantle onto the mid ring"
    for sx, sy in QUARTERS:
        jump_pad(sx * 400, sy * 1850, 0, (0, sy * 150, 1250), "FloorPad", "Gameplay/Pads")
    for x in (-1600, 1600):  # grapple / swing bars over the open middle
        monkey_bar(x, 0, 1350, 900, "SwingBar", "Gameplay/Bars")


def build_cover():
    f = "Cover"
    for sx, sy in QUARTERS:
        high = polar(2750, 60)
        for x, y, z, size, tall in ((1000, 550, 0, 200, 250), (1700, 250, 0, 200, 130), (550, 1250, 0, 180, 130),
                                    (high[0], high[1], ZM, 180, 130)):
            cx, cy = sx * x, sy * y
            box(cx - size / 2, cx + size / 2, cy - size / 2, cy + size / 2, z, z + tall, "Cube", f, "steel")
            strip(cx - size / 2 - 2, cx + size / 2 + 2, cy - size / 2 - 2, cy + size / 2 + 2, z + tall - 18, z + tall - 12,
                  "CubeTrim", f, "e_west" if sx < 0 else "e_east")


def build_centrepiece():
    """The caged sphere on its plinth."""
    f = "Centrepiece"
    cyl(0, 0, 0, 450, 110, "Plinth_Base", f, "concrete")
    cyl(0, 0, 110, 300, 120, "Plinth_Top", f, "steel")
    cyl(0, 0, 230, 70, 90, "Plinth_Neck", f, "rust")
    z, r = 580, 260
    for turn in range(4):  # meridians
        yaw = math.radians(turn * 45)
        pts = [(r * math.cos(2 * math.pi * i / 24) * math.cos(yaw), r * math.cos(2 * math.pi * i / 24) * math.sin(yaw),
                z + r * math.sin(2 * math.pi * i / 24)) for i in range(25)]
        path(pts, 14, 14, "Meridian{}".format(turn), f, "rust", walkable=False, collision=False)
    ring(0, 0, z, r, 16, 16, 24, "Equator", f, "rust")
    cyl(0, 0, z - 40, 50, 80, "Core", f, "e_orange", collision=False, shadows=False)
    light(0, 0, z, WARM, 220, 1600, "Centre", shadows=True)


def build_dressing():
    """VESPER banners, hanging vines, and the team colours at each ship doorway."""
    f = "Dressing"
    for sy, facing in ((1, "-Y"), (-1, "+Y")):
        box(-320, 320, sy * 2960, sy * 2980, ZT + 250, ZROOF - 80, "Banner", f, "concrete", collision=False)
        sign("V\nE\nS\nP\nE\nR", 0, sy * 2950, (ZT + 250 + ZROOF - 80) / 2.0, facing, f, size=120, color=(200, 195, 185))
        light(0, sy * 2700, ZT + 700, WARM, 40, 900, "Banners")
    rng = random.Random(9)
    for i in range(90):
        radius, z = rng.choice(((1380, ZROOF), (2190, ZM), (2490, ZT), (2985, ZROOF - 100)))
        a = rng.uniform(0, 360)
        if radius == 2985 and min(a % 180, 180 - a % 180) < 20:
            continue  # keep the ship doorways clear
        x, y = polar(radius, a)
        length = rng.uniform(80, 520 if z >= ZROOF - 100 else 180)
        for k in range(3):
            off = rng.uniform(-18, 18)
            strip(x + off - 5, x + off + 5, y - off - 5, y - off + 5, z - length * rng.uniform(0.5, 1.0), z - 20, "Vine", f, "moss")
        strip(x - 30, x + 30, y - 30, y + 30, z - 40, z - 12, "VineClump", f, "moss")
    for sx, call, rgb, tc, emat in ((-1, "ALPHA", WEST_RGB, (60, 190, 255), "e_west"), (1, "OMEGA", EAST_RGB, (255, 70, 80), "e_east")):
        facing = "+X" if sx < 0 else "-X"
        for y in (-330, 330):
            strip(sx * 2990, sx * 2970, y - 8, y + 8, ZM, ZM + 500, "DoorGlow", f, emat)
        sign("{} DOCK".format(call), sx * 2960, 0, ZM + 650, facing, f, size=90, color=tc)
        light(sx * 2600, 0, ZM + 350, rgb, 90, 1100, "Docks")


def build_lights():
    for i in range(8):
        a = i * 45 + 22.5
        light(*polar(2650, a), ZM - 100, COLD, 35, 900, "Balcony")
        light(*polar(2750, a), ZT - 100, COLD, 28, 800, "Balcony")
        light(*polar(2750, a), ZT + 450, RED if i % 3 == 0 else COLD, 25, 900, "High")
        x, y = polar(2975, a)
        strip(x - 20, x + 20, y - 20, y + 20, ZM + 220, ZM + 245, "RedLamp", "Dressing", "e_red")
    for sx, sy in QUARTERS:
        light(sx * 1200, sy * 900, 1500, COLD, 90, 1800, "Floor")


def build_zones():
    for z0, z1, name, sector, level in ((-100, ZM - 50, "REACTOR FLOOR", "SECTOR 00", "LOWER LEVEL"),
                                        (ZM - 50, ZT - 50, "MID RING", "SECTOR 10", "MID LEVEL"),
                                        (ZT - 50, ZROOF, "TOP WALK", "SECTOR 20", "UPPER LEVEL")):
        zone(-R_WALL, R_WALL, -R_WALL, R_WALL, z0, z1, name, sector, level, (1.0, 0.45, 0.1))
    zone(-900, 900, -900, 900, ZT - 50, ZT + 400, "CORE RING", "SECTOR 20-C", "UPPER LEVEL", (1.0, 0.8, 0.2))
    for sx, call, rgb in ((-1, "ALPHA", WEST_RGB), (1, "OMEGA", EAST_RGB)):
        zone(sx * 2300, sx * R_WALL, -600, 600, ZM - 50, ZM + 400, call + " DOCK", "SECTOR " + call, "MID LEVEL", rgb)


# ================================================================ sky and surroundings

def build_exterior():
    """What you see out of the windows: a dark wasteland under a red sky, distant cooling towers."""
    f = "Exterior"
    box(-200000, 200000, -200000, 200000, -6000, -5900, "Wasteland", f, "dark")
    for i, (x, y, r, h) in enumerate(((-12000, 22000, 3000, 14000), (9000, 30000, 4000, 18000), (26000, 16000, 2500, 11000),
                                      (-20000, -24000, 3500, 16000), (14000, -32000, 4500, 20000), (-36000, 6000, 3000, 12000),
                                      (38000, -8000, 3000, 13000))):
        cyl(x, y, -6000, r, h, "CoolingTower_{}".format(i), f, "dark", collision=False)
        cyl(x, y, -6000 + h - 50, r * 1.02, 80, "TowerLight_{}".format(i), f, "e_red", collision=False, shadows=False)
    for i, (x, y) in enumerate(((-30000, 18000), (24000, 26000), (0, -40000), (32000, -20000))):
        box(x - 600, x + 600, y - 600, y + 600, -6000, 4000 + i * 1500, "Spire_{}".format(i), f, "dark", collision=False)


def build_atmosphere():
    f = "Lighting/Sky"
    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 5000), unreal.Rotator(roll=0, pitch=-6, yaw=-70))
    sun.light_component.set_editor_property("atmosphere_sun_light", True)
    sun.light_component.set_intensity(6.0)
    sun.light_component.set_light_color(unreal.LinearColor(1.0, 0.55, 0.35, 1.0))
    sun.set_actor_label("RedSun")
    sun.set_folder_path(f)
    atmo = actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    atmo.set_folder_path(f)
    try:
        sac = atmo.get_component_by_class(unreal.SkyAtmosphereComponent)
        sac.set_editor_property("rayleigh_scattering", unreal.LinearColor(0.12, 0.06, 0.04, 1.0))
        sac.set_editor_property("mie_scattering_scale", 0.01)
    except Exception as e:
        unreal.log_warning("REACTOR atmosphere tweak skipped: {}".format(e))
    sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 4000))
    sky.light_component.set_editor_property("real_time_capture", True)
    sky.light_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    sky.light_component.set_intensity(1.2)
    sky.set_folder_path(f)
    fog = actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, -100))
    fc = fog.component
    fc.set_editor_property("fog_density", 0.03)
    fc.set_editor_property("fog_height_falloff", 0.05)
    fc.set_editor_property("enable_volumetric_fog", True)
    try:
        fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.02, 0.03, 0.035, 1.0))
        fc.set_editor_property("volumetric_fog_scattering_distribution", 0.6)
        fc.set_editor_property("volumetric_fog_extinction_scale", 0.6)
    except Exception as e:
        unreal.log_warning("REACTOR fog tweak skipped: {}".format(e))
    fog.set_folder_path(f)

    ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_editor_property("unbound", True)
    ppv.set_actor_label("PostProcess")
    ppv.set_folder_path(f)
    s = ppv.settings
    for name, value in (("auto_exposure_min_brightness", -1.0), ("auto_exposure_max_brightness", 3.0),
                        ("auto_exposure_bias", -0.1), ("bloom_intensity", 0.9), ("vignette_intensity", 0.45),
                        ("film_grain_intensity", 0.12), ("scene_fringe_intensity", 0.3)):
        try:
            s.set_editor_property("override_" + name, True)
            s.set_editor_property(name, value)
        except Exception as e:
            unreal.log_warning("REACTOR post setting {} skipped: {}".format(name, e))
    try:
        s.set_editor_property("override_color_gain_shadows", True)
        s.set_editor_property("color_gain_shadows", unreal.Vector4(0.9, 1.0, 1.05, 1.0))
        s.set_editor_property("override_color_gain_highlights", True)
        s.set_editor_property("color_gain_highlights", unreal.Vector4(1.05, 0.98, 0.92, 1.0))
    except Exception as e:
        unreal.log_warning("REACTOR grading skipped: {}".format(e))
    ppv.set_editor_property("settings", s)


# ================================================================ ships

def dock_ships():
    """A ship outside each doorway, its ramp ending on the mid ring. Only the west one has spawn points."""
    script = os.path.join(unreal.Paths.project_dir(), "Scripts", "build_ship_hub.py")
    spec = importlib.util.spec_from_file_location("build_ship_hub", script)
    ship = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(ship)
    offset = unreal.Vector(-RAMP_TIP - (1600 + ship.RAMP_RUN), 0, ZM - ship.LOWER + ship.RAMP_DROP)
    for side in (-1, 1):
        before = {a.get_path_name() for a in actors.get_all_level_actors()}
        ship.build_docked(offset)
        built = [a for a in actors.get_all_level_actors() if a.get_path_name() not in before]
        if side > 0:  # the same ship, turned half a circle about the arena's centre
            for actor in built:
                if isinstance(actor, unreal.PlayerStart):
                    actors.destroy_actor(actor)
                    continue
                p, r = actor.get_actor_location(), actor.get_actor_rotation()
                actor.set_actor_location_and_rotation(unreal.Vector(-p.x, -p.y, p.z),
                                                      unreal.Rotator(roll=r.roll, pitch=r.pitch, yaw=r.yaw + 180), False, True)
        check_ramp(side, [a for a in actors.get_all_level_actors()
                          if a.get_path_name() not in before and str(a.get_folder_path()).endswith("/Ramp")
                          and isinstance(a, unreal.StaticMeshActor)])
    starts = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.PlayerStart)]
    assert len(starts) == 3 and all(a.get_actor_location().x < -R_WALL for a in starts), "spawns must be aboard the west ship"


def check_ramp(side, pieces):
    reach, low = [], []
    for a in pieces:
        origin, extent = a.get_actor_bounds(False)
        reach.append(abs(origin.x) - extent.x)
        low.append(origin.z - extent.z)
    assert pieces and abs(min(reach) - RAMP_TIP) < 150 and abs(min(low) - ZM) < 150, \
        "ship ramp {} ends at r={} z={}".format(side, min(reach or [0]), min(low or [0]))
    unreal.log_warning("REACTOR ship ramp {}: tip r={:.0f}, lowest z={:.0f}".format(side, min(reach), min(low)))


# ================================================================ main

def main():
    global M
    M = build_materials()

    if eal.does_asset_exist(MAP_PATH):
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
        eal.delete_asset(MAP_PATH)
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)

    for step in (build_shell, build_levels, build_tracks, build_routes, build_cover, build_centrepiece,
                 build_dressing, build_lights, build_zones, build_exterior, build_atmosphere, dock_ships):
        step()
        unreal.log_warning("REACTOR built {}".format(step.__name__))

    settings = world.get_world_settings() if hasattr(world, "get_world_settings") else world.k2_get_world_settings()
    settings.set_editor_property("default_game_mode", GAME_MODE)
    settings.set_editor_property("kill_z", -3000.0)

    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH):
        raise RuntimeError("Saving {} failed".format(MAP_PATH))
    unreal.log_warning("REACTOR saved {} with {} actors".format(MAP_PATH, len(actors.get_all_level_actors())))


main()
