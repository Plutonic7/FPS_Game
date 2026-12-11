"""
Ship hub art: planet sphere + planet and star textures + the exterior hull.

  blender -b --factory-startup --python Pressure/ArtSource/Ship/build_ship_art.py

Writes SM_Planet.fbx (1 m radius UV sphere), SM_ShipHull.fbx, the cockpit pieces (SM_PilotSeat,
SM_PilotConsole, SM_InstrumentPanel, SM_CanopyRib), T_Planet.png and T_Stars.png here.
Scripts/build_ship_hub.py imports them.
"""
import math
import os

import bmesh
import bpy
import numpy as np
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))


def save_png(name, rgb):
    h, w, _ = rgb.shape
    img = bpy.data.images.new(name, w, h, alpha=True)
    rgba = np.ones((h, w, 4), np.float32)
    rgba[..., :3] = np.clip(rgb, 0, 1)
    img.pixels.foreach_set(rgba[::-1].ravel())
    img.filepath_raw = os.path.join(HERE, name + ".png")
    img.file_format = "PNG"
    img.save()


def value_noise(p, seed):
    """p: (..., 3). Smooth noise in 0..1."""
    i = np.floor(p).astype(np.int64)
    f = p - i
    f = f * f * (3 - 2 * f)

    def h(dx, dy, dz):
        n = (i[..., 0] + dx) * 374761393 + (i[..., 1] + dy) * 668265263 + (i[..., 2] + dz) * 2147483647 + seed * 1013
        n = (n ^ (n >> 13)) * 1274126177
        return ((n ^ (n >> 16)) & 0xFFFFFF) / float(0xFFFFFF)

    def lerp(a, b, t):
        return a + (b - a) * t

    x00 = lerp(h(0, 0, 0), h(1, 0, 0), f[..., 0])
    x10 = lerp(h(0, 1, 0), h(1, 1, 0), f[..., 0])
    x01 = lerp(h(0, 0, 1), h(1, 0, 1), f[..., 0])
    x11 = lerp(h(0, 1, 1), h(1, 1, 1), f[..., 0])
    return lerp(lerp(x00, x10, f[..., 1]), lerp(x01, x11, f[..., 1]), f[..., 2])


def fbm(p, seed, octaves):
    total, amp, norm = 0.0, 1.0, 0.0
    for o in range(octaves):
        total = total + amp * value_noise(p * (2 ** o), seed + o)
        norm += amp
        amp *= 0.55
    return total / norm


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return a + (np.array(b, np.float32) - a) * t[..., None]


def planet_texture(w=2048, h=1024):
    lon = (np.arange(w) + 0.5) / w * 2 * math.pi
    lat = math.pi / 2 - (np.arange(h) + 0.5) / h * math.pi
    lon, lat = np.meshgrid(lon, lat)
    p = np.stack([np.cos(lat) * np.cos(lon), np.cos(lat) * np.sin(lon), np.sin(lat)], -1)
    warp = np.stack([fbm(p * 3.0, s, 4) for s in (11, 23, 37)], -1) - 0.5
    land = fbm(p * 1.9 + warp * 1.4 + 7.3, 5, 7)
    sea = np.quantile(land, 0.55)
    detail = fbm(p * 9.0, 61, 5)

    col = np.empty((h, w, 3), np.float32)
    col[:] = (0.02, 0.09, 0.24)
    col = mix(col, (0.04, 0.27, 0.42), smooth(sea - 0.06, sea, land))             # shallows
    ground = np.empty_like(col)
    ground[:] = (0.13, 0.42, 0.12)
    ground = mix(ground, (0.05, 0.24, 0.07), smooth(0.45, 0.62, detail))           # forest
    ground = mix(ground, (0.30, 0.50, 0.16), smooth(0.55, 0.70, 1 - detail))       # meadow
    ground = mix(ground, (0.34, 0.30, 0.20), smooth(sea + 0.13, sea + 0.2, land))  # highland
    col = np.where((land > sea)[..., None], ground, col)
    col = mix(col, (0.85, 0.9, 0.95), smooth(1.12, 1.28, np.abs(lat) + (detail - 0.5) * 0.5))  # ice
    swirl = np.stack([fbm(p * 2.2, s, 4) for s in (71, 83, 97)], -1) - 0.5
    cloud = smooth(0.55, 0.78, fbm(p * np.array([3.0, 3.0, 6.0]) + swirl * 2.5, 41, 6))
    col = mix(col, (0.93, 0.95, 0.98), cloud * 0.85)
    save_png("T_Planet", col)


def star_texture(w=4096, h=2048):
    rng = np.random.default_rng(4)
    col = np.zeros((h, w, 3), np.float32)
    col[:] = (0.002, 0.003, 0.007)
    for count, size, bright in ((9000, 1, 0.35), (1500, 1, 0.8), (180, 2, 1.0)):
        ys = (np.arccos(rng.uniform(-1, 1, count)) / math.pi * (h - 3)).astype(int)  # even over the sphere
        xs = rng.integers(0, w - 3, count)
        tint = np.stack([rng.uniform(0.8, 1.0, count), rng.uniform(0.85, 1.0, count), np.ones(count)], -1)
        level = (rng.uniform(0.4, 1.0, count) * bright)[:, None]
        for dy in range(size):
            for dx in range(size):
                col[ys + dy, xs + dx] = tint * level
    save_png("T_Stars", col)


def export(obj, name):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=os.path.join(HERE, name + ".fbx"), use_selection=True,
                             object_types={"MESH"}, mesh_smooth_type="FACE", bake_anim=False)


def make_planet():
    bpy.ops.mesh.primitive_uv_sphere_add(segments=192, ring_count=96, radius=1.0)
    obj = bpy.context.object
    obj.name = "SM_Planet"
    bpy.ops.object.shade_smooth()
    export(obj, "SM_Planet")


# ---- hull. Metres, +X forward. The interior is X -16..20, Y -7..7, Z -0.4..4.4 (plus the lower deck,
# X -16..16, Y -4.5..4.5, Z -4.4..-0.4) and every face points outward, so from inside (windows
# included) the hull is invisible.

def loft(bm, sections):
    """Chamfered 8-sided cross sections (x, half width, z low, z high) joined into one closed body."""
    rings = []
    for x, w, z0, z1 in sections:
        cw, cz = w * 0.22, (z1 - z0) * 0.22
        pts = [(w - cw, z0), (w, z0 + cz), (w, z1 - cz), (w - cw, z1),
               (-w + cw, z1), (-w, z1 - cz), (-w, z0 + cz), (-w + cw, z0)]
        rings.append([bm.verts.new((x, y, z)) for y, z in pts])
    for a, b in zip(rings, rings[1:]):
        for i in range(8):
            bm.faces.new((a[i], a[(i + 1) % 8], b[(i + 1) % 8], b[i]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])


def prism(bm, outline, z0, z1):
    low = [bm.verts.new((x, y, z0)) for x, y in outline]
    high = [bm.verts.new((x, y, z1)) for x, y in outline]
    n = len(outline)
    for i in range(n):
        bm.faces.new((low[i], low[(i + 1) % n], high[(i + 1) % n], high[i]))
    bm.faces.new(list(reversed(low)))
    bm.faces.new(high)


def make_hull():
    bm = bmesh.new()
    loft(bm, [(-23, 7.0, -1.2, 5.2), (-17.5, 9.2, -5.0, 6.2), (-6, 10.0, -5.2, 6.8), (9, 9.6, -5.0, 6.6),
              (16.4, 9.1, -4.9, 6.1), (21, 8.6, -1.6, 5.6), (29, 4.6, -0.6, 3.6), (36, 0.9, 0.4, 1.6)])
    # Open the chin: the front ramp comes out through it.
    chin = [f for f in bm.faces if len(f.verts) == 4
            and sorted({round(v.co.x, 1) for v in f.verts}) == [16.4, 21.0]
            and all(v.co.z < -1.5 for v in f.verts) and min(v.co.y for v in f.verts) < 0 < max(v.co.y for v in f.verts)]
    assert len(chin) == 1, chin
    bmesh.ops.delete(bm, geom=chin, context="FACES_ONLY")
    for side in (1, -1):
        wing = [(-4, 9.0 * side), (-16, 20.0 * side), (-21, 20.0 * side), (-19, 8.5 * side)]
        prism(bm, wing, 0.2, 1.0)
        nacelle = [(x, w, z0, z1) for x, w, z0, z1 in
                   ((-26, 1.9, -0.9, 2.7), (-22, 2.4, -1.4, 3.2), (-12, 2.2, -1.2, 3.0), (-8, 0.6, 0.2, 1.6))]
        before = len(bm.verts)
        loft(bm, nacelle)
        bm.verts.ensure_lookup_table()
        for v in bm.verts[before:]:
            v.co.y += 15.0 * side
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new("SM_ShipHull")
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new("SM_ShipHull", mesh)
    bpy.context.scene.collection.objects.link(obj)
    export(obj, "SM_ShipHull")


# ---- cockpit (docs/superpowers/specs/images/cockpit-reference.png). Metres, floor at Z 0.
# Material slots: 0 metal, 1 padding / dark, 2 lit screens.

SLOTS = ("metal", "dark", "glow")


def block(bm, x0, x1, y0, y1, z0, z1, slot=0):
    pts = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    low = [bm.verts.new((x, y, z0)) for x, y in pts]
    high = [bm.verts.new((x, y, z1)) for x, y in pts]
    faces = [bm.faces.new((low[i], low[(i + 1) % 4], high[(i + 1) % 4], high[i])) for i in range(4)]
    faces += [bm.faces.new(list(reversed(low))), bm.faces.new(high)]
    for f in faces:
        f.material_index = slot


def extrude_xz(bm, profile, y0, y1, slot=0):
    """A side profile [(x, z)...] given thickness along Y."""
    a = [bm.verts.new((x, y0, z)) for x, z in profile]
    b = [bm.verts.new((x, y1, z)) for x, z in profile]
    n = len(profile)
    faces = [bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i])) for i in range(n)]
    faces += [bm.faces.new(list(reversed(a))), bm.faces.new(b)]
    for f in faces:
        f.material_index = slot


def rod(bm, start, end, radius, slot=0, sides=12):
    start, end = Vector(start), Vector(end)
    axis = (end - start).normalized()
    side = axis.orthogonal().normalized()
    other = axis.cross(side)
    rings = []
    for p in (start, end):
        rings.append([bm.verts.new(p + (side * math.cos(2 * math.pi * i / sides) + other * math.sin(2 * math.pi * i / sides)) * radius)
                      for i in range(sides)])
    a, b = rings
    faces = [bm.faces.new((a[i], a[(i + 1) % sides], b[(i + 1) % sides], b[i])) for i in range(sides)]
    faces += [bm.faces.new(list(reversed(a))), bm.faces.new(b)]
    for f in faces:
        f.material_index = slot


def finish(bm, name, bevel=0.012):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for slot in SLOTS:
        mesh.materials.append(bpy.data.materials.get(slot) or bpy.data.materials.new(slot))
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    if bevel:
        mod = obj.modifiers.new("bevel", "BEVEL")
        mod.width, mod.segments, mod.limit_method = bevel, 1, "ANGLE"
    export(obj, name)


def make_seat():
    """Tall-backed crew seat on a round pedestal, facing +X."""
    bm = bmesh.new()
    rod(bm, (0, 0, 0), (0, 0, 0.06), 0.36, 0, 24)
    rod(bm, (0, 0, 0.06), (0, 0, 0.14), 0.16, 1, 16)
    rod(bm, (0, 0, 0.14), (0, 0, 0.42), 0.08)
    for dx, dy in ((0.28, 0), (-0.28, 0), (0, 0.28), (0, -0.28)):
        rod(bm, (dx, dy, 0.06), (0, 0, 0.30), 0.025, 0, 8)
    block(bm, -0.30, 0.30, -0.31, 0.31, 0.42, 0.52)
    block(bm, -0.24, 0.31, -0.26, 0.26, 0.52, 0.59, 1)
    extrude_xz(bm, [(-0.34, 0.50), (-0.22, 0.52), (-0.30, 1.46), (-0.44, 1.46)], -0.29, 0.29)
    extrude_xz(bm, [(-0.215, 0.62), (-0.19, 0.64), (-0.26, 1.34), (-0.285, 1.34)], -0.20, 0.20, 1)
    extrude_xz(bm, [(-0.44, 1.46), (-0.28, 1.46), (-0.31, 1.68), (-0.43, 1.68)], -0.19, 0.19)
    for z0, z1, half in ((0.70, 0.86, 0.20), (0.92, 1.20, 0.14), (1.26, 1.36, 0.20)):
        block(bm, -0.47, -0.36, -half, half, z0, z1, 1)  # service panels on the back
    block(bm, -0.455, -0.43, -0.05, 0.05, 1.52, 1.60, 2)
    for side in (1, -1):
        rod(bm, (-0.34, 0.24 * side, 0.55), (-0.44, 0.24 * side, 1.40), 0.03, 1, 8)
        block(bm, -0.24, 0.22, 0.31 * side - 0.04, 0.31 * side + 0.04, 0.74, 0.80, 1)
        block(bm, -0.20, -0.12, 0.31 * side - 0.025, 0.31 * side + 0.025, 0.50, 0.74)
    finish(bm, "SM_PilotSeat")


def make_console():
    """Pilot console with two grips. The pilot sits on the -X side."""
    bm = bmesh.new()
    block(bm, 0.05, 0.55, -0.62, 0.62, 0.0, 0.10, 1)
    block(bm, 0.15, 0.50, -0.55, 0.55, 0.10, 0.72)
    extrude_xz(bm, [(-0.06, 0.72), (0.58, 0.72), (0.58, 1.16), (0.38, 1.16), (-0.06, 0.84)], -0.72, 0.72)
    extrude_xz(bm, [(0.40, 1.16), (0.62, 1.16), (0.62, 1.46), (0.50, 1.46)], -0.56, 0.56)

    def on_slope(u, lift):
        """Point on the sloped desk, u 0 (near edge) .. 1 (far), lifted off it."""
        x, z = -0.06 + 0.44 * u, 0.84 + 0.32 * u
        return x - 0.588 * lift, z + 0.809 * lift

    def plate(u0, u1, y0, y1, lift, slot):
        a, b, c, d = on_slope(u0, 0.0), on_slope(u1, 0.0), on_slope(u1, lift), on_slope(u0, lift)
        extrude_xz(bm, [a, b, c, d], y0, y1, slot)

    for y in (-0.62, -0.20, 0.22):
        plate(0.42, 0.90, y, y + 0.38, 0.018, 1)
        plate(0.47, 0.85, y + 0.04, y + 0.34, 0.026, 2)
    for i in range(14):
        y = -0.64 + i * 0.095
        plate(0.12, 0.22, y, y + 0.055, 0.035, 2 if i % 5 == 0 else 1)
        plate(0.27, 0.33, y, y + 0.055, 0.022, 1)
    for i, y in enumerate((-0.48, -0.16, 0.16)):
        extrude_xz(bm, [(0.425, 1.22), (0.455, 1.22), (0.52, 1.40), (0.49, 1.40)], y, y + 0.30, 2 if i == 1 else 1)
    for side in (1, -1):
        y = 0.34 * side
        rod(bm, (0.05, y, 0.76), (-0.26, y, 0.80), 0.04, 1)
        rod(bm, (-0.26, y - 0.10 * side, 0.80), (-0.26, y + 0.03 * side, 0.80), 0.03)
        rod(bm, (-0.26, y - 0.10 * side, 0.76), (-0.26, y - 0.10 * side, 1.00), 0.032, 1)
        rod(bm, (-0.26, y - 0.10 * side, 1.00), (-0.26, y - 0.10 * side, 1.04), 0.04)
    finish(bm, "SM_PilotConsole")


def make_panel():
    """Wall instrument panel, its face toward -X; back at X 0."""
    bm = bmesh.new()
    block(bm, -0.08, 0.0, -1.4, 1.4, 0.55, 2.45)
    rng = np.random.default_rng(9)
    for col in range(7):
        for row in range(4):
            y, z = -1.34 + col * 0.385, 0.95 + row * 0.35
            depth = float(rng.uniform(0.12, 0.2))
            block(bm, -depth, -0.08, y, y + 0.34, z, z + 0.30, int(rng.integers(0, 2)))
            kind = int(rng.integers(0, 3))
            if kind == 0:
                block(bm, -depth - 0.008, -depth, y + 0.05, y + 0.29, z + 0.07, z + 0.23, 2)
            else:
                for k in range(3):
                    knob = (y + 0.08 + k * 0.09, z + 0.10 + 0.05 * (kind - 1))
                    rod(bm, (-depth, knob[0], knob[1]), (-depth - 0.035, knob[0], knob[1]), 0.025, 1, 8)
    for z in (0.66, 0.78):
        rod(bm, (-0.15, -1.38, z), (-0.15, 1.38, z), 0.035)
        for y in (-1.0, 0.0, 1.0):
            rod(bm, (-0.15, y - 0.04, z), (-0.15, y + 0.04, z), 0.05, 1)
    finish(bm, "SM_InstrumentPanel")


def make_rib():
    """One canopy arch across the cockpit (13.8 m wide, up to the ceiling)."""
    half = [(6.9, 0.0), (6.9, 2.1), (6.55, 3.0), (5.7, 3.6), (4.2, 3.9), (2.0, 3.96), (0.0, 3.97)]
    path = half + [(-y, z) for y, z in reversed(half[:-1])]
    bm = bmesh.new()
    rings = []
    for i, (y, z) in enumerate(path):
        a, b = path[max(i - 1, 0)], path[min(i + 1, len(path) - 1)]
        tangent = Vector((0.0, b[0] - a[0], b[1] - a[1])).normalized()
        inward = Vector((1.0, 0.0, 0.0)).cross(tangent)
        if inward.dot(Vector((0.0, -y, 1.5 - z))) < 0:
            inward.negate()
        p = Vector((0.0, y, z))
        rings.append([bm.verts.new(p + Vector((dx, 0, 0)) + inward * depth)
                      for dx, depth in ((-0.11, 0.0), (-0.07, 0.16), (0.07, 0.16), (0.11, 0.0))])
    for a, b in zip(rings, rings[1:]):
        for i in range(4):
            bm.faces.new((a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i]))
    bm.faces.new(rings[0])
    bm.faces.new(list(reversed(rings[-1])))
    finish(bm, "SM_CanopyRib", bevel=0)


bpy.ops.wm.read_factory_settings(use_empty=True)
make_planet()
make_hull()
make_seat()
make_console()
make_panel()
make_rib()
planet_texture()
star_texture()
print("SHIP ART BUILT")
