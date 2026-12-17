# Pressure / circuit studies. Blender 5.3, no external assets.
from pathlib import Path
from math import pi, tau, sin, cos, radians
import sys
import bpy
from mathutils import Vector as V, Quaternion

ROOT = Path(__file__).resolve().parent
# armour, inlay, polished edge, recess, secondary, charge, hot, grip
SWATCHES = {
    "GildedReliquary": "364054 C69447 D7DADE 141722 227D84 28FFE4 C3FFF6 522933",
    "AshenForge":     "514644 985039 B19681 211D25 682B20 FF3302 FF9F18 39262A",
    "BloodPixel":     "EA263B FFE136 FFF0D7 202139 49466B 00ECFF CBFFFF 2A2540",
    "FleshAndIron":   "392736 DDC298 A19B9B 17121B 982031 FF153F FF8551 591121",
    "AshenForgeDark": "393130 693F31 7D6A5B 1C1920 50251D FF3302 FF9F18 302125",
}
G, A, P, F, D = SWATCHES
SIDES = (-1, 1)


def rgb(h):
    def linear(c):
        u = c/255
        return u/12.92 if u <= .04045 else ((u+.055)/1.055)**2.4
    return tuple(linear(i) for i in bytes.fromhex(h)) + (1,)


def material(key, label, h, metal, rough, emission=0, wear=0):
    m = bpy.data.materials.new(label)
    mats[key] = m
    m.diffuse_color = rgb(h)
    m.metallic, m.roughness = metal, rough

    tree = m.node_tree
    link = tree.links.new
    b = tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = rgb(h)
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = rough
    if emission:
        b.inputs["Emission Color"].default_value = rgb(h)
        b.inputs["Emission Strength"].default_value = emission
    if wear:
        def node(t, x, y):
            n = tree.nodes.new("ShaderNode"+t)
            n.location = x, y
            return n
        tex = node("TexCoord", -1070, 100)
        noise = node("TexNoise", -860, 100)
        link(tex.outputs["Object"], noise.inputs["Vector"])
        noise.inputs["Scale"].default_value = 9 if style == A else 15
        noise.inputs["Detail"].default_value = 5
        ramp = node("ValToRGB", -610, 220)
        for e, pos, mul in zip(ramp.color_ramp.elements, (.31, .66), (1-wear, 1+wear*.44)):
            e.position = pos
            e.color = tuple(v*mul for v in rgb(h)[:3])+(1,)
        link(noise.outputs[0], ramp.inputs[0])
        link(ramp.outputs[0], b.inputs["Base Color"])
        bump = node("Bump", -540, -110)
        bump.inputs["Strength"].default_value = .255*wear
        bump.inputs["Distance"].default_value = .026
        link(noise.outputs[0], bump.inputs["Height"])
        link(bump.outputs[0], b.inputs["Normal"])
    return b


def palette():
    shell, trim, edge, dark, sub, glow, hot, grip = SWATCHES[D if forged_dark else style].split()
    w = {G:.38, A:.65, F:.47, P:0}[style]
    material("shell", {G:"Blued steel", A:"Clinker", F:"Black iron", P:"Signal enamel"}[style],
             shell, .22 if style == P else .67, .43, wear=w)
    material("trim", {G:"Antique gilt", A:"Hammered copper", P:"Safety yellow", F:"Ivory"}[style],
             trim, .12 if style in (P,F) else .76, .34, wear=w)
    material("edge", "Honed", edge, .25 if style == P else .76, .29, wear=w*.56)
    if forged_dark:
        material("steel", "Bare steel", "424854", .81, .39, wear=.39)
        material("glint", "Fresh grind", "D1DAE3", .68, .27, wear=.23)
    material("dark", "Parkerized", dark, .48, .48, wear=w*.65)
    material("grip", "Binding", grip, .06, .61, wear=w)
    material("glow", "Charge", glow, .15, .25, 2.45 if style in (F,A) else 3.1)
    material("hot", "Arc", hot, .04, .27, 7)
    accent = material("sub", {F:"Tendon", G:"Relic glass", P:"Indigo", A:"Oxide"}[style],
                      sub, .18, .28 if style in (F,G) else .44, .29 if style == G else 0, w)
    if style in (G,F):
        accent.inputs["Coat Weight"].default_value = .75
        if style == G:
            accent.inputs["Transmission Weight"].default_value = .28
    # Incandescent centre, coloured limb
    core = material("core", "Plasma", glow, .09, .31, 3.2)
    tree = mats["core"].node_tree
    layer = tree.nodes.new("ShaderNodeLayerWeight")
    layer.location = -710, 40
    ramp = tree.nodes.new("ShaderNodeValToRGB")
    ramp.location = -500, 40
    ramp.color_ramp.elements[0].color = rgb(hot)
    ramp.color_ramp.elements[1].color = rgb(sub)
    ramp.color_ramp.elements.new(.32).color = rgb(glow)
    tree.links.new(layer.outputs["Facing"], ramp.inputs[0])
    tree.links.new(ramp.outputs[0], core.inputs["Emission Color"])


def attach(name, data, key=None, pos=(0,0,0)):
    ob = bpy.data.objects.new(name, data)
    group.objects.link(ob)
    ob.location = pos
    if key:
        data.materials.append(mats[key])
    return ob


def mesh(name, verts, faces, key, bevel=0, pos=(0,0,0)):
    data = bpy.data.meshes.new(name)
    data.from_pydata(verts, [], faces)
    data.update()
    ob = attach(name, data, key, pos)
    if bevel:
        mod = ob.modifiers.new("Light catch", "BEVEL")
        mod.width = bevel*(.6 if style == P else 1)
        mod.segments = 1 if style in (A,P) else 3
        mod.harden_normals = True
        ob.modifiers.new("Plate normals", "WEIGHTED_NORMAL")
    return ob


def plate(points, depth, key="shell", y=0, b=.035, name="Plate"):
    # Counterclockwise on the near (-Y) face.
    p = list(points)
    if sum(x*t-z*s for (x,z),(s,t) in zip(p,p[1:]+p[:1])) < 0:
        p.reverse()
    n = len(p)
    x0, z0 = (sum(a)/n for a in zip(*p))
    v = [(x-x0, j*depth/2, z-z0) for j in SIDES for x,z in p]
    f = [list(range(n)),list(reversed(range(n,2*n)))]
    for i in range(n):
        k = (i+1)%n
        f.append((i,i+n,k+n,k))
    return mesh(name, v, f, key, b, (x0,y,z0))


def box(x,y,z,l,d,h,key="shell",b=.035,name="Casing"):
    return plate([(x+i*l/2,z+j*h/2) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]], d,key,y,b,name)


def shaft(a,c,r,key="dark",end=None,n=None,b=.015,name="Spindle"):
    axis = V(c)-V(a)
    n = n or (8 if style == P else 24)
    end = r if end is None else end
    verts = [(s*cos(i*tau/n),s*sin(i*tau/n),z) for s,z in [(r,-axis.length/2),(end,axis.length/2)] for i in range(n)]
    faces = [list(reversed(range(n))),list(range(n,2*n))]
    faces += [(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    ob = mesh(name,verts,faces,key,b,(V(a)+V(c))/2)
    ob.rotation_euler = axis.to_track_quat('Z','Y').to_euler()
    return ob


def axle(x,z,length,r,key,y=0,n=None,b=.014):
    return shaft((x-length/2,y,z),(x+length/2,y,z),r,key,n=n,b=b)


def pin(x,y,z,r,key="trim",d=.05,n=None):
    return shaft((x,y-d/2,z),(x,y+d/2,z),r,key,n=n,b=.008,name="Boss")


def thread(points,r,key="trim",smooth=False,loop=False,name="Inlay"):
    data = bpy.data.curves.new(name,"CURVE")
    data.dimensions = "3D"
    data.bevel_depth = r
    data.bevel_resolution = 0 if style == P else 2
    data.resolution_u = 6
    data.use_fill_caps = True
    spl = data.splines.new('BEZIER' if smooth else 'POLY')
    pts = spl.bezier_points if smooth else spl.points
    pts.add(len(points)-1)
    for p,co in zip(pts,points):
        p.co = co[:3] if smooth else (*co[:3],1)
        if smooth:
            p.handle_left_type = p.handle_right_type = "AUTO"
        if len(co)>3:
            p.radius = co[3]
    spl.use_cyclic_u = loop
    return attach(name,data,key)


def line(p,y,r=.022,key="trim",smooth=False,loop=False):
    return thread([(x,y,z) for x,z in p],r,key,smooth,loop)


def hoop(x,y,z,r,t,key,side=True,n=None):
    n = n or (8 if style==P else 48)
    pts = []
    for i in range(n):
        u,v = r*cos(tau*i/n),r*sin(tau*i/n)
        pts.append((x+u,y,z+v) if side else (x,y+u,z+v))
    thread(pts,t,key,loop=True,name="Race")


def jewel(x,y,z,r,key="sub",stretch=(1,1,1)):
    n = 10 if style == P else 32
    m = n//2
    verts = [(0,0,-r)]
    for j in range(1,m):
        a = pi*j/m
        verts.extend((r*sin(a)*cos(tau*i/n),r*sin(a)*sin(tau*i/n),-r*cos(a)) for i in range(n))
    verts.append((0,0,r))
    f = []
    for i in range(n):
        k = (i+1)%n
        f.extend([(0,k+1,i+1),(len(verts)-1,len(verts)-n-1+i,len(verts)-n-1+k)])
        for j in range(m-2):
            a = 1+j*n
            f.append((a+i,a+k,a+k+n,a+i+n))
    ob = mesh("Lens",verts,f,key,pos=(x,y,z))
    ob.scale = stretch
    if style != P:
        for p in ob.data.polygons:
            p.use_smooth = True


def section(name):
    global group
    group = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(group)


def crest(x,y,z,r):
    """Rotary lock, with a distinct face for each foundry."""
    s = 1 if y>0 else -1
    pin(x,y,z,r,"dark",.12)
    y += .07*s
    hoop(x,y,z,.88*r,.082*r,"trim",n=10 if style==A else None)
    if style == G:
        pin(x,y,z,.72*r,"sub",.035)
        for i in range(8):
            a = i*pi/4
            hoop(x+.476*r*cos(a),y+s*.03,z+.476*r*sin(a),.212*r,.033*r,"trim",n=20)
        jewel(x,y+.04*s,z,r*.31,"core",(1,.56,1))
        hoop(x,y+.045*s,z,.32*r,.044*r,"trim")
    elif style == A:
        pin(x,y,z,.66*r,"glow",.032,8)
        pin(x,y+.03*s,z,.54*r,"dark",.06,6)
        if forged_dark:
            line([(x+i*r,z+j*r) for i,j in [(-.31,.22),(0,-.31),(.31,.22)]],
                 y+.07*s,.093*r,"hot")
        else:
            line([(x+i*r,y0*r+z) for i,y0 in [(-.32,.11),(0,-.27),(.32,.27),(-.32,.11)]],
                 y+.07*s,.048*r,"hot")
    elif style == P:
        pin(x,y,z,.71*r,"shell",.04,8)
        for k in (1,-1):
            box(x,y+.043*s,z,r*(1.04 if k==1 else .32),.06,r*(1.04 if k==-1 else .32),"dark",.003)
        box(x,y+.08*s,z,.53*r,.028,.53*r,"glow",.002)
    else:
        jewel(x,y,z,.73*r,"sub",(1,.54,1))
        jewel(x,y+s*.21*r,z,.49*r,"core",(1,.49,1))
        jewel(x,y+s*.43*r,z,.36*r,"dark",(.32,.22,1))
        for j in SIDES:
            line([(x+r*u,y0*r*j+z) for u,y0 in [(-1,0),(-.45,.48),(0,.57),(.5,.4),(1,0)]],
                 y+s*.28*r,r*.092,"grip",True)


def lancet(x,y,z,w,h):
    s = 1 if y>0 else -1
    p = [(x+i*w,z+j*h) for i,j in [(-.46,0),(-.46,.51),(-.37,.71),(0,1),(.37,.71),(.46,.51),(.46,0)]]
    plate(p,.038,"sub",y,.007,"Relic window")
    line(p,y+.023*s,.023,"trim",False,True)
    line([(x,z+.05*h),(x,z+.55*h)],y+.024*s,.018,"glow")
    hoop(x,y+.024*s,z+.66*h,w*.147,.018,"trim",n=16)


def horn(a,c,h,r,key="trim"):
    thread([(*a,1),(*c,.61),(*h,.024)],r,key,True,name="Spur")


def panel(x,y,z,w,h):
    """Raised ornament on planar armour."""
    s = 1 if y>0 else -1
    if style==G:
        count = max(1,round(w/(h*.66)))
        for i in range(count):
            lancet(x+w*((i+.5)/count-.5),y,z-h*.46,w/count*.86,h*.9)
        for j in SIDES:
            line([(x-w/2,z+j*h*.53),(x+w/2,z+j*h*.53)],y,.025)
    elif forged_dark:
        # Solid, mitred cuts with open counters. Keep the gutters at small sizes.
        marks = [
            [(-.42,.36),(-.16,.36),(0,.08),(.16,.36),(.42,.36),(.12,-.08),
             (.12,-.36),(-.12,-.36),(-.12,-.08)],
            [(.04,.37),(.38,.37),(.03,.07),(.37,.07),(-.14,-.38),(-.36,-.38),
             (-.06,-.09),(-.38,-.09)],
            [(-.41,-.36),(-.1,.36),(.1,.36),(.41,-.36),(.15,-.36),(0,.025),(-.15,-.36)]]
        for i, mark in enumerate(marks):
            u = x+w*(i-1)/3
            for scale,offset,key in [(1.15,0,"dark"),(1,.014,"glow")]:
                plate([(u+a*w/3*scale,z+b*min(h,w*.55)*scale) for a,b in mark],
                      .026,key,y+s*offset,.004,"Furnace mark")
    elif style==A:
        for i in range(3):
            u = x+w*(i-1)/3
            glyph = [[(-.36,.28),(.03,.11),(.31,.42),(0,.06),(-.14,-.42)],
                     [(.3,.31),(-.29,.08),(.14,-.24),(0,-.42),(0,.38)],
                     [(-.35,-.29),(.05,.34),(.29,.07),(-.25,.1)]][i]
            coords = [(u+dx*w/3,z+dz*h) for dx,dz in glyph]
            line(coords,y,.053,"dark")
            line(coords,y+s*.042,.024,"glow")
    elif style==P:
        for i in range(3):
            u = x+(i-1)*w*.29
            plate([(u+dx*w,z+dz*h) for dx,dz in [(-.18,-.38),(.01,-.38),(.18,.38),(-.01,.38)]],
                  .042,"trim" if i==2 else "edge",y,.008,"Speed stripe")
    else:
        for j in (-1,0,1):
            line([(x+w*i,y0*h+z+j*h*.21) for i,y0 in [(-.53,.12),(-.21,-.13),(.22,.06),(.54,-.06)]],
                 y,.115*h,"sub" if j else "grip",True)
        for i in range(4):
            a = x+(i-1.5)*w*.24
            horn((a-.08,y,z+.54*h),(a+.05,y+s*.14,z+.1*h),(a-.08,y+s*.08,z-.54*h),min(.12,w/14))


def crown(x,z,w,h,d):
    if style == G:
        for j in (-1,0,1):
            u = x+j*.32*w
            a = h*(.62 if j else 1)
            plate([(u-.16*w,z),(u-.075*w,z+.34*a),(u,z+a),(u+.075*w,z+.34*a),(u+.16*w,z)],
                  d,"trim",b=.016,name="Finial")
            for s in SIDES:
                pin(u,s*d/2,z+.4*a,.038,"sub")
    elif style == A:
        for i in range(3):
            u = x+w*(i-1)*.32
            a = h*(1-.19*i)
            plate([(u-w*.18,z-.05),(u-w*.3,z+a),(u+w*.09,z+a*.43),(u+w*.17,z-.05)],
                  d,"shell",b=.043,name="Slag")
            for s in SIDES:
                line([(u-.2*w,z+a*.71),(u-.11*w,z+.09),(u+.06*w,z)],d*.5*s,.021,"glow")
    elif style==P:
        box(x,0,z+h*.15,w,d,h*.4,"dark")
        box(x-w*.19,0,z+h*.47,w*.62,d,h*.29,"trim")
        box(x-w*.32,0,z+h*.73,w*.35,d,h*.26,"shell")
    else:
        for j in range(4):
            u = x+w*(j-1.5)*.24
            a = h*(1-j*.18)
            jewel(u,0,z,.15,"sub")
            horn((u,0,z),(u-.06,0,z+.55*a),(u-.44,0,z+a),min(.17,w*.139))


def grip_between(a,c,r):
    a,c = V(a),V(c)
    shaft(a,c,r,"grip")
    for i in range(11):
        p = a.lerp(c,i/10)
        v = (c-a).normalized()*(.07 if i in (0,10) else .033)
        key = "trim" if i in (0,10) else ("sub" if style==F else "dark")
        shaft(p-v,p+v,r*(1.28 if i in (0,10) else 1.07),key)


def cleaver():
    section("01 | Haft and release")
    grip_between((-3.98,0,-.39),(-1.85,0,-.04),.18)
    shaft((-1.9,0,-.05),(-.62,0,.31),.151,"edge")
    plate([(-1.91,.19),(-.9,.56),(-.45,.41),(-.68,-.08),(-1.55,-.17),(-1.9,-.3)],.38,"shell")
    for s in SIDES:
        line([(-1.74,.09),(-.97,.32),(-.67,.27)],s*.204,.039,"trim")
        line([(-1.71,-.04),(-1.1,.106)],s*.2,.021,"glow")
        pin(-1.76,.23*s,.02,.075,"edge")
    # Hooked knuckle guard doubles as the release lever.
    line([(-2.08,-.12),(-1.84,-.59),(-1.51,-.76),(-1.11,-.62),(-.8,-.18)],0,.082,
         "trim",style in (G,F))
    shaft((-4.31,0,-.445),(-4.02,0,-.395),.072,"trim",.26)
    jewel(-4.11,0,-.4,.22,"shell")
    for s in SIDES:
        pin(-4.1,.193*s,-.4,.095,"glow")
    section("02 | Folding blade")
    lower = [(-.68,-.04),(-.03,-.55),(.32,-.62),(.51,-.45),(.73,-.72),
             (1.79,-.93),(2.89,-1.01),(3.72,-.94),(4.31,-.68)]
    upper = [(4.06,.51),(3.76,1.03),(2.74,.97),(2.61,.8),(2.3,.93),
             (1,.79),(.38,.86),(-.54,.53)]
    if style==P:
        lower = [(-.68,-.04),(.12,-.69),(1.06,-.69),(1.06,-.9),(3.94,-.9),(4.27,-.57)]
        upper = [(4.27,.75),(3.4,.75),(3.4,.98),(1.14,.98),(.88,.72),(-.54,.53)]
    if style==F:
        upper = [(4.1,.05),(3.68,.71),(2.8,1),(1.93,.74),(1.35,.84),(.46,.71),(-.54,.53)]
    plate(lower+upper,.29,"shell",b=.045,name="Bill")
    for s in SIDES:
        bevel = [(x-(.18 if x>4 else 0),z+(.32 if x>.55 else .18)) for x,z in lower[1:]]
        plate(lower[1:]+bevel[::-1],.048,"edge",s*.153,.012,"Grind")
        line(bevel,.18*s,.023,"trim" if style==G else "dark")
        if style==G:
            line([(-.57,.5),(.37,.76),(1,.71),(3.63,.92),(3.95,.48),(4.12,-.3)],s*.168,.045)
            for i in range(6):
                u = .53+i*.508
                lancet(u,.178*s,-.22-.057*i,.52,.84+i*.075)
            # Scrolled return on the toe.
            line([(3.43,-.45),(3.79,-.22),(3.84,.19),(3.6,.41),(3.42,.21),(3.57,.12)],s*.18,.036,"trim",True)
            for i in range(7):
                pin(.27+.508*i,.21*s,-.31-.053*i,.04)
        elif style==A:
            for i in range(5):
                x = .14+i*.74
                z = .69+i*.043
                plate([(x,z),(x+.67,z+.035),(x+.82,-.09),(x+.4,-.31-(i%2)*.21),(x+.15,-.12)],
                      .115,"shell",s*.185,.042,"Scale")
                a = [(x+.015,z),(x+.16+(i%2)*.12,.2),(x+.11+i*.02,-.042),(x+.4,-.33-(i%2)*.21),(x+.32,[-.37,-.56,-.55,-.64,-.46][i])]
                line(a,s*.246,.032 if forged_dark else .024,"glow")
                line([a[2],(x+.34,.03+i*.013),(x+.55,.47-(i%3)*.16)],s*.248,
                     .022 if forged_dark else .014,"hot")
                pin(x+.4,.25*s,z-.18,.068,"trim",n=6)
        elif style==P:
            box(2.29,.173*s,.21,3.68,.072,.81,"dark")
            panel(1.33,.22*s,.2,1.42,.73)
            for i in range(6):
                for j in range(2):
                    if (i+j)%2:
                        box(2.44+i*.261,.229*s,.07+j*.26,.26,.04,.26,"glow",.004)
            box(2.72,.165*s,-.415,2.42,.055,.11,"trim")
        else:
            panel(1.84,s*.203,.12,3.11,1.1)
            for i in range(4):
                u = .32+i*.79
                shaft((u,s*.28,.55),(u+.51,s*.28,.64),.076,"edge")
                shaft((u+.41,s*.28,.62),(u+.83,s*.28,.7),.11,"dark")
            horn((3.16,s*.223,.52),(3.73,s*.24,.13),(3.83,s*.18,-.55),.21)
    if style==P:
        for i in range(5):
            box(1.32+i*.463,0,1.04,.31,.39,.22,"dark")
    else:
        for i in range(2 if style!=F else 3):
            crown(.86+i*1.55 if style!=F else .83+i*1.03,.68+i*.053,
                  1.44 if style!=F else 1,.43 if style==G else .57,.24)
    # Pivot origin lets the blade fold as a unit in the source file.
    pivot = attach("Fold about Y",None,pos=(-.55,0,.25))
    for ob in list(group.objects):
        if ob != pivot:
            ob.parent = pivot
            ob.location -= pivot.location
    section("03 | Ratchet")
    pin(-.55,0,.25,.57,"dark",.62)
    for s in SIDES:
        crest(-.55,.31*s,.25,.55)


def stage(scene):
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = scene.render.resolution_y = 1024
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGB"
    scene.eevee.taa_render_samples = 12
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.world = bpy.data.worlds.new("Softbox")
    scene.world.color = (.27,.31,.39)
    for name,pos,power,size,color in [
        ("Key",(-3,-5,6),1150,5,(1,.89,.74)),
        ("Fill",(5,-4,-1.4),760,4,(.8,.86,1)),
        ("Rim",(1,3,4.5),1550,4,(.66,.8,1))]:
        lamp = bpy.data.lights.new(name,"AREA")
        lamp.energy, lamp.shape, lamp.size, lamp.color = power, "DISK", size, color
        ob = attach(name,lamp,pos=pos)
        ob.rotation_euler = (-V(pos)).to_track_quat("-Z","Y").to_euler()

    # A camera-facing radial backdrop, separate from the reflection environment.
    bg = bpy.data.materials.new("Cyclorama")

    mats["bg"] = bg
    t = bg.node_tree
    coord = t.nodes.new("ShaderNodeTexCoord")
    distance = t.nodes.new("ShaderNodeVectorMath")
    distance.operation = "DISTANCE"
    distance.inputs[1].default_value = (.5,.5,0)
    ramp = t.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].color = rgb("333B4B")
    ramp.color_ramp.elements[1].position = .68
    ramp.color_ramp.elements[1].color = rgb("0C0D16")
    em = t.nodes.new("ShaderNodeEmission")
    t.links.new(coord.outputs["Window"], distance.inputs[0])
    t.links.new(distance.outputs["Value"], ramp.inputs[0])
    t.links.new(ramp.outputs[0], em.inputs[0])
    t.links.new(em.outputs[0],t.nodes.get("Material Output").inputs[0])
    for i,node in enumerate([coord,distance,ramp,em]):
        node.location = -1000+280*i,300
    mesh("Sweep",[(-40,12,-40),(40,12,-40),(40,12,40),(-40,12,40)],[(0,1,2,3)],"bg")

    g = bpy.data.node_groups.new("Halation","CompositorNodeTree")
    scene.compositor_effects.new("Halation").node_group = g
    g.interface.new_socket(name="Image",in_out="OUTPUT",socket_type="NodeSocketColor")
    src = g.nodes.new("CompositorNodeRLayers")
    glow = g.nodes.new("CompositorNodeGlare")
    for name,value in [("Type","Fog Glow"),("Threshold",1.75),("Strength",.36),("Size",.29)]:
        glow.inputs[name].default_value = value
    out = g.nodes.new("NodeGroupOutput")
    src.location, out.location = (-380,0),(320,0)
    g.links.new(src.outputs[0],glow.inputs[0])
    g.links.new(glow.outputs[0],out.inputs[0])


def frame(scene, weapon, side):
    data = bpy.data.cameras.new("Profile" if side else "Hero")
    ob = attach(data.name,data)
    direction = V((0,-1,0) if side else ((.54,-1,.44) if weapon=="TrickCleaver" else (.78,-1,.47))).normalized()
    rot = (-direction).to_track_quat("-Z","Y")
    if not side:
        rot @= Quaternion((0,0,1),radians(-41 if weapon=="TrickCleaver" else 13))
    ob.rotation_euler = rot.to_euler()
    dist = 15
    ob.location = direction*dist
    view = rot.inverted()
    coords = []
    if forged_dark and weapon == "StakeGun" and not side:
        # Keep the same crop as AshenForge after shortening the lower guide.
        x,y,z = view @ V((3.13,-.44,-.46))
        coords.append((x*dist/(dist-z), y*dist/(dist-z)))
    for obj in scene.objects:
        if obj.type not in ("MESH","CURVE") or obj.name=="Sweep":
            continue
        for p in ([v.co for v in obj.data.vertices] if obj.type=="MESH" else obj.bound_box):
            x,y,z = view @ (obj.matrix_world @ V(p))
            fac = 1 if side else dist/(dist-z)
            coords.append((x*fac,y*fac))
    u,v = zip(*coords)
    span = max(max(u)-min(u),max(v)-min(v))/(.88 if side else .865)
    if side:
        data.type = "ORTHO"
        data.ortho_scale = span
    else:
        data.lens = data.sensor_width*dist/span
    data.shift_x = (max(u)+min(u))/(2*span)
    data.shift_y = (max(v)+min(v))/(2*span)
    return ob


def build(foundry, builder):
    global style, mats, forged_dark
    forged_dark = foundry == D
    style, mats = A if forged_dark else foundry, {}
    weapon = {"cleaver":"TrickCleaver", "stake":"StakeGun", "orb":"ReactorOrb"}[builder.__name__]
    print(f"Building {foundry}/{weapon}",flush=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    palette()
    builder()
    bpy.context.view_layer.update()
    section("Studio")
    stage(scene)
    hero, profile = [frame(scene,weapon,side) for side in (False,True)]
    scene.camera = hero
    folder = ROOT/foundry
    folder.mkdir(exist_ok=True)
    scene.render.filepath = "//"+weapon+".png"
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            space = area.spaces.active
            space.overlay.show_overlays = False
            space.shading.color_type = "MATERIAL"
            space.region_3d.view_perspective = "CAMERA"
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/(weapon+".blend")),relative_remap=False)
    for cam,suffix in [(hero,""),(profile,"_side")]:
        scene.camera = cam
        scene.render.filepath = str(folder/(weapon+suffix+".png"))
        bpy.ops.render.render(write_still=True)


def trigger(x,z):
    # The same control cluster gives both launchers a scale cue.
    plate([(x-.46,z+.2),(x+.4,z+.2),(x+.22,z-.31),(x-.02,z-1.24),
           (x-.61,z-1.24),(x-.43,z-.41)],.48,"dark",b=.067,name="Grip frame")
    grip_between((x-.13,0,z-.33),(x-.38,0,z-1.35),.276)
    line([(x-.03,z-1.12),(x+.4,z-1.07),(x+.7,z-.71),(x+.72,z-.08)],0,.068,"shell" if style==P else "edge")
    line([(x+.43,z-.06),(x+.34,z-.38),(x+.47,z-.6)],0,.064,"trim",style!=P)
    for s in SIDES:
        pin(x,s*.26,z-.18,.11,"edge")
        pin(x,s*.294,z-.18,.055,"dark",n=6)


def hydraulics(x1,x2,y,z,r):
    t = (x1+x2)/2
    axle(t,z,x2-x1,r*.59,"edge",y)
    axle((t+x1)/2,z,t-x1,r,"dark",y)
    for u in (x1+.08,t-.08,x2-.06):
        axle(u,z,.129,r*1.17,"trim",y)
    axle(t-.24,z,.06,r*1.02,"glow",y)


def stake():
    section("01 | Recoil stock")
    trigger(-1.34,-.2)
    # Skeletal butt, canted cheek rest and return spring.
    plate([(-4.22,-.83),(-4.22,.42),(-3.65,.81),(-2.18,.64),(-1.42,.38),
           (-1.61,-.02),(-3.12,.14),(-3.95,-.81)],.64,"shell",b=.067,name="Cheek rest")
    box(-4.2,0,-.22,.23,.8,1.49,"dark",.073)
    for s in SIDES:
        line([(-3.99,-.68),(-2.38,-.26),(-1.72,-.16)],s*.22,.085,"trim")
        line([(-4.04,.17),(-3.57,.65),(-2.14,.46)],s*.331,.034,"trim")
        for i in range(4):
            x = -3.54+i*.24
            line([(x,.24),(x+.12,.48-i*.028)],s*.328,.059,"dark")
        pin(-3.96,.34*s,-.2,.103)
    if style == P:
        box(-3.26,0,.81,1.26,.72,.24,"dark")
        box(-3.59,0,.981,.62,.69,.154,"trim")
        box(-4.19,0,-.78,.36,.91,.37,"edge")
    elif style == A:
        crown(-3.13,.68,1.01,.38,.49)
        for s in SIDES:
            line([(-4.04,-.39),(-3.9,.09),(-3.56,.12),(-3.35,.36),(-3.09,.11)],
                 s*.324,.022,"glow")
    elif style == F:
        for s in SIDES:
            horn((-4.05,s*.29,-.14),(-3.92,s*.32,.6),(-2.41,s*.31,.89),.15)
            thread([(-3.91,s*.19,-.47),(-3.28,s*.23,-.17),(-2.41,s*.23,.08),
                    (-1.57,s*.31,.44)],.079,"sub",True)
    else:
        for s in SIDES:
            line([(-4.16,.32),(-3.52,.89),(-2.89,.94),(-2.6,.8),(-2.83,.69)],
                 .22*s,.044,"trim",True)
    section("02 | Impact engine")
    plate([(-2.05,.17),(-1.82,.78),(-1.27,1),(.66,.95),(1.2,.64),
           (1.23,.01),(.77,-.42),(-1.62,-.42)],.94,"dark",b=.079,name="Receiver")
    box(-.08,0,.97,2.14,.62,.18,"trim")
    crown(-.38,1.05,1.34,.51,.42)
    axle(-1.65,.8,1.26,.23,"dark")
    axle(-2.17,.8,.13,.269,"trim")
    for s in SIDES:
        plate([(-1.28,.64),(-1.1,.83),(.58,.83),(.98,.5),(.72,-.2),
               (-1.07,-.2)],.128,"shell",s*.5,.054,"Mantle")
        panel(-.13,.58*s,.33,1.46,.86)
        crest(-1.42,.529*s,.31,.57)
        for x,z in [(.69,.53),(.66,-.065),(-.78,-.08)]:
            pin(x,.589*s,z,.062,"edge",n=6)
        # A return line runs beneath the receiver.
        line([(-1.16,-.07),(-.88,-.35),(.6,-.35),(1.06,-.05)],s*.49,.042,"trim")
    section("03 | Feed and guides")
    plate([(-.2,-.26),(.46,-.26),(.75,-1.35),(.53,-1.57),(-.07,-1.57)],
          .63,"shell",b=.064,name="Cassette")
    box(.31,0,-1.49,.93,.73,.21,"dark")
    for s in SIDES:
        for i in range(3):
            x = -.053+i*.17
            line([(x,-.52),(x+.14,-1.28)],s*.316,.043,"glow" if i==0 else "dark")
        hydraulics(.78,2.23,.42*s,.31,.144)
        box(1.6,s*.31,-.13,1.91,.204,.22,"shell")
        line([(1.04,-.13),(2.27,-.13)],s*.416,.026,"glow")
    axle(1.57,.39,1.91,.309,"dark")
    for i in range(8):
        axle(.95+i*.153,.39,.067,.342,"trim" if i in (0,7) else "shell")
    for x,w,r,k in [(2.23,.19,.543,"trim"),(2.45,.31,.509,"shell"),(2.62,.11,.424,"dark")]:
        axle(x,.39,w,r,k,n=8 if style in (P,A) else 16)
    hoop(2.681,0,.39,.331,.031,"glow",False)
    if style == G:
        for s in SIDES:
            horn((2.26,s*.27,.71),(2.37,s*.24,1.01),(2.95,s*.22,1.2),.126)
            horn((2.25,s*.26,-.02),(2.46,s*.25,-.31),(2.98,s*.21,-.39),.121)
    elif style == A:
        crown(1.54,.64,1.07,.49,.26)
        for s in SIDES:
            toe = (2.76,-.38) if forged_dark else (3.13,-.46)
            plate([(2.12,.27),(2.5,.19),toe,(2.39,-.26)],.16,"trim",s*.36)
    elif style == P:
        box(1.75,0,.804,1.63,.55,.22,"shell")
        for i in range(3):
            box(1.39+i*.34,0,.95,.19,.46,.16,"edge")
        box(2.33,0,-.26,.56,.79,.27,"trim")
    else:
        for s in SIDES:
            thread([(-1.81,s*.44,.65),(-1.21,s*.52,1.16),(.33,s*.49,1.12),
                    (1.25,s*.33,.74),(2.17,s*.34,.64)],.082,"sub",True)
            for j in SIDES:
                horn((2.17,s*.31,.39+j*.25),(2.58,s*.32,.39+j*.58),
                     (3.14,s*.23,.39+j*.36),.151)
    section("04 | Captive stake")
    axle(3.05,.39,1.02,.143,"edge",n=8)
    for i in range(4):
        axle(2.79+i*.105,.39,.059,.163,"glow" if forged_dark and i==1 else "trim")
    # Four ridges meet at the point, with returning flukes on two sides.
    shaft((3.33,0,.39),(4.8,0,.39),.295,"steel" if forged_dark else "edge",.004,n=4,b=.004)
    for j in SIDES:
        if forged_dark:
            def fluke(points,depth,key):
                plate([(x,.39+j*z) for x,z in points],depth,key,b=.006,name="Barb")
            # Leave the last facet to the tapered shaft so the tip stays sharp.
            fluke([(3.02,.61),(3.54,.4),(4.55,.065),(3.56,.03),(3.32,.165)],.18,"steel")
            fluke([(3.02,.61),(3.54,.4),(4.55,.065),(3.58,.294),(3.145,.48)],.19,"glint")
            continue
        barbs = [(3.03,.39+j*.54),(3.99,.39+j*.14),(3.52,.39),(3.31,.39+j*.193)]
        plate(barbs,.129,"trim",b=.018,name="Barb")
        if style in (A,F):
            plate([(3.51,.39+j*.35),(4.42,.39+j*.071),(3.88,.39)],.077,"shell")
    axle(3.34,.39,.138,.25,"dark")
    axle(3.426,.39,.071,.265,"dark" if forged_dark else "glow")


def orb():
    section("01 | Yoke")
    trigger(-2.61,-.47)
    plate([(-3.83,-.31),(-3.83,.62),(-3.19,1.11),(-1.88,1.11),(-1.23,.74),
           (-1.13,-.51),(-1.73,-.78),(-3.26,-.78)],1.32,"dark",b=.11,name="Capacitor")
    axle(-3.79,.16,.43,.564,"shell")
    axle(-3.958,.16,.14,.596,"trim")
    box(-2.64,0,1.11,1.52,.99,.19,"shell")
    crown(-2.51,1.19,1.38,.53,.54)
    for s in SIDES:
        plate([(-3.68,.53),(-3.12,.964),(-1.95,.964),(-1.34,.54),(-1.37,-.17),
               (-1.8,-.57),(-3.24,-.57),(-3.68,-.11)],.177,"shell",s*.7,.062)
        panel(-2.76 if forged_dark else -2.69,s*.8,.215,1.32,1.06)
        crest(-1.67,s*.8,.2,.404)
        line([(-3.4,-.23),(-3.18,-.452),(-2.1,-.452)],s*.803,.034,"trim")
        if style==A:
            pin(-3.51,s*.802,.32,.052,"edge",n=6)
        thread([(-3.57,.42*s,-.21),(-3.77,.42*s,-1.05),(-3.6,.42*s,-1.63),
                (-3.05,.18*s,-1.8)],.085,"trim",style in (F,G))
    section("02 | Containment")
    x,z = -.005,.19
    # Darken the plasma limb to preserve colour through AgX and separate the cage.
    plasma = mats["core"].copy()
    plasma.name = "Containment field"
    mats["field"] = plasma
    bsdf = plasma.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = rgb("1B101F")
    bsdf.inputs["Emission Strength"].default_value = 1.85
    color = next(n for n in plasma.node_tree.nodes if n.type=="VALTORGB").color_ramp
    color.elements[1].position = .105
    color.elements[2].position = .42
    color.elements[2].color = rgb({G:"025668",A:"880E04",P:"0061AD",F:"82042B"}[style])
    jewel(x,0,z,1.056,"field")
    # Two concentric trunnions leave the reactor visible through both cheeks.
    for s in SIDES:
        y = s*.736
        hoop(x,y,z,1.064,.174,"dark")
        hoop(x,y+s*.147,z,1.072,.054,"trim")
        hoop(x,y,z,.869,.048,"glow")
        for i in range(8):
            a = i*pi/4
            u,v = cos(a),sin(a)
            px,pz = x+1.082*u,z+1.082*v
            pin(px,s*.911,pz,.106,"shell",.13,8)
            pin(px,s*.983,pz,.055,"edge",.043,6)
            if style == G:
                line([(x+u*.866-.25*v,z+v*.866+.25*u),(x+.62*u,z+.62*v),
                      (x+.866*u+.25*v,z+.866*v-.25*u)],s*.91,.028,"trim",True)
            elif style == A:
                plate([(x+1.19*u-.13*v,z+1.19*v+.13*u),(x+.71*u+.17*v,z+.71*v-.17*u),
                       (x+1.01*u+.24*v,z+1.01*v-.24*u)],.16,"shell",y+s*.126,.021)
            elif style == P and i%2==0:
                box(px,s*.884,pz,.47,.254,.47,"trim")
                box(px,s*1.021,pz,.26,.052,.26,"dark")
            elif style == F:
                horn((px,s*.844,pz),(x+.915*u-.12*v,s*.909,z+.915*v+.12*u),
                     (x+.66*u-.19*v,s*.91,z+.66*v+.19*u),.122)
        if style==G:
            hoop(x,.94*s,z,.59,.044,"trim")
            hoop(x,1.05*s,z,.23,.034,"trim")
        if style == A:
            # Three bent vanes follow the outside of the chamber.
            for k in range(3):
                a = tau*k/3
                u,v = cos(a),sin(a)
                p = [(x+u*i-v*j,z+v*i+u*j) for i,j in
                     [(.18,.09),(.5,-.24),(.67,-.22),(.55,-.11),(.4,.22)]]
                plate(p,.135,"dark",s*.99,.019,"Iris vane")
            hoop(x,s*1.06,z,.172,.03,"trim",n=6)
        if style==F:
            jewel(x,s*.99,z,.519,"dark",(.35,.26,1.24))
            jewel(x-.068,s*1.123,z+.27,.092,"hot")
        for j in SIDES:
            if style == F:
                thread([(-2.06,s*.63,z+j*.42),(-1.05,s*.62,z+j*1.12),(-.14,s*.47,z+j*1.29),
                        (.93,s*.49,z+j*1.06),(1.73,s*.7,z+j*.38)],.133,"sub",True)
            else:
                line([(-1.81,z+j*.58),(-.94,z+j*1.18),(.91,z+j*1.18),(1.58,z+j*.55)],
                     s*.38,.111,"trim" if style==G else "shell",style==G)
                hydraulics(-.92,.92,s*.34,z+j*1.23,.14)
    if style==G:
        crown(0,1.44,1.15,.66,.48)
        box(0,0,1.435,1.25,.76,.13,"shell")
    elif style==A:
        crown(-.02,1.43,1.62,.66,.69)
    elif style==P:
        box(0,0,1.5,1.81,.98,.23,"shell")
        for i in range(4):
            box(-.54+i*.36,0,1.69,.21,.91,.15,"edge")
    else:
        for i in range(5):
            u = -.75+i*.37
            jewel(u,0,1.385,.24,"grip",(1,2.04,1))
            horn((u,0,1.48),(u-.08,0,1.78),(u-.51,0,2.06-i*.059),.17)
    section("03 | Induction bell")
    for u,w,r,key in [(1.44,.68,.96,"dark"),(1.49,.24,1.01,"trim"),(1.77,.13,.89,"glow"),
                      (2.19,.78,.85,"shell"),(2.59,.19,.891,"trim"),(2.71,.17,.838,"dark")]:
        axle(u,z,w,r,key,n=8 if style==P else 32,b=.035)
    for i in range(4):
        axle(1.92+i*.166,z,.092,.88,"dark")
    for s in SIDES:
        hydraulics(1.26,2.68,.952*s,z,.158)
        for j in SIDES:
            line([(1.02,z+j*.62),(1.69,z+j*.49),(2.31,z+j*.51),(2.81,z+j*.34)],
                 s*.756,.061,"sub" if style==F else "trim",style==F)
    # Recessed emitter with a visible inner wall.
    for u,r,t,key in [(2.79,.68,.079,"shell"),(2.818,.57,.041,"glow"),(2.85,.455,.069,"trim"),
                      (2.852,.32,.067,"dark"),(2.867,.235,.026,"hot")]:
        hoop(u,0,z,r,t,key,False)
    jewel(2.796,0,z,.226,"core",(.44,1,1))
    for j in SIDES:
        def jaw(poly,d,key,y=0):
            return plate([(u,z+j*v) for u,v in poly],d,key,y,.048,"Pole shoe")
        if style == G:
            jaw([(1.57,.79),(2.11,1.19),(2.97,1.1),(3.82,.56),(2.77,.79)],.72,"shell")
            for s in SIDES:
                line([(1.56,z+j*.83),(2.1,z+j*1.19),(2.97,z+j*1.1),(3.82,z+j*.56)],
                     s*.36,.046,"trim")
                horn((2.36,s*.57,z+j*.53),(2.85,s*.74,z+j*.41),(3.38,s*.78,z+j*.12),.125)
                for i in range(3):
                    pin(2.25+i*.23,.36*s,z+j*.978,.069,"glow")
        elif style == A:
            jaw([(1.24,.78),(1.56,1.45),(2.09,1.22),(2.39,1.41),(3.53,1.05),
                 (3.91,.41),(2.69,.82)],.92,"shell")
            for s in SIDES:
                line([(1.58,z+j*1.32),(1.98,z+j*.89),(2.36,z+j*1.14),
                      (2.98,z+j*.91),(3.32,z+j*1.01),(3.68,z+j*.63)],s*.468,.036,"glow")
                jaw([(2.22,.58),(2.81,.5),(3.49,.21),(2.74,.24)],.28,"trim",s*.68)
        elif style == P:
            jaw([(1.37,.76),(1.37,1.34),(3.13,1.34),(3.13,1.08),(3.63,1.08),
                 (3.63,.56),(3.17,.56),(3.17,.76)],1.16,"shell")
            for s in SIDES:
                box(2.22,s*.59,z+j*1.057,1.35,.07,.311,"dark")
                for i in range(4):
                    box(1.76+i*.3,s*.634,z+j*1.057,.19,.03,.158,"glow")
            box(3.55,0,z+j*.86,.26,1.23,.68,"trim")
        else:
            for s in SIDES:
                horn((1.44,s*.34,z+j*.75),(2.77,s*.46,z+j*1.18),(3.93,s*.31,z+j*.38),.341)
                horn((1.71,s*.68,z+j*.48),(2.72,s*.72,z+j*.69),(3.38,s*.72,z+j*.22),.188)
                thread([(1.22,s*.67,z+j*.63),(1.82,s*.64,z+j*1.03),
                        (2.6,s*.53,z+j*.9),(2.98,s*.45,z+j*.85)],.108,"sub",True)
    grip_between((1.68,0,-.74),(1.31,0,-1.83),.284)
    box(1.58,0,-.786,.87,.88,.414,"dark",.088)


if __name__ == "__main__":
    filters = set(sys.argv[sys.argv.index("--")+1:]) if "--" in sys.argv else set()
    unknown = filters.difference(SWATCHES, ("cleaver","stake","orb"))
    if unknown:
        raise ValueError(f"Unknown selection: {sorted(unknown)}")
    for foundry in SWATCHES:
        if filters.intersection(SWATCHES) and foundry not in filters:
            continue
        for fn in (cleaver, stake, orb):
            if not filters.intersection(("cleaver","stake","orb")) or fn.__name__ in filters:
                build(foundry, fn)

