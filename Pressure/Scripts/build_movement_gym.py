"""
Generates /Game/Maps/Lvl_MovementGym: a compact graybox map with one station per movement ability
and two parkour routes. Edit this script, not the map, and re-run it to rebuild:

  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<path to this file> -unattended -nullrhi

Layout (players spawn at the west end facing +X; +Y is to your right):
  south      jump-height blocks, mantle blocks (they double as the start of Route A)
  south-mid  raised walkway with gaps
  centre     spawn area, strafe pillars, grapple tower, jump pad, grapple-only deck
  north-mid  slide deck and ramps, crawl tunnel
  north      wall-run corridor, wall-jump shaft, shaft deck
  east       monkey-bar tower (three bars climbing to a 12.5 m platform)
  Route A    numbered markers A1..A8: mantles, jumps, grapple, dash-jump, wall run, slide, tunnel
  Route B    speed loop around the perimeter walls (bhop + wall run), markers B1..B4

Sizes come from UPressureMovementComponent. NOTE: the stations below were laid out for the
2026-11-23 numbers (walk 325, JumpZ 520, gravity 1372: single jump ~98 cm high / ~2.5 m long at
walk, double ~197 cm / ~4.2 m; dash 750). On 2026-12-09 walk went to 1500 (every horizontal speed
x4.6) and gravity to 980, so jumps are now ~138 cm high and much longer: the gaps are easy now.
Unchanged: mantle reaches 2 m above your feet; crouch/slide capsule 68 cm tall; grapple range 18 m.
Monkey bars: launching off a bar rises ~6 m (1100 cm/s up at gravity 980).
"""
import unreal

MAP_PATH = "/Game/Maps/Lvl_MovementGym"

CUBE = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cube")          # 100 cm, pivot at min corner
RAMP = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Ramp")          # 100 cm wedge, high edge at y=0, falls toward +y
CYLINDER = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cylinder")  # r 50, h 100, pivot at bottom centre
PLANE = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Plane")        # 100 cm, pivot at centre
JUMP_PAD = unreal.load_asset("/Game/LevelPrototyping/Interactable/JumpPad/BP_JumpPad").generated_class()
GAME_MODE = unreal.load_asset("/Game/FirstPerson/Blueprints/BP_FirstPersonGameMode").generated_class()

MAT_FLOOR = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray")
MAT_BLOCK = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02")
MAT_DARK = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark")

YELLOW = unreal.Color(255, 200, 40, 255)
WHITE = unreal.Color(230, 230, 230, 255)
ROUTE_A = unreal.Color(60, 220, 255, 255)
ROUTE_B = unreal.Color(255, 110, 200, 255)

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


# ---------------------------------------------------------------- helpers

def _mesh_actor(mesh, location, rotation, scale, material, label, folder, collision=True):
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, location, rotation)
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_world_scale3d(scale)
    if material:
        comp.set_material(0, material)
    if not collision:
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def box(x, y, z, size_x, size_y, size_z, label, folder, material=MAT_BLOCK):
    """Axis-aligned block from corner (x, y, z), extending +X/+Y/+Z."""
    return _mesh_actor(CUBE, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0),
                       unreal.Vector(size_x / 100.0, size_y / 100.0, size_z / 100.0), material, label, folder)


def ramp(x, y, z, length, width, height, rising, label, folder, material=MAT_BLOCK):
    """Ramp covering x..x+length, y..y+width. rising=True climbs toward +X, False descends toward +X."""
    scale = unreal.Vector(width / 100.0, length / 100.0, height / 100.0)
    if rising:   # yaw +90: high edge at the actor's x, footprint extends toward -X
        return _mesh_actor(RAMP, unreal.Vector(x + length, y, z), unreal.Rotator(roll=0, pitch=0, yaw=90),
                           scale, material, label, folder)
    # yaw -90: high edge at the actor's x, footprint extends toward +X and -Y
    return _mesh_actor(RAMP, unreal.Vector(x, y + width, z), unreal.Rotator(roll=0, pitch=0, yaw=-90),
                       scale, material, label, folder)


def pillar(x, y, radius, height, label, folder):
    return _mesh_actor(CYLINDER, unreal.Vector(x, y, 0), unreal.Rotator(0, 0, 0),
                       unreal.Vector(radius / 50.0, radius / 50.0, height / 100.0), MAT_BLOCK, label, folder)


def sign_font(size):
    """The game font; big signs get the detailed title weight."""
    name = "F_PressureTitle" if size >= 60 else "F_PressureSolid"
    return unreal.load_asset("/Game/Pressure/Fonts/" + name)


def sign(text, x, y, z, folder, size=40.0, color=YELLOW):
    """Floating text readable from the west (players look toward +X, so the text faces -X)."""
    actor = actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 180))
    tr = actor.text_render
    tr.set_text(text)
    tr.set_world_size(size)
    tr.set_font(sign_font(size))
    tr.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    tr.set_vertical_alignment(unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
    tr.set_text_render_color(color)
    tr.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    actor.set_actor_label("Sign_" + text.split("\n")[0].replace(" ", "_")[:40])
    actor.set_folder_path(folder)
    return actor


def marker(route, number, text, x, y, z, color):
    """A big route number with a hint under it."""
    f = "Routes/" + route
    sign("{}{}".format(route, number), x, y, z + 70, f, size=60, color=color)
    if text:
        sign(text, x, y, z + 25, f, size=24, color=WHITE)


def jump_pad(x, y, z, up_velocity, label, folder):
    pad = actors.spawn_actor_from_class(JUMP_PAD, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    pad.set_editor_property("Velocity", unreal.Vector(0, 0, up_velocity))
    pad.set_actor_label(label)
    pad.set_folder_path(folder)
    return pad


# ---------------------------------------------------------------- arena 40 m x 32 m

X0, X1, Y0, Y1 = -400, 3600, -1600, 1600


def build_environment():
    f = "Environment"
    box(X0, Y0, -100, X1 - X0, Y1 - Y0, 100, "Floor", f, MAT_FLOOR)
    # Perimeter walls, 5 m tall: also wall-runnable (Route B).
    box(X0 - 100, Y0 - 100, 0, X1 - X0 + 200, 100, 500, "Wall_South", f)
    box(X0 - 100, Y1, 0, X1 - X0 + 200, 100, 500, "Wall_North", f)
    box(X0 - 100, Y0, 0, 100, Y1 - Y0, 500, "Wall_West", f)
    box(X1, Y0, 0, 100, Y1 - Y0, 500, "Wall_East", f)

    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000), unreal.Rotator(roll=0, pitch=-50, yaw=35))
    sun.light_component.set_editor_property("atmosphere_sun_light", True)
    sun.light_component.set_intensity(8.0)
    sun.set_folder_path(f)
    actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_folder_path(f)
    sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    sky.light_component.set_editor_property("real_time_capture", True)
    sky.light_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    sky.set_folder_path(f)
    actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, -100)).set_folder_path(f)


def build_spawn():
    f = "Spawn"
    for i, y in enumerate((-150, -50, 50, 150)):
        start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-250, y, 100), unreal.Rotator(0, 0, 0))
        start.set_actor_label("PlayerStart_{}".format(i + 1))
        start.set_folder_path(f)
    sign("PRESSURE  MOVEMENT GYM", 150, 0, 380, f, size=60)
    sign("Route A: cyan markers    Route B: pink markers", 150, 0, 320, f, size=26, color=WHITE)
    sign("console: pressure.MovementDebug 1", 150, 0, 285, f, size=22, color=WHITE)
    # Strafe pillars around the spawn area.
    for i, (x, y) in enumerate(((450, -300), (450, 300), (800, 0), (1050, -300), (1050, 300))):
        pillar(x, y, 35, 300, "StrafePillar_{}".format(i), "Stations/Strafe")


# ---------------------------------------------------------------- stations

def build_jump_heights():
    f = "Stations/JumpHeights"
    sign("JUMP HEIGHTS", 0, -1350, 330, f)
    for i, (h, text) in enumerate(((50, "50 cm\nhop"), (90, "90 cm\njump"), (150, "150 cm\ndouble jump"), (190, "190 cm\ndouble, at apex"))):
        x = 50 + i * 250
        box(x, -1500, 0, 180, 300, h, "Height_{}cm".format(h), f)
        sign(text, x + 90, -1350, h + 70, f, size=24, color=WHITE)


def build_mantle():
    """Blocks to climb by pushing into the ledge mid-air. Also the first steps of Route A."""
    f = "Stations/Mantle"
    sign("MANTLE: jump at a ledge and keep pushing forward\nhold Ctrl as you climb over = speed boost", 1950, -1330, 470, f, size=26)
    for i, h in enumerate((120, 170, 220, 280, 350)):
        x = 1200 + i * 320
        box(x, -1500, 0, 250, 350, h, "Mantle_{}cm".format(h), f)
        sign("{} cm".format(h), x + 125, -1325, h + 50, f, size=24, color=WHITE)


def build_gaps():
    f = "Stations/Gaps"
    y, w, h = -900, 350, 120
    sign("GAPS", 0, y + w / 2.0, 330, f)
    ramp(0, y, 0, 300, w, h, True, "Gaps_RampUp", f)
    box(300, y, 0, 300, w, h, "Gaps_Start", f)
    x = 600
    for gap, text in ((150, "1.5 m: walk off + jump"), (250, "2.5 m: jump"), (400, "4 m: double jump"), (550, "5.5 m: dash or bhop speed")):
        x += gap
        box(x, y, 0, 200, w, h, "Gaps_Landing_{}".format(gap), f)
        sign(text, x + 100, y + w / 2.0, h + 70, f, size=22, color=WHITE)
        x += 200


def build_grapple_and_pad():
    """Grapple tower, a jump pad to a 4 m ledge, and a 9 m deck only the grapple reaches."""
    f = "Stations/Grapple"
    pillar(1450, 0, 60, 900, "GrappleTower", f)
    sign("GRAPPLE (Q): aim at the tower top\njump or Q to let go", 1450, 0, 990, f, size=26)
    jump_pad(2150, 0, 0, 950, "JumpPad", f)
    box(2300, -300, 0, 300, 600, 400, "PadLedge_400cm", f)
    sign("jump pad + double jump", 2150, 0, 470, f, size=22, color=WHITE)
    box(2900, -400, 0, 600, 800, 900, "GrappleDeck_900cm", f)
    sign("9 m deck: grapple only", 2880, 0, 960, f, size=26)


def build_slide():
    """A 2 m deck with 20 and 30 degree down-ramps, then a crawl tunnel."""
    f = "Stations/Slide"
    y = 550
    sign("SLIDE: hold Ctrl at speed\nsteer by strafing", 0, 775, 330, f, size=26)
    ramp(0, y, 0, 429, 450, 200, True, "Slide_RampUp", f)              # 25 degrees up
    box(429, y, 0, 300, 450, 200, "Slide_Deck", f)
    ramp(729, y, 0, 550, 200, 200, False, "Slide_Down_20deg", f)       # 200 / tan(20)
    ramp(729, y + 250, 0, 346, 200, 200, False, "Slide_Down_30deg", f) # 200 / tan(30)
    sign("20 deg", 760, y + 100, 270, f, size=22, color=WHITE)
    sign("30 deg", 760, y + 350, 270, f, size=22, color=WHITE)
    # Crawl tunnel: 80 cm clearance. Standing (192 cm) won't fit; the 68 cm crouch/slide capsule does.
    tx, tl = 1600, 600
    box(tx, y, 0, tl, 50, 250, "Tunnel_WallSouth", f)
    box(tx, y + 400, 0, tl, 50, 250, "Tunnel_WallNorth", f)
    box(tx, y + 50, 80, tl, 350, 170, "Tunnel_Roof_80cm", f)
    sign("SLIDE UNDER: 80 cm", tx - 20, y + 225, 300, f, size=26)


def build_wallrun():
    """A wall-run corridor, a wall-jump shaft, and the deck at the top of the shaft."""
    f = "Stations/WallRun"
    sign("WALL RUN: jump at a wall while moving fast", 200, 1300, 470, f, size=26)
    box(200, 1100, 0, 1600, 50, 400, "Corridor_WallSouth", f)
    box(200, 1450, 0, 1600, 50, 400, "Corridor_WallNorth", f)
    sign("WALL-JUMP SHAFT: kick between the walls", 2080, 1250, 720, f, size=24)
    box(2100, 1100, 0, 400, 50, 600, "Shaft_WallSouth", f)
    box(2100, 1350, 0, 400, 50, 600, "Shaft_WallNorth", f)
    box(2500, 1050, 0, 500, 500, 500, "ShaftDeck_500cm", f)


def monkey_bar(x, y, z, length, label, folder):
    """A bar centred at (x, y, z) running along Y, with thin posts under each end."""
    bar = actors.spawn_actor_from_class(unreal.PressureMonkeyBar, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    bar.set_editor_property("length", length)
    bar.set_actor_label(label)
    bar.set_folder_path(folder)
    for end in (-1, 1):
        pillar(x, y + end * length / 2.0, 6, z, label + "_Post{}".format("L" if end < 0 else "R"), folder)
    return bar


def build_monkey_bars():
    """A tower of bars: jump up to the first, then jump off each bar to launch up to the next one,
    and from the last one onto the 12.5 m platform. Each bar is 4.5 m above the one before (a launch
    rises ~6 m) and a little further east, the way the launch carries you."""
    f = "Stations/MonkeyBars"
    y, width = 750, 400
    sign("MONKEY BARS: jump up to the bar\nthen press jump to launch up", 2950, y, 300, f, size=26)
    for i, (x, z) in enumerate(((3100, 300), (3180, 750), (3260, 1200))):
        monkey_bar(x, y, z, width, "MonkeyBar_{}cm".format(z), f)
        sign("{} m".format(z / 100.0), x - 60, y, z + 40, f, size=22, color=WHITE)
    box(3330, 500, 0, 270, 500, 1250, "MonkeyBarPlatform_1250cm", f)


# ---------------------------------------------------------------- routes

def build_route_a():
    """Mantle up the blocks, hop the stepping stones, grapple to the 9 m deck, dash-jump to the shaft
    deck, drop into the wall-run corridor heading west, slide down the ramps and through the tunnel."""
    f = "Routes/A"
    # Stepping stones from the top mantle block (350 cm, at x 2480..2730) toward the grapple deck.
    box(2950, -1150, 0, 300, 250, 380, "RouteA_Stone1_380cm", f)
    box(3050, -750, 0, 300, 250, 450, "RouteA_Stone2_450cm", f)
    marker("A", 1, "mantle the 120 cm block", 1325, -1325, 120, ROUTE_A)
    marker("A", 2, "mantle up to 350 cm", 2605, -1325, 350, ROUTE_A)
    marker("A", 3, "jump to the stone", 3100, -1025, 380, ROUTE_A)
    marker("A", 4, "grapple up to the 9 m deck", 3200, -625, 450, ROUTE_A)
    marker("A", 5, "dash + jump north to the shaft deck", 3200, 300, 900, ROUTE_A)
    marker("A", 6, "drop in, wall run west", 2750, 1300, 500, ROUTE_A)
    marker("A", 7, "slide down a ramp", 580, 775, 200, ROUTE_A)
    marker("A", 8, "slide through the tunnel", 1550, 775, 0, ROUTE_A)
    sign("FINISH", 2300, 775, 120, f, size=50, color=ROUTE_A)


def build_route_b():
    """Speed loop around the outside: bhop the straights, wall run the perimeter walls at the corners."""
    marker("B", 1, "bhop east along the south wall", -200, -1400, 0, ROUTE_B)
    marker("B", 2, "wall run the east wall north", 3400, -1400, 0, ROUTE_B)
    marker("B", 3, "bhop west along the north wall", 3400, 1400, 0, ROUTE_B)
    marker("B", 4, "wall run the west wall home", -200, 1400, 0, ROUTE_B)


# ---------------------------------------------------------------- main

def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)  # make sure the old map isn't loaded
        unreal.EditorAssetLibrary.delete_asset(MAP_PATH)

    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    build_environment()
    build_spawn()
    build_jump_heights()
    build_mantle()
    build_gaps()
    build_grapple_and_pad()
    build_slide()
    build_wallrun()
    build_monkey_bars()
    build_route_a()
    build_route_b()

    settings = world.get_world_settings() if hasattr(world, "get_world_settings") else world.k2_get_world_settings()
    settings.set_editor_property("default_game_mode", GAME_MODE)

    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH):
        raise RuntimeError("Saving {} failed".format(MAP_PATH))
    count = len(actors.get_all_level_actors())
    unreal.log_warning("GYM saved {} with {} actors".format(MAP_PATH, count))


main()
