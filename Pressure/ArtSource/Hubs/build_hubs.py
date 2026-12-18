"""Modular ruins, in metres. Hill faces north (+X), nave faces east (+X)."""
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,atan2
import math, json, random, struct, sys, zlib
import bpy
from mathutils import Vector as V
import numpy as np

ROOT = Path(__file__).resolve().parent
OUT = ROOT.parents[1]/"Saved"/"Hubs"
OUT.mkdir(parents=True,exist_ok=True)
only = set(sys.argv[sys.argv.index("--")+1:]) if "--" in sys.argv else set()
if only and not (OUT/"hubs.json").exists():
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
         "787772 545558 796F64 383634 C2B69B 9B9589 202123 515355 8D8578")
swatches("Iron Copper Gold Verdigris","302D29 814B31 A77D42 526463",.46,.62)
swatches("Velvet Silk Bark Moss Leaf Fern Sage","462B29 87412B 362E27 434631 34392E 545B3D 74745A")
swatches("Fire Light Jade","FB7529 FFDD87 E3D3A7",.4,0,3.4)
swatches("Heaven","FFFFFF",1,0,1.25)
swatches("Mist Far Summit","79756F A5A199 C2BFB7",1,0,.96)
swatches("Foothill Upland Glacier Loam","6C6C65 908E86 B1ABA1 57513F",.94)
swatches("Thread WickAsh","D5B780 BDB396",.7,0,.85)
for i,h in enumerate("25242B 471A25 631A26 3C3433 694134 7C6A5B 33262A 3B393F 331C23 1C1A20 AC7742 D6C3A5 6EAEAF 19171D D6C3A5".split()):
    swatches(f"Wick{i:02}",h,.34 if i in (7,9,10,11,14) else .64,.61 if i in (3,4,5,7,10) else .1)
data = dict(palette=palette,meshes={},levels={})
mats = {m:bpy.data.materials.new(m) for m in palette}
Z = V((0,0,1))
X = V((1,0,0))
Y = V((0,1,0))
stone = ["Ash","Ash","Slate","Umber","Dust"]

def start(label):
    global name,points,faces,keys,uvs
    name = "SM_HB_"+label
    points,faces,keys,uvs = [],[],[],[]
    random.seed(name)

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
    # Closer grain for the carved pieces and small props.
    texel = .33 if name[6:] in ("Workshop","Gorge","Citadel","Remnants","WestWall",
        "EastRange","Columns","Crossing","NorthHall") else .093
    for face,poly,custom in zip(faces,d.polygons,uvs):
        if custom:
            coords.extend(c for pair in reversed(custom) for c in pair)
        else:
            nx,ny,nz = [abs(c) for c in poly.normal]
            for i in reversed(face):
                x,y,z = points[i]
                coords.extend((y*texel if nx>max(ny,nz) else x*texel,
                               y*texel if nz>=max(nx,ny) else z*texel))
    uv.data.foreach_set("uv",coords)
    if name.endswith(("Talus","Earth")):
        d.polygons.foreach_set("use_smooth",[True]*len(faces))
    d.update()
    obj = bpy.data.objects.new(name,d)
    scene.collection.objects.link(obj)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    if name.endswith(("Forge","Bell","Columns","Vault","Workshop","Crossing")):
        bevel = obj.modifiers.new("Mason's arris","BEVEL")
        bevel.width = .027
        bevel.segments = 1
        bevel.angle_limit = .65
    if name.endswith(("Distance","Earth","Ramparts")):
        obj.modifiers.new("Stable faces","TRIANGULATE")
    bpy.context.view_layer.update()
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+".fbx")),use_selection=True,axis_forward="X",
        axis_up="Z",apply_scale_options="FBX_SCALE_UNITS",bake_space_transform=True,
        mesh_smooth_type="FACE",use_custom_props=False)
    obj.select_set(False)
    print(name,len(points),flush=True)

def solid(p,size,a=0,label="Stone"):
    plan["collision"].append((label,list(p),size,a*360/tau))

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

def rock(p,w,d,h,m,n=7):
    vs=[]
    for z,r in [(-.48,.82),(.12,1),(.48,.58)]:
        for i in range(n):
            a=tau*i/n
            f=R(.76,1.15)
            vs.append((p[0]+w*r*cos(a)*f,p[1]+d*r*sin(a)*f,p[2]+h*(z+R(-.12,.12))))
    mesh(vs,[(i,j,j+n,i+n) for row in (0,n) for i in range(row,row+n)
             for j in (row+(i+1-row)%n,)]+[tuple(range(n*2,n*3)),tuple(reversed(range(n)))],m)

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
    png("T_HB_Patina",np.repeat((202+21*pat[:,:,None]),3,axis=2))
    # Project a single seamless cloud sheet in world XY. The ray through
    # the horizon meets solid haze, never a wrapped cylinder or a pole.
    w=h=2048
    y,x=np.mgrid[-1:1:h*1j,-1:1:w*1j]
    body=sum(grain(w,h,2**i,2**i)*.70**(i-3) for i in range(3,11))
    wind=sum(grain(w,h,2**i,2**i)*.78**(i-4) for i in range(4,11))
    m=np.exp(-((x-.13)**2+(y+.07)**2)*24)
    f=np.clip((.86-np.maximum(abs(x),abs(y)))*2.1,0,1)
    f=f*f*(3-2*f)
    silver=193+f*(34*m-39-18*body+8*wind-8*np.abs(body))
    out=np.stack([silver+f*m*8,silver+f*3,silver+f*(7-9*m)],axis=-1)
    png("T_HB_Ciel",out)
    png("T_HB_Wind",np.repeat(np.clip(231+12*wind,175,255)[::2,::2,None],3,axis=2))

def sky():
    start("Weather")
    # A square grid gives stable, undistorted UVs from the threshold to the zenith.
    for i in range(16):
        for j in range(16):
            uv=[((i+a)/16,(j+b)/16) for a,b in [(0,0),(1,0),(1,1),(0,1)]]
            mesh([((u-.5)*9000,(v-.5)*9000,476) for u,v in uv],[(3,2,1,0)],"Heaven",[uv[::-1]])
    for s in (-1,1):
        for flip in (True,False):
            pts=[(4500*s,y,z) for y,z in [(-4500,-280),(4500,-280),(4500,476),(-4500,476)]]
            mesh([(y,x,z) if flip else (x,y,z) for x,y,z in pts],[(0,1,2,3)],"Heaven",[[(.002,.002),(.016,.002),(.016,.03),(.002,.03)]])
    finish()
    start("Distance")
    disc(0,0,-42,1730,1,"Far",96)
    # Continuous ridges with incised gullies, benches and isolated crags. Each
    # stratum is lit and textured. Airlight increases with distance.
    for k,(r,material) in enumerate([(204,"Foothill"),(378,"Upland"),(668,"Glacier")]):
        n=408
        verts=[]
        for i in range(n):
            a=tau*i/n
            shape=.19+.086*cos(7*a+k)+.051*sin(15*a-2*k)+.027*sin(38*a+1)+R(-.023,.023)
            shape*=.29 if cos(a)>.74 and k<2 else 1
            ht=shape*r+56
            offset=R(-.031,.031)+.065*sin(a*12+k)
            for j in range(20):
                t=j/19
                ap=a+.015*sin(t*5+a*8)
                radius=r*(.61+t*.41+offset+.021*sin(20*t+2*cos(4*a))+R(-.011,.011))
                height=ht*(t**1.36+.021*sin(t*31+sin(a*23))+R(-.034,.034))-54
                verts.append((cos(ap)*radius,sin(ap)*radius,height))
        fs=[]
        for i in range(n):
            for j in range(19):
                l=20*i+j
                h=20*((i+1)%n)+j
                fs.extend([(l,l+1,h),(l+1,h+1,h)])
        mesh(verts,fs,material)
        for j in range(34):
            a=j*tau/34+R(-.06,.06)
            if cos(a)>.77:
                continue
            p=V((cos(a)*r*.72,sin(a)*r*.72,-50))
            ht=r*R(.09,.21)+49
            skerry(p,r*.092,r*.072,ht,material,10)
            if j%7==2:
                for f in range(4):
                    end=p+V((R(-13,13),R(-15,15),ht*R(1,1.23)))
                    rod(end-Z*44,end,3.34,material,2.41,7)
                    rod(end,end+Z*R(5,24),3,material,.05,7)
    finish()

def put(label,p=(0,0,0),a=0,scale=1,collision=False):
    plan["parts"].append([label,list(p),a,scale,collision])

def level(hill):
    global plan
    plan=dict(collision=[],lights=[],parts=[])
    data["levels"]["Hill" if hill else "Nave"]=plan
    put("Weather")
    put("Distance")

def begin(label,hit=False):
    start(label)
    put(label,collision=hit)

def hill_ground():
    begin("Terraces",True)
    for j,(r,z) in enumerate([(69,0),(55,3),(39,6),(23,9)]):
        z0=z-3
        disc(0,0,z0,r,2.975,"Mortar",128)
        n=128
        for k in range(n):
            a=tau*k/n
            d=X*cos(a)+Y*sin(a)
            for i in range(4):
                box(d*(r-.14)+Z*(z-.39-i*.76),(.53,tau*r/n-.024,.738),choice(stone),a)
            box(d*(r-.26)+Z*(z-.092),(.83,tau*r/n,.164),"Chalk",a)
        # Walkable concentric terraces of radial flagstones.
        inner=[54,38,22,.04][j]
        for i in range(12):
            a0=r+(inner-r)*i/12
            a1=r+(inner-r)*(i+1)/12
            pieces=max(14,int(a0*2.6))
            for k in range(pieces):
                a=tau*(k+i*.5)/pieces
                b=a+tau/pieces
                v=[(r0*cos(t),r0*sin(t),z) for r0,t in [(a0,a),(a0,b),(a1,b),(a1,a)]]
                mesh(v,[(0,1,2,3)],"Ash" if R(0,1)<.94 else "Umber")
        if j==0:
            continue
        for a in ([pi,0] if j==1 else [0,pi,pi/4,-pi/4,3*pi/4,-3*pi/4]):
            width=8 if a==pi else 4.2
            d=X*cos(a)+Y*sin(a)
            for k in range(18):
                h=(k+1)/6
                box(d*(r+7.0-.42*k)+Z*(z0+h/2),(.424,width,h),choice(stone),a)
            for s in (-1,1):
                for k in range(9):
                    p=d*(r+6.75-.84*k)+Z.cross(d)*s*(width*.5+.3)
                    h=(k+1)/3+.33
                    box(p+Z*(z0+h/2),(.85,.58,h),"Slate",a)
                    box(p+Z*(z0+h),(.85,.63,.14),"Chalk",a)
    finish()
    begin("Gorge")
    for k in range(54):
        t=k*tau/54
        p=V((63*cos(t),63*sin(t),-43))
        skerry(p,10,11,R(26,30),"Rock",4)
    finish()

def nave_ground():
    begin("Pavement",True)
    for x,y,w,d in [(-6,0,148,48),(0,44,64,40),(0,-44,64,40)]:
        box((x,y,-2.03),(w,d,4),"Mortar")
        for i in range(w//2):
            for j in range(d//2):
                box((x-w/2+i*2+1,y-d/2+j*2+1,-.095),(1.986,1.986,.19),"Ash" if R(0,1)<.94 else "Umber")
    for s in [-1,1]:
        for y,m in [(4,"Chalk"),(4.3,"Mortar"),(4.6,"Copper"),(9,"Mortar")]:
            box((-6,s*y,.008),(147,.18,.018),m)
        for k in range(-8,8):
            x=k*9
            box((x,0,.006),(.191,8,.015),"Dust")
    finish()

def route(hill):
    y,z=(-45,3) if hill else (45,0)
    begin("WestWall" if hill else "SouthAisle")
    def block(x,v,h,w,d,t,m):
        box((x,y+v,z+h),(w,d,t),m,block=True)
    # Leave space to round the end of the plaster beside the transept pier.
    block(0 if hill else .75,-3.47,4.25,51 if hill else 49.5,.94,8.5,"Slate")
    for x in range(-24,25,6):
        pierbase=V((x,y-4.05,z))
        loft(pierbase,Z,[(0,.79),(1,.74),(1.12,.58),(7,.47),(8,.72)],"Ash",8)
        if x<24:
            arch(pierbase,pierbase+6*X,7.5,4,.68,1)
    for x1,x2,h in [(-14,-10,1.42),(-10,-6,2.84),(-2.6,4,2.84),(11.5,17,2.84)]:
        x=(x1+x2)/2
        block(x,-.52,h/2,x2-x1,4.9,h,"Ash")
        box((x,y-.52,z+h-.16),(x2-x1,4.94,.32),"Chalk")
        for a in [x1+.12,x2-.12]:
            box((a,y-.49,z+h+.011),(.105,4.85,.022),"Ivory")
    for i in range(16):
        h=(16-i)*2.84/17
        block(17.23+i*.46,-.52,h/2,.46,4.91,h,choice(stone))
    block(-19,0,2.61,1.58,5.04,2.90,"Mortar")
    for s in [-1,1]:
        block(-19,s*2.52,2.29,1.68,.64,4.58,"Dust")
    block(9.34,1,1.42,.29,1.59,2.84,"Slate")
    for k in range(10):
        rod((9.54,y+.45,z+.22+k*.27),(9.54,y+1.55,z+.22+k*.27),.047,"Gold")
    for yy in (y-1.6,y+2.02):
        block(5.4,yy-y,3.17,.22,.23,6.34,"Iron")
    rod((5.4,y-1.6,z+5.84),(5.4,y+2.02,z+5.84),.09,"Gold")
    for x in (-9,1,14):
        disc(x,y+.07,z+7.67,.55,.79,"Iron")
        solid((x,y+.07,z+8.04),(.95,.95,.86),label="Grapple")
        rod((x,y-3.4,z+8.76),(x,y+.07,z+8.36),.102,"Iron")
        ring((x,y+.07,z+7.71),Z,.57,.072,"Jade")
    finish()
    begin("EastRange" if hill else "NorthHall")
    y=-y
    for i in range(4):
        x=-21+i*3
        disc(x,y+2,z,.91,.33,"Mortar",12)
        ring((x,y+2,z+.33),Z,.89,.04,"Gold",24)
    box((-8,y,z+.015),(.17,10,.027),"Ivory")
    for x,v in [(0,-2),(8,0),(18,2)]:
        ring((x,y+v,z+.024),Z,1,.042,"Gold")
    finish()

def fire(p):
    x,y,z=p
    disc(x,y,z,.91,.18,"Iron")
    disc(x,y,z+.18,.74,.06,"Fire")
    for k in range(26):
        t=tau*k/26
        q=V(p)+.2*Z+(.7*X*cos(t)+.7*Y*sin(t))*R(.38,1)
        rod(q,q+Z*R(.13,.71)+X*.08,.106,"Fire" if k%3 else "Light",.012,6)
    plan["lights"].append((p[:2]+(z+1.15,),480,10))


def beam(p,q,w,h,m):
    d=V(q)-V(p)
    u,v,axis=basis(d)
    vtx=[V(t)+u*x*w*.5+v*y*h*.5 for t in [p,q] for x,y in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    mesh(vtx,[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],m)

def sash(p,u,w,h,luminous=False):
    d=Z.cross(u)
    base=V(p)
    a=atan2(u.y,u.x)
    box(base+Z*h/2,(w,.24,h),"Coal",a)
    for i in range(5):
        for j in range(3):
            q=base+(j-1)*u*w/3+Z*(i+.5)*h/5+.122*d
            box(q,(w*.28,.025,h*.17),"Fire" if luminous and R(0,1)>.37 else choice(["Iron","Coal","Verdigris"]),a)
    for i in [-1,1]:
        box(base+u*i*w*.5+Z*h/2,(.11,.37,h),"Chalk",a)
    for z in [0,h]:
        box(base+Z*z,(w+.42,.62,.19),"Dust",a)
    arch(base-u*w*.51,base+u*w*.51,h,w*.67,.16,.32,"Slate")

def cog(o,axis,r,m="Copper",n=24):
    u,v,w=basis(axis)
    ring(o,w,r,r*.088,m,48)
    ring(o,w,r*.82,r*.029,"Gold",48)
    rod(o-w*r*.22,o+w*r*.22,.18*r,m)
    for j in range(n):
        d=u*cos(tau*j/n)+v*sin(tau*j/n)
        beam(o+d*r*.98,o+d*r*1.18,.13*r,.13*r,m)
        if j%4==0:
            beam(o,o+d*r,.078*r,.095*r,m)

def oak(p,size):
    # A dead ash. Continuous tapered elbows and roots gripping the old wall.
    def branch(q,d,r,depth):
        a=R(0,tau)
        scale=d.length
        for j in range(4):
            f=j/4
            b=q+d*.25+V((cos(a),sin(a),R(-.52,.52)))*scale*.087
            rod(q,b,r*(1.14-f*.52),"Bark",r*(.89-f*.48),7)
            if j and depth and (depth>2 or j>1):
                u=R(0,tau)
                v=V((cos(u),sin(u),R(-.43,1.02)))
                branch(b,(v*.37+d.normalized()*.27)*scale,r*.51,depth-1)
            a+=R(-2.2,2.2)
            q=b
        rod(q,q+d*.28,r*.52,"Bark",.018,6)
    branch(p,Z*size*.54,.069*size,3)
    for i in range(12):
        d=V((cos(tau*i/12),sin(tau*i/12),0))
        last=p+Z*size*.19
        for k in range(6):
            q=p+size*(d*(.073+k*.064)+Z*(.081*.59**k)+Z.cross(d)*R(-.033,.033))
            rod(last,q,.05*size*(1-k*.16),"Bark",.043*size*(1-k*.17),6)
            last=q

def hill_age():
    begin("Remnants")
    for r,z in [(68.6,0),(54.25,3),(38.43,6),(22.2,9)]:
        n=int(tau*r/1.68)
        for i in range(n):
            a=i*tau/n
            d=V((cos(a),sin(a),0))
            p=d*r+Z*z
            if r>60:
                solid(p+Z*13,(.7,tau*r/n+.13,28),a,"Gorge rim")
            elif min(abs(p.x),abs(p.y),abs(abs(p.x)-abs(p.y)))<5 or abs(p.x)<29 and abs(p.y)>36:
                continue
            high=int(1.6+1.22*sin(a*13)+.84*cos(a*21)+R(-.91,.94))
            if r>60:
                high=max(2,high)
            for j in range(high):
                box(p+Z*(j*.38+.19),(.61,tau*r/n-.035,.374),choice(stone),a)
            if high>0 and i%3:
                box(p+Z*(high*.38+.089),(.73,1.65,.173),"Chalk",a)
            if r<64 and i%2:
                for j in range(5):
                    rock(p-d*R(.54,2.31)+Z*.064+Z.cross(d)*R(-.7,.7),R(.12,.52),R(.14,.43),R(.15,.47),choice(stone))
    for x,y,z,h in [(-58,11,0,13),(-50,-12,3,9),(-35,-9,6,11),(-25,15,6,9),
                    (15,-11,9,10),(27,-6,6,14),(36,21,3,11),(11,60,0,9),(-37,17,3,7)]:
        p=V((x,y,z))
        oak(p,h)
        solid(p+Z*h*.24,(h*.113,h*.113,h*.48),label="Trunk")
    finish()

def hill_mass():
    begin("Workshop",True)
    # A steep, half-timbered winch house on the surviving plinth of a chapel.
    box((11,0,12.74),(12,14,7.48),"Mortar")
    for i in range(11):
        for j in range(13):
            y=-6.48+j*1.08
            if abs(y)>1.98 or i>7:
                box((4.91,y,9.36+i*.674),(.37,1.059,.656),choice(stone if i<3 else ["Umber","Dust","Slate"]))
    for s in [-1,1]:
        y=s*6.94
        for x in [5,8,11,14,17]:
            box((x,y,12.73),(.34,.59,7.45),"Bark")
            if x<17:
                sash((x+1.5,y+s*.17,11.4),X*s,1.45,2.95,x==5)
                beam((x,y,10),(x+2.97,y,15.89),.23,.21,"Bark")
        for z in (9.33,10.5,15.83,16.39):
            box((11,y,z),(13,.73,.24),"Iron" if z>15 else "Chalk")
        for f in (2.21,6.48):
            box((4.47,s*f,12.81),(.57,.5,7.63),"Bark")
            for z in (9.35,11.06,14.42,16.35):
                box((4.46,s*f,z),(.68,.68,.18),"Copper")
        sash((4.56,4.3*s,11.09),Y,1.97,3.06,s<0)
        # A crooked apron of staggered slate shingles.
        for k in range(18):
            def roof(i,x):
                t=i/18
                return V((x,s*(7.98-5.32*t-2.66*t*t),16.22+t*8.54+.36*sin(.51*x)-.19*cos(x*1.32)))
            for i in range(19):
                x=3.56+i*.787
                if s>0 and k>11 and i in (11,12,13) and k+i>25:
                    continue
                pts=[roof(j,xx) for j,xx in [(k,x),(k,x+.784),(k+1,x+.784),(k+1,x)]]
                v=V((0,s*.065,.087))
                mesh(pts+[p-v for p in pts],[(0,1,2,3),(0,4,5,1),(1,5,6,2),(3,2,6,7)],choice(["Iron","Slate","Slate","Mortar"]))
            beam(roof(k,3.48),roof(k+1,3.48),.31,.36,"Copper")
            mesh([(4.64,0,16.14),roof(k,4.64),roof(k+1,4.64)],[(0,1,2)],"Bark")
        beam((3.67,7.66*s,16.28),(3.67,0,24.96),.32,.31,"Bark")
        beam((3.67,6.11*s,16.28),(3.67,0,21.29),.23,.24,"Iron")
    beam((3.38,0,24.56),(18.44,0,24.94),.36,.51,"Copper")
    box((4.2,0,16.31),(1.34,16.4,.57),"Bark")
    # Paired carved doors, left ajar at the coals.
    for s in [-1,1]:
        for k in range(7):
            y=s*(.185+k*.274)
            box((4.66,y,11.48),(.25,.268,4.94),"Bark" if k%2 else "Iron")
        for z in (9.56,11.79,13.67):
            box((4.45,s, z),(.14,1.84,.16),"Copper")
        ring((4.24,.37*s,11.12),X,.224,.046,"Gold")
    box((4.74,0,11.22),(.18,.16,4.41),"Fire")
    arch((4.41,-1.96,9),(4.41,1.96,9),4.11,2.54,.44,.69)
    cog(V((3.39,0,19.1)),X,1.72)
    cog(V((3.33,2.42,17.72)),X,.69,"Gold",16)
    beam((4.29,-2,16.58),(4.29,0,24.6),.27,.26,"Bark")
    # The hand crane is still wound, but its load is gone.
    beam((-1.6,0,17.07),(6,0,17.07),.39,.36,"Bark")
    for s in (-1,1):
        cable((3.4,s*2.65,20.16),(-1.37,0,17.29),.22,.049)
    ring((-1.24,0,16.78),Y,.52,.114,"Copper",32)
    rod((-1.72,0,16.9),(-1.72,0,14.96),.043,"Iron")
    ring((-1.72,0,14.72),Y,.27,.064,"Gold")
    for x,y,h in [(12,-5,19),(15,-4,22),(16,-6,18),(11,5.71,14)]:
        p=V((x,y,9))
        loft(p,Z,[(0,1.14),(h*.5,1),(h*.51,.77),(h-.96,.73),(h-.81,.99),(h,.93)],"Umber",10)
        for k in range(5):
            ring(p+Z*(h-1-k*1.27),Z,.83,.085,"Iron",12)
        disc(x,y,9+h,.68,.027,"Coal")
    fire((3.66,0,9))
    finish()
    begin("Citadel")
    # Gorge-side retaining wall. The voids between its piers are real.
    for i in range(-7,8):
        y=16*i
        h=R(14,39) if abs(i)>4 else 44
        x=168+2*abs(i)
        skerry(V((x+9,y,-62)),31,24,h+51,"Rock",7)
        box((x,y,h*.5-21),(20,16,h+42),"Slate")
        box((x-11,y,h*.5-22),(4,4,h+52),"Dust")
        for k in range(2):
            p=V((x-10,y-7.3+7.5*k,0))
            arch(p,p+Y*7.32,h-17,10,1.03,2.2)
            for s in (-1,1):
                rod(p+s*Y*.62+Z*(h-33),p+s*Y*.62+Z*(h-16),.93,"Ash")
    for s in (-1,1):
        for index,y in enumerate([26,55,79]):
            p=V((166+index*4,y*s,0))
            h=([103,84,56] if s<0 else [81,116,46])[index]
            loft(p,Z,[(24,12),(52,12),(55,10),(h-4,10),(h,12)],"Ash",8)
            for j in range(8):
                a=tau*j/8
                q=p+10*V((cos(a),sin(a),0))
                top=h+R(1,14)
                rod(q+Z*29,q+Z*top,1.64,"Dust",1.31,8)
                if s<0 or index!=0 or j%3:
                    pinnacle(q+Z*top,1.9,R(6,24),"Slate")
            for z in (42,52,h-25,h-5,h):
                disc(p.x,p.y,z,12.52,1.39,"Chalk",8)
            for j in (-1,0,1):
                q=p-X*9.85+Y*4*j
                box(q+Z*(h-15),(1.46,2.13,15),"Coal")
                arch(q-Y*1.43,q+Y*1.43,h-8,4.1,.62,2.6)
            if not (s>0 and index==0):
                pinnacle(p+Z*h,11.4,42 if index<2 else 23,"Slate")
        for j in (0,1,2):
            y=52+j*15
            p=V((155,y*s,0))
            q=V((159,(y+15)*s,0))
            arch(p,q,31,19,2.1,4.7)
            beam(q+Z*44,p+Z*65,2.5,2.5,"Chalk")
            pinnacle(q+Z*40,2,19)
        for i in range(3):
            cable((151,s*25,88-i*7),(166,s*55,90-i*3),18+i*6,.22)
    # Empty west window, lopsided remnants of the gable above.
    arch((161,-26,0),(161,26,0),76,39,3.1,6)
    arch((159,-26,0),(159,26,0),74,37,1.34,3)
    rose((159,0,78),X,19)
    for i in range(-5,6):
        y=i*4.2
        h=R(54,64) if abs(i)<4 else R(69,83)
        rod((160,y,41),(160,y,h),.94,"Dust")
        if i<5:
            arch((160,y,0),(160,y+4.2,0),53,7,.83,2.1)
        if i<0:
            rod((162,y,95-abs(y)*.8),(162,y,117-abs(y)*.9),1.3,"Umber")
            pinnacle(V((162,y,117-abs(y)*.9)),1.44,R(5,14))
    finish()


def vault(p,q,spring,rise,width,depth,loss=(1,1)):
    # Each arm is an independent run of fractured voussoirs with three hollow mouldings.
    u=(q-p).normalized()
    n=Z.cross(u)
    for s,coverage in zip((-1,1),loss):
        def curve(t):
            return (p+q)/2+Z*(spring+rise*sin(t*1.18)/sin(1.18))+s*(q-p)*.5*((cos(t*1.18)-cos(1.18))/(1-cos(1.18)))
        for j in range(round(coverage*16)):
            a,b=curve(j/16),curve((j+1)/16)
            d=(b-a).normalized().cross(n)*(-s)
            vs=[v+n*z+d*w for z in (-depth/2,depth/2)
                for v,w in [(a,0),(b,0),(b,width),(a,width)]]
            fs=[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
            mesh(vs,fs if s<0 else [f[::-1] for f in fs],choice(["Dust","Umber","Ash","Ash","Slate"]))
            for side in (-1,1):
                for off,r,m in [(-.06,.118,"Chalk"),(.2,.08,"Dust"),(.93,.143,"Slate")]:
                    vec=d*width*off+n*side*depth*.5
                    rod(a+vec,b+vec,r*width,m,n=6)

def cathedral_pier(x,y,h,r):
    p=V((x,y,0))
    loft(p,Z,[(0,r*1.58),(.4,r*1.58),(.54,r*1.37),(1.19,r*1.37),(1.38,r),
              (h-1.38,r),(h-.89,r*1.27),(h-.38,r*1.42),(h,r*1.44)],"Slate",12)
    for k in range(12):
        a=tau*k/12
        q=p+V((cos(a),sin(a),0))*r
        w=r*(.245 if k%3 else .39)
        loft(q,Z,[(.94,w*1.19),(1.58,w),(h-1.52,w*.88),(h-1.08,w*1.36),
                  (h-.86,w*1.18)],choice(["Ash","Dust","Umber"]),8)
        for z in [1.51,h-1.53]:
            disc(q.x,q.y,z,w*1.17,.18,"Chalk",8)
    for z,w in [(.32,1.63),(1.05,1.47),(h-.89,1.44),(h-.2,1.57)]:
        disc(x,y,z,w*r,.19,"Dust",12)

def nave_mass():
    begin("Columns",True)
    for s in (-1,1):
        for x in range(-72,61,12):
            if x==0:
                continue
            p=V((x,13*s,0))
            cathedral_pier(x,p.y,17.64,1.24)
            if x not in (-12,60):
                fracture=(.28,.59) if (x,s) in [(-48,-1),(24,1),(48,-1)] else (1,1)
                vault(p,p+12*X,17.6,10.4,1.36,2.54,fracture)
            if abs(x)==12:
                pinnacle(p+Z*17.64,1.55,14.7)
            else:
                h=R(1.3,7)
                loft(p,Z,[(17.63,1.24),(17.79,1.22),(17.92,.86),(18+h,.72)],"Mortar",8)
                if x%24==0:
                    pinnacle(p+Z*(18+h),1.02,6.9)
        for i in range(4):
            for x in (-28,28):
                y=s*(23+12*i)
                p=V((x,y,0))
                cathedral_pier(x,y,13,1.12)
                if i!=3:
                    arch(p,p+12*s*Y,12.95,8.72,1.1,2.24)
    finish()
    begin("Clerestory",True)
    for s in [-1,1]:
        # The high nave has lost the continuous roof. Surviving springers
        # point into the sky, alternating full and broken bays.
        for x in range(-72,61,12):
            if abs(x)<24:
                continue
            p=V((x,13*s,0))
            q=V((x,22*s,0))
            h=R(5.5,13.1)
            loft(q,Z,[(0,1.93),(2,1.76),(2.2,1.36),(h,1.04)],"Umber",8)
            beam(q+Z*(h-.6),p+Z*17.73,1.31,1.23,"Ash")
            beam(q+Z*(h+.12),p+Z*18.46,1.47,.18,"Chalk")
            pinnacle(q+Z*h,1.34,5.3)
            if x==-24:
                arch(q,q+X*12,9.3,7.2,1.21,1.63)
                rod(q+X*12,q+X*12+Z*9.3,.76,"Ash")
            if x in [-72,-60,36,48] and not (s<0 and x<=-60):
                for k in range(2):
                    a=q+6*k*X
                    arch(a,a+6*X,7,5.2,.65,.85)
                    rod(a,a+Z*7.2,.4,"Dust")
                    if k==1:
                        rod(a+6*X,a+6*X+Z*7.2,.4,"Dust")
                for j in range(6):
                    for k in range(3):
                        if j>3 and R(0,1)<.42:
                            continue
                        box(q+(1+j*2)*X+Z*(.53+1.05*k),(1.97,1.39,1.024),choice(stone))
    for x in (-72,-48,-24,24,48):
        vault(V((x,-13,0)),V((x,13,0)),17.6,18.4,.96,1.25,(.54,.29) if x!=-72 else (1,1))
    vault(V((-77,-9,0)),V((-77,9,0)),11,16,2.34,4)
    for s in [-1,1]:
        cathedral_pier(-77,9*s,11,1.84)
        box((-77,16*s,6),(4,13,12),"Umber")
    finish()
    apse()
    bell()


def apse():
    begin("Apse",True)
    for s in (-1,1):
        p=V((60,s*13,0))
        cathedral_pier(60,13*s,27,1.98)
        for k in (-1,1):
            q=p+X*k*2.37
            h=R(25,39)
            rod(q,q+Z*h,.89,"Ash")
            pinnacle(q+Z*h,1.12,6.84)
        pinnacle(p+Z*27,2.61,15.51 if s<0 else 8.37)
        for j in range(2):
            a=p+Y*s*(1+j*4)
            b=a+Y*s*4
            cathedral_pier(b.x,b.y,17.7,.73)
            arch(a,b,17.56,8.7,.81,1.16)
            arch(a,b,9.1,5.7,.43,.88)
    vault(V((60,-13,0)),V((60,13,0)),26.6,17.38,2.2,3.11)
    vault(V((58,-13,0)),V((58,13,0)),25.46,16.93,.78,.89,(.85,.67))
    center=V((59,0,22.4))
    # Tracery survives over only eight and a half of twelve sectors.
    def lace(r,t,m,first,last,depth=0):
        for j in range(first,last):
            a,b=tau*j/120,tau*(j+1)/120
            rod(center+X*depth+r*(Y*cos(a)+Z*sin(a)),center+X*depth+r*(Y*cos(b)+Z*sin(b)),t,m,n=8)
    for r,w,m,a,b in [(10.84,.77,"Ash",0,120),(11.55,.18,"Chalk",0,120),(9.94,.26,"Slate",-17,83),
                       (9.49,.12,"Chalk",-17,81),(5.7,.21,"Dust",-20,82),(2.93,.27,"Ivory",0,120),
                       (2.59,.11,"Copper",0,120)]:
        lace(r,w,m,a,b,-.28)
    for j in range(12):
        a=j*tau/12
        d=Y*cos(a)+Z*sin(a)
        if j in (8,9):
            rod(center+d*2.84,center+d*(3.64 if j==8 else 4.7),.16,"Chalk")
            continue
        c=center+d*7.64
        rod(center+d*10.91,center+d*9.38,.22,"Ash")
        rod(center+d*5.82,center+d*2.72,.23,"Chalk")
        ring(c,X,1.85,.196,"Dust",28)
        for j2 in range(4):
            t=a+j2*pi/2
            ring(c+(Y*cos(t)+Z*sin(t))*.96,X,.798,.13,"Ivory",16)
        ring(center+d*4.26,X,1.08,.135,"Dust",20)
    for j in range(7):
        a=j*tau/7
        ring(center+1.61*(Y*cos(a)+Z*sin(a)),X,.774,.132,"Chalk",20)
    ring(center,X,.85,.166,"Copper")
    for j in (-1,1):
        for k in range(3):
            y=j*(3.82+k*3.18)
            rod((59,y,0),(59,y,12.4+.4*k*k),.43,"Ash")
            arch((59,y,0),(59,y+j*3.18,0),7.65,4.47,.48,.88)
        cable((57,12*j,27),(54,2.3*j,6.8),6,.07,"Iron")
    ring((54,0,.012),Z,4.23,.019,"Copper",64)
    finish()

def bell():
    begin("Crossing",True)
    for s in (-1,1):
        p=V((0,3.06*s,0))
        cathedral_pier(0,p.y,9.41,.63)
        for j in (-1,1):
            beam(p+.61*Z+j*2.4*X,p+Z*7,.46,.45,"Bark")
        cog(p+Z*8.98-X*.64,X,.98)
        pinnacle(p+Z*9.5,.76,3.76)
    beam((0,-3.61,9),(0,3.61,9),.83,.78,"Bark")
    rod((0,0,6.81),(0,0,9.68),.319,"Iron")
    # The lip is undercut. Even from the fire the clapper is visible.
    loft((0,0,0),Z,[(4.72,.036),(4.46,1.22),(3.41,1.99),(3.42,2.22),(3.58,2.26),
                    (3.78,2.19),(4.02,1.91),(4.46,1.69),(5.48,1.34),(6.47,1.23),(6.72,1.26),
                    (7.04,.98),(7.26,.42)],"Copper",64)
    for z,r in [(3.64,2.23),(3.85,2.08),(4.52,1.68),(5.96,1.31),(6.51,1.27),(6.69,1.26)]:
        ring((0,0,z),Z,r,.058,"Gold",64)
    for j in range(32):
        d=X*cos(tau*j/32)+Y*sin(tau*j/32)
        rod(d*1.35+Z*5.94,d*1.64+Z*4.63,.047,"Verdigris" if j%3 else "Gold",.071,6)
    rod((0,0,4.71),(0,0,2.49),.14,"Iron")
    loft((0,0,2.19),Z,[(0,.12),(.26,.36),(.52,.17)],"Gold",18)
    rod((-.52,-2.09,1.18),(-.52,-2.09,9.17),.055,"Bark")
    ring((-.52,-2.09,1.04),X,.25,.044,"Gold")
    fire((0,0,0))
    finish()

def earth():
    begin("Earth",True)
    for ring,(r,z) in enumerate([(68.9,0),(55,3),(39,6),(23,9)]):
        # Slumped earth covers the revetment and spills into the next walk.
        # Three waves give each ledge a different footprint.
        verts=[]
        n=320
        for j in range(n):
            a=tau*j/n
            d=V((cos(a),sin(a),0))
            t=min(abs(d.x),abs(d.y),abs(abs(d.x)-abs(d.y)) if ring>=2 else 1)*r
            keep=max(0,min(1,(t-5.4)/3))
            if abs(d.y*r)>31 and abs(d.x*r)<30:
                keep*=max(0,min(1,(abs(d.y*r)-50)/5)) if r>50 else 0
            bend=.6*sin(5*a+ring)+.32*cos(9*a+ring)+.25*sin(19*a+ring*2)
            reach=keep*max(.1,3.7+4.4*bend)
            for i,(dr,h) in enumerate([(-6,-.34),(-4,.25),(-2.2,.55),(-.63,.83),
                                        (.22,.78),(.44,.62),(.68,.43),(.93,.24),(1.24,0)]):
                if i<4:
                    radius=r+dr+R(-.2,.2)
                    height=z-.3+keep*(h+.34)*(1+bend*.63)+R(-.092,.092)
                else:
                    radius=r+dr*reach+.15*(i-4)
                    height=z-.36-(3 if ring else 18)*(1-h)-.45+keep*(1+bend*.6)*h*1.65+R(-.13,.13)
                verts.append(d*radius+Z*height)
        fs=[]
        for j in range(n):
            for i in range(8):
                a=j*9+i
                b=((j+1)%n)*9+i
                fs.extend([(a,a+1,b),(b,a+1,b+1)])
        mesh(verts,fs,"Loam")
        for j in range(42):
            a=tau*j/42
            p=V((cos(a)*r,sin(a)*r,z))
            if min(abs(p.x),abs(p.y),abs(abs(p.x)-abs(p.y)))<9 or (abs(p.x)<29 and 32<abs(p.y)<56):
                continue
            for _ in range(4):
                q=p+V((R(-2,2),R(-2,2),R(-.73,-.18)))
                rock(q,R(.49,2.44),R(.68,1.73),R(.84,3.25),choice(["Rock","Loam","Moss"]))
    finish()

def perimeter():
    begin("Ramparts")
    # The nave is cut out of a spur of rock. The outer skin carries the wall
    # line below the old floor and keeps players inside the ruin.
    def run(p,u,n):
        angle=atan2(u.y,u.x)
        q=p+u*n*4
        mid=(p+q)/2
        box(mid-Z*19,(n*8,4,38),"Mortar",angle)
        solid(mid+Z*17,(n*8,1.46,38),angle,"Outer edge")
        for k in range(n):
            a=p+u*8*k
            b=a+u*8
            h=1.24+max(0,6.8*sin(k*.65+angle)+R(-2,5))
            for i in range(2):
                for j in range(math.ceil(h/1.38)):
                    box(a+u*(2+4*i)+Z*(.67+j*1.38),(3.958,1.73,1.357),choice(stone),angle)
            if k%3 or h>3:
                length=h+R(4,13)
                loft(a,Z,[(0,1.64),(2,1.51),(2.5,1.09),(length,.76)],"Ash",8)
                if k%3==0:
                    pinnacle(a+Z*length,.94,R(1.8,6))
            if k%4 in (1,2):
                rod(a+Z*.4,a+Z*11,.65,"Slate")
                rod(b,b+Z*11,.74,"Slate")
                arch(a,b,11,6.43,.84,1.27)
                for j in range(1,4):
                    rod(a+j*2*u,a+j*2*u+Z*(12+2*(j==2)),.16,"Ash")
            if k%2==0:
                skerry(a-42*Z,R(8,13),R(7,11),R(23,29),"Rock",5)
    for s in (-1,1):
        run(V((-80,24*s,0)),X,6)
        run(V((32,24*s,0)),X,5)
        run(V((-32,64*s,0)),X,8)
        for x in (-32,32):
            run(V((x,24*s,0)),Y*s,5)
    run(V((-80,-24,0)),Y,6)
    run(V((68,-24,0)),Y,6)
    finish()

def saint(p,s,broken=False):
    # Weathered, fluted votive effigies. Feet disappear into a stone mantle.
    def at(x,y,z):
        return p+s*V((x,y,z))
    for z,h,w,d,m in [(0,.3,2.4,2.64,"Slate"),(.3,.14,2.06,2.44,"Chalk"),
                      (.44,.58,1.91,2.23,"Umber"),(1.02,.21,2.08,2.41,"Dust")]:
        box(at(0,0,z+h/2),(w*s,d*s,h*s),m)
    def drape(prof,m,ribs):
        verts=[]
        n=48
        for x,z,w,d in prof:
            for j in range(n):
                a=tau*j/n
                t=1+.085*cos(ribs*a+z*.33)+.027*sin(a*7-z)
                verts.append(at(x+w*cos(a)*t,d*sin(a)*t,z+.05*sin(a*3)))
        mesh(verts,[(i+j,i+(j+1)%n,i+(j+1)%n+n,i+j+n) for i in range(0,len(verts)-n,n)
                    for j in range(n)]+[tuple(range(len(verts)-n,len(verts)))],m)
    drape([(0,1.21,.94,1.04),(.06,1.71,.78,.89),(.13,3.06,.56,.66),
        (.11,3.46,.39,.54),(0,4.07,.55,.89),(0,4.42,.43,.74),(0,4.54,.31,.42)],"Ash",12)
    drape([(-.03,3.68,.64,.88),(-.04,4.05,.73,1.03),(0,4.54,.63,.8),
           (-.09,4.77,.49,.53)],"Slate",9)
    if not broken:
        drape([(-.18,4.68,.59,.52),(-.17,5.32,.54,.46),(-.13,5.59,.37,.34),
               (-.12,5.78,.09,.12)],"Dust",7)
        loft(at(-.57,0,4.51),Z,[(h*s,r*s) for h,r in [(0,.07),(.22,.244),(.56,.37),(.81,.3),(.91,.11)]],"Chalk",14)
        for k in (-1,1):
            rod(at(-.903,k*.046,5.04),at(-.872,k*.205,5.1),s*.025,"Mortar",.012*s)
        ring(at(.24,0,5.22),X,s*.89,.053*s,"Copper",40)
        for j in range(13):
            a=pi*j/12
            d=Y*cos(a)+Z*sin(a)
            rod(at(.24,0,5.22)+d*.89*s,at(.24,0,5.22)+d*R(1,1.39)*s,s*.036,"Copper",.015*s)
    else:
        for j in range(8):
            rock(at(R(-.26,.28),R(-.31,.29),4.74),.19*s,.24*s,.53*s,"Dust")
    for k in [-1,1]:
        a,b,c=at(-.14,k*.8,4.13),at(-.51,k*.92,3.28),at(-1,k*.18,3.69)
        rod(a,b,.29*s,"Dust",.21*s)
        if k==1 and broken:
            continue
        rod(b,c,.23*s,"Chalk",.143*s)
        ring(b,X,.242*s,.052*s,"Copper")
        rod(c,at(-1.09,k*.08,4.04),.164*s,"Chalk",.094*s)
    solid(at(0,0,2.71),(2*s,2.21*s,5.42*s),label="Votive")

def wreckage(p,r,count=14):
    for j in range(count):
        a=R(0,tau)
        v=p+r*R(0,1)*(X*cos(a)+Y*sin(a))
        w=R(.12,.63)
        if j%4:
            rock(v+Z*w*.16,w,w*.76,w*.87,choice(stone))
        else:
            beam(v,v+X*w+Z*R(.037,.39)+Y*w*.67,w*.93,w*.78,choice(stone))

def roots(p,reach):
    for j in range(6):
        d=X*cos(j)+Y*sin(j)
        v=p+Z*reach*R(.19,.62)
        for i in range(8):
            k=(i+1)/8
            q=p+reach*(d*k*R(.56,1)+Z.cross(d)*R(-.09,.089)+Z*.109*(1-k)**4)
            rod(v,q,(1.1-k)*reach*.043,"Bark",(.997-k)*reach*.034+.008,6)
            if i%2:
                rod(q,q+Z.cross(d)*reach*.19-Z*.03,.061,"Bark",.007,5)
            v=q

def patina(p,spread):
    # Windblown ash is caught where the mortar has failed.
    for k in range(24):
        c=p+V((R(-spread,spread),R(-spread,spread),R(.012,.026)))
        w=R(.084,.81)
        a=R(0,tau)
        u=V((cos(a),sin(a),.001))
        pts=[c+u*R(.46,1)*cos(j*pi/4)*w+Z.cross(u)*R(.5,.86)*sin(j*pi/4)*w for j in range(8)]
        mesh(pts,[(0,j,j+1) for j in range(1,7)],choice(["Moss","Mortar","Slate","Umber"]))

def aftermath(hill):
    begin("Procession" if hill else "Guardians")
    if hill:
        for x,y,z,s,broken in [(-58,-9,0,1.43,False),(-58,9,0,1.43,True),
                            (-43,7,3,1.17,False),(-44,-8,3,1.21,True),(-16,-6,9,1.18,True)]:
            p=V((x,y,z))
            saint(p,s,broken)
            wreckage(p,3,22)
            roots(p,4)
        for r,z in [(62,0),(49,3),(35,6),(29,6),(18,9)]:
            for j in range(24):
                a=tau*j/24
                p=V((r*cos(a),r*sin(a),z))
                if abs(p.y)>37 and abs(p.x)<28:
                    continue
                if min(abs(p.y),abs(p.x),abs(abs(p.x)-abs(p.y)))>5:
                    wreckage(p,2.81,7)
                    patina(p,3.35)
    else:
        for x in (-66,-42,-18,18,42):
            for s in (-1,1):
                p=V((x,10*s,0))
                if x!=-18 and (x,s)!=(-66,-1):
                    saint(p,1.27 if x<0 else 1.49,(x,s) in [(-42,-1),(42,1),(-66,1)])
                wreckage(p,3.46,26)
                patina(p,4)
                roots(p,3.56)
        for s in [-1,1]:
            for x in (-72,-60,-48,-36,-24,24,36,48):
                if s<0 and x<=-48:
                    continue
                p=V((x,18.9*s,0))
                broken=R(.17,1)
                for j in range(4):
                    q=p+j*X*1.34
                    beam(q,q+X*1.29+broken*Z*R(-.13,.47),1.35,1.67,"Umber" if j%2 else "Ash")
                    rock(q,1.41,1.38,1.16,"Rock")
                wreckage(p,5,24)
                if x in (-60,36):
                    oak(p,13)
                    roots(p,5)
            for x in range(-68,53,6):
                patina(V((x,s*6.7,0)),2.7)
        for j in range(6):
            p=V((R(56,60),R(5,9),0))
            rod(p,p+X*.83,.59,"Ash",n=9)
    finish()
    begin("Pollard" if hill else "Thuribles")
    y,z=(-45,3) if hill else (45,0)
    # Three iron collars. The branches and chandelier cages stay above
    # the contact face of each gameplay anchor.
    for x in [-9,1,14]:
        o=V((x,y+.07,z+8.4))
        if hill:
            p=V((x,y-4.22,z))
            oak(p,12.3)
            beam(p+Z*5.24,p+Z*8.21+Y*2.32,.37,.52,"Bark")
            beam(p+Z*8.21+Y*2.32,o,.37,.24,"Bark")
            for j in range(3):
                ring(o-Y*(j*.22+.31),Y,.31,.044,"Copper")
        else:
            for j in range(8):
                a=tau*j/8
                q=o+X*1.56*cos(a)+Y*1.56*sin(a)
                rod(o,q,.087,"Copper")
                rod(q,o+Z*2.14,.04,"Iron")
                disc(q.x,q.y,q.z,.105,.36,"Ivory")
            ring(o,Z,1.56,.107,"Copper")
            ring(o+Z*.44,Z,1.22,.059,"Gold")
            rod(o+Z*2.14,o+Z*8.7,.054,"Iron")
            beam(o+Z*8.7,o+Z*7.1-Y*4.24,.21,.23,"Iron")
            rod(o-Y*4.24-Z*.12,o-Y*4.24+Z*7.27,.46,"Ash")
    for k in range(22):
        x=-24+2.29*k
        for j in range(4):
            box((x,y-3.007,z+1.02+j*2.04),(2.253,.06,2.01),choice(["Ash","Slate","Umber"]))
        if k%3==0:
            roots(V((x,y-3.82,z)),2.2)
    arch((-19,y-2.48,z),(-19,y+2.48,z),4.28,3.48,.84,1.56)
    for j in range(8):
        box((-19.83,y-2.04+j*.58,z+2.61),(.106,.09,2.84),"Iron")
    for j in range(4):
        ring((-19.91,y,z+2.59),X,.47+.19*j,.044,"Copper",24)
    for x,v in [(-13,1.42),(-9,2.84),(-1,2.84),(12.8,2.84)]:
        for j in range(4):
            box((x+j*.53,y+1.96,z+v*.43),(.47,.15,v*.83),"Slate")
    finish()

def niches(hill):
    # Wick has a wood gallows in the work yard, a brass loom in the church.
    begin("Gibbet" if hill else "Choir")
    p=V((-2,9,9)) if hill else V((54,0,0))
    x,y,z=p
    solid(p+Z*1.24,(1.62,4.43,2.49),label="Strings")
    if hill:
        for s in [-1,1]:
            q=p+Y*s*2.18
            beam(q,q+Z*5.77,.42,.45,"Bark")
            for j in [-1,1]:
                beam(q+X*j*1.45,q+Z*2.89,.28,.28,"Bark")
            for k in range(4):
                ring(q+Z*(4.9+k*.14),Z,.31,.049,"Copper")
            roots(q,1.44)
        beam(p-Y*2.73+Z*5.28,p+Y*2.73+Z*5.28,.59,.58,"Bark")
        for i in range(4):
            q=p-X*.1+Y*(-1.57+i*1.02)+Z*5.19
            rod(q,q-Z*(i%2+1),.036,"Iron")
            ring(q-Z*(i%2+1),X,.17,.034,"Copper")
        cable(p+Z*5.6,V((5,6,15.8)),.96,.055)
    else:
        for s in (-1,1):
            for j in range(6):
                q=V((46+j*2.35,s*(6.81+.37*j),0))
                box(q+Z*.36,(1.17,1.59,.73),"Bark")
                box(q+Y*s*.72+Z*1.31,(1.34,.21,1.72),"Bark")
                pinnacle(q+Y*s*.72+Z*2.11,.25,.99)
            wreckage(p+Y*s*4.3,2)
    plan["lights"].extend([((x-.98,y-.89,z+2.66),42,3.7),((x+.46,y,z+2.84),21,2.88)])
    finish()


def buttress_walk():
    # Two flights over the south transept. The spandrels beneath the ramps
    # are open, giving a direct return to the crossing under the high path.
    begin("FlyingSteps",True)
    for x in (5,20.5):
        a=V((x,24,0))
        b=V((x,39,0))
        arch(a+7*Y,b,1.17,2.52,.62,1.09,"Umber")
        # Support the longer exposed arch above the route on outer corbels.
        for j in range(44):
            h=8.5*(j+1)/44
            box((x,24.165+j*.33,h-.22),(2.31,.334,.44),choice(["Ash","Dust","Umber"]))
        beam((x,24,-.49),(x,38.5,7.97),.73,1.91,"Slate")
        for s in [-1,1]:
            beam((x+1.1*s,24,.08),(x+1.1*s,38.55,8.63),.22,.23,"Ivory")
        box((x,39.52,4.23),(2.58,1.93,8.46),"Slate")
        for z in [1,6.8,8.11]:
            box((x,39.52,z),(2.68,2.07,.26),"Dust")
    vault(V((5,39.5,0)),V((20.5,39.5,0)),2.81,4.18,.73,1.22)
    box((12.75,39.75,8.11),(18.05,2.51,.78),"Umber")
    for j in range(21):
        box((4.15+j*.858,39.75,8.39),(.84,2.46,.22),"Chalk" if j%4==0 else "Ash")
    finish()

def bent_hill():
    # Ridges of soil drape over several stone courses at once. Leave the
    # cardinal approaches, diagonal shortcuts and practice terraces clear.
    begin("Talus",True)
    for angle,width in [(.38,.21),(-.42,.23),(2.72,.18),(-2.73,.16),(1.06,.147),(-1.1,.136)]:
        vs=[]
        n=26
        for i in range(n+1):
            t=i/n
            for j in range(n+1):
                u=j/n*2-1
                a=angle+u*width+.034*sin(t*10+angle)
                r=19+47*t+R(-.34,.34)
                y=r*sin(a)
                feather=max(0,1-u*u)**.55*min(1,t*7,(1-t)*6)
                if abs(y)>34 and abs(r*cos(a))<30:
                    feather*=max(0,(38-abs(y))/4)
                h=9-10*t+feather*(2.8+2.1*sin(t*3)+.56*cos(u*8+angle*4))-(1-feather)*3.57
                h+=R(-.14,.14)
                vs.append((r*cos(a),y,h))
        fs=[]
        for i in range(n):
            for j in range(n):
                f=i*(n+1)+j
                fs.extend([(f,f+n+1,f+1),(f+1,f+n+1,f+n+2)])
        mesh(vs,fs,"Loam" if angle<0 else "Moss")
        for i in range(16):
            j=int(R(.11,.8)*n)*(n+1)+int(R(.34,.69)*n)
            p=V(vs[j])
            if abs(p.y)>32 and abs(p.x)<32:
                continue
            rock(p-Z*.49,R(.54,2.43),R(.72,2.4),R(1.44,3.12),choice(stone))
    finish()

def withered(hill):
    begin("Briar" if hill else "Thorns")
    for i in range(242 if hill else 135):
        if hill:
            r=choice([60,57,51,45,41,31,25,17])+R(-.72,.72)
            a=R(0,tau)
            p=V((r*cos(a),r*sin(a),0 if r>55 else 3 if r>39 else 6 if r>23 else 9))
            if abs(p.y)<5 or abs(p.y)>37 and abs(p.x)<29:
                continue
        else:
            p=V((R(-71,58),choice([-1,1])*R(11.36,20.25),0))
        # Drooping tufts of oxidised grass and a handful of pale seed heads.
        for j in range(28):
            a=R(0,tau)
            d=V((cos(a),sin(a),0))
            q=p+d*R(.05,1.47)
            r=R(.03,.09)
            h=R(.14,.54)
            v=d.cross(Z)*r
            mid=q+d*.14+Z*h*.72
            mesh([q-v,q+v,mid+v*.63,mid-v*.63,q+Z*h+d*R(.22,.49)],
                 [(0,1,2,3),(3,2,4)],choice(["Sage","Moss","Leaf","Fern"]))
            if j%11==0:
                t=q+d*.14+Z*h*1.32
                rod(q,t,.012,"Fern",n=3)
                rod(t,t+Z*.142,.033,"Ivory",.012,4)
    finish()


def ruined_bay(p,u,length,height,breach=False,passage=False):
    """Bonded stone cheeks with an arch cut right through the wall thickness."""
    angle=atan2(u.y,u.x)
    normal=Z.cross(u)
    thickness=1.68
    mid=p+u*(length/2)
    def course(left,right,z,h,depth,colour):
        if right-left>.06:
            box(mid+u*((left+right)/2)+Z*(z+h/2),(right-left,depth,h),colour,angle)
    half=length*.5
    if breach:
        # A stepped tear through two skins leaves a narrow rubble core showing.
        for side in (-1,1):
            top=height*R(.33,.91)
            for j in range(int(top/.74)):
                reach=(1-j*.74/top)*half*.52+R(.17,.79)
                a=side*half
                b=side*(half-reach)
                course(min(a,b),max(a,b),j*.74,.729,thickness+R(-.18,.18),choice(stone))
                rock(mid+u*b+Z*(.74*j+.38),.44,.48,.79,choice(["Slate","Umber"]))
        return
    sill=0 if passage else R(3.7,5.5)
    spring=height*.61
    rise=height*.275
    top=spring+rise
    radius=3.12 if passage else 2.46
    # Continuous backing under flush courses, returned round the window reveals.
    course(-half,half,0,sill,thickness-.11,"Slate")
    for side in (-1,1):
        a,b=sorted([side*radius,side*half])
        course(a,b,sill,top-sill,thickness-.11,"Slate")
    for j in range(math.ceil(top)):
        a=j
        h=min(1,top-a)
        for s in (-1,1):
            l=radius if a+h>sill else 0
            r=half
            if r-l<.25:
                continue
            split=l+(r-l)*(.33+.31*((j+int(s>0))%2))
            for m,n in [(l,split),(split,r)]:
                a1,b1=sorted([m*s,n*s])
                course(a1+.007,b1-.007,a,h-.008,thickness+R(-.021,.024),choice(["Ash","Ash","Umber","Slate"]))
        if j%6==5 and j<sill:
            course(-half,half,j,.22,thickness+.37,"Chalk")
    arch(mid-u*radius,mid+u*radius,spring,rise,.47,thickness+.35)
    for s in (-1,1):
        for i in range(10):
            def at(t):
                return (radius*s*(cos(t*1.09)-cos(1.09))/(1-cos(1.09)),spring+rise*sin(t*1.09)/sin(1.09))
            x,h=at(i/10)
            y,k=at((i+1)/10)
            # Two spandrels, leaving the actual lancet open.
            for face in (-1,1):
                offset=normal*face*thickness*.48
                coords=[(x,h),(y,k),(x,top)] if i==9 else [(x,h),(y,k),(y,top),(x,top)]
                mesh([mid+offset+u*dx+Z*z for dx,z in coords],[tuple(range(len(coords)))],"Ash")
        q=mid+u*s*radius+Z*sill
        rod(q,q+Z*(spring-sill),.245,"Chalk",n=8)
        if not passage:
            arch(mid+u*min(0,s*radius),mid+u*max(0,s*radius),spring-.53,rise*.48,.198,.41,"Chalk")
    if not passage:
        course(-radius-.4,radius+.4,sill-.31,.32,thickness+.48,"Chalk")
        rod(mid+Z*sill,mid+Z*(spring-.48),.18,"Chalk")
        q=mid+Z*(spring+rise*.534)
        ring(q,normal,.964,.13,"Chalk",24)
        for k in range(3):
            d=Z*cos(tau*k/3)+u*sin(tau*k/3)
            ring(q+d*.462,normal,.378,.072,"Dust",16)
    for j in range(8):
        x=-half+j*length/8
        count=round((height-top)*(.77+.51*cos(j*.78+angle)+R(-.31,.45))/.69)
        for i in range(max(1,count)):
            course(x+.008,x+length/8-.008,top+i*.69,.682,thickness+R(-.12,.09),choice(stone))
        if count>=2 and j%2:
            rock(mid+u*(x+length/16)+Z*(top+count*.69),.56,.61,.54,"Dust")

def walls():
    begin("AisleWalls",True)
    for s in (-1,1):
        for x in (-72,-60,-48,-36,24,36,48):
            # The two western bays on the left open into the map chapel.
            door=s<0 and x in (-72,-60)
            torn=(x,s) in [(-48,1),(-36,-1),(36,-1),(24,1)]
            ruined_bay(V((x,s*13,0)),X,12,14.7 if door else R(13.4,17.5),torn,door)
        for x in (-72,-60,-48,-36,32,44,56):
            ruined_bay(V((x,s*22.46,0)),X,12,R(17.6,24.9),x in ((-48,44) if s<0 else (-60,32)))
    finish()
    begin("TranseptWalls",True)
    for s in (-1,1):
        for x in (-28,28):
            for j in range(3):
                ruined_bay(V((x,s*(23+12*j),0)),Y*s,12,R(13.6,19.7),j==1 and s*x>0)
        for x in range(-30,30,12):
            ruined_bay(V((x,s*61.86,0)),X,12,R(19,27),x==(-18 if s==1 else 18))
        for x in (-31.83,31.83):
            for j in range(3):
                ruined_bay(V((x,s*(24+12*j),0)),Y*s,12,R(15.1,21.9),j==1)
    for x in (-78.8,66.7):
        for y in [-22,-11,0,11]:
            ruined_bay(V((x,y,0)),Y,11,R(17.6,23.6),x>0 and abs(y+5.5)<10)
    finish()


# Left of the west threshold. The gallery centreline stays clear of the eastern arch.
GATES = [
    (-69, "TIDEWAKE", "Lvl_Tidewake"),
    (-63, "PUPPETMAKER'S HILL", "Lvl_PuppetmakersHill"),
    (-57, "TEST ARENA", "Lvl_TestArena"),
    (-51, "START AREA", "Lvl_StartArea"),
]

def gallery_chapel():
    begin("MapChapel",True)
    plan["gates"]=[]
    for idx,(x,label,dest) in enumerate(GATES):
        y=-20.6
        plan["gates"].append([x,y+.36,label,dest])
        # Recessed oak leaves in a splayed stone doorcase.
        box((x,y-.74,2.55),(5.96,1.30,5.1),"Slate")
        box((x,y-.04,2.01),(3.88,.24,4.02),"Coal")
        for j in range(15):
            box((x+(j-7)*.236,y+.105,1.93),(.222,.11,3.86),"Bark" if j%2 else "Iron")
        for z in (.37,.84,2.85,3.44):
            box((x,y+.174,z),(3.57,.083,.12),"Iron")
            for j in range(7):
                rod((x+(j-3)*.52,y+.21,z),(x+(j-3)*.52,y+.27,z),.044,"Copper",n=8)
        # Dark inset lintel and rubbed brass border for the two text lines.
        box((x,y+.225,1.91),(3.84,.16,1.26),"Copper")
        box((x,y+.288,1.91),(3.77,.11,1.18),"Coal")
        for z in [1.35,2.48]:
            box((x,y+.35,z),(3.72,.044,.033),"Gold")
        for s in (-1,1):
            q=V((x+2.07*s,y+.04,0))
            loft(q,Z,[(0,.52),(.24,.52),(.33,.43),(.84,.43),(.93,.29),
                       (3.35,.29),(3.55,.45),(3.81,.47)],"Dust",10)
            for h in (.82,3.43):
                ring(q+Z*h,Z,.397,.058,"Copper",14)
            rod(q+Z*.26+Y*.24,q+Z*3.48+Y*.24,.095,"Chalk",n=8)
        for j in range(3):
            r=2.02+.23*j
            arch((x-r,y-.04,0),(x+r,y-.04,0),3.71,2.5+.31*j,.29,1.18-.138*j,"Ash")
        # Different lobed medallions distinguish the four thresholds.
        center=V((x,y+.18,4.54))
        ring(center,Y,.72,.076,"Gold")
        for j in range(idx+3):
            a=tau*j/(idx+3)
            ring(center+.41*(X*sin(a)+Z*cos(a)),Y,.31,.037,"Chalk",18)
        for s in (-1,1):
            for j in range(3):
                for height in [1.35,2.48]:
                    q=V((x+s*(1.77-j*.106),y+.365,height))
                    rod(q,q+Y*.032,.055-j*.012,"Gold",n=8)
            for h in (1.49,1.93,2.33):
                o=V((x+s*1.76,y+.365,h))
                ring(o,Y,.062,.018,"Gold",12)
        # One small caged votive per gate.
        beam(center,center+Y*.74,.095,.086,"Iron")
        q=center+Y*.69-Z*.61
        rod(q,center+Y*.69,.033,"Gold")
        loft(q,Z,[(-.41,.19),(-.36,.247),(-.29,.192),(-.05,.24),(.12,.029)],"Copper",8)
        disc(q.x,q.y,q.z-.331,.201,.278,"Light",8)
        for j in range(4):
            t=q+.193*(X*cos(j*pi/2)+Y*sin(j*pi/2))
            rod(t-Z*.36,t-Z*.03,.023,"Iron",n=6)
        plan["lights"].append(((x,y+1.42,3.52),80,5.92))
        for s in (-1,1):
            box((x+1.68*s,y+1.32,.011),(.068,2.4,.02),"Copper")
        box((x,y+2.52,.009),(3.39,.061,.02),"Gold")
    # The sign projects towards the approach, out of the centre sightline.
    centre=V((-68.42,-11.24,3.03))
    face=V((-.55,.835,0)).normalized()
    span=V((face.y,-face.x,0))
    angle=atan2(-face.y,-face.x)
    box(centre,(.27,3.77,.87),"Copper",angle)
    box(centre+face*.135,(.10,3.63,.74),"Iron",angle)
    for s in (-1,1):
        beam(centre+span*s*1.19+Z*.4,centre+span*s*1.19+Z*2.29-X*.35-Y*1.64,.072,.072,"Iron")
        for z in (-.27,.27):
            q=centre+span*s*1.66+face*.18+Z*z
            rod(q,q+face*.036,.056,"Gold",n=8)
    finish()

sky()
level(True)
hill_ground()
hill_mass()
hill_age()
earth()
route(True)
aftermath(True)
niches(True)
bent_hill()
withered(True)
level(False)
nave_ground()
nave_mass()
route(False)
perimeter()
aftermath(False)
niches(False)
buttress_walk()
withered(False)
walls()
gallery_chapel()
if not only or "textures" in only:
    textures()
(OUT/"hubs.json").write_text(json.dumps(data,indent=1))
