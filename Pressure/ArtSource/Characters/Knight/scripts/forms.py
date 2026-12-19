"""Blockout construction kit. Coordinates are centimetres until mesh emission."""
import math, random
from math import sin,cos,pi,tau,sqrt,exp,radians as r,atan2
from mathutils import Matrix,Vector as V,Quaternion as Q
import bpy
import poses as rigref
from poses import X,Y,Z,rx,ry,rz,I,pair,mtx

def clamp(x,a=0,b=1):return min(b,max(a,x))
def lerp(a,b,t):return a+(b-a)*t
def signed(x,p):return math.copysign(abs(x)**p,x)
def bell(t):return exp(-t*t)
def lin(c):return tuple(((i/255+.055)/1.055)**2.4 if i/255>.04045 else i/3294.6 for i in bytes.fromhex(c))+(1,)
def avg(pts):return sum(pts,V())/len(pts)
def unit(v):return V(v).normalized()
def axis_z(z,back=Y):
    z=unit(z)
    x=unit(back.cross(z))
    if x.length<.01:x=unit(X.cross(z))
    return Matrix((x,z.cross(x),z)).transposed()
def polyline(a,b,n):return [lerp(a,b,i/n) for i in range(n+1)]
def bez(points,n=22):
    p=[V(v) for v in points]
    for t in polyline(0.,1.,n):
        a=p
        while len(a)>1:a=[p.lerp(q,t) for p,q in zip(a,a[1:])]
        yield a[0]
def interp(rows,t):
    # Keys are increasing. A row may alter any dimensions along a loft.
    i=0
    while i<len(rows)-2 and rows[i+1][0]<t:i+=1
    a,b=rows[i:i+2]
    k=clamp((t-a[0])/(b[0]-a[0]))
    return tuple(lerp(x,y,k) for x,y in zip(a[1:],b[1:]))
def col(label,parent):
    o=bpy.data.collections.new(label)
    parent.children.link(o)
    return o
def attach(obj,c,tag,part):
    c.objects.link(obj)
    obj['fit']=tag
    obj['zone']=part
    if tag in drivers:obj.parent=drivers[tag]
    elif tag in rigref.H:
        obj.parent=rigref.rig
        obj.parent_type='BONE'
        obj.parent_bone=tag
        obj.matrix_parent_inverse=pinv[tag]
    else:raise KeyError(tag)
    return obj
def make_drivers(c,tests):
    global drivers,pinv
    drivers={}
    a=rigref.rig
    pinv={n:(a.matrix_world@b.matrix_local@Matrix.Translation((0,b.length,0))).inverted() for n,b in a.data.bones.items()}
    for part in ('cap','knee','elbow','tiles'):
        for l in 'lr':
            name=part+'_'+l
            d=bpy.data.objects.new('FIT  /  '+name,None)
            d.empty_display_type='PLAIN_AXES'
            d.empty_display_size=.022
            c.objects.link(d)
            d.rotation_mode='QUATERNION'
            for p in tests:
                d.matrix_basis=p.binding(name)
                for key in ('rotation_quaternion','location'):d.keyframe_insert(key,frame=p.frame,group=name)
            d.animation_data.action.name='FIT  /  '+name
            drivers[name]=d

# Simple preview swatches in object space. No image maps or unwrapping.
M={}
def material(name,rgb,metal,rough,kind=''):
    mat=bpy.data.materials.new(name)
    color=lin(rgb)
    mat.diffuse_color=color
    mat.metallic=metal
    mat.roughness=rough
    mat.use_nodes=True
    n=mat.node_tree.nodes
    link=mat.node_tree.links.new
    sh=next(x for x in n if x.type=='BSDF_PRINCIPLED')
    sh.inputs['Base Color'].default_value=color
    sh.inputs['Roughness'].default_value=rough
    sh.inputs['Metallic'].default_value=metal
    if kind:
        coord=n.new('ShaderNodeTexCoord')
        coord.location=(-1100,0)
        scale,lo,hi,grain,depth={
            'steel':(36,.26,1.32,387,.00057),
            'brass':(67,.29,1.38,570,.00043),
            'skin':(55,.41,1.3,660,.00046),
            'wool':(41,.49,1.24,930,.00032),
            'cloth':(32,.41,1.24,880,.00038)
        }[kind]
        def noise(x,y,s,detail):
            no=n.new('ShaderNodeTexNoise')
            no.location=(x,y)
            no.inputs['Scale'].default_value=s
            no.inputs['Detail'].default_value=detail
            no.inputs['Roughness'].default_value=.64
            link(coord.outputs['Object'],no.inputs['Vector'])
            return no
        var=noise(-850,240,scale,4.3)
        ramp=n.new('ShaderNodeValToRGB')
        ramp.location=(-570,290)
        ramps=ramp.color_ramp.elements
        for ramp_pt,fac,pos in [(ramps[0],lo,.28),(ramps[1],hi,.67)]:
            ramp_pt.position=pos
            ramp_pt.color=tuple(v*fac for v in color[:3])+(1,)
        link(var.outputs['Fac'],ramp.inputs['Fac'])
        link(ramp.outputs['Color'],sh.inputs['Base Color'])
        pits=noise(-845,-190,grain,2)
        bump=n.new('ShaderNodeBump')
        bump.location=(-330,-180)
        bump.inputs['Distance'].default_value=depth
        bump.inputs['Strength'].default_value=.59 if kind=='steel' else .62
        link(pits.outputs['Fac'],bump.inputs['Height'])
        link(bump.outputs['Normal'],sh.inputs['Normal'])
        if kind in ('steel','brass'):
            mottled=n.new('ShaderNodeMapRange')
            mottled.location=(-314,550)
            mottled.inputs['From Min'].default_value=.28
            mottled.inputs['From Max'].default_value=.76
            mottled.inputs['To Min'].default_value=rough+.16
            mottled.inputs['To Max'].default_value=rough-.14
            link(var.outputs['Fac'],mottled.inputs[0])
            link(mottled.outputs[0],sh.inputs['Roughness'])
            frost=ramp.color_ramp.elements.new(.331)
            frost.color=(.046,.025,.016,1) if kind=='steel' else (.063,.048,.023,1)
        if kind in ('cloth','wool'):sh.inputs['Sheen Weight'].default_value=.18
    return mat
def swatches():
    data={
      'plate':('01   Blackened steel','404145',.84,.47,'steel'),
      'blue':('02   Blued steel','2B303A',.86,.49,'steel'),
      'deep':('03   Oxide recess','26242A',.64,.52,'steel'),
      'silver':('04   Rubbed edges','909091',.85,.33,'steel'),
      'gold':('05   Old latten','9E7C49',.78,.48,'brass'),
      'darkgold':('06   Dull copper','6D4932',.73,.53,'brass'),
      'rust':('07   Scale in laps','603423',.37,.71,'brass'),
      'hole':('08   Unlit opening','070609',.06,.95,''),
      'mail':('09   Riveted mail','535252',.75,.50,'steel'),
      'padding':('10   Quilted jack','262428',.04,.9,'wool'),
      'leather':('11   Oiled hide','482C24',.05,.63,'skin'),
      'hide':('12   Dark glove','2B1E1C',.04,.71,'skin'),
      'welt':('13   Friction on hide','84583A',.04,.57,'skin'),
      'thread':('14   Flax cord','A6916A',.02,.81,'wool'),
      'A':('A   Faded cochineal','762725',.01,.83,'cloth'),
      'B':('B   River green','284D45',.01,.84,'cloth'),
      'C':('C   Washed woad','344365',.01,.85,'cloth'),
    }
    for k,a in data.items():M[k]=material('BLOCK   /   '+a[0],*a[1:])
    return M

class Design:
    def __init__(self,scene,id,name):
        self.id=id
        self.name=name
        self.collection=col(id+'  /  '+name,scene.collection)
        labs=['Helm','Gorget and breast','Shoulders','Arms','Gauntlet L','Gauntlet R','Waist','Legs','Sabatons','Cloth • removable','Foundation']
        self.groups={k:col('%s.%02d    %s'%(id,i+1,l),self.collection) for i,(k,l) in enumerate(zip('htsalgwbfcu',labs))}
        self.seed=random.Random(82+ord(id))
    def piece(self,dept,tag,name,zone=None):
        return Geo(self,name,dept,tag,zone)
    def part(self,dept,tag,name,mat,fn,**opts):
        g=self.piece(dept,tag,name,opts.pop('zone',None))
        g.panel(mat,fn,**{k:v for k,v in opts.items() if k in ['n','m','flip','cycle','smooth','cuts']})
        return g.send(**{k:v for k,v in opts.items() if k in ['bevel','thick']})

class Geo:
    """Batch small related hardware by part, keeping readable Outliner names."""
    def __init__(self,design,name,dept,tag,zone):
        self.d=design
        self.name=f'{design.id}   {name}'
        self.verts=[]
        self.faces=[]
        self.mats=[]
        self.locals=[]
        self.smooth=[]
        self.col=design.groups[dept]
        self.tag=tag
        self.zone=zone or dept
    def mat(self,mat):
        if mat not in self.locals:self.locals.append(mat)
        return self.locals.index(mat)
    def surface(self,mat,rows,cycle=True,cap=False,flip=False,smooth=True,loop=False):
        first=len(self.verts)
        slot=self.mat(mat)
        w=len(rows[0])
        h=len(rows)
        self.verts.extend([tuple(k*.01 for k in co) for row in rows for co in row])
        f=[]
        for j in range(h if loop else h-1):
            a=first+j*w
            b=first+((j+1)%h)*w
            f.extend([(a+i,a+(i+1)%w,b+(i+1)%w,b+i) for i in range(w if cycle else w-1)])
        self.smooth.extend([smooth]*len(f))
        if cap:
            f.extend([tuple(reversed(range(first,first+w))),tuple(range(first+(h-1)*w,first+h*w))])
            self.smooth.extend([False,False])
        self.faces.extend([a[::-1] for a in f] if flip else f)
        self.mats.extend([slot]*len(f))
    def panel(self,mat,fn,n=32,m=7,cycle=False,flip=False,smooth=True,cuts=None):
        ts=cuts if cuts is not None else [i/m for i in range(m+1)]
        rows=[[fn(i/n,t) for i in range(n+(not cycle))] for t in ts]
        self.surface(mat,rows,cycle,False,flip,smooth)
    def shape(self,mat,fn,n=24,m=6,flip=False,smooth=True,cuts=None):
        ts=cuts if cuts is not None else [i/m for i in range(m+1)]
        self.surface(mat,[[fn(i/n,t) for i in range(n)] for t in ts],True,True,flip,smooth)
    def oval(self,mat,center,dims,frame=None,steps=14,rings=8):
        if frame is None:frame=Matrix.Identity(3)
        c=V(center)
        a,b,d=dims
        g=frame@X*a
        j=frame@Y*b
        k=frame@Z*d
        row=[g*cos(i*tau/steps)+j*sin(i*tau/steps) for i in range(steps)]
        self.surface(mat,[[c+q*cos(v)+k*sin(v) for q in row] for v in polyline(-1.53,1.53,rings)],True,True)
    def pin(self,mat,pos,out,radius=.31,h=None,steps=9):
        h=h or radius*.48
        self.oval(mat,pos,(radius,radius,h),axis_z(out),steps,4)
    def wire(self,mat,path,radius=.15,n=6,loop=False):
        path=list(map(V,path))
        if len(path)<2:return
        rows=[]
        x=None
        for i,p in enumerate(path):
            z=unit(path[(i+1)%len(path) if loop else min(i+1,len(path)-1)]-path[i-1 if i or loop else 0])
            if z.length<.1:z=Z
            if x is None or abs(z.dot(x))>.998:x=axis_z(z)@X
            y=unit(z.cross(x))
            x=y.cross(z)
            R=radius(i/(len(path)-1)) if callable(radius) else radius
            rows.append([p+R*(x*cos(tau*k/n)+y*sin(tau*k/n)) for k in range(n)])
        self.surface(mat,rows,True,not loop,loop=loop)
    def ring(self,mat,center,normal,R,tube=.15,n=24):
        f=axis_z(normal)
        self.wire(mat,[V(center)+f@V((cos(tau*i/n)*R,sin(tau*i/n)*R,0)) for i in range(n)],tube,6,True)
    def link(self,mat,c,x,y,w,h,thick=.11,n=12):
        a=V(x)*w
        b=V(y)*h
        self.wire(mat,[V(c)+a*cos(tau*i/n)+b*sin(tau*i/n) for i in range(n)],thick,5,True)
    def stripe(self,mat,fn,t,rad=.15,lo=0,hi=1,cycle=False,n=48):
        self.wire(mat,[fn(lerp(lo,hi,i/n),t) for i in range(n+(not cycle))],rad,6,cycle)
    def ridge(self,mat,fn,path,rad=.14,n=24):
        self.wire(mat,[fn(p.x,p.y) for p in bez([(u,v,0) for u,v in path],n)],rad,6)
    def box(self,mat,center,size,frame=None):
        c=V(center)
        if frame is None:frame=Matrix.Identity(3)
        x,y,z=(frame@v*r*.5 for v,r in zip((X,Y,Z),size))
        self.surface(mat,[[c+w-x-y,c+w+x-y,c+w+x+y,c+w-x+y] for w in (-z,z)],True,True,smooth=False)
    def buck(self,c,across,up,w,h,mat='gold',th=.23):
        x=unit(across)
        z=unit(up)
        y=unit(x.cross(z))
        c=V(c)
        p=[c+x*w*.5*i+z*h*.5*j for i,j in [(1,.7),(.82,1),(-.82,1),(-1,.7),(-1,-.7),(-.82,-1),(.82,-1),(1,-.7)]]
        self.wire(mat,p,th,8,True)
        self.wire(mat,[c-z*h*.46,c+z*h*.46],th*.85,7)
        self.wire(mat,[c,c+x*w*.25+y*.19,c+x*w*.53+y*.09],th*.75)
    def send(self,thick=0,bevel=0):
        if not self.verts:return
        mesh=bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.verts,[],self.faces)
        for k in self.locals:mesh.materials.append(M[k])
        mesh.polygons.foreach_set('material_index',self.mats)
        mesh.polygons.foreach_set('use_smooth',self.smooth)
        mesh.update()
        obj=bpy.data.objects.new(self.name,mesh)
        attach(obj,self.col,self.tag,self.zone)
        if thick:
            mod=obj.modifiers.new('Return on the lip','SOLIDIFY')
            mod.thickness=.01*thick
            mod.offset=-1
            mod.use_even_offset=False
            mod.use_rim=True
        if bevel:
            mod=obj.modifiers.new('Forged edge','BEVEL')
            mod.width=.01*bevel
            mod.segments=2
            mod.limit_method='ANGLE'
            mod.angle_limit=radval(33)
            mod.harden_normals=True
        return obj

radval=r

def station(rows,z):
    return interp(rows,z)
def oval(z,w,d,cy=0,cx=0,power=1,theta=0):
    return V((cx+w*signed(sin(theta),power),cy-d*signed(cos(theta),power),z))
def barrel(rows,angle=(-pi,pi),power=1,base=None,frame=None,warp=None):
    base=V() if base is None else V(base)
    frame=Matrix.Identity(3) if frame is None else frame
    def f(u,t):
        a=lerp(*angle,u)
        z=lerp(rows[0][0],rows[-1][0],t)
        w,d,cy,cx=interp(rows,z)
        if warp:z,w,d,cy,cx=warp(u,t,a,z,w,d,cy,cx)
        return base+frame@oval(z,w,d,cy,cx,power,a)
    return f
def normal(fn,u,t):
    du=fn(u+.0003,t)-fn(u-.0003,t)
    dt=fn(u,t+.0003)-fn(u,t-.0003)
    return unit(du.cross(dt))
def border(g,fn,at=0,edge='silver',rad=.15,rivets=0,cycle=False,sgn=1,twice=False,n=48):
    g.stripe(edge,fn,at,rad,cycle=cycle,n=n)
    dt=1 if at<.5 else -1
    if twice:g.stripe('darkgold',fn,at+dt*.065,rad*.48,cycle=cycle,n=n)
    for i in range(rivets):
        u=(i+.5)/rivets
        t=at+dt*.15
        g.pin('gold',fn(u,t),normal(fn,u,t)*sgn,.225)
def scars(g,fn,u,t,du,dt,count=1):
    rng=g.d.seed
    for j in range(count):
        k=u+rng.uniform(-.018,.018)
        p=t+rng.uniform(-.09,.09)
        off=rng.uniform(.45,1) if j else 1
        path=[(k+v*du*off,p+v*dt*off) for v in polyline(-.5,.5,11)]
        ps=[fn(x,y) for x,y in path]
        g.wire('rust' if j%2 else 'hole',ps,lambda tt:.025+.125*sin(pi*tt),5)
        g.wire('silver',[fn(x+.0018,y) for x,y in path],lambda tt:.014+sin(pi*tt)*.061,5)
def mend(g,fn,u,t,du,dt,n=3):
    scars(g,fn,u,t,du,dt)
    for i in range(n):
        k=(i+.5)/n-.5
        a,b=u+du*k,t+dt*k
        c=fn(a,b)
        side=unit(fn(a+.002,b)-c)
        out=normal(fn,a,b)
        A=c-side*.84+out*.03
        B=c+side*.84+out*.03
        g.wire('darkgold',[A-out*.3,A+out*.18,B+out*.18,B-out*.3],.13,6)
        for p in (A,B):g.pin('gold',p+out*.11,out,.22)
def mail(g,fn,cols,rows,rad=.46,sgn=1,cycle=False):
    # Staggered alternating links over a dark backing. Pure form, no texture files.
    for j in range(rows):
        for i in range(cols):
            u=(i+.35+.45*(j%2))/cols
            t=(j+.5)/rows
            p=fn(u,t)
            q=unit(fn(u+.0001,t)-fn(u-.0001,t))
            up=unit(fn(u,t+.001)-fn(u,t-.001))
            out=unit(q.cross(up))*sgn
            up=unit(up+out*(.8 if j%2 else -.8))
            g.link('mail' if (i*7+j*5)%9 else 'deep',p+out*.08,q,up,rad,rad*.92,.095,8)
