# Pressure · The Fordkeeper

**B.03 · Selected Stage 1 design** · [Open gallery](index.html) · [Blender file](Pressure_Fordkeeper_Hood.blend) · [Measurements](fit.json)

![Green wool hood over a pointed steel visor](overview.png)

The Fordkeeper took a brass token from every passenger on the order’s ferry. When the abbey flooded, she gave the last boat to the people on the bank and pinned its final fare to her sash.

## The hood

A plain hood in deep river green replaces the hat. The wool lies in long folds over the steel skull and gathers at the neck. The opening has a continuous turned edge, a running stitch and a dark lining. A single seam follows the crown to the nape. The hem rests over the scarf and leaves the brass fare visible.

The Bell Warden’s folded visor, vents, thigh straps and three pointed plates per leg remain on the Fordkeeper. The scarf, sash, gauntlets, shoulder plates and hip cloth are unchanged. The [earlier hat study](../Fordkeeper/index.html) and [original reference notes](../README.md) remain available separately.

## In Blender 5.3.1

Use the arrow keys to step through 16 still poses. Numpad 0 shows the camera. Toggle **B.13 · River hood** to hide the wool panel, binding and crown seam together. The steel helmet is in B.01, the thigh plates in B.07 and B.08, the scarf and sash in B.10 and the existing weapons in B.12.

| Frames | Pose |
| --- | --- |
| 1–4 | At ease, original slide, wall run, overhead swing |
| 5–8 | Crouch, mantle, full reach with cover removed, sword guard |
| 9–10 | Bind pose and raised-head slide |
| 11–13 | Kneeling vigil, sprint and two-handed crosscut |
| 14–16 | Rear watch, oath and flying kick |

## Fit

- The original mannequin measures 180.54 cm. The hooded suit measures 185.62 cm in bind. The hood spans 35.05 cm across the shoulders. Its farthest point from the standing reference body is 8.58 cm near the shoulder. No hit volumes changed.
- All 88 bones, parent relationships, rest matrices and 48,705 reference vertex coordinates match the player source. The original Stage 1 and hat files pass their checksum checks.
- In the 16 saved poses the hood clears the visible armor, scarf, sash and held equipment. The wool panel has no self-crossings in those poses. The panel check runs before the lining modifier and excludes the sewn trim. The hood follows the head, with shape keys for the folds at the collar.
- The steel chin still crosses the chest and gorget in the original slide on frame 2. Raising the head on frame 10 clears that contact. Other existing contacts include the back of the knee straps against the greaves, the wrist against the sash in guard and overlap between the scarf and armor. The [earlier equipment tests](../Fordkeeper/README.md) detail the unresolved grapple mount. The launcher is hidden in the reach still.
- Continuous movement between poses, cloth simulation, the Shoto draw, first-person visibility and multiplayer performance remain untested. The saved file is a dense design study with modeled stitching and mail. It has 765,404 evaluated triangles including 106,476 for the hood assembly.

## Production budget pending approval

The proposed limit remains 55,000 triangles at LOD 0, then 28,000, 12,000 and 5,000 at the lower levels. Keep the hood outline and eye opening in geometry and bake the fine stitching and mail. Allow three opaque sections, two 2048² texture sets for armor and arms, and one 1024² set for cloth and straps. Six players at 1080p and 144 fps on an RTX 3060 still need profiling. No final mesh, UVs or Unreal imports were made.

## Rebuild the study

Run Blender 5.3.1 in background mode from the parent Knight folder. These steps regenerate B.03 from the earlier hat file, including the rendered stills. Preserve any edits to B.03 before rebuilding.

```powershell
blender -b --factory-startup --disable-autoexec --python-exit-code 1 Fordkeeper/Pressure_Fordkeeper.blend -P scripts/fordkeeper_hood.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 Fordkeeper_Hood/Pressure_Fordkeeper_Hood.blend -P scripts/hood_checks.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 Fordkeeper_Hood/Pressure_Fordkeeper_Hood.blend -P scripts/hood_views.py -- --samples 56
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P scripts/hood_sheet.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P scripts/hood_review.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P scripts/verify_hood.py
```
