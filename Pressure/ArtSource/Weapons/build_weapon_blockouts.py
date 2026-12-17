"""
Builds a really rough, recognisable blockout of every weapon that has no Blender file yet, one .blend each.

  blender -b --factory-startup --python Pressure/ArtSource/Weapons/build_weapon_blockouts.py

Writes next to this script:
  <Name>/<Name>.blend   one object named after the weapon, made of basic shapes; two flat materials (body, trim), no image textures
  <Name>/<Name>.png     a small workbench render, just to tell them apart

Also writes <Name>/SM_<Name>_Rough.fbx, which Scripts/import_weapon_blockouts.py brings into the game as the held placeholder. Units are metres; the origin is the grip / attach point and +X is forward
(the barrel or blade points along +X, +Z is up). The Grapple has its own file (build_weapons.py). The kusarigama's parts and the Shoto's sheath and glove are in <Weapon>/Parts/.
"""
import math
import os

import bpy
from mathutils import Euler, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
COLOURS = {"body": (0.09, 0.10, 0.11, 1.0), "trim": (0.85, 0.36, 0.08, 1.0)}  # gunmetal and worn orange, as in build_weapons.py


PARENT = {"KusaHandle": "ChainWhip", "KusaSickle": "ChainWhip", "KusaBall": "ChainWhip", "KusaLink": "ChainWhip", "KusaLinkGold": "ChainWhip",
          "ShotoSheath": "Shoto", "LeftHand": "Shoto"}  # a weapon's extra parts live in <Weapon>/Parts/<Part>/


def folder_of(root, name):
    return os.path.join(root, PARENT[name], "Parts", name) if name in PARENT else os.path.join(root, name)


def material(slot):
    mat = bpy.data.materials.get(slot) or bpy.data.materials.new(slot)
    mat.diffuse_color = COLOURS[slot]
    return mat


class Weapon:
    """Collects primitive parts; join() fuses them into one object with two material slots."""

    def __init__(self, name):
        self.name = name
        self.parts = []

    def _add(self, kind, loc, size, rot, slot):
        loc = Vector(loc)
        if kind == "box":
            bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
            scale = size
        elif kind == "cyl":  # along X, length size[0], radius size[1]
            bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=1.0, depth=1.0, location=loc)
            scale = (size[1], size[1], size[0])
            rot = (rot[0], rot[1] + 90.0, rot[2])
        elif kind == "cylz":  # along Z, length size[0], radius size[1]
            bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=1.0, depth=1.0, location=loc)
            scale = (size[1], size[1], size[0])
        elif kind == "cyly":  # along Y (a disc), length size[0], radius size[1]
            bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=1.0, depth=1.0, location=loc)
            scale = (size[1], size[1], size[0])
            rot = (rot[0] + 90.0, rot[1], rot[2])
        elif kind == "cone":  # tip toward +X, length size[0], base radius size[1]
            bpy.ops.mesh.primitive_cone_add(vertices=16, radius1=1.0, radius2=0.0, depth=1.0, location=loc)
            scale = (size[1], size[1], size[0])
            rot = (rot[0], rot[1] + 90.0, rot[2])
        elif kind == "torus":  # a chain link: lies in the XY plane, major radius size[0], stretched along X by size[1]
            bpy.ops.mesh.primitive_torus_add(major_radius=1.0, minor_radius=0.2, major_segments=14, minor_segments=6, location=loc)
            scale = (size[0] * size[1], size[0], size[0])
        elif kind == "poly":  # a flat outline in the XZ plane (size[0] = [(x, z), ...]) given thickness size[1] along Y
            import bmesh
            mesh = bpy.data.meshes.new("poly")
            obj = bpy.data.objects.new("poly", mesh)
            bpy.context.collection.objects.link(obj)
            bm = bmesh.new()
            face = bm.faces.new([bm.verts.new((x, -size[1] / 2.0, z)) for x, z in size[0]])
            out = bmesh.ops.extrude_face_region(bm, geom=[face])
            for v in [g for g in out["geom"] if isinstance(g, bmesh.types.BMVert)]:
                v.co.y += size[1]
            bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
            bm.to_mesh(mesh)
            bm.free()
            for o in bpy.context.selected_objects:
                o.select_set(False)
            obj.select_set(True)
            bpy.context.view_layer.objects.active = obj
            scale = (1.0, 1.0, 1.0)
            rot = (0, 0, 0)
        elif kind == "ball":
            bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=1.0, location=loc)
            scale = size
        else:
            raise ValueError(kind)
        obj = bpy.context.active_object
        obj.scale = scale
        obj.rotation_euler = Euler([math.radians(a) for a in rot], "XYZ")
        obj.data.materials.append(material(slot))
        self.parts.append(obj)

    def box(self, loc, size, rot=(0, 0, 0), slot="body"): self._add("box", loc, size, rot, slot)
    def cyl(self, loc, length, radius, rot=(0, 0, 0), slot="body"): self._add("cyl", loc, (length, radius), rot, slot)
    def cylz(self, loc, length, radius, rot=(0, 0, 0), slot="body"): self._add("cylz", loc, (length, radius), rot, slot)
    def disc(self, loc, thickness, radius, rot=(0, 0, 0), slot="body"): self._add("cyly", loc, (thickness, radius), rot, slot)
    def cone(self, loc, length, radius, rot=(0, 0, 0), slot="body"): self._add("cone", loc, (length, radius), rot, slot)
    def link(self, loc, radius, stretch, rot=(0, 0, 0), slot="body"): self._add("torus", loc, (radius, stretch), rot, slot)
    def poly(self, points, thickness, slot="body"): self._add("poly", (0, 0, 0), (points, thickness), (0, 0, 0), slot)
    def ball(self, loc, radius, slot="body"): self._add("ball", loc, (radius, radius, radius), (0, 0, 0), slot)

    def join(self):
        bpy.ops.object.select_all(action="DESELECT")
        for obj in self.parts:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = self.parts[0]
        bpy.ops.object.join()
        obj = bpy.context.active_object
        obj.name = self.name
        obj.data.name = self.name
        # Joining keeps the first primitive's origin.
        bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
        return obj


# ---------------------------------------------------------------- the weapons (X forward, Z up, origin at the grip)

def assault_rifle(w):
    w.box((0.08, 0, 0.055), (0.26, 0.07, 0.094))  # receiver
    w.box((-0.01, 0, -0.038), (0.052, 0.045, 0.135), (0, 18, 0))
    w.box((0.06, 0, -0.023), (0.09, 0.022, 0.012))  # trigger guard
    w.box((0.044, 0, -0.002), (0.012, 0.014, 0.03), (0, -20, 0), "trim")
    w.cyl((-0.1, 0, 0.06), 0.15, 0.022)
    w.poly([(-0.25, 0.09), (-0.11, 0.09), (-0.11, 0.03), (-0.25, -0.04)], 0.058)
    w.box((-0.255, 0, 0.024), (0.022, 0.064, 0.145))
    # Swept magazine and flared floor plate
    w.box((0.144, 0, 0.004), (0.106, 0.065, 0.046))
    w.poly([(0.102, 0), (0.185, 0), (0.2, -0.08), (0.235, -0.15),
            (0.158, -0.182), (0.116, -0.096)], 0.045, "trim")
    w.box((0.197, 0, -0.166), (0.096, 0.052, 0.021), (0, -23, 0))
    w.box((0.306, 0, 0.059), (0.195, 0.061, 0.072))  # handguard
    for i in range(5):
        w.box((0.244 + i * 0.032, 0, 0.062), (0.014, 0.064, 0.035), (0, 20, 0), "trim")
    w.cyl((0.476, 0, 0.061), 0.156, 0.016)
    w.cyl((0.578, 0, 0.061), 0.068, 0.028)  # muzzle brake
    w.cyl((0.554, 0, 0.061), 0.012, 0.029, slot="trim")
    w.box((0.154, 0, 0.106), (0.336, 0.04, 0.014))  # sight rail
    w.box((0.069, 0, 0.122), (0.084, 0.047, 0.026))
    w.cyl((0.069, 0, 0.15), 0.106, 0.032)
    w.cyl((0.108, 0, 0.15), 0.013, 0.034, slot="trim")


def lightning_gun(w):
    w.box((-0.01, 0, -0.038), (0.058, 0.05, 0.14), (0, 16, 0))
    w.poly([(-0.096, 0.052), (-0.045, 0.143), (0.16, 0.143),
            (0.195, 0.01), (0.116, -0.01), (-0.05, 0.008)], 0.138)
    w.box((0.065, 0, 0.146), (0.136, 0.09, 0.028))
    # Side-mounted cell with insulated ends and a retaining strap
    w.cyl((0.06, -0.078, 0.072), 0.166, 0.035, slot="trim")
    for x in (-0.024, 0.144):
        w.cyl((x, -0.078, 0.072), 0.03, 0.045)
    w.cyl((0.06, -0.078, 0.072), 0.018, 0.04)
    w.cyl((0.246, 0, 0.07), 0.19, 0.073)
    for i in range(4):
        w.cyl((0.191 + i * 0.038, 0, 0.07), 0.018, 0.086, slot="trim")
    w.cyl((0.341, 0, 0.07), 0.042, 0.1)  # emitter collar
    w.cyl((0.382, 0, 0.07), 0.05, 0.043)
    w.ball((0.41, 0, 0.07), 0.036, "trim")
    for angle in range(0, 360, 90):  # four electrodes around the core
        y = 0.092 * math.cos(math.radians(angle))
        z = 0.07 + 0.092 * math.sin(math.radians(angle))
        w.box((0.39, y, z), (0.132, 0.04, 0.048), (angle, 0, 0))
        w.cyl((0.462, y, z), 0.026, 0.028, slot="trim")
        w.cone((0.493, y, z), 0.04, 0.022, slot="trim")


def hand_cannon(w):
    w.cyl((0.18, 0, 0.05), 0.30, 0.035)
    w.box((0.04, 0, 0.04), (0.14, 0.06, 0.09))
    w.box((-0.02, 0, -0.04), (0.05, 0.05, 0.13), (0, 20, 0))
    w.cyl((0.34, 0, 0.05), 0.03, 0.04, slot="trim")


def shotgun(w):
    for y in (-0.022, 0.022):
        w.cyl((0.32, y, 0.05), 0.55, 0.02)
    w.box((0.1, 0, 0.03), (0.2, 0.07, 0.08))
    w.box((0.35, 0, 0.0), (0.16, 0.07, 0.05), slot="trim")  # pump
    w.box((-0.12, 0, 0.02), (0.22, 0.05, 0.1), (0, -8, 0))  # stock


def super_shotgun(w):
    for z in (0.035, 0.085):
        w.cyl((0.30, 0, z), 0.50, 0.027)
    w.box((0.08, 0, 0.05), (0.2, 0.09, 0.14))
    w.box((-0.14, 0, 0.03), (0.26, 0.07, 0.13), (0, -8, 0))
    w.box((0.3, 0, 0.0), (0.12, 0.06, 0.04), slot="trim")


def nailgun(w):
    w.box((0.1, 0, 0.05), (0.26, 0.07, 0.11))
    w.cyl((0.28, 0, 0.06), 0.1, 0.02)
    w.box((0.06, 0, 0.14), (0.2, 0.05, 0.07), slot="trim")  # magazine
    w.box((-0.02, 0, -0.04), (0.05, 0.05, 0.13), (0, 15, 0))
    w.cone((0.34, 0, 0.06), 0.04, 0.012, slot="trim")


def rocket_arm(w):
    w.cyl((0.15, 0, 0), 0.35, 0.05)  # the forearm gauntlet
    w.cyl((0.22, 0, 0.09), 0.45, 0.06, slot="trim")  # the tube on top
    w.cone((0.5, 0, 0.09), 0.14, 0.06)  # the rocket's nose
    w.box((0.0, 0, 0.0), (0.06, 0.12, 0.12))


def railcannon(w):
    w.cyl((0.55, 0, 0.06), 1.0, 0.018)
    for y in (-0.035, 0.035):
        w.box((0.55, y, 0.06), (0.95, 0.012, 0.03), slot="trim")  # the rails
    w.box((0.06, 0, 0.05), (0.22, 0.08, 0.12))
    w.box((-0.06, 0, -0.03), (0.05, 0.05, 0.12), (0, 15, 0))
    w.ball((0.0, 0, 0.14), 0.03, "trim")


def knives(w):
    # Three kunai held fanned out: a leaf blade, a wrapped grip and a ring pommel each.
    for angle in (-24.0, 0.0, 24.0):
        a = math.radians(angle)

        def at(x, z=0.0):
            return (x * math.cos(a), x * math.sin(a), z)

        w.box(at(0.125), (0.09, 0.008, 0.046), (0, 0, angle))  # the wide middle of the blade
        w.box(at(0.075), (0.04, 0.007, 0.03), (0, 0, angle))  # narrowing toward the grip
        w.cone(at(0.21), 0.07, 0.016, (0, 0, angle))  # the point
        w.cyl(at(0.01), 0.1, 0.009, (0, 0, angle), "trim")  # the grip
        w.disc(at(-0.055), 0.006, 0.022, (0, 0, angle), "trim")  # the ring


def _kusa_sickle(w, hx=0.235, hz=0.0):
    """The round head and the broad crescent sickle that rises from it and hooks back; the head's centre is (hx, hz)."""
    w.ball((hx, 0, hz), 0.04)
    cx, cz, Ro, sweep = hx - 0.15, hz + 0.03, 0.15, 150.0
    outer, inner, spine_o, spine_i = [], [], [], []
    for i in range(17):
        t = i / 16.0
        a = math.radians(sweep * t)
        ri = Ro - 0.062 * (1.0 - t) ** 0.8
        outer.append((cx + Ro * math.cos(a), cz + Ro * math.sin(a)))
        inner.append((cx + ri * math.cos(a), cz + ri * math.sin(a)))
        if t < 0.8:
            spine_o.append((cx + Ro * math.cos(a), cz + Ro * math.sin(a)))
            spine_i.append((cx + (Ro - 0.008) * math.cos(a), cz + (Ro - 0.008) * math.sin(a)))
    w.poly(outer + inner[::-1], 0.012)
    w.poly(spine_o + spine_i[::-1], 0.0135, "trim")  # a thin gold line along the blade's back


def _kusa_handle(w):
    w.cyl((0.06, 0, 0), 0.34, 0.026)  # the handle
    w.cyl((-0.025, 0, 0), 0.028, 0.0295, slot="trim")  # a gold band near the pommel
    w.cyl((0.2, 0, 0), 0.03, 0.031, slot="trim")  # the gold collar under the head
    w.disc((-0.12, 0, 0), 0.01, 0.032, slot="trim")  # the pommel ring


def kusa_handle(w):
    """The handle alone, with the head: what stays in your hand while the sickle is thrown."""
    _kusa_handle(w)
    w.ball((0.235, 0, 0.0), 0.04)


def kusa_sickle(w):
    """The sickle alone, origin at its head: the piece that flies out on the chain."""
    _kusa_sickle(w, 0.0, 0.0)


def kusa_link(w):
    """One chain link, origin at its centre, long axis along X: the chain thrown with the sickle is a row of these."""
    w.link((0, 0, 0), 0.0145, 1.45)


def kusa_link_gold(w):
    """A gold chain link (every fourth link of the thrown chain)."""
    w.link((0, 0, 0), 0.0145, 1.45, slot="trim")


def kusa_ball(w):
    """The weight alone, origin at its centre: the same black ball with its gold band as on the chain, tossed in the F inspect."""
    w.ball((0, 0, 0), 0.06)
    w.disc((0, 0, 0), 0.012, 0.061, slot="trim")


# The kusarigama's chain is 30 links: 8 from the pommel to a coil, 16 in the coil (held loosely by the left hand, well forward of the right), 6 hanging to the ball.
# PressureArsenal.h (FKusaChain) repeats this layout in cm with Y mirrored; keep the two in step.
KUSA_CONNECTOR, KUSA_COIL, KUSA_HANG = 8, 16, 6
KUSA_POMMEL = Vector((-0.135, 0.0, -0.012))
KUSA_COIL_CENTRE = Vector((0.20, 0.08, -0.07))
KUSA_COIL_RADIUS, KUSA_COIL_PITCH = 0.06, 0.028


def kusa_coil_link(k):
    """Link k of the coil: a loose spiral round the X axis (the hand closes round it), drifting 4 cm along X over its 1.6 turns."""
    theta = math.pi / 2 + k * KUSA_COIL_PITCH / KUSA_COIL_RADIUS
    c = KUSA_COIL_CENTRE
    return Vector((c.x - 0.01 + 0.04 * k / (KUSA_COIL - 1), c.y + KUSA_COIL_RADIUS * math.cos(theta), c.z + KUSA_COIL_RADIUS * math.sin(theta)))


def kusa_chain_points():
    """(position, is_gold) for the 30 links, in order from the pommel."""
    first, last = kusa_coil_link(0), kusa_coil_link(KUSA_COIL - 1)
    points = [KUSA_POMMEL.lerp(first, (i + 0.5) / KUSA_CONNECTOR) for i in range(KUSA_CONNECTOR)]
    points += [kusa_coil_link(k) for k in range(KUSA_COIL)]
    points += [last + Vector((0.004 * j, 0.0, -0.026 * j)) for j in range(1, KUSA_HANG + 1)]
    return points


def chain_whip(w):
    # A kusarigama (2026-12-12, after the "Magpie kusarigama" reference): a thick black handle, a broad crescent sickle on a round head,
    # a gold pommel ring, a 30-link chain of round links (mostly coiled in the left hand, the end hanging) and a heavy round iron weight.
    # "body" = metal black, "trim" = gold accents.
    from mathutils import Quaternion
    _kusa_handle(w)
    _kusa_sickle(w)
    points = kusa_chain_points()
    for i, p in enumerate(points):
        tangent = (points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]).normalized()
        q = Vector((1.0, 0.0, 0.0)).rotation_difference(tangent) @ Quaternion((1.0, 0.0, 0.0), math.radians(90.0 if i % 2 else 0.0))
        w.link(p, 0.0145, 1.45, [math.degrees(a) for a in q.to_euler("XYZ")], slot="trim" if i % 4 == 3 else "body")
    ball = points[-1] + Vector((0.004, 0.0, -0.06))
    w.ball(ball, 0.06)  # the weight, a heavy black ball
    w.disc(ball, 0.012, 0.061, slot="trim")  # with a gold band round its middle

def flame_arm(w):
    w.cyl((0.15, 0, 0), 0.35, 0.05)  # the gauntlet
    w.cone((0.42, 0, 0), 0.14, 0.05, slot="trim")  # the nozzle (wide end flares forward)
    w.cylz((0.12, 0, 0.1), 0.14, 0.045, slot="trim")  # the fuel tank
    w.cyl((0.28, 0, 0.07), 0.2, 0.012)  # the feed pipe
    w.box((0.0, 0, 0.0), (0.06, 0.12, 0.12))


def axe(w):
    w.cyl((0.28, 0, 0), 0.7, 0.018)  # the haft
    w.box((0.56, 0, 0.0), (0.07, 0.04, 0.1), slot="trim")  # the head's back, on the haft
    for x, h in ((0.57, 0.26), (0.62, 0.19), (0.67, 0.12), (0.71, 0.05)):  # the blade, stepped into a wedge
        w.box((x, 0, 0.0), (0.05, 0.012, h))
    w.ball((-0.07, 0, 0), 0.03, "trim")


def coin(w):
    w.disc((0.0, 0, 0), 0.008, 0.04, slot="trim")
    w.disc((0.0, 0, 0), 0.012, 0.026)


def greatsword(w):
    w.box((0.62, 0, 0), (1.0, 0.014, 0.1))  # the blade
    w.cone((1.12, 0, 0), 0.1, 0.05)  # the point (read as a taper)
    w.box((0.09, 0, 0), (0.025, 0.2, 0.03), slot="trim")  # the crossguard
    w.cyl((0.0, 0, 0), 0.15, 0.018)  # the grip
    w.ball((-0.09, 0, 0), 0.03, "trim")  # the pommel


def shoto(w):
    # A katana (2026-12-12): a gently curved single-edged blade of angled segments, a square tsuba, a wrapped handle. Red edge line along the cutting edge.
    bend, x, z = 0.0, 0.07, 0.0
    for i in range(6):
        seg = 0.1
        a = math.radians(bend)
        cx, cz = x + math.cos(a) * seg * 0.5, z - math.sin(a) * seg * 0.5
        w.box((cx, 0, cz), (seg * 1.04, 0.006, 0.036 - 0.003 * i), rot=(0, bend, 0))
        w.box((cx, 0, cz - 0.016), (seg * 1.04, 0.0066, 0.005), rot=(0, bend, 0), slot="trim")  # the cutting edge
        x, z = x + math.cos(a) * seg, z - math.sin(a) * seg
        bend += 1.8
    w.cone((x + 0.025, 0, z - 0.004), 0.05, 0.02, rot=(0, bend, 0))  # the kissaki point
    w.box((0.07, 0, 0), (0.012, 0.09, 0.09), slot="trim")  # the square tsuba
    w.box((-0.03, 0, 0), (0.2, 0.03, 0.032))  # the handle
    for k in range(4):
        w.box((-0.09 + 0.045 * k, 0, 0), (0.012, 0.034, 0.036), slot="trim")  # its wrap
    w.box((-0.14, 0, 0), (0.022, 0.04, 0.04), slot="trim")  # the pommel


def shoto_sheath(w):
    # The Shoto's scabbard, in the Shoto's own frame (origin at the tsuba): a black lacquered case that follows the blade's curve segment
    # for segment, so the blade sits inside it. Gold mouth, tip cap and binding band.
    bend, x, z = 0.0, 0.07, 0.0
    for i in range(6):
        seg = 0.1
        a = math.radians(bend)
        cx, cz = x + math.cos(a) * seg * 0.5, z - math.sin(a) * seg * 0.5
        w.box((cx, 0, cz), (seg * 1.05, 0.02, 0.054), rot=(0, bend, 0))  # the case, around the blade
        if i == 0:
            w.box((cx - 0.035, 0, cz), (0.03, 0.024, 0.06), rot=(0, bend, 0), slot="trim")  # the mouth
        if i == 2:
            w.box((cx, 0, cz), (0.012, 0.024, 0.058), rot=(0, bend, 0), slot="trim")  # a binding band
        x, z = x + math.cos(a) * seg, z - math.sin(a) * seg
        bend += 1.8
    a = math.radians(bend)
    w.box((x + 0.02, 0, z - 0.004), (0.045, 0.022, 0.05), rot=(0, bend, 0), slot="trim")  # the tip cap


def left_hand(w):
    # The Shoto's drawing hand (first person): a fist at the origin gripping along X, the forearm trailing back along -X.
    w.box((0.0, 0, 0), (0.1, 0.085, 0.09))  # the fist
    w.box((0.045, 0, 0.034), (0.03, 0.09, 0.028), slot="trim")  # the knuckle plate
    w.box((0.01, 0.048, 0.03), (0.05, 0.022, 0.03))  # the thumb
    w.box((-0.07, 0, 0), (0.03, 0.095, 0.1), slot="trim")  # the cuff
    w.box((-0.25, 0, 0), (0.34, 0.075, 0.085))  # the forearm sleeve
    w.box((-0.25, 0, 0.0), (0.34, 0.078, 0.01), slot="trim")  # a red seam down it


WEAPONS = {
    "AssaultRifle": assault_rifle, "HandCannon": hand_cannon, "Shotgun": shotgun, "SuperShotgun": super_shotgun, "Nailgun": nailgun,
    "RocketArm": rocket_arm, "Railcannon": railcannon, "Knives": knives, "ChainWhip": chain_whip, "KusaHandle": kusa_handle, "KusaSickle": kusa_sickle, "KusaBall": kusa_ball, "KusaLink": kusa_link, "KusaLinkGold": kusa_link_gold, "FlameArm": flame_arm,
    "Axe": axe, "Coin": coin, "Greatsword": greatsword, "Shoto": shoto, "ShotoSheath": shoto_sheath, "LeftHand": left_hand,
    "LightningGun": lightning_gun,
}


def export_fbx(obj, path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"}, use_mesh_modifiers=True, mesh_smooth_type="FACE",
                             apply_scale_options="FBX_SCALE_UNITS", axis_forward="X", axis_up="Z", bake_space_transform=True, add_leaf_bones=False)


def render_preview(obj, path):
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = scene.render.resolution_y = 384
    scene.display.shading.color_type = "MATERIAL"
    scene.display.shading.light = "STUDIO"
    scene.world = bpy.data.worlds.new("w")
    scene.world.color = (0.5, 0.5, 0.52)
    dims = max(obj.dimensions)
    centre = Vector([sum(c) / 8.0 for c in zip(*[obj.matrix_world @ Vector(v) for v in obj.bound_box])])
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    # Show the gap between the electrodes and the core in the emitter preview.
    view = (0.85, -1.0, 0.55) if obj.name == "LightningGun" else (0.25, -1.0, 0.45)
    cam.location = centre + Vector(view).normalized() * max(0.8, dims * 2.4)
    direction = centre - cam.location
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def main():
    only = {s for s in os.environ.get("PRESSURE_BLOCKOUT_ONLY", "").split(",") if s}
    for name, build in WEAPONS.items():
        if only and name not in only:
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        COLOURS.update({'body': (0.09, 0.10, 0.11, 1.0), 'trim': (0.85, 0.36, 0.08, 1.0)} if not name.startswith(('ChainWhip', 'Kusa')) else {'body': (0.015, 0.015, 0.02, 1.0), 'trim': (0.95, 0.68, 0.12, 1.0)})
        if name == "LightningGun":
            COLOURS["trim"] = (0.15, 0.7, 1.0, 1.0)
        w = Weapon(name)
        build(w)
        obj = w.join()
        if name in ("AssaultRifle", "LightningGun"):
            bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)  # grip at world zero
        folder = folder_of(HERE, name)
        os.makedirs(folder, exist_ok=True)
        render_preview(obj, os.path.join(folder, name + ".png"))
        for image in list(bpy.data.images):  # the render leaves a "Render Result" image behind: not a texture
            bpy.data.images.remove(image)
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(folder, name + ".blend"))
        export_fbx(obj, os.path.join(folder, "SM_%s_Rough.fbx" % name))
        print("BLOCKOUT", name, "tris", sum(len(p.vertices) - 2 for p in obj.data.polygons), "dims", tuple(round(d, 3) for d in obj.dimensions))


main()
