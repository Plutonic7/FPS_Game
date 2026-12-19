"""Build the local Fordkeeper hood gallery from the rendered PNGs and measured fit report."""
import sys,json
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from pose_review import photo,block,row,write,K
H=K/'Fordkeeper_Hood'
def build():
    dims=json.loads((H/'fit.json').read_text(encoding='utf-8'))['size']
    nav='<a href="#hood">Hood</a><a href="#figure">Full figure</a><a href="#action">Poses</a><a href="#motion">Movement</a><a href="#fit">Fit</a><a href="../Fordkeeper/index.html">Earlier hat study ↗</a>'
    def shot(key,label,eager=False):
        return photo(H,key,label,context='Hooded Fordkeeper',eager=eager)
    def line(*items):return row(*(shot(k,label)for k,label in items))
    lead="""<div class="hero"><div class="text"><div class="kicker">Selected design &nbsp; / &nbsp; B.03</div>
    <h1>The Fordkeeper</h1><p>A plain green wool hood frames the narrow opening of the Bell Warden’s visor. A single seam runs over the crown. The hem rests on the scarf, leaving the brass ferry token in view.</p>
    <p>The folded steel visor and three pointed plates on each thigh stay in place.</p>
    <div class="actions"><a class="chip" href="Pressure_Fordkeeper_Hood.blend">Blender file</a><a href="overview.png">Review sheet ↗</a></div></div>"""
    body=lead+shot('portrait','Wool over steel',True)+shot('three','Full figure',True)+'</div>'
    body+=block('hood','The hood','Select a still to enlarge it',line(('visor','Front opening'),('helm','Turned edge'),('rear_hood','Crown seam'))+
                line(('turn','Looking back'),('tassets','Bell Warden thigh plates')))
    body+=block('figure','Full figure','Matched orthographic views',line(('front','Front'),('side','Profile'),('back','Back')))
    body+=block('action','Six poses','Frames 11–16',line(('vigil','Vigil'),('sprint','Full tilt'),('watch','Rear watch'),('oath','The oath'))+
                line(('crosscut','Crosscut'),('kick','Flying kick')))
    body+=block('motion','Movement','Static pose checks',
                line(('guard','Sword guard'),('overhead','Overhead swing'),('reach','Grapple reach · cover off'))+
                line(('slide','Original slide · chin clips chest'),('lift','Slide with raised head'))+
                line(('wall','Wall run'),('crouch','Deep crouch'),('mantle','Mantle')))
    body+=block('outline','Silhouette and range','1920 × 1080 · 120° horizontal field of view',
        '<div class="row" style="grid-template-columns:1fr 2.72fr">'+shot('silhouette','Front outline')+shot('distance','10 metres · open the PNG at actual size')+'</div>')
    body+=block('fit','Fit notes','16 stills on the original 88-bone skeleton',f"""<div class="textgrid">
    <div><h3>Hood</h3><p>The figure stands {dims['bind_size_cm'][2]:.1f} cm tall in the bind pose. The largest gap from the hood to the standing body is {dims['standing_hood_peak_from_mannequin_cm']:.1f} cm near the shoulder. Collection B.13 toggles the wool, binding and center seam together.</p></div>
    <div><h3>Movement</h3><p>The hood clears the visible armor, scarf and weapons in all 16 stills. The original slide puts the steel chin through the chest. The raised head clears it. The lower straps still meet the shin plates in deep bends.</p></div>
    <div><h3>Scope</h3><p>The hood uses shape keys for these poses. Continuous cloth motion, the grapple mount and first-person visibility still need testing. The reach image shows the arm without the launcher.</p></div>
    </div><div class="actions"><a href="README.md">Design notes</a><a href="fit.json">Measurements</a><a href="../Pose_Studies/index.html">Original pose studies</a></div>""")
    write(H,'The Fordkeeper · Wool hood',nav,body,'Pressure_Fordkeeper_Hood.blend')
    page=H/'index.html'
    page.write_text(page.read_text(encoding='utf-8').replace('RIGID BLOCKOUT','POSE STUDY'),encoding='utf-8')
if __name__=='__main__':build()
