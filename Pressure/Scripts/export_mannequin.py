"""
Exports the first-person body mesh and its idle animation to FBX for Blender:
  Pressure/ArtSource/Animations/Mannequin/SKM_Manny_Simple.fbx
  Pressure/ArtSource/Animations/Mannequin/MM_Idle.fbx
The inspect clips (build_inspect_anims.py) start and end on MM_Idle's first frame, so switching
from the anim blueprint to a clip doesn't move the head bone the camera rides on.

Run with the editor closed:
  UnrealEditor.exe Pressure.uproject -ExecutePythonScript=<this file> -RenderOffscreen -unattended
(A commandlet / -nullrhi run crashes: exporting a skeletal mesh needs a render scene.)
"""
import os

import unreal

OUT = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Animations", "Mannequin")
ASSETS = {
    "SKM_Manny_Simple": "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple",
    "MM_Idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle",
}


def export(name, path):
    asset = unreal.load_asset(path)
    if asset is None:
        raise RuntimeError("Missing asset " + path)
    options = unreal.FbxExportOption()
    options.set_editor_property("ascii", False)
    options.set_editor_property("collision", False)
    options.set_editor_property("level_of_detail", False)
    task = unreal.AssetExportTask()
    task.set_editor_property("object", asset)
    task.set_editor_property("filename", os.path.join(OUT, name + ".fbx"))
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_identical", True)
    task.set_editor_property("prompt", False)
    task.set_editor_property("options", options)
    if not unreal.Exporter.run_asset_export_task(task):
        raise RuntimeError("Export failed for " + path)
    unreal.log_warning("MANNEQUIN exported {} -> {}".format(path, task.get_editor_property("filename")))


os.makedirs(OUT, exist_ok=True)
for n, p in ASSETS.items():
    export(n, p)

# When run in a full (offscreen) editor via -ExecutePythonScript, close it afterwards.
if not unreal.SystemLibrary.is_unattended() or "-ExecutePythonScript" in unreal.SystemLibrary.get_command_line():
    unreal.SystemLibrary.quit_editor()
