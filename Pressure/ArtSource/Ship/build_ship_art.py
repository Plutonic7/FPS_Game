"""
Ship hub art: planet sphere + planet and star textures + the exterior hull.

  blender -b --factory-startup --python Pressure/ArtSource/Ship/build_ship_art.py

Writes SM_Planet.fbx (1 m radius UV sphere), SM_ShipHull.fbx, T_Planet.png and T_Stars.png here.
Scripts/build_ship_hub.py imports them.
"""
import math
import os

import bmesh
import bpy
import numpy as np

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


# ---- hull. Metres, +X forward. The interior is X -16..20, Y -7..7, Z -0.4..4.4 and every face points
# outward, so from inside (windows included) the hull is invisible.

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
    loft(bm, [(-23, 7.0, -1.2, 5.2), (-17.5, 9.2, -2.0, 6.2), (-6, 10.0, -2.6, 6.8), (9, 9.6, -2.4, 6.6),
              (21, 8.6, -1.6, 5.6), (29, 4.6, -0.6, 3.6), (36, 0.9, 0.4, 1.6)])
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


bpy.ops.wm.read_factory_settings(use_empty=True)
make_planet()
make_hull()
planet_texture()
star_texture()
print("SHIP ART BUILT")
