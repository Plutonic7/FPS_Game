"""Check the saved revision against the original mannequin, masks, posed geometry and motion samples."""
from pathlib import Path
import sys,json,hashlib
from collections import Counter
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from fordkeeper_build import *
import pose_fit,audit,audit_launcher,motion_checks as mc
from render_stage1 import points,pts_of

def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def filedata(path):return json.loads(path.read_text(encoding='utf-8'))
def source_test(sc):
    assert not bpy.data.libraries
    assert not [im for im in bpy.data.images if im.filepath]
    assert len(bpy.data.scenes)==1 and sc.frame_start==1 and sc.frame_end==16
    src=filedata(K/'checks/source.json')['bones']
    ro=sc.objects['root']
    assert len(ro.data.bones)==88 and ro.parent and abs(ro.matrix_world.to_scale().x-.01)<1e-6
    assert list(ro.data.bones.keys())==list(src.keys())
    for b in ro.data.bones:
        assert (b.parent.name if b.parent else None)==src[b.name]['parent']
        assert np.max(abs(np.array(src[b.name]['matrix'])-np.array(b.matrix_local)))<1e-5
    stats=filedata(K/'checks/verified.json')['source']
    assert stats['source_sha256']==digest(K.parent/'Player/Player.blend')
    assert stats['builder_sha256']==digest(K.parent/'build_characters.py')
    assert digest(K/'Pressure_Knight_Stage1.blend')=='273f689fada1e62b8b7758bbcaf2012dc0b46c34e420527a49e4b3050a384887'
    o=sc.objects['SKM_Manny_Simple.001']
    assert len(o.data.vertices)==48705 and o.parent==ro
    with bpy.data.libraries.load(str(K.parent/'Player/Player.blend'),link=False) as (library,dest):
        dest.objects=['SKM_Manny_Simple.001']
    original=dest.objects[0]
    def coordinates(mesh):
        v=np.empty(len(mesh.vertices)*3,'f')
        mesh.vertices.foreach_get('co',v)
        return v
    assert np.array_equal(coordinates(o.data),coordinates(original.data))
    mapping={o['stage_1_part']:o for o in sc.objects if o.get('stage_1_part')}
    assert len(mapping)==19
    with bpy.data.libraries.load(str(K/'Pressure_Knight_Stage1.blend'),link=False) as (library,dest):
        dest.objects=list(mapping)
    identical=[]
    for ob,(name,copy) in zip(dest.objects,mapping.items()):
        assert copy.get('fit')==ob.get('fit')
        if 'Belfry arris' in name:continue
        assert np.array_equal(coordinates(ob.data),coordinates(copy.data))
        identical.append(name)
    assert len(identical)==18
    return {'bones':len(src),'rest_matrices_and_hierarchy_match':True,'mannequin_coordinates_match':True,
            'original_model_and_builder_unchanged':True,'unmodified_warden_parts':identical,
            'trimmed':'Removed the Warden upper-crown flutes from the shared vent and decoration mesh.'}
def motion(sc):
    mc.init()
    raw=filedata(K/'checks/motion_samples.json')
    geo=mc.load(sc)
    for k in ['Shoto','ShotoSheath']:geo.pop(k,None)
    tests=sorted(set(mc.pair_tests(geo)))
    summary={}
    for name,clip,n in [('Slide','Slide',2),('Slide lift','Slide',10),('Crouch','CrouchIdle',5),('Mantle','Mantle',6)]:
        bytime={}
        for sec,rot in raw[clip]:
            rig.source[clip]=[sec,rot]
            p=rig.Position(n)
            bytime[str(sec)]=mc.sample(geo,p,tests)
        counts=Counter(k for pairs in bytime.values()for k in pairs)
        summary[name]=dict(samples=len(bytime),counts=dict(counts),at_seconds=bytime)
        print(name,len(bytime),dict(counts),flush=True)
    return summary
def geometry(sc):
    sc.frame_set(9)
    dg=bpy.context.evaluated_depsgraph_get()
    def selected(tags):
        return np.concatenate([pts_of(o.evaluated_get(dg),o.evaluated_get(dg).matrix_world)*100 for o in sc.objects if o.type=='MESH' and o.get('zone') in tags])
    allp=points(sc)*100
    brim=selected({'brim'})
    tris=sum(len(o.evaluated_get(dg).data.loop_triangles)for o in sc.objects if o.type=='MESH' and 'fit' in o)
    results={'bind_size_cm':audit.points(np.ptp(allp,axis=0)),'brim_size_cm':audit.points(np.ptp(brim,axis=0)),'evaluated_blockout_tris':tris}
    sc.frame_set(1)
    ref=sc.objects['SKM_Manny_Simple.001']
    ref.hide_set(False)
    bpy.context.view_layer.update()
    dg=bpy.context.evaluated_depsgraph_get()
    bvh=audit.tree(audit.gather([ref],dg))
    for group in ['helm','brim','thigh','tasset']:
        v=selected({group})
        d=[bvh.find_nearest(p)[3] for p in v]
        results[group+'_peak_cm']=round(max(d),3)
    print('SHAPE',results,flush=True)
    return results
def run():
    assert bpy.app.background and Path(bpy.data.filepath).resolve()==MODEL
    sc=bpy.context.scene
    results=dict(verification=source_test(sc),size=geometry(sc))
    frames={}
    for i in range(1,17):
        frames[i]=pose_fit.inspect(sc,i)
        assert not [k for k in frames[i]['intersections'] if 'Greatsword' in k or 'Shoto' in k],i
    results['frames']=frames
    results['rigid_motion']=motion(sc)
    results['stock_grapple']=audit_launcher.check(sc)
    print('GRAPPLE',results['stock_grapple'],flush=True)
    results['notes']='Sampled mesh crossings in centimetres. Overlaps at plate seams and soft layers are included. No real-time collision or GPU benchmark.'
    (DIR/'fit.json').write_text(json.dumps(results,indent=1),encoding='utf-8')
if __name__=='__main__':run()
