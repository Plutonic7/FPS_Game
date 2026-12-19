"""Create a separate six-pose Blender file and render the studies locally with Cycles."""
from pathlib import Path
import bpy,sys,argparse,math,json
import numpy as np
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from pose_sittings import *
import studio, audit
from render_stage1 import points
from forms import col
from math import sin,cos,pi
DRAFT=K/'_pose_work'
NAMES=['The Bell Warden','The Fordkeeper','The Last Witness']
def set_key(obj,names,frame):
    for name in names:obj.keyframe_insert(data_path=name,frame=frame)
def cloth(o,pos):
    tag=o['fit']
    key=o.data.shape_keys
    knee,F,length=fit(1 if tag[-1]=='l' else -1,'thigh','calf')
    for j,old in enumerate(key.key_blocks):
        if j:
            old.value=0
            set_key(old,['value'],11)
    for pose in pos:
        dst=o.shape_key_add(name=SHOTS[pose.frame][1],from_mix=False)
        delta=pose.moves[tag].inverted()@pose.moves['pelvis']
        swish={11:(0,.018,-.03),12:(.032,.087,.003),13:(.072,.026,-.003),
               14:(-.02,.013,-.011),15:(.01,0,-.004),16:(-.038,.072,.041)}[pose.frame]
        free=pose.moves[tag].to_3x3().transposed()@V(swish)
        for p,q in zip(o.data.vertices,dst.data):
            k=clamp((p.co.z-.826)/.165)
            q.co=p.co.lerp(delta@p.co,k*k*(3-2*k))
            q.co+=free*(clamp((.925-p.co.z)/.246)**2)
            top=1.078 if o.name.startswith('C ') and pose.frame in [11,12] else 1.035
            if p.co.z>top:continue
            loc=F.transposed()@(q.co*100-knee)
            f=clamp((45-loc.z)/3.25)*clamp((loc.z-7.2)/5.9)*clamp((top-p.co.z)/.029)
            if f>0:
                ex,ey=(loc.x-.12)/12.2,(loc.y+1.02)/13.8
                rho=max(.02,math.hypot(ex,ey))
                if rho<1:
                    boost=f*(1/rho-1)
                    loc.x+=12.2*ex*boost
                    loc.y+=13.8*ey*boost
                    q.co=(knee+F@loc)*.01
        for n in range(10,17):
            dst.value=float(n==pose.frame)
            set_key(dst,['value'],n)
def equipment(pos):
    # Use the two actual project props and the original sheath. Only their preview swatches change.
    great=bpy.data.objects['FIT  /  Greatsword']
    case=bpy.data.objects['FIT  /  ShotoSheath']
    with bpy.data.libraries.load(str(ART/'Styled/AshenForge/Shoto/Shoto.blend'),link=False) as (src,dst):
        dst.objects=['Shoto']
    short=dst.objects[0]
    stage=bpy.context.scene
    stage.collection.objects.link(short)
    bpy.context.view_layer.update()
    short.data.transform(short.matrix_world.copy())
    short.matrix_world=Matrix.Identity(4)
    short.name='FIT  /  Shoto'
    short['zone']='existing'
    short['source']='Styled/AshenForge/Shoto/Shoto.blend'
    for slot in short.material_slots:
        name=slot.name
        slot.link='OBJECT'
        num=next((num for s,num in [('Iron','02'),('Grip','12'),('Edge','04'),('Rune','05'),('Copper','06'),('Ember','06')] if s in name),'03')
        slot.material=next(m for m in bpy.data.materials if m.name.startswith('BLOCK   /   '+num+' '))
    sets=[col(a+'.12    Existing equipment',bpy.data.collections[a+'  /  '+name]) for a,name in zip('ABC',NAMES)]
    for ob in [great,case,short]:
        ob.rotation_mode='QUATERNION'
        ob.display_type='TEXTURED'
        for sc in bpy.data.scenes:
            if ob.name in sc.objects:ob.hide_set(False,view_layer=sc.view_layers[0])
        for p in pos:
            ob.matrix_basis=(p.weapon if p.weapon else Matrix.Translation((0,0,-5))) if ob==great else p.moves['spine_02']@mtx(ry(math.degrees(math.atan(.15))),V((-.28,.15,1.04)))
            active=p.weapon is not None if ob==great else p.frame==14
            ob.hide_render=ob.hide_viewport=not active
            set_key(ob,['location','rotation_quaternion','hide_render','hide_viewport'],p.frame)
        for c in list(ob.users_collection):c.objects.unlink(ob)
        for i,c in enumerate(sets):
            link=ob if i==0 else ob.copy()
            link.name='Prop '+('ABC'[i])+'  /  '+ob.name.split('  /  ')[-1]
            c.objects.link(link)
    # Original device is a wire reference only, excluded from the pose photographs.
    for sc in bpy.data.scenes:
        bpy.context.window.scene=sc
        sc.frame_set(11)
        for o in sc.objects:
            if o.name.startswith('Prop '):o.hide_set(False)
def seamless():
    # A physical curve between the floor and back wall avoids a horizon line behind the armour.
    c=next(c for c in bpy.data.collections if c.name.startswith('90  /'))
    for n in ['Ground','Seamless','Wall contact']:
        bpy.data.objects[n].hide_render=True
    path=[(-20,0),(-4,0),(1.12,0)]
    for t in np.linspace(.0001,pi*.5,37):
        path.append((1.12+1.77*sin(t),1.77*(1-cos(t))))
    path.append((2.89,13))
    mesh=bpy.data.meshes.new('Slate cove')
    mesh.from_pydata([(x,y,z) for y,z in path for x in (-30,30)],[],[(i,i+1,i+3,i+2) for i in range(0,len(path)*2-2,2)])
    for face in mesh.polygons:face.use_smooth=True
    ob=bpy.data.objects.new('Slate cove',mesh)
    c.objects.link(ob)
    ob.hide_viewport=True
    m=studio.blankwall('Studio   /   graphite')
    nt=m.node_tree
    ramp=next(n for n in nt.nodes if n.type=='VALTORGB').color_ramp
    ramp.elements[0].color=(.108,.129,.154,1)
    ramp.elements[1].color=(.014,.018,.023,1)
    ramp.interpolation='EASE'
    ao=next(n for n in nt.nodes if n.type=='AMBIENT_OCCLUSION')
    ao.inputs['Distance'].default_value=.85
    add=nt.nodes.new('ShaderNodeAddShader')
    diffuse=nt.nodes.new('ShaderNodeBsdfDiffuse')
    diffuse.inputs[0].default_value=(.008,.009,.011,1)
    nt.links.new(next(n for n in nt.nodes if n.type=='EMISSION').outputs[0],add.inputs[0])
    nt.links.new(diffuse.outputs[0],add.inputs[1])
    nt.links.new(add.outputs[0],next(n for n in nt.nodes if n.type=='OUTPUT_MATERIAL').inputs[0])
    mesh.materials.append(m)
    return ob
LIGHTS=[
    ((-2.46,-1.64,2.53),(.962,2.08),265,(1,.866,.685)),
    ((2.21,-1.4,1.14),(.59,2.15),82,(.727,.846,1)),
    ((.78,1.67,1.32),(.74,1.99),323,(.674,.80,1)),
    ((-1.92,1.32,.43),(.49,1.74),148,(1,.675,.418)),
    ((0,-2.8,.51),(2.85,2.25),51,(.961,.91,.85)),
    ((-.41,.48,2.88),(1.43,1.25),131,(1,.938,.826))]
def light(ob,pose,stage_scale=1):
    f=pose.frame
    key,yaw=SHOTS[f][0],SHOTS[f][2]
    R=rz(yaw)
    ob.rotation_euler=R.to_euler()
    set_key(ob,['rotation_euler'],f)
    height=(pose.xyz['spine_04'].z-.13*pose.xyz['pelvis'].z)*.01
    aim=V((0,-.08,height))
    for i,((name,*_), (xyz,size,energy,tint)) in enumerate(zip(studio.LIGHTS,LIGHTS)):
        lamp=bpy.data.objects[name]
        lamp.location=aim+R@V(xyz)*stage_scale
        lamp.rotation_euler=(aim-lamp.location).to_track_quat('-Z','Y').to_euler()
        lamp.data.energy=energy*stage_scale**2
        lamp.data.color=tint
        lamp.data.size,lamp.data.size_y=size
        set_key(lamp,['location','rotation_euler'],f)
def frame_all(scenes,p):
    f=p.frame
    name,label,yaw,pitch,sz=SHOTS[f]
    R=rz(yaw)
    h=R@X
    v=R@rx(-pitch)@Z
    z=R@rx(-pitch)@(-Y)
    basis=np.array([h,v,z])
    positions=[]
    for sc in scenes:
        bpy.context.window.scene=sc
        sc.frame_set(f)
        bpy.context.view_layer.update()
        ps=points(sc)
        positions.append(ps)
        print('Bounds',sc['letter'],name,'floor',round(float(ps[:,2].min()),4),'equipment',[o.name for o in sc.objects if o.name.startswith('Prop ') and not o.hide_render],flush=True)
    pts=np.concatenate(positions)
    if f==16:pts=np.vstack([pts,np.array([.18,.24,-.15])])
    projected=pts@basis.T
    lo=projected.min(0)
    hi=projected.max(0)
    aim=(lo+hi)*.5
    # Fit the union of the three bodies, so they keep their relative sizes in a row.
    lens={11:72,12:61,13:58,14:76,15:80,16:54}[f]
    margin={11:1.122,12:1.132,13:1.114,14:1.122,15:1.12,16:1.114}[f]
    dist=4.5
    for it in range(5):
        relative=projected-aim
        wh=np.array([36/lens,36/lens*sz[1]/sz[0]])
        dist=float(np.max(relative[:,2]+np.maximum(abs(relative[:,0])*2/wh[0],abs(relative[:,1])*2/wh[1])*margin))
        screen=relative[:,:2]/(dist-relative[:,2]).reshape(-1,1)
        aim[:2]+=(screen.min(0)+screen.max(0))*.5*dist
    at=V((basis.T@aim).tolist())
    for sc in scenes:
        cam=sc.camera
        cam.data.type='PERSP'
        cam.data.sensor_fit='HORIZONTAL'
        cam.data.sensor_width=36.
        cam.data.lens=lens
        cam.location=at+z*dist
        cam.rotation_euler=(-z).to_track_quat('-Z','Y').to_euler()
        set_key(cam,['location','rotation_euler'],f)
        set_key(cam.data,['lens'],f)
    return dict(view=name,yaw=yaw,pitch=pitch,width=sz[0],height=sz[1],lens_mm=lens,distance_m=dist,
                min_z_cm=[round(float(q[:,2].min()*100),4)for q in positions])
def build():
    sc=initialise()
    stills=[Sitting(f) for f in SHOTS]
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    for p in stills:
        p.key()
        for o in bpy.data.objects:
            if o.type=='EMPTY' and o.name.startswith('FIT  /  '):
                o.matrix_basis=p.binding(o.name.split('  /  ')[1])
                set_key(o,['location','rotation_quaternion'],p.frame)
        for o in bpy.data.scenes[0].objects:
            if o.instance_type=='COLLECTION':
                o.location.x=(1.27 if p.frame in [11,12,14,15] else 2.19)*('ABC'.index(o.name[6])-1)
                o.rotation_euler.z=rad(-SHOTS[p.frame][2])
                set_key(o,['location','rotation_euler'],p.frame)
    rig.rig.animation_data.action.name='Original player   /   Stage 1 + six poses'
    rig.rig['Guide']='Original 88-bone mannequin. Frames 11–16 are the new studies.'
    for o in list(bpy.data.objects):
        if o.type=='MESH' and o.data.shape_keys and o.get('fit','').startswith('thigh_'):cloth(o,stills)
    equipment(stills)
    bg=seamless()
    scene_list=list(bpy.data.scenes)
    for sc in scene_list:
        sc.frame_start=11
        sc.frame_end=16
        sc.render.filepath='//images/'
        sc.render.resolution_x,sc.render.resolution_y=SHOTS[11][-1]
        sc.timeline_markers.clear()
        for p in stills:sc.timeline_markers.new(SHOTS[p.frame][1],frame=p.frame)
        sc.view_settings.exposure=.1
        sc.view_settings.look='AgX - Medium High Contrast'
        sc.cycles.samples=40
        sc.cycles.use_denoising=True
        world=next(n for n in sc.world.node_tree.nodes if n.type=='BACKGROUND')
        world.inputs[0].default_value=(.235,.25,.29,1)
        world.inputs[1].default_value=.32
    for p in stills:
        sc=scene_list[1]
        bpy.context.window.scene=sc
        sc.frame_set(p.frame)
        p.confirm()
        light(bg,p)
    for ac in bpy.data.actions:
        for layer in ac.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for fc in bag.fcurves:
                        for k in fc.keyframe_points:k.interpolation='CONSTANT'
    manifest={}
    for p in stills:manifest[str(p.frame)]=frame_all(scene_list[1:],p)
    # The saved study file opens on a neutral comparison. Individual scenes carry the keyed cameras.
    for sc in scene_list:sc.frame_set(11)
    sc=scene_list[0]
    bpy.context.window.scene=sc
    sc.render.resolution_x,sc.render.resolution_y=2880,1390
    sc.camera.data.ortho_scale=4.
    sc.camera.location=(0,-6,.89)
    sc.camera.rotation_euler=rx(88).to_euler()
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.region_3d.view_rotation=rx(87)
                space.region_3d.view_distance=3.73
                space.region_3d.view_location=(0,0,.70)
    note=next(n for n in bpy.data.texts if n.name.startswith('START HERE'))
    note.clear()
    note.write("""PRESSURE    /    SIX POSE STUDIES
Use the Scene menu to inspect a single knight, or leave Compare active for all three.
Step between frames 11–16 with the left and right arrows. Each frame is a still.
11  Vigil         12  Full tilt       13  Crosscut
14  Rear watch    15  The oath        16  Flying kick
Use Home in a 3D view to frame the current selection of figures. In a single knight
scene Numpad 0 selects its keyed camera. The render script sets a separate output
aspect for each composition. These studies are independent of the first .blend.
The sword and sheath are existing project meshes with subdued preview colours.
No clips or models were imported into Pressure.
""")
    bpy.context.view_layer.update()
    bpy.data.orphans_purge(do_recursive=True)
    (POSE_DIR/'camera.json').write_text(json.dumps(manifest,indent=1),encoding='utf-8')
    bpy.ops.wm.save_as_mainfile(filepath=str(SAVE),compress=True,relative_remap=False)
def render(args):
    assert Path(bpy.data.filepath).resolve()==SAVE
    dst=DRAFT if args.draft else POSE_DIR/'images'
    dst.mkdir(exist_ok=True)
    for a in args.ids:
        sc=bpy.data.scenes['0ABC'.index(a)]
        bpy.context.window.scene=sc
        studio.device(sc)
        sc.render.use_persistent_data=True
        for f in args.frames:
            key,title,yaw,pitch,sz=SHOTS[f]
            path=dst/(a+'_'+key+args.suffix+'.png')
            if args.resume and path.exists():continue
            sc.frame_set(f)
            sc.render.resolution_x,sc.render.resolution_y=[round(x*args.scale)for x in sz]
            sc.cycles.samples=args.samples
            sc.cycles.adaptive_threshold=.065 if args.draft else .023
            sc.render.filepath=str(path)
            print('POSE',a,f,key,flush=True)
            bpy.ops.render.render(write_still=True,scene=sc.name)
if __name__=='__main__':
    assert bpy.app.background
    ap=argparse.ArgumentParser()
    ap.add_argument('--build',action='store_true')
    ap.add_argument('--frames',type=int,nargs='+',default=list(SHOTS))
    ap.add_argument('--ids',default='ABC')
    ap.add_argument('--draft',action='store_true')
    ap.add_argument('--resume',action='store_true')
    ap.add_argument('--scale',type=float,default=1)
    ap.add_argument('--samples',type=int,default=56)
    ap.add_argument('--suffix',default='')
    args=ap.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    if args.build:build()
    else:render(args)
