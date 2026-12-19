# Pressure · Knight modeling plan and handoff

**Resume with B.03, the hooded Fordkeeper.** The design is selected. Stage 1 is complete. The next decision is approval of the Stage 2 budget below. No final topology, game textures, skinning or Unreal import has been approved.

[Open the latest Blender file](Fordkeeper_Hood/Pressure_Fordkeeper_Hood.blend) · [Review sheet](Fordkeeper_Hood/overview.png) · [26 views](Fordkeeper_Hood/index.html) · [Measured fit](Fordkeeper_Hood/fit.json)

![Hooded Fordkeeper with the Bell Warden visor and pointed thigh plates](Fordkeeper_Hood/overview.png)

## Start on another machine

Use Git LFS for the Blender files and PNGs. From the repository root on the branch containing this work, run the following commands.

```sh
git lfs install --local
git lfs pull --include="Pressure/ArtSource/Characters/Knight/**,Pressure/ArtSource/Characters/Player/**"
cd Pressure/ArtSource/Characters/Knight
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P scripts/verify_hood.py
```

Open `Fordkeeper_Hood/Pressure_Fordkeeper_Hood.blend` in Blender 5.3.1. The file is self-contained. Step through frames 1–16 with the arrow keys. Numpad 0 shows the keyed camera. Frame 9 is the bind pose. Open `Fordkeeper_Hood/index.html` locally for the interactive gallery. [Setup, frame guide and rebuild commands](Fordkeeper_Hood/README.md) cover this revision. Save further edits in a new working file. The build scripts overwrite generated files.

## Decisions to preserve

- Use the Fordkeeper’s rounded breastplate, low layered shoulders, green scarf and diagonal sash, short split hip cloth and brass ferry token.
- Keep the Bell Warden’s pointed steel visor, dark eye slit and three pointed plates on each thigh. Keep the face hidden and the articulated gauntlets separable.
- The latest request replaces the hat with a **plain green wool hood**. Preserve its continuous hem, crown seam and dark lining. Leave out the brim, hatband, tears, holes and loose threads. Toggle collection B.13 to see the steel helmet underneath.
- Use realistic late-medieval blackened plate over mail and padding, tarnished trim, worn leather and one muted green accent. Put pitting, dents, scratches, rough repairs and polished edges where the armor takes hits or rubs. Preserve the compact silhouette at 10 m. Avoid oversized ornaments, long capes, visible faces and glowing accents.

The Fordkeeper took a brass token from every passenger on her order’s ferry. When the abbey flooded, she gave the last boat to the people on the bank and pinned its final fare to her sash.

## Work remaining

| Priority | Evidence and next check |
| --- | --- |
| Slide | Compare frames 2 and 10. The tucked steel chin intersects the breastplate and gorget. The lifted pose clears both. Resolve chin clearance with the animation owner before finalizing the visor. The source animation is unchanged. |
| Legs and waist | Check thigh straps against the greaves in slide, crouch and mantle. Check the pointed plates against the waist and chest through the full mantle. The right cloth tab catches a plate in bind. |
| Arms and equipment | Frame 7 shows reach with the cover removed and launcher hidden. The stock launcher crosses the forearm and glove. Check its mount and straps, the cuff against the sash in guard, greatsword grips, the Shoto draw and first-person visibility. See [equipment checks](Fordkeeper/README.md). |
| Hood and silhouette | The hood clears the tested armor, scarf and weapons in all 16 stills. Its panel uses pose-specific shape keys. Test continuous movement, cloth behavior, shoulder clearance and hitbox readability in play. The 180.54 cm source body is unchanged. The hooded figure measures 185.62 cm in bind. |

## Stage 2 · Budget proposal awaiting approval

Target six players at 1080p and 144 fps on an RTX 3060. The 6.94 ms frame budget includes the whole game. These limits still need profiling. The dense B.03 study has 765,404 evaluated triangles, including modeled stitching and mail.

| Proposed allocation | Limit |
| --- | --- |
| Triangles per character at LOD 0 / 1 / 2 / 3 | 55,000 / 28,000 / 12,000 / 5,000 |
| Both gloves and forearms combined | Up to 12,000 of the 55,000 near triangles |
| Opaque material sections | Three per character |
| Shared textures | One 2048² set for armor and helmet, one 2048² set for arms and gloves, one 1024² set for cloth and straps |
| Maps | BC7 base color, BC5 normals, BC1 packed occlusion, roughness and metalness. About 30 MiB with mipmaps across all three sets. |

After budget approval, build clean game topology around the existing 88-bone mannequin. Preserve the hood outline, visor opening, articulated fingers and plate overlaps. Bake small hardware, thread and mail detail. Keep the gloves and short cloth pieces detachable. Deliver UVs, PBR textures, a material sheet with hex colors, roughness, metallic values and wear, a mesh list and close-ups of the helmet, gloves and chest. Submit the result for review before Unreal work.

## Stage 3 · Requires separate approval

List proposed Content paths before importing. Skin to the existing mannequin skeleton, import to Unreal Engine 5.9, set up material instances and test the existing animations in `Lvl_TestArena`. Check the slide, crouch, mantle, wall run, overhead swing and extended grapple. Profile six players on the target hardware. Keep the live player body unchanged until explicitly authorized to replace it.

## Sources and boundaries

This plan carries forward the knight brief from `KnightMoodBoards/CODEX_PROMPT.md` and the later design choices. It supersedes the older character directions in `Plan.md` and `docs/`. The [original concepts](README.md) record the references, differences, material lists and checks. The [three-character pose studies](Pose_Studies/README.md) and [B.02 hat version](Fordkeeper/README.md) are earlier comparisons.

Read the [art pipeline](../../README.md), [source mannequin](../Player/Player.blend) and [styled weapon guide](../../Styled/README.md). Use the existing weapons. Keep Stage 1 and Stage 2 work under `Pressure/ArtSource/Characters/Knight/`, including build scripts. Leave `Player.blend`, `build_characters.py`, game code and UI unchanged.

The [reference artwork index](Reference_Art/README.md) matches each study number to its source page. The seven character boards cover silhouettes, armor construction, helmets and gauntlets, cloth wear, heavy armor shapes, equipment and lighting. The private image bundle stays outside public Git history. Use the artwork only for broad visual direction. Keep the designs original and never trace, project, publish or sample the source art into textures. Record any tests that remain incomplete.
