"""Reopen the Blender file in background. Check source identity, poses, silhouette and perspective."""
import sys, math, json, hashlib, struct
from pathlib import Path
import bpy,numpy as np
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import poses
from poses import K,POSES
from studies import STUDIES,VIEWS
from render_stage1 import views,configure,points
from motion_checks import init

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def load(name):return json.loads((K/'checks'/name).read_text(encoding='utf-8'))
def png(path,size,read=False):
    with path.open('rb') as f:
        h=f.read(24)
        assert h[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',h[16:24])==size,path
        f.seek(-12,2)
        assert f.read(12)[4:8]==b'IEND',path
    if not read:return
    im=bpy.data.images.load(str(path),check_existing=False)
    im.colorspace_settings.name='Non-Color'
    px=np.empty((im.size[1],im.size[0],4),'f')
    im.pixels.foreach_get(px.ravel())
    bpy.data.images.remove(im)
    return px[:,:,:3]
def check_source():
    assert not bpy.data.libraries
    assert not [p for p in bpy.data.images if p.filepath]
    assert len(bpy.data.scenes)==4
    assert len({s.camera.data.name for s in bpy.data.scenes})==4
    ro=bpy.data.objects['root']
    body=bpy.data.objects['SKM_Manny_Simple.001']
    assert ro.parent and abs(ro.matrix_world.to_scale().x-.01)<1e-6 and body.parent==ro
    assert len(ro.data.bones)==88 and len(body.data.vertices)==48705
    assert ro.hide_render and body.hide_render and body.display_type=='WIRE'
    ref=K.parent/'Player/Player.blend'
    with bpy.data.libraries.load(str(ref),link=False) as (src,dst):
        dst.objects=['root','SKM_Manny_Simple.001']
    original,mesh=dst.objects
    assert list(ro.data.bones.keys())==list(original.data.bones.keys())
    raw=[]
    for m in (mesh,body):
        v=np.empty(len(m.data.vertices)*3,'f')
        m.data.vertices.foreach_get('co',v)
        raw.append(v)
    assert np.array_equal(*raw)
    residual=0.
    for b in ro.data.bones:
        src=original.data.bones[b.name]
        assert (b.parent.name if b.parent else None)==(src.parent.name if src.parent else None)
        assert (b.tail_local-src.tail_local).length<1e-5
        residual=max(residual,float(abs(np.array(b.matrix_local)-np.array(src.matrix_local)).max()))
    assert residual<1e-5
    return dict(armature=ro.name,bones=len(ro.data.bones),rest_matrix_max_error=residual,
                same_hierarchy=True,same_reference_positions=True,source_sha256=digest(ref),
                builder_sha256=digest(K.parent/'build_characters.py'))
def check_poses():
    init()
    sc=bpy.data.scenes[1]
    bpy.context.window.scene=sc
    ro=bpy.data.objects['root']
    ro.hide_set(False)
    stats={}
    for index,name in enumerate(POSES,1):
        sc.frame_set(index)
        bpy.context.view_layer.update()
        p=poses.Position(index)
        bones=ro.pose.bones
        xyz={b.name:(ro.matrix_world@b.head)*100 for b in bones}
        # Imported hand curls only affect the children of the first digit bones.
        err=max((xyz[n]-expected).length for n,expected in p.xyz.items() if not n.startswith(('pinky','thumb','index','middle','ring')))
        scales=max(max(abs(x-1) for x in b.scale) for b in bones)
        lengths=max(abs(b.length-b.bone.length) for b in bones)
        assert err<.003 and scales<1e-6 and lengths<.003,(name,err,scales,lengths)
        stats[name]=dict(max_position_error_cm=err,max_scale_error=scales,max_bone_length_error_cm=lengths)
        if index in [2,5,6]:
            source=poses.source[{2:'Slide',5:'CrouchIdle',6:'Mantle'}[index]][1]
            original_err=max((xyz[n]-poses.point(x)).length for n,x in source.items() if n in xyz and not n.startswith(('index','middle','pinky')))
            assert original_err<.003
            stats[name]['measured_ue_landmark_error_cm']=original_err
    sc.frame_set(1)
    return stats
def inspect(sc,a,images):
    bpy.context.window.scene=sc
    assert sc['letter']==a and sc.frame_end==len(POSES)
    assert len(sc.timeline_markers)==len(POSES)
    parts=[o for o in sc.objects if o.get('fit')]
    assert all(o.type=='MESH' and o.parent and o.data.materials for o in parts)
    assert all(o.data.uv_layers.active is None for o in parts)
    assert len([o for o in parts if 'Finger plate' in o.name])==30
    for num in (5,6,10):
        c=next(k for k in bpy.data.collections if k.name.startswith(a+'.%02d'%num))
        assert len(c.objects)>1 and all(o.name in sc.objects for o in c.objects)
    stats={'meshes':len(parts),'frames':len(POSES)}
    configure(sc,'10m')
    assert abs(sc.camera.data.angle-math.radians(120))<1e-5
    xyz=points(sc)
    assert abs(sc.camera.location.y+10.)<1e-4
    raw=(xyz[:,2]-sc.camera.location.z)/(xyz[:,1]-sc.camera.location.y)
    projection=raw*960/math.tan(sc.camera.data.angle*.5)
    height=float(projection.max()-projection.min())
    stats['projected_pixels_10m']=round(height,2)
    assert 98<height<106,(a,height)
    check=load('fit_'+a+'.json')
    assert list(check)==POSES
    assert not any('ShotoSheath' in h for p in check.values() for h in p['crossings'])
    for key in ('Guard','Overhead'):
        contacts=check[key]['crossings']
        assert not any('Greatsword' in h and 'Manny' not in h for h in contacts),key
    assert 'Manny / SM_Grapple_L3' in check['Grapple']['crossings']
    if images:
        manifest=load('views.json')
        for view in views:
            id=a+'_'+view
            rec=manifest[id]
            assert (rec['width'],rec['height'])==views[view][-1]
            px=png(K/'renders'/(id+'.png'),views[view][-1],view in ['silhouette','10m'])
            if view=='silhouette':
                mask=px.max(axis=-1)<.03
                assert .065<mask.mean()<.58 and px[0,0].min()>.98
                y,x=np.where(mask)
                assert y.min()>10 and x.min()>10 and y.max()<px.shape[0]-10 and x.max()<px.shape[1]-10
                stats['silhouette_ink_fraction']=round(float(mask.mean()),4)
            if view=='10m':
                crop=px[385:695,820:1100,:]
                y,x=np.where(crop.max(axis=-1)<.415)
                h=int(np.ptp(y)+1)
                assert 87<=h<=111,(id,h)
                stats['dark_pixel_height_10m']=h
    return stats
def verify():
    assert bpy.app.background and bpy.app.version[:3]==(5,3,1)
    assert Path(bpy.data.filepath).resolve()==K/'Pressure_Knight_Stage1.blend'
    assert list(STUDIES)==list('ABC') and {k for k,t,m in VIEWS}==set(views)
    images='--geometry' not in sys.argv
    result=dict(blender=bpy.app.version_string,source=check_source(),poses=check_poses())
    result['studies']={a:inspect(bpy.data.scenes[i+1],a,images) for i,a in enumerate('ABC')}
    if images:
        png(K/'renders'/'lineup.png',(2600,1800))
        result['pngs_checked']=3*len(views)+1
        (K/'checks/verified.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
    print('Verified',result['studies'],flush=True)
if __name__=='__main__':verify()
