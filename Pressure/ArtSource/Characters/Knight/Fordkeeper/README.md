# Pressure · The Fordkeeper

**Selected blockout B.02** · [Gallery](index.html) · [Review sheet](overview.png) · [Blender file](Pressure_Fordkeeper.blend) · [Original trio](../Pose_Studies/index.html)

![Fordkeeper with the new weathered crown, folded visor and pointed plates](overview.png)

## Design

The Fordkeeper took a brass token from every passenger on the order’s ferry. When the abbey flooded, she gave the last boat to the people on the bank and pinned its final fare to her sash.

Her rounded breastplate, four low shoulder lames on each side, green scarf, sash, brass token and split hip cloth remain from the original Fordkeeper. The narrow visor and three pointed plates per thigh carry the Bell Warden’s shape into the design. The original studies remain in [Stage 1](../REVIEW.html).

| Part | Construction and finish |
| --- | --- |
| Helmet | The Bell Warden’s steel brow, pointed lower visor, narrow black opening, vents, rivets and repairs sit under the new hat. The crown flutes have been removed from the old trim mesh. |
| Hat | A high pinched crown leans to one side. A leather band fastens with a tarnished buckle. The stitched brim turns up over the sword hand and ends higher at the nape. The dark edge, broken stitch line, scored hide and mending staples are modeled separately. |
| Thighs | Each leg carries the Bell Warden’s cuisse, straps, buckles, hinge assembly and three pointed hanging plates. A sliding attachment lets the left set travel an extra 5 mm when kneeling. |
| Hands and feet | The original Fordkeeper’s two removable glove assemblies, articulated fingers, wrist cover, greaves and sabatons remain. The grip poses use the existing Pressure weapons. |

The wide, worn brim takes its cue from the [Grim Dawn cover](https://www.wog.ch/en/index.cfm/details/product/90096-Grim-Dawn). The pinched crown adds a witch-hat profile. The folded brow, lopsided cut, rolled sword edge and repair pattern were built for the Fordkeeper in Blender. The project contains no Grim Dawn mesh, emblem or image. The original board references and differences are [documented separately](../README.md).

## In Blender

Open **Pressure_Fordkeeper.blend** in Blender 5.3.1. The arrow keys step through the 16 stills. Numpad 0 switches to the keyed camera. Collection 00 contains the hidden reference. The hat and visor are in 01, the thigh assemblies in 07 and 08, cloth in 10 and weapon previews in 12. Look for the `stage_1_part` custom property on each transferred object.

| Frames | Poses |
| --- | --- |
| 1–4 | At ease, original slide, wall run, overhead swing |
| 5–8 | Crouch, mantle, full reach with cover removed, shoulder guard |
| 9–10 | Bind, adjusted slide |
| 11–13 | Kneeling vigil, sprint, two-handed crosscut |
| 14–16 | Sheathed Shoto, oath, flying kick |

## What fits

The source body is 180.54 cm tall. Its 48,705 vertex positions, 88 bones, parent relationships and rest matrices match the source. The model reaches **192.35 cm** in bind with the hat. The brim measures 46.17 cm across and extends up to 17.54 cm from the nearest mannequin surface in the standing pose. That edge is the main risk for aiming by silhouette. No hit volumes were changed.

- The blade and hilt clear the visible armor and hands in the guard, overhead, vigil and crosscut stills. The Shoto and sheath clear the visible assembly in the rear watch. The short sword draw path is untested.
- The brim clears tested rigid parts in the 16 stills and the sampled slide, crouch and mantle poses. The raised arm clears it at full extension.
- The original slide pushes the pointed chin through the chest and throat guard in all nine samples. The comparison pose blends head and neck rotation 70% toward the upper spine. It clears all nine. The source animation remains unchanged.
- The thigh equipment meets the waist in four of 25 mantle samples and the chest in two. The straps behind the knees cross the greaves in the slide, crouch and parts of the mantle. The left wrist enters the sash in guard. The neck wrap and shoulder edges still overlap, and the right cloth tab catches the top of the thigh armor in bind.
- The stock grapple housing still crosses the forearm. Its barrel and hook meet the glove. With the wrist cover removed, the first sampled offset clearing the rigid device was 4.75 cm along its own positive Z in 0.25 cm steps. The straps still intersect. The mount was left alone.

[Detailed checks](fit.json) report triangle crossings, including normal contact at seams. Counts do not measure penetration depth. This is a rigid Blender study. Continuous cloth, final weights, first-person sight lines, multiplayer hit detection and frame time remain unverified. No Unreal assets were imported or replaced.

## Proposed Stage 2 budget · awaiting approval

The goal is six players at 1080p and 144 fps on an RTX 3060. The full frame has 6.94 ms. That includes the arena, weapons, lighting and effects. These are proposed limits for profiling.

| Mesh | Triangles per character | Six at the same level |
| --- | ---: | ---: |
| LOD 0 · near | 55,000 | 330,000 |
| LOD 1 | 28,000 | 168,000 |
| LOD 2 | 12,000 | 72,000 |
| LOD 3 | 5,000 | 30,000 |

Keep up to 12,000 of the 55,000 near triangles for both gloves and forearms. Pressure can use the same arm components in first person. Keep the rolled brim, eye slit, sliding plates and knuckles in geometry. Bake the dense mail, seam stitching, worn edges and minor hardware. The evaluated review model has 724,838 triangles with modifiers, including individually modeled mail rings.

Use at most **three opaque material sections**. Allocate one 2048² set to the body and helmet, one 2048² set to both visible arms and gloves, and one 1024² set to cloth and straps. Share all three across players. Each set has BC7 base color, BC5 tangent normal and BC1 packed occlusion, roughness and metalness. Full mip chains total approximately **30 MiB** across all sets before engine overhead, assuming those formats. Cloth silhouettes use cut geometry.

The budget needs approval before game topology, UVs or texture baking begin. Actual six-player frame time requires a later Unreal test and separate import approval.

## Rebuild

From the Knight folder, use the Blender 5.3.1 executable for `blender`. Start from the saved pose studies. Each command runs in a separate background process.

```text
blender -b Pose_Studies/Pressure_Knight_Poses.blend -P scripts/fordkeeper_build.py
blender -b Fordkeeper/Pressure_Fordkeeper.blend -P scripts/fordkeeper_checks.py
blender -b Fordkeeper/Pressure_Fordkeeper.blend -P scripts/fordkeeper_render.py -- --samples 54
blender -b Pose_Studies/Pressure_Knight_Poses.blend -P scripts/fordkeeper_render.py -- --original --views front --samples 54
blender -b --factory-startup -P scripts/pose_sheets.py -- --fordkeeper
python -B scripts/pose_review.py --fordkeeper
```
