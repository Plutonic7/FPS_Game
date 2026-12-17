"""Blender 5.3.1. Build the AshenForgeDark arsenal, optionally -- Name Name ..."""
import json
import os
import sys
from math import cos, sin, tau, radians
from pathlib import Path

import bpy
import bmesh
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "AshenForge"
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT.parent / "Weapons"))
# The source calls main() even on import. Select no entries for that call only.
previous = os.environ.get("PRESSURE_BLOCKOUT_ONLY")
os.environ["PRESSURE_BLOCKOUT_ONLY"] = "__import_only__"
try:
    import build_weapon_blockouts as base
finally:
    if previous is None:
        del os.environ["PRESSURE_BLOCKOUT_ONLY"]
    else:
        os.environ["PRESSURE_BLOCKOUT_ONLY"] = previous

IRON, COPPER, EDGE, EMBER, RUNE, GRIP = range(6)


def finish(color, roughness, metallic, strength=0):
    return dict(base_color=color, roughness=roughness, metallic=metallic,
                emissive_color=color if strength else "#000000", emissive_strength=strength)


PALETTE = {
    "AF_Iron": finish("#393130", .43, .67),
    "AF_Copper": finish("#693F31", .34, .76),
    "AF_Edge": finish("#7D6A5B", .29, .76),
    "AF_Ember": finish("#FF3302", .25, .15, 2.45),
    "AF_Rune": finish("#FF9F18", .27, .04, 7),
    "AF_Grip": finish("#302125", .61, .06),
}


def linear(code):
    def channel(n):
        v = n / 255
        return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4
    return tuple(map(channel, bytes.fromhex(code[1:]))) + (1,)


def material(name, spec):
    mat = bpy.data.materials.new(name)
    color = linear(spec["base_color"])
    mat.diffuse_color = color
    mat.roughness, mat.metallic = spec["roughness"], spec["metallic"]
    tree = mat.node_tree
    bsdf = tree.nodes.get("Principled BSDF")
    for socket, value in [("Base Color", color), ("Metallic", mat.metallic),
                          ("Roughness", mat.roughness), ("Emission Color", linear(spec["emissive_color"])),
                          ("Emission Strength", spec["emissive_strength"])]:
        bsdf.inputs[socket].default_value = value
    if not spec["emissive_strength"]:
        def node(kind, x, y):
            n = tree.nodes.new("ShaderNode" + kind)
            n.location = x, y
            return n
        coord = node("TexCoord", -1130, 0)
        noise = node("TexNoise", -910, 0)
        noise.inputs["Scale"].default_value = 105
        noise.inputs["Detail"].default_value = 5
        tree.links.new(coord.outputs["Object"], noise.inputs["Vector"])
        ramp = node("ValToRGB", -630, 200)
        wear = .36 if name == "AF_Edge" else .65
        for e, pos, gain in zip(ramp.color_ramp.elements, (.31, .66), (1-wear, 1+wear*.44)):
            e.position = pos
            e.color = tuple(v*gain for v in color[:3]) + (1,)
        bump = node("Bump", -570, -120)
        bump.inputs["Strength"].default_value = wear*.26
        bump.inputs["Distance"].default_value = .0013
        tree.links.new(noise.outputs["Fac"], ramp.inputs[0])
        tree.links.new(ramp.outputs[0], bsdf.inputs["Base Color"])
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(bump.outputs[0], bsdf.inputs["Normal"])
    return mat


def original(name):
    return Path(base.folder_of(base.HERE, name)) / (name + ".blend")


# Overrides in source primitive order. Unlisted body/trim pieces are iron/copper.
ROLES = {
    "AssaultRifle": {1: GRIP, 4: EDGE, 6: GRIP, 16: EDGE},
    "HandCannon": {2: GRIP},
    "Shotgun": {4: GRIP},
    "SuperShotgun": {3: GRIP},
    "Nailgun": {1: EDGE, 3: GRIP, 4: EDGE},
    "RocketArm": {2: EDGE},
    "Railcannon": {4: GRIP, 5: EMBER},
    "Knives": {i*5+j: role for i in range(3) for j, role in [(2, EDGE), (3, GRIP)]},
    "KusaHandle": {0: GRIP},
    "ChainWhip": {0: GRIP},
    "FlameArm": {3: EDGE},
    "Axe": {0: GRIP},
    "Greatsword": {1: EDGE, 3: GRIP},
    "Shoto": {**{i: EDGE for i in range(1, 13, 2)}, 12: EDGE, 14: GRIP},
    "LeftHand": {0: GRIP, 2: GRIP, 4: GRIP, 5: EMBER},
    "LightningGun": {0: GRIP, 14: RUNE, **{i: EDGE for i in (17,20,23,26)}},
    "GrenadeLauncher": {0: GRIP, 23: GRIP},
    "GrenadeShell": {2: EMBER},
    "StakeGun": {0: GRIP, 2: GRIP, 9: EDGE, 20: EDGE},
    "Stake": {3: EDGE},
    "ReactorOrb": {0: GRIP, 6: EMBER, 9: RUNE},
    "ReactorCore": {0: EMBER, 3: RUNE},
    "TrickCleaver": {0: GRIP, 11: EDGE, 13: EMBER},
}
ROLES["TrickCleaverLong"] = ROLES["TrickCleaver"]


class Forging(base.Weapon):
    """Dress the source solids before join, while their roles and axes are known."""

    def __init__(self, name):
        super().__init__(name)
        self.sections = []
        self.slots = [material(k, v) for k, v in PALETTE.items()]

    def _add(self, kind, loc, size, rot, slot):
        i = len(self.parts)
        self.sections.append((kind, loc, size, rot))
        super()._add(kind, loc, size, rot, slot)
        obj = self.parts[-1]
        role = ROLES.get(self.name, {}).get(i, COPPER if slot == "trim" else IRON)
        obj.data.materials.clear()
        for m in self.slots:
            obj.data.materials.append(m)
        # Bake primitive scale in local space so chamfers stay a constant width.
        obj.data.transform(Matrix.Diagonal((*obj.scale, 1)))
        obj.scale = (1, 1, 1)
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        if kind == "poly":
            # The sickle's inner and outer arcs coincide at their final point.
            bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=1e-7)
            bm.normal_update()
        for f in bm.faces:
            f.material_index = role
            if kind == "ball" and role == EMBER:
                f.smooth = True
            if kind == "torus" and self.name.startswith(("Kusa", "ChainWhip")):
                # Hammered inner facets and two paired heat welds on each link.
                p = f.calc_center_median()
                if abs(p.x) < size[0]*(.78 if role == COPPER else .36):
                    f.material_index = EMBER if role == COPPER else COPPER
                elif f.normal.z > .8 and role == COPPER:
                    f.material_index = EDGE
        if kind in {"box", "cyl", "cyly", "cylz", "poly"}:
            width = min(.003, min(size if kind != "poly" else size[1:])*.1)
            edges = [e for e in bm.edges if e.calc_face_angle(0) > .78]
            bmesh.ops.bevel(bm, geom=edges, offset=width, segments=1, affect="EDGES",
                            clamp_overlap=True, material=EDGE if role in (IRON, COPPER) else role)
        bm.to_mesh(obj.data)
        bm.free()
        if kind == "ball" and role == EMBER and self.name.startswith("Reactor"):
            field = obj.data.attributes.new("Field", "FLOAT", "FACE")
            for v in field.data:
                v.value = 1


# The dimensions below are millimetres in the blockout's world frame.
# Each stamp has a closed back. Relief is joined into the original object.
MARKS = [
    [(-.42,.36),(-.16,.36),(0,.08),(.16,.36),(.42,.36),(.12,-.08),
     (.12,-.36),(-.12,-.36),(-.12,-.08)],
    [(.04,.37),(.38,.37),(.03,.07),(.37,.07),(-.14,-.38),(-.36,-.38),
     (-.06,-.09),(-.38,-.09)],
    [(-.41,-.36),(-.1,.36),(.1,.36),(.41,-.36),(.15,-.36),(0,.025),(-.15,-.36)],
]


class Relief:
    def __init__(self, obj):
        self.obj = obj
        self.bm = bmesh.new()
        self.bm.from_mesh(obj.data)
        self.world_to_local = obj.matrix_world.inverted() @ Matrix.Scale(.001, 4)
        self.frame = Matrix.Identity(4)

    def finish(self):
        bmesh.ops.recalc_face_normals(self.bm, faces=list(self.bm.faces))
        self.bm.to_mesh(self.obj.data)
        self.bm.free()
        self.obj.data.update()

    def solid(self, near, far, role, lip=None):
        m = self.world_to_local @ self.frame
        a, b = [[self.bm.verts.new(m @ Vector(v)) for v in ring] for ring in (near, far)]
        self.bm.faces.new(a).material_index = role
        self.bm.faces.new(b[::-1]).material_index = role
        for i in range(len(a)):
            self.bm.faces.new([a[i-1], a[i], b[i], b[i-1]]).material_index = role if lip is None else lip

    def plate(self, points, y, role, depth=1, lip=None):
        for s in (-1, 1):
            self.solid([(x, s*y, z) for x, z in points],
                       [(x, s*(y-depth), z) for x, z in points], role, lip)

    def line(self, points, y, width, role=EMBER, depth=1):
        # Offset a polyline on both sides at mitred joints.
        p = list(map(Vector, points))
        normals = [Vector((-v.y, v.x)).normalized() for v in (b-a for a,b in zip(p,p[1:]))]
        offsets = [normals[0]]
        for a,b in zip(normals, normals[1:]):
            offsets.append((a+b)/max(.45, 1+a.dot(b)))
        offsets.append(normals[-1])
        self.plate([p[i]+s*width*.5*offsets[i] for s in (1,-1)
                    for i in (range(len(p)) if s == 1 else reversed(range(len(p))))], y, role, depth)

    def pin(self, x, y, z, radius, role=COPPER, n=8, depth=2):
        self.plate([(x+radius*cos(tau*i/n), z+radius*sin(tau*i/n)) for i in range(n)],
                   y, role, depth, EDGE if role == COPPER else role)

    def seal(self, x, y, z, r):
        self.pin(x, y, z, r, COPPER, 10, r*.42)
        self.pin(x, y+.35, z, r*.82, IRON, 10)
        self.pin(x, y+.66, z, r*.68, EMBER, 8)
        self.pin(x, y+1, z, r*.54, IRON, 6)
        self.line([(x-r*.31,z+r*.2),(x,z-r*.28),(x+r*.31,z+r*.2)], y+1.3, r*.17, RUNE)

    def marks(self, x, y, z, size, count=3):
        for i in range(count):
            cx = x + (i-(count-1)*.5)*size*.74
            for scale, off, role in [(1.22,0,GRIP),(1,.28,EMBER)]:
                self.plate([(cx+u*size*.68*scale, z+v*size*scale)
                            for u,v in MARKS[(i+(count==1))%3]], y+off, role)

    def panel(self, x, y, z, w, h, count=3):
        pts = [(-.5,.14),(-.37,.5),(.38,.5),(.5,.23),(.4,-.5),(-.39,-.5)]
        for scale, off, role in [(1,0,COPPER),(.91,.48,IRON)]:
            self.plate([(x+u*w*scale,z+v*h*scale) for u,v in pts], y+off, role,
                       2 if off else max(2,h*.12), EDGE)
        for s in (-1,1):
            self.pin(x+s*w*.355, y+1, z+s*h*.18, min(w*.048,h*.087), EDGE, 6)
        self.marks(x, y+.88, z, min(h*.88, w*.79/count), count)

    def band(self, x, radius, width, role, z=0, y=0, n=16):
        def ring(u):
            return [(u, y+radius*cos(tau*i/n), z+radius*sin(tau*i/n)) for i in range(n)]
        self.solid(ring(x-width/2), ring(x+width/2), role)

    def muzzle(self, x, r, z, y=0):
        for i, (ratio, role) in enumerate([(.92,EDGE),(.81,IRON),(.65,EMBER),(.54,GRIP)]):
            self.band(x+i*.35, r*ratio, .8, role, z, y)

    def wrap(self, x, length, radius, z=0, steps=7):
        for i in range(steps):
            end = i in (0, steps-1)
            self.band(x+length*(i/(steps-1)-.5), radius*(1.07 if end else 1),
                      length/steps*(.68 if end else .43), COPPER if end else IRON, z)
        self.band(x+length*.5-length/steps*.56, radius, length/steps*.18, EMBER, z)

    def grip(self, x, y, z, width, height, angle):
        self.frame = Matrix.Translation((x,0,z)) @ Matrix.Rotation(radians(angle),4,'Y')
        for i in range(5):
            u = (i-2)*height*.16
            self.line([(-width*.42,u-3),(width*.42,u+3)], y+.8, height*.09,
                      COPPER if i in (0,4) else IRON, 2)
        self.pin(0, y+1.2, -height*.32, width*.068, EDGE, 6)
        self.frame = Matrix.Identity(4)


def projectile(d, x=0, z=0):
    d.frame = Matrix.Translation((x,0,z))
    for u in (-271,-98,102):
        d.band(u, 23, 15, IRON)
        d.band(u-5, 23.6, 3, EDGE)
    d.band(-256, 22, 5, EMBER)
    d.band(119, 22, 6, EMBER)
    d.band(165, 30.7, 9, EDGE)
    # Tip stays unlit, with independent ground facets above and below the shaft.
    for s in (-1,1):
        d.plate([(165,s*54),(322,0),(282,s*4),(174,s*39)], 7.2, EDGE, 2)
    d.line([(-241,0),(-218,7),(-126,7),(-114,0)], 22, 4, EDGE, 4)
    d.frame = Matrix.Identity(4)


def plasma(mat):
    """Hot centre and dark limb on the field faces only. Keep the seams at full strength."""
    tree = mat.node_tree
    link = tree.links.new
    field = tree.nodes.new("ShaderNodeAttribute")
    field.attribute_name = "Field"
    field.location = -610,-400
    facing = tree.nodes.new("ShaderNodeLayerWeight")
    facing.location = -880,-80
    ramp = tree.nodes.new("ShaderNodeValToRGB")
    ramp.location = -650,-80
    stops = ramp.color_ramp.elements
    stops[0].color = linear("#FF9F18")
    stops[1].color = linear("#610B05")
    stops[1].position = .49
    stops.new(.12).color = linear("#FF3302")
    link(facing.outputs["Facing"],ramp.inputs[0])
    mix = tree.nodes.new("ShaderNodeMixRGB")
    mix.location = -280,-100
    mix.inputs[1].default_value = linear(PALETTE["AF_Ember"]["base_color"])
    link(field.outputs["Fac"],mix.inputs[0])
    link(ramp.outputs[0],mix.inputs[2])
    link(mix.outputs[0],tree.nodes["Principled BSDF"].inputs["Emission Color"])


def reactor(d, x=0, z=0):
    plasma(d.obj.data.materials[EMBER])
    d.frame = Matrix.Translation((x,0,z))
    d.band(0, 133, 8, COPPER)
    d.seal(0, 141, 0, 45)
    # Three swept iris vanes, anchored at the spherical shell.
    for i in range(3):
        d.frame = Matrix.Translation((x,0,z)) @ Matrix.Rotation(tau*i/3,4,'Y')
        d.plate([(28,16),(61,-31),(96,-36),(78,-11),(63,34)], 123, IRON, 44, COPPER)
        d.line([(48,3),(67,-19),(83,-24)], 124, 5, EDGE, 2)
        d.pin(59,125,8,7,COPPER,6,4)
    d.frame = Matrix.Identity(4)


def cleaver(d, hinge):
    d.frame = Matrix.Translation((hinge,0,0))
    d.seal(0,45,0,34)
    for i in range(5):
        x = 59+i*66
        low = -98 if i%2 else -80
        d.plate([(x-8,46),(x+49,46),(x+64,-31),(x+29,low),(x+5,-45)],
                17, IRON, 3.5, COPPER)
        d.line([(x-4,46),(x+12,0),(x+8,-32),(x+30,low),(x+24,low-12)],18,6,EMBER,4)
        d.line([(x+9,-32),(x+32,-17),(x+48,7)],18.2,3.7,RUNE,2)
        d.pin(x+30,19,24,7,COPPER,6,3)
    d.line([(374,-86),(403,-41),(416,81),(355,62)],16,7,EDGE,2)
    d.frame = Matrix.Identity(4)
    d.band(76,26,6,EMBER)
    d.band(hinge-39,23,7,EMBER)
    if hinge > 300:
        d.wrap(314,246,30)
        for x in (538, 826):
            d.band(x,24,27,COPPER)
            d.band(x+18,22,7,EMBER)


def launchers(name, d):
    if name == "Stake":
        projectile(d)
    elif name == "StakeGun":
        projectile(d,405,128)
        d.panel(46,43,45,128,62)
        d.seal(-162,45,41,33)
        d.grip(-29,24,-78,50,76,19)
        d.line([(-30,138),(8,138),(24,118),(66,118)],48,6)
        for x in (207,374,536):
            d.pin(x,54,13,8,EDGE,6)
            d.pin(x,51,82,9,COPPER,6)
        for x in (237,405):
            d.line([(x,73),(x+75,73),(x+95,95),(x+108,95)],47,5,EMBER,2)
        d.band(302,40,35,COPPER,12)
    elif name == "ReactorCore":
        reactor(d)
    elif name == "ReactorOrb":
        reactor(d,298,90)
        d.grip(-43,27,-116,62,85,20)
        d.seal(108,96,96,34)
        d.line([(-80,148),(-58,169),(54,169),(64,157)],94,8,EMBER,3)
        for x in (-53,-13,27,67):
            d.line([(x-12,68),(x+12,134)],97,6,EMBER,2)
        for x in (167,429):
            d.band(x,155,15,COPPER,90)
        for z in (230,-50):
            d.line([(198,z),(226,z+9),(354,z+9),(396,z-7)],66,6,EMBER,3)
        for angle in (45,135):
            d.frame = Matrix.Translation((0,0,90)) @ Matrix.Rotation(radians(angle),4,'X')
            d.line([(447,-21),(503,21),(537,-4),(571,22),(644,-24)],162,8,EMBER,3)
            d.pin(619,163,18,10,COPPER,6,4)
        d.frame = Matrix.Identity(4)
        d.muzzle(637,86,90)
    elif name == "GrenadeShell":
        d.band(-57,43,4,EDGE)
        d.band(13,47,5,IRON)
        d.band(26,47,4,EMBER)
        d.panel(-14,43,0,49,35,1)
    elif name == "GrenadeLauncher":
        d.grip(-42,25,-97,56,102,24)
        d.panel(60,46,67,124,87)
        d.seal(-29,52,68,25)
        for angle in range(0,180,60):
            d.frame = Matrix.Translation((0,0,28)) @ Matrix.Rotation(radians(angle),4,'X')
            d.line([(162,0),(178,11),(246,11),(262,0)],121,7,EMBER,4)
        d.frame = Matrix.Identity(4)
        for x in (140,284):
            d.band(x,124,8,EDGE,28)
        d.line([(35,150),(226,150),(239,155),(301,155)],30,5)
        d.band(395,75,9,EMBER,81)
        d.muzzle(478,70,81)
        d.grip(351,27,-81,54,70,-12)
    elif name == "LightningGun":
        d.grip(-21,25,-79,54,85,16)
        d.panel(59,70,70,163,99)
        for x in (9,111):
            d.band(x,37,7,EMBER,72,-78)
        for i in range(4):
            d.band(191+38*i,87,5,EMBER,70)
        for i in range(2):
            d.frame = Matrix.Translation((0,0,70)) @ Matrix.Rotation(tau*i/4,4,'X')
            d.line([(355,-9),(377,8),(433,8)],113,6,EMBER,2)
        d.frame = Matrix.Identity(4)
        d.band(345,101,12,EDGE,70)


def firearms(name, d):
    if name == "AssaultRifle":
        d.panel(104,35.2,60,173,71)
        d.seal(-16,35,56,29)
        d.grip(-18,22.5,-66,50,79,18)
        d.line([(-235,3),(-204,44),(-141,44),(-124,70)],30,7,EMBER,2)
        for x in (130,154,179):
            d.line([(x,-27),(x+12,-83),(x+43,-150)],23.5,9,IRON,2)
        d.line([(136,-32),(151,-88),(169,-126)],24,5,EMBER,3)
        d.line([(222,82),(251,89),(375,89)],31.5,4,EMBER,2)
        d.band(512,19,19,COPPER,61)
        d.band(574,29,6,EMBER,61)
        d.muzzle(612,28,61)
        d.muzzle(122,32,150)
    elif name == "HandCannon":
        d.grip(-29,25,-68,48,75,20)
        d.panel(42,35,40,130,76)
        d.band(134,40,37,COPPER,50)
        d.band(149,41,5,EMBER,50)
        d.band(287,38,12,EDGE,50)
        d.line([(165,45),(181,60),(216,60),(231,47),(274,47)],36,5,EMBER,4)
        d.muzzle(355,40,50)
    elif name in ("Shotgun","SuperShotgun"):
        twin = name == "Shotgun"
        d.panel(107 if twin else 86, 40 if twin else 45, 30 if twin else 50,
                146, 69 if twin else 111)
        d.seal(14 if twin else -2,36 if twin else 44,32,23 if twin else 29)
        d.frame = Matrix.Translation((-120,0,20) if twin else (-140,0,30)) @ Matrix.Rotation(radians(-8),4,'Y')
        y = 26 if twin else 36
        d.plate([(-95,-40),(-95,40),(-42,40),(58,0),(-51,-24)], y, IRON, 2, EDGE)
        d.line([(-87,-24),(-34,9),(28,9),(51,23),(93,23)],y+1,7,EMBER,3)
        for x in (-76,-50):
            d.pin(x,y+2,24,6,COPPER,6,3)
        d.frame = Matrix.Identity(4)
        for s in (-1,1):
            z, y, r, end = (50,22*s,20,595) if twin else (60+s*25,0,27,550)
            for x in (221,end-65,end-18):
                d.band(x,r+1.3,21,COPPER,z,y)
                d.band(x-9,r+1.6,4,EMBER,z,y)
            d.muzzle(end,r,z,y)
        for i in range(5):
            x = (290 if twin else 254)+i*(29 if twin else 21)
            d.line([(x,-15),(x+13,14)],36 if twin else 31,10,EDGE,2)
        d.line([(277,-19),(422,-19)] if twin else [(246,-16),(353,-16)],
               37 if twin else 32,5,EMBER,3)
    elif name == "Nailgun":
        d.grip(-27,25,-68,48,76,15)
        d.panel(136,35,49,160,93)
        d.seal(12,35,50,36)
        for i in range(7):
            x = -26+i*26
            d.line([(x,114),(x+13,163)],26,13,IRON,2)
        d.line([(-26,144),(72,144),(91,124),(140,124)],27,6,EMBER,2)
        d.band(250,28,31,COPPER,60)
        d.band(271,23,6,EMBER,60)
        d.band(313,23,26,IRON,60)
    elif name == "Railcannon":
        d.grip(-69,25,-56,48,71,15)
        d.panel(58,41,51,204,101)
        d.band(0,31,9,COPPER,140)
        for i in range(5):
            x = 181+165*i
            d.line([(x,55),(x+36,65),(x+146,65)],42,7,EMBER,2)
            d.plate([(x-8,41),(x+12,41),(x+31,79),(x+10,79)],42.5,IRON,6,EDGE)
        d.band(1034,25,30,EDGE,60)
        d.muzzle(1050,21,60)
    elif name in ("FlameArm","RocketArm"):
        d.seal(0,60,0,27)
        d.panel(174,51,-4,192,69)
        for x in (59,287,317):
            d.band(x,54,14,COPPER)
        d.band(304,52,8,EMBER)
        if name == "FlameArm":
            d.frame = Matrix.Rotation(radians(-90),4,'Y')
            for x in (66,140,161):
                d.band(x,47,12,IRON,-120)
            d.band(151,46,6,EMBER,-120)
            d.frame = Matrix.Identity(4)
            d.band(337,34,31,EDGE)
            d.band(348,48,15,IRON)
            d.band(367,45,9,EDGE)
        else:
            for x in (31,219,396):
                d.band(x,62,35,IRON,90)
                d.band(x+11,62.3,6,EMBER,90)
            d.line([(60,84),(94,103),(151,103),(187,80)],61,7,IRON,5)


def kusarigama(name, d):
    if name in ("ChainWhip","KusaHandle"):
        d.wrap(78,173,27.5,steps=9)
        d.pin(-120,6,0,24,IRON,10)
        d.line([(-132,-14),(-140,0),(-132,14)],7,5,EMBER,2)
    if name in ("ChainWhip","KusaSickle","KusaHandle"):
        hx = 0 if name == "KusaSickle" else 235
        d.seal(hx,40,0,24)
        if name != "KusaHandle":
            outer, inner, crack = [], [], []
            for i in range(17):
                t = i/16
                a = radians(150*t)
                def at(r):
                    return (hx-150+r*cos(a),30+r*sin(a))
                r = 150-62*(1-t)**.8
                outer.append(at(r))
                if i < 16:
                    inner.append(at(r+(1-t)*12))
                if i < 12:
                    crack.append(at(136-(i%4)*4))
            d.plate(outer+inner[::-1],7,EDGE,1.5)
            d.line(crack,7.5,4,EMBER,2)
            for i in (1,3,5):
                a = radians(i*150/16)
                d.pin(hx-150+116*cos(a),8,30+116*sin(a),4,COPPER,6,3)
    if name in ("ChainWhip","KusaBall"):
        if name == "ChainWhip":
            ball = base.kusa_chain_points()[-1]*1000 + Vector((4,0,-60))
            d.frame = Matrix.Translation(ball)
        d.seal(0,60,0,30)
        d.pin(0,10,0,61,EDGE,16,4)
        d.pin(0,5,0,61.7,COPPER,16,6)
        d.frame = Matrix.Identity(4)


def blades(name, d):
    if name.startswith("TrickCleaver"):
        cleaver(d,206 if name == "TrickCleaver" else 976)
    elif name == "Coin":
        d.pin(0,4.5,0,37,EDGE,16,1)
        d.pin(0,4.8,0,34,COPPER,16,1)
        d.pin(0,6.2,0,24,IRON,10,1)
        d.marks(0,5.95,0,49,1)
        for i in range(12):
            a = tau*i/12
            d.pin(30*cos(a),5.2,30*sin(a),2.2,EMBER,6,1)
    elif name == "Greatsword":
        d.wrap(0,137,19)
        d.seal(-90,30,0,18)
        d.plate([(89,-14),(120,-35),(182,0),(120,35),(89,14)],14,COPPER,14)
        for s in (-1,1):
            d.line([(130,43*s),(1080,43*s)],7.6,13,EDGE,1)
        for i in range(5):
            x = 195+i*169
            d.plate([(x-26,0),(x+15,31),(x+137,31),(x+163,0),(x+126,-31),(x+10,-31)],
                    9,IRON,2.5,COPPER)
            d.line([(x,0),(x+48,0),(x+72,19),(x+89,-12),(x+112,0),(x+169,0)],10,8,EMBER,4)
        d.seal(137,16,0,23)
    elif name == "Axe":
        d.wrap(106,260,19,steps=10)
        for x in (293,476,506):
            d.band(x,22,18,COPPER)
            d.band(x+5,23,5,EMBER)
        d.seal(560,21,0,32)
        for i, (x,h) in enumerate([(570,130),(620,95),(670,60),(710,25)]):
            d.plate([(x-21,-h+5),(x-21,h-5),(x+20,h-5),(x+20,-h+5)],8,IRON,3,COPPER)
            for s in (-1,1):
                d.line([(x-22,s*(h-7)),(x+22,s*(h-7))],9,11,EDGE,4)
            if i in (1,2):
                d.line([(x-15,h-15),(x+10,13),(x-5,-15),(x+8,-h+16)],10,7,EMBER,5)
        d.pin(705,10,0,12,EMBER,6,5)
    elif name == "Knives":
        for i,angle in enumerate((-24,0,24)):
            d.frame = Matrix.Rotation(radians(angle),4,'Z')
            d.wrap(10,79,9.6,steps=5)
            d.pin(-55,3.8,0,15,IRON,10,1)
            d.pin(-55,4.2,0,8,EMBER,8,1)
            for s in (-1,1):
                d.line([(82,s*19),(168,s*19)],5,6,EDGE,2)
            d.marks(117,5,0,31,1)
            d.line([(143,0),(170,0)],5,4,EMBER,2)
            d.band(172,15,10,COPPER)
            d.frame = Matrix.Identity(4)
    elif name in ("Shoto","ShotoSheath"):
        blade = name == "Shoto"
        if blade:
            for x in (-68,-23,22):
                d.line([(x-11,-14),(x+12,14)],16,6,IRON,2)
            d.seal(70,45,0,7)
        # Follow the actual plate transforms along the bend.
        for part in d.sections:
            if part[0] != "box" or not .1 <= part[2][0] <= .11 or part[2][2] < .01:
                continue
            _,p,size,rot = part
            d.frame = Matrix.Translation(Vector(p)*1000) @ Matrix.Rotation(radians(rot[1]),4,'Y')
            if blade:
                d.line([(-50,-7),(13,-7),(25,1),(36,-7),(50,-7)],4,3.8,EMBER,1.5)
            else:
                d.line([(-49,14),(-12,14),(9,-8),(30,14),(49,14)],10.4,4,EMBER,1)
                d.pin(8,10.8,10,4,COPPER,6,1)
        d.frame = Matrix.Identity(4)
    elif name == "LeftHand":
        for i in range(4):
            x = -410+i*76
            d.plate([(x,-34),(x+66,-34),(x+88,0),(x+66,34),(x,34),(x+15,0)],
                    41,IRON,5,COPPER)
            d.line([(x+29,-31),(x+49,0),(x+29,31)],42,5,EMBER,2)
            d.pin(x+16,43,21,5,EDGE,6,3)
        d.seal(-70,48,0,19)
        for i in range(4):
            x = -46+i*23
            d.plate([(x,-34),(x+20,-34),(x+20,23),(x+6,36),(x,29)],44,IRON,3,EDGE)
            d.pin(x+10,45,-16,6,COPPER,6,2)
            d.line([(x+4,6),(x+16,12)],45,4,EMBER,2)
            d.frame = Matrix.Rotation(radians(90),4,'X')
            d.plate([(x,-36),(x+19,-36),(x+19,26),(x+10,35),(x,29)],46,IRON,4,EDGE)
            d.line([(x+4,-32),(x+4,27)],46.6,3,EDGE,2)
            d.frame = Matrix.Identity(4)


def studio(scene):
    """A procedural studio world keeps the blockout scene's object list intact."""
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 96
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.render.resolution_x = scene.render.resolution_y = 384
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.render.image_settings.file_format = "PNG"
    world = bpy.data.worlds.new("Foundry studio")
    scene.world = world
    tree = world.node_tree
    tree.nodes.clear()

    def node(t,x,y):
        n = tree.nodes.new("ShaderNode"+t)
        n.location = (x,y)
        return n

    link = tree.links.new
    coord = node("TexCoord",-1250,60)
    color = None
    for i,(direction,energy) in enumerate([
            ((-3,-5,6),(8,6.6,5)), ((5,-4,-1),(4,4.6,6)), ((1,3,4),(13,16,21))]):
        y = 450-i*350
        dot = node("VectorMath",-980,y)
        dot.operation = 'DOT_PRODUCT'
        dot.inputs[1].default_value = -Vector(direction).normalized()
        link(coord.outputs["Normal"],dot.inputs[0])
        area = node("MapRange",-740,y)
        area.inputs["From Min"].default_value = .86
        area.inputs["From Max"].default_value = .94
        link(dot.outputs["Value"],area.inputs[0])
        mix = node("MixRGB",-460+i*215,y)
        mix.inputs[1].default_value = (.32,.35,.45,1)
        if color is not None:
            link(color,mix.inputs[1])
        mix.inputs[2].default_value = (*energy,1)
        link(area.outputs[0],mix.inputs[0])
        color = mix.outputs[0]
    ray = node("LightPath",-290,680)
    bg = node("MixRGB",220,400)
    link(ray.outputs["Is Camera Ray"],bg.inputs[0])
    link(color,bg.inputs[1])
    bg.inputs[2].default_value = linear("#788397")
    env = node("Background",460,400)
    link(bg.outputs[0],env.inputs[0])
    link(env.outputs[0],node("OutputWorld",700,400).inputs[0])


def build(name):
    print("FORGING", name, flush=True)
    # Keep the saved camera and attachment frame, including nonzero legacy pivots.
    bpy.ops.wm.open_mainfile(filepath=str(original(name)), load_ui=False)
    prefs = bpy.context.preferences.filepaths
    prefs.save_version = 0
    prefs.file_preview_type = "NONE"
    scene = bpy.context.scene
    old = scene.objects[name]
    pivot = old.matrix_world.copy()
    bpy.data.meshes.remove(old.data, do_unlink=True)
    w = Forging(name)
    base.WEAPONS[name](w)
    obj = w.join()
    obj.data.transform(pivot.inverted() @ obj.matrix_world)
    obj.matrix_world = pivot
    bpy.context.view_layer.update()
    d = Relief(obj)
    d.sections = w.sections
    if name.startswith("Kusa") or name == "ChainWhip":
        kusarigama(name, d)
    else:
        launchers(name, d)
        firearms(name, d)
        blades(name, d)
    d.finish()
    for mat in list(bpy.data.materials):
        if not mat.users:
            bpy.data.materials.remove(mat)
    folder = OUT / name
    folder.mkdir(exist_ok=True)
    base.export_fbx(obj, str(folder / (name + ".fbx")))
    studio(scene)
    scene.render.filepath = "//" + name + "_preview.png"
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            space = area.spaces.active
            space.overlay.show_overlays = False
            space.shading.color_type = "MATERIAL"
            space.region_3d.view_perspective = "CAMERA"
    bpy.ops.wm.save_as_mainfile(filepath=str(folder / (name + ".blend")), relative_remap=False)
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    names = sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    unknown = set(names) - base.WEAPONS.keys()
    if unknown:
        raise ValueError(f"Unknown selection: {sorted(unknown)}")
    OUT.mkdir(exist_ok=True)
    (OUT / "palette.json").write_text(json.dumps(PALETTE, indent=2)+"\n", encoding="utf8")
    for name in names or base.WEAPONS:
        build(name)
