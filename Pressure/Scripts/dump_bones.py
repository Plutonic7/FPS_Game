import unreal
for name in ("SKM_Manny_Simple", "SKM_Quinn_Simple"):
    mesh = unreal.load_asset("/Game/Characters/Mannequins/Meshes/" + name)
    skel = mesh.get_editor_property("skeleton")
    mods = unreal.SkeletalMeshEditorSubsystem if hasattr(unreal, "SkeletalMeshEditorSubsystem") else None
    unreal.log("DUMP %s bounds=%s" % (name, mesh.get_bounds()))
    ref = skel.get_reference_pose() if hasattr(skel, "get_reference_pose") else None
    names = skel.get_editor_property("bone_tree") if False else None
    # bone names via the skeleton modifier-free route
    count = skel.get_bone_count() if hasattr(skel, "get_bone_count") else -1
    unreal.log("DUMP bones=%s" % count)
    break
