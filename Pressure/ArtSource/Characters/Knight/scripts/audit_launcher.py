"""Locate intersections of the original wrist device by shell, spool, tip and straps."""
from pathlib import Path
import sys,json,bpy
import numpy as np
from collections import defaultdict
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from audit import K,tree,key,gather
def sections(obj):
    m=obj.data
    neighbours=defaultdict(set)
    for edge in m.edges:
        a,b=edge.vertices
        neighbours[a].add(b)
        neighbours[b].add(a)
    local=np.array([v.co[:] for v in m.vertices])*100
    left=set(range(len(m.vertices)))
    role={}
    while left:
        v=left.pop()
        group={v}
        stack=[v]
        while stack:
            for other in neighbours[stack.pop()]:
                if other in left:
                    group.add(other)
                    left.remove(other)
                    stack.append(other)
        pts=local[list(group)]
        lo,hi=pts.min(0),pts.max(0)
        if lo[2]<-4:part='bands'
        elif lo[0]>4.9:part='barrel_and_tip'
        elif lo[1]>3 or hi[1]<-3:part='spools'
        else:part='housing'
        role.update({i:part for i in group})
    groups=defaultdict(list)
    for tri in m.loop_triangles:groups[role[tri.vertices[0]]].append(tri.vertices[:])
    assert set(groups)=={'bands','housing','barrel_and_tip','spools'}
    return local,{k:np.array(v) for k,v in groups.items()}
def check(sc):
    bpy.context.window.scene=sc
    for ob in sc.objects:
        if key(ob):ob.hide_set(False)
    sc.frame_set(7)
    dg=bpy.context.evaluated_depsgraph_get()
    ref=sc.objects['FIT  /  SM_Grapple_L3'].evaluated_get(dg)
    m=np.array(ref.matrix_world)
    local,faces=sections(ref)
    groups=defaultdict(list)
    for ob in sc.objects:
        k=key(ob)
        if k in ('Manny','digit_l','gauntlet_l','glove_l','elbow_l','upperarm_l','cover_l'):
            groups[k].append(ob)
        elif 'Underbracer l' in ob.name:groups['leather_l'].append(ob)
    body={k:tree(gather(v,dg)) for k,v in groups.items()}
    def hits(dz):
        world=(local+[0,0,dz])@m[:3,:3].T+100*m[:3,3]
        result={}
        for part,t in faces.items():
            test=tree((world,t))
            result[part]=[n for n,b in body.items() if b.overlap(test)]
        return result
    result={'stock':hits(0)}
    for n in range(1,37):
        test=hits(n*.25)
        if not any(set(v)-{'cover_l'} for part,v in test.items() if part!='bands'):
            result['first_rigid_clear_sample_local_z_cm']=n*.25
            result['raised']=test
            break
    return result
if __name__=='__main__':
    assert bpy.app.background and Path(bpy.data.filepath).resolve()==K/'Pressure_Knight_Stage1.blend'
    stats={k:check(bpy.data.scenes[j+1]) for j,k in enumerate('ABC')}
    stats['scope']='Frame 7. Left cover is removable. 0.25 cm increments along device-local Z to 9 cm. Rigid clearance excludes the bands and cover. Diagnostic only. No mount or weapon is changed.'
    (K/'checks/launcher.json').write_text(json.dumps(stats,indent=2),encoding='utf8')
    print(stats['A'],flush=True)
