# Upgrade inspect animation + custom weapon models (2026-12-09)

## Why
Upgrades and modifications should *feel* like an event. When an item changes, your character plays a
short, one-time first-person animation that shows it off (e.g. raising the left hand to look over the
upgraded grapple). The project also needs a home for custom, detailed weapon models (yoyos first).

## Decided by the user
- Claude makes both the models and the animations, **in Blender** (Blender 5.3.1 is installed).
- Every item upgrade/modification plays one inspect animation, once.
- First-person arms are **visible only while an inspect plays, or while you look down at your legs**.
  The rest of the time they stay hidden (today's clean view).
- A new folder inside Pressure for custom weapon assets; yoyos go there.

## Non-goals
- A real shop, equipment, or Weapon Fusion system (none exists yet). This builds the *hook* they will call.
- Yoyo gameplay (attacks, physics). The yoyo is modelled and inspectable, not usable.
- Arm animations for every move (dash, slide...). Arms are hidden during normal play, so not needed.
- Final art/texturing. Models are detailed shapes with flat-colour materials in the Pressure palette.

## Anti-goals
- Locking the player out of movement during an inspect. You can always keep moving; firing the grapple
  or taking another action cancels the inspect immediately.
- Camera sway that makes people queasy (camera rides the arms' `head` bone).

## Approaches (decided)
- **Models:** Blender, scripted headless (chosen) vs Python Geometry Script in UE (superseded by the user)
  vs C++ primitives (crude, no assets).
- **Animation:** keyed in Blender on the UE mannequin skeleton, FBX round-trip (chosen) vs keyed in UE by
  Python (no longer needed) vs code-driven bones (hard to preview, fights the anim blueprint).

## Design

### Folders
- `Pressure/ArtSource/Weapons/<Item>/` - Blender source (`.blend`) + the Python script that builds it,
  so every model can be regenerated. Outside `Content/` so Unreal doesn't scan it.
- `Pressure/Content/Pressure/Weapons/<Item>/` - imported static meshes (`SM_*`) and materials (`MI_*`).
  First items: `Grapple/` (wrist launcher, 3 levels) and `Yoyo/` ("Twin Orbit" energy yoyo, 3 levels).
- `Pressure/Content/Pressure/Animations/` - `A_Inspect_LeftHand`, `A_Inspect_RightHand`.
- Vault: `60 Projects/Pressure/Weapons/` - one design note per weapon (look, levels, what each
  upgrade changes visually), with Blender renders embedded. (My call: "detailed weapon design" reads as
  both design notes and models; the notes live with the rest of the design in the vault.)

### Models (my calls, within the Pressure look: grimy industrial + teal/orange/pink accents)
- **Grapple launcher** (left forearm, socket on `lowerarm_l`): Lv1 bare housing, spool and hook barrel;
  Lv2 adds a second cable spool and a teal light strip; Lv3 adds a three-prong hook and a glowing
  pink coil. Each level is its own mesh (`SM_Grapple_L1..L3`); swapping meshes shows the upgrade.
- **Twin Orbit yoyo** (right hand, socket on `hand_r`): two discs with a rim, axle and string groove,
  following the combat-sim mockup. Lv1 plain metal, Lv2 adds a teal energy ring, Lv3 adds orbiting
  blade fins. `SM_Yoyo_L1..L3`.
- Budget: under 5k triangles each, flat-colour material slots (body, trim, glow) so a texture pass later
  can drop in.

### Animation
- Export `SKM_Manny_Simple` + skeleton from UE to FBX (commandlet), import into Blender, key the clips,
  export animation-only FBX, import onto the existing mannequin skeleton.
- `A_Inspect_LeftHand` (~2.0 s): left forearm rises into view, wrist turns palm-down -> palm-up -> back,
  small hold, lowers out of view. Head tilts at most ~5 degrees toward the hand.
- `A_Inspect_RightHand` (~2.0 s): the same for the right hand (yoyo and future right-hand weapons).
- Arms start and end below the bottom of the screen, so showing/hiding the mesh never pops on screen.

### Code
- `EPressureItem` (Grapple, Yoyo) and a replicated level per item on the character.
- `APressureCharacter::ApplyItemUpgrade(EPressureItem Item, int32 NewLevel)` - the one hook the future
  shop/fusion calls. Server sets the level; the owning client swaps the item mesh and plays the inspect
  for that item's hand (other players just see the new mesh). Upgrading while an inspect plays restarts it.
- Item meshes: `UStaticMeshComponent`s attached to the first-person mesh sockets, owner-only, visible
  exactly when the arms are visible.
- Arms visibility: `FirstPersonMesh` is shown while an inspect plays **or** when camera pitch is below
  a threshold (default -55 degrees, an EditDefaultsOnly property), with the head bone hidden (no face in
  the camera) and the thighs hidden (the legs mesh already draws legs).
- Inspect playback: the clip plays on the first-person mesh only, then returns to its anim blueprint.
  Firing the grapple, dashing, or mantling cancels it.
- Temporary test trigger: a debug key (F6) in the movement gym that upgrades the grapple to its next
  level (wrapping 3 -> 1). F7 does the same for the yoyo. Shipping builds compile it out.

## Constraints
- UE 5.8 C++, Blender 5.3.1 headless (`blender -b --python`), existing mannequin skeleton
  (`SK_Mannequin`).
- Multiplayer: levels replicate; the animation and arms are owner-only (cosmetic, not in movement
  prediction).
- Another session edits HUD/controller files in the same tree: only stage this work's files.

## Risks (from my builder read-through)
- **Camera jump:** the camera is attached to the first-person mesh's `head` bone. Switching from the
  anim blueprint to the clip must not move that bone. Key each clip's spine/neck/head from the pose the
  anim blueprint gives at idle, and check in the gym that the view doesn't jump at start or end.
- **Item ownership:** level 0 means "not owned" (no mesh). The grapple starts at Lv1 (everyone has it);
  the yoyo starts at 0, so F7 first grants it at Lv1 and plays the right-hand inspect.

## Left to the builder
Exact key poses and timing, mesh proportions within the descriptions above, socket offsets, colours
within the palette, and the debug-key binding mechanism.

## Open (theirs)
None at writing time.
