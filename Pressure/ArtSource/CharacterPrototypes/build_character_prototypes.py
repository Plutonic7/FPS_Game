"""Pressure | Player studies in brass and ash. Blender 5.3.1, no add-ons."""
from pathlib import Path
from math import sin, cos, pi, tau, tan, radians, sqrt
import json
import sys
import bpy
from mathutils import Vector as V, Matrix

ROOT = Path(__file__).resolve().parent
FORGE = ROOT.parent / "Styled" / "AshenForge"
AF = json.loads((FORGE / "palette.json").read_text())
# Overplate, textile, enamel
SWATCHES = {
    "Vesper": "48505A 392B32 201B24",
    "Wick": "433D41 503337 241C20",
    "Belfry": "393130 332B2A 261B17",
    "Orison": "77736D 343445 191928",
}
SIDES = (-1, 1)
Z = V((0,0,1))
X = V((1,0,0))
Y = V((0,1,0))
# Read rest heads only. No mannequin geometry is appended to the deliverables.
bpy.ops.wm.open_mainfile(filepath=str(ROOT.parent / "Characters/Player/Player.blend"))
rig = next(o for o in bpy.data.objects if o.type == "ARMATURE" and "Grip" not in o.name)
bones = {b.name: (rig.matrix_world @ b.head_local)*100 for b in rig.data.bones}


def rgb(h):
    def linear(c):
        u = c/255
        return u/12.92 if u <= .04045 else ((u+.055)/1.055)**2.4
    return tuple(linear(i) for i in bytes.fromhex(h.strip("#"))) + (1,)


def material(key, label, h, metal, rough, wear=0, coat=0):
    m = mats[key] = bpy.data.materials.new(label)
    m.diffuse_color = rgb(h)
    m.metallic, m.roughness = metal, rough
    tree = m.node_tree
    link = tree.links.new
    b = tree.nodes.get("Principled BSDF")
    for socket, value in [("Base Color",rgb(h)), ("Metallic",metal), ("Roughness",rough),
                          ("Coat Weight",coat), ("Coat Roughness",.18)]:
        b.inputs[socket].default_value = value
    if key == "cloth":
        b.inputs["Sheen Weight"].default_value = .08 if revised else .22
    if wear:
        def node(t,x,y):
            n = tree.nodes.new("ShaderNode"+t)
            n.location = x,y
            return n
        coord = node("TexCoord",-1100,0)
        noise = node("TexNoise",-890,0)
        link(coord.outputs["Object"],noise.inputs[0])
        noise.inputs["Scale"].default_value = 18
        noise.inputs["Detail"].default_value = 6
        noise.inputs["Roughness"].default_value = .71
        ramp = node("ValToRGB",-640,230)
        for e,pos,mul in zip(ramp.color_ramp.elements,(.33,.67),(1-.84*wear,1+wear)):
            e.position = pos
            e.color = tuple(c*mul for c in rgb(h)[:3])+(1,)
        link(noise.outputs[0],ramp.inputs[0])
        link(ramp.outputs[0],b.inputs["Base Color"])
        bump = node("Bump",-490,-95)
        bump.inputs["Strength"].default_value = .34*wear
        bump.inputs["Distance"].default_value = .004
        link(noise.outputs[0],bump.inputs["Height"])
        link(bump.outputs[0],b.inputs["Normal"])
    return m


def palette():
    plate, wool, lacquer = ("38363D 30151E 16131A" if revised else SWATCHES[name]).split()
    if revised:
        material("coat","Mourning broadcloth","201F27",0,.78,.61)
        material("wine","Wine selvage","451320",.05,.75,.94)
        material("stain","Dried crimson","631321",.1,.56,.96)
    for k in ["Iron","Copper","Edge","Grip"]:
        d = AF["AF_"+k]
        material(k.lower(),"AF_"+k,d["base_color"],d["metallic"],d["roughness"],.66)
    material("steel","Smoked plate",plate,.70,.37,.84)
    material("cloth","Scorched velvet",wool,0,.86,.95)
    material("black","Piano lacquer",lacquer,.23,.28,.23,.72)
    material("brass","Clock brass","AD7840" if revised else "BD8747",.79,.32,.49)
    material("pale","Porcelain","D7C4A6" if revised else "E4D5BA",.15,.32,.16,.45)
    material("slot","GROUP | replace base colour","6EAFB0",.23,.39)
    material("void","Soot","121017",.08,.73)


# All generators work in cm. Sections are loose islands in one static mesh.
# For the portraits only, swing the arms down as rigid parts about Manny's pivots.
def section(label, pivot=None, angle=0):
    global current, turn, origin
    current = label
    origin = V(pivot) if pivot is not None else V((0,0,0))
    turn = Matrix.Rotation(radians(angle),3,"Y")


def posed(v):
    return origin + turn @ (V(v)-origin)


def grid(rows, key, cyclic=True, caps=True, smooth=True, bands=None):
    n = len(rows[0])
    base = len(vertices)
    for row in rows:
        assert len(row) == n
        vertices.extend(V(p)*.01 for p in row)
        portrait.extend(posed(p)*.01 for p in row)
    groups.setdefault(current,[]).extend(range(base,len(vertices)))

    def face(ids, mat, blend):
        faces.append(ids)
        surfaces.append((keys.index(mat),blend))
    for j in range(len(rows)-1):
        for i in range(n if cyclic else n-1):
            a,b = base+j*n+i,base+j*n+(i+1)%n
            face((a,b,b+n,a+n),(bands or {}).get(j,key),smooth)
    if caps:
        face(list(range(base+n-1,base-1,-1)),key,False)
        face(list(range(len(vertices)-n,len(vertices))),key,False)


def axes(d):
    w = V(d).normalized()
    u = (Y if abs(w.x)>.94 else X).cross(w).normalized()
    return u,w.cross(u),w


def spindle(c, axis, profile, key, n=24, bands=None, smooth=True):
    u,v,w = axes(axis)
    circles = [u*cos(i*tau/n)+v*sin(i*tau/n) for i in range(n)]
    grid([[V(c)+w*t+r*d for d in circles] for t,r in profile],key,bands=bands,smooth=smooth)


def rod(a,b,r,key,r2=None,n=16):
    d = V(b)-V(a)
    spindle(a,d,[(0,r),(d.length,r if r2 is None else r2)],key,n)


def ball(c,r,key,n=20):
    rx,ry,rz = (r,r,r) if isinstance(r,(int,float)) else r
    rows = []
    for j in range(13):
        p = (j/12-.5)*3.13
        rows.append([V(c)+V((rx*cos(p)*cos(i*tau/n),ry*cos(p)*sin(i*tau/n),rz*sin(p)))
                     for i in range(n)])
    grid(rows,key)


def cord(points,r,key="brass",loop=False,n=8):
    pts = list(map(V,points))
    rows = []
    for i,p in enumerate(pts):
        d = (pts[(i+1)%len(pts)] if loop or i+1<len(pts) else p) - (pts[i-1] if loop or i else p)
        w = d.normalized()
        u = axes(w)[0] if not rows else (u-w*u.dot(w)).normalized()
        v = w.cross(u)
        rows.append([p+r*(u*cos(j*tau/n)+v*sin(j*tau/n)) for j in range(n)])
    grid(rows+[rows[0]] if loop else rows,key,caps=not loop)


def hoop(c,axis,r,t,key="brass",n=40):
    u,v,_ = axes(axis)
    cord([V(c)+r*(u*cos(i*tau/n)+v*sin(i*tau/n)) for i in range(n)],t,key,True)


def loft(key, levels, x=0, y=0, n=40, flute=0, bands=None, trim=(), sharp=False):
    # Each row is height, half-width, half-depth, optional offsets and pointed apron drop.
    rows = []
    for z,w,d,*extra in levels:
        dx,dy,drop = (extra+[0,0,0])[:3]
        row = []
        for i in range(n):
            a = i*tau/n
            f = 1+flute*cos(10*a)
            row.append(V((x+dx+w*f*sin(a),y+dy-d*f*cos(a),z-drop*abs(cos(a))**5)))
        rows.append(row)
    grid(rows,key,bands=bands,smooth=not sharp)
    for j,r,m in trim:
        cord(rows[j],r,m,True)
    return rows


def boss(c,axis,r,rose=False):
    u,v,w = axes(axis)
    c = V(c)
    spindle(c,w,[(-.38*r,.87*r),(0,r),(.16*r,.93*r),(.17*r,.72*r)],"iron",
            bands={1:"edge",2:"brass"})
    c += w*.18*r
    hoop(c,w,.75*r,.052*r)
    if rose:
        for j in range(8):
            a = j*tau/8
            p = c+.48*r*(u*cos(a)+v*sin(a))
            hoop(p,w,.18*r,.038*r,"edge",16)
    spindle(c,w,[(0,.32*r),(.13*r,.32*r),(.17*r,.25*r)],"brass",8,smooth=False)
    rod(c+w*.17*r,c+w*.2*r,r*.14,"void",n=6)


def joint(c,r,s):
    ball(c,r,"brass")
    boss(V(c)+s*X*.84*r,X*s,r*.59)
    hoop(c,X,r,.19,"copper")


def legs(s,side):
    h,k,f = [bones[b+side] for b in ("thigh","calf","foot")]
    section("Leg"+side)
    joint(h,7,s)
    joint(k,5.35,s)
    joint(f,4.3,s)
    bulk = 1.10 if heavy else .93 if priest else 1
    rod(h,k,6,"void",4.2)
    rod(k,f,4,"void",3.4)
    for a,b,profile in [
        (k,h,[(4,5),(8,5.5),(15,6),(27,7.8),(34,7.6),(39,5)]),
        (f,k,[(3,4),(10,3.8),(18,4.6),(27,6.1),(33,5.8),(38,4.5)])]:
        spindle(a,b-a,[(z,r*bulk) for z,r in profile],"black",32)
        for z,r in [profile[0],profile[-2]]:
            spindle(a,b-a,[(z-.6,r*bulk+.3),(z+.6,r*bulk+.3)],"edge")
    for i in range(2 if rogue else 1):
        z = 11+6*i
        spindle(k,h-k,[(z,6.2*bulk),(z+3,6.7*bulk)],"grip")
        boss(k+(h-k).normalized()*(z+1.5)+V((4.1*s,-4.9,0))*bulk,(s,-1,0),1.55)
    # A hinged knee fan and a fluted greave taper down into sabaton lames.
    x = k.x
    for i in range(3 if heavy else 2):
        z = 51.5+i*4.4
        r = (6.7+.28*i)*bulk
        loft("steel",[(z,r,r,0,-.6,3),(z+2,r+.2,r+.3,0,-.5,3),
                      (z+5,r-.3,r-.2,0,0,2)],x,-2.6,trim=[(0,.35,"edge")])
    boss((x,-8.1,50),-Y,3.4*bulk)
    x = f.x
    loft("steel",[(12,4.5*bulk,5),(16,4.3*bulk,5),(32,6.35*bulk,7,-s,-1),
                  (40,6.6*bulk,7.2,-s,-1.6),(44,6.3*bulk,7,-s,-2,-3)],
         x,0,flute=.05,trim=[(0,.35,"edge"),(-1,.4,"edge")])
    cord([(x,-5.15,13),(x,-5.45,16),(x-s,-8.5,32),(x-s,-9.15,40),(x-s,-9.5,46)],.31,"edge")
    if heavy:
        for i in range(3):
            z = 34+i*3.6
            loft("iron",[(z,8,9,0,0,1),(z+1,8.15,9.25,0,0,1),(z+4,7.7,8.4)],x-s,-1,
                 trim=[(0,.32,"edge")])
    for i in range(3):
        z = 14+i*3
        spindle(f,k-f,[(z,6.55*bulk+i*.18),(z+1,6.66*bulk+i*.18)],"copper")
    x += 1.2*s
    loft("iron",[(0,5.35,15),(1.1,5.85,15.5),(2,5.9,15.5),(4,5.9,15.5),
                 (6,5.65,14),(9,5.1,9,0,4),(11,4.5,5,0,7)],x,-7,
         bands={0:"void",1:"edge",2:"black"},trim=[(3,.24,"edge")])
    for i in range(4):
        y = -17+3.5*i
        z = 5+i*1.32
        loft("steel",[(2,5.55,6.6),(z,5.65,6.6),(z+1,4.9,5.6),(z+1.6,2,4)],x,y,
             trim=[(2,.22,"edge")])


def arms(s,side):
    global grip, blade
    a,b,c = [bones[k+side] for k in ("upperarm","lowerarm","hand")]
    section("Arm"+side,a, s*(10 if heavy else 17))
    joint(a,6.6,s)
    joint(b,4.9,s)
    joint(c,3.66,s)
    d,e = (b-a).normalized(),(c-b).normalized()
    spindle(a,d,[(3,5),(8,5.7),(12,5.9),(20,4.55),(23.8,3.9)],"black")
    for j in range(3):
        t = 7+j*3.4
        r = 6.55-.29*j
        spindle(a,d,[(t,r-.4),(t+3,r),(t+3.5,r+.17)],"iron" if j>0 else "steel",bands={1:"edge"})
    spindle(b,e,[(2,4.6),(7,5.2),(14,4.6),(23,3.25)],"black")
    # Couters, bell cuffs and exposed hydraulic rods.
    w = 1.4 if heavy else .88 if rogue else 1
    spindle(b,e,[(3,6.9*w),(4,7*w),(5,6.8*w),(14,5*w),(17,4.45*w),(18,4.65*w)],
            "steel",32,{0:"edge",1:"copper",4:"edge"})
    for i in range(3):
        t = 18+i*1.76
        spindle(b,e,[(t,4.65),(t+1.3,4.34)],"copper" if i==0 else "iron")
    u,v,_ = axes(e)
    spindle(b,e,[(6,6.9*w),(6.6,7*w),(12.5,5.96*w),(13,5.8*w)],"slot",32,{0:"iron",2:"iron"})
    for i in range(8):
        vec = u*cos(i*tau/8)+v*sin(i*tau/8)
        rod(b+13*e+vec*5.35*w,b+16*e+vec*4.5*w,.29*w,"edge")
        ball(b+5*e+vec*6.86*w,.45,"brass",10)
    # A closed four-finger grip. Local X of the cleaver passes through the palm.
    p = c+e*6.3
    direction = V((s*.55,-.78,-.30)).normalized()
    up = (Z-direction*Z.dot(direction)).normalized()
    across = up.cross(direction)
    if s<0:
        grip = posed(p)*.01
        blade = turn @ Matrix((direction,across,up)).transposed()
    ball(p+across*s*2,(4.1,4.35,4.6),"black")
    for i in range(4):
        centre = p+direction*(i-1.5)*2.07
        pts = [centre+across*s*u+up*v for u,v in [(2,2.4),(3.25,-1),(.5,-3.25),(-2.2,-2.6),(-3,0)]]
        for j in range(4):
            rod(pts[j],pts[j+1],1.07,"steel" if j<2 else "black",.93)
            ball(pts[j],1.04,"edge" if j==1 else "iron",12)
    cord([p+direction*3+across*s*2+up*2,p+up*3.3,p-across*s*3+up*1.2],1.4,"grip")


def trunk():
    section("Carriage")
    loft("black",[(87,8,7),(92,15,10),(99,16,11),(111,11,9),(119,12,10),(135,18,12),
                  (143,19,11),(151,8,7)],0,-1)
    for s in SIDES:
        rod((s*10,-5,101),(s*13,-5,130),1.45,"brass")
        rod((s*10,-5,105),(s*12,-5,118),1.8,"copper")
    for i in range(5):
        p = 104+i*4
        w = 13.5+abs(i-1)*.64
        loft("black" if priest else "iron",[(p,w,10,0,0,2),(p+1,w,10.2,0,0,2),
             (p+6,w-.7,10,0,0,2)],0,-2.9,bands={0:"edge"})
    loft("grip",[(96,16.8,12),(101,16,11.7)],0,-2,trim=[(0,.35,"copper"),(1,.35,"copper")])
    boss((0,-14,98.5),-Y,3.65,True)
    for s in SIDES:
        for i in range(1,6):
            a = s*i*.47
            ball((16.5*sin(a),-2-12*cos(a),98.5),.62,"brass",12)
    spindle(bones["neck_01"],Z,[(-5,6),(1,5.4),(8,4.8),(12,5)],"brass")
    for i in range(4):
        hoop((0,1,152+2.2*i),Z,5.5,.75,"iron")
    section("Cuirass")
    w = 1.24 if heavy else .88 if priest else .94 if rogue else 1
    loft("steel" if not rogue else "black",[(121,14*w,11*w,0,-1,6),(125,16*w,12*w,0,-1,4),
          (135,20*w,14*w),(142,20*w,13*w),(148,16*w,10*w),(152,8,7)],
         0,-1,flute=.018,trim=[(0,.6,"edge"),(1,.22,"copper"),(-1,.42,"brass")])
    if revised:
        reliquary()
        return
    # Raised ribs meet a rotary rose window. Raised exhaust stack on the back.
    for s in SIDES:
        for j in range(3):
            if priest and j>0:
                continue
            cord([(s*(16-j*1.7)*w,-7*w,142-4*j),(s*(12-j)*w,-12.4*w,139-4*j),
                  (s*7*w,-14.7*w,136-4*j),(0,-15.6*w,132-4*j)],.53 if j else .72,
                 "edge" if j else "brass")
        cord([(s*13,-7,149),(s*8,-12*w,145),(s*4,-13.4*w,140)],.65,"copper")
        rod((s*7,8,121),(s*9,9,145),1.7,"copper")
    boss((0,-15.4*w,135),-Y,8.6 if heavy else 5.1 if not priest else 3.6,True)
    boss((0,12.7*w,135),Y,6*w,True)
    for j in range(4):
        rod((-5,10,116+j*3),(5,10,116+j*3),1.1,"edge")
    if heavy:
        for s in SIDES:
            for j in range(3):
                x = s*(12+j*4.6)
                z = 172-j*4
                spindle((x,10,134),Z,[(0,2),(8,2.4),(16,2.1),(z-137,1.85),
                                       (z-136,2.3),(z-134,2.3)],"iron",
                        bands={1:"copper",3:"brass",4:"edge"})
                rod((x,10,z),(x,10,z+.12),1.84,"void")
            cord([(s*10,-14,132),(s*17,-12,127),(s*19,-8,120),
                  (s*18,-2,113),(s*12,1,108)],1.26,"copper")
        for j in range(7):
            x = (j-3)*2.2
            rod((x,-16,118+abs(x)*.4),(x,-17.6,129),.82,"edge")
    if rogue:
        pts = [(16,-7,145),(12,-12,139),(5,-17.5,131),(-2,-16,124),
               (-8,-12,115),(-14,-7,104)]
        cord(pts,2.1,"grip")
        cord([(x+.9,y-1.93,z-.7) for x,y,z in pts],.2,"edge")
        for p in pts[2:5]:
            ball(V(p)-Y*2,.67,"brass")
    if priest:
        for s in SIDES:
            for j in range(3):
                cord([(s*(12-j*3),-10,143),(s*(9-j*2),-13.4,134),
                      (s*(6-j*2),-13,120),(s*(8-j*3),-11.3,99)],.38,"brass")
            chain((0,-15,99),(s*16,-6,99),9)


def chain(a,b,drop):
    pts = []
    for i in range(25):
        t = i/24
        p = V(a).lerp(V(b),t)-V((0,3,drop))*4*t*(1-t)
        pts.append(p)
        if i%2==0:
            ball(p,.54,"brass",10)
    cord(pts,.22,"edge")
    p = pts[12]
    spindle(p,Z,[(-6,.1),(-3,1.4),(-2,1.5),(0,.5)],"brass",8,smooth=False)


def shoulders(s):
    section("Mantle")
    if rogue and s>0:
        return
    if heavy:
        for j in range(2):
            z = 128+j*7
            loft("iron",[(z,11,12,0,0,1),(z+2,11.3,12),(z+8,9,10)],s*(29-j*4),1,
                 trim=[(0,.57,"edge")])
        x = s*25
        loft("steel",[(140,16.7,16.7),(141.8,17,17),(144,15,15),(153,13,13),
             (158,10,10),(160,6,6),(161,2,2)],x,1,flute=.028,
             trim=[(0,.7,"edge"),(2,.44,"brass"),(4,.53,"copper")])
        for i in range(14):
            a = tau*i/14
            def pt(z,r):
                return (x+sin(a)*r,1-r*cos(a),z)
            cord([pt(142,16),pt(144,15.3),pt(153,13.43),pt(158,10.27),pt(160,6.1)],.43,"edge")
            ball(pt(142,16.6),.85,"brass",12)
        boss((x,-13.6,148),-Y,4.1,True)
    elif priest:
        for j in range(3):
            x = (24-2*j)*s
            z = 132+5*j
            loft("steel",[(z,7.1,8.7,0,0,3),(z+4,7.4,9),(z+8,5,6,-s*1.7)],
                 x,2,flute=.04,trim=[(0,.44,"brass")])
        chain((s*13,-6,149),(s*24,-6,142),9)
        boss((s*24,-6.8,142),-Y,1.3)
    else:
        for j in range(3):
            x = (27-j*2)*s
            z = 130+j*5.3
            r = 7.8+j*1.3
            loft("steel",[(z,r,r+1,0,0,3),(z+2,r+.45,r+1.35,0,0,3),
                  (z+6,r,r+.5),(z+10,r*.46,r*.6,-s*2)],x,2,
                 flute=.047,trim=[(0,.43,"edge"),(1,.2,"copper")])
        if not rogue:
            for i in range(3):
                y = -5+i*5.6
                x = 26+i
                z = 159+i*2.6
                loft("steel",[(143,5.5,3),(151,4.8,2.9,s*2),(z-2,1.7,1.35,s*5),
                              (z,.12,.12,s*6)],x*s,y,12,sharp=True)
                cord([(s*(x-1),y-3,145),(s*(x+1),y-3,151),(s*(x+6),y,z)],.29,"edge")
            boss((s*23,-9.4,145),-Y,2.6)


def face():
    section("Visage")
    ball((0,0,169.8),(8.45,9.25,11.2),"black",32)
    # The porcelain is a single convex, eyeless oval with a pinched jaw.
    loft("pale",[(159,1.1,1.5,0,-8),(161,4.1,3.5,0,-7.4),(166,6.4,5.1,0,-6.5),
         (171,7.6,5.6,0,-6),(175,7.1,5,0,-5.7),(178,4.6,3.5,0,-5.1),
         (179,1,1,0,-5)],n=48)
    for s in SIDES:
        cord([(0,-9,159),(s*4.3,-8.7,161),(s*6.6,-7.7,166),
              (s*7.7,-6.3,171),(s*7.35,-6,175),(s*4.8,-6,178)],.37)
        boss((s*8,0,168.3),X*s,3.66)
    if rogue:
        hood()
    elif priest:
        # A double escapement ring with a broken sunburst.
        c = V((0,10.5,170))
        for r,t,m in [(17,.52,"brass"),(19.3,1,"iron"),(20,.38,"brass")]:
            hoop(c,Y,r,t,m,72)
        for i in range(-9,10):
            a = i*pi/14
            d = V((sin(a),0,cos(a)))
            length = 26 if i%2==0 else 21
            rod(c+d*17,c+d*length,.88,"brass",.04,8)
            ball(c+d*19-Y,.63,"edge",10)
        for s in SIDES:
            cord([(s*8,0,168),(s*10,4,167),(s*17,10,170)],.9,"copper")
            chain((s*9,-2,168),(s*15,0,151),4)
        loft("steel",[(174,8.6,10.3,0,0,1.6),(178,8,9),(181,5,6),(183,.1,.1)],
             flute=.048,trim=[(0,.52,"brass")])
        for s in SIDES:
            cord([(0,-11,173),(s*5,-9,175),(s*8,-6,179),(s*11,1,186)],.53)
        loft("cloth",[(146,14,11),(150,15,13),(159,17,14,0,2,9)],flute=.065,
             trim=[(-1,.36,"brass")])
    elif heavy:
        loft("iron",[(174,10,11,0,0,1.6),(175,10.5,11.7),(180,9,10),(182,7,8)],
             n=16,sharp=True,trim=[(0,.58,"edge"),(-1,.46,"brass")])
        for j in range(10):
            a = j*tau/10
            rod((9*sin(a),-10*cos(a),175),(7*sin(a),-8*cos(a),182),.67,"copper")
        loft("steel",[(149,13,13),(153,14,14),(162,14.5,15,0,0,6)],flute=.03,
             trim=[(-1,.78,"edge")])
    else:
        loft("steel",[(174,9,11,0,0,2.4),(178,8.9,10),(182,6.1,8,0,1),
              (185,2.4,5,0,3),(187,.15,.2,0,6)],flute=.035,trim=[(0,.55,"brass")])
        for s in SIDES:
            for i in range(3):
                loft("iron",[(164+i*3,2.2,5),(168+i*3,2.4,6),(174+i*4,1.3,4,s*2,6),
                     (179+i*4,.12,.2,s*3,11)],s*7.9,1,12,trim=[(0,.33,"edge")])
            cord([(0,-11,172),(s*4,-10,177),(s*4,-5,182),(0,6,187)],.38,"edge")
        rod((0,-11.3,172),(0,-11.4,168),.7,"brass",.05)
        loft("steel",[(148,14,12,0,0,6),(153,11.5,10,0,0,3),(157,10,10,0,0,3)],
             trim=[(0,.45,"edge"),(-1,.4,"brass")])



def black_veil():
    """Hollow double hood with a folded, three-point hunter's brow."""
    rows = []
    for j,(y,w,h,z) in enumerate([
            (-4,8.7,10.6,169),(-10,9,11.8,169),(-13,9.4,11.9,169),
            (-14,10,12.6,169),(-13.2,11.1,13.5,169.5),(-8,12,14.2,170),
            (0,12.7,14.8,170),(7,12,14.8,171),(13,9.3,10,174),
            (17,5,6,177),(20,.1,.2,179)]):
        row = []
        for i in range(96):
            a = i*tau/96
            c,s = cos(a),sin(a)
            f = 1+.022*cos(8*a)+.024*sin(5*a)
            lip = max(0,1-abs(j-3)*.37)
            point = max(0,c)**19
            row.append(V((w*s*f,y-2*c-5*point*lip,
                          z+h*c*f-lip*(6.9*point+2*max(c,0)))))
        rows.append(row)
    grid(rows,"cloth",caps=False,bands={0:"void",1:"void",2:"black",3:"grip"})
    grid([rows[0],[V((p.x*.84,0,169+(p.z-169)*.8)) for p in rows[0]]],"void",caps=False)
    for j,r,key in [(2,.26,"edge"),(3,.42,"black"),(4,.23,"copper")]:
        cord(rows[j],r,key,True)
    for i in range(0,96,2):
        cord([rows[3][i]-Y*.26,rows[4][i+1]-Y*.12],.087,"edge",n=6)
    # The turned-up leather wings flow back into the hood.
    for s in SIDES:
        for k in range(2):
            rails = []
            for x,y,z,extent in [(11.5,-8,169,.3),(12.45,-6,170,3.12),(13.4,-3,171,4.7),
                                 (14.2,3,174,3.5),(14.7,8,179,1.8),(15,11,185,.04)]:
                p = V((s*(x-.5*k),y+2*k,z-4*k))
                rails.append([p+V((s*dx*extent,0,dz*extent)) for dx,dz in
                              [(0,-1),(.2,0),(0,1),(-.36,0)]])
            grid(rails,"black" if k else "steel",smooth=False)
            cord([r[2] for r in rails],.16,"edge")
            cord([r[1] for r in rails],.11,"copper")
        boss((s*14.1,-3,170),(s,0,0),1.78)
    # Cowl rolls are cut on a slant, with a raised heel at the nape.
    for j in range(4):
        rows = []
        for dz,dr in [(0,0),(1,1.25),(3,1.45),(6,-.4),(7,-2)]:
            row = []
            for i in range(72):
                a = i*tau/72
                w = 21-2.8*j+dr+.56*cos(8*a+j)
                z = 144+3.67*j+dz-4.3*cos(a)+2.2*sin(a+.6*j)
                row.append(V((w*sin(a),-w*.79*cos(a),z)))
            rows.append(row)
        grid(rows,"cloth",bands={0:"grip"})
        cord(rows[2],.19,"copper" if j==0 else "void",True)
    for s in SIDES:
        boss((s*15,-13.65,145.7+s*1.25),-Y,2.55,True)


def death_mask():
    section("Visage")
    ball((0,0,169.7),(8.6,10,11.5),"void",40)
    # The narrow ridged chin and the fault lines use the same surface function.
    levels = [(158.7,.48,1,0,-8),(160,3,2.9,0,-7.45),(163,5.35,4.2,0,-7),
              (167,6.86,5.3,0,-6.5),(171,7.53,5.7,0,-6.2),
              (175,7.25,5.1,0,-5.8),(178,5,3.8,0,-5.4),(180,1,1,0,-4)]
    # Soot gradient under the brow. Its height is in local metres, so the
    # mask keeps the same painted shadow in both portraits and elevations.
    mat = material("mask","Smoke glazed porcelain","D7C4A6",.07,.52)
    keys.append("mask")
    tree = mat.node_tree
    node = tree.nodes.new
    coord = node("ShaderNodeTexCoord")
    sep = node("ShaderNodeSeparateXYZ")
    mapping = node("ShaderNodeMapRange")
    mapping.inputs[1].default_value = 1.657
    mapping.inputs[2].default_value = 1.742
    ramp = node("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].color = rgb("D7C4A6")
    ramp.color_ramp.elements[1].color = rgb("1C141B")
    ramp.color_ramp.elements.new(.55).color = rgb("876753")
    for j,nd in enumerate([coord,sep,mapping,ramp]):
        nd.location = -1120+220*j,280
    link = tree.links.new
    link(coord.outputs["Object"],sep.inputs[0])
    link(sep.outputs["Z"],mapping.inputs[0])
    link(mapping.outputs[0],ramp.inputs[0])
    link(ramp.outputs[0],tree.nodes["Principled BSDF"].inputs["Base Color"])
    loft("mask",levels,n=96)

    def surface(x,z,offset=.04):
        for (a,w,d,_,y),(b,w2,d2,_,y2) in zip(levels,levels[1:]):
            if a<=z<=b:
                t = (z-a)/(b-a)
                w,d,y = w+t*(w2-w),d+t*(d2-d),y+t*(y2-y)
                return V((x,y-d*sqrt(max(0,1-(x/w)**2))-offset,z))
        raise ValueError(z)

    def on_face(coords,r,mat):
        pts = []
        for a,b in zip(coords,coords[1:]):
            count = int((V(b)-V(a)).length*6)+1
            pts.extend(surface(*V(a).lerp(V(b),j/count)) for j in range(count))
        cord(pts+[surface(*coords[-1])],r,mat,n=6)

    for fault in [
        [(-5.1,176.5),(-3.1,173),(-3.6,172),(-2,169.7),(-2.5,169.2),(-.6,166.7),
         (-1,166),(.4,164.3),(.1,163),(1.2,161.4),(.64,159.3)],
        [(-2,169.7),(-4.1,169.2),(-4.4,168.4),(-6.66,167)],
        [(-3.1,173),(-2.1,173.4),(-1.4,172.7),(.1,173.3)],
        [(6.7,172.7),(5.3,171.6),(5.8,170.3),(4,168.8),(4.5,167.5),(3.8,166)],
        [(4,168.8),(2.7,169),(2.4,168.3),(1,168.6)]]:
        on_face(fault,.078 if len(fault)>7 else .045,"void")
    def seam(x):
        return 163+.102*x*x
    on_face([(i*.25,seam(i*.25)) for i in range(-24,25)],.19,"void")
    for i in range(-5,6):
        x = i*1.015
        z = seam(x)
        skew = .23*(-1)**i
        a,b = surface(x-skew,z-.65),surface(x+skew,z+.66)
        for p in (a,b):
            ball(p,.218,"iron",10)
        cord([a,a-Y*.26,b-Y*.26,b],.108,"brass")
    # A hinged jaw guard frames the seam, leaving the centre of the face blank.
    for s in SIDES:
        boss((s*7.45,-5,167),(s*.6,-1,0),1.95)
        rail = [(0,-10,158),(s*3.5,-10.7,159.2),(s*6.35,-10.1,162),
                (s*7.7,-8,166),(s*7.5,-5,168)]
        cord(rail,.52,"iron")
        cord([V(p)-.46*Y for p in rail],.14,"brass")
        for j in range(3):
            p = V(rail[j+1])
            rod(p,p+V((-s*.94,-.6,2.7)),.45,"edge",.02,8)
        for j in range(2):
            p = surface(s*(3.3+.84*j),170.6+.7*j)
            ball(p,.18,"copper",10)
    black_veil()


def links(a,b,sag,n,depth=3):
    """Drape alternating links at equal distances along a sampled catenary approximation."""
    pts = []
    arc = [0]
    for j in range(81):
        t = j/80
        p = V(a).lerp(V(b),t)-V((0,depth,sag))*4*t*(1-t)
        if pts:
            arc.append(arc[-1]+(p-pts[-1]).length)
        pts.append(p)
    step = arc[-1]/n
    j = 1
    for i in range(n):
        dist = (i+.5)*step
        while arc[j]<dist:
            j += 1
        d = (pts[j]-pts[j-1]).normalized()
        p = pts[j]-d*(arc[j]-dist)
        v = d.cross(Y).normalized()
        if i%2:
            v = .39*v+.92*d.cross(v)
        cord([p+step*(d*.68*cos(k*pi/8)+v*.38*sin(k*pi/8)) for k in range(16)],
             step*.119,"brass" if i%3==0 else "edge",True,6)


def reliquary():
    section("Votive lock")
    # An iron shrine bolted into the ribs, with a captive porcelain fang.
    loft("void",[(119,.4,1),(123,4.5,2),(135,4.5,2),(139,3.3,1.7),
                 (141,.22,.33)],0,-14.1,n=16)
    for s in SIDES:
        path = [(0,-16.6,118),(s*4.7,-16.4,123),(s*4.7,-16.4,135),
                (s*3.6,-16.4,139),(0,-16.6,141)]
        cord(path,.58,"edge")
        cord([V(p)+X*s*.62 for p in path],.2,"brass")
        for i in range(3):
            z = 124+i*5.4
            ball((4.7*s,-17,z),.47,"brass",12)
        for j in (1,2):
            x = s*1.53*j
            cord([(x,-16.7,122),(x,-18.2,127),(x,-18.2,134),(x,-16.7,138)],.23,"iron")
        for j in range(3):
            z = 123+5*j
            cord([(s*4.6,-16.3,z),(s*9,-14,z+2),(s*11,-9,z+5),
                  (s*13,-5,z+7)],.52,"edge")
    for z in (123,135.7):
        cord([(-4.7,-16.6,z),(-2,-18,z),(0,-18.4,z),(2,-18,z),(4.7,-16.6,z)],.39,"brass")
    loft("pale",[(124,.1,.1,-.8),(128,.88,.62,.34),(132,1.54,.8),(136.3,1.24,.7)],
         0,-16.85,n=12)
    rod((0,-17,132),(0,-17,135),1.71,"copper",1.4,12)
    boss((0,-17,138.5),-Y,2.53,True)
    hoop((0,-17,119),Y,1.78,.35)
    spindle((0,-17,117.5),Z,[(-7,.06),(-2,1.42),(-1,.92),(0,.7)],"edge",6,smooth=False)

    # Tailored lapels running from the mantle into the belt.
    for s in SIDES:
        rows = []
        for z,x,y,w in [(100,5,-14,1.7),(114,7,-13.3,2),(123,10,-13.3,2.5),
                        (132,13,-12,3.1),(136,15,-10.7,4.2),(145,18,-9.2,3.9)]:
            rows.append([V((s*(x+w*u),y+1.7*u+u*u,z+abs(u)*.5)) for u in (-1,-.5,0,.5,1)])
        grid(rows,"black",False,False,bands={4:"grip"})
        for i in (0,4):
            cord([row[i] for row in rows],.28,"edge")
        for j in range(4):
            p = rows[j][2]-.35*Y
            boss(p,-Y,.94)
        links((s*15,-14,145.7+s*1.25),(s*4.7,-17,134),6,13,4)
        links((s*15,-14,145+s*1.25),(s*4.7,-17,129),8,15,4)
        # The chains terminate at an iron loop on each side of the belt.
        p = V((s*13,-11.2,98))
        boss(p,-Y,2.45)
        links((0,-15,98),p,6 if s>0 else 9,15,6)
        cord([p,p-Y*2-Z*2,p-Y*5-Z*3],.53,"grip")
        p -= Y*5
        hoop(p-Z*3,Y,2,.41,"edge")
        if s<0:
            for j in range(2):
                q = p+X*s*(j*3-1.5)-Z*4
                length = 11-j*3
                rod(q,q-Z*length,.54,"iron")
                cord([q-Z*length+V((s*2*(1-cos(t*pi/10)),0,-2*sin(t*pi/10)))
                      for t in range(11)],.54,"edge")
                rod(q-Z*length+X*s*4,q-Z*(length-3)+X*s*3.6,.54,"edge",.03)
        else:
            p -= Z*10
            spindle(p,Z,[(-6,.1),(-4,2.1),(3,2.1),(5,.8)],"void",8)
            for j in range(8):
                d = V((sin(j*pi/4),cos(j*pi/4),0))
                cord([p-Z*6,p-Z*3+d*2.7,p+Z*3+d*2.7,p+Z*5],.24,"brass")
            for z in (-3,3):
                hoop(p+Z*z,Z,2.68,.39,"edge")


def mourning_coat():
    section("Skirts")
    # Tails hang close to the thighs. The cut front and the cape have separate hems.
    for cape in (False,True):
        rows = []
        for j in range(33):
            t = j/32
            row = []
            for i in range(161):
                u = i/160
                angle = (u-.5)*(3.21 if cape else 5.58)
                a = pi+angle
                fold = .057*cos(u*tau*14+.78*sin(7*u+3*t))+.032*sin(32*u)
                rip = 4*abs(sin(51*u))**11+6*abs(cos(78*u))**17+3*sin(216*u)
                if cape:
                    w,d = 18+13*sin(t*pi*.77),9+15*t**.53
                    z = 148-t*(68+13*sin(u*pi)+8*sin(5*u))+rip*t**6
                    y = 2+9*t
                else:
                    w,d = 14+14*t**.65,10+13*t**.56
                    z = 99-t*(33+25*sin(pi*u)+7*sin(9*u))+rip*t**7
                    y = -2+3*t*t
                row.append(V((w*(1+fold)*sin(a),y-d*(1+fold)*cos(a),z)))
            rows.append(row)
        grid(rows,"cloth" if cape else "coat",False,False,
             bands={27:"wine",28:"wine",29:"wine",30:"stain",31:"stain"})
        for col in (2,158):
            cord([r[col] for r in rows[:29]],.24,"edge")
        for col in (12,40,120,148):
            cord([r[col] for r in rows[:27]],.31,"grip")
        for i in range(6,156,7):
            a = rows[27][i]
            b = rows[23+i%4][i]
            rod(a,b,.42,"stain",.04,6)
    section("Mantle")
    # Overlapping scallops form one close, dark capelet.
    for layer in range(2):
        for i in range(17):
            angle = 1.02+4.24*i/16
            rows = []
            for j in range(9):
                t = j/8
                row = []
                for q in range(-3,4):
                    k = q/3
                    a = angle+.224*k*(1-.9*t**4)+.08*t
                    r = 16+16*sin(t*1.85)+layer*1.5-1.2*k*k
                    z = 151+layer*2- (19-6*layer+3*cos(7*angle))*t**1.6+2*k*k*t
                    row.append(V((r*sin(a),2-r*.64*cos(a),z)))
                rows.append(row)
            grid(rows,"steel" if layer else "coat",False,False)
            cord([r[3] for r in rows],.28,"iron" if layer else "edge")
            cord(rows[-1],.24,"edge")
            if layer:
                ball(rows[6][3]+V((sin(angle),-cos(angle),0))*.31,.5,"brass",10)
    # Spined upper edge on Wick's one plated shoulder.
    for j in range(3):
        p = V((-26,-5+5*j,146))
        q = p+V((-5,2,6+j))
        rod(p,q,2.6,"iron",1.34,8)
        rod(q,q+V((-2,3,5-j)),1.42,"edge",.04,8)
        hoop(p.lerp(q,.62),q-p,1.89,.3,"copper")


def hood():
    # Rings normal to the face opening. Fluting radiates back from the brow.
    rows = []
    for y,w,h,z in [(-12.6,8.8,11.5,168.6),(-13.6,10,12.1,169),(-11,11.7,13.2,169.5),
                    (-6,12,14,170),(1,12.3,14.7,170),(8,11.5,14.5,171),
                    (14,8,10,173),(18,4,6,176),(22,.2,.2,177)]:
        row = []
        for i in range(64):
            a = tau*i/64
            f = 1+.044*cos(9*a)+.033*sin(6*a)
            row.append(V((w*f*sin(a),y-3*cos(a),z+h*f*cos(a))))
        rows.append(row)
    grid(rows,"cloth",caps=False,bands={0:"grip",1:"grip"})
    cord(rows[1],.28,"edge",True)
    for i in range(4):
        z = 145+i*3.9
        w = 20-i*2.35
        loft("cloth",[(z,w,w*.8,0,0,5),(z+3,w+1,w*.83,0,0,4),
             (z+6,w-3,w*.70,0,0,4)],flute=.046,trim=[(1,.26,"grip")])
    boss((14,-11,150),-Y,3.5,True)


def drape(start,end,top,length,rx,ry,flare,drift,ragged,folds,edging):
    rows = []
    n = 144
    for j in range(25):
        t = j/24
        row = []
        for i in range(n+1):
            u = i/n
            a = start+(end-start)*u
            wave = tau*u*folds+.6*sin(6*u+t*3)+.4*t
            fold = (.064*cos(wave)+.026*sin(wave*2)+.033*cos(3*a+t*4))
            tear = .23*abs(sin(17*u))**18+.21*abs(sin(46*u))**30+.09*sin(91*u)+.055*sin(273*u)
            h = length(u)*(1-ragged*tear)
            f = (1+fold)*(1+flare*t**.86)
            x = rx*f*sin(a)+drift*t*t
            y = -ry*f*cos(a)+(.27 if top>110 else .08)*h*t*t + (4 if top>110 else -1)
            z = top-h*t+1.8*sin(4*a+t)*t
            # Gather fabric inside the mantle or belt, then let the pleats open.
            gather = max(0,1-t*7)**2
            if top>110:
                x += gather*(16*sin(a)-x)
                y += gather*(1-7*cos(a)-y)
                z -= gather*(1+4*sin(pi*u))
            else:
                x += gather*(14*sin(a)-x)
                y += gather*(-2-10*cos(a)-y)
                z += gather*(99-top)
            row.append(V((x,y,z)))
        rows.append(row)
    grid(rows,"cloth",False,False,bands={22:"grip",23:"grip"} if ragged>.4 else {23:"copper"})
    if name=="Vesper" and top>110:
        # Appliqué tracery is sampled on the pleated surface.
        for centre in (47,72,97):
            for s in SIDES:
                motif = [(0,4),(4,5),(8,7),(9,10),(9,14),(6,16),(0,18)]
                path = []
                for (a,b),(c,d) in zip(motif,motif[1:]):
                    steps = max(abs(c-a),d-b)
                    for k in range(steps):
                        j = b+(d-b)*k/steps
                        i = centre+s*round(a+(c-a)*k/steps)
                        p = rows[int(j)][i].lerp(rows[int(j)+1][i],j-int(j))
                        path.append(p+Y*.28)
                cord(path+[rows[18][centre]+Y*.28],.39,"edge")
            cord([rows[j][centre]+Y*.33 for j in range(8,20)],.48,"brass")
    if edging:
        for i in [0,4,n-4,n]:
            cord([row[i] for row in rows],.41 if i%10==0 else .25,"edge")
        cord(rows[-2],.32,"brass")


def costume():
    section("Skirts")
    if priest:
        drape(.47,tau-.47,96,lambda u: 84+10*sin(pi*u),16.5,15,1.45,1,.09,17,True)
        drape(-.37,.37,95,lambda u: 61+12*sin(pi*u),16,16,.74,0,0,3,True)
    elif rogue:
        drape(1.28,4.05,150,lambda u: 68+31*(1-u)+16*sin(8*u),25,18,.43,24,1,10,False)
        drape(-1.97,.65,94,lambda u: 22+22*u,17,16,.51,-3,.9,7,False)
    elif heavy:
        drape(-.46,.46,95,lambda u: 28+6*sin(pi*u),18,16,.38,0,.18,4,True)
    else:
        drape(1.65,tau-1.65,149,lambda u: 72+25*sin(pi*u),21,15,.46,0,.52,12,True)
        drape(-.39,.39,95,lambda u: 38+14*sin(pi*u),17,16,.47,0,.1,3,True)
    if not priest:
        for s in SIDES:
            if rogue:
                continue
            for i in range(4 if heavy else 3):
                z = 93-i*6
                x = s*(13+i*1.2)
                r = (8 if heavy else 6.2)+i*.28
                loft("steel",[(z-6,r+1,12,0,0,3),(z-5,r+1,12,0,0,3),
                     (z,r,11.2),(z+4,r-1.5,10,-s)],x,-2,flute=.03,
                     trim=[(0,.37,"edge"),(1,.17,"copper")])
                for q in SIDES:
                    ball((x+q*3,-13.4,z-4.8),.55,"brass",12)


def attach(collection,label,data):
    ob = bpy.data.objects.new(label,data)
    collection.objects.link(ob)
    return ob


def make_model(label,display=False):
    global name, mats, keys, vertices, portrait, surfaces, faces, groups, heavy, priest, rogue, revised
    name = label
    revised = name=="Wick_v2"
    heavy,priest,rogue = name=="Belfry",name=="Orison",name in ("Wick","Wick_v2")
    vertices,portrait,surfaces,faces,groups,mats = [],[],[],[],{},{}
    palette()
    keys = list(mats)
    for s,side in zip(SIDES,["_r","_l"]):
        legs(s,side)
        arms(s,side)
        shoulders(s)
    trunk()
    if revised:
        death_mask()
        mourning_coat()
    else:
        face()
        costume()
    data = bpy.data.meshes.new(name)
    data.from_pydata(portrait if display else vertices,[],faces)
    for m in mats.values():
        data.materials.append(m)
    data.polygons.foreach_set("material_index",[i for i,_ in surfaces])
    data.polygons.foreach_set("use_smooth",[sm for _,sm in surfaces])
    data.update()
    assert not data.validate(verbose=True)
    model = attach(scene.collection,name,data)
    for k,ids in groups.items():
        model.vertex_groups.new(name=k).add(ids,1,"REPLACE")
    print(label,len(data.vertices),"vertices",round(model.dimensions.z,3),"m",flush=True)
    return model


def position(ob,pos,aim):
    ob.location = pos
    ob.rotation_euler = (V(aim)-V(pos)).to_track_quat("-Z","Y").to_euler()


def camera(label,width,height,span,dist=0,elevation=0,z=.97,x=0):
    cam = attach(studio,label,bpy.data.cameras.new(label))
    if dist:
        cam.data.lens = cam.data.sensor_width*dist/span
    else:
        cam.data.type = "ORTHO"
        cam.data.ortho_scale = span
    position(cam,(x,-(dist or 6),z+elevation),(x,0,z))
    scene.camera = cam
    scene.render.resolution_x = width
    scene.render.resolution_y = height
    return cam


def stage(wide=False):
    global scene, studio
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    studio = bpy.data.collections.new("Studio")
    scene.collection.children.link(studio)
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGB"
    scene.eevee.taa_render_samples = 32
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.world = bpy.data.worlds.new("Foundry")
    scene.world.color = (.28,.31,.37)
    for label,pos,power,size,color in [
        ("High window",(-3,-4,4.7),660,3.2,(1,.86,.71)),
        ("Fill",(3.6,-3,2.1),360,3.3,(.68,.8,1)),
        ("Cold rim",(1,2.3,3.6),810,2.7,(.68,.82,1))]:
        data = bpy.data.lights.new(label,"AREA")
        data.energy, data.shape, data.size, data.color = power,"DISK",size,color
        ob = attach(studio,label,data)
        position(ob,pos,(0,0,1))
        if wide:
            data.shape = "RECTANGLE"
            data.size,data.size_y = 6,size
            data.energy *= 1.32

    def plane(label,verts):
        mesh = bpy.data.meshes.new(label)
        mesh.from_pydata(verts,[],[(0,1,2,3)])
        ob = attach(studio,label,mesh)
        mat = bpy.data.materials.new(label)
        mesh.materials.append(mat)
        return mat.node_tree
    floor = plane("Slate",[(-10,-4,-.002),(10,-4,-.002),(10,3,-.002),(-10,3,-.002)])
    floor.nodes["Principled BSDF"].inputs["Base Color"].default_value = rgb("41424A")
    t = plane("Smoke",[(-12,2,-2),(12,2,-2),(12,2,6),(-12,2,6)])
    coord = t.nodes.new("ShaderNodeTexCoord")
    sep = t.nodes.new("ShaderNodeSeparateXYZ")
    ramp = t.nodes.new("ShaderNodeValToRGB")
    for e,p,h in zip(ramp.color_ramp.elements,(.05,1),("757981","242734")):
        e.position,e.color = p,rgb(h)
    em = t.nodes.new("ShaderNodeEmission")
    t.links.new(coord.outputs["Window"],sep.inputs[0])
    t.links.new(sep.outputs[1],ramp.inputs[0])
    t.links.new(ramp.outputs[0],em.inputs[0])
    t.links.new(em.outputs[0],t.nodes["Material Output"].inputs[0])


def render(label):
    scene.render.filepath = str(ROOT/(label+".png"))
    bpy.ops.render.render(write_still=True)


def individual(label):
    stage()
    model = make_model(label)
    model.rotation_euler.z = radians(22 if revised else -34 if rogue else 32)
    camera("Three quarter",1000,1280,2.20,4.65,.20,.96)
    scene.render.filepath = "//"+label+".png"
    for area in bpy.context.screen.areas:
        if area.type=="VIEW_3D":
            space = area.spaces.active
            space.overlay.show_overlays = False
            space.shading.color_type = "MATERIAL"
            space.region_3d.view_perspective = "CAMERA"
    # Store the camera at the equivalent angle, keeping model transform at identity.
    rot = Matrix.Rotation(-model.rotation_euler.z,4,"Z")
    bpy.context.view_layer.update()
    for ob in studio.objects:
        ob.matrix_world = rot @ ob.matrix_world
    model.rotation_euler.z = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/(label+".blend")),relative_remap=False)
    bpy.context.view_layer.update()
    for ob in studio.objects:
        ob.matrix_world = rot.inverted() @ ob.matrix_world
    model.rotation_euler.z = radians(22 if revised else -34 if rogue else 32)
    def update(coords):
        model.data.vertices.foreach_set("co",[c for v in coords for c in v])
        model.data.update()
    update(portrait)
    render(label)
    if revised:
        camera("Mask and reliquary",1280,1440,.82,2.1,.035,1.523)
        model.rotation_euler.z = radians(13)
        scene.eevee.taa_render_samples = 64
        render("Wick_v2_mask")
        scene.eevee.taa_render_samples = 32
    # Central 160 px crop, equivalent to the game's horizontal field at 1080p.
    camera("10 metres",160,160,20*tan(radians(60))*160/1920,10,0,.97)
    model.rotation_euler.z = radians(12)
    render(label+"_10m")
    update(vertices)
    camera("Elevations",2130,1200,3.87)
    for x,angle in [(-1.19,0),(.135,90),(1.19,180)]:
        copy = model.copy()
        scene.collection.objects.link(copy)
        copy.location.x = x
        copy.rotation_euler.z = radians(angle)
    model.hide_render = True
    render(label+"_turn")
    if revised:
        compare_wicks()

def compare_wicks():
    stage(True)
    camera("Two cuts",1900,1600,2.58,0,.26,.92)
    for i,label in enumerate(("Wick","Wick_v2")):
        model = make_model(label,True)
        model.location.x = (i-.5)*1.24
        model.rotation_euler.z = radians(-14)
        font = bpy.data.curves.new(label,"FONT")
        font.body = "W I C K    /    0 "+str(i+1)
        font.size,font.align_x = .053,"CENTER"
        ob = attach(studio,label+" title",font)
        ob.location = (model.location.x,-2.51,.012)
        ob.rotation_euler.x = pi/2
        m = bpy.data.materials.new("Ivory lettering")
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Emission Color"].default_value = rgb("D6C6B2")
        b.inputs["Emission Strength"].default_value = .8
        font.materials.append(m)
    render("Wick_v2_vs_v1")




def lineup():
    stage(True)
    camera("Company",2640,1344,4.42,0,.31,.90)
    for i,label in enumerate(SWATCHES):
        model = make_model(label,True)
        model.location.x = (i-1.5)*1.08
        model.rotation_euler.z = radians(12)
        font = bpy.data.curves.new(label,"FONT")
        font.body = "  ".join(label.upper())
        font.size,font.align_x = .055,"CENTER"
        text = attach(studio,"Caption",font)
        text.location = (model.location.x,-2.46,.012)
        text.rotation_euler.x = pi/2

        m = bpy.data.materials.new("Lettering")
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Emission Color"].default_value = rgb("D6C6B2")
        b.inputs["Emission Strength"].default_value = .8
        font.materials.append(m)
    render("lineup")


def accents():
    # Same projection scale as the 10 m crops, without perspective across the row.
    stage(True)
    camera("Cuff values",320,136,10*2*tan(radians(60))*320/1920,z=.95)
    for i,h in enumerate(("3952A4","CF6088","6EAFB0","FFE791")):
        model = make_model("Vesper",True)
        model.location.x = (i-1.5)*1.44
        slot = mats["slot"]
        slot.diffuse_color = rgb(h)
        slot.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = rgb(h)
    render("cuffs_10m")


def armed():
    stage()
    model = make_model("Vesper",True)
    with bpy.data.libraries.load(str(FORGE/"TrickCleaver/TrickCleaver.blend"),link=False) as (_,out):
        out.objects = ["TrickCleaver"]
    weapon = out.objects[0]
    scene.collection.objects.link(weapon)
    weapon.matrix_world = Matrix.Translation(grip) @ blade.to_4x4()
    model.rotation_euler.z = radians(-12)
    weapon.matrix_world = Matrix.Rotation(radians(-12),4,"Z") @ weapon.matrix_world
    camera("Scale",1200,1280,2.24,5,.21,.96,-.16)
    render("Vesper_armed")


if __name__ == "__main__":
    selected = set(sys.argv[sys.argv.index("--")+1:]) if "--" in sys.argv else set()
    builders = {k:lambda k=k: individual(k) for k in SWATCHES}
    builders["Wick_v2"] = lambda: individual("Wick_v2")
    builders.update(lineup=lineup,armed=armed,accents=accents)
    if selected.difference(builders):
        raise ValueError(selected.difference(builders))
    for key,build in builders.items():
        if not selected or key in selected:
            build()

