"""
Imports the training dummy's parts (ArtSource/Characters/Dummy/Parts/SM_Dummy_<Part>.fbx, from build_characters.py or your own edits of
Dummy.blend) as /Game/Pressure/Dummy/SM_Dummy_<Part>. APressureTarget builds the dummy from these meshes.

Run with the editor closed:
  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import glob
import os

import unreal

SRC = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Characters", "Dummy", "Parts")
DEST = "/Game/Pressure/Dummy"
tools = unreal.AssetToolsHelpers.get_asset_tools()

tasks = []
for fbx in sorted(glob.glob(os.path.join(SRC, "SM_Dummy_*.fbx"))):
    opts = unreal.FbxImportUI()
    opts.set_editor_property("import_mesh", True)
    opts.set_editor_property("import_as_skeletal", False)
    opts.set_editor_property("import_materials", False)
    opts.set_editor_property("import_textures", False)
    opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    data = opts.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx)
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", os.path.splitext(os.path.basename(fbx))[0])
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", opts)
    tasks.append(task)
tools.import_asset_tasks(tasks)
for task in tasks:
    unreal.log_warning("DUMMY imported {}/{}".format(DEST, task.get_editor_property("destination_name")))
