"""A removable wool hood for the selected Fordkeeper.
Drafting units are centimetres. The shared helmet and player have no mesh edits.
"""
from pathlib import Path
import sys,math
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy,numpy as np
import forms,poses as rig
from forms import V,X,pi,tau,lerp,bell,oval,clamp,sin,cos,Design
from cuirass import chestpoint
from fordkeeper_build import MODEL,ORIGINAL,SHOTS,studio_view,constant_keys,K
from pose_shoot import set_key
H_DIR=K/'Fordkeeper_Hood'
H_FILE=H_DIR/'Pressure_Fordkeeper_Hood.blend'
SCRATCH=K/'_hood_work'
HAT=['Rain brim · rolled sword edge','Blackened edge · two splits and a riveted mend',
     'Tapered crown · pinched and folded','Crown seams and field repair',
     'Hatband · saddle leather','Latten keeper and worn strap']
def smooth(x):
    x=clamp(x)
    return x*x*(3-2*x)
def spline(rows,z):
    # Cubic profiles keep the brow taut and let the folds roll at the neck.
    i=0
    while i<len(rows)-2 and rows[i+1][0]<z:i+=1
    p,q=rows[i:i+2]
    prev=rows[i-1] if i else p
    after=rows[i+2] if i<len(rows)-2 else q
    d=q[0]-p[0]
    t=clamp((z-p[0])/d)
    blend=smooth(t)
    def cubic(a,b,c,e):
        u=(c-a)*d/(q[0]-prev[0])
        v=(e-b)*d/(after[0]-p[0])
        if (b-a)*(c-b)<=0 and prev!=p:u=0
        if (e-c)*(c-b)<=0 and after!=q:v=0
        return lerp(b,c,blend)+t*(1-t)*((1-t)*u-t*v)
    return tuple(cubic(*pts) for pts in list(zip(prev,p,q,after))[1:])
# Nominal height, left/right extent, front and back depth, longitudinal and lateral offset.
SHELL=[
 (150.,14.25,15.5,14.,-.6,0.), (154.,14.05,15.7,14.4,-.88,.16),
 (158.,13.15,16.28,14.7,-1.49,.23), (162.,12.63,16.55,15.1,-1.84,.29),
 (167.,12.60,16.94,15.54,-1.96,.18), (170.,12.58,17.89,15.29,-2.07,.07),
 (172.,12.39,18.39,15.14,-2.,-.05), (174.,11.94,17.38,14.89,-1.82,-.18),
 (176.,11.06,15.79,14.54,-1.64,-.26), (179.,9.64,13.47,13.51,-1.21,-.38),
 (181.,8.20,11.97,12.38,-.72,-.62), (183.,6.5,9.27,10.3,.14,-.84),
 (184.35,4.73,6.73,7.41,1.63,-.92),(185.16,2.79,3.98,4.02,2.24,-1.21),
 (185.54,.06,.1,.1,2.71,-1.53)]
LIP=[(150,.369),(153,.494),(157,.654),(161,.72),(165,.781),(167.4,.754),
     (169.22,.622),(170.26,.468),(171.22,.257),(172,0),(186,0)]
def side(a):
    return a if a<=pi else a-tau

def hood(u,z):
    # A single panel curves from the left cheek around the nape to the right cheek.
    # The panel joins above the visor. The lower arc settles over the neck wrap.
    edge=spline(LIP,z)[0]
    a=side(edge+u*(tau-2*edge))
    ss=1 if a>=0 else -1
    aa=abs(a)
    at_lip=min(u,1-u)
    cheek=bell(at_lip/.069)*smooth((172.2-z)/2.16)
    hang=smooth((164.-z)/12.)
    w,front,rear,cy,cx=spline(SHELL,z)
    top=smooth((185.54-z)/3.05)
    brow=bell(a/.75)*bell((z-172.47)/2.68)
    h=z+top*(.31*sin(a*3+.89)+.221*sin(a*7-.47)*bell((z-167)/11))
    h+=.29*bell(a/.246)*bell((z-172)/2.91)
    h-=.66*bell((a-.53)/.41)*bell((z-170.72)/2.97)
    # Long diagonal folds along the temples, short gathers behind the jaw.
    pinch=aa+.0063*(z-172)**2-.072*sin((z-155)*.278)-.079*ss
    ridges=.81*bell((pinch-1.23)/.24)-.57*bell((pinch-1.52)/.17)+.61*bell((pinch-1.81)/.216)
    ridges+=.57*bell((pinch-2.53)/.26)-.26*bell((pinch-2.26)/.14)
    rip=.40*sin(6*a+.48*cos(z*.34))+.21*cos(10*a+.63*sin(.27*z))+.14*cos(16*a+.91*sin(.5*z))
    taper=smooth((186.0-z)/9.)
    delta=taper*(ridges+(.52+hang*.75)*rip)
    wave=z-3.65*math.cos(aa-.78)-.87*sin(3*a+.22)+.47*sin(6*a+.71)
    lap=.84*cos(1.17*wave+.43)+.29*sin(1.73*wave-.71)+.105*sin(2.27*wave+.19)
    delta+=lap*bell((z-158.67)/5.61)*(.66+.34*abs(sin(a)))
    delta+=cheek*(.68+.29*cos(.85*z)+.26*ss*bell((z-164)/4.7))
    delta+=top*.09*sin(17*a+.36*z+.57*sin(.49*z))
    delta+=.44*bell((aa-.34)/.19)*bell((z-176.7)/3.74)
    depth=front if cos(a)>0 else rear
    p=oval(h,w+delta,depth+delta,cy,cx,.969,a)
    p.y-=.87*brow+.32*cheek
    p.x+=ss*cheek*(.29*sin(.87*z+ss*.38)-.09)
    p.z+=.23*top*sin(z*.58+a*3.32)*taper
    if z<159.8:
        q=side(.369+u*(tau-.738))
        back=max(0,-cos(q))
        bottom=148.97+5.32*sin(q)**2-3.60*back**3
        bottom+=.42*sin(3*q-.78)+.41*sin(q*4+.88)-.63*cos(q*2+.24)
        bottom+=1.09*bell((q-.74)/.48)-.18*bell((q+1.53)/.54)
        f=smooth((z-150.)/9.8)
        level=lerp(bottom,159.8,(z-150.)/9.8)
        tuck=.33*sin(6*q+.32)+.28*cos(9*q+.65)+.57*bell((abs(q)-2.59)/.216)
        add=5.65+.23*delta+.68*tuck
        add+=.91*back*bell((level-152.15)/2.75)
        add-=2.68*back*smooth((149.29-level)/3.91)
        add-=.47*max(0,cos(q))+.7*bell((abs(q)-1.59)/.49)
        # Let the folded edge return toward the scarf along the shoulder seam.
        add-=.47*bell((z-150)/.69)
        throat=chestpoint('B',q,min(level,155.),add)
        throat.z=level-.48*bell((z-150.)/1.16)*bell((abs(q)-1.59)/.66)
        throat.y-=.36*max(0,cos(q))
        # Form one continuous, gently dipping nape without a cape or tails.
        p=throat.lerp(p,f)
        p.z=lerp(throat.z,h,f)
    # Round the turned edges and draw the fabric in just inside the seam.
    seam=min((z-150.)*max(.53,(159.8-bottom)/9.8) if z<159.8 else 20.,
             at_lip*83. if z<=172 else 20.)
    roll=.18*bell((seam-.26)/.44)-.12*bell((seam-1.25)/.26)
    if z>171.3:roll*=smooth((172.-z)/.7)
    p+=V((sin(a),-cos(a),.28))*roll
    return p

def fabrics():
    for key,tag,tone,rough in [('outer','River wool','213B36',.88),('inner','Hood lining','111D1D',.94),
                               ('binding','Turned hem','263D38',.85),('thread','Waxed flax','55645A',.88)]:
        mat=forms.material('HOOD   /   '+tag,tone,.015,rough,'cloth')
        forms.M[key]=mat
        tree=mat.node_tree
        bs=next(n for n in tree.nodes if n.type=='BSDF_PRINCIPLED')
        bs.inputs['Sheen Weight'].default_value=.123 if key!='inner' else .035
        bs.inputs['Specular IOR Level'].default_value=.21
        if key not in ['outer','binding']:continue
        # Subtle variations in dye under the finer wool grain. The object stays in bind coordinates.
        ref=next(n for n in tree.nodes if n.type=='TEX_COORD')
        broad=tree.nodes.new('ShaderNodeTexNoise')
        broad.inputs['Scale'].default_value=13.8
        broad.inputs['Detail'].default_value=6
        broad.inputs['Roughness'].default_value=.75
        broad.inputs['Distortion'].default_value=.43
        tree.links.new(ref.outputs['Object'],broad.inputs['Vector'])
        broad.location=(-1050,650)
        ramp=tree.nodes.new('ShaderNodeValToRGB')
        ramp.location=(-765,660)
        ramp.color_ramp.elements[0].position=.29
        ramp.color_ramp.elements[0].color=(.38,.45,.48,1)
        ramp.color_ramp.elements[1].position=.67
        ramp.color_ramp.elements[1].color=(1.27,1.25,1.18,1)
        tree.links.new(broad.outputs[0],ramp.inputs[0])
        mix=tree.nodes.new('ShaderNodeMixRGB')
        mix.blend_type='MULTIPLY'
        mix.location=(-272,278)
        mix.inputs[0].default_value=.45
        tree.links.new(bs.inputs['Base Color'].links[0].from_socket,mix.inputs[1])
        tree.links.new(ramp.outputs[0],mix.inputs[2])
        tree.links.new(mix.outputs[0],bs.inputs['Base Color'])

def hood_body(d):
    m=160
    zs=[150+i*.25 for i in range(89)]+[172+i*.36 for i in range(1,33)]+[183.79,184.02,184.25,184.48,184.73,184.93,185.08,185.24,185.36,185.45,185.515,185.54]
    rows=[]
    points=[]
    for z in zs:
        line=[]
        for i in range(m+(z<172)):
            line.append(len(points))
            points.append(hood(i/m,z)*.01)
        if z>=172:line.append(line[0])
        rows.append(line)
    faces=[]
    rim=[]
    for j in range(len(zs)-1):
        lo,hi=rows[j:j+2]
        for i in range(m):
            faces.append((lo[i],lo[i+1],hi[i+1],hi[i]))
            rim.append(int(j<4 or (zs[j]<172. and min(i,m-1-i)<2))*2)
    faces.append(tuple(rows[-1][:-1]))
    rim.append(0)
    label='B   Hood · folded river wool'
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(points,[],faces)
    for k in ['outer','inner','binding','inner']:mesh.materials.append(forms.M[k])
    mesh.polygons.foreach_set('material_index',rim)
    mesh.polygons.foreach_set('use_smooth',[True]*len(faces))
    mesh.update()
    ob=bpy.data.objects.new(label,mesh)
    forms.attach(ob,d.groups['c'],'head','hood')
    shell=ob.modifiers.new('Folded wool · lining','SOLIDIFY')
    shell.offset=-1
    shell.thickness=.0025
    shell.material_offset=1
    shell.material_offset_rim=2
    shell.use_even_offset=False
    return ob

def seams(d):
    # Sew the binding as an unbroken loop. Matching stitch guides use the
    # same panel coordinates as the cloth so they follow the hood in every pose.
    g=d.piece('c','head','Hood · turned edge and stitching','hood')
    lip=[hood(0,z)for z in forms.polyline(172,150,100)]
    lip+=[hood(i/160,150)for i in range(1,160)]
    lip+=[hood(1,z)for z in forms.polyline(150,172,100)[:-1]]
    g.wire('binding',lip,.158,8,loop=True)
    line=[hood(.0095,z)for z in forms.polyline(171.52,150.67,86)]
    line+=[hood(u,150.67)for u in forms.polyline(.0095,.9905,159)[1:-1]]
    line+=[hood(.9905,z)for z in forms.polyline(150.67,171.52,86)]
    # Small, regular running stitch just inside the edge.
    def run(path,spacing):
        length=0.
        next_start=0.
        coords=[]
        for p,q in zip(path,path[1:]):
            step=(q-p).length
            if step<1e-7:continue
            while next_start<length+step:
                coords.append(p.lerp(q,(next_start-length)/step))
                next_start+=spacing*(.626 if len(coords)==1 else .374)
                if len(coords)==2:
                    a,b=coords
                    g.wire('thread',[a,(a+b)*.5,b],.042,5)
                    coords=[]
            length+=step
    run(line,.52)
    g.send()
    g=d.piece('c','head','Hood · crown seam','hood')
    line=[hood(0,z)for z in forms.polyline(172,185.54,89)]
    line+=[hood(.5,z)for z in forms.polyline(185.54,150,172)]
    g.wire('outer',line,.101,7)
    run([p+X*.102 for p in line],.57)
    g.send()

def drape_pose(v,mat,rotation,f):
    # Start in the helmet frame. Both the cloth and the thread meshes share these folds.
    x,y,z=(v*100).T
    back=np.clip((y+3)/12.,0.,1.)
    cheek=np.clip((-y-5)/8.,0.,1.)
    def fall(h,d):
        t=np.clip((h-z)/d,0.,1.)
        return t*t*(3-2*t)
    def fold(cx,cy,wx,wy):
        return np.exp(-((x-cx)/wx)**2-((y-cy)/wy)**2)
    amount=1.26*cheek if f==14 else 0.
    blend=fall(164.5-4.9*cheek-amount,10.-2.1*cheek)[:,None]
    if f in (2,6,16):
        # Spread a sharp head turn through the cheek panels to avoid doubling the collar back.
        blend=np.clip((177.-z)/29.,0.,1.)[:,None]
        if f==2:blend*=1.-.47*(fold(12.,-12.,14.,12.))[:,None]
    if f==4:blend=fall(168.,17.)[:,None]
    tail=(np.clip((153.6-z)/9.1,0.,1.)**2*back)[:,None]
    flow={2:(-.009,.025,.007),3:(.009,.014,.017),4:(-.006,.023,.008),
          10:(-.009,.025,.007),12:(-.018,.047,.022),13:(.037,.03,.021),
          16:(-.025,.033,.021)}.get(f,(0.,0.,0.))
    new=v+(v@(mat[:3,:3]-np.eye(3)).T+mat[:3,3])*blend+tail*.44*(rotation@np.array(flow))
    # The raised shoulders gather the bottom of the hood. Corrections are specified
    # in centimetres relative to the neck wrap, also for the two slide poses.
    def raise_fold(vec,weight):
        new[:]+=weight[:,None]*(mat[:3,:3]@np.array(vec))*.01
    if f in (2,10):
        raise_fold((2.27,.16,5.47),fold(-14.3,-1.4,9.5,19.1)*fall(166,10.8))
    if f==10:
        raise_fold((.76,-.75,.17),fold(8.,-13.,6.1,8.)*fall(161.,7.))
    if f==2:
        raise_fold((2.75,.84,.52),fold(8.,-14.,8.7,7.7)*fall(167.,13.5))
        raise_fold((9.8,1.2,3.47),fold(11.,-9.86,11.5,12.1)*np.clip((176.-z)/21.,0.,1.))
        new[:,0]+=.038*fold(7.21,-15.1,9.1,8.9)*fall(176.,23.)
    if f==4:
        for side in (-1.,1.):
            raise_fold((-1.62*side,.72,8.23),fold(12.5*side,-10.,9.5,12.2)*np.clip((171.-z)/18.,0.,1.))
            raise_fold((-1.31*side,0.,2.76),fold(15.3*side,4.5,8.,9.3)*fall(169.,14.1))
        raise_fold((.46,.21,1.44),fold(-15.,-11.,7.,9.)*fall(166.,14.))
    if f==6:
        raise_fold((0.,2.91,1.77),fold(0.,13.,18.5,8.3)*fall(177.,21.6))
        raise_fold((1.71,1.08,2.9),fold(9.,9.,8.,7.)*fall(177.,20.))
        new[:,1]+=.0245*fold(3.,12.,8.,5.)*fall(175.,15.)
        raise_fold((2.24,.43,4.63),fold(-14.,-9.,7.,12.)*fall(164.,9.))
    if f==8:
        raise_fold((-.32,.47,1.86),fold(12.,-12.,7.,8.)*fall(162.,8.))
        raise_fold((1.46,0.,3.25),fold(-15.,12.,9.,11.)*fall(162.,11.))
    if f==16:
        for side in (-1.,1.):
            raise_fold((.98*side,-.47,.85),fold(13.*side,-7.,9.,9.)*fall(165.,10.5))
    if f==14:
        raise_fold((.59,-.53,.08),fold(11.,-11.,8.,7.)*fall(161.,6.))
    return new

def drape(sc,group):
    head=sc.objects['B   Inner skull and Warden brow']
    torso=sc.objects['B   Folded neck wrap']
    # Preserve every head orientation. Blend the bottom of the fabric toward the neck wrap
    # using shape keys only, with each panel expressed in head-local coordinates.
    poses=[]
    for f in range(1,17):
        sc.frame_set(f)
        bpy.context.view_layer.update()
        poses.append((np.array(head.matrix_world.inverted()@torso.matrix_world),
                      np.array(head.matrix_world.inverted().to_3x3())))
    sc.frame_set(9)
    for o in group.objects:
        o.shape_key_add(name='Rest · hood',from_mix=False)
        v=np.empty(len(o.data.vertices)*3,dtype='f')
        o.data.vertices.foreach_get('co',v)
        v=v.reshape((-1,3)).astype(float)
        for f,(mat,rotation)in enumerate(poses,1):
            if f==9:continue
            label=next(m.name for m in sc.timeline_markers if m.frame==f)
            key=o.shape_key_add(name=label,from_mix=False)
            new=drape_pose(v,mat,rotation,f)
            key.data.foreach_set('co',np.asarray(new,dtype='f').ravel())
            for a in range(max(1,f-1),min(16,f+1)+1):
                key.value=float(a==f)
                set_key(key,['value'],a)
        o['fit_note']='Upper folds follow the helm. The hem follows the shoulder wrap on the 16 study frames.'
    sc.frame_set(1)

def build():
    assert bpy.app.background and Path(bpy.data.filepath).resolve()==MODEL
    H_DIR.mkdir(exist_ok=True)
    assert bpy.app.version[:3]==(5,3,1) and len(bpy.data.scenes)==1
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    sc=bpy.context.scene
    sc.frame_set(9)
    for name in HAT:
        o=sc.objects['B   '+name]
        assert o.get('zone') in {'helm','brim'} and o['fit']=='head'
        bpy.data.objects.remove(o,do_unlink=True)
    assert not [o for o in sc.objects if o.get('zone')=='brim']
    rig.rig=sc.objects['root']
    rig.bones=rig.rig.data.bones
    rig.H={b.name:b.head_local.copy()for b in rig.bones}
    forms.drivers={}
    forms.pinv={'head':sc.objects['B   Inner skull and Warden brow'].matrix_parent_inverse.copy()}
    d=Design.__new__(Design)
    d.id='B'
    d.collection=bpy.data.collections['B  /  The Fordkeeper']
    group=forms.col('B.13    River hood • removable',d.collection)
    d.groups={'c':group}
    fabrics()
    hood_body(d)
    seams(d)
    drape(sc,group)
    sc.name='Fordkeeper  •  River hood'
    sc['design']='The Fordkeeper. Bell Warden folding visor and thigh plates, folded river hood and brass fare.'
    sc['guide']='Use the B.13 collection to remove the wool hood. Arrow keys select one of 16 static studies.'
    sc.render.filepath='//images/'
    constant_keys()
    for f in range(1,17):
        sc.frame_set(f)
        bpy.context.view_layer.update()
        yaw,pitch=ORIGINAL[f] if f<=10 else SHOTS[f][2:4]
        studio_view(sc,yaw,pitch,(1440,1800),key=True)
    constant_keys()
    sc.frame_set(1)
    note=next(n for n in bpy.data.texts if n.name.startswith('START HERE'))
    note.clear()
    note.write("""PRESSURE    /    THE FORDKEEPER     •     RIVER HOOD
Use B.13 to isolate or hide the wool hood, binding and seams. B.01 holds
the closed steel helmet and its narrow visor. B.07 and B.08 hold the pointed
thigh plates. The shoulder wrap, sash and hip cloth remain in B.10.

1  At ease       2  Slide       3  Wall run       4  Overhead       5  Crouch
6  Mantle        7  Reach       8  Sword guard    9  Bind          10  Slide lift
11 Vigil        12  Full tilt  13  Crosscut      14  Rear watch    15  The oath    16  Flying kick

Arrow keys select the 16 still poses. Numpad 0 shows the camera. The original
88-bone armature and wire reference are in collection 00. Shape keys carry
the hood between the helmet and scarf. These are design poses for review.
""")
    bpy.context.view_layer.update()
    bpy.data.orphans_purge(do_recursive=True)
    print('Removable hood',[(o.name,len(o.data.vertices))for o in group.objects],flush=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(H_FILE),compress=True,relative_remap=False)
if __name__=='__main__':build()
