"""Verify the two local galleries, linked originals and full-resolution shots using Blender."""
import sys, re, struct, json
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from html.parser import HTMLParser
import bpy,numpy as np
from verify_stage1 import png,digest
from pose_sittings import POSE_DIR,K,SHOTS
from fordkeeper_render import DIR,CUTS
class Reader(HTMLParser):
    def __init__(self,base):
        super().__init__()
        self.base=base
        self.pics=[]
        self.nodes=set()
        self.targets=[]
        self.linked=[]
    def handle_starttag(self,tag,attrs):
        d=dict(attrs)
        if d.get('id'):
            assert d['id'] not in self.nodes
            self.nodes.add(d['id'])
        if tag=='a' and d.get('href'):
            link=d['href']
            if link.startswith('#'):
                if link[1:]:self.targets.append(link[1:])
            else:
                assert (self.base/link).exists(),link
                self.linked.append(link)
        if tag=='img' and d.get('id')!='full':
            assert d['alt']
            self.pics.append(d['src'])
            png(self.base/d['src'],(int(d['width']),int(d['height'])))
def verify(base,items):
    doc=(base/'index.html').read_text(encoding='utf8')
    parser=Reader(base)
    parser.feed(doc)
    parser.close()
    assert set(parser.targets)<=parser.nodes
    assert sorted(parser.pics)==sorted('images/'+i+'.png'for i in items)
    assert set(parser.pics)<=set(parser.linked)
    assert not re.search(r'@(title|blend|body|nav)',doc)
    assert set(p.stem for p in (base/'images').glob('*.png'))==set(items)
    with (base/'overview.png').open('rb')as f:
        f.seek(16)
        shape=struct.unpack('>II',f.read(8))
    png(base/'overview.png',shape)
    hashes=set()
    for name,expected in items.items():
        path=base/'images'/(name+'.png')
        px=png(path,expected,read=True)
        assert np.isfinite(px).all() and float(np.ptp(px))>.32,name
        if name!='distance':
            assert float(px.std())>.037,(name,px.std())
        else:
            assert np.abs(np.diff(px[:85].mean(axis=(1,2)))).max()<.012
        if name=='silhouette':
            mask=px.mean(axis=2)<.5
            assert .10<float(mask.mean())<.50
            assert not any([mask[:,0].any(),mask[:,-1].any(),mask[0,:].any(),mask[-1,:].any()])
        hashes.add(digest(path))
        del px
    assert len(hashes)==len(items)
    print(base.name,len(hashes),'different valid renders, dimensions and links checked. Sheet',shape,flush=True)
if __name__=='__main__':
    assert bpy.app.background
    verify(POSE_DIR,{a+'_'+val[0]:val[-1] for a in 'ABC'for val in SHOTS.values()})
    items={k:spec[3]for k,spec in CUTS.items()}
    items['prior_front']=items['front']
    verify(DIR,items)
    print('Original',digest(K/'Pressure_Knight_Stage1.blend'))
