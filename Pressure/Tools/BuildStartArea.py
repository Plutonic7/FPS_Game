"""Rebuild /Game/Maps/Lvl_StartArea, then reload and check the saved actors.

From Pressure/ with UnrealEditor-Cmd on PATH (use absolute paths):
UnrealEditor-Cmd.exe <project>/Pressure.uproject /Engine/Maps/Entry
    -ExecutePythonScript=<project>/Tools/BuildStartArea.py -unattended -nullrhi -nop4
Coordinates and dimensions are centimetres. Both wings run along +X.
"""
import unreal as ue


MAP = "/Game/Maps/Lvl_StartArea"
V = ue.Vector
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
maps = ue.EditorLoadingAndSavingUtils


def patrol(dummy, duration):
    """Add an engine component to this instance. Target yaw 180 maps local -Y to world +Y."""
    subsystem = ue.get_engine_subsystem(ue.SubobjectDataSubsystem)
    owner = subsystem.k2_gather_subobject_data_for_instance(dummy)[0]
    handle, reason = subsystem.add_new_subobject(
        ue.AddNewSubobjectParams(parent_handle=owner, new_class=ue.InterpToMovementComponent))
    if not ue.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
        raise RuntimeError(str(reason))
    mover = dummy.get_component_by_class(ue.InterpToMovementComponent)
    mover.set_editor_property("behaviour_type", ue.InterpToBehaviourType.PING_PONG)
    mover.set_editor_property("duration", duration)
    mover.set_editor_property("sweep", False)
    mover.set_editor_property("control_points", [
        ue.InterpControlPoint(position_control_point=V(0, y, 0), position_is_relative=True)
        for y in (0, -300)])


PAD = ue.load_asset("/Game/LevelPrototyping/Interactable/JumpPad/BP_JumpPad").generated_class()
CUBE = ue.load_asset("/Engine/BasicShapes/Cube")
FONT = ue.load_asset("/Game/Pressure/Fonts/F_PressureSolid")
CYAN = (72, 235, 255)
AMBER = (255, 164, 54)
WHITE = (235, 243, 255)
LINE = 1300
# Metres from firing line, standing Y, moving Y at the start of its 3 m traverse.
ROWS = [(5, 360, 1850), (10, 550, 1660), (20, 750, 1470), (40, 950, 1190)]


def place(cls, name, xyz, yaw=0, pitch=0):
    actor = actors.spawn_actor_from_class(cls, V(*xyz), ue.Rotator(yaw=yaw, pitch=pitch))
    folder, label = name.split("/")
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def box(name, xyz, size, material="Wall", solid=True):
    actor = place(ue.StaticMeshActor, name, xyz)
    mesh = actor.static_mesh_component
    mesh.set_static_mesh(CUBE)
    mesh.set_material(0, ue.load_asset("/Game/Pressure/Arena/Materials/MI_AR_" + material))
    mesh.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    actor.set_actor_scale3d(V(*(n / 100 for n in size)))
    return actor


def stripe(name, xyz, size, material="E_Cyan"):
    box(name, xyz, size, material, False)


def sign(text, xyz, size, color=WHITE, yaw=180, floor=False):
    actor = place(ue.TextRenderActor, "Signs/" + text, xyz, yaw, 90 if floor else 0)
    tr = actor.text_render
    tr.set_font(FONT)
    tr.set_text(text)
    tr.set_world_size(size)
    tr.set_horizontal_alignment(ue.HorizTextAligment.EHTA_CENTER)
    tr.set_vertical_alignment(ue.VerticalTextAligment.EVRTA_TEXT_CENTER)
    tr.set_text_render_color(ue.Color(*color, 255))
    tr.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)


def lighting():
    sun = place(ue.DirectionalLight, "Light/Sun", (0, 0, 3000), 25, -64).light_component
    sun.set_mobility(ue.ComponentMobility.MOVABLE)
    sun.set_editor_property("atmosphere_sun_light", True)
    sun.set_intensity(7)
    place(ue.SkyAtmosphere, "Light/Sky", (0, 0, 0))
    sky = place(ue.SkyLight, "Light/Fill", (0, 0, 2000)).light_component
    sky.set_mobility(ue.ComponentMobility.MOVABLE)
    sky.set_editor_property("real_time_capture", True)
    sky.set_intensity(1.1)
    for name, x, y, color in [
            ("Board", -420, 0, (0.45, 0.85, 1)), ("Course", 370, -1150, (0.6, 0.9, 1)),
            ("Rack", 600, 1150, (1, 0.76, 0.52)), ("Finish", 4930, -1150, (0.7, 0.9, 1))]:
        light = place(ue.PointLight, "Light/" + name, (x, y, 440)).light_component
        light.set_mobility(ue.ComponentMobility.MOVABLE)
        light.set_editor_property("intensity_units", ue.LightUnits.CANDELAS)
        light.set_intensity(650)
        light.set_light_color(ue.LinearColor(*color, 1))
        light.set_attenuation_radius(1300)
        light.set_cast_shadows(False)


def hub():
    # One continuous floor under both wings, including the recovery paths.
    box("Shell/Floor", (2300, 0, -40), (7400, 4600, 80), "Floor")
    for side in (-1, 1):
        box("Shell/Side", (2300, side * 2325, 900), (7400, 50, 1800))
    for x in (-1425, 6025):
        box("Shell/End", (x, 0, 900), (50, 4700, 1800))
    box("Shell/Divider", (3015, 0, 900), (5970, 60, 1800), "Steel")
    box("Hub/BoardWall", (0, 0, 400), (60, 1500, 800), "Dark")
    for y, text, tint, mat in [(-1150, "01   MOVEMENT", CYAN, "E_Cyan"),
                               (1150, "02   RANGE", AMBER, "E_Orange")]:
        side = 1 if y > 0 else -1
        box("Hub/Wing", (0, side * 1925, 400), (60, 750, 800), "Steel")
        box("Hub/Header", (0, y, 610), (60, 800, 380), "Dark")
        sign(text, (-32, y, 510), 64, tint)
        sign("HUB", (32, y, 510), 60, WHITE, 0)
        for edge in (-1, 1):
            stripe("Hub/Jamb", (-31, y + edge * 408, 210), (4, 16, 420), mat)
        stripe("Hub/Threshold", (0, y, 1), (24, 800, 2), mat)
        stripe("Hub/Guide", (-800, y / 2, 1), (12, 850, 2), mat)
        stripe("Hub/Guide", (-400, y, 1), (800, 12, 2), mat)
        stripe("Hub/Corner", (-800, y - side * 75, 1), (12, 150, 2), mat)

    start = place(ue.PlayerStart, "Hub/Start", (-1150, 0, 110))
    start.set_editor_property("player_start_tag", "Bedroom0")
    # Proximity interaction only. The first player unlocks ship door 0, used
    # as a shutter revealing the prompt. No launch table, matchmaking, queue,
    # bot fill, travel or networking logic belongs in this blockout.
    shutter = place(ue.PressureShipDoor, "Hub/FindMatchShutter", (-70, 0, 0), 90)
    shutter.set_actor_scale3d(V(2, 1, 0.7))
    shutter.set_editor_property("bedroom_index", 0)
    shutter.get_component_by_class(ue.StaticMeshComponent).set_material(
        0, ue.load_asset("/Game/Pressure/Arena/Materials/MI_AR_Steel"))
    box("Hub/Marquee", (-104, 0, 320), (36, 450, 220), "Dark")
    box("Hub/Console", (-139, 0, 38), (108, 420, 76), "Steel")
    stripe("Hub/ConsoleEdge", (-194, 0, 70), (4, 420, 8))
    for y in (-190, 190):
        box("Hub/Frame", (-80, y, 105), (90, 40, 210), "Steel")
        stripe("Hub/Light", (-126, y, 105), (4, 10, 210))
    sign("FIND MATCH", (-124, 0, 315), 50, CYAN)
    sign("WALK UP", (-124, 0, 248), 22)
    sign("[E]   FIND MATCH", (-34, 0, 153), 23, CYAN)
    sign("OFFLINE   -   PREVIEW ONLY", (-34, 0, 113), 15)
    stripe("Hub/Approach", (-299, 0, 1), (10, 400, 2))


def checkpoint(number, title, x, z, y=-1150):
    stripe("Course/CP" + number, (x, y, z + 1), (15, 400, 2), "E_Yellow")
    sign(number + "   " + title, (x - 80, y, z + 3), 32, WHITE, floor=True)


def course():
    # Enter beneath the shelf and turn left. The ladder steps off along
    # local +X (world +Y) onto the deck behind the climber.
    checkpoint("01", "LADDER", 390, 0)
    box("Course/ClimbDeck", (1030, -1150, 280), (1040, 520, 40), "Steel")
    box("Course/ClimbWall", (700, -1600, 150), (360, 50, 300))
    ladder = place(ue.PressureLadder, "Course/Ladder", (700, -1500, 0), 90)
    ladder.set_editor_property("height", 300.0)
    for x in (648, 752):
        stripe("Course/Rail", (x, -1560, 150), (9, 12, 300))
    for h in range(20, 300, 30):
        stripe("Course/Rung", (700, -1550, h), (110, 12, 6), "Bone")
    sign("<   LADDER", (900, -1150, 155), 34, CYAN)
    sign("CLIMB", (700, -1540, 240), 24, WHITE, 90)
    checkpoint("02", "MONKEY BAR", 1300, 300)
    bar = place(ue.PressureMonkeyBar, "Course/MonkeyBar", (1610, -1150, 600))
    bar.set_editor_property("length", 460.0)
    bar.set_editor_property("thickness", 12.0)
    for y in (-1380, -920):
        box("Course/BarPost", (1610, y, 300), (12, 12, 600), "Orange")
    box("Course/BarLanding", (2140, -1150, 235), (640, 540, 470), "Steel")
    stripe("Course/BarLip", (1820, -1150, 462), (5, 540, 14))
    sign("JUMP AGAIN", (1816, -1150, 400), 32, CYAN)

    checkpoint("03", "JUMP PAD", 2710, 0)
    pad = place(PAD, "Course/JumpPad", (3010, -1150, 0))
    pad.set_editor_property("Velocity", V(700, 0, 1030))
    box("Course/RunUp", (3950, -1150, 140), (1000, 600, 280), "Steel")
    stripe("Course/PadLip", (3450, -1150, 273), (6, 600, 12))
    checkpoint("04", "WALL RUN", 4270, 280)
    for y in (-1470, -830):
        box("Course/RunWall", (4760, y, 510), (1520, 40, 1020), "Wall")
        inside = y + (22 if y < -1150 else -22)
        stripe("Course/RunLine", (4760, inside, 420), (1520, 3, 12))
        sign("WALL RUN", (3978, y, 600), 29, CYAN)
    sign("JUMP TOWARD EITHER WALL", (4240, -1150, 500), 28, CYAN)
    # Ground-level exit beneath the finish deck if a wall run falls short.
    box("Course/Finish", (5465, -1150, 260), (870, 600, 40), "Steel")
    stripe("Course/FinishLip", (5030, -1150, 270), (5, 600, 16), "E_Yellow")
    sign("FINISH", (5997, -1150, 490), 76, CYAN)
    stripe("Course/Return", (2980, -1940, 1), (5550, 10, 2))
    for x in (1000, 3200, 5400):
        sign("<   RETURN", (x, -2070, 3), 42, CYAN, 90, True)
    sign("<   HUB", (33, -1910, 150), 50, CYAN, 0)


def weapon_range():
    for index, weapon in enumerate(("HAND_CANNON", "SUPER_SHOTGUN", "NAILGUN", "ROCKET_ARM",
                                    "AXE", "COIN", "GRENADE_LAUNCHER", "STAKE_GUN")):
        y = 110 if index < 4 else 2220
        pickup = place(ue.PressureWeaponPickup, "Range/Rack_" + weapon,
                       (255 + 245 * (index % 4), y, 0))
        pickup.set_editor_property("weapon", getattr(ue.PressureWeapon, weapon))
    for y, yaw in [(34, 90), (2296, -90)]:
        sign("[E]   WEAPONS", (620, y, 255), 45, AMBER, yaw)
    stripe("Range/FiringLine", (LINE, 1150, 1), (16, 2210, 2), "E_Orange")
    sign("FIRING LINE", (LINE - 140, 1150, 3), 52, AMBER, floor=True)
    for i, (metres, fixed, moving) in enumerate(ROWS):
        x = LINE + metres * 100
        tag = str(metres) + "m"
        place(ue.PressureTarget, "Range/Standing_" + tag, (x, fixed, 0), 180)
        patrol(place(ue.PressureTarget, "Range/Moving_" + tag, (x, moving, 0), 180),
               1.5 + i * 0.25)
        stripe("Range/Mark_" + tag, (x, fixed, 1), (15, 110, 2), "E_White")
        stripe("Range/Track_" + tag, (x, moving + 150, 1), (12, 300, 2), "E_Orange")
        for y, yaw in [(35, 90), (2295, -90)]:
            sign(tag.upper(), (x, y, 260), 75, AMBER, yaw)
        for y in (190, 2140):
            sign(tag.upper(), (x, y, 390), 44, WHITE)
    sign("STANDING", (5996, 565, 640), 90)
    sign("MOVING", (5996, 1725, 640), 90, AMBER)


def verify(world):
    placed = actors.get_all_level_actors()

    def count(cls):
        return sum(isinstance(a, cls) for a in placed)

    targets = [a for a in placed if isinstance(a, ue.PressureTarget)]
    movers = [a for a in targets if a.get_component_by_class(ue.InterpToMovementComponent)]
    for a in movers:
        comp = a.get_component_by_class(ue.InterpToMovementComponent)
        assert comp.get_editor_property("behaviour_type") == ue.InterpToBehaviourType.PING_PONG
        points = comp.get_editor_property("control_points")
        assert len(points) == 2 and points[1].position_control_point.y == -300
        assert a.root_component.mobility == ue.ComponentMobility.MOVABLE
    expected = {LINE + m * 100 for m, _, _ in ROWS}
    for moving in [False, True]:
        assert {round(a.get_actor_location().x) for a in targets if (a in movers) == moving} == expected
    assert len(targets) == 8 and len(movers) == 4
    ladders = count(ue.PressureLadder)
    bars = count(ue.PressureMonkeyBar)
    pads = sum(a.get_class() == PAD for a in placed)
    assert ladders == bars == pads == 1
    assert count(ue.PlayerStart) == count(ue.PressureShipDoor) == 1
    assert count(ue.PressureLaunchTable) == 0
    assert count(ue.PressureWeaponPickup) == 8
    assert sum(a.get_actor_label().startswith("CP0") for a in placed) == 4
    ue.log(f"StartArea reloaded: {len(targets) - len(movers)} standing, {len(movers)} ping-pong, "
           f"{ladders} ladder, {bars} monkey bar, {pads} jump pad")

    # Pressure capsule: radius 34, half-height 96. Leave 3 cm above floors.
    trace = ue.TraceTypeQuery.ECC_VISIBILITY
    debug = ue.DrawDebugTrace.NONE

    def clear(*feet):
        for p, q in zip(feet, feet[1:]):
            hit = ue.SystemLibrary.capsule_trace_single(
                world, V(*p) + V(0, 0, 99), V(*q) + V(0, 0, 99),
                34, 96, trace, False, [], debug, True)
            assert not hit, f"Blocked {p} -> {q}: {hit}"

    def walk(*feet):
        clear(*feet)
        for p, q in zip(feet, feet[1:]):
            steps = int((V(*q) - V(*p)).length() / 50) + 1
            for i in range(steps + 1):
                at = V(*p) + (V(*q) - V(*p)) * (i / steps)
                assert ue.SystemLibrary.line_trace_single(
                    world, at + V(0, 0, 4), at - V(0, 0, 4), trace, False, [], debug, True), at

    start = (-1150, 0, 0)
    walk(start, (-240, 0, 0))
    walk(start, (-800, 1150, 0), (LINE, 1150, 0))
    walk(start, (-800, -1150, 0), (700, -1150, 0), (700, -1500, 0))
    walk((250, -1150, 0), (250, -1940, 0), (5700, -1940, 0), (5700, -1150, 0),
         (4500, -1150, 0))
    clear((700, -1500, 0), (700, -1500, 310), (700, -1310, 310))
    walk((700, -1310, 300), (700, -1150, 300), (1490, -1150, 300))
    clear((1490, -1150, 300), (1610, -1150, 383), (1750, -1150, 750), (2140, -1150, 470))
    walk((2140, -1150, 470), (2410, -1150, 470))
    walk((2550, -1150, 0), (2800, -1150, 0))
    clear((3010, -1150, 100), (3450, -1150, 405), (3700, -1150, 450), (4100, -1150, 280))
    walk((4100, -1150, 280), (4400, -1150, 280))
    for y in (-1410, -890):
        clear((4300, y, 280), (4500, y, 400), (5150, y, 370), (5400, y, 280))
    walk((5400, -1150, 280), (5800, -1150, 280))
    for a in targets:
        assert not ue.SystemLibrary.line_trace_single(
            world, V(LINE, 1150, 165), a.get_actor_location() + V(0, 0, 110), trace, False, [a], debug, True)
    ue.log("StartArea: floor samples, capsule paths and firing sightlines passed")


def main():
    world = maps.new_blank_map(False)
    settings = world.get_world_settings() if hasattr(world, "get_world_settings") else world.k2_get_world_settings()
    settings.set_editor_property("default_game_mode", ue.PressureShipGameMode)
    hub()
    course()
    weapon_range()
    lighting()
    actors.select_nothing()
    if not maps.save_map(world, MAP):
        raise RuntimeError("Could not save " + MAP)
    maps.new_blank_map(False)
    verify(maps.load_map(MAP))
    ue.log("StartArea VERIFIED " + MAP)


main()
