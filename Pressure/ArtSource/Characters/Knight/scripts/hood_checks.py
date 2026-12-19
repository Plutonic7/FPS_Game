"""Check the hood on each of the sixteen study frames, in centimetres."""
from pathlib import Path
from collections import defaultdict
import json,sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy,numpy as np
import fordkeeper_hood as h, fordkeeper_checks as fc, audit,pose_fit
def check_cloth(sc,f,verbose=False):
    sc.frame_set(f)
    dg=bpy.context.evaluated_depsgraph_get()
    wrap=sc.objects['B   Folded neck wrap']
    head=sc.objects['B   Inner skull and Warden brow']
    groups=defaultdict(list)
    for o in sc.objects:
        k=audit.key(o)
        if k and k!='Manny' and not o.hide_render:groups[k].append(o)
    cloth=audit.gather(groups.pop('hood'),dg)
    v,t=cloth
    assert np.isfinite(v).all()
    lo,hi=audit.box(v)
    tree=audit.tree(cloth)
    hits={}
    for k,others in groups.items():
        geo=audit.gather(others,dg)
        a,b=audit.box(geo[0])
        if (a>hi).any() or (b<lo).any():continue
        overlap=tree.overlap(audit.tree(geo))
        if not overlap:continue
        mat=np.array((head if k=='helm' else wrap).matrix_world.inverted())
        ix=t[np.unique(np.array(overlap)[:,0])].ravel()
        points=v[ix]@mat[:3,:3].T+mat[:3,3]*100
        bounds=audit.bounds(points)
        hits[k]={'triangle_pairs':len(overlap),'region_cm':bounds}
        if verbose:print(f,k,len(overlap),np.round(bounds,1).tolist(),flush=True)
    return dict(contacts=hits,visible_parts_tested=sorted(groups))

def shape(sc):
    sc.frame_set(9)
    dg=bpy.context.evaluated_depsgraph_get()
    parts=[o for o in sc.objects if o.get('zone')=='hood']
    assert len(parts)==3
    assert all(o.get('fit')=='head' and len(o.data.shape_keys.key_blocks)==16 for o in parts)
    assert not [o for o in sc.objects if o.get('zone')=='brim' or o.name[4:] in h.HAT]
    assert all(o.users_collection[0].name.startswith('B.13') for o in parts)
    assert [o for o in sc.objects if o.get('zone')=='helm']
    v,t=audit.gather(parts,dg)
    suit=fc.points(sc)*100
    result={'bind_size_cm':audit.points(np.ptp(suit,axis=0)),
            'hood_size_cm':audit.points(np.ptp(v,axis=0)), 'hood_bounds_cm':audit.bounds(v),
            'hood_study_triangles':len(t),'hood_parts':[o.name for o in parts],
            'evaluated_study_triangles':sum(len(o.evaluated_get(dg).data.loop_triangles) for o in sc.objects if o.type=='MESH' and 'fit' in o)}
    sc.frame_set(1)
    ref=sc.objects['SKM_Manny_Simple.001']
    prior=ref.hide_get()
    ref.hide_set(False)
    bpy.context.view_layer.update()
    dg=bpy.context.evaluated_depsgraph_get()
    body=audit.tree(audit.gather([ref],dg))
    v,_=audit.gather(parts,dg)
    dist=[body.find_nearest(p)[3] for p in v]
    result['standing_hood_peak_from_mannequin_cm']=round(max(dist),3)
    result['standing_hood_peak_point_cm']=audit.points(v[np.argmax(dist)])
    ref.hide_set(prior)
    print('SHAPE',result,flush=True)
    return result

def panel_fold(sc):
    # Evaluate the single cloth panel before the Solidify lining. Exclude mesh neighbours
    # and the deliberately attached binding and stitches.
    obj=sc.objects['B   Hood · folded river wool']
    mod=obj.modifiers[0]
    assert mod.type=='SOLIDIFY'
    mod.show_viewport=False
    try:
        bpy.context.view_layer.update()
        dg=bpy.context.evaluated_depsgraph_get()
        v,t=audit.gather([obj],dg)
        tree=audit.tree((v,t))
        return sum(1 for a,b in tree.overlap(tree) if a<b and not set(t[a])&set(t[b]))
    finally:
        mod.show_viewport=True
        bpy.context.view_layer.update()

def run():
    sc=bpy.context.scene
    assert bpy.app.background and Path(bpy.data.filepath).resolve()==h.H_FILE
    assert fc.digest(h.MODEL)=='cdc6721be1752b60e05382d513788369e041f252a98b593732ac0cfe09d4841e'
    result=dict(source=fc.source_test(sc),size=shape(sc),blend_sha256=fc.digest(h.H_FILE),previous_sha256=fc.digest(h.MODEL))
    result['method']=('Centimetres. Triangle crossings are counted against visible study parts, including the scarf and held props. '
                      'The fold check uses the single wool panel before the thickness modifier. The reference body and hidden equipment '
                      'are excluded from the clothing contact test. Counts include ordinary junctions and do not measure penetration. '
                      'Tests cover the sixteen Blender stills only.')
    frames={}
    for f in range(1,17):
        test=check_cloth(sc,f)
        test['panel_self_intersections']=panel_fold(sc)
        test['pose']=next(m.name for m in sc.timeline_markers if m.frame==f)
        frame=pose_fit.inspect(sc,f)
        frame['hood']=test
        print(f,test['pose'],test['contacts'],test['panel_self_intersections'],flush=True)
        assert not test['contacts'] and not test['panel_self_intersections']
        assert not [k for k in frame['intersections'] if 'Greatsword' in k or 'Shoto' in k]
        frames[f]=frame
    result['frames']=frames
    (h.H_DIR/'fit.json').write_text(json.dumps(result,ensure_ascii=False,indent=1),encoding='utf-8')
if __name__=='__main__':run()
