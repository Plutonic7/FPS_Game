# Pressure · Six poses, three knights

[Compare the 18 renders](index.html) · [Contact sheet](overview.png) · [Blender poses](Pressure_Knight_Poses.blend) · [Revised Fordkeeper](../Fordkeeper/index.html)

Each row uses a common camera, lens and light placement. The center knight is the **original** Fordkeeper. The selected revision with the new hat, visor and thigh armor has its own file and gallery.

| Frame | Still | What to look for |
| --- | --- | --- |
| 11 | Vigil | The sword point, leading sole, rear knee and boot meet the floor. The open hand rests at the knee. |
| 12 | Full tilt | Raised thigh plates and low shoulders during a sprint. |
| 13 | Crosscut | Two-handed grip, wrist clearance and the path of the sword. |
| 14 | Rear watch | The hand closes around the existing Shoto at the small of the back. |
| 15 | The oath | Closed fist at the chest, each visor tilted toward the gauntlet. |
| 16 | Flying kick | One leg extends while the other folds below the belt. |

Open the Blender file and step from frame 11 to 16. The comparison scene shows all three studies. Use Home to fit a wider pose. Individual scenes give access to each model and its keyed camera. The render script sets the output aspect per shot. The lighting stage and original mannequin are hidden in the viewport.

These are independent still poses on the existing armature. There are no exported clips or game changes. [Mesh contacts](fit.json) include deliberate plate laps and cloth crossings. The Last Witness’s stole crosses the breast or neck guard in a few poses. The weapon previews use existing project meshes and muted materials.

## Rebuild

Run these commands from the Knight folder with Blender 5.3.1. The scripts save a separate pose file and retain the original three studies.

```text
blender -b Pressure_Knight_Stage1.blend -P scripts/pose_shoot.py -- --build
blender -b Pose_Studies/Pressure_Knight_Poses.blend -P scripts/pose_fit.py
blender -b Pose_Studies/Pressure_Knight_Poses.blend -P scripts/pose_shoot.py -- --samples 64
blender -b --factory-startup -P scripts/pose_sheets.py -- --poses
python -B scripts/pose_review.py --poses
```
