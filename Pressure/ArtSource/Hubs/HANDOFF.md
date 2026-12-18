# Hub modelling handoff · paused after stage 07

Quinn chose **The Unstrung Nave**. All three maps are playable without regenerating them. Paths below are relative to `Pressure/`.

## Current state

- **Lvl_UnstrungNave** is the editor, game, Host Game and Return to Hub destination. Keep `EditorStartupMap` and `GameDefaultMap` together in `Config/DefaultEngine.ini`. The roofless church has broken aisle and transept walls, a clear west view to the launch bell and rose, Wick in the apse, the south movement and buttress loop, and the north range. Walk 9 m from spawn toward the bell and turn left under **Map Gallery**. Press **E** at a door for Tidewake, Hill, Test Arena or Start Area. **Esc → Return to Hub** returns to the Nave.
- **Lvl_PuppetmakersHill** remains an alternate study. The south stair climbs through graves to the atelier launch door and Wick’s yard. The west slope holds traversal, the southeast terrace the range. The cathedral across the gorge is scenery. Earth banks soften the tiers, but they still read as concentric rings from above.
- **Lvl_Tidewake** retains the Vesper coastal lighting, sun-engine launch, aqueduct and practice gallery. Its older README’s startup and return claims are obsolete. Preserve this version unless asked to revise it.
- **Shared kit** lives under `/Game/Pressure/Tidewake`. Both newer maps reuse memorials, vegetation and the static earless Wick v2 display with local tints. [WickLoom.blend](../Tidewake/WickLoom.blend) contains the figure and mechanism. Keep `SM_TW_Effigy` and `SM_TW_Loom` at identical transforms, mask toward local −X. The strings have no live physics.

## Rebuild order

Close the editor. Use the [hub commands](README.md#rebuild) from the repo root. Generated levels replace manual edits. Build PressureEditor first if native code changed.

1. **Only for shared kit or Tidewake changes**, run Blender 5.3.1 on [build_abbey.py](../Tidewake/build_abbey.py), then UE 5.9 on [BuildTidewake.py](../../Tools/BuildTidewake.py). This regenerates the loom, exports to `Saved/Tidewake`, imports the kit and replaces Tidewake. The earless source from `e288f0e` is locally in ignored `Saved/Tidewake/Wick_v2.blend`. On another checkout see [Tidewake rebuild notes](../Tidewake/README.md) before running.
2. Run Blender on [build_hubs.py](build_hubs.py) for both studies’ meshes, textures and `Saved/Hubs/hubs.json`. Edit the generator for lasting geometry changes, including `GATES` for the chapel.
3. Run UE on [BuildHubs.py](../../Tools/BuildHubs.py) with offscreen rendering. Default replaces the Nave only. Add `-RebuildHill` to rebuild Hill first and then Nave. It checks clearance before save and after reload, then captures views.

## Evidence and next work

Stage 07 passed the editor build, 89/89 automation matches (88 Pressure), Nave clearance, forced countdown to arena and four gate round trips each in standalone and listen-host mode. No manual playtest of this pass or remote guest test. The headless runs used handlers, not physical inputs. Before further modelling, walk both loops, check gate prompts and range sightlines, test 10 m player colours against the shadows and bring a guest through travel.

1. Differentiate similar Nave side passages with distinct broken bays, exposed masonry and hoist remains. Preserve the open roof, west sightline and traversal clearances.
2. Refine the apse around Wick with worn anchor sockets and broken machinery. Keep the cords legible against the rose and clear of players.
3. If revisiting Hill, interrupt the circular retaining walls with slumped slopes, offset burial plots and roots. Check the overhead silhouette and stair approaches together.

Latest review is `Saved/HubReview/07-Nave-Walls/` (28 PNGs). Start with West, Overlook, Walls and Gallery. Bump `STAGE` in BuildHubs.py before new captures so they land in `Saved/HubReview/<NN>-<map>-<stage>/`. Report each stage with `hc send t10`, including folder, changes, checks and next step. **Leave UI, PressureHUD, fonts and UI assets alone. No commits or pushes.**
