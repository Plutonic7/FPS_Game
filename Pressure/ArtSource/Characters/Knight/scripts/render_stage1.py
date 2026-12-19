"""Render the neutral views and pose checks – no composited character art.
blender -b Pressure_Knight_Stage1.blend -P scripts/render_stage1.py -- [--draft] [--ids ABC] [--views slide wall overhead]
"""
import argparse, sys, os, math, json, time
from pathlib import Path
import bpy, numpy as np
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import studio
from poses import X,Y,Z,V,K,rx,ry,rz
def pts_of(o,matrix):
    xyz=np.empty((len(o.data.vertices),3),dtype='f')
    o.data.vertices.foreach_get('co',xyz.ravel())
    m=np.array(matrix,dtype='f')
    return xyz@m[:3,:3].T+m[:3,3]
def points(sc):
    dg=bpy.context.evaluated_depsgraph_get()
    return np.concatenate([pts_of(i.object,i.matrix_world) for i in dg.object_instances if i.object.type=='MESH' and not i.object.hide_render and ('fit' in i.object or i.object.get('zone')=='existing')])
# Yaw, pitch, still, output pixels.
views={
    'front':(0,0,1,(1050,1680)),
    'side':(90,0,1,(1050,1680)),
    'back':(180,0,1,(1050,1680)),
    'three_quarter':(34,4,1,(1100,1680)),
    'silhouette':(0,0,1,(1050,1680)),
    '10m':(0,0,1,(1920,1080)),
    'slide':(-57,14,2,(1560,1100)),
    'slide_lift':(-57,14,10,(1560,1100)),
    'wall':(-39,5,3,(1440,1536)),
    'overhead':(31,5,4,(1250,1660)),
    'crouch':(62,7,5,(1310,1340)),
    'mantle':(70,17,6,(1450,1210)),
    'reach':(-62,6,7,(1270,1610)),
    'guard':(-15,4,8,(1120,1620)),
    'bind':(0,0,9,(1160,1490)),
    '10m_slide':(-57,0,2,(1920,1080)),
    '10m_wall':(-39,0,3,(1920,1080)),
    '10m_overhead':(31,0,4,(1920,1080))}
def frame_studio(sc,yaw,pitch,ps,sz,margin=1.117):
    h=rz(yaw)@X
    v=rz(yaw)@rx(-pitch)@Z
    z=rz(yaw)@rx(-pitch)@(-Y)
    basis=np.array([h,v,z])
    view=ps@basis.T
    low=view.min(0)
    high=view.max(0)
    target=V((basis.T@((low+high)*.5)).tolist())
    w,d=(high-low)[:2]
    # Blender's orthographic scale is the longer image dimension.
    span=max(w/sz[0],d/sz[1])*max(sz)*margin
    return target,span
def configure(sc,key,size=None):
    yaw,pitch,f,normal_size=views[key]
    sz=size or normal_size
    sc.frame_set(f)
    wall=sc.objects['Wall contact']
    wall.hide_render=True
    for ob in sc.objects:
        if ob.get('zone')=='existing':
            active=ob.name.endswith('Greatsword') and f in [4,8]
            ob.hide_set(not active)
            ob.hide_render=not active
            ob.display_type='TEXTURED' if active else 'WIRE'
        if ob.get('zone')=='cover':ob.hide_render=(f==7)
    bpy.context.view_layer.update()
    ps=points(sc)
    base=sc.objects['Ground']
    base.location.z=ps[:,2].min()-.0007
    target,span=frame_studio(sc,yaw,pitch,ps,sz)
    background=True
    if f==1:
        target=V((0,-.014,.922))
        span=2.015
    if f==3:
        wall.hide_render=False
        wall.rotation_euler=ry(-90).to_euler()
        wall.location=(float(ps[:,0].max()+.0007),-3.81,0)
        background=False
    if f==6:background=False
    distance=key.startswith('10m')
    if distance:
        # Level eye, no orthographic approximation. The reference plane is through the foot origin.
        target=V((0,0,1.62575))
        if f!=1:
            target.x,target.y=map(float,((ps[:,:2].max(0)+ps[:,:2].min(0))*.5))
            target.z=base.location.z+1.62575
        if f==3:
            wall.hide_render=True
        span=10.0
    studio.camera(sc,yaw,pitch,target,span,sz,distance,background=background)
    if key=='silhouette':studio.silhouette(sc)
    return dict(frame=f,view=key,yaw=yaw,pitch=pitch,span=float(span),target=list(target),
                width=sz[0],height=sz[1],floor_cm=float(base.location.z*100),
                near=10.-float(((ps-np.array(target))@np.array(rz(yaw)@(-Y))).max()) if distance else None)
def lineup(sc,key,size):
    sc.frame_set(1)
    for o in sc.objects:
        if o.instance_type=='COLLECTION':o.rotation_euler.z=math.radians(-21 if key=='lineup' else 0)
    sc.objects['Ground'].location.z=-.002
    sc.objects['Wall contact'].hide_render=True
    studio.camera(sc,0,2 if key=='lineup' else 0,(0,-.01,.926),3.003,size,scale=1.37)
def run():
    assert bpy.app.background and Path(bpy.data.filepath).resolve()==K/'Pressure_Knight_Stage1.blend'
    p=argparse.ArgumentParser()
    p.add_argument('--ids',default='0ABC')
    p.add_argument('--views',nargs='+',default=['lineup']+list(views))
    p.add_argument('--samples',type=int,default=40)
    p.add_argument('--scale',type=float,default=1)
    p.add_argument('--draft',action='store_true')
    p.add_argument('--resume',action='store_true')
    p.add_argument('--suffix',default='')
    args=p.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    folder=K/('_work' if args.draft else 'renders')
    folder.mkdir(exist_ok=True)
    manifest={}
    for a in args.ids:
        sc=bpy.data.scenes['0ABC'.index(a)]
        bpy.context.window.scene=sc
        studio.device(sc)
        sc.render.use_persistent_data=True
        for key in sorted(args.views,key=lambda k:k=='silhouette'):
            if (a=='0') != (key in ['lineup','straight']):continue
            name=(a+'_' if a!='0' else '')+key+args.suffix
            out=folder/(name+'.png')
            if args.resume and out.exists():
                saved=K/'checks'/'views.json'
                if args.draft or a=='0' or (saved.exists() and name in json.loads(saved.read_text())):continue
            size=(2600,1800) if a=='0' else views[key][3]
            size=tuple(round(i*args.scale) for i in size)
            sc.cycles.samples=args.samples
            sc.cycles.use_denoising=True
            sc.cycles.adaptive_threshold=.026 if not args.draft else .07
            if a=='0':lineup(sc,key,size)
            else:manifest[name]=configure(sc,key,size)
            sc.render.filepath=str(out)
            print('RENDER',name,size,'samples',sc.cycles.samples,flush=True)
            bpy.ops.render.render(write_still=True,scene=sc.name)
            if a!='0' and not args.draft:
                path=K/'checks'/'views.json'
                prev=json.loads(path.read_text()) if path.exists() else {}
                path.write_text(json.dumps({**prev,**manifest},indent=1),encoding='utf8')
            if key=='silhouette':
                for ob in sc.objects:
                    if ob.type=='MESH' and 'fit' in ob:
                        for slot in ob.material_slots:slot.link='DATA'
                sc.objects['Seamless'].data.materials[0]=bpy.data.materials['Studio   /   chalk']
if __name__=='__main__':run()
