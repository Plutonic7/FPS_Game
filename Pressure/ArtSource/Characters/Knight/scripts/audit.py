"""Repeatable fit checks. Surface intersections are candidates for review, not penetration depth."""
import sys, json, math, argparse
from collections import defaultdict
from pathlib import Path
import bpy,numpy as np
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from poses import POSES,K
from render_stage1 import pts_of
def gather(objects,dg):
    pts=[]
    tris=[]
    offset=0
    for ob in objects:
        o=ob.evaluated_get(dg)
        if not len(o.data.vertices):continue
        v=pts_of(o,o.matrix_world)*100
        f=np.empty((len(o.data.loop_triangles),3),dtype=np.int32)
        o.data.loop_triangles.foreach_get('vertices',f.ravel())
        pts.append(v)
        tris.append(f+offset)
        offset+=len(v)
    return np.concatenate(pts),np.concatenate(tris)
def key(o):
    if o.type!='MESH':return None
    if o.name=='SKM_Manny_Simple.001':return 'Manny'
    if o.get('zone')=='existing':return o.name.split('  /  ')[1]
    if 'fit' not in o:return None
    part,move=o['zone'],o['fit']
    side=move[-1] if move.endswith(('_l','_r')) else ''
    if part=='cloth':
        if move.startswith('thigh'):part='favour'
        elif 'Neckband' in o.name or 'neck wrap' in o.name:part='wrap'
        elif move=='spine_04':part='sash'
        elif move=='spine_05':part='wrap'
        else:part='mantle'
    if part=='soft':return None
    return part+('_'+side if side else '')
def z(k):return k[:-2] if k.endswith(('_l','_r')) else k
def pair_tests(d):
    # Exclude hardware on the same part and ordinary lamination at the intended junctions.
    helmet=['helm','brim']
    shoulders=['pauldron','stop']
    trunk=['chest','backplate','gorget','collar','belt','fauld']
    hand=['digit','glove','gauntlet']
    arm=['bracer','cover','elbow','upperarm']+hand
    leg=['thigh','tasset','knee','shin','foot','shin_strap','thigh_strap']
    cloth=['sash','favour','mantle','wrap']
    def combos(a,b,side='any'):
        for x in d:
            if z(x) not in a:continue
            for y in d:
                if z(y) in b and x!=y:
                    if side=='same' and x[-1]!=y[-1]:continue
                    if side=='diff' and x[-1]==y[-1]:continue
                    yield tuple(sorted([x,y]))
    yield from combos(helmet,shoulders+arm+trunk)
    yield from combos(shoulders,['collar','bracer','cover','elbow','chest'])
    yield from combos(['collar'],['upperarm'])
    yield from combos(['bracer','cover','gauntlet','glove','digit','elbow'],trunk+leg+['favour','sash'])
    yield from combos(leg,['chest','backplate','belt','fauld','gorget'])
    yield from combos(leg,leg,'diff')
    yield from combos(['shin','shin_strap','foot'],['tasset','thigh','thigh_strap'],'same')
    yield from combos(['knee'],['tasset'],'same')
    yield from combos(['bracer','cover','gauntlet','glove','digit'],['upperarm'],'same')
    yield from combos(hand+['bracer','cover'],hand+['bracer','cover'],'diff')
    yield from combos(['favour'],['knee','shin','tasset','thigh'])
    yield from combos(['sash'],['chest'])
    yield from combos(['wrap','mantle'],['helm','brim','pauldron','stop','gorget','collar','chest'])
    yield from combos(['ShotoSheath'],helmet+shoulders+arm+trunk+leg+cloth+['Manny','mail'])
    yield from combos(['SM_Grapple_L3'],['Manny']+arm+helmet+shoulders+trunk)
    yield from combos(['Greatsword'],helmet+shoulders+arm+trunk+leg+cloth+['Manny'])
def box(v):
    return [v.min(0),v.max(0)]
def points(x):return [round(float(a),3) for a in x]
def bounds(p):return [points(x) for x in box(p)]
def tree(geo):
    return BVHTree.FromPolygons(geo[0].tolist(),geo[1].tolist(),all_triangles=True)
def checks(sc,fr):
    sc.frame_set(fr)
    dg=bpy.context.evaluated_depsgraph_get()
    ro=bpy.data.objects['root']
    assert ro.parent and abs(ro.matrix_world.to_scale().x-.01)<1e-6
    assert len(ro.data.bones)==88
    geo={}
    entries=defaultdict(list)
    for o in sc.objects:
        a=key(o)
        if a is None or (a=='Greatsword' and fr not in (4,8)):continue
        entries[a].append(o)
    for a,objs in entries.items():geo[a]=gather(objs,dg)
    bb={a:box(v) for a,(v,t) in geo.items()}
    kd={}
    def bvh(a):
        if a not in kd:kd[a]=tree(geo[a])
        return kd[a]
    hits={}
    for x,y in sorted(set(pair_tests(geo))):
        if (bb[x][0]>bb[y][1]).any() or (bb[x][1]<bb[y][0]).any():continue
        hitsxy=bvh(x).overlap(bvh(y))
        if not hitsxy:continue
        ix,iy=zip(*hitsxy)
        def patch(k,ii):
            v,t=geo[k]
            return box(v[t[list(set(ii))].ravel()])
        a,b=patch(x,ix)
        c,d=patch(y,iy)
        low,high=np.maximum(a,c),np.minimum(b,d)
        hits[x+' / '+y]={'pairs':len(hitsxy),'center_cm':points((high+low)*.5),'region_cm':points(high-low)}
    body=geo['Manny'][0]
    parts={a:v for a,(v,t) in geo.items() if a not in ('Manny','Greatsword','ShotoSheath','SM_Grapple_L3') and not (fr==7 and a=='cover_l')}
    suit=np.concatenate(list(parts.values()))
    result={'bounds_cm':bounds(suit),'body_cm':bounds(body),'dimensions_cm':points(suit.max(0)-suit.min(0)),
        'checked_zone_pairs':len(set(pair_tests(geo))), 'crossings':hits}
    if fr in (1,9):
        # All mesh vertices, including the edges of decorative rolls and cloth.
        m=bvh('Manny')
        data={}
        for a,p in parts.items():
            if a in ['mail_l','mail_r']:p=p[::20]
            dist=np.array([m.find_nearest(q)[3] for q in p])
            data[a]={'peak_cm':round(float(dist.max()),2),'at_cm':points(p[dist.argmax()]),'bounds':bounds(p)}
        result['distance_to_nearest_body_surface_cm']=data
    if fr in (4,8):
        # Test steel vs grip cylinder at its measured radius along the stock Ashen Forge model X.
        mat=np.array(sc.objects['FIT  /  Greatsword'].matrix_world.inverted())
        for l in ('l','r'):
            v=parts['digit_'+l]@mat[:3,:3].T+100*mat[:3,3]
            v=v[(v[:,0]>=-7.5)&(v[:,0]<=7.5)]
            r=np.linalg.norm(v[:,1:3],axis=1)
            result['min_digit_radius_in_grip_'+l]=round(float(r.min()),3) if len(r) else None
    return result

def start():
    p=argparse.ArgumentParser()
    p.add_argument('--ids',default='ABC')
    p.add_argument('--frames',nargs='+',type=int,default=list(range(1,len(POSES)+1)))
    args=p.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    src=json.loads((K/'checks/source.json').read_text())
    output={}
    for a in args.ids:
        sc=bpy.data.scenes['0ABC'.index(a)]
        bpy.context.window.scene=sc
        for ob in sc.objects:
            if key(ob):ob.hide_set(False)
        bpy.context.view_layer.update()
        ro=bpy.data.objects['root']
        for b in ro.data.bones:
            entry=src['bones'][b.name]
            assert (b.parent.name if b.parent else None)==entry['parent']
            assert np.max(abs(np.array(entry['matrix'])-np.array(b.matrix_local)))<1e-5
        output[a]={}
        for f in args.frames:
            ret=checks(sc,int(f))
            output[a][POSES[int(f)-1]]=ret
            print(a,POSES[int(f)-1],ret['dimensions_cm'],len(ret['crossings']),'zone hits',flush=True)
        (K/'checks'/('fit_'+a+'.json')).write_text(json.dumps(output[a],indent=1),encoding='utf8')
if __name__=='__main__':start()
