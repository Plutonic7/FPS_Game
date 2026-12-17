"""
Builds PRESSURE's custom weapon models in Blender and exports them for Unreal.

  blender -b --factory-startup --python Pressure/ArtSource/Weapons/build_weapons.py

For each item and level it writes, next to this script:
  <Item>/SM_<Item>_L<n>.fbx   one mesh, material slots body / trim / glow (Unreal assigns the real materials)
  <Item>/SM_<Item>_L<n>.png   a quick render for the design notes
  <Item>/<Item>.blend         every level side by side, for hand-tweaking

Units are metres (Unreal converts to cm on import). Each mesh's origin is its attach point:
  Grapple: the wrist launcher sits on the forearm; +X runs from elbow to wrist, +Z is the back of the forearm.
  Yoyo:    the yoyo's axle centre; the axle runs along Y.
Look: grimy industrial gunmetal (body), worn safety orange (trim), and a glowing accent (glow) that
changes with level: dim amber -> teal -> hot pink. See the design notes in the vault.
"""
import math
import os

import bmesh
import bpy
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))

# Viewport/render colours only (Unreal uses its own materials per slot).
COLOURS = {
    "body": (0.09, 0.10, 0.11, 1.0),
    "trim": (0.85, 0.36, 0.08, 1.0),
    "glow": (0.10, 0.95, 0.85, 1.0),
}
GLOW_BY_LEVEL = {1: (1.0, 0.55, 0.1, 1.0), 2: (0.10, 0.95, 0.85, 1.0), 3: (1.0, 0.15, 0.6, 1.0)}


# ---------------------------------------------------------------- scene helpers

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def material(slot, level):
    name = slot
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    colour = GLOW_BY_LEVEL[level] if slot == "glow" else COLOURS[slot]
    mat.diffuse_color = colour
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = colour
        bsdf.inputs["Metallic"].default_value = 0.0 if slot == "glow" else 0.8
        bsdf.inputs["Roughness"].default_value = 0.35 if slot == "trim" else 0.5
        if slot == "glow":
            bsdf.inputs["Emission Color"].default_value = colour
            bsdf.inputs["Emission Strength"].default_value = 6.0
    return mat


class Builder:
    """Collects primitives into one bmesh, each face tagged with a material slot index."""

    SLOTS = ["body", "trim", "glow"]

    def __init__(self):
        self.bm = bmesh.new()

    def _add(self, geom_fn, slot, matrix):
        before = set(self.bm.faces)
        geom_fn(self.bm)
        new_faces = [f for f in self.bm.faces if f not in before]
        verts = {v for f in new_faces for v in f.verts}
        bmesh.ops.transform(self.bm, matrix=matrix, verts=list(verts))
        idx = self.SLOTS.index(slot)
        for f in new_faces:
            f.material_index = idx
        return new_faces

    def box(self, size, loc, slot="body", rot=Matrix()):
        sx, sy, sz = size
        m = Matrix.Translation(loc) @ rot.to_4x4() @ Matrix.Diagonal((sx, sy, sz, 1.0))
        return self._add(lambda bm: bmesh.ops.create_cube(bm, size=1.0), slot, m)

    def cylinder(self, radius, depth, loc, axis="X", slot="body", segments=24, radius2=None):
        rot = {"X": Matrix.Rotation(math.radians(90), 4, "Y"),
               "Y": Matrix.Rotation(math.radians(90), 4, "X"),
               "Z": Matrix()}[axis]
        m = Matrix.Translation(loc) @ rot
        r2 = radius if radius2 is None else radius2
        return self._add(lambda bm: bmesh.ops.create_cone(bm, cap_ends=True, segments=segments,
                                                          radius1=radius, radius2=r2, depth=depth), slot, m)

    def torus(self, major, minor, loc, axis="X", slot="trim", seg=24, ring=8):
        rot = {"X": Matrix.Rotation(math.radians(90), 4, "Y"),
               "Y": Matrix.Rotation(math.radians(90), 4, "X"),
               "Z": Matrix()}[axis]
        m = Matrix.Translation(loc) @ rot

        def make(bm):
            verts = []
            for i in range(seg):
                a = 2 * math.pi * i / seg
                row = []
                for j in range(ring):
                    b = 2 * math.pi * j / ring
                    r = major + minor * math.cos(b)
                    row.append(bm.verts.new((r * math.cos(a), r * math.sin(a), minor * math.sin(b))))
                verts.append(row)
            for i in range(seg):
                for j in range(ring):
                    bm.faces.new((verts[i][j], verts[(i + 1) % seg][j], verts[(i + 1) % seg][(j + 1) % ring], verts[i][(j + 1) % ring]))
        return self._add(make, slot, m)

    def finish(self, name, level):
        bmesh.ops.recalc_face_normals(self.bm, faces=self.bm.faces)
        me = bpy.data.meshes.new(name)
        self.bm.to_mesh(me)
        self.bm.free()
        for poly in me.polygons:
            poly.use_smooth = False
        obj = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(obj)
        for slot in self.SLOTS:
            me.materials.append(material(slot, level))
        bev = obj.modifiers.new("Bevel", "BEVEL")  # catches the light on hard edges
        bev.width = 0.0015
        bev.segments = 1
        bev.limit_method = "ANGLE"
        return obj


# ---------------------------------------------------------------- grapple launcher (left forearm)

def build_grapple(level):
    b = Builder()
    # Housing: a low armoured block on the back of the forearm, with a raised spine.
    b.box((0.15, 0.065, 0.035), Vector((0.0, 0.0, 0.0175)))
    b.box((0.12, 0.022, 0.012), Vector((-0.005, 0.0, 0.041)))
    # Two straps around the forearm (open-bottom bands, drawn as flattened rings).
    for x in (-0.05, 0.045):
        b.torus(0.042, 0.006, Vector((x, 0.0, -0.005)), axis="X", slot="trim", seg=20, ring=6)
    # Barrel and hook head pointing past the wrist.
    b.cylinder(0.014, 0.11, Vector((0.105, 0.0, 0.03)), axis="X", segments=16)
    b.torus(0.016, 0.004, Vector((0.16, 0.0, 0.03)), axis="X", slot="trim", seg=16, ring=6)
    b.cylinder(0.012, 0.02, Vector((0.172, 0.0, 0.03)), axis="X", slot="trim", segments=16, radius2=0.004)
    # Cable spool on the outer side.
    b.cylinder(0.026, 0.022, Vector((-0.01, 0.045, 0.022)), axis="Y", segments=20)
    b.torus(0.026, 0.003, Vector((-0.01, 0.034, 0.022)), axis="Y", slot="trim", seg=20, ring=6)
    b.torus(0.026, 0.003, Vector((-0.01, 0.056, 0.022)), axis="Y", slot="trim", seg=20, ring=6)
    # Status light.
    b.box((0.012, 0.012, 0.004), Vector((-0.055, 0.0, 0.037)), slot="glow")

    if level >= 2:
        # Second spool on the inner side and a light strip along the spine.
        b.cylinder(0.022, 0.02, Vector((0.02, -0.045, 0.02)), axis="Y", segments=20)
        b.torus(0.022, 0.003, Vector((0.02, -0.055, 0.02)), axis="Y", slot="trim", seg=20, ring=6)
        b.box((0.1, 0.006, 0.004), Vector((-0.005, 0.0, 0.0495)), slot="glow")
    if level >= 3:
        # Three-prong hook around the barrel tip and a glowing coil around the barrel.
        for k in range(3):
            a = 2 * math.pi * k / 3
            off = Vector((0.0, -math.sin(a), math.cos(a))) * 0.018  # Rx(a) maps +Z here, matching the tilt below
            rot = Matrix.Rotation(a, 3, "X") @ Matrix.Rotation(math.radians(-25), 3, "Y")
            b.box((0.04, 0.005, 0.008), Vector((0.19, 0.0, 0.03)) + off, slot="trim", rot=rot)
        for i in range(4):
            b.torus(0.019, 0.0035, Vector((0.075 + i * 0.017, 0.0, 0.03)), axis="X", slot="glow", seg=12, ring=5)
    return b.finish("SM_Grapple_L%d" % level, level)


# ---------------------------------------------------------------- Twin Orbit yoyo (right hand)

def build_yoyo(level):
    b = Builder()
    gap = 0.006  # string groove between the two halves
    for side in (-1, 1):
        y = side * (gap / 2 + 0.011)
        # Each half tapers from the wide outer face in to the string groove (butterfly shape).
        # create_cone puts radius1 at local -Z; rotated onto Y that end faces +Y.
        inner, outer = 0.014, 0.033
        r1, r2 = (inner, outer) if side < 0 else (outer, inner)
        b.cylinder(r1, 0.022, Vector((0.0, y, 0.0)), axis="Y", segments=32, radius2=r2)  # half
        b.torus(0.032, 0.0045, Vector((0.0, side * (gap / 2 + 0.022), 0.0)), axis="Y", seg=32, ring=8)  # outer rim
        b.cylinder(0.012, 0.004, Vector((0.0, side * (gap / 2 + 0.0235), 0.0)), axis="Y", slot="trim", segments=16)  # hub cap
        b.box((0.004, 0.003, 0.003), Vector((0.0, side * (gap / 2 + 0.026), 0.0)), slot="glow")       # hub light
    b.cylinder(0.006, gap + 0.004, Vector((0.0, 0.0, 0.0)), axis="Y", slot="trim", segments=12)   # axle

    if level >= 2:
        # Energy ring floating around the groove.
        b.torus(0.04, 0.0025, Vector((0.0, 0.0, 0.0)), axis="Y", slot="glow", seg=32, ring=6)
    if level >= 3:
        # Four orbiting blade fins on each face.
        for side in (-1, 1):
            for k in range(4):
                a = 2 * math.pi * k / 4 + (math.pi / 4 if side > 0 else 0.0)
                loc = Vector((math.cos(a) * 0.036, side * (gap / 2 + 0.017), math.sin(a) * 0.036))
                rot = Matrix.Rotation(-a, 3, "Y") @ Matrix.Rotation(math.radians(20), 3, "Z")
                b.box((0.03, 0.003, 0.01), loc, slot="trim", rot=rot)
    return b.finish("SM_Yoyo_L%d" % level, level)


# ---------------------------------------------------------------- export + render

def export_fbx(obj, path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"},
                             use_mesh_modifiers=True, mesh_smooth_type="FACE",
                             apply_scale_options="FBX_SCALE_UNITS", axis_forward="X", axis_up="Z",
                             bake_space_transform=True, add_leaf_bones=False)


def render_png(obj, path):
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.display.shading.show_cavity = True
    scene.render.resolution_x = 900
    scene.render.resolution_y = 600
    scene.render.film_transparent = False
    world = bpy.data.worlds.get("World") or bpy.data.worlds.new("World")
    scene.world = world
    world.color = (0.02, 0.025, 0.03)
    for o in [o for o in scene.objects if o.type == "CAMERA"]:
        bpy.data.objects.remove(o)
    cam_data = bpy.data.cameras.new("Cam")
    cam = bpy.data.objects.new("Cam", cam_data)
    scene.collection.objects.link(cam)
    centre = sum((obj.matrix_world @ Vector(c) for c in obj.bound_box), Vector()) / 8
    radius = max(obj.dimensions) * 1.6
    cam.location = centre + Vector((radius * 0.9, -radius * 1.4, radius * 0.8))
    direction = centre - cam.location
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    cam_data.lens = 60
    scene.camera = cam
    hidden = []
    for o in scene.objects:
        if o.type == "MESH" and o is not obj and not o.hide_render:
            o.hide_render = True
            hidden.append(o)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in hidden:
        o.hide_render = False
    bpy.data.objects.remove(cam)


def build_item(item, build_fn):
    out_dir = os.path.join(HERE, item)
    os.makedirs(out_dir, exist_ok=True)
    reset()
    objs = []
    for level in (1, 2, 3):
        # Each level gets its own copy of the glow material so its colour sticks in the .blend.
        for m in list(bpy.data.materials):
            if m.name == "glow":
                m.name = "glow_prev"
        obj = build_fn(level)
        obj.data.materials[2].name = "glow"
        export_fbx(obj, os.path.join(out_dir, obj.name + ".fbx"))
        render_png(obj, os.path.join(out_dir, obj.name + ".png"))
        obj.data.materials[2].name = "glow_L%d" % level
        objs.append(obj)
    for i, obj in enumerate(objs):  # lay the levels out side by side in the .blend
        obj.location.x = i * 0.3
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out_dir, item + ".blend"))
    print("BUILT", item, [o.name for o in objs])


build_item("Grapple", build_grapple)
build_item("Yoyo", build_yoyo)
