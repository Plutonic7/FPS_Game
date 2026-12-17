# Pressure | The brass company

Four player prototypes for the six-player free-for-all. Each wears a blank porcelain face over a lacquered mechanism. The same rose window serves as a rotary lock on the chest and belt. Compare the silhouettes at equal scale first, then use the links to inspect the plate and cloth.

![Vesper, Wick, Belfry and Orison at the same scale](lineup.png)

| Vesper | Wick | Belfry | Orison |
| --- | --- | --- | --- |
| ![Vesper at 10 m](Vesper_10m.png) | ![Wick at 10 m](Wick_10m.png) | ![Belfry at 10 m](Belfry_10m.png) | ![Orison at 10 m](Orison_10m.png) |
| [Portrait](Vesper.png) · [Turn](Vesper_turn.png) · [Blend](Vesper.blend) | [Portrait](Wick.png) · [Turn](Wick_turn.png) · [Blend](Wick.blend) | [Portrait](Belfry.png) · [Turn](Belfry_turn.png) · [Blend](Belfry.blend) | [Portrait](Orison.png) · [Turn](Orison_turn.png) · [Blend](Orison.blend) |

**Scale and pose.** The script reads Manny's rest bones from [Player.blend](../Characters/Player/Player.blend). Shoulder, elbow, wrist, hip, knee and ankle centres use those world coordinates. Each file has one static character mesh at the floor origin in metres, facing −Y, with nine named vertex groups for selecting parts. The front, side and back views show this stance. For the portraits, lineup and distance studies, the script rotates the arms down about the shoulders after saving. The bodies share the same roughly 1.8 m frame. Headgear accounts for the different overall heights. These are overlapping shells and open cloth surfaces for shape studies. They have no weights, simulation, collision or game exports.

**What counts as a layer.** The body, cloth, hard trim and painted cuffs read as one unlit base. The second layer is reserved for a single changing gameplay signal. At A, an outline can carry the glow and trail into embers. During a buff, change that same outline into the aura. No permanent emitter, particle trail or rank marker is baked into the body. The studs and tracery carry no gameplay information.

**Distance check.** View the small PNGs at 100%. The 160 × 160 images are central perspective crops using the 120° horizontal default in [PressureGameUserSettings.cpp](../../Source/Pressure/PressureGameUserSettings.cpp) and a 1920 × 1080 frame. The camera looks level at mid-body to centre the crop. At 10 m, a 1.8 m body projects to about 100 px, from `1920 × 1.8 / (2 × 10 × tan(60°))`. A narrower field of view makes the target larger.

**Shared palette.** [Ashen Forge](../Styled/AshenForge/palette.json) supplies iron `#393130`, copper `#693F31`, ground edge `#7D6A5B` and binding `#302125`. All four use clock brass `#BD8747`, porcelain `#E4D5BA` and soot `#121017`. The weapon keeps its ember `#FF3302` and rune `#FF9F18`. The suits leave those colours free.

![Four proposed cuff values on Vesper at 10 m scale](cuffs_10m.png)

**Group colour test.** Both cuffs share the material `GROUP | replace base colour`. The strip above holds the shape constant at the same pixel scale using an orthographic camera. Left to right, the proposed swatches are blue `#3952A4`, rose `#CF6088`, verdigris `#6EAFB0` and wheat `#FFE791`. Their linear sRGB relative luminances are 0.096, 0.234, 0.371 and 0.805 before lighting. The main sheets all use verdigris so no design owns a particular group.

The value steps help when hues converge. The dark blue gets lost against iron and the two middle values are close under highlights. With just a few pixels of cuff, use the corresponding ultimate shape and charge sound as independent cues. Group assignments are open. Colour-blind readability and the Bible's 80% recognition target still need testing with moving players, weapons, effects and arena lighting.

## Vesper

**Smoked plate `#48505A` · wine-black cape `#392B32` · plum lacquer `#201B24`**

The Lothric Knights' long tabard and overlapping armour meet the Abyss Watchers' swept head profile. Three lancets rise from each shoulder like the fins of a heat exchanger. Folded cheek guards flank a blank pointed mask. The narrow neck exposes a stack of brass pivots. The crest reaches 187 cm.

At 10 m the paired points, bright face and open space around the shins survive. The short cape keeps the trailing edge of the second layer above the feet. The three arches on the back disappear quickly. From the side, the shoulder points come close to the jaw, so overhead reaches need a clearance check.

## Wick

**Sooted plate `#433D41` · faded madder `#503337` · oxblood lacquer `#241C20`**

Slave Knight Gael's torn mantle and Sister Friede's recessed hood give Wick a soft, forward-pointing head and a long diagonal across the back. One uncovered brass shoulder turns against a black lacquer socket. The porcelain sits deep in the cowl. The hood reaches 186 cm.

The hood frames the face clearly and the asymmetric cape makes the back easy to recognise. The open shoulder gives the second layer a clean edge. The long corner of cloth could look like an ember trail in motion or imply a wider target than the body. It also obscures one cuff from behind.

## Belfry

**Boiler plate `#393130` · charcoal apron `#332B2A` · brown lacquer `#261B17`**

Champion Gundyr's high collar and top-heavy armour suggested the bell-shaped shoulder shells. Organ pipes vent behind them and copper returns run into the waist. The flat crown leaves the full blank mask visible. Heavy cuffs end at exposed brass wrist bearings. The cap reaches 182 cm.

The broad horizontal shoulders and short apron read from both sides of a fight. There is no cape to hide the elbows or compete with the aura. The silhouette suggests a heavier, slower class and a larger hitbox. That implication is a drawback in a free-for-all with a shared body.

## Orison

**Ash silver `#77736D` · slate violet `#343445` · midnight lacquer `#191928`**

The Dancer of the Boreal Valley's slender armour and Pontiff Sulyvahn's ceremonial proportions inform the fitted ribs and long pleated skirt. A brass timing wheel mounts to the temples behind the featureless mask. Its highest tooth reaches 196 cm. The neck and waist show the lacquer and metal beneath the pale plates.

The triangular hem is the easiest landmark to pick out from behind. The outline could travel along its edge, but the skirt hides foot placement and the wheel risks looking like an active buff even with zero emission. In profile the wheel almost vanishes. This is the riskiest fit for the two-layer rule.

## Recommendation

**Vesper** is my pick for the first movement test. The shoulder points frame the mask at distance, the boots stay visible, and the compact cape leaves room for effects. In the [weapon scale study](Vesper_armed.png), the existing [77 cm Ashen Forge TrickCleaver](../Styled/AshenForge/TrickCleaver/TrickCleaver.blend) sits in the right hand at its authored scale. Its lit blade draws the eye while the face stays legible. **Belfry** is the strongest alternative if the priority is making the machinery visible across the arena. No direction has been selected for production.

## Reference links

Dark Souls III references for proportions, armour rhythm and cloth wear. All character geometry is generated locally. The references are links only.

- [Lothric Knight armour](https://darksouls3.wikidot.com/armorsetgroup:lothric-knight-armor-set) and [Undead Legion set](https://darksouls3.wikidot.com/armorsetgroup:undead-legion-set)
- [Slave Knight set](https://darksouls3.wikidot.com/armorsetgroup:slave-knight-set) and [Ordained set](https://darksouls3.wikidot.com/armorsetgroup:ordained-set)
- [Gundyr's set](https://darksouls3.wikidot.com/armorsetgroup:gundyr-s-set)
- [Dancer of the Boreal Valley](https://darksouls3.wikidot.com/bosses:dancer-of-the-boreal-valley), [Pontiff Sulyvahn](https://darksouls3.wikidot.com/bosses:pontiff-sulyvahn) and [Creative Uncut concept gallery](https://www.creativeuncut.com/art_dark-souls-3_e.html)

## Wick_v2 | The sealed witness

Wick was selected for a darker second study. The four original studies and their lineup remain available above.

[![Original Wick on the left, revised Wick on the right, same scale](Wick_v2_vs_v1.png)](Wick_v2_vs_v1.png)

[Portrait](Wick_v2.png) · [Mask and reliquary](Wick_v2_mask.png) · [Front, side and back](Wick_v2_turn.png) · [10 m](Wick_v2_10m.png) · [Blender file](Wick_v2.blend)

**Head.** A stitched leather brow dips over the mask. The hood has a smooth, uninterrupted outline on both sides. The top of the porcelain darkens under the lip. Eleven brass staples pull the curved mouth seam closed. Hairline cracks cross the eyeless face and the hinged jaw guard turns inward like teeth. The brow borrows the folded brim of the [Hunter set](https://www.bloodborne-wiki.com/2015/03/hunter-set.html) and the enclosed head shapes of the [Choir](https://www.bloodborne-wiki.com/2015/03/choir-set.html) and [Forlorn](https://darksouls2.wikidot.com/forlorn-set). A [top hat](https://www.bloodborne-wiki.com/2015/05/top-hat-hunter-set.html) would have added height and lost Wick's hood.

**Coat and mantle.** The long lapels and split tails take their cut from [Maria's hunter attire](https://www.bloodborne-wiki.com/2015/12/maria-hunter-set.html), [Gascoigne's layered coat](https://www.bloodborne-wiki.com/2015/03/gascoignes-set.html) and the [Black Church set](https://www.bloodborne-wiki.com/2015/03/black-church-set.html). Eileen's [Crowfeather mantle](https://www.bloodborne-wiki.com/2015/03/crowfeather-set.html) suggested overlapping steel feathers. Three short spines weight one shoulder, drawing on [Artorias](https://darksouls.wikidot.com/set-of-artorias/noredirect/true) and the [Undead Legion](https://darksouls3.wikidot.com/armorsetgroup:undead-legion-set). The torn, dark red edges echo [Gael's cloak](https://darksouls3.wikidot.com/armorsetgroup:slave-knight-set). The flare stays close to the hips.

**Hardware.** The [Mensis Cage](https://www.bloodborne-wiki.com/2015/03/mensis-cage.html) and [Executioner set](https://www.bloodborne-wiki.com/2015/03/executioner-set.html) informed a miniature shrine at the sternum. It holds a porcelain fang, a nod to [Old Hunter](https://www.bloodborne-wiki.com/2015/12/old-hunter-set.html) beast lore. Brass chains join it to two rose clasps. Hooks and a smaller cage hang from the belt. The exposed ribs recall [Darkwraith armour](https://darksouls.wikidot.com/dark-armor), with tapered plates informed by [Pontiff Knights](https://darksouls3.wikidot.com/armorsetgroup:pontiff-knight-set) and [Outrider Knights](https://darksouls3.wikidot.com/armor:outrider-knight-armor).

**Palette.** Plate `#38363D`, lacquer `#16131A`, hood and cape `#30151E`, broadcloth `#201F27`, wine edging `#451320`, dried crimson `#631321`, joint brass `#AD7840`. The mask grades from `#D7C4A6` through `#876753` to `#1C141B`. Ashen Forge metals and the shared `GROUP | replace base colour` cuffs in `#6EAFB0` carry over.

| Original at 10 m | Revision at 10 m |
| --- | --- |
| ![Original Wick](Wick_10m.png) | ![Revised Wick](Wick_v2_10m.png) |

**What survives at distance.** The pale face, pointed shoulders, two cuffs and gap between the coat tails carry the read. The cloth used to reach 62 cm to one side of centre. It now stays within 34 cm on both sides in the saved stance. That removes the long diagonal that could resemble a trail. The overall height is still 186 cm including the hood. The same Manny pivots, lacquered limbs and exposed brass joints sit underneath. All trim belongs to the non-emissive base, leaving the second visual layer free for rank glow, ember trails or a buff aura.

**Weaknesses.** The new back is less distinctive than the original diagonal. Red hems can blend into reactor lighting. The staples, cage bars and individual links vanish at gameplay size, and their geometry brings the static study to 108,940 vertices. Those details are for close inspection. A production version would need simpler distance meshes, clearance checks around the moving wrists and belt, and a test of cuff visibility with weapons and effects active.

To rebuild only this revision and its five images, run the following from the repository root. The comparison generates the original in memory. It never saves to the original Wick paths. The close-up uses 64 EEVEE samples.

```powershell
& 'C:/Users/Quinn/AppData/Local/Programs/blender-5.3.1-windows-x64/blender.exe' -b --factory-startup --python-exit-code 1 --python Pressure/ArtSource/CharacterPrototypes/build_character_prototypes.py -- Wick_v2
```

## Rebuild

Run from the repository root in PowerShell with Blender 5.3.1. The script uses EEVEE, 32 samples and three area lights. It overwrites outputs beside itself without backups. Keep manual edits separately. Append selectors such as `-- Wick Orison` for individual studies or `-- lineup armed accents` for the comparison images.

```powershell
& 'C:/Users/Quinn/AppData/Local/Programs/blender-5.3.1-windows-x64/blender.exe' -b --factory-startup --python-exit-code 1 --python Pressure/ArtSource/CharacterPrototypes/build_character_prototypes.py
```
