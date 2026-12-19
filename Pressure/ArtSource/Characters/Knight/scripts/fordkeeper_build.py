"""Build the chosen Fordkeeper as a separate review blockout from the posed studies."""
import sys,json,math,random
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy,bmesh,numpy as np
import forms,poses as rig,studio
from forms import Design,Matrix,V,X,Y,Z,rx,ry,rz
from pose_sittings import SAVE,K,SHOTS
from pose_shoot import set_key,LIGHTS
from render_stage1 import points
from fordkeeper_helm import storm_helm
DIR=K/'Fordkeeper'
MODEL=DIR/'Pressure_Fordkeeper.blend'
ORIGINAL={1:(25,2),2:(-57,14),3:(-57,10),4:(32,5),5:(63,6),6:(75,17),7:(-62,5),
          8:(-17,4),9:(0,0),10:(-57,14)}
REPLACE={'thigh','thigh_strap','tasset','helm','brim'}
def trim_ridges(mesh):
    # Only remove the connected ridges of the old upper crown. Keep the visor's vents and repairs.
    bm=bmesh.new()
    bm.from_mesh(mesh)
    seen=set()
    remove=[]
    for v in bm.verts:
        if v in seen:continue
        seen.add(v)
        stack=[v]
        comp=[]
        while stack:
            u=stack.pop()
            comp.append(u)
            for e in u.link_edges:
                w=e.other_vert(u)
                if w not in seen:
                    stack.append(w)
                    seen.add(w)
        if max(v.co.z for v in comp)>1.693:remove.extend(comp)
    bmesh.ops.delete(bm,geom=remove,context='VERTS')
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
def prepare():
    assert bpy.app.background and bpy.app.version[:3]==(5,3,1)
    assert Path(bpy.data.filepath).resolve()==SAVE
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    before,bell,sc,last=list(bpy.data.scenes)
    bpy.context.window.scene=sc
    sc.frame_set(9)
    root=bpy.data.objects['root']
    rig.rig=root
    rig.bones=root.data.bones
    rig.H={b.name:b.head_local.copy()for b in rig.bones}
    forms.drivers={o.name.split('  /  ')[-1]:o for o in sc.objects if o.name.startswith('FIT  /  ') and o.type=='EMPTY'}
    forms.pinv={n:(root.matrix_world@b.matrix_local@Matrix.Translation((0,b.length,0))).inverted() for n,b in rig.bones.items()}
    for key,s in zip(['plate','blue','deep','silver','gold','darkgold','rust','hole','mail','padding','leather','hide','welt','thread','A','B','C'],
                     [str(i).zfill(2)for i in range(1,15)]+list('ABC')):
        forms.M[key]=next(m for m in bpy.data.materials if m.name.startswith('BLOCK   /   '+s+' '))
    rain=forms.M['rain']=forms.material('BLOCK   /   15   Waxed storm leather','302927',.055,.675,'skin')
    next(n for n in rain.node_tree.nodes if n.type=='BSDF_PRINCIPLED').inputs['Specular IOR Level'].default_value=.198
    for o in list(sc.objects):
        if o.type=='MESH' and o.get('zone') in REPLACE:
            assert o.name.startswith('B   ')
            bpy.data.objects.remove(o,do_unlink=True)
    d=Design.__new__(Design)
    d.name='The Fordkeeper'
    d.id='B'
    d.seed=random.Random(148)
    d.collection=bpy.data.collections['B  /  The Fordkeeper']
    groups={int(c.name[2:4]):c for c in d.collection.children}
    d.groups={k:groups[i]for i,k in enumerate('htsalgwbfcu',1)}
    source=[]
    for ob in list(bell.objects):
        if ob.type!='MESH' or ob.get('zone') not in REPLACE:continue
        dupe=ob.copy()
        dupe.data=ob.data.copy()
        dupe.name='B   '+ob.name[4:]
        dupe.data.name=dupe.name
        dupe['stage_1_part']=ob.name
        source.append(ob.name)
        if 'Belfry arris' in dupe.name:
            trim_ridges(dupe.data)
            dupe.name='B   Visor · Warden vents and repaired seam'
        if 'Skull' in dupe.name:dupe.name='B   Inner skull and Warden brow'
        groups[int(ob.users_collection[0].name[2:4])].objects.link(dupe)
    assert len(source)==19
    # Move the entire existing left tasset assembly 5 mm down its slide in the kneel.
    sc.frame_set(11)
    pole=root.pose.bones['calf_l'].head-root.pose.bones['thigh_l'].head
    hinge=forms.drivers['tiles_l']
    hinge.location+=(root.matrix_world.to_3x3()@pole).normalized()*.005
    set_key(hinge,['location'],11)
    sc.frame_set(9)
    storm_helm(d)
    for s in [before,bell,last]:bpy.data.scenes.remove(s)
    if sc.objects.get('Survey'):bpy.data.objects.remove(sc.objects['Survey'],do_unlink=True)
    bpy.data.orphans_purge(do_recursive=True)
    bpy.context.window.scene=sc
    assert not any(o.name.startswith(('A   ','C   '))for o in sc.objects)
    sc.name='Fordkeeper  •  Selected study'
    sc.camera.name='Camera  /  Pose studies'
    sc.camera.data.name='Fordkeeper portrait'
    sc['letter']='B'
    sc['design']='Fordkeeper with the Bell Warden visor and full thigh armour. Rain brim and crown are separate.'
    sc['guide']='Frame 1 for the new helmet. Frames 11–16 for the additional stills.'
    sc['transferred']=' | '.join(source)
    sc.frame_start=1
    sc.frame_end=16
    for i,label in enumerate(rig.POSES[:10],1):sc.timeline_markers.new(label,frame=i)
    sc.render.filepath='//images/'
    sc.render.resolution_x,sc.render.resolution_y=(1440,1800)
    sc.render.resolution_percentage=100
    for o in sc.objects:
        if o.name.startswith('Prop '):
            # These props already have their original transforms on 1–10. Add visibility only.
            for f in range(1,11):
                active=o.name.endswith('Greatsword') and f in [4,8]
                o.hide_render=o.hide_viewport=not active
                set_key(o,['hide_render','hide_viewport'],f)
        if o.get('zone')=='cover':
            for f in [1,7,8]:
                o.hide_render=o.hide_viewport=(f==7)
                set_key(o,['hide_render','hide_viewport'],f)
    sc.frame_set(1)
    return sc

def studio_view(sc,yaw,pitch,sz,lens=71,margin=1.124,section=None,orthographic=None,key=False,wall=False):
    f=sc.frame_current
    R=rz(yaw)
    basis=np.array([R@X,R@rx(-pitch)@Z,R@rx(-pitch)@(-Y)])
    full=points(sc)
    if section:
        dg=bpy.context.evaluated_depsgraph_get()
        from render_stage1 import pts_of
        ps=np.concatenate([pts_of(o.object,o.matrix_world) for o in dg.object_instances if o.object.type=='MESH' and o.object.get('zone') in section and not o.object.hide_render])
    else:ps=full
    screen=ps@basis.T
    focus=(screen.min(0)+screen.max(0))*.5
    w,h=sz
    ratio=np.array([36/lens,36/lens*h/w])
    if f==16 and not section:
        screen=np.vstack([screen,np.array([0,0,0])@basis.T])
    if orthographic:
        dist=6
        focus[1]=.928
        focus[0]=0
    else:
        for _ in range(6):
            q=screen-focus
            dist=float(np.max(q[:,2]+np.max(abs(q[:,:2])*2*margin/ratio,axis=1)))
            projected=q[:,:2]/(dist-q[:,2])[:,None]
            focus[:2]+=(projected.min(0)+projected.max(0))*.5*dist
    at=V((basis.T@focus).tolist())
    cam=sc.camera
    cam.data.type='ORTHO' if orthographic else 'PERSP'
    cam.data.lens=lens
    cam.data.sensor_width=36.
    cam.data.sensor_fit='HORIZONTAL'
    if orthographic:cam.data.ortho_scale=orthographic*w/h
    cam.location=at+V(basis[2].tolist())*dist
    cam.rotation_euler=(-V(basis[2].tolist())).to_track_quat('-Z','Y').to_euler()
    if key:
        set_key(cam,['location','rotation_euler'],f)
        set_key(cam.data,['lens'],f)
    bg=sc.objects['Slate cove']
    bg.rotation_euler=R.to_euler()
    ground=0 if f==16 else float(full[:,2].min())-.0004
    bg.location.z=ground if f not in [3,6] and not orthographic else ground-.43
    if key:set_key(bg,['rotation_euler','location'],f)
    aim=V((0,-.06,max(.3,(float(full[:,2].max())*.65+float(full[:,2].min())*.35))))
    if section:aim=at.copy()
    for (name,*_), (xyz,size,energy,tint) in zip(studio.LIGHTS,LIGHTS):
        light=sc.objects[name]
        light.location=aim+R@V(xyz)
        light.rotation_euler=(aim-light.location).to_track_quat('-Z','Y').to_euler()
        if key:set_key(light,['location','rotation_euler'],f)
    sc.render.resolution_x,sc.render.resolution_y=sz
    return dict(shot=f,yaw=yaw,pitch=pitch,lens_mm=None if orthographic else lens,frame_height=orthographic,
                width=w,height=h,floor=ground)

def constant_keys():
    for ac in bpy.data.actions:
        for ly in ac.layers:
            for st in ly.strips:
                for bag in st.channelbags:
                    for fc in bag.fcurves:
                        for p in fc.keyframe_points:p.interpolation='CONSTANT'
def build():
    sc=prepare()
    constant_keys()
    for i in range(1,17):
        sc.frame_set(i)
        bpy.context.view_layer.update()
        yaw,pitch=ORIGINAL[i] if i<=10 else SHOTS[i][2:4]
        studio_view(sc,yaw,pitch,(1440,1800),key=True)
    constant_keys()
    sc.frame_set(1)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.region_3d.view_rotation=(rz(24)@rx(88)).normalized()
                space.region_3d.view_distance=2.69
                space.region_3d.view_perspective='ORTHO'
                space.region_3d.view_location=(0,0,.918)
    note=next(n for n in bpy.data.texts if n.name.startswith('START HERE'))
    note.clear()
    note.write("""PRESSURE     /     THE FORDKEEPER     •     SELECTED BLOCKOUT
The river-green torso and shoulders remain. The closed eye slit, folded visor,
six pointed thigh lames, fitted cuisses and bindings come from the Bell Warden.
A separate stitched storm brim and pinched rain crown sit over the inner helmet.

1  At ease      2  Slide      3  Wall run       4  Overhead      5  Crouch
6  Mantle       7  Reach      8  Sword guard    9  Bind         10  Slide lift
11 Vigil       12  Full tilt 13  Crosscut      14  Rear watch   15  The oath   16  Flying kick

Use the arrows to step through still poses. Numpad 0 shows the keyed camera.
00 holds the original 88-bone player reference. The existing weapons are in 12.
01 separates the brim, crown, band, underlying skull and visor. Look in 07
and 08 for the Warden tassets and cuisses. All armour uses rigid fittings.
This file is for design and clearance review. No game content was changed.
""")
    bpy.context.view_layer.update()
    bpy.data.orphans_purge(do_recursive=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(MODEL),compress=True,relative_remap=False)
if __name__=='__main__':build()
