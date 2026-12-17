"""Validate every saved scene and round-trip its actual FBX in Blender."""
import json
import sys
from pathlib import Path

import bpy

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import build_ashen_forge as forge


def bounds(obj):
    points = [obj.matrix_world @ v.co for v in obj.data.vertices]
    return [(min(axis), max(axis)) for axis in zip(*points)]


def transforms():
    return {(o.name, o.type): tuple(v for row in o.matrix_world for v in row)
            for o in bpy.context.scene.objects}


def camera():
    scene = bpy.context.scene
    c = scene.camera.data
    return (c.type, c.lens, c.sensor_width, c.sensor_height, c.shift_x, c.shift_y,
            scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage)


def check(name, palette):
    folder = forge.OUT / name
    blend, fbx, png = [folder / (name + ext) for ext in (".blend", ".fbx", "_preview.png")]
    for path in (blend, fbx, png):
        assert path.is_file() and path.stat().st_size, f"missing or empty {path}"
    with png.open("rb") as file:
        header = file.read(24)
        assert header[:8] == b"\x89PNG\r\n\x1a\n" and header[16:24] == (384).to_bytes(4,"big")*2, "bad preview"
    bpy.ops.wm.open_mainfile(filepath=str(forge.original(name)), load_ui=False)
    expected = transforms()
    source_camera = camera()
    source = bounds(bpy.context.scene.objects[name])
    bpy.ops.wm.open_mainfile(filepath=str(blend), load_ui=False)
    actual = transforms()
    assert expected.keys() == actual.keys(), f"object names/types differ {expected.keys() ^ actual.keys()}"
    for key, values in expected.items():
        assert max(abs(a-b) for a,b in zip(values,actual[key])) < 1e-6, f"changed transform {key}"
    assert source_camera == camera(), "camera changed"
    obj = bpy.context.scene.objects[name]
    assert obj.data.name == name, obj.data.name
    assert all(t.area > 1e-12 for t in obj.data.loop_triangles), "zero-area triangles"
    assert [s.name for s in obj.material_slots] == list(palette), "incorrect slot order or names"
    for s in obj.material_slots:
        m = s.material
        spec = palette[s.name]
        shader = m.node_tree.nodes.get("Principled BSDF")
        for field, value in [("Base Color",forge.linear(spec["base_color"])),
                             ("Metallic",[spec["metallic"]]),("Roughness",[spec["roughness"]]),
                             ("Emission Color",forge.linear(spec["emissive_color"])),
                             ("Emission Strength",[spec["emissive_strength"]])]:
            actual_value = shader.inputs[field].default_value
            if len(value) == 1:
                actual_value = [actual_value]
            assert max(abs(a-b) for a,b in zip(value,actual_value)) < 1e-5, (s.name,field)
    used = {obj.material_slots[f.material_index].name for f in obj.data.polygons}
    assert len(used) >= 2, "no material contrast"
    delta = []
    styled = bounds(obj)
    pivot = obj.matrix_world.translation.copy()
    for axis, (lo,hi), (start,end) in zip("XYZ", source, styled):
        change = (end-start)/(hi-lo)-1
        assert abs(change) <= .05, f"{axis} extent {change:+.2%}"
        assert max(abs(start-lo), abs(end-hi)) <= .05*(hi-lo), f"{axis} displaced"
        delta.append(change)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(fbx))
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    assert [o.name for o in meshes] == [name], f"FBX names {[o.name for o in meshes]}"
    imported = meshes[0]
    assert (imported.matrix_world.translation-pivot).length < 1e-5, "FBX pivot changed"
    for a,b in zip(styled, bounds(imported)):
        assert max(abs(x-y) for x,y in zip(a,b)) < 1e-5, "FBX world bounds changed"
    slots = {s.name for s in imported.material_slots}
    assert used <= slots <= palette.keys(), f"FBX slots {slots}"
    return " ".join(f"{axis} {v:+.2%}" for axis,v in zip("XYZ",delta))


palette = json.loads((forge.OUT / "palette.json").read_text(encoding="utf8"))
assert palette == forge.PALETTE and all(k.startswith("AF_") for k in palette)
errors = []
for name in forge.base.WEAPONS:
    try:
        print("PASS", name, check(name, palette), flush=True)
    except Exception as exc:
        errors.append(name)
        print("FAIL", name, repr(exc), flush=True)
if errors:
    raise RuntimeError(f"Failed {len(errors)} models: {errors}")
print("Verified", len(forge.base.WEAPONS), "scenes, previews and FBX round trips.")
