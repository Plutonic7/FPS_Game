"""
Generates /Game/Maps/Lvl_MovementGym: a graybox map with one station per movement ability.

Re-run it any time to rebuild the map from scratch (the map is generated, so edit this
script, not the map):

  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<path to this file> -unattended -nullrhi

Layout: players spawn at the origin facing +X. Every station is a lane running along +X;
lanes sit side by side along Y. The floor uses a 1 m grid material, so distances can be read
off the ground.

Station sizes come from UPressureMovementComponent's numbers (keep them in sync):
  JumpZVelocity 520, gravity 980 * 1.4 = 1372, MaxWalkSpeed 650
  single jump apex  ~98 cm    double jump apex ~197 cm
  single jump air   0.76 s -> ~490 cm at walk speed
  double jump air   1.29 s -> ~840 cm at walk speed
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


def stripe(x, y_min, y_max, folder, label):
    """Dark line painted across a lane (no collision), used as a distance marker."""
    return _mesh_actor(PLANE, unreal.Vector(x, (y_min + y_max) / 2.0, 0.5), unreal.Rotator(0, 0, 0),
                       unreal.Vector(0.2, (y_max - y_min) / 100.0, 1), MAT_DARK, label, folder, collision=False)


def sign(text, x, y, z, folder, size=60.0, color=unreal.Color(255, 200, 40, 255)):
    """Floating text readable from spawn (players look toward +X, so the text faces -X)."""
    actor = actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 180))
    tr = actor.text_render
    tr.set_text(text)
    tr.set_world_size(size)
    tr.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    tr.set_vertical_alignment(unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
    tr.set_text_render_color(color)
    tr.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    actor.set_actor_label("Sign_" + text.split("\n")[0].replace(" ", "_")[:40])
    actor.set_folder_path(folder)
    return actor


def jump_pad(x, y, z, up_velocity, label, folder):
    pad = actors.spawn_actor_from_class(JUMP_PAD, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    pad.set_editor_property("Velocity", unreal.Vector(0, 0, up_velocity))
    pad.set_actor_label(label)
    pad.set_folder_path(folder)
    return pad


# ---------------------------------------------------------------- stations
# Lane centres along Y (each lane is about 1000 wide).
LANE_HEIGHTS, LANE_GAPS, LANE_RUNWAY, LANE_SPAWN, LANE_SLIDE, LANE_WALLRUN, LANE_TRAVERSAL = (
    -4500, -3000, -1500, 0, 1500, 3000, 4500)
START_X = 1000


def build_environment():
    f = "Environment"
    # Floor 145 m x 110 m, top surface at z = 0.
    box(-1500, -5500, -100, 14500, 11000, 100, "Floor", f, MAT_FLOOR)
    # Perimeter walls, 4 m tall.
    box(-1600, -5600, 0, 14700, 100, 400, "Wall_South", f)
    box(-1600, 5500, 0, 14700, 100, 400, "Wall_North", f)
    box(-1600, -5500, 0, 100, 11000, 400, "Wall_West", f)
    box(13000, -5500, 0, 100, 11000, 400, "Wall_East", f)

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
    for i, y in enumerate((-300, -100, 100, 300)):
        start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, y, 100), unreal.Rotator(0, 0, 0))
        start.set_actor_label("PlayerStart_{}".format(i + 1))
        start.set_folder_path(f)
    sign("PRESSURE  MOVEMENT GYM", 900, 0, 520, f, size=110)
    sign("console:  pressure.MovementDebug 1", 900, 0, 420, f, size=45, color=unreal.Color(200, 200, 200, 255))


def build_jump_heights():
    """Platforms of rising height: what single and double jump can reach."""
    f = "Stations/1_JumpHeights"
    y = LANE_HEIGHTS - 300
    sign("JUMP HEIGHTS", START_X - 100, LANE_HEIGHTS, 450, f, size=90)
    heights = [(50, "50 cm\ntoo tall to step up"), (90, "90 cm\nsingle jump"), (150, "150 cm\ndouble jump"),
               (190, "190 cm\ndouble jump, at apex"), (300, "300 cm\njump pad / wall jump")]
    for i, (h, text) in enumerate(heights):
        x = START_X + 200 + i * 900
        box(x, y, 0, 500, 600, h, "Height_{}cm".format(h), f)
        sign(text, x - 20, LANE_HEIGHTS, h + 120, f, size=45)


def build_gaps():
    """Raised walkway with gaps of increasing width. Falling in just drops you to the floor."""
    f = "Stations/2_Gaps"
    y, w, h = LANE_GAPS - 400, 800, 150
    sign("GAPS  (fall = walk back to the ramp)", START_X - 100, LANE_GAPS, 450, f, size=70)
    ramp(START_X, y, 0, 600, w, h, True, "Gaps_RampUp", f)
    x = START_X + 600
    box(x, y, 0, 1200, w, h, "Gaps_Start", f)   # long run-up
    x += 1200
    gaps = [(300, "300 cm\nwalk + jump"), (450, "450 cm\nsingle jump"), (700, "700 cm\ndouble jump"),
            (1000, "1000 cm\nbhop / strafe speed"), (1300, "1300 cm\nfast bhop + double jump"),
            (1600, "1600 cm\nbhop + dash")]
    for gap, text in gaps:
        x += gap
        box(x, y, 0, 600, w, h, "Gaps_Landing_{}".format(gap), f)
        sign(text, x - 20, LANE_GAPS, h + 160, f, size=45)
        x += 600


def build_runway():
    """Long flat strip with a stripe every 10 m: bunny hop and air-strafe speed tests."""
    f = "Stations/3_Runway"
    y_min, y_max = LANE_RUNWAY - 500, LANE_RUNWAY + 500
    sign("BHOP RUNWAY\nhold Space, strafe + turn, Shift to dash", START_X - 100, LANE_RUNWAY, 450, f, size=70)
    for metres in range(0, 120, 10):
        x = START_X + metres * 100
        stripe(x, y_min, y_max, f, "Stripe_{}m".format(metres))
        sign("{} m".format(metres), x, y_max - 60, 60, f, size=50, color=unreal.Color(230, 230, 230, 255))


def build_strafe_field():
    """Pillar field in front of spawn: practise air-strafing around obstacles."""
    f = "Stations/4_StrafeField"
    sign("STRAFE FIELD", 2400, LANE_SPAWN, 450, f, size=90)
    for ix in range(6):
        for iy in range(-1, 2):
            x = 3000 + ix * 1200
            y = LANE_SPAWN + iy * 350 + (175 if ix % 2 else 0)
            pillar(x, y, 60, 500, "Pillar_{}_{}".format(ix, iy + 1), f)


def build_slide():
    """Ramp up to a 5 m deck, then three descending ramps of 10, 20 and 30 degrees."""
    f = "Stations/5_Slide"
    y, w, h = LANE_SLIDE - 500, 1000, 500
    sign("SLIDE RAMPS  hold Ctrl at speed\n10 / 20 / 30 degrees", START_X - 100, LANE_SLIDE, 450, f, size=60)
    ramp(START_X, y, 0, 1866, w, h, True, "Slide_RampUp_15deg", f)  # 500 / tan(15)
    deck_x = START_X + 1866
    box(deck_x, y, 0, 800, w, h, "Slide_Deck", f)
    x = deck_x + 800
    lane_w = w / 3.0
    for i, (deg, length) in enumerate(((10, 2836), (20, 1374), (30, 866))):   # 500 / tan(deg)
        ramp(x, y + i * lane_w, 0, length, lane_w, h, False, "Slide_Down_{}deg".format(deg), f)
        sign("{} deg".format(deg), x + 50, y + i * lane_w + lane_w / 2.0, h + 120, f, size=50)


def build_wallrun():
    """Alternating walls to wall-run across, a ledge to reach, and a shaft to wall-jump up."""
    f = "Stations/6_WallRun"
    sign("WALL RUN + WALL JUMP\njump at a wall while moving fast", START_X - 100, LANE_WALLRUN, 450, f, size=60)
    # Facing +X, +Y is to your right. Wall A on the right, wall B on the left, 8 m apart.
    box(2200, LANE_WALLRUN + 400, 0, 3000, 100, 600, "WallRun_A_Right", f)
    box(5600, LANE_WALLRUN - 500, 0, 3000, 100, 600, "WallRun_B_Left", f)
    sign("run the right wall,\njump across to the left one", 2300, LANE_WALLRUN, 380, f, size=40)
    # Ledge at the end: reachable off the end of wall B or with a double jump.
    box(8800, LANE_WALLRUN - 400, 0, 1000, 800, 200, "WallRun_EndLedge", f)
    # Wall-jump shaft: two parallel walls 4 m apart; kick between them to climb to the 7 m deck.
    box(10000, LANE_WALLRUN - 300, 0, 800, 100, 800, "Shaft_Wall_Left", f)
    box(10000, LANE_WALLRUN + 200, 0, 800, 100, 800, "Shaft_Wall_Right", f)
    box(10800, LANE_WALLRUN - 400, 0, 800, 800, 700, "Shaft_TopDeck_700cm", f)
    sign("WALL-JUMP SHAFT\nkick between the walls", 9950, LANE_WALLRUN, 950, f, size=45)


def build_traversal():
    """Jump pads next to high platforms, plus tall anchors for a future grapple/zipline."""
    f = "Stations/7_Traversal"
    sign("TRAVERSAL\njump pads / grapple (soon)", START_X - 100, LANE_TRAVERSAL, 450, f, size=70)
    # Pad 800 up: apex ~233 cm, plus double jump reaches the 300 cm ledge.
    jump_pad(START_X + 600, LANE_TRAVERSAL - 200, 0, 800, "JumpPad_800", f)
    box(START_X + 800, LANE_TRAVERSAL - 500, 0, 600, 600, 300, "Ledge_300cm", f)
    sign("pad + double jump", START_X + 580, LANE_TRAVERSAL - 200, 420, f, size=40)
    # Pad 1200 up: apex ~525 cm, onto the 500 cm ledge.
    jump_pad(START_X + 2400, LANE_TRAVERSAL - 200, 0, 1200, "JumpPad_1200", f)
    box(START_X + 2600, LANE_TRAVERSAL - 500, 0, 600, 600, 500, "Ledge_500cm", f)
    sign("big pad", START_X + 2380, LANE_TRAVERSAL - 200, 620, f, size=40)
    # Grapple anchors.
    pillar(START_X + 5000, LANE_TRAVERSAL, 100, 1500, "GrappleAnchor_1", f)
    pillar(START_X + 7500, LANE_TRAVERSAL, 100, 1500, "GrappleAnchor_2", f)
    sign("grapple anchors (soon)", START_X + 4980, LANE_TRAVERSAL, 1650, f, size=50)


# ---------------------------------------------------------------- main

def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)  # make sure the old map isn't loaded
        unreal.EditorAssetLibrary.delete_asset(MAP_PATH)

    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    build_environment()
    build_spawn()
    build_jump_heights()
    build_gaps()
    build_runway()
    build_strafe_field()
    build_slide()
    build_wallrun()
    build_traversal()

    settings = world.get_world_settings() if hasattr(world, "get_world_settings") else world.k2_get_world_settings()
    settings.set_editor_property("default_game_mode", GAME_MODE)

    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH):
        raise RuntimeError("Saving {} failed".format(MAP_PATH))
    count = len(actors.get_all_level_actors())
    unreal.log_warning("GYM saved {} with {} actors".format(MAP_PATH, count))


main()
