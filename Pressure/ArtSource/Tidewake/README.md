# Tidewake Abbey

[Open the level](../../Content/Maps/Lvl_Tidewake.umap) in Pressure and play from Player Start. The editor, standalone game and **Host Game** open here. The earlier start-area study and test arena are separate maps.

![View from the west landing](Landing.png)

## One circuit of the abbey

**Straight ahead** is the sun engine. Walk up to the brass dial and press **E** as host to start the existing three-second launch countdown into `Lvl_TestArena`. This uses Pressure's local or listen-server travel. It does not queue for online matchmaking. From the arena, **Esc → Return to Hub** comes back here. A listen host brings the whole party, while a guest leaves on their own.

**Left at spawn** leads to the teal lanterns of the aqueduct. Follow the west wall, turn right under the first arch and head toward the sea. The metalwork you can use is marked with pale green glass. The open passage along the courtyard side takes you back to the sluice without crossing the elevated route.

| Landmark | Movement to try |
| --- | --- |
| [Sluice](Aqueduct.png) | Build speed on the approach and hold **Left Ctrl** to slide through the 1.16 m opening. |
| [Broken watercourse](Walk.png) | Jump and push forward onto the two 1.42 m steps. The first break is 3.4 m across. A running single jump clears it. |
| [Hoist](Traverse.png) | At the 7.5 m break, jump from the lip toward the crossbar. Press **Space** again to launch, then dash forward with **Left Shift**. |
| Outer wall | Start the jump on the far left and hold forward into the wall. The lane between the wall and the hoist bypasses the automatic grab. Try a wall bounce back toward the interior. |
| Suspended iron bells | Aim **Q** at the body above a luminous ring to grapple. Three anchors cover the route. |
| Recovery | Both gaps have a floor. Walk into the lit ladder facing back toward the launch side to climb onto the last span, or step out toward the chapel. The far stairs descend to the promenade. |

These are default keys. Rebinding in Controls still applies. No speed-limiting ship zone covers the course.

**Right at spawn** leads to the [practice gallery](Gallery.png). Four weapon pickups sit under the roof. Three dummies stand 5, 11 and 21 metres downrange from the brass line. Approach a dummy and press **E** to toggle its blades. Continue toward the [sea rail](Waterfront.png) and turn back to see the clock window over the [courtyard](Courtyard.png).

## Art direction and reference board

![The engine through the cloister](Cloister.png)

The abbey once used the tide to drive its sun clock. The eastern wall has fallen away, the timepiece has become a reactor and the aqueduct now serves as a shortcut across the ruins. Amber light marks places to gather. Cold glass marks moving machinery and usable edges.

- [Majula Gate](https://www.cookandbecker.com/en/artwork/2148/majula-gate-dark-souls-ii-fromsoftware.html) and [Svetlana Gainimukhametova's coastal study](https://froggitoad8.artstation.com/projects/q09mo2) informed the quiet horizon and transition from close stonework to open water.
- [Firelink Shrine](https://www.cookandbecker.com/en/artwork/2068/firelink-shrine-dark-souls-fromsoftware.html) and [Roundtable Hold](https://eldenring.wiki.gg/wiki/Roundtable_Hold) suggested a shared hearth visible from several approaches. The [circular dial](Chancel.png) is also the interaction point.
- [Hunter's Dream](https://www.cookandbecker.com/en/artwork/1628/hunter-s-dream-bloodborne-fromsoftware.html) and [Emilio Di Pietro's graveyard cloister](https://emiliodipietro.artstation.com/projects/g202Pm) informed the intimate garden beds, memorial stones and pale flowers along the [entrance](Arrival.png).
- [Whitby Abbey](https://www.english-heritage.org.uk/visit/places/whitby-abbey/history-and-stories/history/significance/) and [Adam Burn's Steampunk Whitby](https://adamburnart.artstation.com/projects/qQ1n2) suggested treating the upper stonework as working infrastructure. [Alejandro Méndez's Cathedral of Cascading Stone](https://alejandro_xyz.artstation.com/projects/a0vwRL) informed the viaduct and receding cliff silhouettes.
- The narrow trees and window fragments draw on [Friedrich's Abbey in the Oak Forest](https://smarthistory.org/caspar-david-friedrich-abbey-in-the-oak-forest/). The relationship between pale sun and dark shore draws on [Turner's Norham Castle, Sunrise](https://www.getty.edu/mobile/gettyguide/center/exhibitions/turner/artifacts/248350.html).

The references are links only. Meshes, cloud texture and stone variation are generated locally. The images here are Unreal scene captures without the player or HUD. The original sunset studies in this folder predate Vesper. Effects, props, lamps and the playable collision are separate, so distant silhouettes and decorative foliage do not interfere with movement.

## Vesper and the portable set pieces

The playable map retains the original walking routes while the next layout is under review. The larger court and suspended figure seen together in review images are staging studies. The figure and new botanical meshes are available separately under `/Game/Pressure/Tidewake`.

**Vesper** uses a fixed pearl moon, a painted light gradient generated in Blender and two moving cloud veils. The crosswind pushes the layers in opposite directions. Two wave patterns scroll across a tessellated sea under a shallow moon key. Four ranges of shale headlands recede into the mist. The waves change the reflections. Their geometry stays fixed. Bright brass marks gathering points and the pale aqueduct trim remains the route marker. Player colours and auras are unchanged. The 10 m player recognition target still needs a playtest.

**[Wick’s loom](WickLoom.blend)** opens independently of the project. The earless Wick v2 from `e288f0e` hangs at human scale. The shoulders, collar, wrists and legs follow the mannequin pivots. Knee guides route the cords around the mantle. In Unreal, place `SM_TW_Effigy` and `SM_TW_Loom` at exactly the same transform, with the base on the floor and the mask facing local −X. The wire runs, candles, drums and gear train belong to the frame. The figure is a separate static mesh. The pair is a display piece with no playable pawn or live physics. Keep the ropes clear of traversal and use a simple blocker at the pedestal. The review lighting is in `light_loom()`.

**Garden kit** has seven independently placeable meshes. `Willow` has twisting boughs and hanging leaf sprays. `Bracken`, `Vigil` and `Asphodel` are fern, open bloom and flower spike clumps with their origins at soil height. `Reliquary`, `Requiem` and `Sisters` are the rose, wheel and paired lancet memorials. For a garden like the sample, set the flowers 1.5 m apart, break up repeated angles, keep the ferns by the plinths and put the taller spikes behind the stones. The foliage has no collision. The dense samples need profiling before use at scale.

## Rebuild

The playable map and materials are in Content. Opening it needs no rebuild. The scripts replace generated assets, the map and review captures. For the full Blender build, supply the earless model from commit `e288f0e` at `Pressure/ArtSource/CharacterPrototypes/Wick_v2.blend` or `Pressure/Saved/Tidewake/Wick_v2.blend`. The script also recognises the matching local Git LFS object. Save hand edits in a different level. With the editor closed, run from the repository root in PowerShell.

```powershell
& 'C:/Users/Quinn/AppData/Local/Programs/blender-5.3.1-windows-x64/blender.exe' -b --factory-startup --python-exit-code 1 --python Pressure/ArtSource/Tidewake/build_abbey.py
& 'C:/Users/Quinn/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/Pressure/Pressure.uproject" /Engine/Maps/Entry "-ExecutePythonScript=$PWD/Pressure/Tools/BuildTidewake.py" -unattended -RenderOffscreen -NoLiveCoding -nop4 -nosplash -nosound
```

[Blender source](build_abbey.py) writes intermediate FBX, PNG and JSON to `Pressure/Saved/Tidewake`. [Unreal assembly](../../Tools/BuildTidewake.py) imports changed sources, generates the map, reloads it, checks the paths and captures the views under `Pressure/Saved/TidewakeReview/07-Vesper/`. Use a renderer for material compilation. If the initial screenshots show flat white sky while new textures compile, rerun only the Unreal step after the first import.

The checks use a 34 cm radius capsule, a 96 cm standing half-height and 34 cm crouched half-height. They include a sampled single-jump arc, wall reach, grapple contacts, ladder exit, recovery paths, launch approach and firing sightlines. They measure clearance. Wall-run timing, multiplayer spawn contention and the feel of linked moves still need human playtesting.
