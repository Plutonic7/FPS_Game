"""Bakes the two PressureTech TTFs into the offline fonts that 3D signs need, then puts them on every sign in the maps.
(The HUD and menus load Anton and VT323 straight from their TTFs at runtime; see Source/Pressure/UI/PressureFont.h.)

Run in the editor:  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file>
Rerun after ArtSource/Fonts/build_font.py changes the letterforms.
"""
import ctypes
import os

import unreal

DEST = "/Game/Pressure/Fonts"
MAPS = ("/Game/Maps/Lvl_TestArena",)
assets = unreal.AssetToolsHelpers.get_asset_tools()


def bake(asset_name, family, ttf):
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "Pressure", "Fonts", ttf)
    # FR_PRIVATE: visible to this process only, nothing gets installed.
    assert ctypes.windll.gdi32.AddFontResourceExW(path, 0x10, 0), "Windows could not load " + path
    if unreal.EditorAssetLibrary.does_asset_exist(DEST + "/" + asset_name):
        unreal.EditorAssetLibrary.delete_asset(DEST + "/" + asset_name)
    factory = unreal.TrueTypeFontFactory()
    options = factory.get_editor_property("import_options") or unreal.new_object(unreal.FontImportOptions, factory)
    data = options.get_editor_property("data")
    data.set_editor_property("font_name", family)
    data.set_editor_property("height", 96.0)
    data.set_editor_property("alpha_only", True)
    # Leave `chars` empty: the default set is code points 0-255 (covers x and middle dot); listing any drops the rest.
    data.set_editor_property("chars", "")
    data.set_editor_property("texture_page_width", 1024)
    data.set_editor_property("texture_page_max_height", 1024)
    data.set_editor_property("x_padding", 4)
    data.set_editor_property("y_padding", 4)
    options.set_editor_property("data", data)
    factory.set_editor_property("import_options", options)
    font = assets.create_asset(asset_name, DEST, unreal.Font, factory)
    assert font, "no font asset " + asset_name
    unreal.EditorAssetLibrary.save_loaded_asset(font, False)
    return font


solid = bake("F_PressureSolid", "PressureTech Solid", "PressureTech-Solid.ttf")
title = bake("F_PressureTitle", "PressureTech Title", "PressureTech-Title.ttf")

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for level in MAPS:
    assert levels.load_level(level), level
    count = 0
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.TextRenderActor):
            text = actor.text_render
            actor.modify()
            text.set_font(title if text.get_editor_property("world_size") >= 60 else solid)
            count += 1
    assert levels.save_current_level()
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    unreal.log("FONTS: {} signs in {}".format(count, level))
unreal.log("FONTS: done")
