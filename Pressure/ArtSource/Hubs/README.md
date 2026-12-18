# Pressure hub • The Unstrung Nave

The [Nave](UnstrungNave/README.md) opens at startup in the editor and in game. The configured `GameDefaultMap` is also the destination for Host Game and Return to Hub. Keep `EditorStartupMap` in sync in `Config/DefaultEngine.ini`. Other maps can have their own launch tables without losing the return button.

## Map gallery

From the west spawn, face the bell. Walk forward about nine metres, then turn left under the first open arch marked **MAP GALLERY**. The four iron doors face the aisle. Stand inside the brass outline in front of a door and press **E**. The host takes the whole party. Gate travel is immediate. The bell at the crossing still runs its own countdown to the arena.

![The four doors in the west chapel](UnstrungNave/Gallery.png)

| Door from left to right | Unreal level |
| --- | --- |
| Tidewake | `/Game/Maps/Lvl_Tidewake` |
| Puppetmaker’s Hill | `/Game/Maps/Lvl_PuppetmakersHill` |
| Test Arena | `/Game/Maps/Lvl_TestArena` |
| Start Area | `/Game/Maps/Lvl_StartArea` |

Press **Esc** on any of these maps and choose **Return to Hub**. A listen host sees **Return Party to Hub** and brings everyone back. A guest returning independently leaves the session. The option is hidden in the Nave itself.

## Adding a gate

1. In the level, place a `PressureMapGate` at floor height on the door face. Local +X points out into the aisle. Set **Destination** to the target world asset and **Inscription** to a short display name. The actor supplies the nameplate and key prompt. Give it a doorway mesh and a clear approach. The gate tests up to 275 cm in front, 177 cm either side and 216 cm above the sill.
2. For the generated Nave, persist the change in `GATES` in [build_hubs.py](build_hubs.py). Each entry supplies the X centre in metres, uppercase inscription and map asset name under `/Game/Maps`. The current four bays fill the chapel. Extend the wall or open another bay before adding a fifth. Allow six metres between centres. The Blender script creates stonework, lights and manifest data. [BuildHubs.py](../../Tools/BuildHubs.py) places each actor, checks that its world asset exists and traces the approach. Hand edits to the generated map are replaced on rebuild.
3. Include the destination in `MapsToCook` in `Config/DefaultGame.ini`. Use the Pressure player controller in the destination so the return action is available. Add its short level name to the `Maps` list in [PressureMapGateTest.cpp](../../Source/Pressure/Tests/PressureMapGateTest.cpp) for round-trip coverage. Rebuild and run the checks below.

## Routes

| Trial | First view | Launch | Movement | Practice |
| --- | --- | --- | --- | --- |
| [The Puppetmaker’s Hill](PuppetmakersHill/README.md) | South foot looking up through successive graves | Furnace at the workshop door | West cemetery wall, left from spawn | South-east arc, right from spawn |
| [The Unstrung Nave](UnstrungNave/README.md) | West threshold looking east to an empty rose | Clapper at the crossing | South transept, right from spawn | North transept, left from spawn |

**Host launch.** Stand within 3.2 m of the coals and press **E**. Each map has six starts and one native Pressure launch actor. It uses the existing host countdown to `Lvl_TestArena`. It does not add a matchmaking service.

**Traversal.** Approach the broken gate from the spawn end. Slide with **Left Ctrl** beneath the 1.16 m opening. Jump into the two 1.42 m ledges to mantle. The first break is 3.4 m across. Run and jump, then aim for the bar over the 7.5 m breach. Catch it, press **Space** to release and use **Left Shift** to dash. Alternatively keep left against the sheer masonry for a wall run. Three pale iron collars mark grapple contacts for **Q**. Miss a jump and you can use the ladder at the long gap, or loop along the low path beside the gallery. The sixteen steps at the far end lead back to floor level.

**Range.** The four plinths hold Hand Cannon, Nailgun, Axe and Stake Gun. From the pale line, targets are 8, 16 and 26 m away. Walk up and press **E** to toggle a dummy’s blades. These are default bindings.

## Review

![The crossing and the shattered apse](UnstrungNave/Crossing.png)

The current 1080p views are in `Pressure/Saved/HubReview/07-Nave-Walls`. Start with West, Roofline, Walls, Gallery and ChapelEntry. Earlier concept images and the local reference board are in the sibling review folders.

## Construction

See the [reference board and notes](REFERENCES.md). Original meshes are built by [Blender](build_hubs.py) and assembled by [Unreal](../../Tools/BuildHubs.py). The maps share `/Game/Pressure/Hubs` materials and borrow the original Wick v2 loom, memorial and undergrowth meshes from `/Game/Pressure/Tidewake`. Tint changes are per component. Keep these shared assets when migrating a map.

The sky is a planar layer 476 m above the player. Two moving noise samples modulate the overcast. Relief, gullies and rock outcrops make up the three mountain ranges. The ground, buildings, pulley rigs, ropes and vegetation remain static. Ash is deposited on the surfaces. Brass and pale inlays mark interactions. The distant city, mountains and foliage have no collision.

### Rebuild

The generated maps are ready to open. The default build replaces the Nave, generated assets and its captures. Append `-RebuildHill` to the Unreal command only to regenerate the Hill as well. Save any manual edits separately. Run in PowerShell from the repo root with the editor closed.

```powershell
& 'C:/Users/Quinn/AppData/Local/Programs/blender-5.3.1-windows-x64/blender.exe' -b --factory-startup --python-exit-code 1 --python Pressure/ArtSource/Hubs/build_hubs.py
& 'C:/Users/Quinn/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/Pressure/Pressure.uproject" /Engine/Maps/Entry "-ExecutePythonScript=$PWD/Pressure/Tools/BuildHubs.py" -unattended -RenderOffscreen -NoSound -NoLiveCoding -nop4 -nosplash
```

Intermediate FBX, generated textures and the manifest go to `Pressure/Saved/Hubs`. Full-size Unreal captures without HUD are in `Pressure/Saved/HubReview`. No reference images are imported.


### Checks

- Run `Automation RunTests Pressure` in the editor. The hub reach test covers both sides of the door, lateral separation, height and the far edge.
- Before save and after reload, the builder checks six starts, the west sightline, the bell approach, both flights of the upper buttress walk, the range, movement route, grapple line, ladder, chapel doors and floor clearance.
- In an unattended development game starting on the Nave, use `-ExecCmds="Pressure.TestGallery"` to position the pawn at each threshold, call the controller interaction, load the target, activate the actual pause-menu return button delegate and confirm the Nave reloads. Use `/Game/Maps/Lvl_UnstrungNave?listen` to check the host path. The log should end the sequence with `home Lvl_UnstrungNave after 4 trips`.
- On a separate launch use `-ExecCmds="PressureForceStart 4"` to exercise the bell countdown and arena travel. This test skips the reach check. The automated checks do not test physical key input, live guests, colour recognition or traversal feel.
