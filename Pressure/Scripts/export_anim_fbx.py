"""
Exports animation sequences from the project to FBX, so clips whose source files are gone (the GASP
pack clips) can be edited in Blender again:
  /Game/Pressure/Animations/<Name> -> Pressure/ArtSource/Animations/Source/<Name>.fbx

Run:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript "-script=<this file> A_Mantle [A_Slide ...]" -unattended -nullrhi
"""
import os
import sys

import unreal

SRC = "/Game/Pressure/Animations"
OUT = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Animations", "Source")


def export(name):
    seq = unreal.load_asset(SRC + "/" + name)
    if not isinstance(seq, unreal.AnimSequence):
        raise RuntimeError("{} is not an AnimSequence ({})".format(name, seq))
    os.makedirs(OUT, exist_ok=True)
    opts = unreal.FbxExportOption()
    opts.set_editor_property("export_morph_targets", False)
    opts.set_editor_property("export_preview_mesh", False)
    task = unreal.AssetExportTask()
    task.set_editor_property("object", seq)
    task.set_editor_property("filename", os.path.join(OUT, name + ".fbx"))
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_identical", True)
    task.set_editor_property("prompt", False)
    task.set_editor_property("options", opts)
    if not unreal.Exporter.run_asset_export_task(task):
        raise RuntimeError("Export of {} failed".format(name))
    unreal.log_warning("EXPORTED {} ({:.3f} s) -> {}".format(name, seq.get_play_length(), task.get_editor_property("filename")))


names = [a for a in sys.argv[1:] if not a.startswith("-")]
for n in names or ["A_Mantle"]:
    export(n)
