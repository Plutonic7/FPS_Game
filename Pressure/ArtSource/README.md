# ArtSource: the Blender files

Everything here is a source file you can open in Blender. Nothing in this folder is loaded by the game directly: models and animations are imported into `Content/` with the scripts in `Scripts/`.

## Weapons: `Weapons/<Weapon>/`
One folder for every weapon in the game (the names are the `EPressureWeapon` values). Each has `<Weapon>.blend`, a game-ready `SM_<Weapon>_Rough.fbx` and a preview `.png`. A weapon's extra pieces are in `<Weapon>/Parts/`.

| Folder | What it is | Extra parts (`Parts/`) |
|---|---|---|
| `Saw`, `HandCannon`, `Shotgun`, `SuperShotgun`, `Nailgun`, `RocketArm`, `Railcannon`, `FlameArm`, `Axe`, `Coin`, `Greatsword`, `Knives` | one model each | none |
| `ChainWhip` | the kusarigama, whole | `KusaHandle` (handle, stays in your hand when it is thrown), `KusaSickle` (the thrown sickle), `KusaBall` (the black weight tossed in the F inspect), `KusaLink` and `KusaLinkGold` (chain links) |
| `Shoto` | the Shoto blade | `ShotoSheath` (the back sheath), `LeftHand` (the glove for the draw and inspects) |
| `Grapple` | the wrist launcher, three levels (`SM_Grapple_L1` to `L3`) | none |

- Rebuild the rough weapons: `blender -b --factory-startup --python ArtSource/Weapons/build_weapon_blockouts.py` (set `PRESSURE_BLOCKOUT_ONLY=Name,Name` to do just some). The Grapple comes from `build_weapons.py`. **Running a script overwrites the `.blend`, so keep hand edits in a copy or stop using the script for that weapon.**
- Bring a model into Unreal: `Scripts/import_weapon_blockouts.py` (and `Scripts/import_weapon_assets.py` for the Grapple).
- Checks: `Weapons/tests/`.

## Characters: `Characters/`
- `Dummy/Dummy.blend` is the training dummy, one named object per part (robe, hood, belt, arms, ...), same sizes as `Source/Pressure/Weapons/PressureTarget.cpp`. `SM_Dummy.fbx` and `Dummy.png` are beside it.
- `Player/Player.blend` is the player body: the Unreal mannequin with its armature, taken from `Animations/Mannequin/SKM_Manny_Simple.fbx`.
- Both come from `Characters/build_characters.py`.
- **The game does not read these files yet.** The dummy is still assembled in code from Unreal's basic shapes and the player uses the mannequin asset in the project, so editing a `.blend` changes nothing in game until it is imported (a mesh swap in `APressureTarget`, or a re-import of the skeletal mesh).

## Animations: `Animations/`
`A_Inspect_LeftHand`, `A_Inspect_RightHand` (the F inspect) and `A_ShotoDraw` (third person), each `.blend` plus `.fbx`. Built by `build_inspect_anims.py` / `build_attack_anims.py`; imported by `Scripts/import_inspect_anims.py` / `Scripts/import_attack_anims.py`. `Mannequin/` holds the exported mannequin and its idle clip.

## Other
`Ship/` (the ship hub models, textures and wake-up clip), `UI/` (HUD art), `Fonts/` (the PressureTech font).
