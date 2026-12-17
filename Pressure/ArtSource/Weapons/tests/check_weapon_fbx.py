"""Checks the exported weapon FBX files. Run inside Blender:
  blender -b --factory-startup --python Pressure/ArtSource/Weapons/tests/check_weapon_fbx.py
Exits 0 when every check passes, 1 otherwise.
"""
import os
import sys

import bpy

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
EXPECTED = [("Grapple", "SM_Grapple_L%d" % i) for i in (1, 2, 3)] + [("Yoyo", "SM_Yoyo_L%d" % i) for i in (1, 2, 3)]
MAX_TRIS = 5000
SLOTS = {"body", "trim", "glow"}


def check(item, name):
    path = os.path.join(ROOT, item, name + ".fbx")
    if not os.path.isfile(path):
        return ["{}: missing {}".format(name, path)]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=path)
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    errors = []
    if len(meshes) != 1:
        return ["{}: expected 1 mesh, found {}".format(name, len(meshes))]
    m = meshes[0]
    tris = sum(len(p.vertices) - 2 for p in m.data.polygons)
    if tris >= MAX_TRIS:
        errors.append("{}: {} tris >= {}".format(name, tris, MAX_TRIS))
    slots = {s.material.name.split(".")[0] for s in m.material_slots if s.material}
    if slots != SLOTS:
        errors.append("{}: material slots {} != {}".format(name, sorted(slots), sorted(SLOTS)))
    dims = m.dimensions
    if max(dims) < 0.05 or max(dims) > 0.6:  # metres: a wrist launcher / yoyo is 5-60 cm
        errors.append("{}: size {:.3f} m out of range".format(name, max(dims)))
    print("{}: {} tris, slots {}, size {:.3f} m".format(name, tris, sorted(slots), max(dims)))
    return errors


errors = []
for item, name in EXPECTED:
    errors += check(item, name)
for e in errors:
    print("FAIL", e)
print("RESULT", "PASS" if not errors else "FAIL")
sys.exit(1 if errors else 0)
