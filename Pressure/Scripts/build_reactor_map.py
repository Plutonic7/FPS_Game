"""
Generates /Game/Maps/Lvl_VesperReactor: the first PRESSURE competitive map (3v3), as a blockout.
Edit this script, not the map, and re-run it to rebuild:

  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<path to this file> -unattended -nullrhi

VESPER REACTOR-9 - an abandoned experimental reactor, overgrown, now an underground combat circuit.
Broad-strokes layout only: grid-material blocks, emissive light strips, lights, signage, gameplay
actors. No detailed props yet.

Footprint about 596 m x 64 m (X -29800..29800, Y -3200..3200), mirrored across X = 0 for the two
teams: 90 seconds end to end at walk 650. The layout is authored 172 m long and widen() then repeats
each side's wing (X 2000..6800) five times and moves the bases out. The ship from build_ship_hub.py
(run that first) is docked outside the west end wall, its ramp coming into the middle spawn bay;
everyone spawns on its bridge.
West (-X) = Team A "ALPHA" (cyan), East (+X) = Team B "OMEGA" (crimson). +Y is north.

Two floors (Plan.md section 3):
  UPPER FLOOR, Z 1600 (Phase 1, "establish the pressure"): reactor atrium with a sky opening and
    tiered balconies (z 2200 / 2800) around the central device; Command Deck control room (north,
    blue screens, red-sky windows); Greenhouse (south, overgrown); main deck over the canyon; canyon
    walkways; relay wings and turbine halls (north); hydroponics (south); spawn bays in each base.
    Reactor components C1 (Command Deck), C2 (Core Crown, on top of the device), C3 (Greenhouse).
  GROUND FLOOR, Z 0 (Phase 2, "convert the pressure"): the payload canyon (36 m tall once open,
    teal, wet floor, painted track) from base to base through the Reactor Core chamber; B2 service
    corridors (north, tight lanes, painted sector labels B1-B6); spillway gantries (south, layered
    catwalks, waterfalls, yellow railings); core vaults in each base.
  Payload stations: X = -/+5800 (CP1 for the attacker on that side), -/+3200 (CP2 / CP4), 0 (CP3,
    Reactor Event, beside the core), -/+7800 (the cores, CP5).

The transformation: actors tagged Phase1Only (canyon deck plates, atrium iris, hatch covers, deck
cover) retract when Phase 2 starts; Phase2Only actors (lift pads, railings, hard-light bridges,
checkpoint beams) appear. Preview in game with the console command "PressurePhase 2".

Metrics (UPressureMovementComponent, walk 650): single jump ~1.4 m, double ~2.8 m, mantle 2 m above
your feet, so ledges up to 4.5 m are climbable without help. Doors 5 m wide x 4.5 m tall, corridors
6 m wide, cover 1.2-1.3 m (crouch) or 2.5 m+ (full), ramps under 40 degrees. Grapple range 35 m.
Coordinates below are the authored (short) ones.
"""
import importlib.util
import math
import os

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

# ---------------------------------------------------------------- key dimensions (cm)
XW = 8400      # inner face of the end walls
XG = 6800      # base front walls
XC = 2000      # half width of the centre (atrium / reactor chamber)
YO = 3000      # inner face of the long walls
YB = 1700      # band boundary (north / south bands start here)
YK = 700       # canyon half width
ZU = 1600      # upper floor
SLAB = 60
ZROOF = 3600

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
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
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


def solid(x0, x1, y0, y1, z0, z1, holes, label, folder, mat="concrete", **kw):
    """A box with box-shaped holes cut out of it (doors, windows, shafts), built from as few
    boxes as a simple greedy merge finds. holes: list of (x0, x1, y0, y1, z0, z1)."""
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    hs = []
    for h in holes:
        hx0, hx1 = min(h[0], h[1]), max(h[0], h[1])
        hy0, hy1 = min(h[2], h[3]), max(h[2], h[3])
        hs.append((max(hx0, x0), min(hx1, x1), max(hy0, y0), min(hy1, y1), max(h[4], z0), min(h[5], z1)))
    hs = [h for h in hs if h[0] < h[1] and h[2] < h[3] and h[4] < h[5]]
    xs = sorted(set([x0, x1] + [v for h in hs for v in h[0:2]]))
    ys = sorted(set([y0, y1] + [v for h in hs for v in h[2:4]]))
    zs = sorted(set([z0, z1] + [v for h in hs for v in h[4:6]]))

    def kept(i, j, k):
        cx, cy, cz = (xs[i] + xs[i + 1]) / 2.0, (ys[j] + ys[j + 1]) / 2.0, (zs[k] + zs[k + 1]) / 2.0
        return not any(h[0] < cx < h[1] and h[2] < cy < h[3] and h[4] < cz < h[5] for h in hs)

    strips = {}
    for k in range(len(zs) - 1):
        for j in range(len(ys) - 1):
            i = 0
            while i < len(xs) - 1:
                if kept(i, j, k):
                    s = i
                    while i < len(xs) - 1 and kept(i, j, k):
                        i += 1
                    strips.setdefault((k, s, i), []).append(j)
                else:
                    i += 1
    rects = {}
    for (k, xa, xb), js in strips.items():
        js.sort()
        start = prev = js[0]
        for j in js[1:] + [None]:
            if j is not None and j == prev + 1:
                prev = j
                continue
            rects.setdefault((xa, xb, start, prev + 1), []).append(k)
            if j is not None:
                start = prev = j
    out = []
    n = 0
    for (xa, xb, ya, yb), ks in rects.items():
        ks.sort()
        start = prev = ks[0]
        for k in ks[1:] + [None]:
            if k is not None and k == prev + 1:
                prev = k
                continue
            out.append(box(xs[xa], xs[xb], ys[ya], ys[yb], zs[start], zs[prev + 1], "{}_{}".format(label, n), folder, mat, **kw))
            n += 1
            if k is not None:
                start = prev = k
    return out


def ramp(x0, y0, z, length, width, height, rise, label, folder, mat="steel", **kw):
    """Ramp whose footprint starts at (x0, y0). rise: '+X', '-X', '+Y' or '-Y' (direction it climbs).
    X ramps cover x0..x0+length, y0..y0+width; Y ramps cover x0..x0+width, y0..y0+length."""
    s = unreal.Vector(width / 100.0, length / 100.0, height / 100.0)
    if rise == "+X":
        loc, yaw = (x0 + length, y0), 90
    elif rise == "-X":
        loc, yaw = (x0, y0 + width), -90
    elif rise == "-Y":
        loc, yaw = (x0, y0), 0
    else:
        loc, yaw = (x0 + width, y0 + length), 180
    return _mesh(RAMP, unreal.Vector(loc[0], loc[1], z), unreal.Rotator(roll=0, pitch=0, yaw=yaw), s,
                 M[mat], label, folder, **kw)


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


def objective(x, y, z, code, label, phase, color, code_east="", side=0):
    a = actors.spawn_actor_from_class(unreal.PressureObjectiveMarker, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    a.set_editor_property("code", code)
    a.set_editor_property("code_east_attack", code_east)
    a.set_editor_property("label", label)
    a.set_editor_property("phase", phase)
    a.set_editor_property("attack_side", side)
    a.set_editor_property("color", unreal.LinearColor(color[0], color[1], color[2], 1.0))
    return _finish(a, "Objective_{}_{}".format(code, int(x)), "Gameplay/Objectives", None, False)


def beam(x, y, z, height, mat, label, folder, tags, diamond_z=250):
    """Waypoint beam (Deadzone reference): a thin vertical light shaft and a floating diamond."""
    cyl(x, y, z, 14, height, label + "_Beam", folder, mat, collision=False, shadows=False, tags=tags)
    cyl(x, y, z, 28, 120, label + "_BeamCore", folder, mat, collision=False, shadows=False, tags=tags)
    d = _mesh(CUBE, unreal.Vector(x, y, z + diamond_z), unreal.Rotator(roll=45, pitch=35, yaw=45),
              unreal.Vector(0.7, 0.7, 0.7), M["e_purple" if mat == "a_loot" else "e_teal"], label + "_Diamond", folder,
              collision=False, shadows=False, tags=tags)
    return d


def X(s, a, b):
    """Mirror an X range to side s (-1 west, +1 east)."""
    return (min(s * a, s * b), max(s * a, s * b))


TEAM = {-1: dict(name="WEST", call="ALPHA", mat="west", emat="e_west", amat="a_west", rgb=(0.15, 0.6, 1.0), tc=(60, 190, 255)),
        +1: dict(name="EAST", call="OMEGA", mat="east", emat="e_east", amat="a_east", rgb=(1.0, 0.15, 0.2), tc=(255, 70, 80))}

# Colours for lights
TEAL = (0.15, 0.9, 0.85)
ORANGE = (1.0, 0.45, 0.12)
RUST = (1.0, 0.38, 0.12)
COLD = (0.75, 0.85, 1.0)
RED = (1.0, 0.08, 0.05)
BLUE = (0.25, 0.5, 1.0)
GROW = (0.6, 1.0, 0.35)
SODIUM = (1.0, 0.6, 0.3)


# ================================================================ shell

def build_shell():
    f = "Shell"
    # Ground floor slabs, zoned by material.
    box(-8600, 8600, -3200, 3200, -200, -100, "Foundation", f, "concrete")
    box(-XG, XG, -YK, YK, -100, 0, "Floor_Canyon", f, "canyonfloor")
    box(-XC, XC, -YB, -YK, -100, 0, "Floor_Chamber_S", f, "wet")
    box(-XC, XC, YK, YB, -100, 0, "Floor_Chamber_N", f, "wet")
    box(-XG, XG, YB, YO, -100, 0, "Floor_B2", f, "wet")
    box(-XG, XG, -YO, -YB, -100, 0, "Floor_Spillway", f, "grate")
    for s in (-1, 1):
        box(*X(s, XG, XW), -YO, YO, -100, 0, "Floor_Vault_" + TEAM[s]["name"], f, "wet")
        box(*X(s, XC, XG), YK, YB, -100, 0, "Floor_UnderSpineN_" + TEAM[s]["name"], f, "concrete")
        box(*X(s, XC, XG), -YB, -YK, -100, 0, "Floor_UnderSpineS_" + TEAM[s]["name"], f, "concrete")

    # Long walls, with windows for the Command Deck / Greenhouse (red sky) and the relay wings.
    north_holes = [(-1500, 1500, 3000, 3200, 1850, 2600)]
    for s in (-1, 1):
        north_holes.append((*X(s, 2400, 4200), 3000, 3200, 1900, 2500))
    solid(-8600, 8600, YO, 3200, -100, 3700, north_holes, "Wall_North", f, "concrete")
    solid(-8600, 8600, -3200, -YO, -100, 3700, [(-1500, 1500, -3200, -3000, 1850, 2600)], "Wall_South", f, "concrete")
    for h in north_holes:
        box(h[0], h[1], 3080, 3120, h[4], h[5], "Glass_N", f, "glass", shadows=False)
    box(-1500, 1500, -3120, -3080, 1850, 2600, "Glass_S", f, "glass", shadows=False)
    # The west wall has the opening the docked ship's ramp comes through.
    solid(*X(-1, XW, 8600), -3200, 3200, -100, 3700, [(*X(-1, XW, 8600), -300, 300, ZU, ZU + 500)], "Wall_End_WEST", f, "concrete")
    box(*X(1, XW, 8600), -3200, 3200, -100, 3700, "Wall_End_EAST", f, "concrete")

    # Roof with the atrium sky opening and the hydroponics skylights.
    roof_holes = [(-1400, 1400, -1400, 1400, 0, 9999)]
    for s in (-1, 1):
        roof_holes.append((*X(s, 2600, 5800), -2700, -2000, 0, 9999))
    solid(-8600, 8600, -3200, 3200, ZROOF, ZROOF + 120, roof_holes, "Roof", f, "steel", tags=[HIDE])
    for s in (-1, 1):
        box(*X(s, 2600, 5800), -2700, -2000, ZROOF + 40, ZROOF + 60, "Skylight_" + TEAM[s]["name"], f, "glass", shadows=False, tags=[HIDE])
    # Truss ceiling (Deadzone gantry reference): beams every 10 m, skipping the opening.
    for i, x in enumerate(range(-8000, 8001, 1000)):
        if abs(x) < 1500:
            continue
        box(x - 40, x + 40, -YO, YO, ZROOF - 300, ZROOF, "Truss_{}".format(i), "Shell/Truss", "rust", tags=[HIDE])
    for y in (-2300, 0, 2300):
        for s in (-1, 1):
            box(*X(s, 1500, XW), y - 30, y + 30, ZROOF - 160, ZROOF, "TrussLong", "Shell/Truss", "rust", tags=[HIDE])
    # Opening trim and a faint shaft of red sky light through it.
    ring(0, 0, ZROOF - 20, 1980, 160, 140, 8, "SkyRing", "Shell", "steel", collision=True, shadows=True, tags=[HIDE])
    ring(0, 0, ZROOF - 30, 1900, 20, 10, 8, "SkyRingGlow", "Shell", "e_orange", tags=[HIDE])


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


# ================================================================ upper floor slab & the transformation

def build_upper_slab():
    f = "UpperFloor/Slab"
    z0, z1 = ZU - SLAB, ZU
    hatches = []
    for s in (-1, 1):
        hatches += [(*X(s, 2950, 3450), 2400, 2950), (*X(s, 2950, 3450), -2600, -2100),   # service hatches N / S
                    (*X(s, 7300, 7900), 1900, 2600), (*X(s, 7300, 7900), -2600, -1900)]    # base chute / lift
    holes = [(-XG, XG, -YK, YK, z0, z1), (-1400, 1400, -1200, 1200, z0, z1)]
    holes += [(h[0], h[1], h[2], h[3], z0, z1) for h in hatches]
    solid(-XW, XW, -YO, YO, z0, z1, holes, "UpperSlab", f, "steel")

    # Canyon deck plates: retract in the transformation.
    fp = "UpperFloor/RetractingDeck"
    for s in (-1, 1):
        for i, x in enumerate(range(XC, XG, 800)):
            box(*X(s, x, min(x + 800, XG)), -YK, YK, z0, z1, "DeckPlate_{}_{}".format(TEAM[s]["name"], i), fp, "retract", tags=[P1])
        # The centre of the canyon between the atrium ring and the plates stays as a permanent lip.
    for s in (-1, 1):
        box(*X(s, 1400, XC), -YK, YK, z0, z1, "AtriumLaneLip", f, "steel")
    # The atrium iris (ring of plates around the dais) and the dais itself.
    solid(-1400, 1400, -1200, 1200, z0, z1, [(-700, 700, -700, 700, z0, z1)], "IrisPlate", fp, "retract", tags=[P1])
    cyl(0, 0, z0, 700, SLAB, "Dais", f, "steel")
    ring(0, 0, z1, 690, 20, 4, 24, "DaisGlow", f, "e_orange")
    for i, h in enumerate(hatches):
        box(h[0], h[1], h[2], h[3], z0, z1, "HatchCover_{}".format(i), fp, "retract", tags=[P1])
        strip(h[0], h[1], h[2], h[2] + 20, z1, z1 + 2, "HatchStripe_{}".format(i), fp, "e_yellow", tags=[P1])

    # Orange seam lights on the deck edges so you can read "this floor moves".
    for s in (-1, 1):
        strip(*X(s, XC, XG), YK - 15, YK, z1, z1 + 2, "DeckSeamN", fp, "e_track", tags=[P1])
        strip(*X(s, XC, XG), -YK, -YK + 15, z1, z1 + 2, "DeckSeamS", fp, "e_track", tags=[P1])


# ================================================================ ground floor

def build_reactor_chamber():
    """Centre, ground floor: the orange reactor core (CP3, Reactor Event) with a ring balcony."""
    f = "Ground/ReactorChamber"
    # Walls to the north / south bands, with two doors each.
    for sy in (-1, 1):
        y0, y1 = (1600, YB) if sy > 0 else (-YB, -1600)
        solid(-XC, XC, y0, y1, 0, ZU - SLAB, [(-1500, -1000, y0, y1, 0, 450), (1000, 1500, y0, y1, 0, 450), (-600, 600, y0, y1, 700, 1100)],
              "ChamberWall_{}".format("N" if sy > 0 else "S"), f, "concrete")
    # Core column (rises through the atrium to the crown).
    cyl(0, 0, 0, 900, 80, "CoreBase", f, "steel")
    cyl(0, 0, 80, 450, 2420, "CoreColumn", f, "steel")
    for i in range(8):
        a = 2 * math.pi * i / 8
        x, y = 455 * math.cos(a), 455 * math.sin(a)
        line(x - 30 * math.sin(a), y + 30 * math.cos(a), x + 30 * math.sin(a), y - 30 * math.cos(a), 200, 20, 1300, "CoreSlit_{}".format(i), f, "e_orange")
    for z in (150, 600, 1100):
        ring(0, 0, z, 480, 40, 40, 16, "CoreBand_{}".format(z), f, "e_orange")
    light(0, 0, 700, ORANGE, 2500, 3200, "Chamber", shadows=True, label="CoreLight")
    light(0, -1100, 400, ORANGE, 300, 1500, "Chamber", label="CoreLightLow")
    # Ring balconies at 4.5 m on the north and south walls, ramps at both ends (mirrored).
    for sy in (-1, 1):
        ya, yb = (1300, 1600) if sy > 0 else (-1600, -1300)
        box(-1100, 1100, ya, yb, 410, 450, "Balcony", f, "grate")
        ramp(-1900, ya, 0, 800, 300, 450, "+X", "BalconyRampW", f)
        ramp(1100, ya, 0, 800, 300, 450, "-X", "BalconyRampE", f)
        yr = ya - 10 if sy > 0 else yb
        for x0, x1 in ((-1100, -350), (350, 1100)):
            box(x0, x1, yr, yr + 10, 450, 560, "BalconyRail", f, "hazard")
        light(0, (ya + yb) / 2, 800, SODIUM, 200, 1300, "Chamber")
    # Cover around the ring (kept off the payload path, which loops south of the core).
    for s in (-1, 1):
        box(*X(s, 1250, 1550), 700, 950, 0, 130, "ChamberCover", f, "steel")
        box(*X(s, 600, 900), 1000, 1150, 0, 250, "ChamberPillarCover", f, "concrete")
        box(*X(s, 1450, 1650), -1450, -1250, 0, 130, "ChamberCoverS", f, "steel")


def build_spines():
    """The two masses either side of the canyon (Y 700..1700). Their canyon faces are 15 m wall-run
    walls; doors cut through to the service corridors / spillway."""
    f = "Ground/Spines"
    doors = [(2700, 3200), (4300, 4800), (5900, 6400)]
    for s in (-1, 1):
        for sy in (-1, 1):
            ya, yb = (YK, YB) if sy > 0 else (-YB, -YK)
            holes = [(*X(s, a, b), ya, yb, 0, 450) for a, b in doors]
            solid(*X(s, XC, XG), ya, yb, 0, ZU - SLAB, holes, "Spine_{}{}".format(TEAM[s]["name"], "N" if sy > 0 else "S"), f, "teal")
            # Canyon ledges (gantry walkways) at 4.5 m.
            yl = (450, YK) if sy > 0 else (-YK, -450)
            for a, b in ((2400, 3800), (4400, 6200)):
                box(*X(s, a, b), yl[0], yl[1], 410, 450, "CanyonLedge", f, "grate")
            # Structural ribs above wall-run height, teal light strips between them.
            face = YK if sy > 0 else -YK
            for i, x in enumerate(range(2400, XG, 800)):
                if i % 2 == 0:
                    box(*X(s, x, x + 120), face - sy * 40, face, 700, ZU - SLAB, "Rib", f, "steel")
                else:
                    strip(*X(s, x + 40, x + 80), face - sy * 6, face, 600, 1500, "TealStrip", f, "e_teal")
            for x in (3000, 5000):
                light(s * x, sy * (YK - 150), 1200, TEAL, 400, 2600, "Canyon")
            for x in (2950, 4550, 6150):  # red door lamps
                strip(*X(s, x - 30, x + 30), face - sy * 8, face, 500, 540, "DoorLamp", f, "e_red")
                light(s * x, sy * (YK - 60), 520, RED, 40, 500, "Canyon")


def build_canyon():
    f = "Ground/Canyon"
    # Payload track: two orange rails and a dashed centre line, from vault to vault, looping south
    # of the reactor core.
    path = [(-7600, 0), (-2000, 0), (-1000, -1100), (1000, -1100), (2000, 0), (7600, 0)]
    for i in range(len(path) - 1):
        (ax, ay), (bx, by) = path[i], path[i + 1]
        dx, dy = bx - ax, by - ay
        ln = math.hypot(dx, dy)
        nx, ny = -dy / ln, dx / ln
        for off in (-220, 220):
            line(ax + nx * off, ay + ny * off, bx + nx * off, by + ny * off, 0, 30, 2, "TrackRail_{}".format(i), f, "e_track")
        n = int(ln // 500)
        for k in range(n):
            t0, t1 = (k + 0.2) / n, (k + 0.6) / n
            line(ax + dx * t0, ay + dy * t0, ax + dx * t1, ay + dy * t1, 0, 40, 2, "TrackDash", f, "e_yellow")
    # Low cover blocks in the canyon (both sides, mirrored), plus jersey barriers.
    for s in (-1, 1):
        for x, y0, y1, h in ((2600, 250, 550, 130), (4000, -550, -250, 130), (4700, 100, 400, 250), (6300, -400, -100, 130),
                             (5200, -550, -350, 250)):
            box(*X(s, x, x + 250), y0, y1, 0, h, "CanyonCover", f, "steel")
        # Hard-light bridges over the canyon at deck level (appear in Phase 2).
        box(*X(s, 4450, 4750), -YK, YK, ZU - 40, ZU, "HardLightBridge_" + TEAM[s]["name"], f, "a_hard", tags=[P2], shadows=False)
        # Lift pads up to the canyon walkways (Phase 2), between the ledges.
        jump_pad(s * 4100, 350, 0, (0, 300, 1950), "CanyonLiftN", f, tags=[P2])
        jump_pad(s * 4100, -350, 0, (0, -300, 1950), "CanyonLiftS", f, tags=[P2])
        # Walkway railings at the canyon edge (Phase 2 only, so they don't block the Phase 1 deck).
        for sy in (-1, 1):
            y = sy * (YK + 5)
            for a, b in ((XC, 3950), (4250, 4400), (4800, XG)):
                box(*X(s, a, b), y - 5, y + 5, ZU, ZU + 110, "WalkwayRail", "UpperFloor/Walkways", "hazard", tags=[P2])
    # Canyon floor lighting, warm accents against the teal.
    for x in (-6200, -4400, -2600, 2600, 4400, 6200):
        light(x, 0, 250, ORANGE, 60, 900, "Canyon")


def build_checkpoints():
    f = "Gameplay/Checkpoints"
    stations = [(-5800, 0, "DEPARTURE", "CP1", "", 1), (5800, 0, "DEPARTURE", "CP1", "", -1),
                (-3200, 0, "MIDWAY / FINAL APPROACH", "CP2", "CP4", 0), (3200, 0, "FINAL APPROACH / MIDWAY", "CP4", "CP2", 0),
                (0, -1100, "REACTOR EVENT", "CP3", "", 0)]
    for x, y, title, code, code_e, side in stations:
        # In-world capture zone: glowing edge (arena capture reference) + painted label.
        h = 600
        for (ax, ay, bx, by) in ((x - h, y - h, x + h, y - h), (x + h, y - h, x + h, y + h), (x + h, y + h, x - h, y + h), (x - h, y + h, x - h, y - h)):
            line(ax, ay, bx, by, 1, 30, 3, "CaptureEdge_" + code, f, "e_red", tags=[P2])
        sign("{}\n{}".format(code if not code_e else code + " / " + code_e, title), x, y + 420, 6, "+X", f, size=70, color=(255, 140, 40), floor=True)
        beam(x, y, 0, 3600, "a_beam", "Waypoint_" + code, f, [P2])
        light(x, y, 300, (1.0, 0.25, 0.1), 80, 1100, "Checkpoints")
        label = "" if code_e else title
        objective(x, y, 150, code, label, 2, (0.3, 0.65, 1.0), code_east=code_e, side=side)
    # The cores are CP5 for the attacker.
    objective(7800, 0, 500, "CP5", "ENEMY CORE", 2, (1.0, 0.25, 0.3), side=1)
    objective(-7800, 0, 500, "CP5", "ENEMY CORE", 2, (0.2, 0.7, 1.0), side=-1)


def build_service_corridors():
    """North ground band: two parallel 6 m corridors under a low ceiling, painted sector labels."""
    f = "Ground/B2_ServiceCorridors"
    hatch = []
    for s in (-1, 1):
        hatch.append((*X(s, 2950, 3450), 2400, 2950, 650, ZU - SLAB))
    solid(-XG, XG, YB, YO, 650, ZU - SLAB, hatch, "CorridorCeiling", f, "concrete")
    gaps = [(x - 250, x + 250, 2300, 2400, 0, 650) for x in range(-6000, 6001, 1500)]
    solid(-XG, XG, 2300, 2400, 0, 650, gaps, "CorridorDivider", f, "concrete")
    labels = [("B1", -5800), ("B2", -3600), ("B3", -1200), ("B4", 1200), ("B5", 3600), ("B6", 5800)]
    for code, x in labels:
        sign(code, x, 2295, 330, "-Y", f, size=240, color=(215, 210, 195))
        sign(code, x, 2405, 330, "+Y", f, size=240, color=(215, 210, 195))
        sign("SECTOR " + code, x, YB + 5, 520, "+Y", f, size=40, color=(255, 190, 40))
        strip(x - 300, x + 300, 2296, 2300, 150, 175, "HazardBand_" + code, f, "e_yellow")
        light(x, 2050, 500, RED, 60, 900, "B2", label="SectorRed")
    # Ceiling strip lights and cold point lights down both corridors.
    for x in range(-6400, 6401, 800):
        for yc in (2000, 2700):
            strip(x - 150, x + 150, yc - 15, yc + 15, 640, 650, "CeilingStrip", f, "e_white")
        if x % 1600 == 0:
            light(x, 2000, 560, COLD, 50, 1000, "B2")
            light(x, 2700, 560, COLD, 50, 1000, "B2")
    # Crates for cover, staggered between the corridors.
    for i, x in enumerate(range(-6200, 6201, 1300)):
        y0 = 1800 if i % 2 == 0 else 2550
        h = 130 if i % 3 else 220
        box(x - 80, x + 80, y0, y0 + 160, 0, h, "Crate_{}".format(i), f, "rust")
    # Lift pads up the service hatches (Phase 2).
    for s in (-1, 1):
        jump_pad(s * 3200, 2675, 0, (0, 0, 2000), "HatchLiftN", f, tags=[P2])
        strip(*X(s, 2950, 3450), 2400, 2420, 0, 2, "HatchMarkN", f, "e_yellow")
        # Loot cache in the corridors (floor loot).
        box(*X(s, 5100, 5300), 2550, 2750, 0, 60, "FloorCacheN", f, "steel")
        beam(s * 5200, 2650, 60, 500, "a_loot", "FloorLootN", f, None, diamond_z=120)


def build_spillway():
    """South ground band: a tall service hall with layered catwalks, waterfalls, yellow railings."""
    f = "Ground/SpillwayGantries"
    box(-6600, 6600, -YO, -2650, 410, 450, "LowerCatwalk", f, "grate")
    box(-6600, 6600, -2050, -YB, 860, 900, "UpperCatwalk", f, "grate")
    cross = [1000, 3800, 6000]
    for s in (-1, 1):
        for x in cross:
            a, b = X(s, x, x + 300)
            ramp(a, -2650, 450, 600, 300, 450, "+Y", "CrossRamp", f, "grate")
        # Ground to lower catwalk, climbing toward the centre on each side.
        for a, b in ((2000, 2900), (5000, 5900)):
            xa, xb = X(s, a, b)
            ramp(xa, -2650 + 0, 0, 900, 250, 450, "-X" if s > 0 else "+X", "CatwalkStair", f, "grate")
        # Catwalk supports.
        for x in range(800, 6600, 1200):
            box(*X(s, x, x + 60), -2700, -2640, 0, 410, "Strut", f, "rust")
            box(*X(s, x, x + 60), -2060, -2000, 0, 860, "StrutHigh", f, "rust")
    # Railings, gapped where ramps meet.
    gaps = sorted([X(s, x, x + 300) for s in (-1, 1) for x in cross])
    xs = [-6600] + [v for g in gaps for v in g] + [6600]
    for i in range(0, len(xs) - 1, 2):
        box(xs[i], xs[i + 1], -2660, -2650, 450, 560, "RailLow", f, "hazard")
        box(xs[i], xs[i + 1], -2060, -2050, 900, 1010, "RailHigh", f, "hazard")
    # Water channel (visual), waterfalls down the outer wall, truss beams.
    strip(-6600, 6600, -2600, -2100, 0, 3, "WaterChannel", f, "a_water")
    for x in (-6000, -3600, -1200, 1200, 3600, 6000):
        strip(x - 150, x + 150, -YO + 2, -YO + 12, 0, ZU - SLAB, "Waterfall", f, "a_water")
        light(x, -2800, 200, (0.4, 0.6, 0.9), 40, 800, "Spillway")
    for x in range(-6400, 6401, 800):
        box(x - 30, x + 30, -YO, -YB, ZU - SLAB - 140, ZU - SLAB, "SpillTruss", f, "rust")
    for x in range(-6000, 6001, 1200):
        light(x, -2850, 700, RUST, 80, 1100, "Spillway")
        light(x + 600, -1880, 1150, RUST, 60, 1000, "Spillway")
    for s in (-1, 1):
        jump_pad(s * 3200, -2350, 0, (0, 0, 2000), "HatchLiftS", f, tags=[P2])
        box(*X(s, 4900, 5100), -2950, -2750, 450, 510, "FloorCacheS", f, "steel")
        beam(s * 5000, -2850, 510, 500, "a_loot", "FloorLootS", f, None, diamond_z=120)


def build_bases():
    for s in (-1, 1):
        t = TEAM[s]
        f = "Bases/" + t["name"]
        # ---- ground: core vault
        holes = [(*X(s, XG, XG + 100), -YK, YK, 0, 1000), (*X(s, XG, XG + 100), 1750, 2250, 0, 600),
                 (*X(s, XG, XG + 100), 2450, 2950, 0, 600), (*X(s, XG, XG + 100), -2950, -1800, 0, 1300)]
        solid(*X(s, XG, XG + 100), -YO, YO, 0, ZU - SLAB, holes, "VaultFront", f, t["mat"])
        cyl(s * 7800, 0, 0, 520, 100, "CorePlinth", f, "steel")
        cyl(s * 7800, 0, 100, 260, 800, "TeamCore", f, t["emat"])
        ring(s * 7800, 0, 950, 360, 40, 40, 12, "CoreHalo", f, t["emat"])
        light(s * 7800, 0, 600, t["rgb"], 800, 2500, "Bases", shadows=True)
        for y in (-650, 650):
            box(*X(s, 7200, 7350), y - 150, y + 150, 0, 200, "CoreShieldPylon", f, "steel")
        strip(*X(s, 6500, 6550), -YK, YK, 0, 2, "TerritoryLine", f, t["emat"])
        sign("{} TERRITORY".format(t["name"]), s * 6380, 0, 5, "+X" if s < 0 else "-X", f, size=60, color=t["tc"], floor=True)
        jump_pad(s * 7600, -2250, 0, (0, 0, 2000), "VaultLift", f, tags=[P2])
        sign("{} // CORE VAULT".format(t["name"]), s * 8390, 0, 1100, "+X" if s < 0 else "-X", f, size=110, color=t["tc"])

        # ---- upper: spawn bay
        holes = [(*X(s, XG, XG + 100), 1900, 2700, ZU, ZU + 500), (*X(s, XG, XG + 100), -400, 400, ZU, ZU + 500),
                 (*X(s, XG, XG + 100), -2700, -1900, ZU, ZU + 500),
                 (*X(s, XG, XG + 100), 900, 1400, 2300, 2750), (*X(s, XG, XG + 100), -1400, -900, 2300, 2750)]
        solid(*X(s, XG, XG + 100), -YO, YO, ZU, ZROOF, holes, "SpawnFront", f, t["mat"])
        # Balcony inside the front wall at 7 m, reached by spawn lifts, with two high exits to perches.
        box(*X(s, XG + 100, 7300), -1500, 1500, 2260, 2300, "SpawnBalcony", f, "grate")
        for y in (-1300, 1300):
            jump_pad(s * 7550, y, ZU, (-s * 250, 0, 1350), "SpawnLift", f)
            box(*X(s, 6200, XG), y - 300 if y > 0 else y - 300, y + 300, 2260, 2300, "Perch", f, "grate")
        # Three spawn bays with shield doors.
        for y in (-1800, 0, 1800):
            for fy in (y - 450, y + 450):
                box(*X(s, 7800, XW), fy - 50, fy + 50, ZU, 2800, "BayFin", f, t["mat"])
            box(*X(s, 7800, XW), y - 500, y + 500, 2800, 2860, "BayCanopy", f, "steel")
            strip(*X(s, 7795, 7805), y - 400, y + 400, ZU, 2600, "ShieldDoor", f, t["amat"])
            strip(*X(s, 7780, 7800), y - 400, y + 400, 2790, 2800, "BayLight", f, t["emat"])
            light(s * 8100, y, 2500, t["rgb"], 120, 1100, "Bases")
        sign("{} // {}".format(t["name"], t["call"]), s * 8390, 0, 3150, "+X" if s < 0 else "-X", f, size=150, color=t["tc"])
        # Fusion station (weapon crafting) and armory.
        box(*X(s, 7200, 7400), 2650, 2850, ZU, ZU + 110, "FusionStation", f, "steel")
        strip(*X(s, 7210, 7390), 2660, 2840, ZU + 110, ZU + 115, "FusionTop", f, "e_purple")
        sign("FUSION STATION", s * 7300, 2750, ZU + 260, "+X" if s < 0 else "-X", f, size=40, color=(190, 120, 255))
        box(*X(s, 7200, 7400), -2850, -2650, ZU, ZU + 110, "Armory", f, "steel")
        strip(*X(s, 7210, 7390), -2840, -2660, ZU + 110, ZU + 115, "ArmoryTop", f, "e_yellow")
        sign("ARMORY", s * 7300, -2750, ZU + 260, "+X" if s < 0 else "-X", f, size=40, color=(255, 200, 60))
        light(s * 7300, 0, 3000, t["rgb"], 200, 2200, "Bases")


# ================================================================ upper floor

def build_atrium():
    """Centre, upper floor: the reactor device under the sky opening, two balcony tiers."""
    f = "UpperFloor/Atrium"
    # Crown on top of the core (C2), gyroscope rings, lift pads.
    cyl(0, 0, 2500, 650, 60, "CoreCrown", f, "steel")
    ring(0, 0, 2560, 640, 20, 4, 24, "CrownGlow", f, "e_orange")
    ring(0, 0, 2050, 950, 30, 30, 20, "GyroRingLow", f, "e_orange")
    ring(0, 0, 2350, 800, 25, 25, 20, "GyroRingHigh", f, "e_orange")
    for s in (-1, 1):
        jump_pad(s * 1500, 0, ZU, (-s * 700, 0, 1500), "CrownLift", f)
        for sy in (-1, 1):
            jump_pad(s * 1500, sy * 1000, ZU, (0, 0, 1300), "TierLift", f)
    # Tier 1 (7 m): a full ring. Tier 2 (12 m): north and south, flush with the roof decks.
    solid(-XC, XC, -1600, 1600, 2160, 2200, [(-1600, 1600, -1200, 1200, 2160, 2200)], "Tier1", f, "grate")
    for sy in (-1, 1):
        ya, yb = (1300, 1600) if sy > 0 else (-1600, -1300)
        box(-1500, 1500, ya, yb, 2760, 2800, "Tier2", f, "grate")
        yr = 1200 if sy > 0 else -1210
        for x0, x1 in ((-1600, -400), (400, 1600)):
            box(x0, x1, yr, yr + 10, 2200, 2300, "Tier1Rail", f, "hazard")
    for x in (-1600, 1600):
        box(x - 10, x, -1200, -400, 2200, 2300, "Tier1RailSide", f, "hazard")
        box(x - 10, x, 400, 1200, 2200, 2300, "Tier1RailSide", f, "hazard")
    # Corner columns.
    for sx in (-1, 1):
        for sy in (-1, 1):
            box(sx * XC - 100, sx * XC + 100, sy * 1600 - 100, sy * 1600 + 100, ZU, ZROOF, "AtriumColumn", f, "concrete")
    # VESPER banners (moodboard) and the circuit jumbotron.
    for sx in (-1, 1):
        box(sx * 1900 - 10, sx * 1900 + 10, -300, 300, 2400, 3450, "Banner", f, "steel", collision=False)
        sign("V\nE\nS\nP\nE\nR", sx * (1900 - 15 * sx), 0, 2930, "+X" if sx < 0 else "-X", f, size=110, color=(200, 200, 205))
    box(-350, 350, -350, 350, 3050, 3300, "CircuitJumbotron", f, "steel", collision=False)
    for face in ("+X", "-X", "+Y", "-Y"):
        off = 360
        px, py = {"+X": (off, 0), "-X": (-off, 0), "+Y": (0, off), "-Y": (0, -off)}[face]
        sign("PRESSURE\nCIRCUIT", px, py, 3175, face, f, size=60, color=(255, 120, 40))
    light(0, 0, 3200, (1.0, 0.4, 0.2), 300, 2600, "Atrium")
    for sx in (-1, 1):
        for sy in (-1, 1):
            light(sx * 1800, sy * 1400, 3000, SODIUM, 70, 1500, "Atrium")
    ring(0, 0, ZU + 2, 1750, 20, 2, 8, "AtriumFloorRing", f, "e_track")


def build_command_deck_and_greenhouse():
    """The two alcoves north and south of the atrium, both with roof decks at 12 m."""
    for sy, name in ((1, "CommandDeck"), (-1, "Greenhouse")):
        f = "UpperFloor/" + name
        y_in, y_out = 1600 * sy, YO * sy
        ya, yb = min(1600 * sy, 1700 * sy), max(1600 * sy, 1700 * sy)
        # Front wall onto the atrium: two doors and a long window.
        solid(-1500, 1500, ya, yb, ZU, 2700, [(-1400, -1000, ya, yb, ZU, ZU + 450), (1000, 1400, ya, yb, ZU, ZU + 450),
                                              (-700, 700, ya, yb, 1850, 2500)], name + "Front", f, "concrete")
        box(-700, 700, (ya + yb) / 2 - 15, (ya + yb) / 2 + 15, 1850, 2500, name + "Window", f, "glass", shadows=False)
        # Side walls with doors into the connectors.
        for sx in (-1, 1):
            solid(sx * 1500, sx * 1600, min(y_in, y_out), max(y_in, y_out), ZU, 2700,
                  [(sx * 1500, sx * 1600, min(2100 * sy, 2600 * sy), max(2100 * sy, 2600 * sy), ZU, ZU + 450)], name + "Side", f, "concrete")
        # Roof deck (covers the connectors too, except the lift holes).
        lift_holes = [(sx * 1650, sx * 1950, min(2700 * sy, YO * sy), max(2700 * sy, YO * sy), 0, 9999) for sx in (-1, 1)]
        x_span = 4500 if sy > 0 else 2000
        solid(-x_span, x_span, min(1600 * sy, YO * sy), max(1600 * sy, YO * sy), 2700, 2800, lift_holes, name + "Roof", f, "steel")
        for sx in (-1, 1):
            jump_pad(sx * 1800, 2850 * sy, ZU, (0, -sy * 150, 1650), name + "RoofLift", f)
        # Roof deck edge rail and some high cover.
        for sx in (-1, 1):
            box(sx * 300, sx * 900, 2200 * sy - 75, 2200 * sy + 75, 2800, 2930, name + "RoofCover", f, "steel")

    # --- Command Deck interior: consoles, the big screen in front of the red-sky window.
    f = "UpperFloor/CommandDeck"
    for y0, xs in ((2100, ((-1000, -200), (200, 1000))), (2500, ((-1200, -400), (400, 1200)))):
        for a, b in xs:
            box(a, b, y0, y0 + 150, ZU, ZU + 100, "Console", f, "steel")
            strip(a + 20, b - 20, y0 + 20, y0 + 130, ZU + 100, ZU + 103, "ConsoleScreen", f, "e_blue")
    box(-600, 600, 2840, 2880, 2100, 2550, "BigScreen", f, "e_blue", shadows=False)
    for x in (-1200, 1200):
        box(x - 200, x + 200, 2960, 2990, 2000, 2300, "WallScreen", f, "e_blue", collision=False, shadows=False)
    light(0, 2600, 2300, BLUE, 250, 1600, "CommandDeck")
    light(0, 2000, 2500, BLUE, 80, 1200, "CommandDeck")
    light(0, 3200, 2200, (1.0, 0.25, 0.15), 200, 900, "CommandDeck", label="RedSkySpill")
    sign("COMMAND DECK", 0, 1595, 2620, "-Y", f, size=50, color=(120, 180, 255))

    # --- Greenhouse interior: overgrown planters, a tree, vines.
    f = "UpperFloor/Greenhouse"
    for a, b, y0 in ((-1300, -500, -2200), (500, 1300, -2200), (-1300, -500, -2650), (500, 1300, -2650)):
        box(a, b, y0 - 150, y0, ZU, ZU + 120, "Planter", f, "moss")
    cyl(0, -2650, ZU, 60, 900, "TreeTrunk", f, "rust")
    box(-450, 450, -3000 + 50, -2250, 2300, 2650, "TreeCanopy", f, "moss", collision=False)
    for x in (-1100, -650, 650, 1100):
        strip(x - 60, x + 60, -1900, -1890, 1900, 2700, "Vine", f, "moss")
    light(0, -2300, 2500, GROW, 200, 1600, "Greenhouse")
    light(0, -3200, 2200, (1.0, 0.25, 0.15), 200, 900, "Greenhouse", label="RedSkySpill")
    sign("GREENHOUSE", 0, -1595, 2620, "+Y", f, size=50, color=(150, 255, 120))


def build_upper_bands():
    for s in (-1, 1):
        t = TEAM[s]
        # ---- walls between the canyon walkways and the bands (doors line up across the canyon)
        doors = [(2400, 2900), (3900, 4400), (5300, 5800), (6200, 6600)]
        for sy in (-1, 1):
            ya, yb = (1600, YB) if sy > 0 else (-YB, -1600)
            solid(*X(s, XC, XG), ya, yb, ZU, 2700, [(*X(s, a, b), ya, yb, ZU, ZU + 450) for a, b in doors],
                  "BandWall{}".format("N" if sy > 0 else "S"), "UpperFloor/Walkways", "concrete")
            # Walkway cover.
            y0, y1 = (YK + 60, YK + 160) if sy > 0 else (-YK - 160, -YK - 60)
            for a, b in ((2600, 3300), (4900, 5300), (5900, 6400)):
                box(*X(s, a, b), y0, y1, ZU, ZU + 120, "WalkwayCover", "UpperFloor/Walkways", "steel")
        # Phase 1 deck cover (sinks with the plates).
        for a, b, y0, y1, h in ((3000, 3300, -150, 150, 130), (4600, 4900, 300, 600, 250), (4600, 4900, -600, -300, 250), (5800, 6050, -150, 150, 130)):
            box(*X(s, a, b), y0, y1, ZU, ZU + h, "DeckCover", "UpperFloor/RetractingDeck", "retract", tags=[P1])
        for x in (3200, 5200):
            light(s * x, 0, 2500, TEAL, 450, 2600, "MainDeck")

        # ---- north: relay wing (offices) and turbine hall
        f = "UpperFloor/RelayWing_" + t["name"]
        solid(*X(s, 2000, 2100), YB, YO, ZU, 2700, [(*X(s, 2000, 2100), 2000, 2600, ZU, ZU + 450)], "RelayEnd", f, "concrete")
        solid(*X(s, 3150, 3250), YB, YO, ZU, 2700, [(*X(s, 3150, 3250), 2200, 2700, ZU, ZU + 450)], "RelayPartition", f, "concrete")
        solid(*X(s, 4400, 4500), YB, YO, ZU, 2700, [(*X(s, 4400, 4500), 2100, 2700, ZU, ZU + 450)], "RelayTurbineWall", f, "concrete")
        for a, b, y0 in ((2400, 2900, 2600), (3500, 4100, 2050)):
            box(*X(s, a, b), y0, y0 + 150, ZU, ZU + 100, "RelayDesk", f, "steel")
            strip(*X(s, a + 20, b - 20), y0 + 20, y0 + 130, ZU + 100, ZU + 103, "RelayScreen", f, "e_blue")
        box(*X(s, 3600, 3800), 2600, 2800, ZU, ZU + 60, "RelayCache", f, "steel")
        beam(s * 3700, 2700, ZU + 60, 500, "a_loot", "RelayLoot", f, None, diamond_z=120)
        light(s * 2700, 2300, 2500, BLUE, 80, 1000, "Relay")
        light(s * 3800, 2300, 2500, BLUE, 80, 1000, "Relay")

        f = "UpperFloor/TurbineHall_" + t["name"]
        cyl(s * 5650, 2350, ZU, 450, 1300, "Turbine", f, "steel")
        for z in (ZU + 300, ZU + 800, ZU + 1250):
            ring(s * 5650, 2350, z, 470, 30, 40, 16, "TurbineBand", f, "e_teal")
        monkey_bar(s * 4950, 2350, 2100, 400, "MonkeyBarLow", f)
        monkey_bar(s * 5030, 2350, 2550, 400, "MonkeyBarHigh", f)
        light(s * 5650, 2350, 3300, TEAL, 250, 1800, "Turbine")
        light(s * 6400, 1900, 2000, TEAL, 80, 900, "Turbine")

        # ---- south: hydroponics
        f = "UpperFloor/Hydroponics_" + t["name"]
        solid(*X(s, 2000, 2100), -YO, -YB, ZU, 2700, [(*X(s, 2000, 2100), -2600, -2100, ZU, ZU + 450)], "HydroEnd", f, "concrete")
        for a, b in ((2300, 2850), (3600, 4200), (4800, 5400), (6000, 6500)):
            box(*X(s, a, b), -2500, -2300, ZU, ZU + 120, "PlanterRow", f, "moss")
            strip(*X(s, a + 20, b - 20), -2490, -2310, ZU + 120, ZU + 123, "GrowStrip", f, "e_green")
        for a, b in ((3800, 4300), (5600, 6100)):
            box(*X(s, a, b), -2000, -1850, ZU, ZU + 130, "PlanterLow", f, "moss")
        box(*X(s, 3400, 6400), -YO, -2700, 2160, 2200, "HydroWalkway", f, "grate")
        ramp(*(X(s, 2400, 3400)[0],), -YO, ZU, 1000, 300, 600, "-X" if s < 0 else "+X", "HydroRamp", f, "grate")
        for x in (2500, 3300, 4100, 4900, 5700, 6500):
            strip(*X(s, x - 60, x + 60), -2100, -2090, 2500, 3500, "HangingVine", f, "moss")
            strip(*X(s, x + 200, x + 300), -2850, -2840, 2800, 3500, "HangingVine", f, "moss")
        box(*X(s, 3900, 4100), -2250, -2050, ZU, ZU + 60, "HydroCache", f, "steel")
        beam(s * 4000, -2150, ZU + 60, 500, "a_loot", "HydroLoot", f, None, diamond_z=120)
        for x in (2900, 4400, 5900):
            light(s * x, -2400, 2600, GROW, 150, 1400, "Hydroponics")


# ================================================================ gameplay data

def build_components():
    f = "Gameplay/Components"
    for x, y, z, code, label in ((0, 2375, ZU, "C1", "COMMAND DECK"), (0, 0, 2560, "C2", "CORE CROWN"), (0, -2375, ZU, "C3", "GREENHOUSE")):
        cyl(x, y, z, 120, 40, "ComponentPedestal_" + code, f, "steel", tags=[P1])
        beam(x, y, z + 40, 1200, "a_loot", "Component_" + code, f, [P1], diamond_z=140)
        light(x, y, z + 200, (0.6, 0.2, 1.0), 50, 700, "Components")
        objective(x, y, z + 160, code, "REACTOR COMPONENT // " + label, 1, (0.72, 0.35, 1.0))


def build_zones():
    G = "GROUND FLOOR"
    U = "UPPER FLOOR"
    zg, zu = (-100, ZU - SLAB), (ZU - SLAB, ZROOF)
    zone(-XC, XC, -1600, 1600, *zg, "REACTOR CORE", "SECTOR 00", G, (1.0, 0.45, 0.1))
    zone(-XG, XG, -YK, YK, *zg, "PAYLOAD CANYON", "SECTOR 07", G, (0.15, 0.9, 0.85))
    for code, a, b in (("B1", -6800, -4800), ("B2", -4800, -2400), ("B3", -2400, 0), ("B4", 0, 2400), ("B5", 2400, 4800), ("B6", 4800, 6800)):
        zone(a, b, YB, YO, *zg, "SERVICE CORRIDOR " + code, "SECTOR " + code, G, (0.85, 0.85, 0.8))
    zone(-XG, XG, -YO, -YB, *zg, "SPILLWAY GANTRIES", "SECTOR S-4", G, (1.0, 0.45, 0.15))
    zone(-XG, XG, -YO, YO, *zu, "MAIN DECK", "SECTOR 12", U, (1.0, 0.55, 0.15))
    zone(-XG, XG, YK, YB, *zu, "NORTH WALKWAY", "SECTOR 12-N", U, (0.15, 0.9, 0.85))
    zone(-XG, XG, -YB, -YK, *zu, "SOUTH WALKWAY", "SECTOR 12-S", U, (0.15, 0.9, 0.85))
    zone(-XC, XC, -1600, 1600, *zu, "REACTOR ATRIUM", "SECTOR 20", U, (1.0, 0.45, 0.1))
    zone(-1500, 1500, YB, YO, ZU - SLAB, 2700, "COMMAND DECK", "SECTOR 21", U, (0.3, 0.6, 1.0))
    zone(-1500, 1500, -YO, -YB, ZU - SLAB, 2700, "GREENHOUSE", "SECTOR 22", U, (0.5, 1.0, 0.3))
    zone(-4500, 4500, 1300, YO, 2700, ZROOF, "OVERWATCH ROOF", "SECTOR 21-R", U, (1.0, 0.8, 0.2))
    zone(-2000, 2000, -YO, -1300, 2700, ZROOF, "GREENHOUSE ROOF", "SECTOR 22-R", U, (1.0, 0.8, 0.2))
    zone(-700, 700, -700, 700, 2400, ZROOF, "CORE CROWN", "SECTOR 20-C", U, (1.0, 0.45, 0.1))
    for s in (-1, 1):
        t = TEAM[s]
        zone(*X(s, XG, XW), -YO, YO, *zg, t["name"] + " CORE VAULT", "SECTOR " + t["call"] + "-0", G, t["rgb"])
        zone(*X(s, XG, XW), -YO, YO, *zu, t["name"] + " SPAWN BAY", "SECTOR " + t["call"], U, t["rgb"])
        zone(*X(s, XC, 4450), YB, YO, ZU - SLAB, 2700, "RELAY WING " + t["name"], "SECTOR 14", U, (0.3, 0.6, 1.0))
        zone(*X(s, 4450, XG), YB, YO, *zu, "TURBINE HALL " + t["name"], "SECTOR 15", U, (0.15, 0.9, 0.85))
        zone(*X(s, 1500, XG), -YO, -YB, *zu, "HYDROPONICS " + t["name"], "SECTOR 16", U, (0.5, 1.0, 0.3))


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
                        ("auto_exposure_bias", 1.2), ("bloom_intensity", 0.9), ("vignette_intensity", 0.45),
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


# ================================================================ length

PERIOD = 5200             # one repeat of a wing: its 4800 plus a 400 breathing space
REPEATS = 4               # extra copies of the wing on each side
SHIFT = XC + (REPEATS + 1) * PERIOD - XG  # how far the bases move out
BASE_EDGE = XG - 300      # endpoints this far out belong to the base
CP_MID = 14000            # where the mid checkpoints sit on the long map (authored at 3200)


def _out(v):
    """An end of a long piece: it moves with the base if it reached the base."""
    return v + math.copysign(SHIFT, v) if abs(v) >= BASE_EDGE else v


def _shift(actor, dx):
    actor.set_actor_location(actor.get_actor_location() + unreal.Vector(dx, 0, 0), False, True)


def _span(actor):
    if isinstance(actor, unreal.PressureMapZone):
        x, half = actor.get_actor_location().x, actor.get_editor_property("extent").x
        return x - half, x + half
    if isinstance(actor, unreal.StaticMeshActor):
        origin, extent = actor.get_actor_bounds(False)
        return origin.x - extent.x, origin.x + extent.x
    x = actor.get_actor_location().x
    return x, x


def _resize(actor, x0, x1):
    """Gives a box (or zone) the new world X range."""
    old0, old1 = _span(actor)
    if abs(x0 - old0) < 1 and abs(x1 - old1) < 1:
        return
    loc = actor.get_actor_location()
    if isinstance(actor, unreal.PressureMapZone):
        extent = actor.get_editor_property("extent")
        actor.set_editor_property("extent", unreal.Vector((x1 - x0) / 2.0, extent.y, extent.z))
        actor.set_actor_location(unreal.Vector((x0 + x1) / 2.0, loc.y, loc.z), False, True)
        return
    ratio = (x1 - x0) / (old1 - old0)
    scale = actor.get_actor_scale3d()
    if abs(actor.get_actor_forward_vector().x) > 0.7:
        scale.x *= ratio
    else:
        scale.y *= ratio
    actor.set_actor_scale3d(scale)
    loc.x = (x0 + x1) / 2.0 + (loc.x - (old0 + old1) / 2.0) * ratio
    actor.set_actor_location(loc, False, True)


def _clone(actor, dx):
    """A copy of one of this script's actors, moved along X. (EditorActorSubsystem.duplicate_actor
    crashes in the commandlet.)"""
    loc, rot = actor.get_actor_location() + unreal.Vector(dx, 0, 0), actor.get_actor_rotation()
    tags = [str(t) for t in actor.get_editor_property("tags")]
    folder = str(actor.get_folder_path())
    if isinstance(actor, unreal.StaticMeshActor):
        src = actor.static_mesh_component
        copy = _mesh(src.get_editor_property("static_mesh"), loc, rot, actor.get_actor_scale3d(), src.get_material(0),
                     actor.get_actor_label(), folder, collision=src.get_collision_enabled() != unreal.CollisionEnabled.NO_COLLISION,
                     tags=tags or None, shadows=src.get_editor_property("cast_shadow"),
                     mobile=src.get_editor_property("mobility") == unreal.ComponentMobility.MOVABLE)
    elif isinstance(actor, unreal.PointLight):
        src = actor.light_component
        c = src.get_editor_property("light_color")
        copy = light(loc.x, loc.y, loc.z, (0, 0, 0), src.get_editor_property("intensity"), src.get_editor_property("attenuation_radius"),
                     folder.split("/", 1)[1], shadows=src.get_editor_property("cast_shadows"), label=actor.get_actor_label())
        copy.light_component.set_editor_property("light_color", c)
    elif isinstance(actor, unreal.TextRenderActor):
        src = actor.text_render
        copy = actors.spawn_actor_from_class(unreal.TextRenderActor, loc, rot)
        for name in ("text", "world_size", "font", "horizontal_alignment", "vertical_alignment", "text_render_color"):
            copy.text_render.set_editor_property(name, src.get_editor_property(name))
        copy.text_render.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        _finish(copy, actor.get_actor_label(), folder, tags, False)
    elif isinstance(actor, unreal.PressureMonkeyBar):
        copy = monkey_bar(loc.x, loc.y, loc.z, actor.get_editor_property("length"), actor.get_actor_label(), folder)
    elif actor.get_class() == JUMP_PAD:
        v = actor.get_editor_property("Velocity")
        copy = jump_pad(loc.x, loc.y, loc.z, (v.x, v.y, v.z), actor.get_actor_label(), folder, tags=tags or None)
    else:
        raise RuntimeError("widen() cannot copy a {}".format(actor.get_class().get_name()))
    return copy


def widen():
    tiled = 0
    for actor in actors.get_all_level_actors():
        folder = str(actor.get_folder_path())
        if folder.startswith(("Exterior", "Lighting/Sky")):
            continue
        x0, x1 = _span(actor)
        centre = (x0 + x1) / 2.0
        s = 1 if centre >= 0 else -1
        straddles = x0 < -1 and x1 > 1
        lo, hi = (0, max(-x0, x1)) if straddles else sorted((abs(x0), abs(x1)))

        if "Checkpoints" in folder or isinstance(actor, unreal.PressureObjectiveMarker):  # spaced out, not repeated
            if 2400 < abs(centre) < 4000:
                _shift(actor, s * (CP_MID - 3200))
            elif 5000 < abs(centre) < 6600:
                _shift(actor, s * SHIFT)
            elif abs(centre) >= BASE_EDGE:
                _shift(actor, s * SHIFT)
        elif "Bases" in folder:
            _shift(actor, s * SHIFT)
        elif hi <= XC + 1:
            continue
        elif straddles:
            _resize(actor, _out(x0), _out(x1))
        elif lo >= BASE_EDGE:
            _shift(actor, s * SHIFT)
        elif (folder in ("Shell", "UpperFloor/Slab") or isinstance(actor, unreal.PressureMapZone)
              or hi > XG + 101 or lo < XC - 100 or "Hatch" in actor.get_actor_label()):
            _resize(actor, _out(x0), _out(x1))  # long pieces stretch; one-offs stay put
        else:
            if hi >= XG - 1:  # reaches the end of the wing: bridge the breathing space
                _resize(actor, x0 - (PERIOD - (XG - XC)) if s < 0 else x0, x1 + (PERIOD - (XG - XC)) if s > 0 else x1)
            for k in range(1, REPEATS + 1):
                _clone(actor, s * k * PERIOD)
                tiled += 1
    unreal.log_warning("REACTOR widened: end walls at +/-{}, {} wing copies".format(XW + SHIFT, tiled))


def dock_ship():
    """The party's ship, outside the west end wall: its ramp ends just inside the middle spawn bay."""
    path = os.path.join(unreal.Paths.project_dir(), "Scripts", "build_ship_hub.py")
    spec = importlib.util.spec_from_file_location("build_ship_hub", path)
    ship = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(ship)
    ramp_tip = 1600 + ship.RAMP_RUN
    ship.build_docked(unreal.Vector(-(XW + SHIFT) + 100 - ramp_tip, 0, ZU - ship.LOWER + ship.RAMP_DROP))


# ================================================================ main

def main():
    global M
    M = build_materials()

    if eal.does_asset_exist(MAP_PATH):
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
        eal.delete_asset(MAP_PATH)
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)

    steps = (build_shell, build_exterior, build_upper_slab, build_reactor_chamber, build_spines, build_canyon,
             build_checkpoints, build_service_corridors, build_spillway, build_bases, build_atrium,
             build_command_deck_and_greenhouse, build_upper_bands, build_components, build_zones, build_atmosphere)
    for step in steps:
        step()
        unreal.log_warning("REACTOR built {}".format(step.__name__))
    widen()
    dock_ship()

    settings = world.get_world_settings() if hasattr(world, "get_world_settings") else world.k2_get_world_settings()
    settings.set_editor_property("default_game_mode", GAME_MODE)
    settings.set_editor_property("kill_z", -3000.0)

    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH):
        raise RuntimeError("Saving {} failed".format(MAP_PATH))
    unreal.log_warning("REACTOR saved {} with {} actors".format(MAP_PATH, len(actors.get_all_level_actors())))


main()
