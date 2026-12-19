"""Sampled rigid plate fit. This reads the saved Blender suits, never a live UE project."""
from pathlib import Path
import sys, json, os
import bpy, numpy as np
from collections import defaultdict,Counter
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import poses
from poses import K,I
from audit import gather,key,tree,box,z,pair_tests

def init():
    # Only rigid panels are measured here. Extend the original bone orientations to
    # untracked children. Finger curl and cloth tacks are excluded from this pass.
    poses.rig=bpy.data.objects['root']
    poses.bones=poses.rig.data.bones
    poses.H={n:b.head_local.copy() for n,b in poses.bones.items()}
    poses.GRIP={n:I for n in poses.H}
def load(sc):
    sc.frame_set(9)
    deps=bpy.context.evaluated_depsgraph_get()
    groups=defaultdict(list)
    for o in sc.objects:
        k=key(o)
        if not k or z(k) in ['mail','glove','digit','favour','sash','mantle','wrap','clasp',
                              'Greatsword','SM_Grapple_L3','Manny']:continue
        groups[k].append(o)
    geom={}
    for k,obs in groups.items():
        binds={o.get('fit','spine_02') for o in obs}
        blocks,faces=[],[]
        offset=0
        for tag in sorted(binds):
            verts,tris=gather([o for o in obs if o.get('fit','spine_02')==tag],deps)
            blocks.append((tag,verts))
            faces.append(tris+offset)
            offset+=len(verts)
        geom[k]=(blocks,np.concatenate(faces))
    return geom
def sample(geom,p,tests):
    bvh,cache,boxes={},{},{}
    for k,(blocks,tri) in geom.items():
        coordinates=[]
        for tag,v in blocks:
            mat=np.array(p.binding(tag))
            coordinates.append(v@mat[:3,:3].T+100*mat[:3,3])
        points=np.concatenate(coordinates)
        cache[k]=(points,tri)
        boxes[k]=box(points)
    def accel(a):
        if a not in bvh:bvh[a]=tree(cache[a])
        return bvh[a]
    contact=[]
    for x,y in tests:
        if (boxes[x][0]>boxes[y][1]).any() or (boxes[x][1]<boxes[y][0]).any():continue
        if accel(x).overlap(accel(y)):contact.append(x+' / '+y)
    return contact
def main():
    assert bpy.app.background and Path(bpy.data.filepath).resolve()==K/'Pressure_Knight_Stage1.blend'
    init()
    src=json.loads((K/'checks/motion_samples.json').read_text())
    samples=defaultdict(list)
    for clip,fr in [('Slide',2),('CrouchIdle',5),('Mantle',6)]:
        for at,orientations in src[clip]:
            poses.source[clip]=[at,orientations]
            samples[clip].append((at,poses.Position(fr)))
            if clip=='Slide':samples['Slide lift'].append((at,poses.Position(10)))
    results={}
    for a in 'ABC':
        sc=bpy.data.scenes['0ABC'.index(a)]
        bpy.context.window.scene=sc
        for ob in sc.objects:
            if key(ob):ob.hide_set(False)
        geo=load(sc)
        tests=sorted(set(pair_tests(geo)))
        summary={}
        for clip,frames in samples.items():
            contact={str(t):sample(geo,p,tests) for t,p in frames}
            cnt=Counter(k for keys in contact.values() for k in keys)
            summary[clip]=dict(samples=len(frames),counts=dict(cnt),at_seconds=contact)
            print(a,clip,len(frames),'poses',len(cnt),'pairs',flush=True)
        results[a]=summary
    (K/'checks/motion_fit.json').write_text(json.dumps(results,indent=1),encoding='utf-8')
if __name__=='__main__':main()
