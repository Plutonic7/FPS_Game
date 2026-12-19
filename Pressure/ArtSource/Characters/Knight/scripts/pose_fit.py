"""Check the six extra poses in the saved file. Triangle contacts include intentional overlaps."""
from pathlib import Path
from collections import defaultdict
import sys,json
import numpy as np
import bpy
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from pose_sittings import SHOTS,POSE_DIR,K,SAVE
from audit import key,tree,gather,box,pair_tests,points
def inspect(sc,f):
    sc.frame_set(f)
    dg=bpy.context.evaluated_depsgraph_get()
    groups=defaultdict(list)
    for o in sc.objects:
        k=key(o)
        if k and k!='Manny' and not o.hide_render:groups[k].append(o)
    geo={k:gather(objs,dg)for k,objs in groups.items()}
    bb={k:box(v)for k,(v,t) in geo.items()}
    acc={}
    def bvh(k):
        if k not in acc:acc[k]=tree(geo[k])
        return acc[k]
    hits={}
    pairs=set(pair_tests(geo))
    for a in ['Greatsword','ShotoSheath','Shoto']:
        if a in geo:
            for k in geo:
                if k not in ['Greatsword','ShotoSheath','Shoto']:pairs.add(tuple(sorted([a,k])))
    for a,b in sorted(pairs):
        if (bb[a][0]>bb[b][1]).any() or (bb[a][1]<bb[b][0]).any():continue
        overlap=bvh(a).overlap(bvh(b))
        if not overlap:continue
        def region(name,ids):
            v,t=geo[name]
            return box(v[t[list(set(ids))].ravel()])
        x,y=zip(*overlap)
        amin,amax=region(a,x)
        bmin,bmax=region(b,y)
        lo=np.maximum(amin,bmin)
        hi=np.minimum(amax,bmax)
        hits[a+' / '+b]=dict(triangles=len(overlap),center_cm=points((hi+lo)*.5),region_cm=points(hi-lo))
    held={4:['Greatsword'],8:['Greatsword'],11:['Greatsword'],13:['Greatsword'],14:['Shoto','ShotoSheath']}.get(f,[])
    assert sorted(set(geo)&{'Greatsword','Shoto','ShotoSheath'})==held
    low={k:round(float(q[0][2]),3) for k,q in bb.items() if k in ['foot_l','foot_r','knee_l','knee_r']+held}
    if f>=11:
        assert min(low.values())>=-.01
        if f!=16:assert min(low.values())<.01
    return dict(tested_pairs=len(pairs),lowest_z_cm=low,intersections=hits)
def main():
    assert bpy.app.background and Path(bpy.data.filepath).resolve()==SAVE
    src=json.loads((K/'checks/source.json').read_text(encoding='utf-8'))['bones']
    r=bpy.data.objects['root']
    assert len(r.data.bones)==len(src)==88
    assert r.parent and abs(r.matrix_world.to_scale().x-.01)<1e-6
    for b in r.data.bones:
        assert (b.parent.name if b.parent else None)==src[b.name]['parent']
        assert np.max(abs(np.array(src[b.name]['matrix'])-np.array(b.matrix_local)))<1e-5
    out={'units':'cm','method':'Triangle crossings on selected rigid parts in the six stills. Counts include intentional contacts. Regions bound crossing triangles, and do not measure penetration depth.'}
    for i,a in enumerate('ABC',1):
        sc=bpy.data.scenes[i]
        bpy.context.window.scene=sc
        out[a]={}
        for f,(k,*_) in SHOTS.items():
            result=inspect(sc,f)
            out[a][k]=result
            print(a,k,' | '.join(j.replace(' / ','-')+' '+str(v['triangles'])for j,v in result['intersections'].items()),flush=True)
    (POSE_DIR/'fit.json').write_text(json.dumps(out,indent=1),encoding='utf-8')
if __name__=='__main__':main()
