"""Tidewake Abbey. Run in Blender 5.3.1, then run Tools/BuildTidewake.py in Unreal.
Design coordinates in metres, +X towards open water, +Y to the range.
"""
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,atan2
import math, json, random, struct, sys, zlib
import bpy
from mathutils import Vector as V
import numpy as np

ROOT = Path(__file__).resolve().parent
OUT = ROOT.parents[1]/"Saved"/"Tidewake"
OUT.mkdir(parents=True,exist_ok=True)
only = set(sys.argv[sys.argv.index("--")+1:]) if "--" in sys.argv else set()
if only and not (OUT/"abbey.json").exists():
    raise ValueError("Build all meshes once before selecting individual meshes")
random.seed(118)
R = random.uniform
choice = random.choice
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
# Hex colour, roughness, metal, emission
palette = {}
def swatches(names,colours,rough=.78,metal=0,emission=0):
    for k,c in zip(names.split(),colours.split(),strict=True):
        palette[k] = [c,rough,metal,emission]

swatches("Ash Slate Umber Mortar Ivory Chalk Coal Rock Dust",
         "68636A 494956 786B61 39353E C9A884 ACA096 1B1B28 49434B 8A8081")
swatches("Iron Copper Gold Verdigris","292633 955738 C78E48 347977",.35,.69)
swatches("Velvet Silk","6D2033 AF4333")
swatches("Leaf Fern Olive Honey Rust Petal Pollen","283B33 516040 8D873E AF692A 843839 FFF4DB FFD47E")
swatches("Fire","FF9134",.4,0,9)
swatches("GiltGlass","F8B679",.4,0,3.4)
swatches("Bark Moss Sage Wheat Milk Lilac Anther","3C3030 304638 80925F B69751 F9F2E7 C6BDD9 CA763A")
swatches("Thread","FFE6BB",.5,0,1.9)
swatches("Light","FFF3AA",.4,0,16)
swatches("Jade","57EFD2",.4,0,3)
swatches("Heaven","FFFFFF",1,0,1.18)
swatches("Water","1C3041",.22,.28)
swatches("Foam","9592A4",.44,0,.65)
swatches("Cape Headland Strait Fjord","353449 4A425C 68556A 936F76",1,0,.64)
swatches("Haze Far","564B62 967480",1,0,.55)
data = dict(palette=palette,meshes={},collision=[],lights=[])
mats = {m:bpy.data.materials.new(m) for m in palette}
Z = V((0,0,1))
X = V((1,0,0))
Y = V((0,1,0))
stone = ["Ash","Ash","Slate","Umber","Dust"]

def start(label):
    global name,points,faces,keys,uvs
    name = "SM_TW_"+label
    points,faces,keys,uvs = [],[],[],[]

def mesh(vs,fs,m,tex=None):
    off = len(points)
    points.extend(vs)
    for i,f in enumerate(fs):
        faces.append(tuple(off+k for k in f))
        keys.append(m)
        uvs.append(tex[i] if tex else None)

def finish():
    data["meshes"][name] = dict(slots=list(dict.fromkeys(keys)),bounds=[[min(a),max(a)] for a in zip(*points)])
    if only and name[6:] not in only:
        return
    # Mirror Y and reverse winding to match Pressure's FBX convention.
    d = bpy.data.meshes.new(name)
    d.from_pydata([(x,-y,z) for x,y,z in points],[],[tuple(reversed(f)) for f in faces])
    slots = list(dict.fromkeys(keys))
    for k in slots:
        d.materials.append(mats[k])
    d.polygons.foreach_set("material_index",[slots.index(k) for k in keys])
    uv = d.uv_layers.new()
    coords = []
    for face,poly,custom in zip(faces,d.polygons,uvs):
        if custom:
            coords.extend(c for pair in reversed(custom) for c in pair)
        else:
            nx,ny,nz = [abs(c) for c in poly.normal]
            for i in reversed(face):
                x,y,z = points[i]
                coords.extend((y*.33 if nx>max(ny,nz) else x*.33,
                               y*.33 if nz>=max(nx,ny) else z*.33))
    uv.data.foreach_set("uv",coords)
    if name.endswith(("Vigil","Asphodel","Willow","Effigy","Bracken")):
        d.polygons.foreach_set("use_smooth",[True]*len(faces))
    d.update()
    obj = bpy.data.objects.new(name,d)
    scene.collection.objects.link(obj)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    if name.endswith(("Reliquary","Requiem","Sisters","Nave","Paving","Lock","Chancel","Engine","Court","Gallery","Quay")):
        bevel = obj.modifiers.new("Mason's arris","BEVEL")
        bevel.width = .027
        bevel.segments = 1
        bevel.angle_limit = .65
    if name.startswith(("SM_TW_Sound","SM_TW_Coast","SM_TW_Effigy","SM_TW_Loom","SM_TW_Willow","SM_TW_Bracken","SM_TW_Vigil","SM_TW_Asphodel")):
        obj.modifiers.new("Export triangles","TRIANGULATE")
    bpy.context.view_layer.update()
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+".fbx")),use_selection=True,axis_forward="X",
        axis_up="Z",apply_scale_options="FBX_SCALE_UNITS",bake_space_transform=True,
        mesh_smooth_type="FACE",use_custom_props=False)
    obj.select_set(False)
    print(name,len(points),flush=True)

def solid(p,size,a=0,label="Stone"):
    data["collision"].append((label,list(p),size,a*360/tau))

def box(p,size,m,a=0,block=False):
    x,y,z=p
    w,d,h=[q*.5 for q in size]
    cs,sn=cos(a),sin(a)
    vs=[(x+u*cs-v*sn,y+u*sn+v*cs,z+t) for t in (-h,h)
        for u,v in [(-w,-d),(w,-d),(w,d),(-w,d)]]
    mesh(vs,[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],m)
    if block:
        solid(p,size,a,m)

def basis(w):
    w=V(w).normalized()
    u=(X if abs(w.x)<.94 else Y).cross(w).normalized()
    return u,w.cross(u),w

def loft(p,w,profile,m,n=12):
    u,v,w=basis(w)
    p=V(p)
    circle=[u*cos(tau*i/n)+v*sin(tau*i/n) for i in range(n)]
    vs=[p+w*t+d*r for t,r in profile for d in circle]
    fs=[(j+i,j+(i+1)%n,j+n+(i+1)%n,j+n+i) for j in range(0,len(vs)-n,n) for i in range(n)]
    fs += [tuple(reversed(range(n))),tuple(range(len(vs)-n,len(vs)))]
    mesh(vs,fs,m)

def rod(p,q,r,m,r2=None,n=10):
    d=V(q)-V(p)
    loft(p,d,[(0,r),(d.length,r if r2 is None else r2)],m,n)

def disc(x,y,z,r,h,m,n=32):
    rod((x,y,z),(x,y,z+h),r,m,n=n)

def ring(p,w,r,t,m,n=48,sides=6):
    u,v,w=basis(w)
    vs=[]
    for i in range(n):
        d=u*cos(i*tau/n)+v*sin(i*tau/n)
        vs.extend(V(p)+(r+t*cos(j*tau/sides))*d+t*sin(j*tau/sides)*w for j in range(sides))
    fs=[]
    for i in range(n):
        a=i*sides
        b=(i+1)%n*sides
        for j in range(sides):
            k=(j+1)%sides
            fs.append((a+j,b+j,b+k,a+k))
    mesh(vs,fs,m)

def lamp(x,y,z,kind="Fire",power=42):
    loft((x,y,z),Z,[(0,.22),(.16,.16),(.65,.21),(.74,.27),(.98,.025)],"Iron",8)
    disc(x,y,z+.24,.22,.38,kind,8)
    for i in range(4):
        disc(x+.214*cos(i*pi/2),y+.214*sin(i*pi/2),z+.2,.025,.5,"Gold",6)
    if power:
        data["lights"].append(((x,y,z+.49),kind,power,5))

def arch(p,q,spring,rise,width=.34,depth=.65,mat="Ash"):
    # Twin arcs of dressed voussoirs with inset metal archivolts.
    p,q=V(p),V(q)
    span=(q-p).length
    u=(q-p).normalized()
    side=Z.cross(u)
    for s in (-1,1):
        def at(t):
            return (p+q)*.5+Z*(spring+rise*(sin(t*1.09)/sin(1.09)))+s*u*span*.5*((cos(t*1.09)-cos(1.09))/(1-cos(1.09)))
        for i in range(10):
            a,b=at(i/10),at((i+1)/10)
            norm=(b-a).normalized().cross(side)*(-s)
            vs=[pt+side*h+norm*w for h in (-depth/2,depth/2)
                for pt,w in [(a,0),(b,0),(b,width),(a,width)]]
            fs=[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
            if (b-a).cross(norm).dot(side)<0:
                fs=[f[::-1] for f in fs]
            mesh(vs,fs,choice([mat,mat,"Umber","Dust"]) if width>.24 else mat)
            for j in (-1,1):
                ofs=side*j*depth*.49
                rod(a+ofs,b+ofs,width*.18,"Ivory" if width>.25 else "Gold",n=6)

def pier(x,y,h,r=.56,spire=0):
    p=V((x,y,0))
    loft(p,Z,[(0,1.5*r),(.34,1.5*r),(.54,1.24*r),(1,1.24*r),(1.21,r),
              (h-.72,.84*r),(h-.54,1.15*r),(h-.18,1.26*r),(h,1.45*r)],"Ash",10)
    solid((x,y,h*.5),(2*r,2*r,h),label="Pier")
    for i in range(6):
        a=tau*i/6
        disc(x+.89*r*cos(a),y+.89*r*sin(a),1,.17*r,h-1.48,"Dust",8)
    for z in (.35,1,h-.52,h-.21):
        disc(x,y,z,r*(1.51 if z==.35 else 1.33),.105,"Gold" if z==1 or z==h-.52 else "Chalk",12)
    if spire:
        rod(p+Z*h,p+Z*(h+spire),r*1.11,"Slate",.035,8)
        disc(x,y,h+spire-.35,.085,.88,"Gold",8)
        disc(x,y,h+.1,r*1.19,.16,"Ivory",10)

def rose(p,axis,r):
    u,v,w=basis(axis)
    for k,m,t in [(1,"Chalk",.10),(.88,"Gold",.036),(.32,"Copper",.04),(.19,"Ivory",.058)]:
        ring(p,w,r*k,r*t,m)
    for i in range(12):
        d=u*cos(i*tau/12)+v*sin(i*tau/12)
        ring(V(p)+d*r*.667,w,r*.172,r*.024,"Ivory",18)
        rod(V(p)+d*.2*r,V(p)+d*r*.52,.029*r,"Gold",n=6)
    for s in (-1,1):
        rod(V(p)+Z*s*r,V(p)+Z*s*r*1.66,.06*r,"Copper")

def paving():
    start("Paving")
    box((0,0,-1.55),(64,54,3),"Mortar")
    solid((0,0,-1.5),(64,54,3),label="Foundation")
    for y in range(-27,27):
        for i in range(33):
            x=-32+2*i-y%2
            a,b=max(x-1,-32),min(x+1,32)
            if b-a>.1:
                box(((a+b)/2,y+.5,-.105),(b-a-.023,.978,.21),choice(stone))
    for s in (-1,1):
        for j in (0,.24):
            box((0,s*(2.75+j),.008),(57,.085,.013),"Gold" if j else "Coal")
            box((s*(2.75+j),0,.008),(.085,31,.013),"Gold" if j else "Coal")
        box((-19,s*10,.01),(.10,14,.02),"Gold")
    finish()

def engine():
    start("Engine")
    for r,z,m in [(8,.03,"Coal"),(7.87,.045,"Umber"),(7.52,.055,"Slate"),(5.95,.066,"Coal"),
                  (5.7,.072,"Ash"),(4.14,.08,"Iron"),(3.35,.09,"Slate"),(2.83,.10,"Gold")]:
        disc(0,0,.016,r,z-.016,m,96)
        ring((0,0,z),Z,r-.09,.04,"Gold",96)
    for i in range(96):
        a=i*tau/96
        d=V((cos(a),sin(a),0))
        box(d*6.79+.065*Z,(1.37 if i%4==0 else .46,.068,.025),"Ivory" if i%4==0 else "Gold",a)
        if i%8==0:
            box(d*4.97+.085*Z,(.86,.86,.028),"Copper",a+pi/4)
            box(d*4.97+.109*Z,(.62,.62,.024),"Coal",a+pi/4)
    solid((0,0,.035),(9,9,.07),label="Dial")
    for j in range(3):
        solid((0,0,.55),(4,2.4,1.1),j*pi/3,"Altar")
    loft((0,0,0),Z,[(0,2.58),(.28,2.48),(.4,2.19),(.73,1.84),(.95,2.18),(1.1,2.19)],"Iron",48)
    for z,r,m in [(.25,2.5,"Copper"),(.38,2.21,"Gold"),(.91,2.12,"Gold"),(1.08,2.21,"Ivory")]:
        ring((0,0,z),Z,r,.092,m,64)
    for i in range(48):
        a=tau*i/48
        d=V((cos(a),sin(a),0))
        rod(d*2.23+.31*Z,d*2+.93*Z,.074,"Gold" if i%2 else "Copper")
        if i%4==0:
            rod(d*1.9+1*Z,d*1.58+1.85*Z,.16,"Gold",.015)
    disc(0,0,1.08,1.75,.06,"Fire")
    c=Z*3.13
    for u,r,m in [((1,0,0),2.13,"Gold"),((.46,1,.47),1.83,"Copper"),((-.37,.7,1),1.58,"Gold"),((1,.33,-.6),1.27,"Iron")]:
        ring(c,u,r,.093,m,72,8)
        ring(c,u,r-.15,.028,"Fire",72)
    for i in range(32):
        d=Y*cos(tau*i/32)+Z*sin(tau*i/32)
        rod(c+2*d,c+(2.63 if i%4==0 else 2.31)*d,.087,"Gold",.012)
    loft(c,Z,[(.8*sin(i*pi/16),.8*cos(i*pi/16)) for i in range(-8,9)],"Light",28)
    for s in (-1,1):
        solid((0,s*2,2.47),(.36,.38,3.2),label="Axis")
        solid((0,0,3.12),(1.31,1.31,1.42),label="Sun")
        data["lights"].append(((s*1.3,0,2.9),"Fire",280,8))
    finish()


def banner(p,a,h):
    u=V((cos(a),sin(a),0))
    v=Z.cross(u)
    rod(p-u*1.21,p+u*1.21,.063,"Gold")
    for i in range(12):
        for j in range(12):
            def pt(k,l):
                x=k/6-1
                return p+x*u+v*(.13*sin(k*1.8+l*.26)+.32*sin(l*.27))-Z*((h-.9*abs(x))*l/12)
            mesh([pt(i,j),pt(i+1,j),pt(i+1,j+1),pt(i,j+1)],[(0,1,2,3)],
                 "Gold" if i in (0,11) or j in (1,11) or (i in (5,6) and j<8) or j==5 and 2<i<9 else "Velvet")

def nave():
    start("Nave")
    # Open to the sea, with gates on both sides between the columns.
    pts=[]
    for i in range(12):
        a=tau*(i+.5)/12
        p=V((12*cos(a),12*sin(a),0))
        pts.append(p)
        h=6.8 if p.x<4 else 4.8
        pier(p.x,p.y,h,.59,R(3.2,5.7) if p.x<4 else R(.8,2.1))
        if p.x<0:
            banner(p*.943+Z*6.4,a+pi/2,4.2)
        lamp(*(p*.888))
    for i,p in enumerate(pts):
        q=pts[(i+1)%12]
        if p.x<5 and q.x<5:
            arch(p,q,6.72,4.17,.72,1.2)
            if i%3==2:
                rose((p+q)*.5+8.4*Z,p+q,1.28)
    finish()
    start("Chancel")
    # West end. A clock open to the sky, and two flanking cathedral towers.
    box((-30,0,2),(3.6,48,4),"Slate",block=True)
    for y in (-24,-18,-12,-6,6,12,18,24):
        pier(-28,y,12 if abs(y)==6 else 8,.84,6 if abs(y)==6 else 3.3)
        if y not in (-6,24):
            arch((-28,y,0),(-28,y+6,0),8,4.8,.7,1.3)
        if abs(y)==6:
            for k in (-1,1):
                pier(-30,y+k*1.72,16,.49,5)
            loft((-30,y,0),Z,[(4,2.31),(14,2.31),(14.5,2.71),(15,2.71),(15.4,2.31)],"Slate",8)
            for z in (6,11,14,15.3):
                disc(-30,y,z,2.68,.22,"Chalk",8)
            rod((-30,y,15.4),(-30,y,25),2.65,"Iron",.03,8)
            for j in (-1,0,1):
                box((-27.83,y+.86*j,12.5),(.15,.35,2.5),"Fire")
    arch((-28,-6,0),(-28,6,0),12,7.5,1.04,1.86)
    rose((-28,0,11.1),X,5.66)
    for y in (-3,-1.5,0,1.5,3):
        box((-28.96,y,5),(.38,.25,3.8),"Gold")
    for y in (-9,9):
        banner(V((-27.36,y,9)),pi/2,6)
    finish()

def sea_wall():
    start("Quay")
    for side in (-1,1):
        for i in range(16):
            x=-30+i*4
            y=26.6*side
            box((x,y,.4),(4,.8,.8),"Ash",block=True)
            box((x,y,.815),(3.99,.88,.15),"Chalk")
            if i%2==1:
                pier(x,y,2.72,.37,.76)
        # Benches in the arcade.
        for x in (-18,-12,12,18):
            for y in (side*9.75,):
                box((x,y,.58),(3,.84,.22),"Umber")
                box((x,y+side*.36,.93),(3,.17,.73),"Iron")
                solid((x,y,.59),(3,.84,1.18),label="Pew")
                for dx in (-1.17,1.17):
                    box((x+dx,y,.26),(.28,.75,.52),"Dust")
    for i in range(-9,10):
        x=31.46
        y=i*2.85
        box((x,y,.19),(.71,2.84,.38),"Slate",block=True)
        for z in (.55,1.12):
            rod((x,y-1.43,z),(x,y+1.43,z),.055,"Gold")
        for j in range(-3,4):
            disc(x,y+.407*j,.32,.042,.93,"Iron",6)
        if i%2==0:
            box((x,y,.68),(.9,.9,1.36),"Ash",block=True)
            lamp(x,y,1.36,power=23)
    for s in (-1,1):
        solid((0,27.2*s,24),(68,.48,52),label="Sea limit")
        solid((32.21*s,0,24),(.5,56,52),label="Sea limit")
        for j in range(4):
            y=s*(5.6+5.55*j)
            h=7 if j<2 else 3.4
            pier(28,y,h,.61,R(1.7,4))
            if j==0:
                arch((28,y,0),(28,y+s*5.55,0),7,3.48,.62,1)
                rose((28,y+s*2.775,8.3),X,1.11)
    finish()

def aqueduct():
    start("Lock")
    # Maintenance path from the low sluice to the sea steps.
    y=-19
    box((0,-22.46,4.5),(53,.96,9),"Slate",block=True)
    for j in range(-6,7):
        x=j*4
        pier(x,-23.12,9.54,.51,R(1.4,4.1))
        for z in (.32,1,2.8,6.52,8.69):
            box((x,-21.969,z),(3.97,.05,.14),"Copper" if z==2.8 else "Ash")
        for z in (3.5,4.25,5,5.75):
            for k in (-1,1):
                box((x+k*.997,-21.965,z),(1.97,.04,.725),choice(stone))
        if j<6:
            arch((x,-22,0),(x+4,-22,0),7,3.46,.44,.5)
    # Powered gate with 1.16 m of daylight under the counterweight.
    for side in (-1,1):
        pier(-19,y+side*2.51,4.4,.58,2)
        lamp(-19.95,y+side*2.51,0,"Jade")
    arch((-19,y-2.51,0),(-19,y+2.51,0),4.4,3,.54,.92)
    box((-19,y,2.63),(1.62,4.5,2.94),"Iron",block=True)
    for x in (-19.84,-18.16):
        for j in range(-4,5):
            box((x,y+j*.47,2.62),(.09,.14,2.85),"Copper")
        for z in (1.26,3.93):
            box((x,y,z),(.14,4.5,.105),"Jade")
        rose((x,y,2.69),X,1.06)
    # Broken spans. A continuous flush wall serves both the easy and long gap.
    for x1,x2,h in [(-14,-10,1.42),(-10,-6,2.84),(-2.6,4,2.84),(11.5,17,2.84)]:
        x=(x1+x2)/2
        width=x2-x1
        box((x,-19.52,h/2),(width,4.9,h),"Ash",block=True)
        box((x,-19.52,h-.165),(width+.02,4.93,.33),"Chalk")
        for dx in (x1+.14,x2-.14):
            box((dx,-19.5,h+.012),(.19,4.78,.025),"Jade")
        for j in range(2):
            p=x1+.4+j*(width-.8)
            box((p,-17.035,h*.5),(.42,.27,h),"Slate")
            lamp(p,-16.88,h,"Jade",18)
        for j in range(int(width)):
            disc(x1+j+.48,-17,.06,.085,h-.35,"Gold",8)
        box((x,-17,h-.45),(width,.17,.17),"Copper")
    for i in range(16):
        h=(16-i)*2.84/17
        box((17.23+i*.46,-19.52,h/2),(.46,4.9,h),choice(stone),block=True)
        box((17.02+i*.46,-19.52,h+.007),(.045,4.9,.014),"Gold")
    # Recovery ladder on a broken trestle below the jump line.
    box((9.34,-18,1.42),(.29,1.59,2.84),"Slate",block=True)
    for y in (-18.57,-17.43):
        disc(9.51,y,0,.06,2.93,"Gold")
    for j in range(10):
        rod((9.53,-18.55,.22+j*.277),(9.53,-17.45,.22+j*.277),.05,"Jade",n=8)
    # Bar hangs from a pair of short cranes over the long gap.
    for y in (-20.6,-16.98):
        box((5.4,y,3.36),(.22,.28,6.72),"Iron",block=True)
        lamp(5.4,y,6.72,"Jade",24)
        rod((5.4,y,4.97),(3.52,y,2.84),.104,"Copper")
    rod((5.4,-20.6,5.84),(5.4,-16.98,5.84),.09,"Gold")
    for y in (-19.8,-18):
        ring((5.4,y,5.84),Y,.122,.05,"Jade")
    for x in (-19,-9,0,8,15,23):
        for j in (-1,1):
            box((x,-14+j*.34,.014),(1,.105,.023),"Gold",j*pi/4)
    # High anchors over the arcade for the grapple line.
    for x in (-9,1,14):
        rod((x,-22,8.47),(x,-18.9,8.47),.105,"Copper")
        rod((x,-22,6.91),(x,-19.24,8.47),.11,"Gold")
        disc(x,-18.93,7.67,.55,.79,"Iron",8)
        solid((x,-18.93,8.04),(.95,.95,.86),label="Grapple")
        ring((x,-18.93,7.71),Z,.57,.09,"Jade")
    finish()

def gallery():
    start("Gallery")
    # Sheltered gallery and firing court. Keep central approach clear.
    for x in range(-24,25,6):
        pier(x,15,5.9,.58,3.87)
        if x<24:
            arch((x,15,0),(x+6,15,0),5.9,3.9,.62,.94)
        lamp(x,14,0)
        if x%12==0:
            banner(V((x,14.38,5.54)),0,3.8)
    for x in (-21,-15,-9):
        box((x,20.5,6.06),(6,11,.54),"Umber",block=True)
        for j in range(-2,3):
            box((x+j,20.5,5.78),(.21,11,.35),"Iron")
        lamp(x,24.7,0)
    for i in range(7):
        x=-24+8*i
        box((x,26.45,2.46),(7.97,1.04,4.92),"Slate",block=True)
        ring((x,25.89,3.2),Y,1,.09,"Gold")
    box((25,20.7,3.25),(1.3,11,6.5),"Slate",block=True)
    for y in (17,20.5,24):
        banner(V((24.28,y,6.21)),pi/2,5.66)
    for x,y in [(0,18),(6,20.75),(16,23.5)]:
        ring((x,y,.03),Z,1.04,.037,"Gold")
        ring((x,y,.03),Z,1.22,.037,"Copper")
    box((-5,20.5,.012),(.16,10,.021),"Gold")
    for x in (-20,-17,-14,-11):
        disc(x,24,.01,1.05,.26,"Iron")
        ring((x,24,.25),Z,1.01,.056,"Gold")
    finish()


def rock(p,w,d,h,m,n=7):
    vs=[]
    for z,r in [(-.48,.82),(.12,1),(.48,.58)]:
        for i in range(n):
            a=tau*i/n
            f=R(.76,1.15)
            vs.append((p[0]+w*r*cos(a)*f,p[1]+d*r*sin(a)*f,p[2]+h*(z+R(-.12,.12))))
    mesh(vs,[(i,j,j+n,i+n) for row in (0,n) for i in range(row,row+n)
             for j in (row+(i+1-row)%n,)]+[tuple(range(n*2,n*3)),tuple(reversed(range(n)))],m)

def tree(x,y,h):
    def branch(p,d,r,level):
        q=p+d
        rod(p,q,r,"Mortar",r*.6,7)
        if level>0:
            for j in range(3):
                a=tau*j/3+R(-.7,.7)
                branch(q,d*.42+V((cos(a),sin(a),R(.1,1.4)))*h*.158,r*.54,level-1)
        else:
            for j in range(4):
                size=h*R(.052,.118)
                c=q+V((R(-.74,.74),R(-.74,.74),R(-.48,.48)))
                m=choice(["Rust","Honey","Honey","Olive"])
                rock(c,size*.85,size*.8,size*.79,m)
                for _ in range(28):
                    a=R(0,tau)
                    d=V((cos(a),sin(a),R(-.61,.61)))
                    v=d.cross(Z)*R(.08,.27)
                    p=c+d*size*R(.63,1.02)
                    e=V((0,0,R(-.18,.18)))
                    mesh([p-d*.32,p+v+e,p+d*.32,p-v+e],[(0,1,2),(0,2,3)],choice([m,m,"Honey","Rust"]))
    branch(V((x,y,0)),V((.3,.12,h*.36)),h*.063,3)
    solid((x,y,h*.24),(.85,.85,h*.48),label="Tree")

def garden():
    start("Court")
    beds=[(-18,-6,4,2.25),(-18,6,4,2.25),(6,-7,2.75,2.66),(6,7,2.75,2.66),
          (19,-6.1,5,2.68),(19,6.1,5,2.68),(-6,7,2.5,2.6),(-6,-7,2.5,2.6)]
    for j,(x,y,w,d) in enumerate(beds):
        box((x,y,.087),(w*2,d*2,.18),"Leaf")
        solid((x,y,.12),(w*2,d*2,.24),label="Bed")
        for s in (-1,1):
            box((x,y+s*d,.11),(2*w,.18,.25),"Chalk")
            box((x+s*w,y,.11),(.18,2*d,.25),"Chalk")
        if j not in (4,5):
            for v in (-1,1):
                a=x+v*w*.64
                box((a,y,.72),(.29,.75,1.27),"Ash",block=True)
                rod((a-.14,y,1.36),(a+.14,y,1.36),.38,"Ash",n=12)
                ring((a+.16,y,1.29),X,.212,.034,"Gold")
        else:
            for i in range(4):
                a=x+2.64*i-4
                lamp(a,y,.12,power=14)
    for x in (-24,-14,14,24):
        for y in (-4,4):
            box((x,y,.49),(.95,.95,.98),"Umber",block=True)
            box((x,y,1),(1.1,1.1,.14),"Chalk")
            lamp(x,y,1.06)
    for i in range(75):
        a=R(0,tau)
        r=R(2.48,3.33)
        x,y=cos(a)*r,sin(a)*r
        h=R(.11,.47)
        disc(x,y,.1,.073,h,"Ivory",8)
        rod((x,y,h+.1),(x+.017,y,h+.26),.044,"Light",.005,6)
    finish()
    start("Orchard")
    for x,y,h in [(-18,6,10),(-19,-6,8.3),(18,-6,9.1),(21,6,7.5)]:
        tree(x,y,h)
    for x,y in [(-24,9),(-24,-10),(25,9),(25,-10),(-13,11),(14,11),(14,-11)]:
        for j in range(3):
            a,b=x+R(-1,1),y+R(-.7,.7)
            h=R(4.3,8.6)
            disc(a,b,0,.204,2.42,"Mortar")
            for k in range(5):
                rock((a,b,h*(.34+k*.13)),.84-k*.108,.9-k*.12,h*.37,"Leaf")
    finish()
    for index in range(2):
        start("Garden"+str(index))
        for x,y,w,d in beds[index::2]:
            for i in range(int(48*w*d)):
                p=V((x+R(-w,w),y+R(-d,d),.164))
                a=R(0,tau)
                v=V((cos(a),sin(a),0))
                u=Z.cross(v)
                h=R(.16,.63)
                for vec in (u,-u,v):
                    mesh([p-v*.06,p+v*.06,p+vec*.19+Z*h],[(0,1,2)],choice(["Olive","Fern","Leaf"]))
                if i%3==0:
                    t=p+Z*(h+.095)
                    rod(p,t,.013,"Leaf",n=3)
                    for j in range(5):
                        a=j*tau/5
                        q=V((cos(a),sin(a),0))
                        b=Z.cross(q)
                        mesh([t,t+q*.088-b*.056+.045*Z,t+q*.15+.105*Z,t+q*.088+b*.056+.04*Z],
                             [(0,1,2,3)],"Petal" if i%4 else "Pollen")
        for i in range(580):
            x,y=R(-26,27),R(-16,14)
            if x*x+y*y>68:
                p=V((x,y,.037))
                mesh([p,p+.11*X+.05*Y,p+.16*X,p+.06*X-.042*Y],[(0,1,2,3)],choice(["Honey","Rust"]))
        finish()

def cable(p,q,sag,r,m="Iron",segs=24):
    p,q=V(p),V(q)
    last=p
    for j in range(1,segs+1):
        t=j/segs
        v=p.lerp(q,t)-Z*(sag*4*t*(1-t))
        rod(last,v,r,m,n=6)
        last=v

def pinnacle(p,r,h,mat="Slate"):
    loft(p,Z,[(0,r*1.15),(.1*h,r*1.15),(.12*h,r),(.18*h,r),(.22*h,r*1.09),
              (.49*h,r*.52),(.51*h,r*.62),(.82*h,r*.14),(h,.025)],mat,8)
    for i in range(8):
        d=X*cos(i*pi/4)+Y*sin(i*pi/4)
        rod(p+d*r*1.09+Z*h*.22,p+Z*h,r*.07,"Copper",.025,6)
    for f,scale in ((.12,1.19),(.5,.6),(.81,.18)):
        ring(p+Z*h*f,Z,r*scale,r*.065,"Gold",16)
    disc(p.x,p.y,p.z+h-.17,.057,h*.098,"Gold",6)

def leaf(p,tip,width,lift,mat,steps=4,curl=.04,vein=False):
    # Cambered lanceolate lamina, curled along its midrib.
    d=tip-p
    side=d.cross(lift).normalized()
    up=side.cross(d).normalized()
    vs=[p]
    for j in range(1,steps):
        t=j/steps
        arch=sin(pi*t)
        w=width*arch**.7*(1.28-.57*t)
        core=p+d*t+lift*arch
        vs.extend([core-side*w+up*curl*arch,core,core+side*w+up*curl*arch])
    vs.append(tip)
    fs=[(0,1,2),(0,2,3)]
    for i in range(1,len(vs)-4,3):
        fs.extend([(i,i+3,i+4,i+1),(i+1,i+4,i+5,i+2)])
    fs.extend([(-4+len(vs),len(vs)-1,len(vs)-3),(len(vs)-3,len(vs)-1,len(vs)-2)])
    mesh(vs,fs,mat)
    if vein:
        for i in range(2,len(vs)-3,3):
            rod(vs[i],vs[i+3],.0026,"Fern",n=3)

def fritillary(p,h,tone):
    a=R(0,tau)
    fall=V((cos(a),sin(a),0))
    mid=p+Z*h*.64+fall*.043
    top=p+Z*h+fall*.11
    rod(p,mid,.009,"Moss",.006,5)
    rod(mid,top,.006,"Fern",.005,5)
    for s in (-1,1):
        d=fall*s
        f=p.lerp(mid,.54+s*.2)
        leaf(f,f+d*.145+Z*.116,.039,Z*.08,"Fern",5,.012)
    # Two offset whorls with open centres and amber stamens.
    u,v,w=basis(Z+fall*R(.4,1.51))
    r=R(.077,.124)
    for i in range(10):
        t=tau*i/10
        d=u*cos(t)+v*sin(t)
        k=i%2
        side=w.cross(d)
        petal=[]
        quads=[]
        for j in range(8):
            f=j/7
            for g in range(5):
                y=g/2-1
                breadth=.39*(.12+.88*sin(pi*f*.83)**.84)
                extension=(1-k*.24)*f*(1-.19*y*y*f**4)
                height=f*(.38+k*.38)+.21*sin(f*pi*1.38)*(-1 if not k else -.51)+.13*y*y*sin(f*pi)
                petal.append(top+r*(d*extension+side*y*breadth+w*height))
                idx=5*j+g
                if j*g:
                    quads.append((idx-6,idx-1,idx,idx-5))
        mesh(petal,quads,tone if k else "Milk")
        rod(top,top+d*.022+w*.048,.004,"Pollen",.006,4)
    rod(top-w*.028,top+w*.037,.024,"Anther",.021,8)

def botany():
    random.seed(256)
    for name in ["Vigil","Bracken","Asphodel"]:
        start(name)
        for j in range(62):
            p=V((R(-.87,.87),R(-.86,.86),0))
            for k in range(7):
                a=R(0,tau)
                d=X*cos(a)+Y*sin(a)
                leaf(p,p+d*R(.14,.31)+Z*R(.052,.33),R(.011,.032),Z*R(.05,.164),
                     choice(["Leaf","Moss","Fern","Sage"]),3,.007)
            if name=="Vigil" and j%2:
                fritillary(p,R(.35,.61),choice(["Petal","Lilac","Milk"]))
            if name=="Bracken" and j%6==0:
                for k in range(4):
                    a=tau*(k+R(-.22,.22))/4
                    d=X*cos(a)+Y*sin(a)
                    last=p
                    for l in range(1,12):
                        f=l/11
                        core=p+d*f*.43+Z*(sin(f*2.3)*.44)
                        rod(last,core,.004,"Moss",n=3)
                        for s in (-1,1):
                            q=core+(d*.049+s*Z.cross(d)*.133)*(1-f*.78)
                            leaf(core,q+Z*.034,.021*(1-f*.66),Z*.019,"Sage" if l>8 else "Fern",3,.004)
                        last=core
            if name=="Asphodel" and j%3==1:
                h=R(.54,1.12)
                tip=p+Z*h+d*.11
                rod(p,tip,.009,"Fern",.004,4)
                for k in range(13):
                    a=2.4*k
                    f=V((cos(a),sin(a),0))
                    q=tip-(13-k)*.024*Z
                    r=.052-.0024*k
                    v=q+f*r-Z*.027
                    rod(q,v,.009,"Sage",n=4)
                    loft(v,f*.35-Z,[(0,r*.32),(.026,r*.58),(.056,r*.31),(.065,r*.55)],
                         "Lilac" if k<6 else "Milk",6)
        finish()

def memorials():
    for j,name in enumerate(["Reliquary","Requiem","Sisters"]):
        start(name)
        for z,w,t,h,m in [(0,1.31,.84,.15,"Mortar"),(.15,1.21,.72,.13,"Dust"),(.28,1.12,.64,.085,"Umber"),
                          (.365,1.02,.58,.16,"Slate"),(.525,1.09,.64,.048,"Ivory")]:
            box((0,0,z+h/2),(t,w,h),m)
        for s in (-1,1):
            p=V((-.1,s*.397,.56))
            loft(p,Z,[(0,.116),(.09,.112),(.12,.079),(.69,.079),(.73,.097),(.79,.101)],"Chalk",8)
            for z in (.09,.71):
                ring(p+Z*z,Z,.096,.014,"Gold",12)
        if j==0:
            box((0,0,.953),(.34,.82,.79),"Ash")
            rod((-.17,0,1.33),(.17,0,1.33),.406,"Ash",n=36)
            arch((0,-.48,0),(0,.48,0),1.33,.63,.12,.51,"Chalk")
            rose((-.208,0,1.27),X,.267)
            for z,w in [(.695,.16),(.745,.194),(.791,.168),(.878,.099)]:
                box((-.174,0,z),(.016,w*2,.018),"Copper")
            for s in (-1,1):
                pinnacle(V((0,s*.473,1.33)),.113,.49)
        if j==1:
            box((0,0,.968),(.3,.7,.814),"Slate")
            o=V((-.205,0,1.495))
            for r,t,m in ((.467,.07,"Ash"),(.419,.027,"Ivory"),(.292,.017,"Gold")):
                ring(o,X,r,t,m)
            for k in range(8):
                a=tau*k/8
                d=Y*cos(a)+Z*sin(a)
                rod(o+d*.16,o+d*.414,.038,"Chalk")
            loft(o-Z*.86,Z,[(0,.012),(.46,.067),(.71,.045),(.82,.128),(.96,.062),(1.56,.014)],"Gold",8)
            ring(o,X,.131,.033,"Copper")
            for k in (-1,1):
                rod(o+k*Y*.116,o+k*Y*.61,.044,"Ivory",.018)
        if j==2:
            box((0,0,.944),(.26,.89,.762),"Ash")
            for s in (-1,1):
                p=V((-.118,s*.198,.55))
                arch(p-.18*Y,p+.18*Y,.76,.36,.046,.22,"Ivory")
                for t in [-1,1]:
                    disc(p.x,p.y+.18*t,p.z,.03,.76,"Chalk",8)
                ring(p+Z*.697-.026*X,X,.117,.03,"Gold",24)
                rod(p+Z*.181-.027*X,p+Z*.637-.027*X,.022,"Copper")
                for q in range(4):
                    box(p+Z*(.11+.056*q)-X*.022,(.028,.22-.024*q,.02),"Iron")
            arch((0,-.47,0),(0,.47,0),1.29,.81,.12,.35,"Dust")
            ring((0,0,1.701),X,.159,.043,"Gold")
        # Ivy trails from a crevice in the edge moulding.
        for s in (-1,1):
            p=V((-.212,s*.434,1.374))
            for k in range(16):
                q=p+V((-.01*sin(k*.3),s*.042*cos(k*.5+j),-.074))
                rod(p,q,.009,"Moss",n=4)
                d=Y*.083*(-1)**k
                leaf(q,q+d-X*.04-Z*.087,.05,-X*.027,"Fern" if k%3 else "Sage",4,.017)
                p=q
        finish()

def willow():
    start("Willow")
    random.seed(131)
    def limb(a,delta,thick,level):
        b=a+delta
        last=a
        sway=V((R(-1,1),R(-1,1),R(-.23,.23)))*delta.length*.12
        for k in range(1,5):
            t=k/4
            q=a.lerp(b,t)+sway*sin(pi*t)
            rod(last,q,thick*(1-.49*(t-.25)),choice(["Bark","Bark","Mortar"]),thick*(1-.49*t),8)
            last=q
        if level:
            phase=R(0,tau)
            for i in range(4 if level==3 else 3):
                t=i*tau/(4 if level==3 else 3)+phase+R(-.42,.42)
                d=V((cos(t),sin(t),R(-.64,.12) if level==1 else R(.04,1.2)))
                limb(b,delta*.4+d*level*.61,thick*.5,level-1)
        else:
            for j in range(7):
                end=b+V((R(-.75,.75),R(-.74,.74),R(-.35,.55)))
                rod(b,end,.022,"Bark",.01,5)
                h=R(.85,3.21)
                p=end
                for k in range(12):
                    q=end+V((.29*sin(k*.32),.085*k/12,-h*(k+1)/12))
                    rod(p,q,.009,"Moss",.005,3)
                    for s in (-1,1):
                        d=V((s*R(.04,.22),R(-.17,.17),-R(.13,.43)))
                        leaf(p,p+d,.047,Z*.055,choice(["Wheat","Sage","Wheat","Honey","Sage"]),3,.011)
                    p=q
    limb(V((0,0,-.063)),V((-.33,.06,2.42)),.484,3)
    for k in range(12):
        d=V((cos(k*tau/12),sin(k*tau/12),0))
        rod(Z*.93+d*.23,d*R(.82,1.36)-Z*.07,.21,"Bark",.056,7)
    finish()

def marionette():
    # This piece is authored at the origin, looking down -X. None of the
    # pivots depend on level coordinates. Keep the source model untouched.
    from mathutils import Matrix
    import hashlib
    source=ROOT.parent/"CharacterPrototypes"/"Wick_v2.blend"
    if not source.exists():
        source=OUT/"Wick_v2.blend"
    digest="2a00bef3ee678a8a6e59bd00c641e1d20c87152b0ad644c731071b9b147d6f5f"
    if not source.exists():
        source=ROOT.parents[2]/".git"/"lfs"/"objects"/digest[:2]/digest[2:4]/digest
    if not source.exists() or hashlib.sha256(source.read_bytes()).hexdigest()!=digest:
        raise FileNotFoundError("Supply the earless Wick_v2.blend from e288f0e in Saved/Tidewake")
    with bpy.data.libraries.load(str(source)) as (src,dst):
        dst.objects=["Wick_v2"]
    model=dst.objects[0]
    obj=model.data
    start("Effigy")
    slots=[]
    for i,m in enumerate(obj.materials):
        k="Wick%02d"%i
        color="".join("%02X"%round(c**(1/2.2)*255) for c in m.diffuse_color[:3])
        swatches(k,color,.34 if i in (7,9,10,11,14) else .64,.61 if i in (3,4,5,7,10) else .1)
        mats[k]=bpy.data.materials.new(k)
        slots.append(k)
    # Rigid articulation around Manny's pivots. The wrists carry the weight.
    groups=[g.name for g in model.vertex_groups]
    joints={}
    for s,side in [(-1,"_r"),(1,"_l")]:
        joints["Arm"+side]=(V((s*.1901,.0256,1.4358)),Matrix.Rotation(-s*(.74 if s<0 else .48),3,"Y"))
        joints["Leg"+side]=(V((s*.0997,-.0255,.9354)),Matrix.Rotation(.13*s,3,"X"))
    joints["Visage"]=(V((0,.0157,1.528)),Matrix.Rotation(.147,3,"X") @ Matrix.Rotation(-.08,3,"Y"))
    def pose(v,key=""):
        if key in joints:
            origin,rot=joints[key]
            v=origin+rot@(v-origin)
        return V((v.y,v.x,v.z+.82))
    points.extend(pose(v.co,groups[v.groups[0].group] if v.groups else "") for v in obj.vertices)
    for p in obj.polygons:
        faces.append(tuple(reversed(p.vertices[:])))
        uvs.append(None)
        keys.append(slots[p.material_index])
    finish()
    start("Loom")
    random.seed(911)
    loft((0,0,0),Z,[(0,2.78),(.14,2.78),(.18,2.48),(.28,2.33),(.32,2.17)],"Slate",64)
    disc(0,0,.32,1.92,.035,"Coal",64)
    for r,m in [(2.7,"Gold"),(2.59,"Copper"),(2.19,"Gold"),(1.91,"Gold"),(1.61,"Ivory"),(1.03,"Thread"),(.91,"Copper")]:
        ring((0,0,.155 if r>2.5 else .353),Z,r,.033,m,64)
    for j in range(48):
        a=j*tau/48
        d=V((cos(a),sin(a),0))
        rod(d*1.09+.36*Z,d*1.57+.36*Z,.02,"Gold",.011)
        if j%3==0:
            ring(d*1.32+.365*Z,Z,.22,.019,"Copper",18)
        if abs(d.y)>.58 or d.x>.58:
            for k in range(2):
                p=d*R(1.66,2.06)+Z*.34
                h=R(.09,.37)
                disc(*p,.052,h,"Ivory",8)
                rod(p+Z*h,p+Z*(h+.105),.032,"Light",.003,6)

    # Backplate and nimbus. The radial fingers support a black velvet screen.
    hub=V((.76,0,2.42))
    rod(hub,hub+.16*X,1.74,"Coal",n=64)
    for r,t,m in [(1.84,.08,"Gold"),(1.73,.044,"Thread"),(1.51,.04,"Copper"),
                  (.97,.03,"Gold"),(.71,.019,"Thread"),(.63,.021,"Copper")]:
        ring(hub-.06*X,X,r,t,m,72)
    for i in range(36):
        a=tau*i/36
        d=Y*cos(a)+Z*sin(a)
        rod(hub-.062*X+d*.73,hub-.062*X+d*(1.68 if i%3 else 1.91),.021,"Copper",.014)
        if i%3==0:
            ring(hub-.09*X+1.27*d,X,.248,.036,"Gold",24)
            ring(hub-.08*X+1.27*d,X,.17,.011,"Thread",24)
    for s in (-1,1):
        p=V((.15,s*2.13,.25))
        loft(p,Z,[(0,.48),(.53,.4),(.6,.32),(1,.32),(1.08,.26),(4.1,.26),
            (4.3,.38),(4.6,.32),(4.8,.25),(5.08,.33)],"Iron",12)
        for j in range(8):
            d=X*cos(j*pi/4)+Y*sin(j*pi/4)
            rod(p+d*.25+Z,p+d*.25+4.12*Z,.033,"Copper",n=6)
        for z in [.11,.58,.95,1.12,4.1,4.27,4.6,5]:
            ring(p+Z*z,Z,.37 if z!=.11 else .46,.048,"Gold",12)
        pinnacle(p+Z*5.07,.376,2.36)
        rod(hub+Y*s*1.79,p+Z*2.17,.135,"Copper")
        cable(p+Z*5.48,V((0,0,6.51)),.47,.039,"Gold")
        cable(p+Z*4.9,V((0,0,6.21)),.67,.021)
        for j in range(4):
            end=V((-.22,s*(1.36+.21*j),1.3+.53*j))
            rod(end,V((-.22,end.y,5.07)),.012,"Gold")
            loft(end,Z,[(-.36,.008),(-.17,.08),(-.1,.074),(0,.05)],"Copper",8)
            ring(end-Z*.099,Z,.079,.013,"Thread",12)
    arch((.15,-2.13,0),(.15,2.13,0),5.04,2.24,.28,.51,"Iron")
    # Crossed brass yoke, axle, drums, gears and drop wires.
    box((0,0,5.05),(.24,4.39,.18),"Copper")
    box((0,0,5.14),(2.18,.16,.17),"Gold")
    for z in (4.91,5.19):
        rod((-.12,-2.27,z),(-.12,2.27,z),.046,"Gold")
    for i in (-1,0,1):
        v=V((-.09,i*.69,5.56 if i else 6.01))
        r=.33 if i else .57
        for k in range(18):
            d=Z*cos(k*tau/18)+Y*sin(k*tau/18)
            rod(v+d*r,v+d*r*1.18,.047,"Gold")
            if not k%3:
                rod(v,v+d*r,.035,"Copper")
        ring(v,X,r,.064,"Gold",36)
        ring(v,X,r*.8,.022,"Thread",36)
        rod(v-.18*X,v+.29*X,.11,"Gold")
    disc(0,0,4.78,.145,2.49,"Iron")
    for s,side in [(-1,"_r"),(1,"_l")]:
        arm="Arm"+side
        hand=pose(V((s*.4777,-.157,1.0447)),arm)
        elbow=pose(V((s*.3501,.0191,1.2089)),arm)
        ankle=pose(V((s*.1409,.0098,.0824)),"Leg"+side)
        for pt,d,r,f in [(hand,hand-elbow,.046,1.23),(elbow,elbow-hand,.064,.7),
                         (ankle,Z,.065,1.63)]:
            for j in (-1,0,1):
                ring(pt+d.normalized()*.016*j,d,r+.008,.009,"Gold" if j else "Thread",24)
            if pt==ankle:
                # Knee guide keeps the leg line clear of the mantle and wrists.
                knee=pose(V((s*.1233,-.0261,.5027)),"Leg"+side)+V((-.11,s*.05,0))
                collar=pose(V((s*.1233,-.0261,.5027)),"Leg"+side)
                ring(collar,Z,.081,.009,"Gold",24)
                rod(collar,knee,.013,"Copper")
                rod(pt,knee,.008,"Thread")
                pt=knee
                ring(knee,X,.031,.008,"Gold",16)
            end=V((-.1,f*s,4.93))
            disc(end.x,end.y,end.z-.06,.088,.24,"Gold",10)
            ring(end-.106*Z,X,.067,.015,"Copper",16)
            rod(pt,end-.16*Z,.008,"Thread",n=6)
        rod((.036,s*.17,2.297),(.02,s*.33,5.05),.008,"Thread",n=6)
        ring((0,s*.071,2.566),X,.041,.011,"Gold",16)
        rod((0,s*.071,2.566),(0,s*.1,4.85),.007,"Thread",n=6)
    finish()

def save_loom():
    # A single portable Blender scene, also exported as two co-origin meshes
    # so the effigy can be replaced independently of the suspension frame.
    if only and not {"Effigy","Loom"}.issubset(only):
        return
    kit=bpy.data.scenes.new("The suspended")
    for name in ("SM_TW_Effigy","SM_TW_Loom"):
        obj=bpy.data.objects[name]
        kit.collection.objects.link(obj)
        for mat in obj.data.materials:
            h,rough,metal,power=palette[mat.name]
            mat.diffuse_color=tuple((c/255)**2.2 for c in bytes.fromhex(h))+(1,)
            mat.metallic=metal
            mat.roughness=rough
            if power:
                mat.use_nodes=True
                socket=mat.node_tree.nodes.get("Principled BSDF").inputs
                socket["Emission Color"].default_value=mat.diffuse_color
                socket["Emission Strength"].default_value=power
    kit.world=bpy.data.worlds.new("Vesper")
    kit.world.color=(.012,.014,.033)
    for i,(p,col,energy) in enumerate([((-2,1.5,3.4),(1,.65,.36),180),((-.8,-2,4.7),(.46,.58,1),246),((.49,.36,2.8),(1,.28,.09),42)]):
        key=bpy.data.lights.new("Lantern "+str(i),"POINT")
        key.energy=energy
        key.color=col
        key.shadow_soft_size=.42
        a=bpy.data.objects.new(key.name,key)
        kit.collection.objects.link(a)
        a.location=p
    camera=bpy.data.objects.new("Suspension",bpy.data.cameras.new("Portrait"))
    camera.location=(-10.4,1.9,2.2)
    camera.rotation_euler=(V((0,0,3.74))-camera.location).to_track_quat("-Z","Y").to_euler()
    kit.collection.objects.link(camera)
    kit.camera=camera
    kit.render.engine="BLENDER_EEVEE"
    kit.render.resolution_x=1100
    kit.render.resolution_y=1600
    camera.data.lens=42
    bpy.context.window.scene=kit
    bpy.data.scenes.remove(scene)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=="VIEW_3D":
                space=area.spaces.active
                space.overlay.show_overlays=False
                space.shading.color_type="MATERIAL"
                space.region_3d.view_perspective="CAMERA"
    bpy.data.orphans_purge(do_recursive=True)
    bpy.context.preferences.filepaths.file_preview_type="NONE"
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/"WickLoom.blend"),compress=True,copy=True)

def skerry(p,w,d,h,m,crags):
    # Layered shale shelves around the base of an eroded basalt spine.
    n=23
    v=[]
    phase=R(0,tau)
    slope=R(-.42,.43)
    ribs=[R(.76,1.14) for _ in range(n)]
    profile=[(-.26,1.12),(.02,1.04),(.09,.81),(.29,.63),(.32,.59),(.65,.54),(.69,.46),(.94,.35),(1,.27)]
    for j,(f,extent) in enumerate(profile):
        for i in range(n):
            a=tau*i/n
            k=extent*ribs[i]*R(.94,1.06)
            z=f+(.13*sin(a*2+phase)+.13*cos(a)+R(-.04,.04))*max(f,.08)
            v.append(p+V((w*(k*cos(a)+slope*f),d*k*sin(a),z*h)))
    fs=[]
    for j in range(0,len(v)-n,n):
        for i in range(n):
            a,b=j+i,j+(i+1)%n
            fs.extend([(a,b,b+n),(b+n,a+n,a)])
    top=len(v)
    v.append(p+V((w*slope,0,h*1.044)))
    fs.extend((top-n+i,top-n+(i+1)%n,top) for i in range(n))
    mesh(v,fs,m)
    for j in range(crags):
        a=tau*j/crags
        radius=R(.34,.7)
        rel=R(.63,.98)*max(.13,1.6-1.9*radius)
        v=p+V((w*radius*cos(a),d*radius*sin(a),-1))
        k=min(w,d)*R(.077,.21)
        loft(v,Z+X*(slope*w/h)+Y*R(-.08,.08),
             [(0,k*1.43),(h*rel*.54,k),(h*rel*.9,k*.91),(h*rel,k*.57)],m,6)

def horizon():
    random.seed(112)
    start("Coast")
    for i in range(94):
        a=tau*i/94
        edge=V((32*math.copysign(abs(cos(a))**.52,cos(a)),
                27*math.copysign(abs(sin(a))**.52,sin(a)),-12.5))
        skerry(edge,R(3,7),R(4,8),R(6,9),"Rock",5)
    finish()
    # A sweep of headlands separated by sea channels, framed around the moon path.
    for i,(r,m,count) in enumerate([(155,"Cape",14),(285,"Headland",18),(520,"Strait",23),(885,"Fjord",30)]):
        start("Sound"+str(i))
        for j in range(count):
            a=tau*(j+.13)/count+R(-.14,.14)
            delta=abs(atan2(sin(a-.43),cos(a-.43)))
            if delta<.35-i*.055 or (i<2 and cos(a)>.92):
                continue
            base=V((18,-1,-12.8))+V((cos(a),sin(a),0))*r*R(.92,1.14)
            h=r*R(.085,.29)*(1 if i!=3 else .58)
            if delta<.55:
                h*=.43
            for k in range(-3,4):
                v=base+V((-sin(a),cos(a),0))*r*k*.041
                skerry(v,r*R(.053,.094),r*R(.056,.104),h*R(.82,1.14)*(1-.23*abs(k)),m,9 if i<2 else 3)
        finish()
    start("Sea")
    # Broad wave normals from the mesh plus two independent moving wave trains
    # in the water shader. Tighter tessellation next to the promenade.
    n=110
    coords=[1180*(i/n)**5+(i/n)*148 for i in range(-n,n+1)]
    row=len(coords)
    vs=[]
    fs=[]
    for j,y in enumerate(coords):
        for i,x in enumerate(coords):
            z=-12+.095*sin(.46*x+.26*y)+.074*cos(.47*x-.16*y)+.033*sin(1.43*x+.37*sin(y))
            vs.append((x,y,z))
            a=j*row+i
            if i*j:
                fs.append((a-row-1,a-row,a,a-1))
    mesh(vs,fs,"Water",[[ (vs[k][0]/36,vs[k][1]/65) for k in f] for f in fs])
    finish()
    start("Dusk")
    for i in range(128):
        a,b=tau*i/128-pi,tau*(i+1)/128-pi
        vs=[(1450*cos(t),1450*sin(t),z) for t,z in [(a,-348),(a,1200),(b,1200),(b,-348)]]
        l,r=i/128,(i+1)/128
        mesh(vs,[(0,1,2,3)],"Heaven",[[(l,0),(l,1),(r,1),(r,0)]])
        mesh([(1450*cos(a),1450*sin(a),1200),(0,0,1600),(1450*cos(b),1450*sin(b),1200)],
             [(0,1,2)],"Heaven",[[(l,.997),(.5,.997),(r,.997)]])
    for i in range(25):
        x,y,z=R(68,98),R(-6,64),R(11,24)
        for s in (-1,1):
            mesh([(x,y,z),(x,y+.53*s,z+.35),(x,y+1.28*s,z+.22),(x,y+.48*s,z+.22)],
                 [(0,1,2,3)],"Coal")
    finish()

def png(name,a):
    # Small dependency-free RGB texture writer for the Unreal import pass.
    def chunk(tag,b):
        return struct.pack(">I",len(b))+tag+b+struct.pack(">I",zlib.crc32(tag+b))
    h,w=a.shape[:2]
    payload=b"".join(b"\0"+row.tobytes() for row in np.clip(a,0,255).astype("uint8"))
    header=chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0))
    (OUT/(name+".png")).write_bytes(b"\x89PNG\r\n\x1a\n"+header+chunk(b"IDAT",zlib.compress(payload))+chunk(b"IEND",b""))

def textures():
    rng=np.random.default_rng(17)
    def grain(w,h,n,m):
        x,y=np.arange(w)*n/w,np.arange(h)*m/h
        p,q=x.astype(int),y.astype(int)
        u,v=x-p,(y-q)[:,None]
        a=rng.standard_normal((m,n))
        b=a[:,p]*(1-u)+a[:,(p+1)%n]*u
        return b[q]*(1-v)+b[(q+1)%m]*v
    pat=sum(grain(1024,1024,2**i,2**i)*(.89**i) for i in range(2,11))
    png("T_TW_Patina",np.repeat((202+21*pat[:,:,None]),3,axis=2))
    # Cylindrical dusk panorama. Banked, self-shadowed cloud fields over a
    # copper horizon, lunar maria and a high field of pinprick stars.
    swells=sum(grain(1024,1024,2**i,2**(i-2))*.72**(i-3) for i in range(3,10))
    # Symmetric finite differences wrap across the seam.
    normal=np.stack([(np.roll(swells,1,axis=i)-np.roll(swells,-1,axis=i))*.74 for i in (1,0)]+[np.ones_like(swells)],axis=-1)
    normal/=np.linalg.norm(normal,axis=-1)[:,:,None]
    png("T_TW_Swell_N",127.5*(normal+1))
    w,h=4096,1024
    def field(aspect,decay,first=3):
        return sum(grain(w,h,aspect*2**i,2**i)*decay**(i-first) for i in range(first,11))
    vapor=field(2,.73)
    grainy=field(4,.78,6)
    z=(1200-1548*np.arange(h)[:,None]/h)/1450
    a=tau*np.arange(w)/w-pi
    delta=2-2*np.cos(a-.43)
    radius=np.sqrt(delta+((z-.157)*.973)**2)
    horizon=np.exp(-delta*2.8-((z-.025)/.129)**2)
    col=np.array([np.interp(z[:,0],[-.24,-.06,.002,.046,.14,.32,.62,.83],k)
                  for k in [[21,79,164,148,63,27,12,9],[32,66,105,92,60,36,18,15],[46,76,102,104,89,65,39,33]]]).T[:,None,:]
    out=col+horizon[:,:,None]*[76,68,37]
    out+=np.exp(-radius[:,:,None]*6.7)*[146,161,174]
    out+=np.exp(-abs(radius[:,:,None]-.101)*130)*[10,12,14]
    for i in range(2200):
        x,y=rng.integers([3,22],[w-3,638])
        v=rng.exponential(31)
        out[y,x]+=v
        if v>125:
            out[y-1:y+2,x]+=18
            out[y,x-1:x+2]+=18
    moon=np.clip(1.01-(radius/.084)**2,0,1)**.45
    out+=np.clip((.084-radius)*1700,0,1)[:,:,None]*(62+moon*63+vapor*14+grainy*13)[:,:,None]
    cloud=vapor+.18*grainy+.6*np.cos(33*z+1.6*np.sin(a*5))+.48*np.sin(a*12)
    veil=np.clip((cloud+.34)*.82,0,1)*np.clip((z-.006)*17,0,1)*np.clip((.80-z)*4,0,1)
    rim=np.maximum(0,np.roll(cloud,10,axis=0)-cloud)
    lit=36*np.exp(-radius*4)+88*horizon+rim*38+np.clip(1-cloud,0,1)*27
    cloudcolor=lit[:,:,None]*[1,.86,.81]+[19,26,45]
    out+=veil[:,:,None]*(cloudcolor-out)*.86
    # Silver lining behind the tower. Preserve distinct steps of atmospheric depth.
    aureole=np.exp(-(2-2*np.cos(a-.06))*1.6-((z-.305)/.35)**2)
    out+=aureole[:,:,None]*[64,66,83]*(1-.58*veil[:,:,None])
    out+=np.clip((z-.04)*6,0,1)[:,:,None]*[13,18,22]
    out[:18]=[22,33,55]
    png("T_TW_Evening",out)
    layer=np.clip(224+(vapor*21+grainy*5)*np.clip(z*13,0,1)*np.clip((.81-z)*6,0,1),34,255)
    png("T_TW_Veil",np.repeat(layer[::2,::2,None],3,axis=2))

paving()
engine()
nave()
sea_wall()
aqueduct()
gallery()
garden()
horizon()
marionette()
botany()
memorials()
willow()
save_loom()
if not only or "textures" in only:
    textures()
(OUT/"abbey.json").write_text(json.dumps(data,indent=1))
print("TIDEWAKE exported",OUT)
