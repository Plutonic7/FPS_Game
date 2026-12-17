# Pressure | Reactor circuit weapon studies

Each row shows the same three weapons in a different style. Select any hero image to open its orthographic profile. The profiles retain their materials so you can compare both outlines and color blocking. Each weapon fills a similar portion of the frame, so image sizes do not imply relative weapon scale.

| Style | TrickCleaver | StakeGun | ReactorOrb |
| --- | --- | --- | --- |
| GildedReliquary | [![GildedReliquary TrickCleaver](GildedReliquary/TrickCleaver.png)](GildedReliquary/TrickCleaver_side.png) | [![GildedReliquary StakeGun](GildedReliquary/StakeGun.png)](GildedReliquary/StakeGun_side.png) | [![GildedReliquary ReactorOrb](GildedReliquary/ReactorOrb.png)](GildedReliquary/ReactorOrb_side.png) |
| AshenForge | [![AshenForge TrickCleaver](AshenForge/TrickCleaver.png)](AshenForge/TrickCleaver_side.png) | [![AshenForge StakeGun](AshenForge/StakeGun.png)](AshenForge/StakeGun_side.png) | [![AshenForge ReactorOrb](AshenForge/ReactorOrb.png)](AshenForge/ReactorOrb_side.png) |
| AshenForgeDark | [![AshenForgeDark TrickCleaver](AshenForgeDark/TrickCleaver.png)](AshenForgeDark/TrickCleaver_side.png) | [![AshenForgeDark StakeGun](AshenForgeDark/StakeGun.png)](AshenForgeDark/StakeGun_side.png) | [![AshenForgeDark ReactorOrb](AshenForgeDark/ReactorOrb.png)](AshenForgeDark/ReactorOrb_side.png) |
| BloodPixel | [![BloodPixel TrickCleaver](BloodPixel/TrickCleaver.png)](BloodPixel/TrickCleaver_side.png) | [![BloodPixel StakeGun](BloodPixel/StakeGun.png)](BloodPixel/StakeGun_side.png) | [![BloodPixel ReactorOrb](BloodPixel/ReactorOrb.png)](BloodPixel/ReactorOrb_side.png) |
| FleshAndIron | [![FleshAndIron TrickCleaver](FleshAndIron/TrickCleaver.png)](FleshAndIron/TrickCleaver_side.png) | [![FleshAndIron StakeGun](FleshAndIron/StakeGun.png)](FleshAndIron/StakeGun_side.png) | [![FleshAndIron ReactorOrb](FleshAndIron/ReactorOrb.png)](FleshAndIron/ReactorOrb_side.png) |

## Readability at speed

**GildedReliquary** pairs blackened steel `#364054` with worn gold `#C69447`, teal relic glass `#227D84` and mint light `#28FFE4`. Pointed windows grow taller toward the cleaver tip, while a gold sun wheel frames the heavy launcher's core. The gold perimeter holds up well against dark machinery. At a distance the little arches merge into a single luminous band, so they work better as decoration than as charge indicators.

**AshenForge** uses noise-pitted iron `#514644`, oxidized copper `#985039`, a warm ground edge `#B19681` and ember seams `#FF3302` with hot centers `#FF9F18`. Swept fins and split plates give the tops of the weapons a jagged outline. The incised rune shapes stand out in shadow, but their thin branches disappear first at small sizes. Orange reactor lighting could also hide the stake's copper barbs.

**AshenForgeDark** lowers the value of pitted iron `#393130`, oxidized copper `#693F31` and the ground edge `#7D6A5B` by about 30% in sRGB and softens the copper saturation. Recesses use `#1C1920`, oxide `#50251D` and binding `#302125`. The studio lights and ember strengths stay the same. Broad fork, bolt and chevron cuts replace thin branches. The cleaver has wider fissures. The stake's bare steel barbs `#424854` have a cool grind `#D1DAE3`, a shorter guide and a glowing collar set back from the point.

**Fire color rule.** Keep forge seams red-orange `#FF3302` with small hot centers `#FF9F18`. Use yellow-gold `#FFD438` with white-hot `#FFF9DD` cores for FlameArm fire and other active flame effects. Reserve the red-orange for the hardware.

**BloodPixel** uses hard-edged red enamel `#EA263B`, deep indigo recesses `#202139`, warm white `#FFF0D7`, yellow `#FFE136` and cyan emitters `#00ECFF`. Stepped jaws, a square-toothed blade spine and a faceted core give each weapon a different large shape. This is my pick for 3v3 readability. Even at thumbnail size, the blade edge, exposed stake and core stay distinct. The bright yellow caps could compete with HUD prompts in the same color.

**FleshAndIron** wraps black iron `#17121B` and steel pistons `#A19B9B` in glossy sinew `#982031`, pale bone `#DDC298` and red light `#FF153F`. Curved ribs bridge the tendons, and the reactor doubles as a slit-pupil eye. That eye is the strongest individual landmark in the set. The stake gun's forward talons nearly meet its barbs in profile, which can make the projectile harder to pick out in motion.

These are visual judgments from the renders. Gameplay lighting and movement still need an in-engine check.

## Rebuild

From the repository root, run this in PowerShell with Blender 5.3.1.

```powershell
& 'C:\Users\Quinn\AppData\Local\Programs\blender-5.3.1-windows-x64\blender.exe' -b --factory-startup --python-exit-code 1 --python Pressure/ArtSource/StylePrototypes/build_style_prototypes.py
```

The script uses Blender's Python and no external assets. It overwrites the selected files beside the script without keeping backups. Save manual edits separately. To rebuild a subset, append `-- BloodPixel stake orb` to the command. Style names match the folders exactly. The weapon selectors are `cleaver`, `stake` and `orb`. Omit either category to build all of it.

Each style folder contains a `.blend`, a three-quarter `.png` and a `_side.png` per weapon. The scenes use EEVEE with 12 samples, three area lights and 1024 × 1024 output. The Studio collection holds both cameras and the backdrop. The cleaver's blade is parented to **Fold about Y** at the ratchet for posing. The prototypes are static and have no gameplay rig or animation.
