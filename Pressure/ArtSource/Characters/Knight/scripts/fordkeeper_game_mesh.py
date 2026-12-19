"""
Builds a playable skeletal mesh of the hooded Fordkeeper (B.03) for Unreal, from the study file.

  blender -b --factory-startup --python Pressure/ArtSource/Characters/Knight/scripts/fordkeeper_game_mesh.py

Reads  Fordkeeper_Hood/Pressure_Fordkeeper_Hood.blend (not modified)
Writes Fordkeeper_Hood/SK_Fordkeeper.fbx (everyone else sees this), SK_Fordkeeper_FP.fbx (first person)
       and SK_Fordkeeper.blend (both)

This is a STAND-IN until the Stage 2 game mesh (MODELING_PLAN.md): the dense study pieces are reduced
automatically to about TARGET_TRIS and skinned rigidly, not retopologised.
  - Pose: the study's "Bind" frame (BIND_FRAME), which is the mannequin rest pose, shape keys included.
  - Skinning: each piece follows the bone it is parented to (weight 1). Pieces on the study's
    "sliding supports" (shoulder caps, elbows, thigh tiles, knees) split between the two bones
    either side, so they sit between them as the joint bends.
  - Only costume pieces ("B ..." visible in renders) are used; props, ground, lights and the hidden
    mannequin body are left out.
  - The skeleton is the mannequin's 88 bones unchanged, so every existing animation plays on it.
  - UVs: the study has none, so each output gets an automatic UV map (Smart UV Project). Without one,
    Unreal has no tangent basis and no textured or normal-mapped material can work. Stage 2 replaces it.
  - Cleanup: duplicate vertices are merged inside each piece (never across pieces, which would weld
    parts on different bones) and zero-area faces are dissolved.
  - Materials get Unreal-safe names (M_Fordkeeper_Block01_BlackenedSteel) instead of the study's
    "BLOCK   /   01   Blackened steel", which Unreal imported as BLOCK_______01___Blackened_steel.
"""
import math
import os
import re

import bmesh
import bpy
from mathutils import Matrix

HERE = os.path.dirname(os.path.abspath(__file__))
KNIGHT = os.path.dirname(HERE)
STUDY = os.path.join(KNIGHT, "Fordkeeper_Hood", "Pressure_Fordkeeper_Hood.blend")
OUT_DIR = os.path.join(KNIGHT, "Fordkeeper_Hood")
NAME = "SK_Fordkeeper"
BIND_FRAME = 9
TARGET_TRIS = 55000
MIN_PIECE_TRIS = 40  # small pieces (rivets, rings) keep at least this many, so they keep their shape
MAIL = ("Mail", "Links")   # ring-by-ring pieces, fused into sheets before reducing
MAIL_VOXEL_CM = 1.6        # armature space is in centimetres (the rig object is scaled 0.01)
WELD_CM = 0.001            # vertices of one piece closer than this are one vertex
UV_ANGLE_DEG = 66.0        # Smart UV Project: faces bent more than this start a new island
UV_MARGIN = 0.002          # space between islands (fraction of the 0-1 square)
# First-person version (the arms you see, and your body when you look down): without what sits around
# the camera - hood and helmet (head), neck mail (neck) and the neck wrap.
FP_DROP_BONES = ("head", "neck_01", "neck_02")
FP_DROP_PIECES = ("B   Folded neck wrap", "B   Neckband binding", "B   Woven border")

# Sliding supports in the study -> the bones they sit between, with weights.
SUPPORTS = {
    "FIT  /  cap_l":   {"clavicle_l": 0.5, "upperarm_l": 0.5},
    "FIT  /  cap_r":   {"clavicle_r": 0.5, "upperarm_r": 0.5},
    "FIT  /  elbow_l": {"upperarm_l": 0.5, "lowerarm_l": 0.5},
    "FIT  /  elbow_r": {"upperarm_r": 0.5, "lowerarm_r": 0.5},
    "FIT  /  tiles_l": {"pelvis": 0.4, "thigh_l": 0.6},
    "FIT  /  tiles_r": {"pelvis": 0.4, "thigh_r": 0.6},
    "FIT  /  knee_l":  {"thigh_l": 0.5, "calf_l": 0.5},
    "FIT  /  knee_r":  {"thigh_r": 0.5, "calf_r": 0.5},
}

# The wrist has no sliding support: the gauntlet cuff follows the hand and the vambrace the forearm, so a
# bent or turned hand (every weapon grip) swung the cuff clear of the vambrace and opened a gap. Armour on
# those two bones within this distance of the wrist joint fades from forearm to hand along the forearm
# instead, so cuff and vambrace bend together. Fingers are untouched.
WRIST_BAND_CM = 10.0
WRIST_BONES = {"lowerarm_l": "l", "hand_l": "l", "lowerarm_r": "r", "hand_r": "r"}


def wrist_frames(arm):
    """Per side: the wrist point (hand bone head) and the forearm direction, in armature space (cm)."""
    frames = {}
    for s in ("l", "r"):
        hand, fore = arm.data.bones["hand_" + s], arm.data.bones["lowerarm_" + s]
        frames[s] = (hand.head_local.copy(), (hand.head_local - fore.head_local).normalized())
    return frames


def weights_for(o, arm):
    """Bone weights for a piece: its bone parent, or the bones either side of its sliding support."""
    p = o
    while p is not None:
        if p.name in SUPPORTS:
            return SUPPORTS[p.name]
        if p.parent == arm and p.parent_type == "BONE":
            return {p.parent_bone: 1.0}
        p = p.parent
    return None


def tri_count(mesh):
    return sum(len(poly.vertices) - 2 for poly in mesh.polygons)


def unreal_material_name(name):
    """'BLOCK   /   01   Blackened steel' -> 'M_Fordkeeper_Block01_BlackenedSteel';
    'HOOD   /   River wool' -> 'M_Fordkeeper_Hood_RiverWool'."""
    parts = [p.strip() for p in name.split("/") if p.strip()]
    if len(parts) < 2:
        return "M_Fordkeeper_" + re.sub(r"[^A-Za-z0-9]", "", name.title())
    group, words = parts[0].title(), parts[1].split()
    if words and (words[0].isdigit() or (len(words[0]) == 1 and words[0].isupper())):
        group, words = group + words[0], words[1:]  # the swatch number or letter joins the group
    label = "".join(re.sub(r"[^A-Za-z0-9]", "", w)[:1].upper() + re.sub(r"[^A-Za-z0-9]", "", w)[1:] for w in words)
    return "M_Fordkeeper_" + group + ("_" + label if label else "")


def clean_piece(mesh):
    """Weld duplicate vertices and remove zero-area faces in one piece. Done per piece, never on the joined
    mesh, so parts on different bones are never welded together. Running it twice changes nothing."""
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=WELD_CM)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges[:], dist=WELD_CM)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.to_mesh(mesh)
    bm.free()


def unwrap(out):
    """Give the joined mesh one UV map (the study has none)."""
    out.data.uv_layers.new(name="UVMap")
    for o in bpy.context.scene.objects:
        o.select_set(o is out)
    bpy.context.view_layer.objects.active = out
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(UV_ANGLE_DEG), island_margin=UV_MARGIN)
    bpy.ops.object.mode_set(mode="OBJECT")


def main():
    bpy.ops.wm.open_mainfile(filepath=STUDY)
    scene = bpy.context.scene
    arm = next(o for o in scene.objects if o.type == "ARMATURE")
    scene.frame_set(BIND_FRAME)
    dg = bpy.context.evaluated_depsgraph_get()

    pieces = []
    for o in scene.objects:
        if o.type != "MESH" or not o.name.startswith("B ") or o.hide_render:
            continue
        w = weights_for(o, arm)
        if w is None:
            print("SKIP no bone:", o.name)
            continue
        ev = o.evaluated_get(dg)
        m = bpy.data.meshes.new_from_object(ev, preserve_all_data_layers=True, depsgraph=dg)
        m.transform(arm.matrix_world.inverted() @ o.matrix_world)  # into armature space at the bind pose
        if o.name.split("·")[0].strip().endswith(MAIL):
            # Mail is modelled ring by ring and cannot be decimated: fuse it into a sheet of the same shape
            # (Stage 2 bakes the rings into its texture instead).
            tmp = bpy.data.objects.new("fuse", m)
            scene.collection.objects.link(tmp)
            mod = tmp.modifiers.new("fuse", "REMESH")
            mod.mode = "VOXEL"
            mod.voxel_size = MAIL_VOXEL_CM
            dg = bpy.context.evaluated_depsgraph_get()
            sheet = bpy.data.meshes.new_from_object(tmp.evaluated_get(dg), depsgraph=dg)
            bpy.data.objects.remove(tmp)
            print("MAIL", o.name, tri_count(m), "->", tri_count(sheet))
            m = sheet
        pieces.append((o.name, m, w, [s.material for s in o.material_slots]))
    total = sum(tri_count(m) for _, m, _, _ in pieces)

    # Rename in this session only: the study file is never saved.
    renamed = {}
    for mat in {mt for _, _, _, mats in pieces for mt in mats if mt}:
        new = unreal_material_name(mat.name)
        if new in renamed.values():
            raise RuntimeError("Two study materials map to " + new)
        renamed[mat.name] = new
    for old, new in sorted(renamed.items()):
        bpy.data.materials[old].name = new
        print("MATERIAL", repr(old), "->", new)

    # One ratio for every piece, with a floor so small parts survive; solve the ratio for TARGET_TRIS.
    lo, hi = 0.0, 1.0
    for _ in range(40):
        r = (lo + hi) / 2
        t = sum(min(tri_count(m), max(MIN_PIECE_TRIS, tri_count(m) * r)) for _, m, _, _ in pieces)
        lo, hi = (r, hi) if t < TARGET_TRIS else (lo, r)
    ratio = lo
    print("STUDY pieces", len(pieces), "tris", total, "ratio", round(ratio, 4))

    # Decimate each piece once; both versions are joined from these.
    reduced = []
    for name, m, w, mats in pieces:
        t = tri_count(m)
        want = max(MIN_PIECE_TRIS, t * ratio)
        keep = min(1.0, want / max(t, 1))
        tmp = bpy.data.objects.new("tmp", m)
        scene.collection.objects.link(tmp)
        dm = None
        # The decimator often stops short of the ratio (thin shells, hard edges): measure and ask again.
        for _ in range(4):
            if dm is not None:
                bpy.data.meshes.remove(dm)
            tmp.modifiers.clear()
            if keep < 1.0:
                mod = tmp.modifiers.new("dec", "DECIMATE")
                mod.ratio = keep
                mod.use_collapse_triangulate = True
            dg = bpy.context.evaluated_depsgraph_get()
            dm = bpy.data.meshes.new_from_object(tmp.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
            if keep >= 1.0 or tri_count(dm) <= want * 1.15:
                break
            keep = max(0.002, keep * want / tri_count(dm))
        bpy.data.objects.remove(tmp)
        reduced.append((name, dm, w, mats))

    # Export the rig from the rest pose, unparented like the animation exports. The study keeps its rig
    # hidden; a hidden object cannot be selected and was left out of the export (the mesh then came in as
    # a rigid one-bone mesh), so it goes in the scene root, visible.
    if arm.animation_data:
        arm.animation_data.action = None
    for pb in arm.pose.bones:
        pb.matrix_basis = Matrix.Identity(4)
    mw = arm.matrix_world.copy()
    arm.parent = None
    arm.matrix_world = mw
    if arm.name not in scene.collection.objects:
        scene.collection.objects.link(arm)
    arm.hide_viewport = False
    arm.hide_set(False)

    outs = []
    for out_name, drop in ((NAME, ()), (NAME + "_FP", FP_DROP_BONES)):
        items = [r for r in reduced if not set(r[2]) & set(drop) and not r[0].startswith(FP_DROP_PIECES if drop else ())]
        out = join(scene, arm, out_name, items)
        export(scene, arm, out)
        outs.append(out)

    # Keep only the results in the .blend.
    for o in list(scene.objects):
        if o is not arm and o not in outs:
            bpy.data.objects.remove(o)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT_DIR, NAME + ".blend"))


def join(scene, arm, name, items):
    """One skinned mesh from reduced pieces: each piece's vertices take its bone weights."""
    mesh = bpy.data.meshes.new(name)
    out = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(out)
    out.parent = arm
    out.matrix_parent_inverse = Matrix.Identity(4)
    out.matrix_world = arm.matrix_world.copy()
    materials, groups = [], {}
    wrists = wrist_frames(arm)
    bm = bmesh.new()
    deform = bm.verts.layers.deform.verify()
    for _, dm, w, mats in items:
        clean_piece(dm)  # before the weights go on, so every vertex that survives gets them
        slot_map = []
        for mat in mats or [None]:
            if mat not in materials:
                materials.append(mat)
            slot_map.append(materials.index(mat))
        first = len(bm.verts)
        first_face = len(bm.faces)
        bm.from_mesh(dm)
        bm.verts.ensure_lookup_table()
        bm.faces.ensure_lookup_table()
        # Remap the piece's slots to this mesh's slots on the copy. The piece itself is left alone: it is
        # joined again for the first-person mesh, which has its own slot list (remapping the piece in place
        # put the second mesh's multi-material pieces on the wrong materials).
        for f in bm.faces[first_face:]:
            f.material_index = slot_map[min(f.material_index, len(slot_map) - 1)]
        side = WRIST_BONES.get(next(iter(w))) if len(w) == 1 else None
        if side:
            # Forearm or hand armour: a smooth fade across the wrist (see WRIST_BAND_CM).
            point, axis = wrists[side]
            gf = groups.setdefault("lowerarm_" + side, len(groups))
            gh = groups.setdefault("hand_" + side, len(groups))
            for v in bm.verts[first:]:
                t = min(1.0, max(0.0, ((v.co - point).dot(axis) + WRIST_BAND_CM) / (2 * WRIST_BAND_CM)))
                hand = t * t * (3 - 2 * t)
                if hand > 0.0:
                    v[deform][gh] = hand
                if hand < 1.0:
                    v[deform][gf] = 1.0 - hand
            continue
        for bone, weight in w.items():
            gi = groups.setdefault(bone, len(groups))
            for v in bm.verts[first:]:
                v[deform][gi] = weight
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.to_mesh(mesh)
    bm.free()
    for bone, _ in sorted(groups.items(), key=lambda x: x[1]):
        out.vertex_groups.new(name=bone)
    for mat in materials:
        mesh.materials.append(mat)
    unwrap(out)
    out.modifiers.new("Armature", "ARMATURE").object = arm
    print("GAME", name, "pieces", len(items), "tris", tri_count(mesh), "verts", len(mesh.vertices),
          "materials", len(materials), "bones used", len(groups), "uv maps", len(mesh.uv_layers))
    return out


def export(scene, arm, out):
    for o in list(scene.objects):
        o.select_set(o in (arm, out))
    if not (arm.select_get() and out.select_get()):
        raise RuntimeError("Could not select the rig and " + out.name + " for export")
    bpy.context.view_layer.objects.active = arm
    fbx = os.path.join(OUT_DIR, out.name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, object_types={"ARMATURE", "MESH"},
                             add_leaf_bones=False, bake_anim=False, armature_nodetype="NULL",
                             primary_bone_axis="Y", secondary_bone_axis="X", mesh_smooth_type="FACE",
                             use_armature_deform_only=False)
    print("BUILT", fbx)


def check_fbx(name):
    """Read an FBX back: it must hold the 88-bone rig and a skinned mesh, or Unreal imports a rigid mesh."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=os.path.join(OUT_DIR, name + ".fbx"), ignore_leaf_bones=False, automatic_bone_orientation=False)
    arms = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"]
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    bones = len(arms[0].data.bones) if arms else 0
    skinned = meshes and meshes[0].vertex_groups and any(m.type == "ARMATURE" for m in meshes[0].modifiers)
    uvs = len(meshes[0].data.uv_layers) if meshes else 0
    print("CHECK", name, "bones", bones, "meshes", len(meshes), "groups", len(meshes[0].vertex_groups) if meshes else 0, "uv maps", uvs)
    if bones != 88 or not skinned:
        raise RuntimeError(name + ".fbx is not a skinned 88-bone mesh")
    if uvs < 1:
        raise RuntimeError(name + ".fbx has no UV map")


main()
check_fbx(NAME)
check_fbx(NAME + "_FP")
